// High-level emulation of the JAudio DSP ucode (the GameCube DSP voice mixer), in the spirit of
// Dusklight's DuskDsp (Twilight Princess PC port, CC0), adapted to Wind Waker's older JAudio.
//
// Protocol of the real ucode, as driven by JASystem::TDSP_DACBuffer / TDSPChannel:
//  - DsyncFrame2(subframes, L, R) starts a DSP frame (7 sub-frames of 80 samples at 32 kHz) whose
//    output goes to TDSP_DACBuffer::dsp_buf[writeBuffer] (L in the first half, R in the second).
//  - For each sub-frame the CPU updates the channel structures (TDSPChannel::updateAll) and ends
//    with DSPReleaseHalt2(3); the DSP then mixes that sub-frame and mails 0xF355FF00, which the DSP
//    interrupt handler (TAudioThread::syncDSP) turns into an audio thread message.
// Here DSPReleaseHalt2(3) renders the sub-frame synchronously on the audio thread and posts the
// mail. Channel structures are JASystem::DSPInterface::DSPBuffer (CH_BUF[64]); FX lines (echo
// delay lines) are FXBuffer (FX_BUF[4]). Wave data lives in Aurora's emulated ARAM.
//
// Environment: WWPC_AUDIO_VOLUME=x (master gain, default 1), WWPC_AUDIO_STREAM_GAIN=x (streamed
// music gain, default 4), WWPC_AUDIO_NO_FX=1 (no echo lines),
// WWPC_AUDIO_LOG=1 (voice statistics).
#include "pc/audio.h"

#include "JSystem/JAudio/JASDSPBuf.h"
#include "JSystem/JAudio/JASDSPInterface.h"
#include "JSystem/JAudio/JASDriverIF.h"
#include "JSystem/JAudio/JASDriverTables.h"
#include "JSystem/JAudio/JASRate.h"

#include <dolphin/ar.h>
#include <dolphin/dsp.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>

using JASystem::DSPInterface::DSPBuffer;
using JASystem::DSPInterface::FXBuffer;

