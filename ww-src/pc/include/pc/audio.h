#pragma once
// PC audio output (pc/src/audio). JAudio runs unchanged on its own audio thread; the GameCube
// hardware under it is emulated on the host:
//  - AI (audio interface): a pacing thread plays the DMA buffers JAudio hands to AIInitDMA through
//    an SDL3 audio stream and raises the AI DMA interrupt (the JAudio frame callback) in real time.
//  - DSP: a high-level emulation of the JAudio DSP ucode. On each sub-frame sync it reads the
//    channel structures (JASystem::DSPInterface::CH_BUF/FX_BUF), decodes ADPCM/PCM from ARAM,
//    resamples, mixes and writes the result into the DSP output buffer, then mails the CPU.
// WWPC_NO_AUDIO=1 disables all of it (the game runs silently, as before).
#include <dolphin/types.h>

#ifdef __cplusplus
extern "C" {
#endif

// Opens the SDL audio device. Called once from the game thread before the JAudio audio thread is
// created. Returns 0 when audio is disabled or unavailable; the game then runs silently.
int pc_audio_init(void);
int pc_audio_enabled(void);
// Stops the AI emulation and closes the device. Call before SDL is shut down (aurora_shutdown).
void pc_audio_shutdown(void);

// Mutual exclusion between the JAudio audio thread and the game thread. On the GameCube the audio
// thread preempts the game thread (single core), so the game never sees a half-done audio update;
// on PC both run in parallel, so the audio thread holds this lock while it handles a message and
// the game thread holds it for its frame (m_Do_main). Recursive.
void pc_audio_lock(void);
void pc_audio_unlock(void);
// Fully releases the lock if the calling thread holds it (returns the depth it held), and takes it
// back. For waits inside the game frame (the frame pacing sleep) that must not block the audio.
int pc_audio_release_all(void);
void pc_audio_reacquire(int depth);

// Handshake so the game thread waits until the audio thread finished its init (on the GameCube the
// higher-priority audio thread ran its init to completion before the game thread continued).
void pc_audio_thread_ready(void);
void pc_audio_wait_thread_ready(void);

// Diagnostics (printed with WWPC_AUDIO_LOG=1): counts events along the sound start path.
enum {
    PC_AUDIO_CNT_START_SOUND,     // JAIBasic::startSoundBasic
    PC_AUDIO_CNT_BGM_START,       // JAIZelBasic::bgmStart
    PC_AUDIO_CNT_SE_START,        // JAIZelBasic::seStart
    PC_AUDIO_CNT_SEQ_START,       // TTrack::startSeq succeeded
    PC_AUDIO_CNT_ROOT_CALLBACK,   // TTrack::rootCallback
    PC_AUDIO_CNT_NOTE_ON,         // BankMgr::noteOn
    PC_AUDIO_CNT_NOTE_ON_FAIL,    // BankMgr::noteOn returned NULL
    PC_AUDIO_CNT_PLAY_LC,         // TChannel::playLogicalChannel
    PC_AUDIO_CNT_DSP_PLAY,        // TDSPChannel::play
    PC_AUDIO_CNT_DSP_WAIT,        // TDSP_DACBuffer::mixDSP found no finished DSP frame (held output)
    PC_AUDIO_CNT_AI_DROP,         // AIInitDMA replaced a buffer the AI never played
    PC_AUDIO_CNT_MAX
};
void pc_audio_count(int id);
// WWPC_TEST_HITCH=ms[,frames[,where]] (test runs): the game thread stalls that long every that many
// frames (default 30), as a slow frame would: where 0 (default) in the game update, holding the
// audio lock (m_Do_main), 1 in the painter, outside it (fpcM_Management).
void pc_audio_test_hitch(int where);
// The JAudio thread starts handling an AI DMA interrupt (TAudioThread::audioproc, Kernel::updateDac).
void pc_audio_dac_interrupt_handled(void);

// DSP ucode hooks, called by the JAudio DSP driver (dsptask.c / dspproc.c / osdsp_task.c).
void pc_dsp_boot(void (*callback)(void*));
void pc_dsp_sync_frame(u32 subframes);
void pc_dsp_release_halt(u32 group);

#ifdef __cplusplus
}

namespace pc {
struct AudioLock {
    AudioLock() { pc_audio_lock(); }
    ~AudioLock() { pc_audio_unlock(); }
    AudioLock(const AudioLock&) = delete;
    AudioLock& operator=(const AudioLock&) = delete;
};
struct AudioUnlock {
    AudioUnlock() : depth(pc_audio_release_all()) {}
    ~AudioUnlock() { pc_audio_reacquire(depth); }
    AudioUnlock(const AudioUnlock&) = delete;
    AudioUnlock& operator=(const AudioUnlock&) = delete;
    int depth;
};
}  // namespace pc
#endif
