/**
 * d_a_npc_ac1.cpp
 * NPC - Prince Komali (after Dragon Roost Cavern)
 */

#include "d/dolzel_rel.h" // IWYU pragma: keep
#include "d/actor/d_a_npc_ac1.h"
#include "d/d_snap.h"
#include "m_Do/m_Do_ext.h"
#include "m_Do/m_Do_hostIO.h"
#include "JSystem/JUtility/JUTAssert.h"
#include "res/Object/Ac.h"

class daNpc_Ac1_HIO_c : public mDoHIO_entry_c {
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
        /* 0x18 */ s32 m18;
        /* 0x1C */ s16 m1C;
        /* 0x20 */ f32 m20;
        /* 0x24 */ f32 m24;
        /* 0x28 */ f32 m28;
        /* 0x2C */ f32 m2C;
    }; // Size: 0x30

    daNpc_Ac1_HIO_c();
    virtual ~daNpc_Ac1_HIO_c() {}

public:
    /* 0x04 */ s8 mNo;
    /* 0x08 */ int m08;
    /* 0x0C */ hio_prm_c mPrmTbl;
}; // Size: 0x3C

static daNpc_Ac1_HIO_c l_HIO;
static fopAc_ac_c* l_check_inf[20];
static int l_check_wrk;

/* 000000EC-00000150       .text __ct__15daNpc_Ac1_HIO_cFv */
daNpc_Ac1_HIO_c::daNpc_Ac1_HIO_c() {
    static hio_prm_c a_prm_tbl = {
        /* mMaxHeadX       */ 0x2000,
        /* mMaxHeadY       */ 0x2710,
        /* mMinHeadX       */ -0x1000,
        /* mMinHeadY       */ -0x2710,
        /* mMaxBackboneX   */ 0x0000,
        /* mMaxBackboneY   */ 0x1770,
        /* mMinBackboneX   */ 0x0000,
        /* mMinBackboneY   */ -0x1770,
        /* mMaxTurnStep    */ 0x0708,
        /* mMaxHeadTurnVel */ 0x0578,
        /* mAttnOffsetY    */ 150.0f,
        /* m18             */ 6,
        /* m1C             */ 0x0400,
        /* m20             */ 0.5f,
        /* m24             */ 3.0f,
        /* m28             */ 0.1f,
        /* m2C             */ 40.0f,
    };
    memcpy(&mPrmTbl, &a_prm_tbl, sizeof(hio_prm_c));
    mNo = -1;
    m08 = -1;
}

/* 00000198-000001E4       .text nodeCallBack_Wng__FP7J3DNodei */
static BOOL nodeCallBack_Wng(J3DNode* node, int calcTiming) {
    if (calcTiming == J3DNodeCBCalcTiming_In) {
        J3DModel* model = j3dSys.getModel();
        daNpc_Ac1_c* i_this = (daNpc_Ac1_c*)model->getUserArea();
        if (i_this != NULL) {
            i_this->nodeWngControl(node, model);
        }
    }
    return TRUE;
}

/* 000001E4-00000294       .text nodeWngControl__11daNpc_Ac1_cFP7J3DNodeP8J3DModel */
void daNpc_Ac1_c::nodeWngControl(J3DNode* node, J3DModel* model) {
    J3DJoint* joint = (J3DJoint*)node;
    int jntNo = joint->getJntNo();
    mDoMtx_stack_c::copy(model->getAnmMtx(jntNo));
    if (jntNo == m_wngL1_jnt_num) {
        cMtx_copy(mArmLMtx, J3DSys::mCurrentMtx);
        cMtx_copy(mArmLMtx, model->getAnmMtx(jntNo));
    }
    if (jntNo == m_wngR1_jnt_num) {
        cMtx_copy(mArmRMtx, J3DSys::mCurrentMtx);
        cMtx_copy(mArmRMtx, model->getAnmMtx(jntNo));
    }
}

/* 00000294-000002E0       .text nodeCallBack_Arm__FP7J3DNodei */
static BOOL nodeCallBack_Arm(J3DNode* node, int calcTiming) {
    if (calcTiming == J3DNodeCBCalcTiming_In) {
        J3DModel* model = j3dSys.getModel();
        daNpc_Ac1_c* i_this = (daNpc_Ac1_c*)model->getUserArea();
        if (i_this != NULL) {
            i_this->nodeArmControl(node, model);
        }
    }
    return TRUE;
}

/* 000002E0-00000390       .text nodeArmControl__11daNpc_Ac1_cFP7J3DNodeP8J3DModel */
void daNpc_Ac1_c::nodeArmControl(J3DNode* node, J3DModel* model) {
    J3DJoint* joint = (J3DJoint*)node;
    int jntNo = joint->getJntNo();
    mDoMtx_stack_c::copy(model->getAnmMtx(jntNo));
    if (jntNo == m_armL1_jnt_num) {
        cMtx_copy(mArmLMtx, J3DSys::mCurrentMtx);
        cMtx_copy(mArmLMtx, model->getAnmMtx(jntNo));
    }
    if (jntNo == m_armR1_jnt_num) {
        cMtx_copy(mArmRMtx, J3DSys::mCurrentMtx);
        cMtx_copy(mArmRMtx, model->getAnmMtx(jntNo));
    }
}

/* 00000390-000003DC       .text nodeCallBack_Ac1__FP7J3DNodei */
static BOOL nodeCallBack_Ac1(J3DNode* node, int calcTiming) {
    if (calcTiming == J3DNodeCBCalcTiming_In) {
        J3DModel* model = j3dSys.getModel();
        daNpc_Ac1_c* i_this = (daNpc_Ac1_c*)model->getUserArea();
        if (i_this != NULL) {
            i_this->nodeAc1Control(node, model);
        }
    }
    return TRUE;
}

