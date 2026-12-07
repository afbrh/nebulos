// Snapshots: save anywhere / come back (see pc/include/pc/snapshots.h).
//
// Taking one copies dSv_info_c (g_dComIfG_gameInfo.save: the save data, plus the current stage's
// memory folded back into it as dStage_Delete would) and sets its "turn restart" to Link's position,
// angle and room and to the boat's: the restart the Song of Passing and the escape timers use
// (start point -3, dStage_playerInit / dStage_setShipPos). Going back requests the snapshot's stage
// with that start point; while the old stage is torn down (dStage_Delete, right after it stored its
// memory) the snapshot's dSv_info_c replaces the live one, so the new stage loads with it.
//
// Automatic snapshots are the same, taken when Link goes through a door (pc_snapshots_autosave_update)
// at most every few minutes, three of them in turn; the Game Over screen can continue from the latest.
//
// File: "WWS2" header, the dSv_info_c bytes as laid out in memory (0x12A0, no pointers), then the
// picture as a PNG ("WWS1", the first version: a shorter header and the picture in RGBA8). Slots are
// Instantanes\slot<N>.wws and auto<N>.wws in the user directory.
#include "pc/snapshots.h"

#include "d/actor/d_a_player_main.h"
#include "d/actor/d_a_ship.h"
#include "d/d_com_inf_game.h"
#include "d/d_stage.h"
#include "f_op/f_op_msg_mng.h"
#include "f_op/f_op_overlap_mng.h"
#include "pc/gameplay.h"

#include <png.h>

#include <SDL3/SDL_properties.h>
#include <SDL3/SDL_video.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <memory>
#include <thread>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

