#pragma once
// PC shim: TWW SDK header layout -> Aurora.
#include <dolphin/os.h>
// Includes the original header pulled in:
#include <dolphin/base/PPCArch.h>
#include <dolphin/dvd/dvd.h>
#include <dolphin/os/OSAlarm.h>
#include <dolphin/os/OSAlloc.h>
#include <dolphin/os/OSArena.h>
#include <dolphin/os/OSAudioSystem.h>
#include <dolphin/os/OSCache.h>
#include <dolphin/os/OSContext.h>
#include <dolphin/os/OSError.h>
#include <dolphin/os/OSFont.h>
#include <dolphin/os/OSInterrupt.h>
#include <dolphin/os/OSLink.h>
#include <dolphin/os/OSMemory.h>
#include <dolphin/os/OSMessage.h>
#include <dolphin/os/OSMutex.h>
#include <dolphin/os/OSReboot.h>
#include <dolphin/os/OSReset.h>
#include <dolphin/os/OSResetSW.h>
#include <dolphin/os/OSRtc.h>
#include <dolphin/os/OSSync.h>
#include <dolphin/os/OSThread.h>
#include <dolphin/os/OSTime.h>
#include <dolphin/os/OSStopwatch.h>
#include <dolphin/os/OSUtil.h>

// TWW SDK extras (libs/dolphin/include/dolphin/os/OSAlloc.h), widened for 64-bit pointers.
#ifndef OSRoundUp
#define OSRoundUp(x, align) (((x) + (align)-1) & (-(align)))
#define OSRoundDown(x, align) ((x) & (-(align)))
#endif
#ifndef OSRoundUpPtr
#define OSRoundUpPtr(x, align) ((void*)((((uintptr_t)(x)) + (align)-1) & (~(uintptr_t)((align)-1))))
#define OSRoundDownPtr(x, align) ((void*)(((uintptr_t)(x)) & (~(uintptr_t)((align)-1))))
#endif
