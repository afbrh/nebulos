#ifndef DSPTASK_H
#define DSPTASK_H

#include "dolphin/dsp.h"

// PC: the DSP driver is stubbed in C (these .c files build as C there), so use C linkage.
#if TARGET_PC && defined(__cplusplus)
extern "C" {
#endif

void DspHandShake(void*);
void DspBoot(DSPCallback);
int DSPSendCommands2(u32*, u32, void (*)(u16));
void DspInitWork();
int DspStartWork(u32, void (*)(u16));
void DspFinishWork(u16);

#if TARGET_PC && defined(__cplusplus)
}
#endif

#endif /* DSPTASK_H */
