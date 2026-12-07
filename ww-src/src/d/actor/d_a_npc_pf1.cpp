/**
 * d_a_npc_pf1.cpp
 * NPC - Maggie's Father (poor)
 */

#include "d/dolzel_rel.h" // IWYU pragma: keep
#include "d/actor/d_a_npc_pf1.h"
#include "SSystem/SComponent/c_counter.h"
#include "c/c_dylink.h"
#include "d/actor/d_a_tama.h"
#include "d/d_com_inf_game.h"
#include "d/d_snap.h"
#include "f_op/f_op_actor_mng.h"
#include "m_Do/m_Do_hostIO.h"
#include "res/Object/Pf.h"

#define PF1_SHORT2DEG(ang) ((ang) / (65536.0f / 360.0f))
#define PF1_LINK (dComIfGp_getLinkPlayer())

class daNpc_Pf1_HIO_c : public mDoHIO_entry_c {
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
        /* 0x14 */ f32 mAttentionYOffset;
        /* 0x18 */ s16 field_0x18;
        /* 0x1A */ s16 mAngScale;
        /* 0x1C */ s16 mAngMaxStep;
        /* 0x1E */ s16 field_0x1E;
        /* 0x20 */ f32 mWalkAnmRate;
        /* 0x24 */ f32 mWalkSpeed;
        /* 0x28 */ f32 mWalkAccel;
        /* 0x2C */ f32 mAttkAnmRate;
        /* 0x30 */ f32 mAttkSpeed;
        /* 0x34 */ f32 mAttkAccel;
        /* 0x38 */ f32 mStartEvtArea;
        /* 0x3C */ f32 mAttkArea;
    };  // Size: 0x40

    daNpc_Pf1_HIO_c();
    virtual ~daNpc_Pf1_HIO_c() {}

public:
    /* 0x04 */ s8 mNo;
    /* 0x08 */ int field_0x8;
    /* 0x0C */ hio_prm_c mPrmTbl;
};  // Size: 0x4C

static daNpc_Pf1_HIO_c l_HIO;

/* 000000EC-00000150       .text __ct__15daNpc_Pf1_HIO_cFv */
daNpc_Pf1_HIO_c::daNpc_Pf1_HIO_c() {
    static hio_prm_c a_prm_tbl = {
        /* mMaxHeadX         */ 0x2000,
        /* mMaxHeadY         */ 0x38E0,
        /* mMinHeadX         */ (s16)0xEC78,
        /* mMinHeadY         */ (s16)0xC720,
        /* mMaxBackboneX     */ 0x0000,
        /* mMaxBackboneY     */ 0x1C70,
        /* mMinBackboneX     */ 0x0000,
        /* mMinBackboneY     */ (s16)0xE390,
        /* mMaxTurnStep      */ 0x0400,
        /* mMaxHeadTurnVel   */ 0x0400,
        /* mAttentionYOffset */ 70.0f,
        /* field_0x18        */ 0x0000,
        /* mAngScale         */ 0x0008,
        /* mAngMaxStep       */ 0x0400,
        /* field_0x1E        */ 0x0000,
        /* mWalkAnmRate      */ 1.0f,
        /* mWalkSpeed        */ 0.9f,
        /* mWalkAccel        */ 0.3f,
        /* mAttkAnmRate      */ 0.2f,
        /* mAttkSpeed        */ 9.5f,
        /* mAttkAccel        */ 0.6f,
        /* mStartEvtArea     */ 900.0f,
        /* mAttkArea         */ 1050.0f,
    };
    memcpy(&mPrmTbl, &a_prm_tbl, sizeof(hio_prm_c));
    mNo = -1;
    field_0x8 = -1;
}

static const char* l_evn_tbl[1] = {
    "dummy",
};

/* 00000198-000001E4       .text nodeCB_Head__FP7J3DNodei */
static BOOL nodeCB_Head(J3DNode* i_node, int i_param) {
    if (i_param == 0) {
        daNpc_Pf1_c* actor = (daNpc_Pf1_c*)j3dSys.getModel()->getUserArea();
        if (actor != NULL) {
            actor->_nodeCB_Head(i_node, j3dSys.getModel());
        }
    }
    return TRUE;
}

/* 000001E4-0000030C       .text _nodeCB_Head__11daNpc_Pf1_cFP7J3DNodeP8J3DModel */
void daNpc_Pf1_c::_nodeCB_Head(J3DNode* i_node, J3DModel* i_pModel) {
    static cXyz a_eye_pos_off(20.0f, -30.0f, 0.0f);

    s32 jointIdx = ((J3DJoint*)(i_node))->getJntNo();
    mDoMtx_stack_c::copy(i_pModel->getAnmMtx(jointIdx));
    mDoMtx_stack_c::multVecZero(&mHeadPos);
    mDoMtx_stack_c::multVec(&a_eye_pos_off, &mEyePos);
    mDoMtx_stack_c::YrotM(-m_jnt.getHead_y());
    mDoMtx_stack_c::ZrotM(-m_jnt.getHead_x());
    cMtx_copy(mDoMtx_stack_c::get(), J3DSys::mCurrentMtx);
    i_pModel->setAnmMtx(jointIdx, mDoMtx_stack_c::get());
}

/* 00000348-00000394       .text nodeCB_BackBone__FP7J3DNodei */
static BOOL nodeCB_BackBone(J3DNode* i_node, int i_param) {
    if (i_param == 0) {
        daNpc_Pf1_c* actor = (daNpc_Pf1_c*)j3dSys.getModel()->getUserArea();
        if (actor != NULL) {
            actor->_nodeCB_BackBone(i_node, j3dSys.getModel());
        }
    }
    return TRUE;
}

/* 00000394-0000042C       .text _nodeCB_BackBone__11daNpc_Pf1_cFP7J3DNodeP8J3DModel */
void daNpc_Pf1_c::_nodeCB_BackBone(J3DNode* i_node, J3DModel* i_pModel) {
    s32 jointIdx = ((J3DJoint*)(i_node))->getJntNo();
    mDoMtx_stack_c::copy(i_pModel->getAnmMtx(jointIdx));
    mDoMtx_stack_c::XrotM(m_jnt.getBackbone_y());
    mDoMtx_stack_c::ZrotM(m_jnt.getBackbone_x());
    cMtx_copy(mDoMtx_stack_c::get(), J3DSys::mCurrentMtx);
    i_pModel->setAnmMtx(jointIdx, mDoMtx_stack_c::get());
}