/* 000003DC-0000056C       .text nodeAc1Control__11daNpc_Ac1_cFP7J3DNodeP8J3DModel */
void daNpc_Ac1_c::nodeAc1Control(J3DNode* node, J3DModel* model) {
    static cXyz a_eye_pos_off(20.0f, 18.0f, 0.0f);

    J3DJoint* joint = (J3DJoint*)node;
    int jntNo = joint->getJntNo();
    mDoMtx_stack_c::copy(model->getAnmMtx(jntNo));
    if (jntNo == m_hed_jnt_num) {
        mDoMtx_stack_c::XrotM(m_jnt.getHead_y());
        mDoMtx_stack_c::ZrotM(-m_jnt.getHead_x());
        mDoMtx_stack_c::multVec(&a_eye_pos_off, &mHeadEyePos);
    }
    if (jntNo == m_bbone_jnt_num) {
        mDoMtx_stack_c::XrotM(m_jnt.getBackbone_y());
        mDoMtx_stack_c::ZrotM(-m_jnt.getBackbone_x());
    }
    if (jntNo == m_arm_L_jnt_num) {
        cMtx_copy(mDoMtx_stack_c::get(), mArmLMtx);
    }
    if (jntNo == m_arm_R_jnt_num) {
        cMtx_copy(mDoMtx_stack_c::get(), mArmRMtx);
    }
    cMtx_copy(mDoMtx_stack_c::get(), J3DSys::mCurrentMtx);
    model->setAnmMtx(jntNo, mDoMtx_stack_c::get());
}

/* 000005A8-00000640       .text init_AC1_0__11daNpc_Ac1_cFv */
BOOL daNpc_Ac1_c::init_AC1_0() {
    bool ret = dComIfGs_isEventBit(dSv_event_flag_c::UNK_2E04) != 0;
    if (ret) {
        dComIfGs_isEventBit(dSv_event_flag_c::UNK_1580);
        set_action(&daNpc_Ac1_c::wait_action1, NULL);
    }
    return ret;
}

/* 00000640-000007C8       .text createInit__11daNpc_Ac1_cFv */
BOOL daNpc_Ac1_c::createInit() {
    attention_info.flags = fopAc_Attn_LOCKON_TALK_e | fopAc_Attn_ACTION_SPEAK_e;
    attention_info.distances[fopAc_Attn_TYPE_TALK_e] = 0xA9;
    attention_info.distances[fopAc_Attn_TYPE_SPEAK_e] = 0xA9;
    gravity = -4.5f;
    mHomePos = current.pos;

    u8 pathIdx = (fopAcM_GetParam(this) >> 16) & 0xFF;
    if (pathIdx != 0xFF) {
        mPathRun.setInf(pathIdx, current.roomNo, 1);
        if (mPathRun.isPath()) {
            fopAcM_OffStatus(this, fopAcStts_NOCULLEXEC_e);
        } else {
            return FALSE;
        }
    }

    mEventCutAc.setActorInfo2("Ac1", this);
    mAnmNum = 4;

    BOOL ret;
    switch (mSubType) {
    case 0:
        ret = init_AC1_0();
        break;
    default:
        ret = FALSE;
        break;
    }

    if (ret) {
        shape_angle = current.angle;
    } else {
        return FALSE;
    }

    mStts.Init(0xFF, 0xFF, this);
    mCyl.SetStts(&mStts);
    mCyl.Set(dNpc_cyl_src);
    mpMorf->setMorf(0.0f);
    if (mbUseArm) {
        mpArmMorf->setMorf(0.0f);
    } else {
        mpWngMorf->setMorf(0.0f);
    }
    setMtx(true);
    return TRUE;
}

/* 000007C8-00000988       .text setMtx__11daNpc_Ac1_cFb */
void daNpc_Ac1_c::setMtx(bool i_setEyePos) {
    if (!mbDemo) {
        plyTexPttrnAnm();
        mbAnmEnd = mpMorf->play(&eyePos, 0, 0);
        if (mpMorf->getFrame() < mPrevMorfFrame) {
            mbAnmEnd = true;
        }
        mPrevMorfFrame = mpMorf->getFrame();
        if (mbUseArm) {
            mpArmMorf->play(&eyePos, 0, 0);
        } else {
            mpWngMorf->play(&eyePos, 0, 0);
        }
        mObjAcch.CrrPos(*dComIfG_Bgsp());
    }

    tevStr.mRoomNo = dComIfG_Bgsp()->GetRoomId(mObjAcch.m_gnd);
    tevStr.mEnvrIdxOverride = dComIfG_Bgsp()->GetPolyColor(mObjAcch.m_gnd);

    mDoMtx_stack_c::transS(current.pos);
    mDoMtx_stack_c::YrotM(current.angle.y);
    mpMorf->getModel()->setBaseTRMtx(mDoMtx_stack_c::get());
    mpMorf->calc();
    if (!mbUseArm) {
        mpWngMorf->calc();
    } else {
        mpArmMorf->calc();
    }

    if (mpItmModel != NULL && mbUseArm) {
        mpItmModel->setBaseTRMtx(mpArmMorf->getModel()->getAnmMtx(m_hnd_R_jnt_num));
        mpItmModel->calc();
    }
    setAttention(i_setEyePos);
}

/* 00000988-0000099C       .text anmNum_toResID__11daNpc_Ac1_cFi */
int daNpc_Ac1_c::anmNum_toResID(int i_anmNum) {
    static const int a_bck_resID_tbl[] = {
        dRes_ID_AC_BCK_AC_WAIT01_e,
        dRes_ID_AC_BCK_AC_TALK01_e,
        dRes_ID_AC_BCK_AC_TALK02_e,
        dRes_ID_AC_BCK_AC_WAIT02_e,
    };
    return a_bck_resID_tbl[i_anmNum];
}

/* 0000099C-000009B0       .text wingAnmNum_toResID__11daNpc_Ac1_cFi */
int daNpc_Ac1_c::wingAnmNum_toResID(int i_anmNum) {
    static const int a_bck_resID_tbl[] = {
        dRes_ID_AC_BCK_ACARM_WAIT01_e,
        dRes_ID_AC_BCK_ACARM_TALK01_e,
        dRes_ID_AC_BCK_ACARM_TALK02_e,
        dRes_ID_AC_BCK_ACARM_WAIT02_e,
    };
    return a_bck_resID_tbl[i_anmNum];
}

