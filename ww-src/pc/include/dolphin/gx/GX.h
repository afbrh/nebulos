#pragma once
// PC shim: TWW SDK header layout -> Aurora.
#include <dolphin/gx.h>
// Includes the original header pulled in:
#include <dolphin/gx/GXAttr.h>
#include <dolphin/gx/GXBump.h>
#include <dolphin/gx/GXDisplayList.h>
#include <dolphin/gx/GXEnum.h>
#include <dolphin/gx/GXFifo.h>
#include <dolphin/gx/GXFrameBuf.h>
#include <dolphin/gx/GXGeometry.h>
#include <dolphin/gx/GXInit.h>
#include <dolphin/gx/GXLight.h>
#include <dolphin/gx/GXMisc.h>
#include <dolphin/gx/GXPerf.h>
#include <dolphin/gx/GXPixel.h>
#include <dolphin/gx/GXStruct.h>
#include <dolphin/gx/GXTev.h>
#include <dolphin/gx/GXTexture.h>
#include <dolphin/gx/GXTransform.h>
#include <dolphin/gx/GXDraw.h>
#include <dolphin/os/OSUtil.h>

// TWW SDK alias (libs/dolphin/include/dolphin/gx/GX.h).
static inline void GXColor4x8(u8 r, u8 g, u8 b, u8 a) { GXColor4u8(r, g, b, a); }
