#ifndef D_A_SS_H
#define D_A_SS_H

#include "f_op/f_op_actor.h"
#include "d/d_cc_d.h"
#include "m_Do/m_Do_ext.h"

struct ss_s_s {
    /* 0x00 */ cXyz mPos;
    /* 0x0C */ u8 mSize;
    /* 0x0D */ u8 m0D[0x10 - 0x0D];
};  // Size: 0x10

struct ss_s {
    /* 0x000 */ u8 mMode;
    /* 0x001 */ u8 m001[0x004 - 0x001];
    /* 0x004 */ cXyz mPos;
    /* 0x010 */ csXyz mAngle;
    /* 0x016 */ u8 m016[0x018 - 0x016];
    /* 0x018 */ cXyz mSpeed;
    /* 0x024 */ f32 mDropSpeed;
    /* 0x028 */ f32 mWaveAmp;
    /* 0x02C */ f32 mGroundOffset;
    /* 0x030 */ s16 mWavePhase;
    /* 0x032 */ s16 mWaveStep;
    /* 0x034 */ s16 mSpinSpeed;
    /* 0x036 */ s16 mPullTimer;
    /* 0x038 */ s16 mRecoverTimer;
    /* 0x03A */ s8 mGrowCount;
    /* 0x03B */ s8 mBurning;
    /* 0x03C */ dCcD_Sph mSph[4];
    /* 0x4EC */ ss_s_s mSegs[20];
};  // Size: 0x62C

class ss_class : public fopEn_enemy_c {
public:
    /* 0x2AC */ request_of_phase_process_class mPhase;
    /* 0x2B4 */ s8 mClosed;
    /* 0x2B5 */ u8 m2B5[0x2B8 - 0x2B5];
    /* 0x2B8 */ mDoExt_McaMorf* mpMorf;
    /* 0x2BC */ u8 mType;
    /* 0x2BD */ u8 mBehavior;
    /* 0x2BE */ u8 mSwitchNo;
    /* 0x2BF */ u8 m2BF[0x2C0 - 0x2BF];
    /* 0x2C0 */ s16 mCounter;
    /* 0x2C2 */ u8 m2C2[0x2C4 - 0x2C2];
    /* 0x2C4 */ s16 mMode;
    /* 0x2C6 */ s16 mPrevMode;
    /* 0x2C8 */ s16 mTimers[4];
    /* 0x2D0 */ s16 mHitTimer;
    /* 0x2D2 */ s16 mEyeRotX;
    /* 0x2D4 */ s16 mEyeRotY;
    /* 0x2D6 */ u8 m2D6[0x2D8 - 0x2D6];
    /* 0x2D8 */ s8 mShakeTimer;
    /* 0x2D9 */ u8 m2D9[0x2DC - 0x2D9];
    /* 0x2DC */ ss_s mHands[10];
    /* 0x4094 */ mDoExt_3DlineMat0_c mLineMat;
    /* 0x40B0 */ dCcD_Stts mStts;
    /* 0x40EC */ dCcD_Sph mSph;
};  // Size: 0x4218

#endif /* D_A_SS_H */