/* 000009B0-000009C4       .text btpNum_toResID__11daNpc_Ac1_cFi */
int daNpc_Ac1_c::btpNum_toResID(int i_btpNum) {
    static const int a_btp_resID_tbl[] = {
        dRes_ID_AC_BTP_MABA_e,
        dRes_ID_AC_BTP_KOMARI_e,
        dRes_ID_AC_BTP_WARAI_e,
    };
    return a_btp_resID_tbl[i_btpNum];
}

/* 000009C4-00000AD4       .text setBtp__11daNpc_Ac1_cFbi */
BOOL daNpc_Ac1_c::setBtp(bool i_modify, int i_btpNum) {
    J3DModelData* modelData = mpMorf->getModel()->getModelData();
    m_hed_tex_pttrn = (J3DAnmTexPattern*)dComIfG_getObjectIDRes("Ac", btpNum_toResID(i_btpNum));
    JUT_ASSERT(0x216, m_hed_tex_pttrn != NULL);
    BOOL ret = mBtpAnm.init(modelData, m_hed_tex_pttrn, TRUE, J3DFrameCtrl::EMode_LOOP, 1.0f, 0, -1, i_modify, FALSE) == TRUE;
    if (ret) {
        mBtpFrame = 0;
        mBlinkTimer = 0;
    }
    return ret;
}

/* 00000AD4-00000AFC       .text iniTexPttrnAnm__11daNpc_Ac1_cFb */
BOOL daNpc_Ac1_c::iniTexPttrnAnm(bool i_modify) {
    return setBtp(i_modify, mBtpNum);
}

/* 00000AFC-00000BA8       .text plyTexPttrnAnm__11daNpc_Ac1_cFv */
void daNpc_Ac1_c::plyTexPttrnAnm() {
    if (mBtpNum != 0 || cLib_calcTimer(&mBlinkTimer) == 0) {
        mBtpFrame++;
        s16 frameMax = m_hed_tex_pttrn->getFrameMax();
        if (mBtpFrame >= frameMax) {
            if (mBtpNum != 0) {
                mBtpFrame = frameMax;
            } else {
                mBlinkTimer = 30.0f + cM_rndF(60.0f);
                mBtpFrame = 0;
            }
        }
    }
}

/* 00000BA8-00000BE4       .text setAnm_tex__11daNpc_Ac1_cFSc */
void daNpc_Ac1_c::setAnm_tex(s8 i_btpNum) {
    if (mBtpNum != i_btpNum) {
        mBtpNum = i_btpNum;
        iniTexPttrnAnm(true);
    }
}

/* 00000BE4-00000D0C       .text setAnm_anm__11daNpc_Ac1_cFPQ211daNpc_Ac1_c9anm_prm_c */
BOOL daNpc_Ac1_c::setAnm_anm(daNpc_Ac1_c::anm_prm_c* i_prm) {
    if (mAnmNum == i_prm->mAnmNum) {
        return TRUE;
    }

    mAnmNum = i_prm->mAnmNum;
    dNpc_setAnmIDRes(mpMorf, i_prm->mLoopMode, i_prm->mMorf, i_prm->mSpeed, anmNum_toResID(mAnmNum), -1, "Ac");
    int wingResID = wingAnmNum_toResID(mAnmNum);
    mbUseArm = i_prm->mArmType == 1;
    if (mbUseArm) {
        dNpc_setAnmIDRes(mpArmMorf, i_prm->mLoopMode, i_prm->mMorf, i_prm->mSpeed, wingResID, -1, "Ac");
    } else {
        dNpc_setAnmIDRes(mpWngMorf, i_prm->mLoopMode, i_prm->mMorf, i_prm->mSpeed, wingResID, -1, "Ac");
    }
    mPrevMorfFrame = 0.0f;
    m859 = 0;
    mbAnmEnd = 0;
    return TRUE;
}

/* 00000D0C-00000D8C       .text setAnm__11daNpc_Ac1_cFv */
BOOL daNpc_Ac1_c::setAnm() {
    static anm_prm_c a_anm_prm_tbl[] = {
        {-1, -1, 0.0f, 0.0f, -1, -1},
        {0, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP, 1},
        {-1, -1, 0.0f, 0.0f, -1, -1},
    };

    if (a_anm_prm_tbl[mStatus].mBtpNum >= 0) {
        setAnm_tex(a_anm_prm_tbl[mStatus].mBtpNum);
    }
    if (a_anm_prm_tbl[mStatus].mAnmNum >= 0) {
        setAnm_anm(&a_anm_prm_tbl[mStatus]);
    }
    return TRUE;
}

/* 00000D8C-00000D90       .text chg_anmTag__11daNpc_Ac1_cFv */
void daNpc_Ac1_c::chg_anmTag() {}

/* 00000D90-00000D94       .text control_anmTag__11daNpc_Ac1_cFv */
void daNpc_Ac1_c::control_anmTag() {}

/* 00000D94-00000DD8       .text chg_anmAtr__11daNpc_Ac1_cFUc */
void daNpc_Ac1_c::chg_anmAtr(u8 i_atr) {
    if (i_atr >= 6 || i_atr == mAnmAtr) {
        return;
    }
    mAnmAtr = i_atr;
    setAnm_ATR(1);
}

/* 00000DD8-00000DE4       .text control_anmAtr__11daNpc_Ac1_cFv */
void daNpc_Ac1_c::control_anmAtr() {
    switch (mAnmAtr) {
    case 6:
        break;
    }
}

/* 00000DE4-00000E4C       .text setAnm_ATR__11daNpc_Ac1_cFi */
void daNpc_Ac1_c::setAnm_ATR(int i_setTex) {
    static anm_prm_c a_anm_prm_tbl[] = {
        {0, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP, 1},
        {1, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP, 1},
        {2, 1, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP, 1},
        {3, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP, 1},
        {1, 2, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP, 1},
        {1, 1, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP, 1},
    };

    if (i_setTex) {
        setAnm_tex(a_anm_prm_tbl[mAnmAtr].mBtpNum);
    }
    setAnm_anm(&a_anm_prm_tbl[mAnmAtr]);
}

