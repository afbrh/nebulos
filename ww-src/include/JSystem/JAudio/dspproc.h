#ifndef DSPPROC_H
#define DSPPROC_H

#include "dolphin/types.h"

// PC: the DSP driver is stubbed in C (these .c files build as C there), so use C linkage.
#if TARGET_PC && defined(__cplusplus)
extern "C" {
#endif

void DSPReleaseHalt2(u32);
void DSPReleaseHalt();
void setup_callback(u16);
void DsetupTable(u32, u32, u32, u32, u32);
void DsetMixerLevel(f32);
void DsyncFrame(u32, u32, u32);
void dummy_callback(u16);
void DsetDolbyDelay(u32, u16);

#if TARGET_PC && defined(__cplusplus)
}
#endif

#endif /* DSPPROC_H */