/* 0000042C-0000044C       .text CheckCreateHeap__FP10fopAc_ac_c */
static BOOL CheckCreateHeap(fopAc_ac_c* i_this) {
    return ((daNpc_Pf1_c*)i_this)->CreateHeap();
}

/* 0000044C-000004CC       .text init_PF1_0__11daNpc_Pf1_cFv */
bool daNpc_Pf1_c::init_PF1_0() {
    if (dComIfGs_isEventBit(0x2D01)) {
        return false;
    }
    set_action(&daNpc_Pf1_c::wait_action1, NULL);
    return true;
}

/* 000004CC-000006B8       .text createInit__11daNpc_Pf1_cFv */
bool daNpc_Pf1_c::createInit() {
    for (int i = 0; i < ARRAY_SSIZE(l_evn_tbl); i++) {
        mEventIdx[i] = dComIfGp_evmng_getEventIdx(l_evn_tbl[i]);
    }
    mEventCut.setActorInfo2("Pf1", this);

    int weight = 0xFF;
    u8 pathIdx = (fopAcM_GetParam(this) >> 16) & 0xFF;
    if (pathIdx != 0xFF) {
        mPath.setInf(pathIdx, fopAcM_GetRoomNo(this), true);
        if (mPath.getPath() == NULL) {
            return false;
        }
        fopAcM_OffStatus(this, fopAcStts_NOCULLEXEC_e);
        weight = 0xD9;
        set_pthPoint(0);
    }
    if (mPath.getPath() == NULL) {
        return false;
    }

    attention_info.flags = fopAc_Attn_LOCKON_TALK_e | fopAc_Attn_ACTION_SPEAK_e;
    attention_info.distances[fopAc_Attn_TYPE_TALK_e] = 0xA9;
    attention_info.distances[fopAc_Attn_TYPE_SPEAK_e] = 0xA9;
    gravity = -4.5f;
    mAnmNum = 8;

    bool ret;
    switch (mType) {
    case 0:
        ret = init_PF1_0();
        break;
    default:
        ret = false;
        break;
    }
    if (!ret) {
        return false;
    }

    mAngle = current.angle;
    shape_angle = mAngle;
    mStts.Init(weight, 0xFF, this);
    mCyl.SetStts(&mStts);
    mCyl.Set(dNpc_cyl_src);
    mObjAcch.CrrPos(*dComIfG_Bgsp());
    play_animation();
    tevStr.mRoomNo = dComIfG_Bgsp()->GetRoomId(mObjAcch.m_gnd);
    tevStr.mEnvrIdxOverride = dComIfG_Bgsp()->GetPolyColor(mObjAcch.m_gnd);
    mpMorf->setMorf(0.0f);
    setMtx(true);
    return true;
}

/* 000006B8-00000760       .text play_animation__11daNpc_Pf1_cFv */
void daNpc_Pf1_c::play_animation() {
    u32 mtrlSndId = 0;
    play_btp_anm();
    if (mObjAcch.ChkGroundHit()) {
        mtrlSndId = dComIfG_Bgsp()->GetMtrlSndId(mObjAcch.m_gnd);
    }
    mAnmEnd = mpMorf->play(&eyePos, mtrlSndId, dComIfGp_getReverb(fopAcM_GetRoomNo(this)));
    if (mpMorf->getFrame() < mFrame) {
        mAnmEnd = 1;
    }
    mFrame = mpMorf->getFrame();
}

/* 00000760-00000810       .text setMtx__11daNpc_Pf1_cFb */
void daNpc_Pf1_c::setMtx(bool param_1) {
    mpMorf->getModel()->setBaseScale(scale);
    mDoMtx_stack_c::transS(current.pos);
    mDoMtx_stack_c::ZXYrotM(mAngle);
    mpMorf->getModel()->setBaseTRMtx(mDoMtx_stack_c::get());
    mpMorf->calc();
    setAttention(param_1);
}

/* 00000810-00000824       .text bckResID__11daNpc_Pf1_cFi */
int daNpc_Pf1_c::bckResID(int idx) {
    static const int a_resID_tbl[] = {
        dRes_ID_PF_BCK_WAIT01_e,
        dRes_ID_PF_BCK_WALK01_e,
        dRes_ID_PF_BCK_WALK02_e,
        dRes_ID_PF_BCK_CRY_e,
        dRes_ID_PF_BCK_REGRET_e,
        dRes_ID_PF_BCK_SPIT_e,
        dRes_ID_PF_BCK_WISH_e,
        dRes_ID_PF_BCK_TALK01_e,
    };
    return a_resID_tbl[idx];
}

/* 00000824-00000838       .text btpResID__11daNpc_Pf1_cFi */
int daNpc_Pf1_c::btpResID(int idx) {
    static const int a_resID_tbl[] = {
        dRes_ID_PF_BTP_MABA01_e,
        dRes_ID_PF_BTP_MABA01_e,
    };
    return a_resID_tbl[idx];
}

/* 00000838-00000958       .text setBtp__11daNpc_Pf1_cFScb */
bool daNpc_Pf1_c::setBtp(s8 i_btpNum, bool i_modify) {
    J3DModel* model = mpMorf->getModel();
    if (i_btpNum < 0) {
        return false;
    }
    J3DAnmTexPattern* a_btp = (J3DAnmTexPattern*)dComIfG_getObjectIDRes(mArcName, btpResID(i_btpNum));
    JUT_ASSERT(462, a_btp != NULL);
    mBtpNum = i_btpNum;
    if (mBtpNum == 1) {
        mBtpAnmFrame = 2;
    } else {
        mBtpAnmFrame = 0;
    }
    mBlinkTimer = 0;
    return mBtpAnm.init(model->getModelData(), a_btp, J3DFrameCtrl::EMode_RESET, 0, 1.0f, 0, -1, i_modify, 0) != 0;
}

/* 00000958-00000978       .text init_texPttrnAnm__11daNpc_Pf1_cFScb */
bool daNpc_Pf1_c::init_texPttrnAnm(s8 i_btpNum, bool i_modify) {
    return setBtp(i_btpNum, i_modify);
}

/* 00000978-00000A1C       .text play_btp_anm__11daNpc_Pf1_cFv */
void daNpc_Pf1_c::play_btp_anm() {
    u8 frameMax = mBtpAnm.getBtpAnm()->getFrameMax();
    if (mBtpNum == 1) {
        return;
    }
    if (mBtpNum == 0 && cLib_calcTimer(&mBlinkTimer) != 0) {
        return;
    }
    mBtpAnmFrame++;
    if (mBtpAnmFrame >= frameMax) {
        if (mBtpNum != 0) {
            mBtpAnmFrame = frameMax;
        } else {
            mBlinkTimer = cLib_getRndValue(60, 90);
            mBtpAnmFrame = 0;
        }
    }
}

