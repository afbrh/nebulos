// PC audio output: SDL3 device + emulation of the GameCube audio interface (AI) DMA.
//
// On the GameCube, the AI plays a buffer of 16-bit stereo samples out of main RAM by DMA and raises
// an interrupt when it starts playing one; JAudio's interrupt handler (TAudioThread::syncAudio)
// wakes the audio thread, which mixes the next buffer (DSP output + external mixes) and hands it
// to AIInitDMA. Here a pacing thread plays that role: whenever the SDL stream holds less than a
// few frames of audio, it "starts the DMA" of the latest buffer (pushes it to SDL) and calls the
// registered DMA callback. JAudio itself runs unchanged on its own OSThread.
//
// Environment:
//   WWPC_NO_AUDIO=1           no audio at all (the JAudio thread then never gets a DMA interrupt)
//   WWPC_AUDIO_LATENCY=N      frames (17.5 ms each) queued ahead in SDL, default 4
//   WWPC_AUDIO_SWAP_LR=1      swap the stereo channels
//   WWPC_AUDIO_LOG=1          prints device info and periodic stats
//   WWPC_AUDIO_DUMP=file.raw  also writes the output (s16 stereo 32 kHz, little-endian) to a file
#include "pc/audio.h"
#include "pc/main.h"

#include <dolphin/ai.h>
#include <dolphin/os.h>

#include <SDL3/SDL_audio.h>
#include <SDL3/SDL_init.h>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <thread>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