/* 00000E4C-00000F10       .text anmAtr__11daNpc_Ac1_cFUs */
void daNpc_Ac1_c::anmAtr(u16 i_msgStatus) {
    switch (i_msgStatus) {
    case fopMsgStts_MSG_TYPING_e: {
        if (mAtrCount == 0) {
            mAnmAtr = 0xFF;
            chg_anmAtr(dComIfGp_getMesgAnimeAttrInfo());
            mAtrCount++;
        }
        u8 tag = dComIfGp_getMesgAnimeTagInfo();
        dComIfGp_clearMesgAnimeTagInfo();
        if (tag != 0xFF && mAnmTag != tag) {
            mAnmTag = tag;
            chg_anmTag();
        }
        break;
    }
    case fopMsgStts_MSG_DISPLAYED_e:
        mAtrCount = 0;
        break;
    }
    control_anmTag();
    control_anmAtr();
}

/* 00000F10-00000F60       .text eventOrder__11daNpc_Ac1_cFv */
void daNpc_Ac1_c::eventOrder() {
    if (mEventState == 1 || mEventState == 2) {
        eventInfo.onCondition(dEvtCnd_CANTALK_e);
        if (mEventState == 1) {
            fopAcM_orderSpeakEvent(this);
        }
    }
}

/* 00000F60-00000FA0       .text checkOrder__11daNpc_Ac1_cFv */
void daNpc_Ac1_c::checkOrder() {
    if (eventInfo.checkCommandDemoAccrpt()) {
        return;
    }
    if (eventInfo.checkCommandTalk()) {
        if (mEventState == 1 || mEventState == 2) {
            mEventState = 0;
            mbTalkReq = true;
        }
    }
}

/* 00000FA0-0000103C       .text chk_talk__11daNpc_Ac1_cFv */
bool daNpc_Ac1_c::chk_talk() {
    bool ret = true;
    mItemNo = 0xFF;
    if (dComIfGp_event_chkTalkXY()) {
        if (dComIfGp_evmng_ChkPresentEnd()) {
            mItemNo = dComIfGp_event_getPreItemNo();
        } else {
            ret = false;
        }
    }
    return ret;
}

/* 0000103C-0000107C       .text chk_partsNotMove__11daNpc_Ac1_cFv */
bool daNpc_Ac1_c::chk_partsNotMove() {
    return mPrevHeadY == m_jnt.getHead_y() && mPrevBackboneY == m_jnt.getBackbone_y() &&
           mPrevAngleY == current.angle.y;
}

/* 0000107C-0000121C       .text lookBack__11daNpc_Ac1_cFv */
void daNpc_Ac1_c::lookBack() {
    mPrevHeadY = m_jnt.getHead_y();
    mPrevBackboneY = m_jnt.getBackbone_y();
    mPrevAngleY = current.angle.y;

    cXyz srcPos = current.pos;
    srcPos.y = eyePos.y;
    cXyz dstPos(0.0f, 0.0f, 0.0f);
    cXyz* dstPos_p = NULL;
    s16 targetY = current.angle.y;
    bool headOnly = mbHeadOnlyFollow;

    switch (mLookBackState) {
    case 1:
        dstPos = dNpc_playerEyePos(-20.0f);
        dstPos_p = &dstPos;
        srcPos = current.pos;
        srcPos.y = eyePos.y;
        break;
    case 2:
        dstPos = mHomePos;
        dstPos_p = &dstPos;
        srcPos = current.pos;
        srcPos.y = eyePos.y;
        break;
    case 3:
        targetY = mLookTargetAngleY;
        break;
    }

    cLib_addCalcAngleS2(&mLookAtMaxVel, l_HIO.mPrmTbl.mMaxHeadTurnVel, 4, 0x800);
    if (!m_jnt.trnChk()) {
        mLookAtMaxVel = 0;
    }
    m_jnt.lookAtTarget(&current.angle.y, dstPos_p, srcPos, targetY, mLookAtMaxVel, headOnly);
}

/* 0000121C-0000128C       .text next_msgStatus__11daNpc_Ac1_cFPUl */
u16 daNpc_Ac1_c::next_msgStatus(u32* pMsgNo) {
    u16 ret = fopMsgStts_MSG_CONTINUES_e;
    switch (*pMsgNo) {
    case 0x184C:
        *pMsgNo = 0x184D;
        break;
    case 0x184D:
        *pMsgNo = 0x184E;
        break;
    case 0x1850:
        *pMsgNo = 0x1851;
        break;
    case 0x1851:
        *pMsgNo = 0x1852;
        break;
    default:
        ret = fopMsgStts_MSG_ENDS_e;
        break;
    }
    return ret;
}

/* 0000128C-000012AC       .text getBitMask__11daNpc_Ac1_cFv */
s8 daNpc_Ac1_c::getBitMask() {
    s8 mask = 0;
    switch (mSubType) {
    case 0:
        mask = 0x10;
        break;
    }
    return mask;
}

/* 000012AC-00001380       .text getMsg_AC1_0__11daNpc_Ac1_cFv */
u32 daNpc_Ac1_c::getMsg_AC1_0() {
    s8 reg = dComIfGs_getEventReg(dSv_event_flag_c::UNK_B8FF);
    s8 mask = getBitMask();
    if (dComIfGs_isEventBit(dSv_event_flag_c::UNK_1580)) {
        if (mask & reg) {
            return 0x1853;
        }
        dComIfGs_setEventReg(dSv_event_flag_c::UNK_B8FF, reg | mask);
        return 0x1850;
    }
    if (mask & reg) {
        return 0x184F;
    }
    dComIfGs_setEventReg(dSv_event_flag_c::UNK_B8FF, reg | mask);
    return 0x184C;
}

/* 00001380-000013BC       .text getMsg__11daNpc_Ac1_cFv */
u32 daNpc_Ac1_c::getMsg() {
    u32 msgNo = 0;
    switch (mSubType) {
    case 0:
        msgNo = getMsg_AC1_0();
        break;
    }
    return msgNo;
}

