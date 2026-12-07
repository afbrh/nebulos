#ifndef D_A_NPC_KG2_H
#define D_A_NPC_KG2_H

#include "SSystem/SComponent/c_phase.h"
#include "d/d_npc.h"
#include "f_op/f_op_actor.h"
#include "m_Do/m_Do_ext.h"
#include "m_Do/m_Do_hostIO.h"

class J3DAnmTexPattern;
class J3DModel;

class daNpc_Kg2_c : public fopNpc_npc_c {
public:
    typedef BOOL (daNpc_Kg2_c::*ActionFunc)(void*);

    cXyz* getAttentionBasePos() { return &mHeadPos; }
    cXyz* getEyePos() { return &mEyePos; }
    s8 getHeadJntNum() { return m_jnt.getHeadJntNum(); }
    s8 getBackboneJntNum() { return m_jnt.getBackboneJntNum(); }
    s16 getHead_x() { return m_jnt.getHead_x(); }
    s16 getHead_y() { return m_jnt.getHead_y(); }
    s16 getBackbone_x() { return m_jnt.getBackbone_x(); }
    s16 getBackbone_y() { return m_jnt.getBackbone_y(); }
    void seStart(u32) {}
    BOOL setAction(ActionFunc i_action, void* i_param) {
        if (mAction != i_action) {
            if (mAction) {
                mActionStatus = -1;
                (this->*mAction)(i_param);
            }
            mAction = i_action;
            mActionStatus = 0;
            (this->*mAction)(i_param);
        }
        return TRUE;
    }
    static void setCanonGameResult(u8 result) { canon_game_result = result; }

    void set_mtx();
    BOOL initTexPatternAnm(bool);
    void playTexPatternAnm();
    void setAnm(s8, f32);
    void subAnm();
    bool chkAttention(cXyz, s16);
    void eventOrder();
    void checkOrder();
    u32 getMsg();
    u16 next_msgStatus(u32*);
    void anmAtr(u16);
    void setAttention();
    void lookBack();
    BOOL CreateHeap();
    BOOL CreateInit();
    void wait01();
    void talk01();
    BOOL evn_setAnm_init(int);
    BOOL evn_setAnm();
    BOOL evn_jnt_lock_init(int);
    BOOL evn_talk_init(int);
    BOOL evn_talk();
    BOOL evn_createItem_init(int);
    BOOL privateCut();
    BOOL processMove();
    BOOL wait_action(void*);
    BOOL event_wait_action(void*);
    cPhs_State _create();
    BOOL _delete();
    BOOL _execute();
    BOOL _draw();

    static void init() {
        canon_game_result = 0;
    }

    static s8 canon_game_result;
    static daNpc_Kg2_c* l_kg2_pointer;

public:
    /* 0x6C4 */ s8 m_handL_num;
    /* 0x6C8 */ request_of_phase_process_class mPhs;
    /* 0x6D0 */ u32 mShadowId;
    /* 0x6D4 */ J3DModel* mpHandModel;
    /* 0x6D8 */ mDoExt_btpAnm mHandBtpAnm;
    /* 0x6EC */ J3DAnmTexPattern* m_btp;
    /* 0x6F0 */ mDoExt_btpAnm mBtpAnm;
    /* 0x704 */ u8 mBtpFrame;
    /* 0x706 */ s16 mBlinkTimer;
    /* 0x708 */ cXyz mEyePos;
    /* 0x714 */ cXyz mHeadPos;
    /* 0x720 */ s16 mHeadTurnSpeed;
    /* 0x722 */ u8 m722[0x724 - 0x722];
    /* 0x724 */ csXyz mInitAngle;
    /* 0x72A */ u8 m72A[0x72C - 0x72A];
    /* 0x72C */ u8 mbAttention;
    /* 0x72D */ u8 mbTalkReq;
    /* 0x72E */ u8 m72E[0x734 - 0x72E];
    /* 0x734 */ u8 mbTalked;
    /* 0x735 */ u8 m735;
    /* 0x736 */ u8 mbHandModelDraw;
    /* 0x737 */ u8 mHandBtpFrame;
    /* 0x738 */ u8 mbNight;
    /* 0x739 */ s8 mEvnAnmCount;
    /* 0x73A */ u8 m73A[0x73C - 0x73A];
    /* 0x73C */ ActionFunc mAction; // 12 bytes with MWCC; offsets after this only hold on GameCube
    /* 0x748 */ s8 mBtpIdx;
    /* 0x749 */ s8 mAnmIdx;
    /* 0x74C */ u32 mMsgNo;
    /* 0x750 */ s8 mEventOrder;
    /* 0x754 */ int mEventNo;
    /* 0x758 */ s16 mEventIdx[4];
    /* 0x760 */ s8 mMode;
    /* 0x761 */ u8 m761[0x763 - 0x761];
    /* 0x763 */ s8 mActionStatus;
}; // Size: 0x764

#if !TARGET_PC
STATIC_ASSERT(sizeof(daNpc_Kg2_c) == 0x764);
#endif

class daNpc_Kg2_HIO_c : public mDoHIO_entry_c {
public:
    daNpc_Kg2_HIO_c();
    virtual ~daNpc_Kg2_HIO_c() {}

    void genMessage(JORMContext* ctx) {}

public:
    /* 0x04 */ s8 mNo;
    /* 0x08 */ dNpc_HIO_c mNpc;
    /* 0x30 */ u8 m30;
}; // Size: 0x34

#endif /* D_A_NPC_KG2_H */
