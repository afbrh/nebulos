#include "nb_gba.h"
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <mgba/core/core.h>
#include <mgba/core/config.h>
#include <mgba/core/serialize.h>
#include <mgba/core/log.h>
#include <mgba-util/audio-buffer.h>
#include <mgba-util/audio-resampler.h>
#include <mgba-util/vfs.h>

#define OUT_RATE 48000

struct NbGba {
    struct mCore* core;
    unsigned w, h;
    mColor* raw;
    uint32_t* out;
    struct mAudioBuffer outAudio;
    struct mAudioResampler resampler;
};

static void silentLog(struct mLogger* l, int cat, enum mLogLevel level, const char* fmt, va_list args) { (void) l; (void) cat; (void) level; (void) fmt; (void) args; }
static struct mLogger g_logger = { .log = silentLog };

NbGba* nb_open(const char* rom, const char* saveDir) {
    mLogSetDefaultLogger(&g_logger);
    struct mCore* core = mCoreFind(rom);
    if (!core) return NULL;
    core->init(core);
    mCoreInitConfig(core, "nebulos");
    if (saveDir) {
        mCoreConfigSetOverrideValue(&core->config, "savegamePath", saveDir);
        mCoreConfigSetOverrideValue(&core->config, "savestatePath", saveDir);
    }
    mCoreConfigSetOverrideIntValue(&core->config, "idleOptimization", 0);
    mCoreConfigSetOverrideIntValue(&core->config, "sgb.borders", 0);      // the Game Boy picture only: 160x144, no Super Game Boy frame
    mCoreLoadConfig(core);
    if (!mCoreLoadFile(core, rom)) { mCoreConfigDeinit(&core->config); core->deinit(core); return NULL; }
    mCoreAutoloadSave(core);
    NbGba* g = calloc(1, sizeof(NbGba));
    g->core = core;
    core->baseVideoSize(core, &g->w, &g->h);        // asked after the game is loaded: the size can depend on it
    // A Game Boy game's picture is 160x144; the 256x224 mGBA may report is the Super Game Boy frame, which is switched off above
    if (core->platform(core) == mPLATFORM_GB) { g->w = 160; g->h = 144; }
    g->raw = calloc((size_t) g->w * g->h, sizeof(mColor));
    g->out = calloc((size_t) g->w * g->h, sizeof(uint32_t));
    core->setVideoBuffer(core, g->raw, g->w);
    core->reset(core);
    mAudioBufferInit(&g->outAudio, 8192, 2);
    mAudioResamplerInit(&g->resampler, mINTERPOLATOR_COSINE);
    mAudioResamplerSetSource(&g->resampler, core->getAudioBuffer(core), core->audioSampleRate(core), true);
    mAudioResamplerSetDestination(&g->resampler, &g->outAudio, OUT_RATE);
    return g;
}

void nb_close(NbGba* g) {
    if (!g) return;
    g->core->unloadROM(g->core);
    mAudioResamplerDeinit(&g->resampler);
    mAudioBufferDeinit(&g->outAudio);
    mCoreConfigDeinit(&g->core->config);
    g->core->deinit(g->core);
    free(g->raw); free(g->out); free(g);
}

int nb_width(const NbGba* g) { return (int) g->w; }
int nb_height(const NbGba* g) { return (int) g->h; }
int nb_is_gba(const NbGba* g) { return g->core->platform(g->core) == mPLATFORM_GBA; }

void nb_run_frame(NbGba* g, uint32_t keys) {
    g->core->setKeys(g->core, keys);
    g->core->runFrame(g->core);
    size_t n = (size_t) g->w * g->h;
    for (size_t i = 0; i < n; i++) g->out[i] = g->raw[i] | 0xFF000000u;
    mAudioResamplerProcess(&g->resampler);
}

const uint32_t* nb_video(const NbGba* g) { return g->out; }

int nb_audio(NbGba* g, int16_t* out, int maxFrames) {
    size_t avail = mAudioBufferAvailable(&g->outAudio);
    if (avail > (size_t) maxFrames) avail = (size_t) maxFrames;
    return (int) mAudioBufferRead(&g->outAudio, out, avail);
}

int nb_save_state(NbGba* g, const char* path) {
    struct VFile* vf = VFileOpen(path, O_CREAT | O_TRUNC | O_WRONLY);
    if (!vf) return 0;
    bool ok = mCoreSaveStateNamed(g->core, vf, SAVESTATE_SAVEDATA | SAVESTATE_RTC);
    vf->close(vf);
    return ok;
}

int nb_load_state(NbGba* g, const char* path) {
    struct VFile* vf = VFileOpen(path, O_RDONLY);
    if (!vf) return 0;
    bool ok = mCoreLoadStateNamed(g->core, vf, SAVESTATE_SAVEDATA | SAVESTATE_RTC);
    vf->close(vf);
    return ok;
}

void nb_flush_save(NbGba* g) { (void) g; /* mGBA writes the battery save through its mapped file as the game writes it */ }