/* 000013BC-0000143C       .text chkAttention__11daNpc_Ac1_cFv */
bool daNpc_Ac1_c::chkAttention() {
    dAttention_c& attention = dComIfGp_getAttention();
    if (attention.LockonTruth()) {
        return this == attention.LockonTarget(0);
    }
    return this == attention.ActionTarget(0);
}

/* 0000143C-00001494       .text setAttention__11daNpc_Ac1_cFb */
void daNpc_Ac1_c::setAttention(bool i_setEyePos) {
    attention_info.position.set(current.pos.x, current.pos.y + l_HIO.mPrmTbl.mAttnOffsetY, current.pos.z);
    if (mbSetEyePos || i_setEyePos) {
        eyePos.set(mHeadEyePos.x, mHeadEyePos.y, mHeadEyePos.z);
    }
}

/* 00001494-000014B0       .text charDecide__11daNpc_Ac1_cFi */
BOOL daNpc_Ac1_c::charDecide(int) {
    mType = 0;
    mSubType = -1;
    mSubType = 0;
    return TRUE;
}

/* 000014B0-00001508       .text event_actionInit__11daNpc_Ac1_cFi */
void daNpc_Ac1_c::event_actionInit(int i_staffIdx) {
    int* actNo = dComIfGp_evmng_getMyIntegerP(i_staffIdx, "ActNo");
    if (actNo != NULL) {
        mActNo = *actNo;
    }
}

/* 00001508-00001528       .text event_action__11daNpc_Ac1_cFv */
BOOL daNpc_Ac1_c::event_action() {
    switch (mActNo) {
    case 0:
        return TRUE;
    default:
        return TRUE;
    }
}

/* 00001528-00001614       .text privateCut__11daNpc_Ac1_cFi */
void daNpc_Ac1_c::privateCut(int i_staffIdx) {
    static char* a_cut_tbl[] = {
        "ACTION",
    };

    if (i_staffIdx == -1) {
        return;
    }

    mActIdx = dComIfGp_evmng_getMyActIdx(i_staffIdx, a_cut_tbl, ARRAY_SIZE(a_cut_tbl), TRUE, 0);
    if (mActIdx == -1) {
        dComIfGp_evmng_cutEnd(i_staffIdx);
        return;
    }

    if (dComIfGp_evmng_getIsAddvance(i_staffIdx)) {
        switch (mActIdx) {
        case 0:
            event_actionInit(i_staffIdx);
            break;
        }
    }

    BOOL done;
    switch (mActIdx) {
    case 0:
        done = event_action();
        break;
    default:
        done = TRUE;
        break;
    }
    if (done) {
        dComIfGp_evmng_cutEnd(i_staffIdx);
    }
}

/* 00001614-00001634       .text endEvent__11daNpc_Ac1_cFv */
void daNpc_Ac1_c::endEvent() {
    dComIfGp_event_reset();
    mAnmAtr = 0xFF;
}

/* 00001634-0000166C       .text isEventEntry__11daNpc_Ac1_cFv */
int daNpc_Ac1_c::isEventEntry() {
    return dComIfGp_evmng_getMyStaffId(mEventCutAc.getActorName());
}

/* 0000166C-000016C4       .text event_proc__11daNpc_Ac1_cFi */
void daNpc_Ac1_c::event_proc(int i_staffIdx) {
    if (!mEventCutAc.cutProc()) {
        privateCut(i_staffIdx);
    }
    lookBack();
}

/* 000016C4-00001770       .text set_action__11daNpc_Ac1_cFM11daNpc_Ac1_cFPCvPvPv_iPv */
BOOL daNpc_Ac1_c::set_action(ProcFunc i_proc, void* i_arg) {
    if (mCurrProc != i_proc) {
        if (mCurrProc != NULL) {
            mActionStep = 9;
            (this->*mCurrProc)(i_arg);
        }
        mCurrProc = i_proc;
        mActionStep = 0;
        (this->*mCurrProc)(i_arg);
    }
    return TRUE;
}

/* 00001770-000017D4       .text setStt__11daNpc_Ac1_cFSc */
void daNpc_Ac1_c::setStt(s8 i_status) {
    s8 prevStatus = mStatus;
    mTimer = 0;
    mStatus = i_status;
    switch (mStatus) {
    case 2:
        mAnmAtr = 0xFF;
        mLookBackState = 1;
        mPrevStatus = prevStatus;
        m_jnt.setTrn();
        break;
    default:
        setAnm();
        break;
    }
}

/* 000017D4-0000189C       .text wait_1__11daNpc_Ac1_cFv */
BOOL daNpc_Ac1_c::wait_1() {
    if (mEventState == 1 || mEventState >= 3) {
        return TRUE;
    }

    if (mbTalkReq) {
        if (chk_talk()) {
            setStt(2);
        }
        return TRUE;
    }

    mEventState = 2;
    if (mHasAttention) {
        mTimer = 60;
    }
    if (cLib_calcTimer(&mTimer) != 0) {
        mLookBackState = 1;
    } else {
        mLookBackState = 3;
        mLookTargetAngleY = mInitialAngle.y;
        m_jnt.setTrn();
    }
    return TRUE;
}

/* 0000189C-00001978       .text talk_1__11daNpc_Ac1_cFv */
BOOL daNpc_Ac1_c::talk_1() {
    bool ret = chk_partsNotMove();
    if (mpCurrMsg != NULL) {
        mPrevMsgStatus = mpCurrMsg->mStatus;
    } else {
        mPrevMsgStatus = 0;
    }

    talk(1);
    if (mpCurrMsg != NULL) {
        switch (mpCurrMsg->mStatus) {
        case fopMsgStts_BOX_OPENING_e:
        case fopMsgStts_MSG_TYPING_e:
            break;
        case fopMsgStts_MSG_DESTROYED_e:
            dComIfGs_onEventBit(dSv_event_flag_c::UNK_3F02);
            mItemNo = 0xFF;
            mbTalkReq = false;
            setStt(mPrevStatus);
            mTimer = 60;
            endEvent();
            break;
        }
    }
    return ret;
}