namespace {

constexpr char kMagic1[4] = {'W', 'W', 'S', '1'};
constexpr char kMagic[4] = {'W', 'W', 'S', '2'};

struct FileHeader {
    char magic[4];
    uint32_t saveSize;
    char stage[8];
    int8_t room;
    int8_t layer;
    int16_t reserved;
    int64_t savedAt;
    float gameTime;
    int32_t life, maxLife;
    char place[96];
    uint16_t thumbWidth, thumbHeight;
};

// WWS2: then the PNG's size.
struct FileHeader2 {
    uint32_t thumbBytes;
    uint32_t reserved;
};

std::filesystem::path g_dir;
PcSnapshotSlot g_slots[PC_SNAPSHOT_ALL_SLOTS];
bool g_initialized = false;

struct Picture {
    std::vector<uint8_t> rgba;
    int width = 0, height = 0;
};
Picture g_picture;  // grabbed by pc_snapshots_grab_picture

// The state waiting for dStage_Delete.
std::unique_ptr<dSv_info_c> g_pending;

// Autosave: the place Link was last seen in, whether arriving there is to be saved, and the play time
// (seconds with Link in a stage) of the last automatic snapshot.
struct AutoState {
    std::string place;
    bool pending = false;
    bool waitOnLand = false;  // an island reached by boat: until Link stands on it
    double arrivedAt = 0.0;
    double readySince = -1.0;
    double playTime = 0.0;
    double lastAt = -1.0e9;
    double lastNow = -1.0;
    double absent = 0.0;     // seconds without Link (title screen, file select)
    double startedAt = 0.0;  // play time when Link came (back)
};
AutoState g_auto;
bool g_gameoverShown = false;
bool g_continueAtDoor = false;

std::filesystem::path slot_path(int slot) {
    char name[32];
    if (slot >= PC_SNAPSHOT_SLOTS) {
        std::snprintf(name, sizeof(name), "auto%d.wws", slot - PC_SNAPSHOT_SLOTS + 1);
    } else {
        std::snprintf(name, sizeof(name), "slot%d.wws", slot + 1);
    }
    return g_dir / name;
}

std::vector<uint8_t> png_encode(const std::vector<uint8_t>& rgba, int w, int h) {
    std::vector<uint8_t> rgb((size_t)w * h * 3);
    for (size_t i = 0, n = (size_t)w * h; i < n; i++) {
        rgb[i * 3 + 0] = rgba[i * 4 + 0];
        rgb[i * 3 + 1] = rgba[i * 4 + 1];
        rgb[i * 3 + 2] = rgba[i * 4 + 2];
    }
    png_image image{};
    image.version = PNG_IMAGE_VERSION;
    image.width = (png_uint_32)w;
    image.height = (png_uint_32)h;
    image.format = PNG_FORMAT_RGB;
    png_alloc_size_t size = 0;
    std::vector<uint8_t> out;
    if (png_image_write_to_memory(&image, nullptr, &size, 0, rgb.data(), 0, nullptr) && size > 0) {
        out.resize(size);
        if (!png_image_write_to_memory(&image, out.data(), &size, 0, rgb.data(), 0, nullptr)) size = 0;
        out.resize(size);
    }
    png_image_free(&image);
    return out;
}

bool png_decode(const std::vector<uint8_t>& bytes, PcSnapshotSlot* info) {
    png_image image{};
    image.version = PNG_IMAGE_VERSION;
    if (!png_image_begin_read_from_memory(&image, bytes.data(), bytes.size())) return false;
    image.format = PNG_FORMAT_RGBA;
    if (image.width == 0 || image.height == 0 || image.width > 1024 || image.height > 1024) {
        png_image_free(&image);
        return false;
    }
    info->thumb.assign((size_t)PNG_IMAGE_SIZE(image), 0);
    if (!png_image_finish_read(&image, nullptr, info->thumb.data(), 0, nullptr)) {
        png_image_free(&image);
        info->thumb.clear();
        return false;
    }
    info->thumbWidth = (int)image.width;
    info->thumbHeight = (int)image.height;
    return true;
}

bool read_slot(int slot, FileHeader* header, dSv_info_c* save, PcSnapshotSlot* info) {
    FILE* f = nullptr;
#ifdef _WIN32
    _wfopen_s(&f, slot_path(slot).c_str(), L"rb");
#else
    f = std::fopen(slot_path(slot).c_str(), "rb");
#endif
    if (f == nullptr) return false;
    bool ok = std::fread(header, sizeof(*header), 1, f) == 1 &&
              (std::memcmp(header->magic, kMagic, 4) == 0 || std::memcmp(header->magic, kMagic1, 4) == 0) &&
              header->saveSize == sizeof(dSv_info_c);
    const bool v2 = ok && std::memcmp(header->magic, kMagic, 4) == 0;
    FileHeader2 header2{};
    if (ok && v2) ok = std::fread(&header2, sizeof(header2), 1, f) == 1;
    if (ok) {
        ok = save != nullptr ? std::fread(save, sizeof(dSv_info_c), 1, f) == 1
                             : std::fseek(f, sizeof(dSv_info_c), SEEK_CUR) == 0;
    }
    if (ok && info != nullptr) {
        header->place[sizeof(header->place) - 1] = '\0';
        info->used = true;
        info->place = header->place;
        info->savedAt = (std::time_t)header->savedAt;
        info->gameTime = header->gameTime;
        info->life = header->life;
        info->maxLife = header->maxLife;
        info->thumb.clear();
        info->thumbWidth = info->thumbHeight = 0;
        if (v2) {
            std::vector<uint8_t> png(std::min<uint32_t>(header2.thumbBytes, 8u << 20));
            if (!png.empty() && std::fread(png.data(), png.size(), 1, f) == 1) png_decode(png, info);
        } else {
            info->thumbWidth = std::min<int>(header->thumbWidth, 1024);
            info->thumbHeight = std::min<int>(header->thumbHeight, 1024);
            info->thumb.assign((size_t)info->thumbWidth * info->thumbHeight * 4, 0);
            if (!info->thumb.empty() && std::fread(info->thumb.data(), info->thumb.size(), 1, f) != 1) {
                info->thumb.clear();
                info->thumbWidth = info->thumbHeight = 0;
            }
        }
        info->revision++;
    }
    std::fclose(f);
    return ok;
}

// Latin-1 (the PAL game's text) to UTF-8 (ImGui).
std::string latin1_to_utf8(const char* s) {
    std::string out;
    for (; *s != '\0'; s++) {
        const unsigned char c = (unsigned char)*s;
        if (c < 0x20) continue;  // (control codes)
        if (c < 0x80) {
            out += (char)c;
        } else {
            out += (char)(0xC0 | (c >> 6));
            out += (char)(0x80 | (c & 0x3F));
        }
    }
    return out;
}

// Where Link is, in words: the sea chart's island name (the game's own text, so in the game's
// language) or the dungeon.
std::string place_name(const char* stage, int room, bool openSea) {
    if (std::strcmp(stage, "sea") == 0 && !(room >= 1 && room <= 49)) {
        return "Grande Mer";
    }
    if (std::strcmp(stage, "sea") == 0) {
        u32 msgNo = 0x31A6 + (room - 1);
        if (room - 1 == dIsleIdx_PrivateOasis_e && dComIfGs_isEventBit(dSv_event_flag_c::UNK_2D80)) {
            msgNo = 0x31D7;
        }
        fopMsgM_itemMsgGet_c msgGet;
        if (msgGet.getMesgHeader(msgNo) != nullptr) {
            char text[256] = {};
            fopMsgM_messageGet(text, msgNo);
            std::string name = latin1_to_utf8(text);
            if (!name.empty()) return openSea ? "Grande Mer, vers " + name : name;
        }
        return "Grande Mer";
    }
    static const struct {
        const char* prefix;
        const char* name;
    } kStages[] = {
        {"M_NewD2", "Caverne du Dragon"}, {"M_Dra09", "Caverne du Dragon"}, {"kindan", "Bois Défendus"},
        {"Siren", "Tour des Dieux"},      {"M_Dai", "Temple de la Terre"},  {"kaze", "Temple du Vent"},
        {"Maj", "Forteresse Maudite"},    {"maj", "Forteresse Maudite"},    {"Hyrule", "Château d'Hyrule"},
        {"Hyroom", "Château d'Hyrule"},   {"GanonK", "Tour de Ganon"},      {"GTower", "Tour de Ganon"},
        {"Xboss", "Tour de Ganon"},       {"GanonJ", "Tour de Ganon"},      {"Ganon", "Tour de Ganon"},
        {"Edaichi", "Temple de la Terre"}, {"Ekaze", "Temple du Vent"},
    };
    for (const auto& s : kStages) {
        if (std::strncmp(stage, s.prefix, std::strlen(s.prefix)) == 0) return s.name;
    }
    return "Intérieur";
}

FileHeader make_header(const char* stage, int room, int layer, const std::string& place) {
    FileHeader h{};
    std::memcpy(h.magic, kMagic, 4);
    h.saveSize = sizeof(dSv_info_c);
    std::strncpy(h.stage, stage, sizeof(h.stage) - 1);
    h.room = (int8_t)room;
    h.layer = (int8_t)layer;
    h.savedAt = (int64_t)std::time(nullptr);
    h.gameTime = dComIfGs_getTime();
    h.life = dComIfGs_getLife();
    h.maxLife = dComIfGs_getMaxLife();
    std::strncpy(h.place, place.c_str(), sizeof(h.place) - 1);
    return h;
}

// Doesn't touch the game (the automatic snapshots write from another thread).
bool write_file(int slot, FileHeader h, const dSv_info_c& save, const Picture& pic) {
    std::error_code ec;
    std::filesystem::create_directories(g_dir, ec);
    const std::vector<uint8_t> png =
        pic.rgba.empty() ? std::vector<uint8_t>() : png_encode(pic.rgba, pic.width, pic.height);
    const bool picture = !png.empty();
    h.thumbWidth = picture ? (uint16_t)pic.width : 0;
    h.thumbHeight = picture ? (uint16_t)pic.height : 0;
    FileHeader2 h2{};
    h2.thumbBytes = (uint32_t)png.size();
    // Written next to the slot, then moved over it: a failed write never loses the old snapshot.
    const std::filesystem::path path = slot_path(slot);
    std::filesystem::path tmp = path;
    tmp += L".tmp";
    FILE* f = nullptr;
#ifdef _WIN32
    _wfopen_s(&f, tmp.c_str(), L"wb");
#else
    f = std::fopen(tmp.c_str(), "wb");
#endif
    if (f == nullptr) {
        std::fprintf(stderr, "[pc] snapshot: can't write %s\n", tmp.string().c_str());
        return false;
    }
    bool ok = std::fwrite(&h, sizeof(h), 1, f) == 1 && std::fwrite(&h2, sizeof(h2), 1, f) == 1 &&
              std::fwrite(&save, sizeof(save), 1, f) == 1;
    if (ok && picture) ok = std::fwrite(png.data(), png.size(), 1, f) == 1;
    ok = std::fclose(f) == 0 && ok;
    if (ok) std::filesystem::rename(tmp, path, ec);
    if (!ok || ec) {
        std::fprintf(stderr, "[pc] snapshot: writing slot %d failed\n", slot + 1);
        std::filesystem::remove(tmp, ec);
        return false;
    }
    return true;
}

void refresh_slot(int slot) {
    FileHeader again;
    read_slot(slot, &again, nullptr, &g_slots[slot]);
}

}  // namespace

