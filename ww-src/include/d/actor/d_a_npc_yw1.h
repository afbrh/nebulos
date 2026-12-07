#ifndef D_A_NPC_YW1_H
#define D_A_NPC_YW1_H

#include "f_op/f_op_actor.h"
#include "d/d_npc.h"
#include "m_Do/m_Do_ext.h"
#include "m_Do/m_Do_hostIO.h"

class J3DNode;

class daNpc_Yw1_c : public fopNpc_npc_c {
public:
    typedef int (daNpc_Yw1_c::*ProcFunc)(void*);

    struct anm_prm_c {
        /* 0x00 */ s8 mBckNum;
        /* 0x01 */ s8 mBtpNum;
        /* 0x04 */ f32 mMorf;
        /* 0x08 */ f32 mSpeed;
        /* 0x0C */ int mLoopMode;
    }; // Size: 0x10

    void _nodeCB_Hair(J3DNode*, J3DModel*);
    void _nodeCB_Head(J3DNode*, J3DModel*);
    void _nodeCB_BackBone(J3DNode*, J3DModel*);
    BOOL init_YW1_0();
    BOOL init_YW1_1();
    BOOL init_YW1_2();
    BOOL init_YW1_3();
    BOOL createInit();
    void play_animation();
    u8 upLift();
    void setMtx(bool);
    int bckResID(int);
    int btpResID(int);
    bool init_texPttrnAnm(s8, bool);
    void play_texPttrnAnm();
    void setAnm_anm(anm_prm_c*);
    void setAnm_NUM(int, int);
    void setAnm();
    void chngAnmTag();
    void ctrlAnmTag();
    void chngAnmAtr(u8);
    void ctrlAnmAtr();
    void setAnm_ATR();
    void anmAtr(u16);
    u16 next_msgStatus(u32*);
    u32 getMsg_YW1_0();
    u32 getMsg_YW1_1();
    u32 getMsg_YW1_2();
    u32 getMsg_YW1_3();
    u32 getMsg();
    void eventOrder();
    void checkOrder();
    bool chk_talk();
    bool chk_parts_notMov();
    fopAc_ac_c* searchByID(fpc_ProcID, int*);
    bool partner_search_sub(void* (*)(void*, void*));
    void partner_search();
    void lookBack();
    bool chkAttention();
    void setAttention(bool);
    bool decideType(int);
    void privateCut(int);
    void endEvent();
    int isEventEntry();
    void event_proc(int);
    BOOL set_action(ProcFunc, void*);
    void setStt(s8);
    void chngTsuboAnm();
    bool chk_areaIN(f32, f32, s16, cXyz);
    void set_pthPoint(u8);
    void setHairAngle();
    u8 chk_brkTsubo();
    u8 chk_bm1Odoroki();
    BOOL wait_1();
    BOOL wait_2();
    BOOL wait_3();
    BOOL walk_1();
    BOOL turn_1();
    BOOL talk_1();
    BOOL wait_action1(void*);
    BOOL wait_action2(void*);
    u8 demo();
    void shadowDraw();
    BOOL _draw();
    BOOL _execute();
    BOOL _delete();
    cPhs_State _create();
    BOOL bodyCreateHeap();
    BOOL headCreateHeap();
    BOOL CreateHeap();

public:
    /* 0x6C4 */ request_of_phase_process_class mPhs;
    /* 0x6CC */ s8 m_hed_jnt_num;
    /* 0x6CD */ s8 m_bbone_jnt_num;
    /* 0x6CE */ s8 m_hair1;
    /* 0x6CF */ s8 m_hair2;
    /* 0x6D0 */ s8 m_hair3;
    /* 0x6D4 */ u32 mShadowId;
    /* 0x6D8 */ J3DModel* mpHeadModel;
    /* 0x6DC */ mDoExt_btpAnm mBtpAnm;
    /* 0x6F0 */ u8 mBtpFrame;
    /* 0x6F2 */ s16 mBlinkTimer;
    /* 0x6F4 */ ProcFunc mCurrProc;
    /* 0x700 */ fpc_ProcID mBm1Id;
    /* 0x704 */ fpc_ProcID mTsuboId;
    /* 0x708 */ fpc_ProcID mLookActorId;
    /* 0x70C */ dNpc_PathRun_c mPathRun;
    /* 0x714 */ cXyz mInitialPos;
    /* 0x720 */ csXyz mInitialAngle;
    /* 0x726 */ csXyz mAngle;
    /* 0x72C */ cXyz mHeadEyePos;
    /* 0x738 */ cXyz mLookPos;
    /* 0x744 */ cXyz mHeadPos;
    /* 0x750 */ f32 mPrevMorfFrame;
    /* 0x754 */ u8 m754[0x758 - 0x754];
    /* 0x758 */ s16 mPrevAngleY;
    /* 0x75A */ s16 mPrevHeadY;
    /* 0x75C */ s16 mPrevBackboneY;
    /* 0x760 */ BOOL mbSetEyePos;
    /* 0x764 */ u8 m764[0x766 - 0x764];
    /* 0x766 */ s16 mWaitTimer;
    /* 0x768 */ u8 m768[0x76C - 0x768];
    /* 0x76C */ s16 mLookAtMaxVel;
    /* 0x76E */ s16 mLookTargetAngleY;
    /* 0x770 */ s8 mbAnmEnd;
    /* 0x771 */ s8 m771;
    /* 0x772 */ u8 mItemNo;
    /* 0x773 */ u8 mbTsuboAnmReq;
    /* 0x774 */ u8 mbPaid;
    /* 0x775 */ u8 mbNoTsubo;
    /* 0x776 */ u8 mbPathEnd;
    /* 0x777 */ u8 mbHidden;
    /* 0x778 */ u8 mbNoShapeAngle;
    /* 0x779 */ u8 mbNoDraw;
    /* 0x77A */ u8 mbExecuted;
    /* 0x77B */ u8 mHasAttention;
    /* 0x77C */ u8 mbTalkReq;
    /* 0x77D */ u8 mbHeadOnlyFollow;
    /* 0x77E */ u8 mbDemo;
    /* 0x780 */ s16 mNeckAngleX;
    /* 0x782 */ s16 mNeckAngleY;
    /* 0x784 */ s16 mHair1AngleZ;
    /* 0x786 */ s16 mHair1AngleY;
    /* 0x788 */ u8 m788[0x794 - 0x788];
    /* 0x794 */ cXyz mPrevHeadPos;
    /* 0x7A0 */ s16 mHair1VelZ;
    /* 0x7A2 */ s16 mHair1VelY;
    /* 0x7A4 */ s16 mHair2AngleZ;
    /* 0x7A6 */ s16 mHair2AngleY;
    /* 0x7A8 */ s16 mHair2VelZ;
    /* 0x7AA */ s16 mHair2VelY;
    /* 0x7AC */ s16 mHair3AngleZ;
    /* 0x7AE */ s16 mHair3AngleY;
    /* 0x7B0 */ s16 mHair3VelZ;
    /* 0x7B2 */ s16 mHair3VelY;
    /* 0x7B4 */ s16 mSwingPhase;
    /* 0x7B6 */ s16 mHair1Swing;
    /* 0x7B8 */ s16 mHair2Swing;
    /* 0x7BA */ s16 mHair3Swing;
    /* 0x7BC */ s8 mActIdx;
    /* 0x7BD */ u8 mAnmAtr;
    /* 0x7BE */ u8 mAnmTag;
    /* 0x7BF */ s8 mBtpNum;
    /* 0x7C0 */ s8 mBckNum;
    /* 0x7C1 */ s8 mEventState;
    /* 0x7C2 */ s8 mStatus;
    /* 0x7C3 */ s8 mPrevStatus;
    /* 0x7C4 */ s8 mLookBackState;
    /* 0x7C5 */ s8 mType;
    /* 0x7C6 */ s8 mSubType;
    /* 0x7C7 */ s8 mActionStep;
    /* 0x7C8 */ s8 mAtrCount;
}; // Size: 0x7CC