/* 00001978-00001A34       .text wait_action1__11daNpc_Ac1_cFPv */
BOOL daNpc_Ac1_c::wait_action1(void*) {
    switch (mActionStep) {
    case 0:
        setStt(1);
        mActionStep++;
        break;
    case 1:
    case 2:
    case 3:
        mHasAttention = chkAttention();
        switch (mStatus) {
        case 1:
            mbSetEyePos = wait_1();
            break;
        case 2:
            mbSetEyePos = talk_1();
            break;
        }
        lookBack();
        break;
    case 9:
        break;
    }
    return TRUE;
}

/* 00001A34-00001B74       .text demo__11daNpc_Ac1_cFv */
u8 daNpc_Ac1_c::demo() {
    if (demoActorID == 0) {
        if (mbDemo) {
            mbDemo = false;
        }
    } else {
        mbDemo = true;
        dDemo_actor_c* demoActor = dComIfGp_demo_getActor(demoActorID);
        if (m_hed_tex_pttrn != NULL) {
            mBtpFrame++;
            s16 frameMax = m_hed_tex_pttrn->getFrameMax();
            if (mBtpFrame >= frameMax) {
                mBtpFrame = frameMax;
            }
        }

        J3DAnmTexPattern* btp = demoActor->getP_BtpData("Ac");
        if (btp != NULL) {
            m_hed_tex_pttrn = btp;
            if (mBtpAnm.init(mpMorf->getModel()->getModelData(), m_hed_tex_pttrn, TRUE,
                             J3DFrameCtrl::EMode_LOOP, 1.0f, 0, -1, true, FALSE))
            {
                mBtpNum = 3;
                mBtpFrame = 0;
            }
        }

        dDemo_setDemoData(this,
                          dDemo_actor_c::ENABLE_TRANS_e | dDemo_actor_c::ENABLE_ROTATE_e |
                              dDemo_actor_c::ENABLE_ANM_e | dDemo_actor_c::ENABLE_ANM_FRAME_e,
                          mpMorf, "Ac");
    }
    return mbDemo;
}

/* 00001B74-00001C70       .text shadowDraw__11daNpc_Ac1_cFv */
void daNpc_Ac1_c::shadowDraw() {
    cXyz pos(current.pos.x, current.pos.y + 150.0f, current.pos.z);
    mShadowId = dComIfGd_setShadow(mShadowId, 1, mpMorf->getModel(), &pos, 800.0f, 40.0f,
                                   current.pos.y, mObjAcch.GetGroundH(), mObjAcch.m_gnd, &tevStr,
                                   0, 1.0f, dDlst_shadowControl_c::getSimpleTex());
    if (mShadowId != 0) {
        if (mbUseArm) {
            dComIfGd_addRealShadow(mShadowId, mpArmMorf->getModel());
        } else {
            dComIfGd_addRealShadow(mShadowId, mpWngMorf->getModel());
        }
        if (mpItmModel != NULL) {
            dComIfGd_addRealShadow(mShadowId, mpItmModel);
        }
    }
}

/* 00001C70-00001DC4       .text _draw__11daNpc_Ac1_cFv */
BOOL daNpc_Ac1_c::_draw() {
    J3DModel* model = mpMorf->getModel();
    J3DModelData* modelData = model->getModelData();

    if (m85D || mbNoDraw) {
        return TRUE;
    }

    g_env_light.settingTevStruct(TEV_TYPE_ACTOR, &current.pos, &tevStr);
    g_env_light.setLightTevColorType(model, &tevStr);
    mBtpAnm.entry(modelData, mBtpFrame);
    mpMorf->entryDL();
    mBtpAnm.remove(modelData);

    if (mbUseArm) {
        g_env_light.setLightTevColorType(mpArmMorf->getModel(), &tevStr);
        mpArmMorf->entryDL();
    } else {
        g_env_light.setLightTevColorType(mpWngMorf->getModel(), &tevStr);
        mpWngMorf->entryDL();
    }

    if (mpItmModel != NULL && mbUseArm) {
        g_env_light.setLightTevColorType(mpItmModel, &tevStr);
        mDoExt_modelEntryDL(mpItmModel);
    }

    shadowDraw();
    dSnap_RegistFig(DSNAP_TYPE_UNK8B, this, 1.0f, 1.0f, 1.0f);
    return TRUE;
}

/* 00001DC4-00001F80       .text _execute__11daNpc_Ac1_cFv */
BOOL daNpc_Ac1_c::_execute() {
    if (!mbExecuted) {
        mInitialPos = current.pos;
        mInitialAngle = current.angle;
        mbExecuted = true;
    }

    m_jnt.setParam(l_HIO.mPrmTbl.mMaxBackboneX, l_HIO.mPrmTbl.mMaxBackboneY,
                   l_HIO.mPrmTbl.mMinBackboneX, l_HIO.mPrmTbl.mMinBackboneY,
                   l_HIO.mPrmTbl.mMaxHeadX, l_HIO.mPrmTbl.mMaxHeadY,
                   l_HIO.mPrmTbl.mMinHeadX, l_HIO.mPrmTbl.mMinHeadY,
                   l_HIO.mPrmTbl.mMaxTurnStep);

    if (m85D && demoActorID == 0) {
        return TRUE;
    }

    mbNoPosMove = false;
    m85D = false;
    checkOrder();
    if (!demo()) {
        int staffIdx = -1;
        if (dComIfGp_event_runCheck() && !eventInfo.checkCommandTalk()) {
            staffIdx = isEventEntry();
        }
        if (staffIdx >= 0) {
            event_proc(staffIdx);
        } else {
            (this->*mCurrProc)(NULL);
        }
        if (!mbNoPosMove) {
            fopAcM_posMoveF(this, mStts.GetCCMoveP());
        }
        if (!mbNoShapeAngle) {
            shape_angle = current.angle;
        }
    }

    eventOrder();
    setMtx(false);
    if (!mbDemo) {
        setCollision(50.0f, 140.0f);
    }
    return TRUE;
}