void pc_snapshots_init(const char* userPath) {
    if (g_initialized) return;
    g_initialized = true;
    if (const char* dir = std::getenv("WWPC_SNAPSHOT_DIR"); dir != nullptr && dir[0] != '\0') {
        g_dir = std::filesystem::u8path(dir);
    } else {
        g_dir = std::filesystem::u8path(userPath != nullptr ? userPath : "") / "Instantanes";
    }
    for (int i = 0; i < PC_SNAPSHOT_ALL_SLOTS; i++) {
        FileHeader h;
        read_slot(i, &h, nullptr, &g_slots[i]);
    }
}

const PcSnapshotSlot& pc_snapshots_slot(int slot) {
    return g_slots[std::clamp(slot, 0, PC_SNAPSHOT_ALL_SLOTS - 1)];
}

bool pc_snapshots_can_load(const char** reason) {
    const char* why = nullptr;
    daPy_lk_c* link = daPy_getPlayerLinkActorClass();
    if (link == nullptr || dComIfGp_getPlayer(0) == nullptr) {
        why = "Possible seulement en cours de partie.";
    } else if (g_gameoverShown) {
        why = "Impossible pendant le Game Over.";
    } else if (g_pending != nullptr || dComIfGp_isEnableNextStage() || fopOvlpM_IsPeek() || fopOvlpM_IsDoingReq()) {
        why = "Changement de lieu en cours.";
    }
    if (reason != nullptr) *reason = why;
    return why == nullptr;
}

