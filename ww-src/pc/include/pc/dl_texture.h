// PC: texture setup for material display lists generated from dtk assets.
//
// The original material DLs load the texture with BP registers (SETMODE0/SETIMAGE0/SETIMAGE3).
// SETIMAGE3 holds a 24-bit physical address, which cannot encode a host pointer (see
// pc/asset_begin.h, IMAGE_ADDR is 0 on PC), and Aurora binds textures through GXLoadTexObj.
// PcDLTexture decodes the mode/format registers of the DL once and loads the texture with GX
// calls instead. Call load() right after GXCallDisplayList(matDL, ...).
#pragma once

#if TARGET_PC

#include <dolphin/gx.h>

struct PcDLTexture {
    GXTexObj mObj;
    GXTexMapID mMapID;
    bool mInit;

    void load(const u8* dl, u32 dlSize, const void* image) {
        if (dl == NULL || image == NULL) {
            return;
        }
        if (!mInit) {
            mInit = init(dl, dlSize, image);
            if (!mInit) {
                return;
            }
        }
        GXLoadTexObj(&mObj, mMapID);
    }

private:
    static int texMapOf(u8 reg, u8 base0, u8 base1) {
        if (reg >= base0 && reg < base0 + 4) {
            return reg - base0;
        }
        if (reg >= base1 && reg < base1 + 4) {
            return reg - base1 + 4;
        }
        return -1;
    }

    bool init(const u8* dl, u32 dlSize, const void* image) {
        u32 mode0 = 0;
        u32 image0 = 0;
        int mapID = -1;
        bool haveMode = false;
        bool haveImage = false;

        u32 pos = 0;
        while (pos < dlSize) {
            u8 cmd = dl[pos];
            if (cmd == 0x61) {  // GX_LOAD_BP_REG
                if (pos + 5 > dlSize) {
                    break;
                }
                u8 reg = dl[pos + 1];
                u32 value = ((u32)dl[pos + 2] << 16) | ((u32)dl[pos + 3] << 8) | dl[pos + 4];
                int id = texMapOf(reg, 0x80, 0xA0);
                if (id >= 0 && !haveMode) {
                    mode0 = value;
                    haveMode = true;
                    mapID = id;
                }
                id = texMapOf(reg, 0x88, 0xA8);
                if (id >= 0 && !haveImage) {
                    image0 = value;
                    haveImage = true;
                    mapID = id;
                }
                pos += 5;
            } else if (cmd == 0x10) {  // GX_LOAD_XF_REG
                if (pos + 5 > dlSize) {
                    break;
                }
                u32 count = (((u32)dl[pos + 1] << 8) | dl[pos + 2]) + 1;
                pos += 5 + count * 4;
            } else if (cmd == 0x08) {  // GX_LOAD_CP_REG
                pos += 6;
            } else if (cmd == 0x00) {  // GX_NOP (padding)
                pos += 1;
            } else {
                break;
            }
        }

        if (!haveImage || mapID < 0) {
            return false;
        }

        u16 width = (u16)((image0 & 0x3FF) + 1);
        u16 height = (u16)(((image0 >> 10) & 0x3FF) + 1);
        GXTexFmt format = (GXTexFmt)((image0 >> 20) & 0xF);
        GXTexWrapMode wrapS = (GXTexWrapMode)(mode0 & 3);
        GXTexWrapMode wrapT = (GXTexWrapMode)((mode0 >> 2) & 3);
        GXTexFilter magFilt = (mode0 >> 4) & 1 ? GX_LINEAR : GX_NEAR;
        // Hardware min filter encoding -> GXTexFilter.
        static const GXTexFilter s_minFilt[8] = {
            GX_NEAR, GX_NEAR_MIP_NEAR, GX_NEAR_MIP_LIN, GX_NEAR,
            GX_LINEAR, GX_LIN_MIP_NEAR, GX_LIN_MIP_LIN, GX_LINEAR,
        };
        GXTexFilter minFilt = s_minFilt[(mode0 >> 5) & 7];

        GXInitTexObj(&mObj, image, width, height, format, wrapS, wrapT, GX_FALSE);
        GXInitTexObjLOD(&mObj, minFilt, magFilt, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
        mMapID = (GXTexMapID)mapID;
        return true;
    }
};

#endif