/* 00001F80-00001FFC       .text _delete__11daNpc_Ac1_cFv */
BOOL daNpc_Ac1_c::_delete() {
    dComIfG_resDelete(&mPhs, "Ac");
    if (heap != NULL) {
        if (mpMorf != NULL) {
            mpMorf->stopZelAnime();
        }
        if (mpWngMorf != NULL) {
            mpWngMorf->stopZelAnime();
        }
        if (mpArmMorf != NULL) {
            mpArmMorf->stopZelAnime();
        }
    }
    return TRUE;
}

/* 00001FFC-0000201C       .text CheckCreateHeap__FP10fopAc_ac_c */
static BOOL CheckCreateHeap(fopAc_ac_c* i_this) {
    return ((daNpc_Ac1_c*)i_this)->CreateHeap();
}

/* 0000201C-0000213C       .text _create__11daNpc_Ac1_cFv */
cPhs_State daNpc_Ac1_c::_create() {
    static u32 a_size_tbl[] = {
        0x272E0,
    };

    fopAcM_ct(this, daNpc_Ac1_c);

    cPhs_State state = dComIfG_resLoad(&mPhs, "Ac");
    if (state != cPhs_COMPLEATE_e) {
        return state;
    }

    if (!charDecide(fopAcM_GetParam(this) & 0xFF)) {
        return cPhs_ERROR_e;
    }

    if (!fopAcM_entrySolidHeap(this, CheckCreateHeap, a_size_tbl[mType])) {
        return cPhs_ERROR_e;
    }

    fopAcM_SetMtx(this, mpMorf->getModel()->getBaseTRMtx());
    fopAcM_setCullSizeBox(this, -50.0f, -20.0f, -50.0f, 50.0f, 140.0f, 50.0f);

    if (!createInit()) {
        return cPhs_ERROR_e;
    }
    return state;
}

/* 0000256C-00002838       .text create_Anm__11daNpc_Ac1_cFv */
J3DModelData* daNpc_Ac1_c::create_Anm() {
    J3DModelData* a_mdl_dat = (J3DModelData*)dComIfG_getObjectIDRes("Ac", dRes_ID_AC_BDL_AC_e);
    JUT_ASSERT(0x6BE, a_mdl_dat != NULL);

    mpMorf = JKR_NEW mDoExt_McaMorf(a_mdl_dat, NULL, NULL,
                                (J3DAnmTransform*)dComIfG_getObjectIDRes("Ac", dRes_ID_AC_BCK_AC_WAIT01_e),
                                J3DFrameCtrl::EMode_LOOP, 1.0f, 0, -1, 1, NULL, 0x80000, 0x11020022);
    if (mpMorf == NULL) {
        return NULL;
    }
    if (mpMorf->getModel() == NULL) {
        mpMorf = NULL;
        return NULL;
    }

    m_hed_jnt_num = a_mdl_dat->getJointName()->getIndex("head");
    JUT_ASSERT(0x6D2, m_hed_jnt_num >= 0);
    m_bbone_jnt_num = a_mdl_dat->getJointName()->getIndex("backbone");
    JUT_ASSERT(0x6D5, m_bbone_jnt_num >= 0);
    m_arm_L_jnt_num = a_mdl_dat->getJointName()->getIndex("armL");
    JUT_ASSERT(0x6D8, m_arm_L_jnt_num >= 0);
    m_arm_R_jnt_num = a_mdl_dat->getJointName()->getIndex("armR");
    JUT_ASSERT(0x6DB, m_arm_R_jnt_num >= 0);
    return a_mdl_dat;
}

/* 00002838-00002A4C       .text create_wng_Anm__11daNpc_Ac1_cFv */
J3DModelData* daNpc_Ac1_c::create_wng_Anm() {
    J3DModelData* a_mdl_dat = (J3DModelData*)dComIfG_getObjectIDRes("Ac", dRes_ID_AC_BDL_ACWING_e);
    JUT_ASSERT(0x6EA, a_mdl_dat != NULL);

    mpWngMorf = JKR_NEW mDoExt_McaMorf(a_mdl_dat, NULL, NULL,
                                   (J3DAnmTransform*)dComIfG_getObjectIDRes("Ac", dRes_ID_AC_BCK_ACARM_WAIT01_e),
                                   J3DFrameCtrl::EMode_LOOP, 1.0f, 0, -1, 1, NULL, 0x80000, 0x11000002);
    if (mpWngMorf == NULL) {
        return NULL;
    }
    if (mpWngMorf->getModel() == NULL) {
        mpWngMorf = NULL;
        return NULL;
    }

    m_wngL1_jnt_num = a_mdl_dat->getJointName()->getIndex("wingL_loc");
    JUT_ASSERT(0x6FF, m_wngL1_jnt_num >= 0);
    m_wngR1_jnt_num = a_mdl_dat->getJointName()->getIndex("wingR_loc");
    JUT_ASSERT(0x702, m_wngR1_jnt_num >= 0);
    return a_mdl_dat;
}

/* 00002A4C-00002CBC       .text create_arm_Anm__11daNpc_Ac1_cFv */
J3DModelData* daNpc_Ac1_c::create_arm_Anm() {
    J3DModelData* a_mdl_dat = (J3DModelData*)dComIfG_getObjectIDRes("Ac", dRes_ID_AC_BDL_ACARM_e);
    JUT_ASSERT(0x711, a_mdl_dat != NULL);

    mpArmMorf = JKR_NEW mDoExt_McaMorf(a_mdl_dat, NULL, NULL,
                                   (J3DAnmTransform*)dComIfG_getObjectIDRes("Ac", dRes_ID_AC_BCK_ACARM_WAIT01_e),
                                   J3DFrameCtrl::EMode_LOOP, 1.0f, 0, -1, 1, NULL, 0x80000, 0x11000002);
    if (mpArmMorf == NULL) {
        return NULL;
    }
    if (mpArmMorf->getModel() == NULL) {
        mpArmMorf = NULL;
        return NULL;
    }

    m_hnd_R_jnt_num = a_mdl_dat->getJointName()->getIndex("handR");
    JUT_ASSERT(0x726, m_hnd_R_jnt_num >= 0);
    m_armL1_jnt_num = a_mdl_dat->getJointName()->getIndex("armL_loc");
    JUT_ASSERT(0x729, m_armL1_jnt_num >= 0);
    m_armR1_jnt_num = a_mdl_dat->getJointName()->getIndex("armR_loc");
    JUT_ASSERT(0x72C, m_armR1_jnt_num >= 0);
    return a_mdl_dat;
}

