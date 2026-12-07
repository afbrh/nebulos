#pragma once
// PC shim: TWW SDK header layout -> Aurora.
#include <dolphin/gf.h>
// Includes the original header pulled in:
#include <dolphin/gd/GDBase.h>
#include <dolphin/gf/GFGeometry.h>
#include <dolphin/gf/GFLight.h>
#include <dolphin/gf/GFPixel.h>
#include <dolphin/gf/GFTev.h>
#include <dolphin/gf/GFTransform.h>

// PC: the GF "fast GX" helpers write raw FIFO commands on GameCube. Map the ones the game uses to
// their GX equivalents (Aurora does not implement the GF library). Added by the dact scope.
#ifndef WW_PC_GF_GX_MAP
#define WW_PC_GF_GX_MAP
// GF replaces the whole vertex descriptor (unlisted attributes become GX_NONE), unlike
// GXSetVtxDescv, which only changes the listed ones.
inline void GFSetVtxDescv(GXVtxDescList* list) {
    GXClearVtxDesc();
    GXSetVtxDescv(list);
}
inline void GFSetVtxAttrFmtv(GXVtxFmt fmt, GXVtxAttrFmtList* list) { GXSetVtxAttrFmtv(fmt, list); }
inline void GFSetCullMode(GXCullMode mode) { GXSetCullMode(mode); }
inline void GFSetFog(GXFogType type, f32 startz, f32 endz, f32 nearz, f32 farz, GXColor color) {
    GXSetFog(type, startz, endz, nearz, farz, color);
}
inline void GFBegin(GXPrimitive type, GXVtxFmt fmt, u16 vert_num) { GXBegin(type, fmt, vert_num); }
inline void GFEnd() { GXEnd(); }
inline void GFPosition3f32(f32 x, f32 y, f32 z) { GXPosition3f32(x, y, z); }
inline void GFTexCoord2s16(s16 u, s16 v) { GXTexCoord2s16(u, v); }
inline void GFSetTevColor(GXTevRegID reg, GXColor color) { GXSetTevColor(reg, color); }
inline void GFSetAlphaCompare(GXCompare comp0, u8 ref0, GXAlphaOp op, GXCompare comp1, u8 ref1) {
    GXSetAlphaCompare(comp0, ref0, op, comp1, ref1);
}
inline void GFSetChanMatColor(GXChannelID chan, GXColor color) { GXSetChanMatColor(chan, color); }
inline void GFLoadPosMtxImm(MtxP mtx, u32 id) { GXLoadPosMtxImm(mtx, id); }
inline void GFLoadNrmMtxImm(MtxP mtx, u32 id) { GXLoadNrmMtxImm(mtx, id); }
#endif

// PC: more GF -> GX mappings (added by the dui scope). GFSetArray is not mapped: Aurora's
// GXSetArray needs the array size, so callers use GXSETARRAY under TARGET_PC.
#ifndef WW_PC_GF_GX_MAP2
#define WW_PC_GF_GX_MAP2
inline void GFSetCurrentMtx(u32 pn, u32, u32, u32, u32, u32, u32, u32, u32) { GXSetCurrentMtx(pn); }
inline void GFSetBlendModeEtc(GXBlendMode mode, GXBlendFactor src, GXBlendFactor dst, GXLogicOp op,
                              u8 color_update, u8 alpha_update, u8 dither) {
    GXSetBlendMode(mode, src, dst, op);
    GXSetColorUpdate(color_update);
    GXSetAlphaUpdate(alpha_update);
    GXSetDither(dither);
}
#endif

// PC: GFSetTevColorS10 (declared by Aurora's GFTev.h but not implemented). Added by the act1 scope.
#ifndef WW_PC_GF_GX_MAP3
#define WW_PC_GF_GX_MAP3
inline void GFSetTevColorS10(GXTevRegID reg, GXColorS10 color) { GXSetTevColorS10(reg, color); }
#endif
