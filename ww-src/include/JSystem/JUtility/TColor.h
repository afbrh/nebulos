#ifndef TCOLOR_H
#define TCOLOR_H

#include "dolphin/gx/GXStruct.h"

namespace JUtility {
struct TColor : public GXColor {
    TColor(u8 r, u8 g, u8 b, u8 a) { set(r, g, b, a); }
    TColor() { set(0xffffffff); }
    TColor(u32 u32Color) { set(u32Color); }
    TColor(GXColor color) { set(color); }

    // TColor(const TColor& other) { set(other.toUInt32()); }
    TColor& operator=(const TColor& other) {
        GXColor::operator=(other);
        return *this;
    }

    operator u32() const { return toUInt32(); }
#if TARGET_PC
    // 0xRRGGBBAA regardless of host byte order (the GameCube reads the bytes as a big-endian u32).
    u32 toUInt32() const { return ((u32)r << 24) | ((u32)g << 16) | ((u32)b << 8) | (u32)a; }
#else
    u32 toUInt32() const { return *(u32*)&r; }
#endif

    void set(u8 cR, u8 cG, u8 cB, u8 cA) {
        r = cR;
        g = cG;
        b = cB;
        a = cA;
    }

#if TARGET_PC
    void set(u32 u32Color) {
        r = (u8)(u32Color >> 24);
        g = (u8)(u32Color >> 16);
        b = (u8)(u32Color >> 8);
        a = (u8)u32Color;
    }
#else
    void set(u32 u32Color) { *(u32*)&r = u32Color; }
#endif
    void set(GXColor gxColor) {
        GXColor* temp = this;
        *temp = gxColor;
    }
};
}  // namespace JUtility

#endif
