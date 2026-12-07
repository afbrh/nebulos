#pragma once
// PC shim: TWW SDK header layout -> Aurora.
#include <dolphin/gx.h>
// Includes the original header pulled in:
#include <dolphin/gx/GXEnum.h>

// Not declared by Aurora; emulated in pc/src/os/os_stubs.cpp (calls the draw sync callback).
#ifdef __cplusplus
extern "C" {
#endif
void GXSetDrawSync(u16 token);
#ifdef __cplusplus
}
#endif
