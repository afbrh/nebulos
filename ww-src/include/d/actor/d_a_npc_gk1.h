#ifndef D_A_NPC_GK1_H
#define D_A_NPC_GK1_H

#include "f_op/f_op_actor.h"
#include "d/d_npc.h"
#include "m_Do/m_Do_hostIO.h"

class J3DNode;

class daNpc_Gk1_c : public fopNpc_npc_c {
public:
    typedef int (daNpc_Gk1_c::*ActionFunc)(void*);

    struct anm_prm_c {
        /* 0x0 */ s8 bckNum;
        /* 0x1 */ s8 btpNum;
        /* 0x4 */ f32 morf;
        /* 0x8 */ f32 speed;
        /* 0xC */ u32 loopMode;
    }; // Size: 0x10

    void _nodeCB_Head(J3DNode*, J3DModel*);
    void _nodeCB_Neck(J3DNode*, J3DModel*);
    void _nodeCB_BackBone(J3DNode*, J3DModel*);
    bool init_GK1_0();
    bool createInit();
    void play_animation();
    void setMtx(bool);
    s32 bckResID(int);
    s32 btpResID(int);
    bool setBtp(signed char, bool);
    bool init_texPttrnAnm(signed char, bool);
    void play_btp_anm();
    void setAnm_anm(anm_prm_c*);
    void setAnm();
    void chngAnmTag();
    void ctrlAnmTag();
    void chngAnmAtr(unsigned char);
    void ctrlAnmAtr();
    void setAnm_ATR();
    void anmAtr(unsigned short);
    u16 next_msgStatus(u32*);
    u32 getMsg_GK1_0();
    u32 getMsg();
    void eventOrder();
    void checkOrder();
    bool chk_talk();
    bool chk_parts_notMov();
    fopAc_ac_c* searchByID(fpc_ProcID, int*);
    void lookBack();
    bool chkAttention();
    void setAttention(bool);
    bool decideType(int);
    void privateCut(int);
    void endEvent();
    s32 isEventEntry();
    void event_proc(int);
    BOOL set_action(ActionFunc, void*);
    void setStt(signed char);
    bool chk_attn();
    BOOL wait_1();
    BOOL talk_1();
    int wait_action1(void*);
    bool demo();
    void shadowDraw();
    BOOL _draw();
    BOOL _execute();
    BOOL _delete();
    cPhs_State _create();
    BOOL bodyCreateHeap();
    BOOL itemCreateHeap();
    BOOL hat_CreateHeap();
    BOOL CreateHeap();

public:
    /* 0x6C4 */ request_of_phase_process_class mPhs;
    /* 0x6CC */ s8 m_hed_jnt_num;
    /* 0x6CD */ s8 m_bbone_jnt_num;
    /* 0x6CE */ s8 m_nck_jnt_num;
    /* 0x6D0 */ J3DModel* mpHairModel;
    /* 0x6D4 */ J3DModel* mpHatModel;
    /* 0x6D8 */ char mArcName[4];
    /* 0x6DC */ u32 mShadowId;
    /* 0x6E0 */ mDoExt_btpAnm mBtpAnm;
    /* 0x6F4 */ u8 mBtpFrame;
    /* 0x6F6 */ s16 mBlinkTimer;
    /* 0x6F8 */ ActionFunc mCurrentAction;
    /* 0x704 */ u8 field_0x704[0x708 - 0x704];
    /* 0x708 */ fpc_ProcID mLookTargetId;
    /* 0x70C */ u8 field_0x70C[0x714 - 0x70C];
    /* 0x714 */ cXyz mInitPos;
    /* 0x720 */ csXyz mInitAngle;
    /* 0x726 */ csXyz mMdlAngle;
    /* 0x72C */ u8 field_0x72C[0x734 - 0x72C];
    /* 0x734 */ cXyz mEyePos;
    /* 0x740 */ cXyz mLookPos;
    /* 0x74C */ u8 field_0x74C[0x758 - 0x74C];
    /* 0x758 */ cXyz mHeadPos;
    /* 0x764 */ u8 field_0x764[0x770 - 0x764];
    /* 0x770 */ f32 mPrevFrame;
    /* 0x774 */ u8 field_0x774[0x778 - 0x774];
    /* 0x778 */ s16 mPrevAngleY;
    /* 0x77A */ s16 mPrevHeadY;
    /* 0x77C */ s16 mPrevBackboneY;
    /* 0x780 */ s32 mbSetEyePos;
    /* 0x784 */ s16 mEventIdTbl[1];
    /* 0x786 */ s16 mEventIdx;
    /* 0x788 */ u8 field_0x788[0x790 - 0x788];
    /* 0x790 */ s16 m790;
    /* 0x792 */ u8 field_0x792[0x79A - 0x792];
    /* 0x79A */ s16 m79A;
    /* 0x79C */ s8 mbMorfAnimStopped;
    /* 0x79D */ u8 m79D;
    /* 0x79E */ u8 mPreItemNo;
    /* 0x79F */ bool mbLoadComplete;
    /* 0x7A0 */ u8 m7A0;
    /* 0x7A1 */ u8 m7A1;
    /* 0x7A2 */ u8 m7A2;
    /* 0x7A3 */ bool mbFirstExecute;
    /* 0x7A4 */ bool mbAttention;
    /* 0x7A5 */ u8 mbTalkReq;
    /* 0x7A6 */ bool mbHeadOnlyFollow;
    /* 0x7A7 */ u8 mbTurnBack;
    /* 0x7A8 */ bool mbInDemo;
    /* 0x7A9 */ s8 mActIdx;
    /* 0x7AA */ u8 mAnmAttr;
    /* 0x7AB */ u8 mMesgTagInfo;
    /* 0x7AC */ s8 mBtpNum;
    /* 0x7AD */ s8 mBckNum;
    /* 0x7AE */ s8 mOrderType;
    /* 0x7AF */ s8 mStatus;
    /* 0x7B0 */ s8 mPrevStatus;
    /* 0x7B1 */ s8 mLookBackState;
    /* 0x7B2 */ s8 mType;
    /* 0x7B3 */ s8 mSubType;
    /* 0x7B4 */ s8 mActionPhase;
    /* 0x7B5 */ s8 mAnmAtrSet;
    /* 0x7B6 */ u8 field_0x7B6[0x7B8 - 0x7B6];
}; // Size: 0x7B8

class daNpc_Gk1_HIO_c : public mDoHIO_entry_c {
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
        /* 0x12 */ s16 m12;
        /* 0x14 */ f32 mAttnPosOffsetY;
        /* 0x18 */ f32 m18;
    }; // Size: 0x1C

    daNpc_Gk1_HIO_c();
    virtual ~daNpc_Gk1_HIO_c() {}

    void genMessage(JORMContext* ctx) {}

public:
    /* 0x04 */ s8 mNo;
    /* 0x08 */ s32 m8;
    /* 0x0C */ hio_prm_c mPrm;
}; // Size: 0x28

#endif /* D_A_NPC_GK1_H */
