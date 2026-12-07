#pragma once
// PC shim: TWW SDK header layout -> Aurora.
#include <dolphin/mtx.h>
// Includes the original header pulled in:
#include <dolphin/mtx/mtx44.h>
#include <dolphin/mtx/quat.h>
#include <dolphin/types.h>

typedef f32 Mtx23[2][3];
typedef f32 Mtx33[3][3];
typedef const f32 (*CMtxP)[4];
typedef f32 (*MtxP)[4];
typedef f32 (*Mtx3P)[3];