bool pc_snapshots_can_save(const char** reason) {
    if (!pc_snapshots_can_load(reason)) return false;
    const char* why = nullptr;
    if (dComIfGp_event_runCheck()) {
        why = "Impossible pendant une scène ou un dialogue.";
    } else if (dComIfGs_getLife() == 0) {
        why = "Impossible quand Link n'a plus de cœurs.";
    }
    if (reason != nullptr) *reason = why;
    return why == nullptr;
}

namespace {

Picture capture_window(int height) {
    Picture pic;
#ifdef _WIN32
    int count = 0;
    SDL_Window** windows = SDL_GetWindows(&count);
    HWND hwnd = nullptr;
    if (windows != nullptr && count > 0) {
        hwnd = (HWND)SDL_GetPointerProperty(SDL_GetWindowProperties(windows[0]), SDL_PROP_WINDOW_WIN32_HWND_POINTER,
                                            nullptr);
    }
    SDL_free(windows);
    if (hwnd == nullptr) return pic;
    RECT rc;
    if (!GetClientRect(hwnd, &rc) || rc.right <= 0 || rc.bottom <= 0) return pic;
    const int w = rc.right, h = rc.bottom;
    HDC screen = GetDC(hwnd);
    HDC mem = CreateCompatibleDC(screen);
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;  // top-down
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HBITMAP bmp = CreateDIBSection(mem, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    bool ok = false;
    if (bmp != nullptr) {
        HGDIOBJ old = SelectObject(mem, bmp);
        // PW_CLIENTONLY | PW_RENDERFULLCONTENT: the composed picture of the swap chain.
        ok = PrintWindow(hwnd, mem, 0x1 | 0x2) != 0;
        SelectObject(mem, old);
    }
    if (ok) {
        // Box filter down to the thumbnail, keeping the window's proportions (height fixed).
        const int th = std::clamp(height, 32, 512), tw = std::clamp(w * th / h, 64, 1024);
        pic.rgba.assign((size_t)tw * th * 4, 255);
        const uint8_t* src = (const uint8_t*)bits;
        for (int y = 0; y < th; y++) {
            const int y0 = y * h / th, y1 = std::max(y0 + 1, (y + 1) * h / th);
            for (int x = 0; x < tw; x++) {
                const int x0 = x * w / tw, x1 = std::max(x0 + 1, (x + 1) * w / tw);
                unsigned r = 0, g = 0, b = 0, n = 0;
                for (int yy = y0; yy < y1; yy += 2) {
                    const uint8_t* row = src + (size_t)yy * w * 4;
                    for (int xx = x0; xx < x1; xx += 2) {
                        b += row[xx * 4 + 0];
                        g += row[xx * 4 + 1];
                        r += row[xx * 4 + 2];
                        n++;
                    }
                }
                uint8_t* dst = &pic.rgba[((size_t)y * tw + x) * 4];
                dst[0] = (uint8_t)(r / n);
                dst[1] = (uint8_t)(g / n);
                dst[2] = (uint8_t)(b / n);
            }
        }
        pic.width = tw;
        pic.height = th;
    }
    if (bmp != nullptr) DeleteObject(bmp);
    DeleteDC(mem);
    ReleaseDC(hwnd, screen);
#endif
    return pic;
}

}  // namespace

void pc_snapshots_grab_picture(int height) {
    g_picture = capture_window(height);
}

namespace {

struct SaveJob {
    int slot = 0;
    FileHeader header{};
    std::unique_ptr<dSv_info_c> save;
};

SaveJob prepare_save(int slot) {
    daPy_lk_c* link = daPy_getPlayerLinkActorClass();
    const char* stage = dComIfGp_getStartStageName();
    int room = fopAcM_GetRoomNo(link);
    // Between the islands the sea has Link in room 0: use the sea chart's square instead (as
    // dMap_c::point2Grid, 100000 units per square), a room the sea stage can start in.
    const bool openSea = std::strcmp(stage, "sea") == 0 && !(room >= 1 && room <= 49);
    if (openSea) {
        const int gx = std::clamp((int)std::floor(link->current.pos.x / 100000.0f + 0.5f), -3, 3);
        const int gz = std::clamp((int)std::floor(link->current.pos.z / 100000.0f + 0.5f), -3, 3);
        room = (gx + 3) + (gz + 3) * 7 + 1;
    }
    const int layer = dComIfGp_getStartStageLayer();

    auto save = std::make_unique<dSv_info_c>(g_dComIfG_gameInfo.save);
    // The stage's memory (chests, switches, keys) as it would be stored when leaving it.
    save->putSave(dStage_stagInfo_GetSaveTbl(dComIfGp_getStageStagInfo()));
    fopAc_ac_c* ship = dComIfGp_getShipActor();
    const BOOL hasShip = ship != nullptr;
    if (ship == nullptr) ship = link;
    save->getTurnRestart().set(link->current.pos, link->shape_angle.y, (s8)room, link->getDayNightParamData(),
                               ship->current.pos, ship->shape_angle.y, hasShip);
    const std::string place = place_name(stage, room, openSea);
    const bool isAuto = slot >= PC_SNAPSHOT_SLOTS;
    std::fprintf(stderr, "[pc] snapshot: %s %d (%s room %d layer %d: %s)\n", isAuto ? "auto" : "slot",
                 isAuto ? slot - PC_SNAPSHOT_SLOTS + 1 : slot + 1, stage, room, layer, place.c_str());
    SaveJob job;
    job.slot = slot;
    job.header = make_header(stage, room, layer, place);
    job.save = std::move(save);
    return job;
}

// The automatic snapshot being written (capture, PNG and file take some 30 to 50 ms: not on the
// game's frame).
std::atomic<bool> g_autoBusy{false};
std::atomic<bool> g_autoDone{false};
int g_autoSlot = -1;

}  // namespace

bool pc_snapshots_save(int slot) {
    const char* why = nullptr;
    if (slot < 0 || slot >= PC_SNAPSHOT_SLOTS || !pc_snapshots_can_save(&why)) {
        std::fprintf(stderr, "[pc] snapshot: not saved (%s)\n", why != nullptr ? why : "bad slot");
        return false;
    }
    SaveJob job = prepare_save(slot);
    const bool ok = write_file(slot, job.header, *job.save, g_picture);
    refresh_slot(slot);
    return ok && g_slots[slot].used;
}

bool pc_snapshots_read_file_save(const char* path, dSv_info_c* save) {
    FILE* f = std::fopen(path, "rb");
    if (f == nullptr) return false;
    FileHeader header;
    bool ok = std::fread(&header, sizeof(header), 1, f) == 1 &&
              (std::memcmp(header.magic, kMagic, 4) == 0 || std::memcmp(header.magic, kMagic1, 4) == 0) &&
              header.saveSize == sizeof(dSv_info_c);
    FileHeader2 header2{};
    if (ok && std::memcmp(header.magic, kMagic, 4) == 0) ok = std::fread(&header2, sizeof(header2), 1, f) == 1;
    if (ok) ok = std::fread(save, sizeof(dSv_info_c), 1, f) == 1;
    std::fclose(f);
    return ok;
}

bool pc_snapshots_load(int slot) {
    const char* why = nullptr;
    if (slot < 0 || slot >= PC_SNAPSHOT_ALL_SLOTS || !pc_snapshots_can_load(&why)) {
        std::fprintf(stderr, "[pc] snapshot: not loaded (%s)\n", why != nullptr ? why : "bad slot");
        return false;
    }
    FileHeader h;
    auto save = std::make_unique<dSv_info_c>();
    if (!read_slot(slot, &h, save.get(), nullptr)) {
        std::fprintf(stderr, "[pc] snapshot: slot %d unreadable\n", slot + 1);
        return false;
    }
    h.stage[sizeof(h.stage) - 1] = '\0';
    // Which memory card file the game saves to stays the current one.
    const dSv_info_c& live = g_dComIfG_gameInfo.save;
    save->mDataNum = live.mDataNum;
    save->mNewFile = live.mNewFile;
    save->mNoFile = live.mNoFile;
    save->mMemCardCheckID = live.mMemCardCheckID;
    g_pending = std::move(save);
    // No automatic snapshot right after going back somewhere.
    g_auto.lastAt = g_auto.playTime;
    g_auto.pending = false;
    dComIfGp_setNextStage(h.stage, -3, h.room, h.layer, 0.0f, 0, FALSE, 0);
    const bool isAuto = pc_snapshots_is_auto(slot);
    std::fprintf(stderr, "[pc] snapshot: going back to %s %d (%s room %d layer %d)\n", isAuto ? "auto" : "slot",
                 isAuto ? slot - PC_SNAPSHOT_SLOTS + 1 : slot + 1, h.stage, h.room, h.layer);
    return true;
}

void pc_snapshots_on_stage_delete() {
    if (g_pending == nullptr) return;
    g_dComIfG_gameInfo.save = *g_pending;
    g_pending.reset();
    // The play side's copy of the equipped items (as file select does when a file is loaded).
    dComIfGp_setSelectItem(dItemBtn_X_e);
    dComIfGp_setSelectItem(dItemBtn_Y_e);
    dComIfGp_setSelectItem(dItemBtn_Z_e);
    std::fprintf(stderr, "[pc] snapshot: state restored\n");
}

bool pc_snapshots_is_auto(int slot) {
    return slot >= PC_SNAPSHOT_SLOTS && slot < PC_SNAPSHOT_ALL_SLOTS;
}

int pc_snapshots_latest_auto() {
    int latest = -1;
    for (int i = PC_SNAPSHOT_SLOTS; i < PC_SNAPSHOT_ALL_SLOTS; i++) {
        if (g_slots[i].used && (latest < 0 || g_slots[i].savedAt > g_slots[latest].savedAt)) latest = i;
    }
    return latest;
}

namespace {

// Test runs: WWPC_AUTOSAVE_SECONDS=N replaces autosave_interval (in seconds), and
// WWPC_AUTOSAVE_TEST=arrive@300,die@600,door@900 acts as if Link just arrived (an autosave
// follows), empties his hearts, picks "last door" on the Game Over screen at those frames (calls of pc_snapshots_autosave_update).
double autosave_interval_seconds() {
    static const char* seconds = std::getenv("WWPC_AUTOSAVE_SECONDS");
    return seconds != nullptr && seconds[0] != '\0' ? std::atof(seconds) : pc_gameplay_autosave_interval() * 60.0;
}

void autosave_test_actions() {
    static const char* script = std::getenv("WWPC_AUTOSAVE_TEST");
    static int frame = 0;
    frame++;
    for (const char* p = script; p != nullptr && *p != '\0';) {
        char action[16] = {};
        int at = 0;
        if (std::sscanf(p, "%15[a-z]@%d", action, &at) == 2 && at == frame) {
            std::fprintf(stderr, "[pc] WWPC_AUTOSAVE_TEST: %s at frame %d\n", action, frame);
            if (std::strcmp(action, "die") == 0) {
                dComIfGs_setLife(0);
            } else if (std::strcmp(action, "door") == 0) {
                pc_snapshots_set_continue_at_door(true);
            } else if (std::strcmp(action, "arrive") == 0) {
                g_auto.pending = true;
                g_auto.waitOnLand = true;
                g_auto.readySince = -1.0;
            }
        }
        p = std::strchr(p, ',');
        if (p != nullptr) p++;
    }
}

}  // namespace

bool pc_snapshots_autosave_update(double now) {
    autosave_test_actions();
    if (g_autoBusy) {
        if (!g_autoDone) return false;
        g_autoBusy = false;
        refresh_slot(g_autoSlot);
        return g_slots[g_autoSlot].used;
    }
    const double dt = g_auto.lastNow < 0.0 ? 0.0 : std::clamp(now - g_auto.lastNow, 0.0, 0.1);
    g_auto.lastNow = now;
    daPy_lk_c* link = daPy_getPlayerLinkActorClass();
    if (link == nullptr || dComIfGp_getPlayer(0) == nullptr) {
        g_auto.absent += dt;
        return false;
    }
    // Back from the title screen or file select: a new game, not a door.
    if (g_auto.absent > 5.0) g_auto.place.clear();
    g_auto.absent = 0.0;
    if (g_pending != nullptr || g_gameoverShown) return false;
    g_auto.playTime += dt;

    // Where Link is: the stage and room, one place for the open sea.
    const char* stage = dComIfGp_getStartStageName();
    const bool sea = std::strcmp(stage, "sea") == 0;
    int room = fopAcM_GetRoomNo(link);
    if (sea && !(room >= 1 && room <= 49)) room = 0;
    char place[32];
    std::snprintf(place, sizeof(place), "%s/%d", stage, room);
    if (g_auto.place != place) {
        // The game just started (the memory card has that moment); Link's room is only known after
        // a frame or two.
        if (g_auto.place.empty()) g_auto.startedAt = g_auto.playTime;
        const bool first = g_auto.playTime - g_auto.startedAt < 3.0;
        g_auto.place = place;
        g_auto.pending = !first && !(sea && room == 0) && pc_gameplay_autosave() &&
                         g_auto.playTime - g_auto.lastAt >= autosave_interval_seconds();
        g_auto.waitOnLand = sea;
        g_auto.arrivedAt = g_auto.playTime;
        g_auto.readySince = -1.0;
    }
    if (!g_auto.pending) return false;
    // Through a door: saved in the next few seconds or not at all (not in the middle of the room
    // later on). An island: whenever Link sets foot on it.
    if (!g_auto.waitOnLand && g_auto.playTime - g_auto.arrivedAt > 10.0) {
        g_auto.pending = false;
        return false;
    }
    const bool ready = pc_snapshots_can_save(nullptr) && dComIfGs_getLife() > 4 && !link->checkPlayerFly() &&
                       !link->checkModeFlg(daPy_lk_c::ModeFlg_DAMAGE) &&
                       !dComIfGp_checkPlayerStatus0(0, daPyStts0_SHIP_RIDE_e | daPyStts0_SWIM_e);
    if (!ready) {
        g_auto.readySince = -1.0;
        return false;
    }
    if (g_auto.readySince < 0.0) g_auto.readySince = g_auto.playTime;
    if (g_auto.playTime - g_auto.readySince < 1.0) return false;

    // The oldest (or a free) automatic slot.
    int slot = PC_SNAPSHOT_SLOTS;
    for (int i = PC_SNAPSHOT_SLOTS; i < PC_SNAPSHOT_ALL_SLOTS; i++) {
        if (!g_slots[i].used) {
            slot = i;
            break;
        }
        if (g_slots[i].savedAt < g_slots[slot].savedAt) slot = i;
    }
    g_auto.pending = false;
    g_auto.lastAt = g_auto.playTime;
    g_autoSlot = slot;
    g_autoDone = false;
    g_autoBusy = true;
    std::thread([job = prepare_save(slot)]() {
        const auto t0 = std::chrono::steady_clock::now();
        const bool ok = write_file(job.slot, job.header, *job.save, capture_window(144));
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        std::fprintf(stderr, "[pc] snapshot: autosave %s in %.1f ms (another thread)\n", ok ? "written" : "failed", ms);
        g_autoDone = true;
    }).detach();
    return false;
}

void pc_snapshots_set_gameover(bool shown) {
    if (shown != g_gameoverShown) {
        std::fprintf(stderr, "[pc] snapshot: game over menu %s\n", shown ? "up" : "gone");
    }
    // (The choice stays when the screen goes: Link's death proc acts on it after.)
    if (shown && !g_gameoverShown) g_continueAtDoor = false;
    g_gameoverShown = shown;
}

bool pc_snapshots_gameover_shown() {
    return g_gameoverShown;
}

void pc_snapshots_set_continue_at_door(bool atDoor) {
    g_continueAtDoor = atDoor && pc_snapshots_latest_auto() >= 0;
}

bool pc_snapshots_continue_at_door() {
    return g_continueAtDoor;
}

bool pc_snapshots_gameover_continue() {
    if (g_pending != nullptr) return true;  // (already on the way)
    if (!g_continueAtDoor) return false;
    g_continueAtDoor = false;
    const int slot = pc_snapshots_latest_auto();
    if (slot < 0) return false;
    std::fprintf(stderr, "[pc] snapshot: continuing from the last door\n");
    g_gameoverShown = false;  // (it is done: its process is about to be deleted)
    return pc_snapshots_load(slot);
}