namespace {

// JAudio's DAC runs at 32 kHz (32028.5 Hz on the hardware, close enough).
constexpr int kOutputRate = 32000;

bool sInitDone = false;
bool sEnabled = false;
bool sSwapLR = false;
bool sLog = false;
int sLatencyFrames = 4;
bool sLatencyFromEnv = false;
constexpr int kMaxAdaptiveLatency = 8;
SDL_AudioStream* sStream = nullptr;
FILE* sDump = nullptr;

// AI registers. AIInitDMA programs the buffer the next DMA block will play.
std::mutex sAiMutex;
std::condition_variable sAiCv;  // signaled by AIInitDMA
const s16* sAiNextBuffer = nullptr;
u32 sAiNextLength = 0;
bool sAiNextFresh = false;
const s16* sAiCurBuffer = nullptr;
u32 sAiCurLength = 0;
std::atomic<AIDCallback> sAiCallback{nullptr};
std::atomic<bool> sAiRunning{false};
u32 sAiSampleRate = AI_SAMPLERATE_32KHZ;
std::thread sAiThread;
std::atomic<bool> sAiThreadStop{false};
std::atomic<u32> sAiStarved{0};  // blocks played as silence because JAudio was late (audible gaps)
// AI interrupts raised that the JAudio thread hasn't started handling yet.
std::atomic<int> sAiPending{0};
// WWPC_AUDIO_LOG: audio lock holds over 40 / 60 ms and the longest one (us), since the last report.
std::atomic<u32> sHolds40{0}, sHolds60{0}, sHoldMax{0};

std::atomic<u32> sCounters[PC_AUDIO_CNT_MAX];
const char* const kCounterNames[PC_AUDIO_CNT_MAX] = {
    "startSound", "bgmStart", "seStart", "seqStart", "rootCb", "noteOn", "noteOnFail", "playLC", "dspPlay", "dspWait", "aiDrop",
};

// Game/audio thread lock (see pc/audio.h).
std::recursive_mutex& AudioMutex() {
    static std::recursive_mutex mtx;
    return mtx;
}

// Audio thread init handshake.
std::mutex sReadyMutex;
std::condition_variable sReadyCv;
bool sReady = false;

bool EnvFlag(const char* name) {
    const char* v = std::getenv(name);
    return v != nullptr && v[0] != '\0' && v[0] != '0';
}

void PushSilence(u32 bytes) {
    static std::vector<u8> zeros;
    if (zeros.size() < bytes) {
        zeros.assign(bytes, 0);
    }
    SDL_PutAudioStreamData(sStream, zeros.data(), (int)bytes);
    if (sDump != nullptr) {
        std::fwrite(zeros.data(), 1, bytes, sDump);
    }
}

// One AI DMA block: latch the buffer programmed by AIInitDMA, play it, raise the interrupt.
void AiTick() {
    const s16* buf = nullptr;
    u32 len = 0;
    bool fresh = false;
    {
        std::unique_lock lock(sAiMutex);
        // JAudio programs the next block in response to the previous interrupt. Its thread can be
        // late (it waits for the game thread's frame, see pc/audio.h), so wait for it as long as
        // SDL still has more than a frame of audio queued, instead of inserting a gap.
        const auto start = std::chrono::steady_clock::now();
        while (!sAiNextFresh && !sAiThreadStop.load() && !pc::IsShuttingDown) {
            const u32 frameBytes = sAiCurLength != 0 ? sAiCurLength : 560 * 4;
            if (SDL_GetAudioStreamQueued(sStream) < (int)frameBytes ||
                std::chrono::steady_clock::now() - start > std::chrono::milliseconds(200)) {
                break;
            }
            sAiCv.wait_for(lock, std::chrono::milliseconds(1));
        }
        if (sAiNextFresh) {
            sAiCurBuffer = sAiNextBuffer;
            sAiCurLength = sAiNextLength;
            sAiNextFresh = false;
            fresh = true;
        }
        buf = sAiCurBuffer;
        len = sAiCurLength;
    }

    // The game's DMA buffers are interleaved (R, L) like the GameCube's AI expects; SDL wants (L, R).
    const u32 frames = len / 4;
    if (fresh && buf != nullptr && frames != 0) {
        static std::vector<s16> out;
        out.resize(frames * 2);
        for (u32 i = 0; i < frames; i++) {
            const s16 r = buf[i * 2 + 0];
            const s16 l = buf[i * 2 + 1];
            out[i * 2 + 0] = sSwapLR ? r : l;
            out[i * 2 + 1] = sSwapLR ? l : r;
        }
        SDL_PutAudioStreamData(sStream, out.data(), (int)(frames * 4));
        if (sDump != nullptr) {
            std::fwrite(out.data(), 4, frames, sDump);
        }
    } else {
        // JAudio didn't provide a new buffer in time (the hardware would replay the old one; at
        // start-up the first blocks are empty by design).
        PushSilence(len != 0 ? len : 560 * 4);
        if (len != 0) {
            sAiStarved++;
            // A gap once playing: keep one more block queued ahead from now on (up to 140 ms), so
            // the next late JAudio frame is absorbed instead of heard.
            static auto s_lastRaise = std::chrono::steady_clock::now();
            const auto now = std::chrono::steady_clock::now();
            if (!sLatencyFromEnv && sLatencyFrames < kMaxAdaptiveLatency && sAiStarved.load() > 2 &&
                now - s_lastRaise > std::chrono::seconds(2)) {
                s_lastRaise = now;
                sLatencyFrames++;
                std::fprintf(stderr, "[audio] gap: now %d blocks (%.0f ms) queued ahead\n", sLatencyFrames,
                             sLatencyFrames * 17.5);
            }
        }
    }

    // A late JAudio (its thread waited for the game thread's frame) still has the previous
    // interrupt to handle: raising more would queue a backlog that it then handles in a burst,
    // mixing several DAC buffers before the DSP frames they need are rendered (held DC output,
    // TDSP_DACBuffer::mixDSP's "DSP Wait") and replacing buffers the AI never plays. Leave it at
    // silence: it resumes exactly where it was when it catches up.
    if (!fresh && sAiPending.load() > 0) {
        return;
    }
    AIDCallback cb = sAiCallback.load();
    if (cb != nullptr) {
        sAiPending++;
        cb();
    }
}

void AiThreadMain() {
#ifdef _WIN32
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
#endif
    u64 ticks = 0;
    auto lastLog = std::chrono::steady_clock::now();
    while (!sAiThreadStop.load() && !pc::IsShuttingDown) {
        u32 frameBytes;
        {
            std::lock_guard lock(sAiMutex);
            frameBytes = sAiCurLength != 0 ? sAiCurLength : (sAiNextLength != 0 ? sAiNextLength : 560 * 4);
        }
        const int queued = SDL_GetAudioStreamQueued(sStream);
        if (queued >= 0 && queued < (int)(frameBytes * sLatencyFrames)) {
            AiTick();
            ticks++;
            continue;
        }
        {
            // Always: a line in the log every 30 s when the sound had trouble (gaps, the DSP late,
            // the audio lock held long), to diagnose reports from players.
            static auto s_lastIssue = std::chrono::steady_clock::now();
            static u32 s_gaps = 0, s_dspWait = 0, s_aiDrop = 0;
            auto now = std::chrono::steady_clock::now();
            if (!sLog && now - s_lastIssue > std::chrono::seconds(30)) {
                s_lastIssue = now;
                const u32 gaps = sAiStarved.load(), dspWait = sCounters[PC_AUDIO_CNT_DSP_WAIT].load(),
                          aiDrop = sCounters[PC_AUDIO_CNT_AI_DROP].load();
                const u32 h40 = sHolds40.exchange(0), h60 = sHolds60.exchange(0), hMax = sHoldMax.exchange(0);
                if (gaps - s_gaps > 1 || dspWait != s_dspWait || aiDrop != s_aiDrop || h40 != 0) {
                    std::fprintf(stderr,
                                 "[audio] last 30 s: %u gaps, %u DSP waits, %u dropped blocks; lock held >40ms %u, "
                                 ">60ms %u, longest %.1f ms; %d blocks ahead\n",
                                 gaps - s_gaps, dspWait - s_dspWait, aiDrop - s_aiDrop, h40, h60, hMax / 1000.0,
                                 sLatencyFrames);
                }
                s_gaps = gaps;
                s_dspWait = dspWait;
                s_aiDrop = aiDrop;
            }
        }
        if (sLog) {
            auto now = std::chrono::steady_clock::now();
            if (now - lastLog > std::chrono::seconds(5)) {
                lastLog = now;
                std::fprintf(stderr, "[audio] %llu AI ticks, %u gaps, %d bytes queued;",
                             (unsigned long long)ticks, sAiStarved.load(), queued);
                for (int i = 0; i < PC_AUDIO_CNT_MAX; i++) {
                    std::fprintf(stderr, " %s=%u", kCounterNames[i], sCounters[i].load());
                }
                std::fprintf(stderr, "; lock held >40ms %u, >60ms %u, longest %.1f ms\n", sHolds40.exchange(0),
                             sHolds60.exchange(0), sHoldMax.exchange(0) / 1000.0);
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
}

void StartAiThread() {
    if (!sEnabled || sAiThread.joinable()) {
        return;
    }
    sAiThreadStop = false;
    sAiThread = std::thread(AiThreadMain);
}

void Shutdown() {
    sAiThreadStop = true;
    if (sAiThread.joinable()) {
        sAiThread.join();
    }
    if (sStream != nullptr) {
        SDL_DestroyAudioStream(sStream);
        sStream = nullptr;
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
    }
    sEnabled = false;
    if (sDump != nullptr) {
        std::fclose(sDump);
        sDump = nullptr;
    }
}

}  // namespace

extern "C" {

int pc_audio_init(void) {
    if (sInitDone) {
        return sEnabled;
    }
    sInitDone = true;
    sSwapLR = EnvFlag("WWPC_AUDIO_SWAP_LR");
    sLog = EnvFlag("WWPC_AUDIO_LOG");
    if (const char* lat = std::getenv("WWPC_AUDIO_LATENCY")) {
        int v = std::atoi(lat);
        if (v >= 1 && v <= 32) {
            sLatencyFrames = v;
            sLatencyFromEnv = true;
        }
    }
    if (EnvFlag("WWPC_NO_AUDIO")) {
        std::fprintf(stderr, "[audio] disabled (WWPC_NO_AUDIO)\n");
        return 0;
    }
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        std::fprintf(stderr, "[audio] SDL audio init failed: %s; running without sound\n", SDL_GetError());
        return 0;
    }
    const SDL_AudioSpec spec = {SDL_AUDIO_S16, 2, kOutputRate};
    sStream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
    if (sStream == nullptr) {
        std::fprintf(stderr, "[audio] no audio device: %s; running without sound\n", SDL_GetError());
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return 0;
    }
    if (!SDL_ResumeAudioStreamDevice(sStream)) {
        std::fprintf(stderr, "[audio] could not start the audio device: %s; running without sound\n",
                     SDL_GetError());
        SDL_DestroyAudioStream(sStream);
        sStream = nullptr;
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return 0;
    }
    sEnabled = true;
    if (const char* dump = std::getenv("WWPC_AUDIO_DUMP")) {
        sDump = std::fopen(dump, "wb");
    }
    // Fallback if pc_audio_shutdown wasn't called: a joinable std::thread would terminate().
    std::atexit([] {
        sAiThreadStop = true;
        if (sAiThread.joinable()) {
            sAiThread.detach();
        }
    });
    if (sLog) {
        SDL_AudioSpec dev = {};
        int frames = 0;
        SDL_GetAudioDeviceFormat(SDL_GetAudioStreamDevice(sStream), &dev, &frames);
        std::fprintf(stderr, "[audio] SDL device: %d Hz, %d ch, %d-frame buffer, driver %s\n", dev.freq,
                     dev.channels, frames, SDL_GetCurrentAudioDriver());
    }
    // AIStartDMA may already have been called.
    if (sAiRunning.load()) {
        StartAiThread();
    }
    return 1;
}

void pc_audio_count(int id) {
    if (id >= 0 && id < PC_AUDIO_CNT_MAX) {
        sCounters[id]++;
    }
}

void pc_audio_shutdown(void) {
    Shutdown();
}

void pc_audio_test_hitch(int where) {
    static int s_ms = -1, s_every = 30, s_where = 0, s_frame = 0;
    if (s_ms < 0) {
        s_ms = 0;
        if (const char* v = std::getenv("WWPC_TEST_HITCH")) {
            std::sscanf(v, "%d,%d,%d", &s_ms, &s_every, &s_where);
            s_every = s_every > 0 ? s_every : 30;
        }
    }
    if (s_ms > 0 && where == s_where && ++s_frame % s_every == 0) {
        std::this_thread::sleep_for(std::chrono::milliseconds(s_ms));
    }
}

void pc_audio_dac_interrupt_handled(void) {
    int pending = sAiPending.load();
    while (pending > 0 && !sAiPending.compare_exchange_weak(pending, pending - 1)) {
    }
}

int pc_audio_enabled(void) {
    return sEnabled;
}

// How many times the calling thread holds AudioMutex (for pc_audio_release_all).
thread_local int tAudioLockDepth = 0;
thread_local std::chrono::steady_clock::time_point tAudioLockStart;

void pc_audio_lock(void) {
    AudioMutex().lock();
    if (tAudioLockDepth++ == 0) {
        tAudioLockStart = std::chrono::steady_clock::now();
    }
}

void pc_audio_unlock(void) {
    if (--tAudioLockDepth == 0) {
        // How long the lock is held at once (the game thread's frame); the JAudio
        // thread waits that long.
        const auto held = std::chrono::steady_clock::now() - tAudioLockStart;
        const u32 us = (u32)std::chrono::duration_cast<std::chrono::microseconds>(held).count();
        if (us > 40000) {
            sHolds40++;
        }
        if (us > 60000) {
            sHolds60++;
        }
        u32 prev = sHoldMax.load();
        while (us > prev && !sHoldMax.compare_exchange_weak(prev, us)) {
        }
    }
    AudioMutex().unlock();
}

int pc_audio_release_all(void) {
    const int depth = tAudioLockDepth;
    for (int i = 0; i < depth; i++) {
        pc_audio_unlock();
    }
    return depth;
}

void pc_audio_reacquire(int depth) {
    for (int i = 0; i < depth; i++) {
        pc_audio_lock();
    }
}

void pc_audio_thread_ready(void) {
    {
        std::lock_guard lock(sReadyMutex);
        sReady = true;
    }
    sReadyCv.notify_all();
}

void pc_audio_wait_thread_ready(void) {
    std::unique_lock lock(sReadyMutex);
    // Bounded: if the audio thread failed to start, the game must still run.
    sReadyCv.wait_for(lock, std::chrono::seconds(5), [] { return sReady || pc::IsShuttingDown; });
    if (!sReady) {
        std::fprintf(stderr, "[audio] the JAudio thread did not finish its init in time\n");
    }
}

// --- AI (audio interface) ---

void AIInit(u8* stack) {
    (void)stack;
}

AIDCallback AIRegisterDMACallback(AIDCallback callback) {
    return sAiCallback.exchange(callback);
}

void AIInitDMA(uintptr_t start_addr, u32 length) {
    {
        std::lock_guard lock(sAiMutex);
        if (sAiNextFresh) {
            sCounters[PC_AUDIO_CNT_AI_DROP]++;
        }
        sAiNextBuffer = reinterpret_cast<const s16*>(start_addr);
        sAiNextLength = length;
        sAiNextFresh = true;
    }
    sAiCv.notify_all();
}

BOOL AIGetDMAEnableFlag(void) {
    return sAiRunning.load() ? TRUE : FALSE;
}

void AIStartDMA(void) {
    sAiPending = 0;
    sAiRunning = true;
    StartAiThread();
}

void AIStopDMA(void) {
    sAiRunning = false;
    sAiThreadStop = true;
    if (sAiThread.joinable() && sAiThread.get_id() != std::this_thread::get_id()) {
        sAiThread.join();
    }
}

u32 AIGetDMAStartAddr(void) {
    std::lock_guard lock(sAiMutex);
    return (u32)(uintptr_t)sAiCurBuffer;
}

u32 AIGetDMALength(void) {
    std::lock_guard lock(sAiMutex);
    return sAiCurLength;
}

u32 AIGetDMABytesLeft(void) {
    return 0;
}

BOOL AICheckInit(void) {
    return TRUE;
}

void AISetDSPSampleRate(u32 rate) {
    sAiSampleRate = rate;
}

u32 AIGetDSPSampleRate(void) {
    return sAiSampleRate;
}

}  // extern "C"
