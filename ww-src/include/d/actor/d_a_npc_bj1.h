#ifndef D_A_NPC_BJ1_H
#define D_A_NPC_BJ1_H

#include "f_op/f_op_actor.h"
#include "d/d_npc.h"
#include "m_Do/m_Do_ext.h"
#include "m_Do/m_Do_hostIO.h"

class J3DNode;
class JPABaseEmitter;

class daNpc_Bj1_c : public fopNpc_npc_c {
public:
    struct anm_prm_c {
        /* 0x00 */ s8 anmNum;
        /* 0x04 */ f32 morf;
        /* 0x08 */ f32 speed;
        /* 0x0C */ int loopMode;
    }; // Size: 0x10

    typedef BOOL (daNpc_Bj1_c::*ActionFunc)(void*);

    enum ActionStatus {
        ACTION_STARTING = 0,
        ACTION_ENDING   = 9,
    };

    void nodeBj1Control(J3DNode*, J3DModel*);
    void nodePrpControl(J3DNode*, J3DModel*);
    bool init_BJ4_0();
    bool init_BJ6_0();
    bool init_BJ7_0();
    bool init_BJX_0();
    bool init_BJX_1();
    bool createInit();
    void setMtx_anmProc();
    void setMtx(bool);
    int anmNum_toResID(int);
    bool setAnm_anm(anm_prm_c*);
    void setAnm_NUM(int);
    bool setAnm();
    void setAnm_prp(s8);
    void chg_anmTag();
    void control_anmTag();
    void chg_anmAtr(u8);
    void control_anmAtr();
    void setAnm_ATR();
    void anmAtr(u16);
    void eventOrder();
    void checkOrder();
    bool chk_talk();
    bool chk_drct(f32);
    bool chk_partsNotMove();
    void lookBack();
    bool getMaskInf(u8*);
    bool chkReg(u16);
    void setReg(u16);
    u16 next_msgStatus(u32*);
    u32 getMsg_BJ1_0();
    u32 getMsg_BJ2_0();
    u32 getMsg_BJ3_0();
    u32 getMsg_BJ4_0();
    u32 getMsg_BJ5_0();
    u32 getMsg_BJ6_0();
    u32 getMsg_BJ7_0();
    u32 getMsg_BJ8_0();
    u32 getMsg_BJ9_0();
    u32 getMsg_Corog();
    u32 getMsg();
    bool chkAttention();
    void setAttention(bool);
    fopAc_ac_c* searchByID(fpc_ProcID);
    bool partner_srch_sub(fpcLyIt_JudgeFunc);
    void partner_srch();
    void setCollision_SP_();
    void set_pthPoint(u8);
    void bj_clcFlySpd();
    int bj_movPass(bool);
    bool bj_flyMove();
    void bj_clcMovSpd();
    void bj_nMove();
    void setPrtcl_drugPot_1();
    void setPrtcl_drugPot_2();
    void delPrtcl_drugPot();
    void setPrtcl_danceLR();
    void flwPrtcl_danceLR();
    void delPrtcl_danceLR();
    void setPrtcl_peraProOpen();
    bool createSeed();
    bool deleteSeed();
    bool charDecide(int);
    void eInit_setLocFlag(int*);
    void eInit_setShapeAngleY(int*, s16);
    void eInit_setEvTimer(int*);
    cXyz eInit_calcRelativPos(cXyz*, int*);
    f32 eInit_prmFloat(f32*, f32);
    void eInit_ATTENTION_(int*, int*, int*, cXyz*, int*, int*, int*);
    void eInit_PLYER_MOV_1_();
    void eInit_MOV_(f32*, f32*, f32*, int*);
    void eInit_JMP_(f32*, f32*);
    void eInit_CHG_PTH_(int*, int*);
    void eInit_END_MOV_();
    void eInit_SET_TNE_();
    void eInit_DEL_TNE_();
    void eInit_SET_ANM_(int*, f32*);
    void event_actionInit(int);
    bool eMove_ATTENTION_();
    bool eMove_MOV_();
    bool eMove_JMP_();
    bool eMove_SET_TNE_();
    bool eMove_PTH_MOV_();
    bool event_action();
    void privateCut(int);
    void endEvent();
    int isEventEntry();
    void event_proc(int);
    BOOL set_action(ActionFunc, void*);
    void setStt(s8);
    BOOL wait_1();
    BOOL wait_2();
    BOOL wait_3();
    BOOL wait_4();
    BOOL flyMov();
    BOOL fall01();
    BOOL talk_1();
    BOOL walk_1();
    BOOL wait_action1(void*);
    BOOL wait_action2(void*);
    BOOL wait_action3(void*);
    BOOL wait_action4(void*);
    bool demo();
    void shadowDraw();
    BOOL _draw();
    BOOL _execute();
    BOOL _delete();
    cPhs_State _create();
    J3DModelData* create_Anm();
    J3DModelData* create_prp_Anm();
    bool create_itm_Mdl();
    BOOL CreateHeap();

public:
    /* 0x6C4 */ request_of_phase_process_class mPhs;
    /* 0x6CC */ s8 m_hed_jnt_num;
    /* 0x6CD */ s8 m_bbone_jnt_num;
    /* 0x6CE */ s8 m_armL2_jnt_num;
    /* 0x6CF */ s8 m_armR2_jnt_num;
    /* 0x6D0 */ J3DModel* mpFaceModel;
    /* 0x6D4 */ J3DModel* mpArmLModel;
    /* 0x6D8 */ J3DModel* mpArmRModel;
    /* 0x6DC */ s8 m_plant_l_jnt_num;
    /* 0x6DD */ s8 m_plant_r_jnt_num;
    /* 0x6E0 */ u32 mShadowId;
    /* 0x6E4 */ mDoExt_McaMorf* mpPrpMorf;
    /* 0x6E8 */ s8 m_cen_jnt_num;
    /* 0x6E9 */ s8 m_stalk_jnt_num;
    /* 0x6EA */ u8 field_0x6EA[0x6F0 - 0x6EA];
    /* 0x6F0 */ s16 mPrpRotY;
    /* 0x6F2 */ s16 mPrpSpeed;
    /* 0x6F4 */ u8 field_0x6F4[0x6F8 - 0x6F4];
    /* 0x6F8 */ ActionFunc mCurrActionFunc;
    /* 0x704 */ Mtx mHandRMtx;
    /* 0x734 */ dNpc_PathRun_c mPathRun;
    /* 0x73C */ dNpc_EventCut_c mEventCut;
    /* 0x7A8 */ fpc_ProcID mPartnerProcID;
    /* 0x7AC */ cXyz mInitialPos;
    /* 0x7B8 */ csXyz mInitialAngle;
    /* 0x7C0 */ cXyz mEyePos;
    /* 0x7CC */ cXyz mInitPos;
    /* 0x7D8 */ cXyz mTargetPos;
    /* 0x7E4 */ cXyz mEyeOffset;
    /* 0x7F0 */ cXyz mHeadScale;
    /* 0x7FC */ cXyz mBboneScale;
    /* 0x808 */ f32 mPrevFrame;
    /* 0x80C */ f32 mTargetSpeed;
    /* 0x810 */ f32 field_0x810;
    /* 0x814 */ f32 mSpeedStep;
    /* 0x818 */ f32 field_0x818;
    /* 0x81C */ f32 mGoalR;
    /* 0x820 */ s16 mPrevHeadY;
    /* 0x822 */ s16 mPrevBackboneY;
    /* 0x824 */ s16 mPrevAngleY;
    /* 0x826 */ s16 mEventIdx[3];
    /* 0x82C */ s16 mEventNo;
    /* 0x82E */ s16 mFlyTimer;
    /* 0x830 */ s16 mEvTimer;
    /* 0x832 */ s16 mTimer;
    /* 0x834 */ s16 mTimer2;
    /* 0x836 */ u8 field_0x836[0x838 - 0x836];
    /* 0x838 */ s16 mLookAtMaxVel;
    /* 0x83A */ s16 mTargetYRot;
    /* 0x83C */ s8 mAnmEnd;
    /* 0x83D */ s8 mAnmEnd2;
    /* 0x83E */ u8 mItemNo;
    /* 0x83F */ u8 mPathNo;
    /* 0x840 */ bool mbHaveEmptyBottle;
    /* 0x841 */ bool mbHaveBottle;
    /* 0x842 */ bool mbGaveWater;
    /* 0x843 */ bool mbGaveWater2;
    /* 0x844 */ bool mbHide;
    /* 0x845 */ bool mbHide2;
    /* 0x846 */ bool mbSetShapeAngle;
    /* 0x847 */ bool mbNoPosMove;
    /* 0x848 */ bool mbFlyUp;
    /* 0x849 */ bool mbFlyEnd;
    /* 0x84A */ bool mbMoveEnd;
    /* 0x84B */ bool mbMakarSaved;
    /* 0x84C */ bool mbFlying;
    /* 0x84D */ bool mbPrpOpen;
    /* 0x84E */ bool mbInitialPosSet;
    /* 0x850 */ int mbSetEyePos;
    /* 0x854 */ bool mbAttention;
    /* 0x855 */ bool mbTalk;
    /* 0x856 */ bool mbHeadOnlyFollow;
    /* 0x857 */ bool mbNoAnmPlay;
    /* 0x858 */ csXyz mPotAngle;
    /* 0x860 */ cXyz mPotPos;
    /* 0x86C */ cXyz mPrpOpenPos;
    /* 0x878 */ JPABaseEmitter* mpPrpOpenEmitter;
    /* 0x87C */ JPABaseEmitter* mpDrugPotEmitter[3];
    /* 0x888 */ JPABaseEmitter* mpDrugMadeEmitter;
    /* 0x88C */ JPABaseEmitter* mpDanceEmitter[2];
    /* 0x894 */ s16 mDanceTimer;
    /* 0x898 */ fpc_ProcID mSeedID[4];
    /* 0x8A8 */ s8 mFlyState;
    /* 0x8A9 */ s8 mMoveState;
    /* 0x8AA */ s8 mbPathMove;
    /* 0x8AB */ s8 mActIdx;
    /* 0x8AC */ s8 mActNo;
    /* 0x8AD */ u8 mAnmAtr;
    /* 0x8AE */ u8 mAnmTag;
    /* 0x8AF */ s8 mAnmNum;
    /* 0x8B0 */ s8 mOrder;
    /* 0x8B1 */ s8 mStatus;
    /* 0x8B2 */ s8 mPrevStatus;
    /* 0x8B3 */ s8 mLookMode;
    /* 0x8B4 */ s8 mType;
    /* 0x8B5 */ s8 mSpecificType;
    /* 0x8B6 */ s8 mActionStatus;
    /* 0x8B7 */ s8 mbAnmAtrSet;
}; // Size: 0x8B8