/* 00002CBC-00002DC8       .text create_itm_Mdl__11daNpc_Ac1_cFv */
BOOL daNpc_Ac1_c::create_itm_Mdl() {
    mpItmModel = NULL;

    J3DModelData* a_mdl_dat;
    if (dComIfGs_isEventBit(dSv_event_flag_c::UNK_1580)) {
        a_mdl_dat = (J3DModelData*)dComIfG_getObjectIDRes("Ac", dRes_ID_AC_BDL_AC_FLOWER02_e);
    } else {
        a_mdl_dat = (J3DModelData*)dComIfG_getObjectIDRes("Ac", dRes_ID_AC_BDL_AC_FLOWER_e);
    }
    JUT_ASSERT(0x744, a_mdl_dat != NULL);

    mpItmModel = mDoExt_J3DModel__create(a_mdl_dat, 0x80000, 0x11000022);
    return TRUE;
}

/* 00002DC8-00003044       .text CreateHeap__11daNpc_Ac1_cFv */
BOOL daNpc_Ac1_c::CreateHeap() {
    J3DModelData* bodyModelData = create_Anm();
    if (bodyModelData == NULL) {
        return FALSE;
    }

    mBtpNum = 0;
    if (!iniTexPttrnAnm(false)) {
        mpMorf = NULL;
        return FALSE;
    }

    J3DModelData* wngModelData = create_wng_Anm();
    if (wngModelData == NULL) {
        mpMorf = NULL;
        return FALSE;
    }

    J3DModelData* armModelData = create_arm_Anm();
    if (armModelData == NULL || !create_itm_Mdl()) {
        mpMorf = NULL;
        mpWngMorf = NULL;
        return FALSE;
    }

    for (u16 i = 0; i < wngModelData->getJointNum(); i++) {
        if (i == m_wngL1_jnt_num || i == m_wngR1_jnt_num) {
            mpWngMorf->getModel()->getModelData()->getJointNodePointer(i)->setCallBack(nodeCallBack_Wng);
        }
    }
    mpWngMorf->getModel()->setUserArea((uintptr_t)this);

    for (u16 i = 0; i < armModelData->getJointNum(); i++) {
        if (i == m_armL1_jnt_num || i == m_armR1_jnt_num) {
            mpArmMorf->getModel()->getModelData()->getJointNodePointer(i)->setCallBack(nodeCallBack_Arm);
        }
    }
    mpArmMorf->getModel()->setUserArea((uintptr_t)this);

    for (u16 i = 0; i < bodyModelData->getJointNum(); i++) {
        if (i == m_hed_jnt_num || i == m_bbone_jnt_num || i == m_arm_L_jnt_num || i == m_arm_R_jnt_num) {
            mpMorf->getModel()->getModelData()->getJointNodePointer(i)->setCallBack(nodeCallBack_Ac1);
        }
    }
    mpMorf->getModel()->setUserArea((uintptr_t)this);

    mAcchCir.SetWall(30.0f, 50.0f);
    mObjAcch.Set(fopAcM_GetPosition_p(this), fopAcM_GetOldPosition_p(this), this, 1, &mAcchCir,
                 fopAcM_GetSpeed_p(this));
    return TRUE;
}

/* 00003044-00003064       .text daNpc_Ac1_Create__FP10fopAc_ac_c */
static cPhs_State daNpc_Ac1_Create(fopAc_ac_c* i_this) {
    return ((daNpc_Ac1_c*)i_this)->_create();
}

/* 00003064-00003084       .text daNpc_Ac1_Delete__FP11daNpc_Ac1_c */
static BOOL daNpc_Ac1_Delete(daNpc_Ac1_c* i_this) {
    return ((daNpc_Ac1_c*)i_this)->_delete();
}

/* 00003084-000030A4       .text daNpc_Ac1_Execute__FP11daNpc_Ac1_c */
static BOOL daNpc_Ac1_Execute(daNpc_Ac1_c* i_this) {
    return ((daNpc_Ac1_c*)i_this)->_execute();
}

/* 000030A4-000030C4       .text daNpc_Ac1_Draw__FP11daNpc_Ac1_c */
static BOOL daNpc_Ac1_Draw(daNpc_Ac1_c* i_this) {
    return ((daNpc_Ac1_c*)i_this)->_draw();
}

/* 000030C4-000030CC       .text daNpc_Ac1_IsDelete__FP11daNpc_Ac1_c */
static BOOL daNpc_Ac1_IsDelete(daNpc_Ac1_c*) {
    return TRUE;
}

static actor_method_class l_daNpc_Ac1_Method = {
    (process_method_func)daNpc_Ac1_Create,
    (process_method_func)daNpc_Ac1_Delete,
    (process_method_func)daNpc_Ac1_Execute,
    (process_method_func)daNpc_Ac1_IsDelete,
    (process_method_func)daNpc_Ac1_Draw,
};

actor_process_profile_definition g_profile_NPC_AC1 = {
    /* Layer ID     */ fpcLy_CURRENT_e,
    /* List ID      */ 0x0007,
    /* List Prio    */ fpcPi_CURRENT_e,
    /* Proc Name    */ fpcNm_NPC_AC1_e,
    /* Proc SubMtd  */ &g_fpcLf_Method.base,
    /* Size         */ sizeof(daNpc_Ac1_c),
    /* Size Other   */ 0,
    /* Parameters   */ 0,
    /* Leaf SubMtd  */ &g_fopAc_Method.base,
    /* Draw Prio    */ fpcDwPi_NPC_AC1_e,
    /* Actor SubMtd */ &l_daNpc_Ac1_Method,
    /* Status       */ 0x07 | fopAcStts_SHOWMAP_e | fopAcStts_NOCULLEXEC_e | fopAcStts_CULL_e | fopAcStts_UNK40000_e,
    /* Group        */ fopAc_NPC_e,
    /* Cull Type    */ fopAc_CULLBOX_CUSTOM_e,
};
