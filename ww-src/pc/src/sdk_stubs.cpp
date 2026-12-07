// Dolphin SDK functions the game calls that Aurora doesn't implement. They report "no hardware"
// (no Game Boy Advance, no DVD audio streaming, no DSP mail) so the game takes its normal fallback
// paths.
#include <dolphin/ai.h>
#include <dolphin/ar.h>
#include <dolphin/dsp.h>
#include <dolphin/gba.h>
#include <dolphin/gx.h>
#include <dolphin/os.h>

#include <cstdlib>
#include <cstring>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

extern "C" {

// --- Game Boy Advance link cable: never connected. ---
void GBAInit(void) {}
s32 GBAGetStatus(s32 chan, u8* status) {
    if (status != NULL) {
        *status = 0;
    }
    return GBA_NOT_READY;
}
s32 GBAGetProcessStatus(s32 chan, u8* percentp) {
    if (percentp != NULL) {
        *percentp = 0;
    }
    return GBA_NOT_READY;
}
s32 GBAReset(s32 chan, u8* status) { return GBAGetStatus(chan, status); }
s32 GBARead(s32 chan, u8* dst, u8* status) { return GBAGetStatus(chan, status); }
s32 GBAWrite(s32 chan, u8* src, u8* status) { return GBAGetStatus(chan, status); }
s32 GBAJoyBoot(s32 chan, s32 palette_color, s32 palette_speed, u8* programp, s32 length,
               u8* status) {
    return GBAGetStatus(chan, status);
}

// --- DVD audio streaming (AI stream): not supported, the stream stays stopped. ---
void AIResetStreamSampleCount(void) {}
void AISetStreamPlayState(u32 state) {}
void AISetStreamSampleRate(u32 rate) {}
void AISetStreamVolLeft(u8 vol) {}
void AISetStreamVolRight(u8 vol) {}

// --- ARAM: Aurora's ARAM is a host buffer addressed from 0. Like the real SDK, the user area
// starts after the 16 KB the OS reserves (ARInit returns the same 0x4000); JAudio's ARAM heap
// starts there, and a wave at ARAM address 0 would read as "not loaded". ---
u32 ARGetBaseAddress(void) { return 0x4000; }

// The DSP mailbox (DSPCheckMailFromDSP, DSPReadMailFromDSP) is emulated in pc/src/audio/pc_dsp.cpp.

// --- CPU access to the EFB: not available with a GPU renderer. ---
void GXPokeAlphaRead(GXAlphaReadMode mode) {}
void GXPeekARGB(u16 x, u16 y, u32* color) {
    if (color != NULL) {
        *color = 0;
    }
}

// --- Console language (SRAM on the GameCube). ---
// WWPC_LANGUAGE=en/de/fr/es/it overrides; otherwise follow the Windows UI language.
u8 OSGetLanguage(void) {
    const char* env = std::getenv("WWPC_LANGUAGE");
    if (env != NULL) {
        if (!std::strncmp(env, "de", 2)) return OS_LANGUAGE_GERMAN;
        if (!std::strncmp(env, "fr", 2)) return OS_LANGUAGE_FRENCH;
        if (!std::strncmp(env, "es", 2)) return OS_LANGUAGE_SPANISH;
        if (!std::strncmp(env, "it", 2)) return OS_LANGUAGE_ITALIAN;
        return OS_LANGUAGE_ENGLISH;
    }
#ifdef _WIN32
    switch (PRIMARYLANGID(GetUserDefaultUILanguage())) {
    case LANG_GERMAN:
        return OS_LANGUAGE_GERMAN;
    case LANG_FRENCH:
        return OS_LANGUAGE_FRENCH;
    case LANG_SPANISH:
        return OS_LANGUAGE_SPANISH;
    case LANG_ITALIAN:
        return OS_LANGUAGE_ITALIAN;
    default:
        break;
    }
#endif
    return OS_LANGUAGE_ENGLISH;
}

}  // extern "C"
