#pragma once
// The picture box's screen capture read back from the GPU (see pc/src/gfx/capture_readback.cpp).

#include <cstdint>

// Call where the game does its GXCopyTex of the capture: snapshots the EFB, box-filters the logical
// rectangle (x, y, w, h, in fbWidth x efbHeight coordinates) down to dstW x dstH and starts reading
// it back. Returns false (nothing pending) when no snapshot can be taken.
bool pc_capture_readback_request(int x, int y, int w, int h, int dstW, int dstH);

// Writes the picture into dst as a GX texture of format fmt (GX_TF_I8, GX_TF_RGB565 or GX_TF_RGBA8,
// tiled, the layout encode_s3tc reads). Returns false while the GPU has not answered yet; true once
// written (a neutral gray picture if the read back failed or nothing was requested).
bool pc_capture_readback_store(void* dst, uint32_t fmt, int width, int height);

// Stands in for GXPeekARGB over a logical rectangle (fbWidth x efbHeight coordinates): snapshots the
// EFB at this point of the frame and starts reading back one pixel per logical pixel, alpha included.
// Returns false (nothing pending) when no snapshot can be taken.
bool pc_efb_peek_request(int x, int y, int w, int h);

// Once the GPU answered, writes the w x h pixels (row-major, GXPeekARGB's 0xAARRGGBB) into dst and
// returns 1; -1 if the read back failed or nothing was requested; 0 while it is still pending.
int pc_efb_peek_take(uint32_t* dst, int w, int h);
