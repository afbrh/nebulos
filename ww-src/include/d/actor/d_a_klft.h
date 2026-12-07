#ifndef D_A_KLFT_H
#define D_A_KLFT_H

#include "f_op/f_op_actor.h"
#include "d/d_bg_w.h"
#include "d/d_cc_d.h"
#include "m_Do/m_Do_ext.h"

class klft_class : public fopAc_ac_c {
public:
    /* 0x290 */ request_of_phase_process_class mPhase;
    /* 0x298 */ s16 mTimer;
    /* 0x29A */ u8 m29A[0x29C - 0x29A];
    /* 0x29C */ J3DModel* mpModel;
    /* 0x2A0 */ mDoExt_McaMorf* mpFanMorf[2];
    /* 0x2A8 */ cXyz mFanPos[2];
    /* 0x2C0 */ s16 mFanRot;
    /* 0x2C2 */ u8 mType;
    /* 0x2C3 */ u8 mSwitchNo;
    /* 0x2C4 */ cXyz mSwayOffset;
    /* 0x2D0 */ cXyz mSwayAmp;
    /* 0x2DC */ cXyz mSwayAmpTarget;
    /* 0x2E8 */ cXyz mTiltTarget;
    /* 0x2F4 */ cXyz mTilt;
    /* 0x300 */ csXyz mTiltAngle;
    /* 0x306 */ u8 m306[0x30C - 0x306];
    /* 0x30C */ Mtx mBgMtx;
    /* 0x33C */ dBgW* pm_bgw;
    /* 0x340 */ mDoExt_3DlineMat1_c mLineMat;
    /* 0x37C */ cXyz mPathPos[2];
    /* 0x394 */ cXyz mPathDir;
    /* 0x3A0 */ cXyz mRideCenter;
    /* 0x3AC */ s16 mRideAngleY;
    /* 0x3AE */ s16 mRideAngleX;
    /* 0x3B0 */ s16 mWheelRot;
    /* 0x3B2 */ s16 mWindTimer;
    /* 0x3B4 */ f32 mMoveSeCounter;
    /* 0x3B8 */ f32 mSinkY;
    /* 0x3BC */ f32 mSinkYTarget;
    /* 0x3C0 */ f32 mPathRatio;
    /* 0x3C4 */ f32 mPathSpeed;
    /* 0x3C8 */ f32 mPathSpeedTarget;
    /* 0x3CC */ dCcD_Stts mStts;
    /* 0x408 */ dCcD_Sph mUtiwaSph;
    /* 0x534 */ dCcD_Cyl mFanCyl[2];
    /* 0x794 */ dCcD_Sph mFanSph[2];
    /* 0x9EC */ s16 mPlayerRideTimer;
};  // Size: 0x9F0

#endif /* D_A_KLFT_H */
