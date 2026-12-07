#ifndef D_A_NPC_PF1_H
#define D_A_NPC_PF1_H

#include "f_op/f_op_actor.h"
#include "d/d_npc.h"

class J3DNode;

class daNpc_Pf1_c : public fopNpc_npc_c {
public:
    typedef int (daNpc_Pf1_c::*ActionFunc)(void*);

    struct anm_prm_c {
        /* 0x00 */ s8 mAnmNum;
        /* 0x01 */ s8 mBtpNum;
        /* 0x04 */ f32 mMorf;
        /* 0x08 */ f32 mPlaySpeed;
        /* 0x0C */ int mLoopMode;
    };  // Size: 0x10

    void _nodeCB_Head(J3DNode*, J3DModel*);
    void _nodeCB_BackBone(J3DNode*, J3DModel*);
    bool init_PF1_0();
    bool createInit();
    void play_animation();
    void setMtx(bool);
    int bckResID(int);
    int btpResID(int);
    bool setBtp(s8, bool);
    bool init_texPttrnAnm(s8, bool);
    void play_btp_anm();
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
    u32 getMsg_PF1_0();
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
    int isEventEntry();
    void event_proc(int);
    bool set_action(ActionFunc, void*);
    void setStt(s8);
    void createTama(f32);
    bool chk_areaIN(f32, cXyz);
    bool endEvent_check();
    bool startEvent_check();
    void set_pthPoint(u8);
    bool chk_attn();
    void setBikon(cXyz);
    void delBikon();
    BOOL wait_1();
    BOOL regret();
    BOOL attk_1();
    BOOL walk_1();
    BOOL wait_2();
    BOOL wait_3();
    BOOL talk_1();
    int wait_action1(void*);
    u8 demo();
    void shadowDraw();
    BOOL _draw();
    BOOL _execute();
    BOOL _delete();
    cPhs_State _create();
    BOOL bodyCreateHeap();
    BOOL CreateHeap();

public:
    /* 0x6C4 */ request_of_phase_process_class mPhs;
    /* 0x6CC */ s8 m_hed_jnt_num;
    /* 0x6CD */ s8 m_bbone_jnt_num;
    /* 0x6CE */ char mArcName[6];
    /* 0x6D4 */ u32 mShadowId;
    /* 0x6D8 */ mDoExt_btpAnm mBtpAnm;
    /* 0x6EC */ u8 mBtpAnmFrame;
    /* 0x6EE */ s16 mBlinkTimer;
    /* 0x6F0 */ ActionFunc mCurrActionFunc;
    /* 0x6FC */ u8 field_0x6FC[0x700 - 0x6FC];
    /* 0x700 */ fpc_ProcID mPId;
    /* 0x704 */ dNpc_PathRun_c mPath;
    /* 0x70C */ cXyz mHomePos;
    /* 0x718 */ csXyz mHomeAngle;
    /* 0x71E */ csXyz mAngle;
    /* 0x724 */ u8 field_0x724[0x72C - 0x724];
    /* 0x72C */ cXyz mEyePos;
    /* 0x738 */ cXyz mLookPos;
    /* 0x744 */ u8 field_0x744[0x750 - 0x744];
    /* 0x750 */ cXyz mHeadPos;
    /* 0x75C */ u8 field_0x75C[0x768 - 0x75C];
    /* 0x768 */ cXyz mGndNormal;
    /* 0x774 */ f32 mFrame;
    /* 0x778 */ u8 field_0x778[0x77C - 0x778];
    /* 0x77C */ csXyz mPartsAngle;
    /* 0x782 */ u8 field_0x782[0x784 - 0x782];
    /* 0x784 */ int mActRet;
    /* 0x788 */ s16 mEventIdx[1];
    /* 0x78A */ s16 mEvtNo;
    /* 0x78C */ u8 field_0x78C[0x796 - 0x78C];
    /* 0x796 */ s16 mAttkTimer;
    /* 0x798 */ s16 mTimer;
    /* 0x79A */ u8 field_0x79A[0x79E - 0x79A];
    /* 0x79E */ s16 mLookAngleY;
    /* 0x7A0 */ s8 mAnmEnd;
    /* 0x7A1 */ s8 mAnmLoopCnt;
    /* 0x7A2 */ u8 mItemNo;
    /* 0x7A3 */ u8 field_0x7A3;
    /* 0x7A4 */ u8 field_0x7A4;
    /* 0x7A5 */ u8 mAsked;
    /* 0x7A6 */ u8 field_0x7A6;
    /* 0x7A7 */ bool mResLoaded;
    /* 0x7A8 */ bool mHide;
    /* 0x7A9 */ u8 field_0x7A9;
    /* 0x7AA */ bool mNoShapeAngle;
    /* 0x7AB */ bool mNoDraw;
    /* 0x7AC */ bool mHomeSet;
    /* 0x7AD */ bool mHasAttention;
    /* 0x7AE */ bool mTalkReq;
    /* 0x7AF */ bool mLookLock;
    /* 0x7B0 */ bool mFar;
    /* 0x7B1 */ bool mDemo;
    /* 0x7B2 */ s8 mActIdx;
    /* 0x7B3 */ u8 mAnmAtr;
    /* 0x7B4 */ u8 mAnmTag;
    /* 0x7B5 */ s8 mBtpNum;
    /* 0x7B6 */ s8 mAnmNum;
    /* 0x7B7 */ s8 mOrder;
    /* 0x7B8 */ s8 mStt;
    /* 0x7B9 */ s8 mPrevStt;
    /* 0x7BA */ s8 mLookMode;
    /* 0x7BB */ s8 mNpcNo;
    /* 0x7BC */ s8 mType;
    /* 0x7BD */ s8 mActMode;
    /* 0x7BE */ s8 mMsgAtrCnt;
};  // Size: 0x7C0

#endif /* D_A_NPC_PF1_H */
