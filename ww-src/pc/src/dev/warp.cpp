// Developer warp (see pc/include/pc/dev.h).
#include "pc/dev.h"
#include "pc/snapshots.h"

#include "d/d_com_inf_game.h"
#include "f_op/f_op_overlap_mng.h"
#include "f_op/f_op_scene_mng.h"
#include "d/d_item.h"
#include "m_Do/m_Do_audio.h"
#include "JSystem/JUtility/JUTGamePad.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

bool pc_dev_warp(scene_class* scene) {
    const char* env = std::getenv("WWPC_WARP");
    if (env == nullptr || env[0] == '\0') {
        return false;
    }
    // WWPC_WARP=stage[,room[,point[,layer]]], e.g. "sea,44,206" (Outset) or "M_NewD2,0" (Dragon Roost
    // Cavern). Missing fields default to room 0, point 0, layer -1 (the stage's default layer).
    char stage[16] = {};
    int room = 0, point = 0, layer = -1;
    std::sscanf(env, "%15[^,],%d,%d,%d", stage, &room, &point, &layer);
    if (stage[0] == '\0') {
        return false;
    }

    // The logo scene calls this every frame once its data is loaded: set up once, then repeat the
    // scene change request until it is accepted (never fall back to the opening).
    static bool s_initialized = false;
    static bool s_requested = false;
    if (s_requested) {
        return true;
    }
    if (!s_initialized) {
        std::fprintf(stderr, "[pc] WWPC_WARP: stage '%s' room %d point %d layer %d\n", stage, room, point, layer);
        // A fresh save, as for a new game, then straight to the play scene (what the debug stage
        // menu, d_s_menu.cpp, does).
        dComIfGs_init();
        // WWPC_WARP_SAVE=path of a snapshot (.wws): start from its save state (story, items,
        // switches) instead of a new game's.
        if (const char* savePath = std::getenv("WWPC_WARP_SAVE")) {
            const bool ok = pc_snapshots_read_file_save(savePath, &g_dComIfG_gameInfo.save);
            std::fprintf(stderr, "[pc] WWPC_WARP: save state from %s: %s\n", savePath, ok ? "ok" : "unreadable");
        }
        // (File select does this when a file is loaded: the vibration setting of the save.)
        dComIfGp_setNowVibration(dComIfGs_getOptVibration());
        // WWPC_WARP_EVENTS=2D01,0F80,...: event bits (hex, as in dSv_event_flag_c) to turn on, to
        // reach story states a fresh save doesn't have (e.g. 2D01 selects the late-game Link demo
        // animations, LkD01).
        if (const char* events = std::getenv("WWPC_WARP_EVENTS")) {
            for (const char* p = events; *p != '\0';) {
                char* end;
                unsigned long bit = std::strtoul(p, &end, 16);
                if (end == p) {
                    break;
                }
                dComIfGs_onEventBit((u16)bit);
                std::fprintf(stderr, "[pc] WWPC_WARP: event bit %04lx on\n", bit);
                p = *end == ',' ? end + 1 : end;
            }
        }
        // WWPC_WARP_ITEMS=38,20,...: items (hex dItemNo, e.g. 38 sword, 20 telescope) given as if
        // picked up.
        if (const char* items = std::getenv("WWPC_WARP_ITEMS")) {
            for (const char* p = items; *p != '\0';) {
                char* end;
                unsigned long no = std::strtoul(p, &end, 16);
                if (end == p) {
                    break;
                }
                execItemGet((u8)no);
                p = *end == ',' ? end + 1 : end;
            }
        }
        // WWPC_WARP_SELECT_X=slot (decimal inventory slot, e.g. 1 = sail): puts that item on X.
        if (const char* slot = std::getenv("WWPC_WARP_SELECT_X")) {
            dComIfGs_setSelectItem(dItemBtn_X_e, (u8)std::atoi(slot));
            dComIfGp_setSelectItem(dItemBtn_X_e);
        }
        // WWPC_WARP_TIME=hour (0-23): time of day (the save stores it in degrees, 15 per hour).
        if (const char* hour = std::getenv("WWPC_WARP_TIME")) {
            dComIfGs_setTime(15.0f * (f32)std::atof(hour));
        }
        s_initialized = true;
    }
    dComIfGp_offEnableNextStage();
    dComIfGp_setNextStage(stage, point, room, layer);
    if (fopScnM_ChangeReq(scene, fpcNm_PLAY_SCENE_e, fpcNm_OVERLAP0_e, 5)) {
        s_requested = true;
        std::fprintf(stderr, "[pc] WWPC_WARP: scene change accepted\n");
        dComIfGs_setRestartRoomParam(0);
        mDoAud_setSceneName(dComIfGp_getNextStageName(), dComIfGp_getNextStageRoomNo(),
                            dComIfGp_getNextStageLayer());
    }
    return true;
}