class daNpc_Bj1_childHIO_c : public mDoHIO_entry_c {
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
        /* 0x12 */ s16 mCalcAngleTarget;
        /* 0x14 */ f32 mAttPosOffsetY;
        /* 0x18 */ u8 mDebugDisp;
        /* 0x1C */ f32 m1C;
        /* 0x20 */ s16 mFlyTime;
        /* 0x22 */ s16 mFlyAngleScale;
        /* 0x24 */ s16 mFlyAngleMaxStep;
        /* 0x26 */ s16 m26;
        /* 0x28 */ f32 mFlyUpThreshold;
        /* 0x2C */ f32 mFlySpeedY;
        /* 0x30 */ f32 mFlyAccelY;
        /* 0x34 */ f32 mFlySpeed;
        /* 0x38 */ f32 mFlySpeedStep;
        /* 0x3C */ f32 mLandHeight;
        /* 0x40 */ s16 mPrpMaxSpeed;
        /* 0x42 */ s16 mPrpAccel;
        /* 0x44 */ s16 m44;
        /* 0x46 */ s16 mPrpTakeOffSpeed;
        /* 0x48 */ f32 mFlyMovDist;
        /* 0x4C */ s16 mFlyMovAngle;
        /* 0x4E */ s16 mWalkAngleScale;
        /* 0x50 */ s16 mWalkAngleMaxStep;
        /* 0x52 */ s16 m52;
        /* 0x54 */ f32 mWalkAnmRate;
        /* 0x58 */ f32 mWalkSpeed;
        /* 0x5C */ f32 mWalkSpeedStep;
        /* 0x60 */ f32 mWalkGoalR;
    }; // Size: 0x64

    daNpc_Bj1_childHIO_c();
    virtual ~daNpc_Bj1_childHIO_c() {}

    void genMessage(JORMContext* ctx) { UNUSED(ctx); }

public:
    /* 0x04 */ hio_prm_c mPrm;
    /* 0x68 */ int mNo;
}; // Size: 0x6C

class daNpc_Bj1_HIO_c : public mDoHIO_entry_c {
public:
    daNpc_Bj1_HIO_c();
    virtual ~daNpc_Bj1_HIO_c() {}

    void genMessage(JORMContext* ctx) { UNUSED(ctx); }

public:
    /* 0x04 */ s8 mNo;
    /* 0x08 */ int mCount;
    /* 0x0C */ daNpc_Bj1_childHIO_c mChild[9];
}; // Size: 0x3D8

#endif /* D_A_NPC_BJ1_H */