/* 00000A1C-00000AB8       .text setAnm_anm__11daNpc_Pf1_cFPQ211daNpc_Pf1_c9anm_prm_c */
void daNpc_Pf1_c::setAnm_anm(daNpc_Pf1_c::anm_prm_c* i_prm) {
    s8 anmNum = i_prm->mAnmNum;
    if (anmNum < 0 || mAnmNum == anmNum) {
        return;
    }
    dNpc_setAnmIDRes(mpMorf, i_prm->mLoopMode, i_prm->mMorf, i_prm->mPlaySpeed, bckResID(anmNum), -1, mArcName);
    mAnmNum = i_prm->mAnmNum;
    mAnmEnd = 0;
    mAnmLoopCnt = 0;
    mFrame = 0.0f;
}

/* 00000AB8-00000B28       .text setAnm_NUM__11daNpc_Pf1_cFii */
void daNpc_Pf1_c::setAnm_NUM(int i_idx, int i_setBtp) {
    static daNpc_Pf1_c::anm_prm_c a_anm_prm_tbl[] = {
        {0, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {1, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {2, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {3, 1, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {4, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_NONE},
        {5, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_NONE},
        {6, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {7, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
    };

    if (i_setBtp != 0) {
        init_texPttrnAnm(a_anm_prm_tbl[i_idx].mBtpNum, true);
    }
    setAnm_anm(&a_anm_prm_tbl[i_idx]);
}

/* 00000B28-00000B94       .text setAnm__11daNpc_Pf1_cFv */
void daNpc_Pf1_c::setAnm() {
    static daNpc_Pf1_c::anm_prm_c a_anm_prm_tbl[] = {
        {-1, -1, 0.0f, 0.0f, -1},
        {0, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {-1, -1, 0.0f, 0.0f, -1},
        {1, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {4, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_NONE},
        {0, 0, 4.0f, 0.0f, J3DFrameCtrl::EMode_LOOP},
        {0, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {0, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
    };

    init_texPttrnAnm(a_anm_prm_tbl[mStt].mBtpNum, true);
    setAnm_anm(&a_anm_prm_tbl[mStt]);
}

/* 00000B94-00000B98       .text chngAnmTag__11daNpc_Pf1_cFv */
void daNpc_Pf1_c::chngAnmTag() {
}

/* 00000B98-00000B9C       .text ctrlAnmTag__11daNpc_Pf1_cFv */
void daNpc_Pf1_c::ctrlAnmTag() {
}

/* 00000B9C-00000BDC       .text chngAnmAtr__11daNpc_Pf1_cFUc */
void daNpc_Pf1_c::chngAnmAtr(u8 i_atr) {
    if (i_atr == mAnmAtr || i_atr > 6) {
        return;
    }
    mAnmAtr = i_atr;
    setAnm_ATR();
}

/* 00000BDC-00000C48       .text ctrlAnmAtr__11daNpc_Pf1_cFv */
void daNpc_Pf1_c::ctrlAnmAtr() {
    switch (mAnmAtr) {
    case 4:
        if (mAnmEnd) {
            mAnmLoopCnt++;
            if (mAnmLoopCnt > 2) {
                mAnmAtr = 6;
                setAnm_NUM(0, 1);
            }
        }
        break;
    }
}

/* 00000C48-00000CAC       .text setAnm_ATR__11daNpc_Pf1_cFv */
void daNpc_Pf1_c::setAnm_ATR() {
    static daNpc_Pf1_c::anm_prm_c a_anm_prm_tbl[] = {
        {0, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {3, 1, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {5, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_NONE},
        {6, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {6, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {7, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
    };

#if TARGET_PC
    // Attribute 6 passes chngAnmAtr's range check but has no table entry (the GameCube
    // build reads past the end of the table). Ignore it instead.
    if (mAnmAtr >= ARRAY_SIZE(a_anm_prm_tbl)) {
        return;
    }
#endif
    init_texPttrnAnm(a_anm_prm_tbl[mAnmAtr].mBtpNum, true);
    setAnm_anm(&a_anm_prm_tbl[mAnmAtr]);
}

/* 00000CAC-00000D68       .text anmAtr__11daNpc_Pf1_cFUs */
void daNpc_Pf1_c::anmAtr(u16 i_msgStatus) {
    switch (i_msgStatus) {
    case fopMsgStts_MSG_TYPING_e: {
        if (mMsgAtrCnt == 0) {
            chngAnmAtr(dComIfGp_getMesgAnimeAttrInfo());
            mMsgAtrCnt++;
        }
        u8 tagInfo = dComIfGp_getMesgAnimeTagInfo();
        if (tagInfo != 0xFF && tagInfo != mAnmTag) {
            dComIfGp_clearMesgAnimeTagInfo();
            mAnmTag = tagInfo;
            chngAnmTag();
        }
        break;
    }
    case fopMsgStts_MSG_DISPLAYED_e:
        mMsgAtrCnt = 0;
        break;
    }
    ctrlAnmAtr();
    ctrlAnmTag();
}

/* 00000D68-00000E60       .text next_msgStatus__11daNpc_Pf1_cFPUl */
u16 daNpc_Pf1_c::next_msgStatus(u32* pMsgNo) {
    u16 status = fopMsgStts_MSG_CONTINUES_e;
    switch (*pMsgNo) {
    case 0x1B59:
        switch (mpCurrMsg->mSelectNum) {
        case 0:
            *pMsgNo = 0x1B5A;
            break;
        case 1:
            *pMsgNo = 0x1B5D;
            break;
        }
        mAsked = 1;
        break;
    case 0x1B5A:
        *pMsgNo = 0x1B61;
        break;
    case 0x1B61:
        *pMsgNo = 0x1B5B;
        break;
    case 0x1B5B:
        *pMsgNo = 0x1B62;
        break;
    case 0x1B62:
        dComIfGs_onEventBit(0x0B04);
        status = fopMsgStts_MSG_ENDS_e;
        break;
    case 0x1B60:
        field_0x7A4 = 1;
        status = fopMsgStts_MSG_ENDS_e;
        break;
    case 0x1B5C:
        *pMsgNo = 0x1B5F;
        break;
    case 0x1B5E:
        *pMsgNo = 0x1B60;
        break;
    default:
        status = fopMsgStts_MSG_ENDS_e;
        break;
    }
    return status;
}

/* 00000E60-00000EC0       .text getMsg_PF1_0__11daNpc_Pf1_cFv */
u32 daNpc_Pf1_c::getMsg_PF1_0() {
    if (dComIfGs_isEventBit(0x0B04)) {
        return 0x1B5C;
    }
    return mAsked ? 0x1B5E : 0x1B59;
}

/* 00000EC0-00000EFC       .text getMsg__11daNpc_Pf1_cFv */
u32 daNpc_Pf1_c::getMsg() {
    u32 msgNo = 0;
    switch (mType) {
    case 0:
        msgNo = getMsg_PF1_0();
        break;
    }
    return msgNo;
}

/* 00000EFC-00000F88       .text eventOrder__11daNpc_Pf1_cFv */
void daNpc_Pf1_c::eventOrder() {
    if (mOrder == 1 || mOrder == 2) {
        eventInfo.onCondition(dEvtCnd_CANTALK_e);
        if (mOrder == 1) {
            fopAcM_orderSpeakEvent(this);
        }
    } else if (mOrder >= 3) {
        mEvtNo = mOrder - 3;
        fopAcM_orderOtherEventId(this, mEventIdx[mEvtNo]);
    }
}

/* 00000F88-00001044       .text checkOrder__11daNpc_Pf1_cFv */
void daNpc_Pf1_c::checkOrder() {
    if (eventInfo.checkCommandDemoAccrpt()) {
        if (dComIfGp_evmng_startCheck(mEventIdx[mEvtNo]) && mOrder >= 3) {
            mOrder = 0;
            mAnmAtr = 0xFF;
            mAnmTag = 0xFF;
        }
    } else if (eventInfo.checkCommandTalk() && (mOrder == 1 || mOrder == 2)) {
        mOrder = 0;
        mTalkReq = true;
    }
}

/* 00001044-000010DC       .text chk_talk__11daNpc_Pf1_cFv */
bool daNpc_Pf1_c::chk_talk() {
    if (dComIfGp_event_chkTalkXY()) {
        if (dComIfGp_evmng_ChkPresentEnd()) {
            mItemNo = dComIfGp_event_getPreItemNo();
            return true;
        }
        return false;
    }
    mItemNo = 0xFF;
    return true;
}

/* 000010DC-0000111C       .text chk_parts_notMov__11daNpc_Pf1_cFv */
bool daNpc_Pf1_c::chk_parts_notMov() {
    return mPartsAngle.y != m_jnt.getHead_y() ||
        mPartsAngle.z != m_jnt.getBackbone_y() ||
        mPartsAngle.x != current.angle.y;
}

/* 0000111C-00001170       .text searchByID__11daNpc_Pf1_cFUiPi */
fopAc_ac_c* daNpc_Pf1_c::searchByID(fpc_ProcID i_id, int* o_notFound) {
    fopAc_ac_c* actor = NULL;
    *o_notFound = 0;
    if (fopAcM_SearchByID(i_id, &actor) == 0) {
        *o_notFound = 1;
    }
    return actor;
}

/* 00001170-00001334       .text lookBack__11daNpc_Pf1_cFv */
void daNpc_Pf1_c::lookBack() {
    int notFound;
    mPartsAngle.y = m_jnt.getHead_y();
    mPartsAngle.z = m_jnt.getBackbone_y();
    mPartsAngle.x = current.angle.y;

    cXyz srcPos(current.pos);
    srcPos.y = eyePos.y;
    cXyz dstPos(0.0f, 0.0f, 0.0f);
    cXyz* pDstPos = NULL;
    s16 targetY = current.angle.y;
    bool lock = mLookLock;

    switch (mLookMode) {
    case 1:
        mLookPos.set(dNpc_playerEyePos(-20.0f));
        dstPos = mLookPos;
        pDstPos = &dstPos;
        break;
    case 2:
        dstPos = mLookPos;
        pDstPos = &dstPos;
        break;
    case 3:
        targetY = mLookAngleY;
        break;
    case 4: {
        fopAc_ac_c* actor = searchByID(mPId, &notFound);
        if (actor != NULL && notFound == 0) {
            mLookPos.set(actor->current.pos);
            mLookPos.y = actor->eyePos.y;
            dstPos = mLookPos;
            pDstPos = &dstPos;
        }
        break;
    }
    }

    m_jnt.lookAtTarget_2(&current.angle.y, pDstPos, srcPos, targetY, l_HIO.mPrmTbl.mMaxHeadTurnVel, lock);
}

/* 00001334-000013B4       .text chkAttention__11daNpc_Pf1_cFv */
bool daNpc_Pf1_c::chkAttention() {
    dAttention_c& attention = dComIfGp_getAttention();
    if (attention.LockonTruth()) {
        return this == attention.LockonTarget(0);
    }
    return this == attention.ActionTarget(0);
}

/* 000013B4-0000140C       .text setAttention__11daNpc_Pf1_cFb */
void daNpc_Pf1_c::setAttention(bool i_force) {
    attention_info.position.set(mHeadPos.x, mHeadPos.y + l_HIO.mPrmTbl.mAttentionYOffset, mHeadPos.z);
    if (mActRet == 0 && !i_force) {
        return;
    }
    eyePos.set(mEyePos.x, mEyePos.y, mEyePos.z);
}

/* 0000140C-00001494       .text decideType__11daNpc_Pf1_cFi */
bool daNpc_Pf1_c::decideType(int) {
    if (mNpcNo > 0) {
        return true;
    }
    mNpcNo = 1;
    mType = 0;
    strcpy(mArcName, "Pf");
    bool ret = false;
    if (mNpcNo != -1 && mType != -1) {
        ret = true;
    }
    return ret;
}

/* 00001494-00001534       .text privateCut__11daNpc_Pf1_cFi */
void daNpc_Pf1_c::privateCut(int i_staffIdx) {
    static char* a_cut_tbl[] = {
        "DUMMY",
    };

    if (i_staffIdx == -1) {
        return;
    }
    mActIdx = dComIfGp_evmng_getMyActIdx(i_staffIdx, a_cut_tbl, ARRAY_SIZE(a_cut_tbl), TRUE, 0);
    if (mActIdx == -1) {
        dComIfGp_evmng_cutEnd(i_staffIdx);
    } else {
        dComIfGp_evmng_getIsAddvance(i_staffIdx);
        dComIfGp_evmng_cutEnd(i_staffIdx);
    }
}

/* 00001534-00001558       .text endEvent__11daNpc_Pf1_cFv */
void daNpc_Pf1_c::endEvent() {
    dComIfGp_event_reset();
    mAnmAtr = 0xFF;
    mAnmTag = 0xFF;
}

/* 00001558-00001590       .text isEventEntry__11daNpc_Pf1_cFv */
int daNpc_Pf1_c::isEventEntry() {
    return dComIfGp_evmng_getMyStaffId(mEventCut.getActorName());
}

/* 00001590-0000161C       .text event_proc__11daNpc_Pf1_cFi */
void daNpc_Pf1_c::event_proc(int i_staffIdx) {
    if (dComIfGp_evmng_endCheck(mEventIdx[mEvtNo])) {
        endEvent();
    } else if (!mEventCut.cutProc()) {
        privateCut(i_staffIdx);
    }
}

/* 0000161C-000016C8       .text set_action__11daNpc_Pf1_cFM11daNpc_Pf1_cFPCvPvPv_iPv */
bool daNpc_Pf1_c::set_action(ActionFunc i_action, void* i_param) {
    if (mCurrActionFunc != i_action) {
        if (mCurrActionFunc != NULL) {
            mActMode = 9;
            (this->*mCurrActionFunc)(i_param);
        }
        mCurrActionFunc = i_action;
        mActMode = 0;
        (this->*mCurrActionFunc)(i_param);
    }
    return true;
}

/* 000016C8-0000179C       .text setStt__11daNpc_Pf1_cFSc */
void daNpc_Pf1_c::setStt(s8 i_stt) {
    s8 prevStt = mStt;
    mStt = i_stt;

    switch (mStt) {
    case 1:
    case 4:
    case 6:
    case 7:
        mOrder = 0;
        speedF = 0.0f;
        break;
    case 2:
        mOrder = 0;
        speedF = 0.0f;
        mAnmAtr = 0xFF;
        mAnmTag = 0xFF;
        mMsgAtrCnt = 0;
        mPrevStt = prevStt;
        break;
    case 3:
        mOrder = 0;
        mTimer = cLib_getRndValue(180, 90);
        break;
    case 5:
        mOrder = 0;
        mAttkTimer = 30;
        mTimer = 0;
        break;
    }
    setAnm();
}

/* 0000179C-00001958       .text createTama__11daNpc_Pf1_cFf */
void daNpc_Pf1_c::createTama(f32 i_dis) {
    csXyz angle(0, 0, 0);
    cXyz startPos = eyePos;
    startPos.y = 15.0f + eyePos.y;
    cXyz plrEyePos = dNpc_playerEyePos(-20.0f);
    (plrEyePos - eyePos).absXZ(); // unused

    angle.y = cLib_targetAngleY(&startPos, &plrEyePos);
    angle.x = cLib_targetAngleX(&startPos, &plrEyePos);
    daTama_c* tama = (daTama_c*)fopAcM_fastCreate(fpcNm_TAMA_e, 0, &eyePos, fopAcM_GetRoomNo(this), &angle, NULL, -1, NULL, NULL);
    if (tama != NULL) {
        tama->setPartnerID(fopAcM_GetID(this));
        tama->setDis(i_dis);
        tama->setSpd(50.0f);
    }
}

/* 00001958-00001A80       .text chk_areaIN__11daNpc_Pf1_cFf4cXyz */
bool daNpc_Pf1_c::chk_areaIN(f32 i_radius, cXyz i_pos) {
    f32 dist = (PF1_LINK->current.pos - i_pos).absXZ();
    bool in = dist < i_radius;
    if (in && (g_Counter.mCounter0 % 3) == 0) {
        createTama(i_radius);
    }
    return in;
}

/* 00001A80-00001ACC       .text endEvent_check__11daNpc_Pf1_cFv */
bool daNpc_Pf1_c::endEvent_check() {
    if (mAsked) {
        return !dComIfGs_isEventBit(0x0B04);
    }
    return false;
}

/* 00001ACC-00001BEC       .text startEvent_check__11daNpc_Pf1_cFv */
bool daNpc_Pf1_c::startEvent_check() {
    cXyz pos(mHomePos.x, mHomePos.y + 100.0f, mHomePos.z);
    if (chk_areaIN(l_HIO.mPrmTbl.mStartEvtArea, pos)) {
        if (current.pos.abs(PF1_LINK->current.pos) < 210.0f || field_0x6ba != 0) {
            return true;
        }
    }
    return false;
}

/* 00001BEC-00001C94       .text set_pthPoint__11daNpc_Pf1_cFUc */
void daNpc_Pf1_c::set_pthPoint(u8 i_idx) {
    if (mPath.getPath() != NULL) {
        mPath.setIdx(i_idx);
        current.pos = mPath.getPoint(mPath.getIdx());
        if (mPath.nextIdx()) {
            cXyz nextPos = mPath.getPoint(mPath.getIdx());
            current.angle.y = cLib_targetAngleY(&current.pos, &nextPos);
        }
    }
}

/* 00001C94-00001EAC       .text chk_attn__11daNpc_Pf1_cFv */
bool daNpc_Pf1_c::chk_attn() {
    f32 distXZ = (current.pos - PF1_LINK->current.pos).absXZ();
    f32 diffY = current.pos.y - PF1_LINK->current.pos.y;
    s16 angDiff = cLib_targetAngleY(&current.pos, &PF1_LINK->current.pos) - current.angle.y;
    if (mLookMode == 1) {
        return distXZ < 200.0f && PF1_SHORT2DEG(abs(angDiff)) < 90.0f && std::fabsf(diffY) < 300.0f;
    } else {
        return distXZ < 200.0f && PF1_SHORT2DEG(abs(angDiff)) < 60.0f && std::fabsf(diffY) < 300.0f;
    }
}

/* 00001EAC-00001F68       .text setBikon__11daNpc_Pf1_cF4cXyz */
void daNpc_Pf1_c::setBikon(cXyz i_offset) {
    cXyz pos;
    delBikon();
    mDoMtx_stack_c::transS(current.pos);
    mDoMtx_stack_c::YrotM(current.angle.y);
    mDoMtx_stack_c::multVec(&i_offset, &pos);
    dComIfGp_particle_set(0x8152, &pos);
}

/* 00001F68-00001F6C       .text delBikon__11daNpc_Pf1_cFv */
void daNpc_Pf1_c::delBikon() {
}

/* 00001F6C-00001F74       .text wait_1__11daNpc_Pf1_cFv */
BOOL daNpc_Pf1_c::wait_1() {
    return TRUE;
}

/* 00001F74-00002030       .text regret__11daNpc_Pf1_cFv */
BOOL daNpc_Pf1_c::regret() {
    if (mTalkReq) {
        if (chk_talk()) {
            setStt(2);
        }
        return TRUE;
    }

    if (!endEvent_check()) {
        mOrder = 0;
        if (startEvent_check()) {
            setStt(5);
        }
    } else {
        mOrder = 2;
    }
    mLookMode = 0;
    mLookLock = true;
    if (mAnmEnd) {
        setStt(3);
    }
    return TRUE;
}

/* 00002030-00002350       .text attk_1__11daNpc_Pf1_cFv */
BOOL daNpc_Pf1_c::attk_1() {
    f32 dist = (current.pos - PF1_LINK->current.pos).absXZ();

    if (mTalkReq) {
        if (chk_talk()) {
            setStt(6);
            setStt(2);
        }
        return TRUE;
    }

    mLookMode = 0;
    mLookLock = true;

    if (mAnmNum == 0) {
        // Turn towards the player, then spit.
        if (mTimer == 0) {
            s16 targetY = cLib_targetAngleY(&current.pos, &PF1_LINK->current.pos);
            cLib_addCalcAngleS(&current.angle.y, targetY, 4, 0x1000, 0x80);
            if (abs((s16)(current.angle.y - targetY)) < 0x800) {
                cXyz offset(0.0f, -40.0f, 60.0f);
                mDoAud_seStart(0x58BD, &current.pos);
                setBikon(offset);
                mTimer = 20;
            }
        } else if (cLib_calcTimer(&mTimer) == 0) {
            setAnm_NUM(2, 1);
        }
        return TRUE;
    }

    if (mOrder != 1 && dist < 210.0f) {
        mOrder = 1;
    }
    if (cLib_calcTimer(&mAttkTimer) == 0 && !chk_areaIN(l_HIO.mPrmTbl.mAttkArea, mHomePos)) {
        setStt(6);
        return TRUE;
    }

    cLib_addCalcAngleS(&current.angle.y, cLib_targetAngleY(&current.pos, &PF1_LINK->current.pos),
                       l_HIO.mPrmTbl.mAngScale, l_HIO.mPrmTbl.mAngMaxStep, 0x80);
    cLib_chaseF(&speedF, l_HIO.mPrmTbl.mAttkSpeed, l_HIO.mPrmTbl.mAttkAccel);
    f32 playSpeed = speedF * l_HIO.mPrmTbl.mAttkAnmRate;
    if (playSpeed < 0.5f) {
        playSpeed = 0.5f;
    }
    mpMorf->setPlaySpeed(playSpeed);
    return TRUE;
}

/* 00002350-000025D0       .text walk_1__11daNpc_Pf1_cFv */
BOOL daNpc_Pf1_c::walk_1() {
    if (mPath.getPath() == NULL) {
        return TRUE;
    }
    if (!dPath_ChkClose(mPath.getPath())) {
        return TRUE;
    }
    if (mPath.chkPointPass(current.pos, mPath.getDir() != 0)) {
        mPath.nextIdxAuto();
    }

    cXyz pnt = mPath.getPoint(mPath.getIdx());
    cLib_addCalcAngleS(&current.angle.y, cLib_targetAngleY(&current.pos, &pnt),
                       l_HIO.mPrmTbl.mAngScale, l_HIO.mPrmTbl.mAngMaxStep, 0x80);

    f32 targetSpeed = l_HIO.mPrmTbl.mWalkSpeed;
    if (cLib_calcTimer(&mTimer) == 0 || mTalkReq) {
        targetSpeed = 0.0f;
    }

    if (!endEvent_check() && startEvent_check()) {
        speedF = 0.0f;
        mTimer = 0;
        setStt(5);
        mLookMode = 0;
        mLookLock = true;
        return TRUE;
    }

    cLib_chaseF(&speedF, targetSpeed, l_HIO.mPrmTbl.mWalkAccel);
    f32 playSpeed = speedF * l_HIO.mPrmTbl.mWalkAnmRate;
    if (playSpeed < 0.5f) {
        playSpeed = 0.5f;
    }
    mpMorf->setPlaySpeed(playSpeed);

    if ((int)(0.5f + targetSpeed) == 0 && (int)speedF == 0) {
        if (mTalkReq) {
            if (chk_talk()) {
                setStt(2);
            }
            return TRUE;
        }
        setStt(4);
        return TRUE;
    }

    mOrder = 0;
    if (endEvent_check()) {
        mOrder = 2;
    }
    mLookMode = 0;
    mLookLock = true;
    return TRUE;
}

/* 000025D0-000026E4       .text wait_2__11daNpc_Pf1_cFv */
BOOL daNpc_Pf1_c::wait_2() {
    if (mTalkReq) {
        if (chk_talk()) {
            setStt(2);
        }
        return TRUE;
    }

    if (!dComIfGs_isEventBit(0x0B04) || !chk_areaIN(l_HIO.mPrmTbl.mAttkArea, mHomePos)) {
        mPath.setNearPathIndx(&current.pos, 0.0f);
        setStt(3);
        return TRUE;
    }

    mOrder = 2;
    mLookLock = true;
    if (chk_attn()) {
        mLookMode = 1;
    } else {
        mLookMode = 0;
    }
    return TRUE;
}

/* 000026E4-00002874       .text wait_3__11daNpc_Pf1_cFv */
BOOL daNpc_Pf1_c::wait_3() {
    f32 dist = (current.pos - PF1_LINK->current.pos).absXZ();

    if (mTalkReq) {
        if (chk_talk()) {
            setStt(2);
            mFar = false;
        }
        return TRUE;
    }

    mFar = dist > 300.0f;
    if (mFar) {
        setStt(3);
        mLookMode = 0;
        mLookLock = true;
        return TRUE;
    }

    mOrder = 2;
    mLookLock = true;
    if (chk_attn()) {
        mLookMode = 1;
    } else {
        mLookMode = 0;
    }
    return TRUE;
}

/* 00002874-00002980       .text talk_1__11daNpc_Pf1_cFv */
BOOL daNpc_Pf1_c::talk_1() {
    BOOL ret = chk_parts_notMov();
    cLib_addCalcAngleS(&current.angle.y, cLib_targetAngleY(&current.pos, &PF1_LINK->current.pos),
                       4, l_HIO.mPrmTbl.mMaxHeadTurnVel, 0x80);
    u16 msgStatus = talk(1);
    if (mpCurrMsg == NULL) {
        return TRUE;
    }

    if (msgStatus == fopMsgStts_CLOSE_WAIT_e && mAnmEnd && mCurrMsgNo == 0x1B60) {
        fopMsgM_messageSendOn();
    }

    switch (mpCurrMsg->mStatus) {
    case fopMsgStts_MSG_TYPING_e:
    case fopMsgStts_BOX_OPENING_e:
        break;
    case fopMsgStts_MSG_DESTROYED_e:
        mItemNo = 0xFF;
        mTalkReq = false;
        setStt(mPrevStt);
        endEvent();
        break;
    }
    return ret;
}

/* 00002980-00002A8C       .text wait_action1__11daNpc_Pf1_cFPv */
int daNpc_Pf1_c::wait_action1(void*) {
    switch (mActMode) {
    case 0:
        setStt(3);
        mActMode++;
        break;
    case 1:
    case 2:
    case 3:
        mHasAttention = chkAttention();
        switch (mStt) {
        case 1:
            mActRet = wait_1();
            break;
        case 2:
            mActRet = talk_1();
            break;
        case 3:
            mActRet = walk_1();
            break;
        case 4:
            mActRet = regret();
            break;
        case 5:
            mActRet = attk_1();
            break;
        case 6:
            mActRet = wait_2();
            break;
        case 7:
            mActRet = wait_3();
            break;
        }
        break;
    case 9:
        break;
    }
    return 1;
}

/* 00002A8C-00002BCC       .text demo__11daNpc_Pf1_cFv */
u8 daNpc_Pf1_c::demo() {
    if (demoActorID == 0) {
        if (mDemo) {
            mDemo = false;
        }
    } else {
        if (!mDemo) {
            mDemo = true;
            mNoShapeAngle = false;
            m_jnt.setHead_y(0);
            m_jnt.setHead_x(0);
            m_jnt.setBackBone_y(0);
            m_jnt.setBackBone_x(0);
        }

        dDemo_actor_c* demo_actor = dComIfGp_demo_getActor(demoActorID);

        J3DAnmTexPattern* btp = mBtpAnm.getBtpAnm();
        if (btp != NULL) {
            u8 frameMax = btp->getFrameMax();
            mBtpAnmFrame++;
            if (mBtpAnmFrame >= frameMax) {
                mBtpAnmFrame = frameMax;
            }
        }

        btp = demo_actor->getP_BtpData(mArcName);
        if (btp != NULL) {
            mBtpAnm.init(mpMorf->getModel()->getModelData(), btp, J3DFrameCtrl::EMode_RESET, 0, 1.0f, 0, -1, true, 0);
            mBtpNum = 2;
            mBtpAnmFrame = 0;
        }
        dDemo_setDemoData(this, dDemo_actor_c::ENABLE_TRANS_e | dDemo_actor_c::ENABLE_ROTATE_e | dDemo_actor_c::ENABLE_ANM_e | dDemo_actor_c::ENABLE_ANM_FRAME_e, mpMorf, mArcName);
    }
    return mDemo;
}

/* 00002BCC-00002C5C       .text shadowDraw__11daNpc_Pf1_cFv */
void daNpc_Pf1_c::shadowDraw() {
    cXyz pos(current.pos.x, current.pos.y + 150.0f, current.pos.z);
    mShadowId = dComIfGd_setShadow(
        mShadowId, 1, mpMorf->getModel(),
        &pos, 800.0f, 40.0f, current.pos.y,
        mObjAcch.GetGroundH(), mObjAcch.m_gnd,
        &tevStr, 0, 1.0f, dDlst_shadowControl_c::getSimpleTex()
    );
}

/* 00002C5C-00002D30       .text _draw__11daNpc_Pf1_cFv */
BOOL daNpc_Pf1_c::_draw() {
    J3DModel* pModel = mpMorf->getModel();
    J3DModelData* modelData = pModel->getModelData();

    if (mHide || mNoDraw) {
        return TRUE;
    }

    g_env_light.settingTevStruct(TEV_TYPE_ACTOR, &current.pos, &tevStr);
    g_env_light.setLightTevColorType(pModel, &tevStr);
    mBtpAnm.entry(modelData, mBtpAnmFrame);
    mpMorf->entryDL();
    mBtpAnm.remove(modelData);
    shadowDraw();
    dSnap_RegistFig(DSNAP_TYPE_UNK5B, this, 1.0f, 1.0f, 1.0f);
    return TRUE;
}

/* 00002D30-00002F94       .text _execute__11daNpc_Pf1_cFv */
BOOL daNpc_Pf1_c::_execute() {
    if (!mHomeSet) {
        mHomePos = current.pos;
        mHomeAngle = current.angle;
        mHomeSet = true;
    }

    m_jnt.setParam(
        l_HIO.mPrmTbl.mMaxBackboneX, l_HIO.mPrmTbl.mMaxBackboneY,
        l_HIO.mPrmTbl.mMinBackboneX, l_HIO.mPrmTbl.mMinBackboneY,
        l_HIO.mPrmTbl.mMaxHeadX, l_HIO.mPrmTbl.mMaxHeadY,
        l_HIO.mPrmTbl.mMinHeadX, l_HIO.mPrmTbl.mMinHeadY,
        l_HIO.mPrmTbl.mMaxTurnStep
    );

    if (mHide && demoActorID == 0) {
        return TRUE;
    }

    checkOrder();
    if (!demo()) {
        int staffIdx = -1;
        if (dComIfGp_event_runCheck() && !eventInfo.checkCommandTalk()) {
            staffIdx = isEventEntry();
        }
        if (staffIdx >= 0) {
            event_proc(staffIdx);
        } else {
            (this->*mCurrActionFunc)(NULL);
        }
        field_0x6ba = 0;

        lookBack();
        fopAcM_posMoveF(this, mStts.GetCCMoveP());
        mObjAcch.CrrPos(*dComIfG_Bgsp());
        if (mObjAcch.GetGroundH() != -G_CM3D_F_INF) {
            cM3dGPla* pla = dComIfG_Bgsp()->GetTriPla(mObjAcch.m_gnd);
            if (pla != NULL) {
                mGndNormal = pla->mNormal;
            }
        }
        play_animation();
    } else {
        mHide = false;
    }

    eventOrder();
    mAngle = current.angle;
    if (!mNoShapeAngle) {
        shape_angle = current.angle;
    }

    tevStr.mRoomNo = dComIfG_Bgsp()->GetRoomId(mObjAcch.m_gnd);
    tevStr.mEnvrIdxOverride = dComIfG_Bgsp()->GetPolyColor(mObjAcch.m_gnd);
    setMtx(false);

    if (!mDemo) {
        setCollision(100.0f, 200.0f);
    }
    return TRUE;
}

/* 00002F94-00002FF8       .text _delete__11daNpc_Pf1_cFv */
BOOL daNpc_Pf1_c::_delete() {
    cDyl_Unlink(fpcNm_TAMA_e);
    dComIfG_resDelete(&mPhs, mArcName);
    delBikon();
    if (heap != NULL && mpMorf != NULL) {
        mpMorf->stopZelAnime();
    }
    return TRUE;
}

/* 00002FF8-00003258       .text _create__11daNpc_Pf1_cFv */
cPhs_State daNpc_Pf1_c::_create() {
    static int a_siz_tbl[] = {
        0,
        0,
    };

    fopAcM_ct(this, daNpc_Pf1_c);

    if (!decideType(fopAcM_GetParam(this) & 0xFF)) {
        return cPhs_ERROR_e;
    }

    cPhs_State state = dComIfG_resLoad(&mPhs, mArcName);
    mResLoaded = state == cPhs_COMPLEATE_e;
    if (!mResLoaded) {
        return state;
    }

    cPhs_State dylState = cDyl_LinkASync(fpcNm_TAMA_e);
    if (dylState != cPhs_COMPLEATE_e) {
        return dylState;
    }

    if (!fopAcM_entrySolidHeap(this, CheckCreateHeap, a_siz_tbl[mNpcNo])) {
        return cPhs_ERROR_e;
    }

    fopAcM_SetMtx(this, mpMorf->getModel()->getBaseTRMtx());
    fopAcM_setCullSizeBox(this, -100.0f, -20.0f, -80.0f, 100.0f, 180.0f, 140.0f);

    if (!createInit()) {
        return cPhs_ERROR_e;
    }
    return state;
}

/* 00003524-00003798       .text bodyCreateHeap__11daNpc_Pf1_cFv */
BOOL daNpc_Pf1_c::bodyCreateHeap() {
    J3DModelData* a_mdl_dat = (J3DModelData*)dComIfG_getObjectIDRes(mArcName, dRes_ID_PF_BDL_PF_e);
    JUT_ASSERT(2051, a_mdl_dat != NULL);

    mpMorf = JKR_NEW mDoExt_McaMorf(
        a_mdl_dat,
        NULL, NULL, NULL,
        J3DFrameCtrl::EMode_NULL, 1.0f, 0, -1, 1, NULL,
        0x80000, 0x11020022
    );
    if (mpMorf == NULL) {
        return FALSE;
    }
    if (mpMorf->getModel() == NULL) {
        mpMorf = NULL;
        return FALSE;
    }

    if (!init_texPttrnAnm(0, false)) {
        mpMorf = NULL;
        return FALSE;
    }

    m_hed_jnt_num = a_mdl_dat->getJointName()->getIndex("head");
    JUT_ASSERT(2071, m_hed_jnt_num >= 0);
    m_bbone_jnt_num = a_mdl_dat->getJointName()->getIndex("backbone1");
    JUT_ASSERT(2073, m_bbone_jnt_num >= 0);

    mpMorf->getModel()->getModelData()->getJointNodePointer(m_hed_jnt_num)->setCallBack(nodeCB_Head);
    mpMorf->getModel()->getModelData()->getJointNodePointer(m_bbone_jnt_num)->setCallBack(nodeCB_BackBone);
    mpMorf->getModel()->setUserArea((uintptr_t)this);
    return TRUE;
}

/* 00003798-0000381C       .text CreateHeap__11daNpc_Pf1_cFv */
BOOL daNpc_Pf1_c::CreateHeap() {
    if (!bodyCreateHeap()) {
        return FALSE;
    }
    mAcchCir.SetWall(30.0f, 100.0f);
    mObjAcch.Set(fopAcM_GetPosition_p(this), fopAcM_GetOldPosition_p(this), this, 1, &mAcchCir, fopAcM_GetSpeed_p(this));
    return TRUE;
}

/* 0000381C-0000383C       .text daNpc_Pf1_Create__FP10fopAc_ac_c */
static cPhs_State daNpc_Pf1_Create(fopAc_ac_c* i_this) {
    return ((daNpc_Pf1_c*)i_this)->_create();
}

/* 0000383C-0000385C       .text daNpc_Pf1_Delete__FP11daNpc_Pf1_c */
static BOOL daNpc_Pf1_Delete(daNpc_Pf1_c* i_this) {
    return ((daNpc_Pf1_c*)i_this)->_delete();
}

/* 0000385C-0000387C       .text daNpc_Pf1_Execute__FP11daNpc_Pf1_c */
static BOOL daNpc_Pf1_Execute(daNpc_Pf1_c* i_this) {
    return ((daNpc_Pf1_c*)i_this)->_execute();
}

/* 0000387C-0000389C       .text daNpc_Pf1_Draw__FP11daNpc_Pf1_c */
static BOOL daNpc_Pf1_Draw(daNpc_Pf1_c* i_this) {
    return ((daNpc_Pf1_c*)i_this)->_draw();
}

/* 0000389C-000038A4       .text daNpc_Pf1_IsDelete__FP11daNpc_Pf1_c */
static BOOL daNpc_Pf1_IsDelete(daNpc_Pf1_c*) {
    return TRUE;
}

static actor_method_class l_daNpc_Pf1_Method = {
    (process_method_func)daNpc_Pf1_Create,
    (process_method_func)daNpc_Pf1_Delete,
    (process_method_func)daNpc_Pf1_Execute,
    (process_method_func)daNpc_Pf1_IsDelete,
    (process_method_func)daNpc_Pf1_Draw,
};

actor_process_profile_definition g_profile_NPC_PF1 = {
    /* Layer ID     */ fpcLy_CURRENT_e,
    /* List ID      */ 0x0007,
    /* List Prio    */ fpcPi_CURRENT_e,
    /* Proc Name    */ fpcNm_NPC_PF1_e,
    /* Proc SubMtd  */ &g_fpcLf_Method.base,
    /* Size         */ sizeof(daNpc_Pf1_c),
    /* Size Other   */ 0,
    /* Parameters   */ 0,
    /* Leaf SubMtd  */ &g_fopAc_Method.base,
    /* Draw Prio    */ fpcDwPi_NPC_PF1_e,
    /* Actor SubMtd */ &l_daNpc_Pf1_Method,
    /* Status       */ 0x08 | fopAcStts_SHOWMAP_e | fopAcStts_NOCULLEXEC_e | fopAcStts_CULL_e | fopAcStts_UNK40000_e,
    /* Group        */ fopAc_ACTOR_e,
    /* Cull Type    */ fopAc_CULLBOX_CUSTOM_e,
};
