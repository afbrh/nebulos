#pragma once
// Force-included into every game translation unit of the PC build (see CMakeLists.txt).
// Recreates the MSL and MWCC extensions the decompiled code relies on, so the original sources
// compile unchanged on a host compiler.

#ifdef __cplusplus
#include <cctype>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#else
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#endif

// MSL's math.h defines M_PI (as a float).
#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

#ifdef __cplusplus
extern "C" {
#endif

// PowerPC float intrinsics. The hardware estimates are replaced by exact results.
static inline double __frsqrte(double x) { return 1.0 / sqrt(x); }
static inline float __fres(float x) { return 1.0f / x; }
static inline double __fabs(double x) { return fabs(x); }
static inline float __fabsf(float x) { return fabsf(x); }

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
namespace std {
// MSL's va_list wrapper. Code does `std::__tag_va_List args; va_start(args.list, fmt);` and passes
// `&args` or `args->list` around.
struct __tag_va_List {
    va_list list;
};

// MSL provides the C99 float functions in namespace std.
using ::acosf;
using ::asinf;
using ::atan2f;
using ::atanf;
using ::ceilf;
using ::cosf;
using ::expf;
using ::fabsf;
using ::floorf;
using ::fmodf;
using ::logf;
using ::powf;
using ::sinf;
using ::sqrtf;
using ::tanf;
using ::tolower;
using ::toupper;
}  // namespace std
#endif

// The GameCube build gets these through precompiled headers; include them for every TU.
#include "global.h"
#include "dolphin/tww_enum_aliases.h"
