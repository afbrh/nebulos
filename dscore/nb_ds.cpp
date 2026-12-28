#include "nb_ds.h"
#include "nb_gl.h"
#include <atomic>
#include <future>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include "ntr/recomp.h"
#include "ntr/rom.hpp"
#include "ntr/runtime.hpp"
#include HOOKS_HEADER
#ifdef NBD_STICK_ST
#include "st_stick.hpp"
#endif
#ifdef NBD_STICK_PH
#include "ph_stick.hpp"
#endif

// the generated game module, linked in (its entry point is renamed per game: -Dntr_game_load=<prefix>game_load)
extern "C" const NtrGameInfo *NBD_CAT(NBD_PREFIX, game_load)(const NtrHostApi *api);

// the embedded HD-text font (off here: a stand-in so the text hooks link)
namespace HOOKS_NS {
extern const unsigned char kHdFontData[];
extern const size_t kHdFontSize;
const unsigned char kHdFontData[1] = {0};
const size_t kHdFontSize = 0;
}

namespace {
static bool fx_dbg(std::atomic<int>& a, std::atomic<int>& b) { return a.load() != 0 || b.load() != 0; }
struct Session : ntr::Host {
    std::unique_ptr<ntr::Runtime> rt;
    std::thread thread;
    std::mutex m;
    std::condition_variable cv;
    bool go = false, done = false, quit = false;
    std::vector<uint32_t> pic = std::vector<uint32_t>(256 * 384);
    std::vector<int16_t> audio;
    std::string save_path, state_save_path, state_load_path;
    std::vector<uint8_t> state_to_load;
    std::atomic<bool> want_save{false}, want_load{false};
    uint32_t keys = 0, prev_keys = 0;
    int tx = -1, ty = -1;
    std::atomic<int> sx{0}, sy{0};
#ifdef NBD_STICK_PH
    ph::Stick stick;
#endif

    int scale = 1;
    void *gl = nullptr;

    bool on_frame(const ntr::Frame &f) override {
        if (f.gl_texture && scale > 1) nb_gl_read(f.gl_texture, 256 * scale, 192 * scale, pic.data());
        else if (f.top && f.bottom && scale > 1) {      // (the software renderer, should the GPU one fail: its picture made as large)
            const int w = 256 * scale;
            for (int y = 0; y < 384 * scale; y++) {
                const uint32_t *from = (y / scale < 192 ? f.top : f.bottom) + 256 * ((y / scale) % 192);
                for (int x = 0; x < w; x++) pic[size_t(y) * w + x] = from[x / scale];
            }
        }
        else if (f.top && f.bottom && scale == 1) {
            std::memcpy(pic.data(), f.top, 256 * 192 * 4);
            std::memcpy(pic.data() + 256 * 192, f.bottom, 256 * 192 * 4);
        }
        if (want_save.exchange(false)) rt->request_save_state();
        if (want_load.exchange(false)) rt->request_load_state(std::move(state_to_load));
        std::unique_lock<std::mutex> l(m);
        done = true; go = false;
        cv.notify_all();
        cv.wait(l, [&] { return go || quit; });
        if (quit) return false;
        static int dbg; if (getenv("NBD_DEBUG") && (fx_dbg(sx, sy) || tx >= 0) && (++dbg % 20) == 0) std::fprintf(stderr, "[nbds] stick %d,%d stylus %d,%d\n", sx.load(), sy.load(), tx, ty);
        // the analog stick (a finger on the touch screen comes first)
        int ttx = tx, tty = ty;
        uint32_t k = keys;
        const float fx = float(sx.load()) / 1000.0f, fy = float(sy.load()) / 1000.0f;
#ifdef NBD_STICK_ST
        if (tx < 0 && (fx != 0.0f || fy != 0.0f)) { st::set_stick(fx, fy); k |= st::stick_dpad(fx, fy); }   // (it also holds the D-pad direction: the patch's walk state needs it)
        else st::set_stick(0.0f, 0.0f);
#endif
#ifdef NBD_STICK_PH
        if (tx < 0 && (fx != 0.0f || fy != 0.0f)) { int px, py; if (stick.touch_for(*rt, fx, fy, px, py)) { ttx = px; tty = py; } }
#endif
        rt->set_buttons(k, k & ~prev_keys);
        prev_keys = k;
        if (ttx >= 0) rt->touch(ttx, tty); else rt->release_touch();
        return true;
    }
    void on_audio(const int16_t *s, size_t frames) override {
        std::lock_guard<std::mutex> l(m);
        if (audio.size() < 48000 * 2) audio.insert(audio.end(), s, s + frames * 2);
    }
    void on_save(const uint8_t *data, size_t size) override {
        if (save_path.empty()) return;
        std::string tmp = save_path + ".tmp";
        if (FILE *f = std::fopen(tmp.c_str(), "wb")) {
            std::fwrite(data, 1, size, f); std::fclose(f);
            std::rename(tmp.c_str(), save_path.c_str());
        }
    }
    void on_state_saved(std::vector<uint8_t> st) override {
        if (st.empty() || state_save_path.empty()) return;
        std::string tmp = state_save_path + ".tmp";
        if (FILE *f = std::fopen(tmp.c_str(), "wb")) { std::fwrite(st.data(), 1, st.size(), f); std::fclose(f); std::rename(tmp.c_str(), state_save_path.c_str()); }
    }
};
Session *S;
std::string g_err;
int g_scale = 1;

bool slurp(const char *path, std::vector<uint8_t> &out) {
    FILE *f = std::fopen(path, "rb");
    if (!f) return false;
    std::fseek(f, 0, SEEK_END); long n = std::ftell(f); std::fseek(f, 0, SEEK_SET);
    out.resize(size_t(n));
    bool ok = std::fread(out.data(), 1, out.size(), f) == out.size();
    std::fclose(f);
    return ok;
}
}

