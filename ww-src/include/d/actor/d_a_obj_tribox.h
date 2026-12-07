#ifndef D_A_OBJ_TRIBOX_H
#define D_A_OBJ_TRIBOX_H

#include "f_op/f_op_actor.h"
#include "d/d_bg_w.h"
#include "d/d_particle.h"
#include "m_Do/m_Do_ext.h"

class dBgS_ObjLinChk;

namespace daObjTribox {
    struct PushPull_c {
        /* 0x00 */ u8 mValid;
        /* 0x04 */ int mFace;
        /* 0x08 */ int mSide;
        /* 0x0C */ int mPull;
    };  // Size: 0x10

    class Act_c : public fopAc_ac_c {
    public:
        enum Prm_e {
            PRM_SWSAVE_W = 8,
            PRM_SWSAVE_S = 8,

            PRM_TYPE_W = 1,
            PRM_TYPE_S = 0x10,
        };

        enum State_e {
            STATE_BLOCK_e = 0,
            STATE_BLOCK_DONE_e = 1,
            STATE_CORRECT_e = 2,
            STATE_CORRECT_DONE_e = 3,
        };

        typedef cPhs_State (Act_c::*CreateFunc)();
        typedef void (Act_c::*ModeFunc)();

        Act_c();

        bool is_switch() const;
        void on_switch() const;
        int prm_get_swSave() const;
        int prm_get_type() const;

        void set_state();
        static BOOL solidHeapCB(fopAc_ac_c*);
        bool create_heap();
        void block_init();
        u8 chk_light() const;
        void correct_before_init();
        void correct_after_init();
        void controll_set();
        void controll_clear();
        cPhs_State create_block_before();
        cPhs_State create_block_after();
        cPhs_State create_correct_before();
        cPhs_State create_correct_after();
        cPhs_State _create();
        bool _delete();
        void set_mtx();
        void init_mtx();
        static fopAc_ac_c* push_pullCB(fopAc_ac_c*, fopAc_ac_c*, short, dBgW::PushPullLabel);
        bool line_cross(const cXyz*, const cXyz*) const;
        bool chk_wall(int) const;
        bool chk_space() const;
        void eff_flash();
        void eff_smoke_start();
        void eff_smoke_pos();
        void eff_smoke_end();
        void eff_smoke_remove();
        void eff_sink_smoke_init();
        void eff_sink_smoke_start();
        void eff_sink_smoke_end();
        void eff_sink_smoke_remove();
        void vib_sink_init();
        void vib_sink_start();
        void vib_sink_end();
        static void* search_block(void*, void*);
        void sound_pos_init();
        void sound_pos_delete();
        u32 sound_get_mapinfo(const cXyz&);
        void sound_sink_down_block();
        void sound_sink_stop_block();
        void sound_flash_shine();
        void sound_flash_light();
        void mode_block_wait_init();
        void mode_block_wait();
        void mode_block_walk_init();
        void mode_block_walk();
        void mode_block_sink_init();
        void mode_block_sink();
        void mode_block_lower_init();
        void mode_block_lower();
        void mode_correct_off_init();
        void mode_correct_off();
        void mode_correct_on_init();
        void mode_correct_on();
        void mode_correct_demoreq_init();
        void mode_correct_demoreq();
        void mode_correct_demorun_init();
        void mode_correct_demorun();
        void mode_correct_end_init();
        void mode_correct_end();
        void mode_correct_dummy_init();
        void mode_correct_dummy();
        void mode_proc_call();
        void execute_block();
        void execute_correct();
        bool _execute();
        bool _draw();

        static void reset();

        static const char M_arcname[6];
        static cXyz M_post[3];
        static dBgS_ObjLinChk M_lin;
        static cXyz M_sound_pos;
        static int M_correct_cnt;
        static bool M_correct_flag;
        static int M_b_cont_cnt;
        static int M_c_cont_cnt;
        static u8 M_sink_start;

    public:
        /* 0x290 */ request_of_phase_process_class mPhs;
        /* 0x298 */ J3DModel* mpModel;
        /* 0x29C */ J3DModel* mpModelLight;
        /* 0x2A0 */ mDoExt_brkAnm mBrkApp;
        /* 0x2B8 */ mDoExt_brkAnm mBrkCmn;
        /* 0x2D0 */ dBgW* mpBgW;
        /* 0x2D4 */ u8 m2D4[0x304 - 0x2D4];
        /* 0x304 */ int mState;
        /* 0x308 */ int mMode;
        /* 0x30C */ s16 mTimer;
        /* 0x310 */ PushPull_c mPP;
        /* 0x320 */ PushPull_c mPPOld;
        /* 0x330 */ PushPull_c mPPWalk;
        /* 0x340 */ s16 mPPCnt;
        /* 0x344 */ cXyz mWalkBasePos;
        /* 0x350 */ int mRotStep;
        /* 0x354 */ int mPivot;
        /* 0x358 */ s16 mRotDir;
        /* 0x35C */ dPa_smokeEcallBack mSmokeCb;
        /* 0x37C */ cXyz mSmokePos;
        /* 0x388 */ csXyz mSmokeAngle;
        /* 0x38E */ u8 mIsLeader;
        /* 0x390 */ f32 mSinkSpeed;
        /* 0x394 */ u8 mLight;
        /* 0x395 */ u8 mInDemo;
        /* 0x396 */ s16 mEventIdx;
        /* 0x398 */ dPa_smokeEcallBack mSinkSmokeCb0;
        /* 0x3B8 */ dPa_smokeEcallBack mSinkSmokeCb1;
        /* 0x3D8 */ dPa_smokeEcallBack mSinkSmokeCb2;
        /* 0x3F8 */ u8 mSinkSmokeOn;
        /* 0x3F9 */ u8 mVibOn;
        /* 0x3FA */ s16 mShineTimer;
    };  // Size: 0x3FC
};

#endif /* D_A_OBJ_TRIBOX_H */
