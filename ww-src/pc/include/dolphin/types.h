#pragma once
// PC shim: Aurora's types.h plus the TWW-only additions from libs/dolphin/include/dolphin/types.h.
#include "../../../extern/aurora/include/dolphin/types.h"

typedef unsigned int uint;

#define READU32_BE(ptr, offset)                                                                    \
    (((u32)ptr[offset] << 24) | ((u32)ptr[offset + 1] << 16) | ((u32)ptr[offset + 2] << 8) |       \
     (u32)ptr[offset + 3])

#ifdef __cplusplus
#include <cstdint>
#else
#include <stdint.h>
#endif

#define FLOAT_MIN (1.175494351e-38f)
#define FLOAT_MAX (3.40282346638528860e+38f)

// TWW places ATTRIBUTE_ALIGN after the declarator (MWCC/GCC style), which MSVC's __declspec(align)
// can't do. TWW's own types.h defines it empty for MSVC; do the same (Aurora's headers don't use it).
#if defined(_MSC_VER) && !defined(__clang__)
#undef ATTRIBUTE_ALIGN
#define ATTRIBUTE_ALIGN(num)
#endif