// WWPC_WARP_CYCLE="stage,room,point;stage,room,point;..." with WWPC_WARP_CYCLE_FRAMES=N (default
// 600): endurance test. Every N frames of the play scene, change to the next stage of the list
// (looping), and log the process memory, so leaks across scene changes show up.
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#endif
#include "JSystem/JKernel/JKRExpHeap.h"
#include "m_Do/m_Do_ext.h"

void pc_dev_warp_cycle(scene_class* scene) {
    // WWPC_INFINITE_ARROWS=1: arrows and magic kept full (to try the fire / ice arrows).
    static const bool s_infiniteArrows = std::getenv("WWPC_INFINITE_ARROWS") != nullptr;
    if (s_infiniteArrows) {
        dComIfGs_setArrowNum(dComIfGs_getArrowMax());
        dComIfGs_setMagic(dComIfGs_getMaxMagic());
    }
    // WWPC_TEST_RUMBLE=N: a rumble shock (the one of a roll into a wall) every N frames of the play
    // scene, to test the vibration path (dVibration_c -> JUTGamePad -> PADControlMotor -> SDL).
    static const int s_testRumble = [] {
        const char* v = std::getenv("WWPC_TEST_RUMBLE");
        return v != nullptr ? std::atoi(v) : 0;
    }();
    static int s_rumbleFrames = 0;
    if (s_testRumble > 0 && ++s_rumbleFrames % s_testRumble == 0) {
        std::fprintf(stderr, "[pc] WWPC_TEST_RUMBLE: shock (vibration %d: rumble supported %08x, now %d, option %d)\n",
                     dComIfGs_checkOptVibration(), JUTGamePad::sRumbleSupported, dComIfGp_getNowVibration(),
                     dComIfGs_getOptVibration());
        dComIfGp_getVibration().StartShock(5, -0x31, cXyz(0.0f, 1.0f, 0.0f));
    }
    static const char* list = std::getenv("WWPC_WARP_CYCLE");
    if (list == nullptr || list[0] == '\0') {
        return;
    }
    static int frames = [] {
        const char* f = std::getenv("WWPC_WARP_CYCLE_FRAMES");
        return f != nullptr ? std::atoi(f) : 600;
    }();
    static int counter = 0;
    static int index = 0;
    static int changes = 0;
    if (++counter < frames || fopOvlpM_IsPeek() || dComIfGp_isEnableNextStage()) {
        return;
    }
    // Pick entry `index` of the ';'-separated list.
    int count = 1;
    for (const char* p = list; *p; p++) {
        if (*p == ';') count++;
    }
    const char* entry = list;
    for (int i = 0; i < index % count; i++) {
        entry = std::strchr(entry, ';') + 1;
    }
    char stage[16] = {};
    int room = 0, point = 0, layer = -1;
    std::sscanf(entry, "%15[^,;],%d,%d,%d", stage, &room, &point, &layer);
    // As an exit would: the play scene's draw (dScnPly_Draw) then requests the change itself.
    dComIfGp_setNextStage(stage, point, room, layer);
    counter = 0;
    index++;
    changes++;
    unsigned long long privateMb = 0;
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS_EX pmc{};
    if (GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS*)&pmc, sizeof(pmc))) {
        privateMb = pmc.PrivateUsage / (1024 * 1024);
    }
#endif
    std::fprintf(stderr, "[pc] cycle %d -> %s room %d: process %llu MB, game heap free %u KB, zelda heap free %u KB\n",
                 changes, stage, room, privateMb, (u32)(mDoExt_getGameHeap()->getTotalFreeSize() / 1024),
                 (u32)(mDoExt_getZeldaHeap()->getTotalFreeSize() / 1024));
    std::fflush(stderr);
}
