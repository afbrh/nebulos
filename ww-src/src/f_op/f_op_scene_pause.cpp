/**
 * f_op_scene_pause.cpp
 * Scene Process Pause
 */

#include "f_op/f_op_scene_pause.h"
#include "f_op/f_op_scene.h"
#include "f_pc/f_pc_manager.h"

int fopScnPause_Enable(scene_class* i_scene) {
    if (i_scene) {
        fpcM_PauseEnable(i_scene, 1);
        fpcM_PauseEnable(i_scene, 2);
        return 1;
    }

    return 0;
}

int fopScnPause_Disable(scene_class* i_scene) {
    if (i_scene) {
        void* tmp = (void*)i_scene->base.base.mLyTg.mpLayer->mpPcNode;

        if (!tmp) {
            fpcM_PauseDisable(i_scene, 1);
            fpcM_PauseDisable(i_scene, 2);
#if TARGET_PC
        // The parent's process ID. The GameCube code reads the second word of the process, which on
        // PC is half of the vtable pointer base_process_class has at offset 0: the parent was never
        // found, and a scene created under a running one (every room loaded after the stage start)
        // stayed paused forever. Such a room never finished loading (no floor, no collision: Link
        // fell through a door into a room that never appeared).
        } else if (fpcEx_IsExist(((base_process_class*)tmp)->mBsPcId) == 1) {
#else
        } else if (fpcEx_IsExist((s32)((int*)tmp)[1]) == 1) {
#endif
            if (!fpcM_IsPause(tmp, 1)) {
                fpcM_PauseDisable(i_scene, 1);
            }

            if (!fpcM_IsPause(tmp, 2)) {
                fpcM_PauseDisable(i_scene, 2);
            }
        }

        return 1;
    }

    return 0;
}