namespace {

constexpr int kChannels = 64;
constexpr int kSubframe = 80;  // samples per DSP sub-frame
constexpr int kFxLines = 4;
constexpr u16 kDirectPcm = 33;  // DSPBuffer::field_0x100 for JAInter::StreamLib::Play_DirectPCM
constexpr u32 kSyncMail = 0xF355FF00;  // JAS_DSP_PREFIX << 16 | 0xFF00: "sub-frame done"

// Output buses, indexed like DSPBuffer::setBusConnect's connect_table (1..11, 0 = none).
constexpr u16 kBusAddr[12] = {
    0x0000, 0x0D00, 0x0D60, 0x0DC0, 0x0E20, 0x0E80, 0x0EE0, 0x0CA0, 0x0F40, 0x0FA0, 0x0B00, 0x09A0,
};
constexpr int kBusCount = 12;
constexpr int kBusLeft = 1;     // 0x0D00
constexpr int kBusRight = 2;    // 0x0D60
constexpr int kBusFxLeft = 3;   // 0x0DC0, effect send (default mix config 0x352)
constexpr int kBusFxRight = 4;  // 0x0E20, effect send (default mix config 0x412)
constexpr int kBusCenter = 11;  // 0x09A0, mixed into both sides at -3 dB

int BusIndex(u16 addr) {
    if (addr == 0) {
        return 0;
    }
    for (int i = 1; i < kBusCount; i++) {
        if (kBusAddr[i] == addr) {
            return i;
        }
    }
    return 0;
}

struct ChannelState {
    bool done;         // finished (reported to the CPU), waiting for a new playStart
    bool ended;        // source ran out this sub-frame
    bool invalid;      // bad format/address: play silence until the next playStart
    // Wave source
    u32 pos;           // next sample to decode, relative to the wave address (+ skew)
    // ADPCM started at an offset (setWaveInfo): the block-aligned wave address it decodes from,
    // and the samples from there to the offset (positions and loop points are shifted by it).
    u32 base;
    u32 skew;
    // WWPC_AUDIO_SEAM_CHECK: the last sample before a loop restart, to compare with the next one.
    bool seamPending;
    s16 seamBefore;
    s16 hist1, hist2;  // ADPCM predictor history
    // Linear resampler
    f32 frac;
    f32 s0, s1;
    bool primed;
    // Oscillator
    u16 oscPhase;
    // Volume ramps (NaN = take the channel's current volume on the first render)
    f32 prevVol[6];
    f32 prevAutoL, prevAutoR, prevAutoFx;
    // IIR (biquad) state
    f32 biqIn1, biqIn2, biqOut1, biqOut2;
};

struct FxLineState {
    s16* buffer;   // FXBuffer::field_0x4 the ring was built for
    int blocks;    // delay length in sub-frames
    int writeBlock;
    f32* ring;     // blocks * kSubframe samples
    f32 hist[8];   // FIR history of the delayed signal
};

ChannelState sChan[kChannels];
FxLineState sFx[kFxLines];

void (*sDspCallback)(void*) = nullptr;
std::mutex sMailMutex;
u32 sMail[16];
int sMailRead = 0;
int sMailCount = 0;

bool sFrameActive = false;
u32 sFrameSubframes = 0;
u32 sFrameIndex = 0;

bool sSettingsRead = false;
f32 sMasterVolume = 1.0f;
bool sNoFx = false;
f32 sStreamGain = 4.0f;  // relative to Q15; tuned by ear against the sequenced music
bool sLog = false;
u32 sStatFrames = 0;
u32 sStatVoices = 0;
f32 sStatPeak = 0.0f;
f32 sStatStreamPeak = 0.0f;
u32 sStatStreamVol = 0;
u32 sWarnings = 0;

void ReadSettings() {
    if (sSettingsRead) {
        return;
    }
    sSettingsRead = true;
    if (const char* v = std::getenv("WWPC_AUDIO_VOLUME")) {
        f32 f = (f32)std::atof(v);
        if (f >= 0.0f && f <= 8.0f) {
            sMasterVolume = f;
        }
    }
    if (const char* v = std::getenv("WWPC_AUDIO_STREAM_GAIN")) {
        f32 f = (f32)std::atof(v);
        if (f > 0.0f && f <= 16.0f) {
            sStreamGain = f;
        }
    }
    const char* fx = std::getenv("WWPC_AUDIO_NO_FX");
    sNoFx = fx != nullptr && fx[0] != '\0' && fx[0] != '0';
    const char* log = std::getenv("WWPC_AUDIO_LOG");
    sLog = log != nullptr && log[0] != '\0' && log[0] != '0';
}

void Warn(const char* what, int ch, u32 a, u32 b) {
    if (sWarnings < 32) {
        sWarnings++;
        std::fprintf(stderr, "[audio] DSP: %s (channel %d, %x, %x)\n", what, ch, a, b);
    }
}

void PostMail(u32 mail) {
    std::lock_guard lock(sMailMutex);
    if (sMailCount < (int)(sizeof(sMail) / sizeof(sMail[0]))) {
        sMail[(sMailRead + sMailCount) % 16] = mail;
        sMailCount++;
    }
}

inline f32 Clamp1(f32 v) {
    return v < -1.0f ? -1.0f : (v > 1.0f ? 1.0f : v);
}

inline s16 Clamp16(s32 v) {
    return v < -0x8000 ? -0x8000 : (v > 0x7FFF ? 0x7FFF : (s16)v);
}

inline u16* MixerConfig(DSPBuffer& ch, int i) {
    return &ch.field_0x10[0][0] + i * 4;
}

void ResetChannel(DSPBuffer& ch, ChannelState& st) {
    std::memset(&st, 0, sizeof(st));
    for (f32& v : st.prevVol) {
        v = NAN;
    }
    st.prevAutoL = st.prevAutoR = st.prevAutoFx = NAN;
    // ADPCM: setWaveInfo already moved the wave address and the loop points to the start offset.
    // PCM: the start offset is a sample position.
    if (ch.field_0x100 == kDirectPcm) {
        st.pos = 0;
        ch.field_0x6c = ch.field_0x114 & 0xFFFF0000;
    } else if (ch.field_0x64 == 1) {
        st.pos = (u32)ch.field_0x68;
    } else {
        st.base = (u32)ch.field_0x118;
        const u32 start = (u32)ch.field_0x68;
        const u32 bpb = ch.field_0x100;
        if (start != 0 && ch.field_0x64 == 16 && bpb != 0) {
            // setWaveInfo moved the wave address by start * bytes per block / 16, which is not a
            // block boundary when the start isn't a multiple of 16: decode from the block holding
            // the start and drop the samples before it (as the loop restart below).
            st.base = (u32)ch.field_0x118 - ((start * bpb) >> 4) + (start / 16) * bpb;
            st.skew = start % 16;
        }
        if (start != 0 && ch.field_0x102 != 0) {
            // Starting at the loop point: the loop's predictor state applies (to its block).
            st.hist1 = ch.field_0x104;
            st.hist2 = ch.field_0x106;
        }
    }
}

s16 NextSample(DSPBuffer& ch, ChannelState& st, int chIndex);

// WWPC_AUDIO_SEAM_CHECK=1 (diagnostics): an ADPCM loop's restart should continue the waveform; a
// jump means its decoding state is wrong there (audible as a click per pass, choppy if short).
void CheckSeam(const DSPBuffer& ch, const ChannelState& st, s16 after) {
    static const bool s_on = std::getenv("WWPC_AUDIO_SEAM_CHECK") != nullptr;
    if (!s_on) return;
    static u32 s_seams = 0, s_bad = 0;
    s_seams++;
    const int jump = std::abs((int)after - (int)st.seamBefore);
    if (jump > 12000) {
        s_bad++;
        if (s_bad <= 40) {
            std::fprintf(stderr, "[audio] seam jump %d: wave %x loop %u end %u skew %u (%u of %u seams bad)\n", jump,
                         (unsigned)ch.field_0x118, (unsigned)ch.field_0x110, (unsigned)ch.field_0x114, st.skew, s_bad,
                         s_seams);
        }
    }
    if (s_seams % 2000 == 0) {
        std::fprintf(stderr, "[audio] seams: %u, bad %u\n", s_seams, s_bad);
    }
}

// Drops the samples between the block start and the start offset (see ResetChannel).
void SkipToStart(DSPBuffer& ch, ChannelState& st, int chIndex) {
    while (st.pos < st.skew && !st.ended && !st.invalid) {
        NextSample(ch, st, chIndex);
    }
}

// Direct PCM (streams): host-endian s16 ring buffer in main RAM written by the CPU.
// field_0x110 = ring start, field_0x114 = ring length << 16, field_0x74 = samples left (or ~0 to
// loop forever); the DSP reports (ring length - read position) << 16 in field_0x6c.
s16 NextDirectSample(DSPBuffer& ch, ChannelState& st) {
    const u32 len = ch.field_0x114 >> 16;
    const s16* ring = reinterpret_cast<const s16*>(ch.field_0x110);
    if (ring == nullptr || len == 0) {
        st.ended = true;
        return 0;
    }
    if (ch.field_0x74 != 0xFFFFFFFF) {
        if (ch.field_0x74 == 0) {
            st.ended = true;
            return 0;
        }
        ch.field_0x74--;
    }
    if (st.pos >= len) {
        st.pos = 0;
    }
    return ring[st.pos++];
}

// Decodes the next source sample of a wave channel. Sets st.ended when a one-shot runs out.
s16 NextSample(DSPBuffer& ch, ChannelState& st, int chIndex) {
    if (ch.field_0x100 == kDirectPcm) {
        return NextDirectSample(ch, st);
    }
    const u32 end = ch.field_0x114 + st.skew;
    if (st.pos >= end) {
        if (ch.field_0x102 != 0 && (u32)ch.field_0x110 + st.skew < end) {
            // The loop's predictor history (yn1, yn2) belongs to the start of the ADPCM block that
            // holds the loop point: decode from there and drop the samples before the loop point
            // (as Dusklight's DuskDsp). Starting at the loop point itself with that history made a
            // jump at every pass: short loops (the Wind Waker's choir, 65 ms) sounded choppy.
            const u32 loopStart = (u32)ch.field_0x110 + st.skew;
            const u32 spb = ch.field_0x64;
            st.seamBefore = st.hist1;
            st.hist1 = ch.field_0x104;
            st.hist2 = ch.field_0x106;
            if (spb == 16) {
                st.pos = loopStart - loopStart % 16;
                while (st.pos < loopStart && !st.ended && !st.invalid) {
                    NextSample(ch, st, chIndex);
                }
            } else {
                st.pos = loopStart;
            }
            st.seamPending = spb == 16;
        } else {
            st.ended = true;
            return 0;
        }
    }

    const u8* aram = static_cast<const u8*>(ARGetStorageAddress());
    const u32 aramSize = ARGetSize();
    const u32 base = ch.field_0x64 == 16 ? st.base : (u32)ch.field_0x118;
    const u32 spb = ch.field_0x64;
    const u32 bpb = ch.field_0x100;
    const u32 p = st.pos++;

    if (spb == 16 && (bpb == 9 || bpb == 5)) {
        const u32 frameAddr = base + (p / 16) * bpb;
        if (aram == nullptr || frameAddr + bpb > aramSize) {
            Warn("ADPCM read outside ARAM", chIndex, base, p);
            st.invalid = true;
            st.ended = true;
            return 0;
        }
        const u8* f = aram + frameAddr;
        const u32 j = p % 16;
        const s32 scale = 1 << (f[0] >> 4);
        const u32 idx = f[0] & 0xF;
        const s16 c0 = (s16)JASystem::DSPInterface::DSPADPCM_FILTER[idx * 2 + 0];
        const s16 c1 = (s16)JASystem::DSPInterface::DSPADPCM_FILTER[idx * 2 + 1];
        s32 delta;
        if (bpb == 9) {
            const u8 b = f[1 + j / 2];
            s32 nib = (j & 1) ? (b & 0xF) : (b >> 4);
            if (nib >= 8) {
                nib -= 16;
            }
            delta = (nib * scale) << 11;
        } else {
            // ADPCM2: 2-bit codes, treated as the top bits of a 4-bit nibble.
            const u8 b = f[1 + j / 4];
            s32 code = (b >> (6 - 2 * (j % 4))) & 3;
            if (code >= 2) {
                code -= 4;
            }
            delta = (code * scale) << 13;
        }
        const s16 s = Clamp16((delta + c0 * st.hist1 + c1 * st.hist2) >> 11);
        if (st.seamPending) {
            st.seamPending = false;
            CheckSeam(ch, st, s);
        }
        st.hist2 = st.hist1;
        st.hist1 = s;
        return s;
    }
    if (spb == 1 && bpb == 16) {
        const u32 addr = base + p * 2;
        if (aram == nullptr || addr + 2 > aramSize) {
            Warn("PCM16 read outside ARAM", chIndex, base, p);
            st.invalid = true;
            st.ended = true;
            return 0;
        }
        return (s16)((aram[addr] << 8) | aram[addr + 1]);
    }
    if (spb == 1 && bpb == 8) {
        const u32 addr = base + p;
        if (aram == nullptr || addr + 1 > aramSize) {
            Warn("PCM8 read outside ARAM", chIndex, base, p);
            st.invalid = true;
            st.ended = true;
            return 0;
        }
        return (s16)((s8)aram[addr] << 8);
    }
    Warn("unsupported wave format", chIndex, spb, bpb);
    st.invalid = true;
    st.ended = true;
    return 0;
}

void RenderWave(DSPBuffer& ch, ChannelState& st, int chIndex, f32* out) {
    const f32 step = (f32)ch.field_0x4 / 4096.0f;
    if (!st.primed) {
        st.primed = true;
        SkipToStart(ch, st, chIndex);
        st.s0 = NextSample(ch, st, chIndex) / 32768.0f;
        st.s1 = NextSample(ch, st, chIndex) / 32768.0f;
        st.frac = 0.0f;
    }
    for (int i = 0; i < kSubframe; i++) {
        out[i] = st.s0 + (st.s1 - st.s0) * st.frac;
        st.frac += step;
        while (st.frac >= 1.0f) {
            st.frac -= 1.0f;
            st.s0 = st.s1;
            st.s1 = st.ended ? 0.0f : NextSample(ch, st, chIndex) / 32768.0f;
        }
    }
}

// Oscillator voices (DSPBuffer::setOscInfo); waveform shapes after Dusklight's DuskDsp.
s16 sEvolvingHarmonic[64];

void UpdateEvolvingHarmonic() {
    static bool init = false;
    if (!init) {
        sEvolvingHarmonic[62] = 8191;
        sEvolvingHarmonic[63] = 16383;
        init = true;
    }
    u32 prev2 = (u32)sEvolvingHarmonic[62];
    u32 prev1 = (u32)sEvolvingHarmonic[63];
    for (int i = 0; i < 64; i += 2) {
        u32 cur = (u32)sEvolvingHarmonic[i];
        sEvolvingHarmonic[i] = (s16)((s32)(prev2 * prev1 - (cur << 16)) >> 16);
        prev2 = prev1;
        prev1 = cur;
        cur = (u32)sEvolvingHarmonic[i + 1];
        sEvolvingHarmonic[i + 1] = (s16)((s32)(2u * (prev2 * prev1 + (cur << 16))) >> 16);
        prev2 = prev1;
        prev1 = cur;
    }
}

void RenderOsc(DSPBuffer& ch, ChannelState& st, f32* out) {
    const u16 inc = (u16)(ch.field_0x4 >> 1);
    const u16 type = ch.field_0x100;
    for (int i = 0; i < kSubframe; i++) {
        const u16 ph = st.oscPhase;
        f32 s;
        switch (type) {
        case 0:  // square, 50%
            s = ph < 0x8000u ? 0.5f : -0.5f;
            break;
        case 3:  // square, 25%
            s = ph < 0x4000u ? 0.5f : -0.5f;
            break;
        case 1:   // saw
        case 12:  // evolving ramp
            s = (f32)(s16)ph / 32768.0f;
            break;
        case 4:  // triangle
            s = 0.5f - std::fabs((f32)(s16)ph / 32768.0f);
            break;
        case 7:
        case 10:  // sine
            s = std::sin((f32)ph * (6.28318530718f / 65536.0f)) * 0.5f;
            break;
        case 11:  // evolving harmonic
            s = sEvolvingHarmonic[ph >> 10] / 32768.0f;
            break;
        default:
            s = 0.0f;
            break;
        }
        out[i] = s;
        st.oscPhase = (u16)(ph + inc);
    }
}

// IIR part of the channel filter (DSPBuffer::setIIRFilterParam), as reconstructed by Dusklight:
// out[n] = b1*in[n-1] + b2*in[n-2] + a1*out[n-1] + a2*out[n-2], Q15 coefficients.
void ApplyIir(DSPBuffer& ch, ChannelState& st, f32* buf) {
    if ((ch.field_0x108 & 0x20) == 0) {
        return;
    }
    const f32 b1 = ch.field_0x148[0] / 32768.0f;
    const f32 b2 = ch.field_0x148[1] / 32768.0f;
    const f32 a1 = ch.field_0x148[2] / 32768.0f;
    const f32 a2 = ch.field_0x148[3] / 32768.0f;
    for (int i = 0; i < kSubframe; i++) {
        const f32 o = Clamp1(b1 * st.biqIn1 + b2 * st.biqIn2 + a1 * st.biqOut1 + a2 * st.biqOut2);
        st.biqIn2 = st.biqIn1;
        st.biqIn1 = buf[i];
        st.biqOut2 = st.biqOut1;
        st.biqOut1 = o;
        buf[i] = o;
    }
}

void MixRamp(f32* bus, const f32* src, f32 from, f32 to) {
    if (from == to) {
        if (from == 0.0f) {
            return;
        }
        for (int i = 0; i < kSubframe; i++) {
            bus[i] += src[i] * from;
        }
    } else {
        const f32 d = (to - from) / kSubframe;
        for (int i = 0; i < kSubframe; i++) {
            bus[i] += src[i] * (from + d * i);
        }
    }
}

void MixChannel(DSPBuffer& ch, ChannelState& st, const f32* src, f32 (*bus)[kSubframe]) {
    if (ch.field_0x58 != 0) {
        // Auto mixer: volume, pan, dolby, effect send (setAutoMixer).
        const f32 level = JASystem::Driver::MAX_AUTOMIXERLEVEL ? (f32)JASystem::Driver::MAX_AUTOMIXERLEVEL : 32767.0f;
        const f32 vol = ch.field_0x56 / level;
        const f32 pan = std::min((ch.field_0x50 >> 8) / 127.0f, 1.0f);
        const f32 fx = std::min((ch.field_0x52 >> 8) / 127.0f, 1.0f);
        const f32 l = vol * std::sin((1.0f - pan) * 1.57079632679f);
        const f32 r = vol * std::sin(pan * 1.57079632679f);
        const f32 fxs = std::sin(fx * 1.57079632679f);
        if (std::isnan(st.prevAutoL)) {
            const f32 init = ch.field_0x54 / level;
            st.prevAutoL = init * std::sin((1.0f - pan) * 1.57079632679f);
            st.prevAutoR = init * std::sin(pan * 1.57079632679f);
            st.prevAutoFx = fxs;
        }
        MixRamp(bus[kBusLeft], src, st.prevAutoL, l);
        MixRamp(bus[kBusRight], src, st.prevAutoR, r);
        MixRamp(bus[kBusFxLeft], src, st.prevAutoL * st.prevAutoFx, l * fxs);
        MixRamp(bus[kBusFxRight], src, st.prevAutoR * st.prevAutoFx, r * fxs);
        st.prevAutoL = l;
        st.prevAutoR = r;
        st.prevAutoFx = fxs;
        ch.field_0x54 = ch.field_0x56;
        return;
    }

    // Mixer: up to 6 (bus, target volume, current volume) slots (setBusConnect/setMixerVolume).
    // Streams set Q15 volumes directly (and rely on the DSP output gain, DsetMixerLevel ~6x, to be
    // loud enough); voices are scaled to the driver's channel level.
    const f32 level = ch.field_0x100 == kDirectPcm ? 32768.0f / sStreamGain
                      : JASystem::Driver::MAX_MIXERLEVEL ? (f32)JASystem::Driver::MAX_MIXERLEVEL
                                                         : 16383.0f;
    for (int i = 0; i < 6; i++) {
        u16* cfg = MixerConfig(ch, i);
        const int b = BusIndex(cfg[0]);
        const f32 target = (s16)cfg[1] / level;
        if (std::isnan(st.prevVol[i])) {
            st.prevVol[i] = (s16)cfg[2] / level;
        }
        if (b != 0) {
            MixRamp(bus[b], src, st.prevVol[i], target);
        }
        st.prevVol[i] = target;
        cfg[2] = cfg[1];  // the DSP reports the volume it reached
    }
}

void RenderChannel(int index, f32 (*bus)[kSubframe]) {
    DSPBuffer& ch = JASystem::DSPInterface::CH_BUF[index];
    ChannelState& st = sChan[index];
    if (ch.field_0x0 == 0) {
        return;
    }
    if (ch.field_0x8 != 0) {  // playStart
        ch.field_0x8 = 0;
        ResetChannel(ch, st);
        if (sLog && ch.field_0x100 == kDirectPcm) {
            const u16* c0 = MixerConfig(ch, 0);
            const u16* c1 = MixerConfig(ch, 1);
            std::fprintf(stderr,
                         "[audio] DSP: stream voice %d: ring %p len %u remain %x pitch %x vol %x/%x %x/%x pause %u\n",
                         index, (void*)ch.field_0x110, ch.field_0x114 >> 16, ch.field_0x74, ch.field_0x4,
                         c0[0], c0[1], c1[0], c1[1], ch.field_0xc);
        }
    }
    if (st.done) {
        return;
    }
    if (ch.field_0x10a != 0) {  // TDSPChannel::forceStop
        ch.field_0x2 = 1;
        st.done = true;
        return;
    }
    if (ch.field_0xc != 0) {  // paused
        return;
    }

    f32 src[kSubframe];
    if (ch.field_0x118 == 0) {
        RenderOsc(ch, st, src);
    } else if (st.invalid) {
        return;
    } else {
        RenderWave(ch, st, index, src);
    }
    if (ch.field_0x100 == kDirectPcm) {
        const u32 len = ch.field_0x114 >> 16;
        ch.field_0x6c = (len - std::min(st.pos, len)) << 16;
    }
    ApplyIir(ch, st, src);
    MixChannel(ch, st, src, bus);
    sStatVoices++;
    if (ch.field_0x100 == kDirectPcm) {
        for (int i = 0; i < kSubframe; i++) {
            sStatStreamPeak = std::max(sStatStreamPeak, std::fabs(src[i]));
        }
        sStatStreamVol = std::max<u32>(sStatStreamVol, std::max(MixerConfig(ch, 0)[1], MixerConfig(ch, 1)[1]));
    }

    if (st.ended) {
        ch.field_0x2 = 1;  // tells TDSPChannel::updateAll the voice finished
        st.done = true;
    }
}

// FX lines: an echo of FXBuffer::field_0x2 sub-frames. The input bus (field_0x8, gain field_0xa)
// feeds a delay line whose output goes through the 8-tap FIR (field_0x10) to the output bus
// (field_0xc, gain field_0xe).
void RenderFx(f32 (*bus)[kSubframe]) {
    if (JASystem::DSPInterface::FX_BUF == nullptr) {
        return;
    }
    for (int l = 0; l < kFxLines; l++) {
        FXBuffer& fx = JASystem::DSPInterface::FX_BUF[l];
        FxLineState& st = sFx[l];
        const int blocks = fx.field_0x2;
        if (sNoFx || fx.field_0x0 == 0 || fx.field_0x4 == nullptr || blocks <= 0 || blocks > 256) {
            if (st.ring != nullptr) {
                delete[] st.ring;
                st = {};
            }
            continue;
        }
        if (st.ring == nullptr || st.buffer != fx.field_0x4 || st.blocks != blocks) {
            delete[] st.ring;
            st = {};
            st.buffer = fx.field_0x4;
            st.blocks = blocks;
            st.ring = new f32[blocks * kSubframe]();
        }
        const int in = BusIndex((u16)fx.field_0x8);
        const int out = BusIndex((u16)fx.field_0xc);
        const f32 inGain = fx.field_0xa / 32768.0f;
        const f32 outGain = fx.field_0xe / 32768.0f;
        f32* block = st.ring + st.writeBlock * kSubframe;
        if (out != 0) {
            for (int i = 0; i < kSubframe; i++) {
                for (int k = 7; k > 0; k--) {
                    st.hist[k] = st.hist[k - 1];
                }
                st.hist[0] = block[i];
                f32 y = 0.0f;
                for (int k = 0; k < 8; k++) {
                    y += st.hist[k] * (fx.field_0x10[k] / 32768.0f);
                }
                bus[out][i] += y * outGain;
            }
        }
        for (int i = 0; i < kSubframe; i++) {
            // Clamped so that a misread feedback setup can't run away.
            block[i] = in != 0 ? std::clamp(bus[in][i] * inGain, -2.0f, 2.0f) : 0.0f;
        }
        st.writeBlock = (st.writeBlock + 1) % blocks;
    }
}

void RenderSubframe(u32 subframe) {
    ReadSettings();
    if (JASystem::DSPInterface::CH_BUF == nullptr || JASystem::TDSP_DACBuffer::dsp_buf == nullptr) {
        return;
    }
    const u32 frameSamples = JASystem::Kernel::getFrameSamples();
    if ((subframe + 1) * kSubframe > frameSamples) {
        return;
    }
    s16* out = JASystem::TDSP_DACBuffer::dsp_buf[JASystem::TDSP_DACBuffer::writeBuffer];
    if (out == nullptr) {
        return;
    }

    static f32 bus[kBusCount][kSubframe];
    std::memset(bus, 0, sizeof(bus));
    UpdateEvolvingHarmonic();
    for (int i = 0; i < kChannels; i++) {
        RenderChannel(i, bus);
    }
    RenderFx(bus);

    s16* outL = out + subframe * kSubframe;
    s16* outR = out + frameSamples + subframe * kSubframe;
    for (int i = 0; i < kSubframe; i++) {
        const f32 c = bus[kBusCenter][i] * 0.70710678f;
        const f32 l = (bus[kBusLeft][i] + c) * sMasterVolume;
        const f32 r = (bus[kBusRight][i] + c) * sMasterVolume;
        sStatPeak = std::max(sStatPeak, std::max(std::fabs(l), std::fabs(r)));
        outL[i] = Clamp16((s32)std::lrint(l * 32767.0f));
        outR[i] = Clamp16((s32)std::lrint(r * 32767.0f));
    }

    if (sLog && ++sStatFrames >= 400 * 5) {  // ~5 s of sub-frames
        std::fprintf(stderr, "[audio] DSP: %.1f voices on average, peak %.2f, stream source peak %.2f vol %x\n",
                     (f32)sStatVoices / sStatFrames, sStatPeak, sStatStreamPeak, sStatStreamVol);
        sStatStreamPeak = 0.0f;
        sStatStreamVol = 0;
        sStatFrames = sStatVoices = 0;
        sStatPeak = 0.0f;
    }
}

}  // namespace

extern "C" {

void pc_dsp_boot(void (*callback)(void*)) {
    sDspCallback = callback;
}

void pc_dsp_sync_frame(u32 subframes) {
    sFrameActive = true;
    sFrameSubframes = subframes;
    sFrameIndex = 0;
}

void pc_dsp_release_halt(u32 group) {
    if (group != 3 || !sFrameActive) {
        return;
    }
    if (sFrameIndex < sFrameSubframes) {
        RenderSubframe(sFrameIndex);
    }
    sFrameIndex++;
    if (sFrameIndex >= sFrameSubframes) {
        sFrameActive = false;
    }
    PostMail(kSyncMail);
    if (sDspCallback != nullptr) {
        sDspCallback(nullptr);  // the DSP interrupt
    }
}

u32 DSPCheckMailFromDSP(void) {
    std::lock_guard lock(sMailMutex);
    return sMailCount != 0 ? 0x8000 : 0;
}

u32 DSPReadMailFromDSP(void) {
    std::lock_guard lock(sMailMutex);
    if (sMailCount == 0) {
        return 0;
    }
    const u32 mail = sMail[sMailRead];
    sMailRead = (sMailRead + 1) % 16;
    sMailCount--;
    return mail;
}

}  // extern "C"
