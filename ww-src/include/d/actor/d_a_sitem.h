#ifndef D_A_SITEM_H
#define D_A_SITEM_H

#include "f_op/f_op_actor.h"
#include "d/d_bg_s_acch.h"
#include "d/d_cc_d.h"
#include "d/d_particle.h"
#include "m_Do/m_Do_ext.h"

class J3DModel;

struct sitem_s {
    sitem_s() {}
    ~sitem_s() {}

    /* 0x00 */ cXyz pos;
    /* 0x0C */ cXyz m0C;
    /* 0x18 */ f32 size;
}; // Size: 0x1C

class sitem_class : public fopAc_ac_c {
public:
    /* 0x290 */ u8 m290[0x2AC - 0x290];
    /* 0x2AC */ request_of_phase_process_class mPhs;
    /* 0x2B4 */ J3DModel* mpModel;
    /* 0x2B8 */ u8 mType;
    /* 0x2B9 */ u8 mSizeType;
    /* 0x2BA */ u8 mItemBitNo;
    /* 0x2BB */ u8 mItemTbl;
    /* 0x2BC */ s16 mCounter;
    /* 0x2BE */ u8 m2BE[0x2C0 - 0x2BE];
    /* 0x2C0 */ s16 mMode;
    /* 0x2C2 */ s16 mTimer[2];
    /* 0x2C6 */ s16 mHitTimer;
    /* 0x2C8 */ cXyz mPos;
    /* 0x2D4 */ cXyz mOldPos;
    /* 0x2E0 */ cXyz mHandPos;
    /* 0x2EC */ csXyz mHandAngle;
    /* 0x2F2 */ u8 m2F2[0x2F4 - 0x2F2];
    /* 0x2F4 */ f32 mSegLen;
    /* 0x2F8 */ f32 m2F8;
    /* 0x2FC */ f32 m2FC;
    /* 0x300 */ f32 mSwingAmp;
    /* 0x304 */ f32 mGroundY;
    /* 0x308 */ f32 mCutLen;
    /* 0x30C */ mDoExt_3DlineMat0_c mLine1;
    /* 0x328 */ sitem_s mSeg1[10];
    /* 0x440 */ mDoExt_3DlineMat0_c mLine2;
    /* 0x45C */ sitem_s mSeg2[5];
    /* 0x4E8 */ dCcD_Stts mStts;
    /* 0x524 */ dCcD_Sph mSph[4];
    /* 0x9D4 */ dCcD_Sph mBmSph;
    /* 0xB00 */ cXyz mHandTip;
    /* 0xB0C */ f32 mWindSpeed;
    /* 0xB10 */ s16 mWindAngle;
    /* 0xB12 */ u8 mB12[0xB14 - 0xB12];
    /* 0xB14 */ dBgS_AcchCir mAcchCir;
    /* 0xB54 */ dBgS_ObjAcch mAcch;
    /* 0xD18 */ dPa_followEcallBack mPtclCb[2];
    /* 0xD40 */ csXyz mPtclAngle[2];
    /* 0xD4C */ s8 mPtclFlag;
}; // Size: 0xD50

#endif /* D_A_SITEM_H */