class daNpc_Yw1_childHIO_c : public mDoHIO_entry_c {
public:
    struct hio_prm_c {
        /* 0x00 */ s16 mMaxHeadX;
        /* 0x02 */ s16 mMaxHeadY;
        /* 0x04 */ s16 mMinHeadX;
        /* 0x06 */ s16 mMinHeadY;
        /* 0x08 */ s16 mMaxBackboneX;
        /* 0x0A */ s16 mMaxBackboneY;
        /* 0x0C */ s16 mMinBackboneX;
        /* 0x0E */ s16 mMinBackboneY;
        /* 0x10 */ s16 mMaxTurnStep;
        /* 0x12 */ s16 mMaxHeadTurnVel;
        /* 0x14 */ f32 mAttnOffsetY;
        /* 0x18 */ u8 mbDebugDraw;
        /* 0x1C */ f32 mAreaDist;
        /* 0x20 */ s16 mWalkTurnScale;
        /* 0x22 */ s16 mWalkTurnStep;
        /* 0x24 */ f32 mWalkAnmRate;
        /* 0x28 */ f32 mWalkSpeed;
        /* 0x2C */ f32 mWalkAccel;
    }; // Size: 0x30

    daNpc_Yw1_childHIO_c() {}
    virtual ~daNpc_Yw1_childHIO_c() {}

public:
    /* 0x04 */ hio_prm_c mPrmTbl;
    /* 0x34 */ u32 m34;
}; // Size: 0x38

class daNpc_Yw1_HIO_c : public mDoHIO_entry_c {
public:
    daNpc_Yw1_HIO_c();
    virtual ~daNpc_Yw1_HIO_c() {}

public:
    /* 0x04 */ s8 mNo;
    /* 0x08 */ int m08;
    /* 0x0C */ daNpc_Yw1_childHIO_c mChild[1];
}; // Size: 0x44

#endif /* D_A_NPC_YW1_H */
