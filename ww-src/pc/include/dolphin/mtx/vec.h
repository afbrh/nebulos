#pragma once
// PC shim: TWW SDK header layout -> Aurora.
#include <dolphin/mtx.h>
// Includes the original header pulled in:
#include <dolphin/types.h>

#ifndef TWW_SVEC_DEFINED
#define TWW_SVEC_DEFINED
typedef struct SVec {
    s16 x, y, z;
} SVec;
#endif
