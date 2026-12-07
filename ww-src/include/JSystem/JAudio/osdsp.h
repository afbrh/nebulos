#ifndef OSDSP_H
#define OSDSP_H

#include "dolphin/dsp.h"

// PC: the DSP driver is stubbed in C (these .c files build as C there), so use C linkage.
#if TARGET_PC && defined(__cplusplus)
extern "C" {
#endif

void DSPAddPriorTask(DSPTaskInfo*);

#if TARGET_PC && defined(__cplusplus)
}
#endif

#endif /* OSDSP_H */