const char *NBD(error)(void) { return g_err.c_str(); }
void NBD(set_scale)(int s) { g_scale = s < 1 ? 1 : s > 8 ? 8 : s; }
int NBD(scale)(void) { return S ? S->scale : 1; }
int NBD(width)(void) { return 256 * NBD(scale)(); }
int NBD(height)(void) { return 384 * NBD(scale)(); }
double NBD(fps)(void) { return 59.8261; }

int NBD(open)(const char *rom_path, const char *save_path) {
    g_err.clear();
    ntr::set_lid_closed(false);
    std::vector<uint8_t> rom;
    if (!slurp(rom_path, rom)) { g_err = "cannot read the ROM"; return -1; }
    const ntr::KnownRom *known = ntr::find_known_rom(ntr::sha1(rom));
    if (!known && rom.size() > 0x4000) {          // some dumps keep tables in the unused area (0x200-0x4000): the port's list has it zeroed
        std::memset(rom.data() + 0x200, 0, 0x4000 - 0x200);
        known = ntr::find_known_rom(ntr::sha1(rom));
    }
    if (!known || !known->supported) { g_err = "this ROM is not a supported dump of the game"; return -1; }
    if (!HOOKS_NS::select_release(known->game_code)) { g_err = "this release is not supported"; return -1; }
    static NtrHostApi api;
    ntr_fill_host_api(&api);
    api.find_hook = &HOOKS_NS::find_hook;
    const NtrGameInfo *info = NBD_CAT(NBD_PREFIX, game_load)(&api);
    if (!info || info->abi != NTR_ABI_VERSION) { g_err = "the game code does not fit this runtime"; return -1; }
    ntr::GameCode code;
#ifdef NBD_GAME_CODE
    code.game_code = info->game_code ? info->game_code : "";
#endif
    code.functions = info->functions; code.function_count = info->function_count;
    code.overlays = info->overlays; code.overlay_count = info->overlay_count;

    S = new Session;
    S->save_path = save_path ? save_path : "";
    ntr::RuntimeOptions opt;
    if (!S->save_path.empty()) slurp(S->save_path.c_str(), opt.save_data);
    opt.language = 1;
    if (g_scale > 1) {
        S->gl = nb_gl_create();
    }
    const bool want_gl = S->gl != nullptr;
    if (want_gl) { S->scale = g_scale; S->pic.assign(size_t(256) * 384 * g_scale * g_scale, 0); }
    S->rt = ntr::Runtime::create(std::move(rom), code, *S, std::move(opt));
    std::promise<bool> ready;
    std::future<bool> ok = ready.get_future();
    ntr::VideoSettings video = opt.video;
    video.renderer = ntr::Renderer::OpenGL;
    video.scale = g_scale;
    S->thread = std::thread([&ready, video] {
        const bool gl_ok = !S->gl || nb_gl_make_current(S->gl);
        ready.set_value(gl_ok);
        // (asked for here, once the context is current on the game's thread: the runtime changes renderer between frames)
        if (gl_ok && S->gl) S->rt->set_video(video);
        if (gl_ok) S->rt->run();
        std::lock_guard<std::mutex> l(S->m); S->done = true; S->cv.notify_all(); });
    if (!ok.get()) { g_err = "the graphics could not start"; NBD(close)(); return -1; }
    return 0;
}

const uint32_t *NBD(run_frame)(uint32_t keys, int tx, int ty) {
    if (!S) return nullptr;
    std::unique_lock<std::mutex> l(S->m);
    S->keys = keys & 0xFFF; S->tx = tx; S->ty = ty;
    S->done = false; S->go = true;
    S->cv.notify_all();
    S->cv.wait(l, [] { return S->done; });
    return S->pic.data();
}

int NBD(audio)(int16_t *out, int max_frames) {
    if (!S) return 0;
    std::lock_guard<std::mutex> l(S->m);
    int n = int(S->audio.size() / 2);
    if (n > max_frames) n = max_frames;
    std::memcpy(out, S->audio.data(), size_t(n) * 4);
    S->audio.erase(S->audio.begin(), S->audio.begin() + n * 2);
    return n;
}

void NBD(mic)(int on) { ntr::set_mic_blow(on != 0); }
void NBD(lid)(int closed) { ntr::set_lid_closed(closed != 0); }
void NBD(stick)(int x, int y) { if (S) { S->sx = x; S->sy = y; } }

int NBD(save_state)(const char *path) { if (!S) return -1; S->state_save_path = path; S->want_save = true; return 0; }
int NBD(load_state)(const char *path) {
    if (!S) return -1;
    std::vector<uint8_t> st;
    if (!slurp(path, st) || st.empty()) return -1;
    S->state_to_load = std::move(st); S->want_load = true; return 0;
}

void NBD(close)(void) {
    if (!S) return;
    { std::lock_guard<std::mutex> l(S->m); S->quit = true; S->cv.notify_all(); }
    if (S->thread.joinable()) S->thread.join();
    void *gl = S->gl;
    delete S; S = nullptr;
    if (gl) nb_gl_destroy(gl);
}
