/**
 * d_a_npc_gk1.cpp
 * NPC - Mila's Father (poor)
 */

#include "d/dolzel_rel.h" // IWYU pragma: keep
#include "d/actor/d_a_npc_gk1.h"
#include "d/actor/d_a_player.h"
#include "d/d_snap.h"
#include "m_Do/m_Do_lib.h"
#include "res/Object/Gk.h"

/* 000000EC-00000150       .text __ct__15daNpc_Gk1_HIO_cFv */
daNpc_Gk1_HIO_c::daNpc_Gk1_HIO_c() {
    static hio_prm_c a_prm_tbl = {
        0x2000,
        0x0FA0,
        (s16)0xEE6C,
        (s16)0xF060,
        0x0000,
        0x0DAC,
        (s16)0xFC18,
        (s16)0xF254,
        0x0578,
        0x03E8,
        200.0f,
        0.0f,
    };
    memcpy(&mPrm, &a_prm_tbl, sizeof(hio_prm_c));
    mNo = -1;
    m8 = -1;
}

static daNpc_Gk1_HIO_c l_HIO;
static char* l_evn_tbl[1] = {"dummy"};

/* 00000198-000001E4       .text nodeCB_Head__FP7J3DNodei */
static BOOL nodeCB_Head(J3DNode* i_node, int i_calcTiming) {
    if (!i_calcTiming) {
        if (j3dSys.getModel()->getUserArea()) {
            reinterpret_cast<daNpc_Gk1_c*>(j3dSys.getModel()->getUserArea())->_nodeCB_Head(i_node, j3dSys.getModel());
        }
    }
    return TRUE;
}

static fopAc_ac_c* l_check_inf[0x14];
static s32 l_check_wrk;

/* 000001E4-000002D8       .text _nodeCB_Head__11daNpc_Gk1_cFP7J3DNodeP8J3DModel */
void daNpc_Gk1_c::_nodeCB_Head(J3DNode* i_node, J3DModel* i_pModel) {
    static cXyz a_eye_pos_off(30.0f, 30.0f, 0.0f);
    int jointIdx = ((J3DJoint*)(i_node))->getJntNo();
    mDoMtx_stack_c::copy(i_pModel->getAnmMtx(jointIdx));
    mDoMtx_stack_c::multVecZero(&mHeadPos);
    mDoMtx_stack_c::multVec(&a_eye_pos_off, &mEyePos);
    cMtx_copy(mDoMtx_stack_c::get(), J3DSys::mCurrentMtx);
    i_pModel->setAnmMtx(jointIdx, mDoMtx_stack_c::get());
}

/* 00000314-00000360       .text nodeCB_Neck__FP7J3DNodei */
static BOOL nodeCB_Neck(J3DNode* i_node, int i_calcTiming) {
    if (!i_calcTiming) {
        if (j3dSys.getModel()->getUserArea()) {
            reinterpret_cast<daNpc_Gk1_c*>(j3dSys.getModel()->getUserArea())->_nodeCB_Neck(i_node, j3dSys.getModel());
        }
    }
    return TRUE;
}

/* 00000360-00000400       .text _nodeCB_Neck__11daNpc_Gk1_cFP7J3DNodeP8J3DModel */
void daNpc_Gk1_c::_nodeCB_Neck(J3DNode* i_node, J3DModel* i_pModel) {
    int jointIdx = ((J3DJoint*)(i_node))->getJntNo();
    mDoMtx_stack_c::copy(i_pModel->getAnmMtx(jointIdx));
    mDoMtx_stack_c::XrotM(m_jnt.getHead_y());
    mDoMtx_stack_c::ZrotM(-m_jnt.getHead_x());
    mDoMtx_copy(mDoMtx_stack_c::get(), J3DSys::mCurrentMtx);
    i_pModel->setAnmMtx(jointIdx, mDoMtx_stack_c::get());
}

/* 00000400-0000044C       .text nodeCB_BackBone__FP7J3DNodei */
static BOOL nodeCB_BackBone(J3DNode* i_node, int i_calcTiming) {
    if (!i_calcTiming) {
        if (j3dSys.getModel()->getUserArea()) {
            reinterpret_cast<daNpc_Gk1_c*>(j3dSys.getModel()->getUserArea())->_nodeCB_BackBone(i_node, j3dSys.getModel());
        }
    }
    return TRUE;
}

/* 0000044C-000004EC       .text _nodeCB_BackBone__11daNpc_Gk1_cFP7J3DNodeP8J3DModel */
void daNpc_Gk1_c::_nodeCB_BackBone(J3DNode* i_node, J3DModel* i_pModel) {
    int jointIdx = ((J3DJoint*)(i_node))->getJntNo();
    mDoMtx_stack_c::copy(i_pModel->getAnmMtx(jointIdx));
    mDoMtx_stack_c::XrotM(m_jnt.getBackbone_y());
    mDoMtx_stack_c::ZrotM(-m_jnt.getBackbone_x());
    mDoMtx_copy(mDoMtx_stack_c::get(), J3DSys::mCurrentMtx);
    i_pModel->setAnmMtx(jointIdx, mDoMtx_stack_c::get());
}

/* 000004EC-0000050C       .text CheckCreateHeap__FP10fopAc_ac_c */
static BOOL CheckCreateHeap(fopAc_ac_c* i_this) {
    return static_cast<daNpc_Gk1_c*>(i_this)->CreateHeap();
}

/* 0000050C-0000058C       .text init_GK1_0__11daNpc_Gk1_cFv */
bool daNpc_Gk1_c::init_GK1_0() {
    if (dComIfGs_isEventBit(dSv_event_flag_c::UNK_2D01)) {
        set_action(&daNpc_Gk1_c::wait_action1, NULL);
        return true;
    }
    return false;
}

/* 0000058C-00000720       .text createInit__11daNpc_Gk1_cFv */
bool daNpc_Gk1_c::createInit() {
    mEventIdTbl[0] = dComIfGp_evmng_getEventIdx(l_evn_tbl[0]);
    mEventCut.setActorInfo2("Gk1", this);
    attention_info.flags = fopAc_Attn_LOCKON_TALK_e | fopAc_Attn_ACTION_SPEAK_e;
    cullSizeFar = 12000.0f / mDoLib_clipper::getFar();
    switch (mSubType) {
    case 0:
        break;
    }
    attention_info.distances[1] = 0xA9;
    attention_info.distances[3] = 0xA9;
    gravity = -4.5f;
    mBckNum = 5;

    bool ret;
    switch (mSubType) {
    case 0:
        ret = init_GK1_0();
        break;
    default:
        ret = false;
        break;
    }
    if (!ret) {
        return false;
    }

    mMdlAngle = current.angle;
    shape_angle = mMdlAngle;
    mStts.Init(0xFF, 0xFF, this);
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

/* 00000720-000007C8       .text play_animation__11daNpc_Gk1_cFv */
void daNpc_Gk1_c::play_animation() {
    u32 mtrlSndId = 0;
    play_btp_anm();
    if (mObjAcch.ChkGroundHit()) {
        mtrlSndId = dComIfG_Bgsp()->GetMtrlSndId(mObjAcch.m_gnd);
    }
    mbMorfAnimStopped = mpMorf->play(&eyePos, mtrlSndId, dComIfGp_getReverb(fopAcM_GetRoomNo(this)));
    if (mpMorf->getFrame() < mPrevFrame) {
        mbMorfAnimStopped = 1;
    }
    mPrevFrame = mpMorf->getFrame();
}

/* 000007C8-00000930       .text setMtx__11daNpc_Gk1_cFb */
void daNpc_Gk1_c::setMtx(bool i_setEyePos) {
    J3DModel* model = mpMorf->getModel();
    model->setBaseScale(scale);
    mDoMtx_stack_c::transS(current.pos.x, current.pos.y, current.pos.z);
    mDoMtx_stack_c::ZXYrotM(mMdlAngle.x, mMdlAngle.y, mMdlAngle.z);
    mpMorf->getModel()->setBaseTRMtx(mDoMtx_stack_c::get());
    mpMorf->calc();
    if (mpHairModel) {
        mDoMtx_stack_c::copy(mpMorf->getModel()->getAnmMtx(m_hed_jnt_num));
        mpHairModel->setBaseTRMtx(mDoMtx_stack_c::get());
        mpHairModel->calc();
    }
    if (mpHatModel) {
        mDoMtx_stack_c::copy(mpMorf->getModel()->getAnmMtx(m_hed_jnt_num));
        mpHatModel->setBaseTRMtx(mDoMtx_stack_c::get());
        mpHatModel->calc();
    }
    setAttention(i_setEyePos);
}

/* 00000930-00000944       .text bckResID__11daNpc_Gk1_cFi */
s32 daNpc_Gk1_c::bckResID(int i_idx) {
    static const u32 a_resID_tbl[5] = {
        dRes_ID_GK_BCK_GK_WAIT01_e,
        dRes_ID_GK_BCK_GK_WALK_e,
        dRes_ID_GK_BCK_GK_TALK01_e,
        dRes_ID_GK_BCK_GK_TALK02_e,
        dRes_ID_GK_BCK_GK_TALK03_e,
    };
    return a_resID_tbl[i_idx];
}

/* 00000944-00000958       .text btpResID__11daNpc_Gk1_cFi */
s32 daNpc_Gk1_c::btpResID(int i_idx) {
    static const u32 a_resID_tbl[1] = {dRes_ID_GK_BTP_GK_e};
    return a_resID_tbl[i_idx];
}

/* 00000958-00000A5C       .text setBtp__11daNpc_Gk1_cFScb */
bool daNpc_Gk1_c::setBtp(signed char i_btpNum, bool i_modify) {
    J3DModel* a_model = mpMorf->getModel();
    if (i_btpNum < 0) {
        return false;
    }
    int resId = btpResID(i_btpNum);
    J3DAnmTexPattern* a_btp = (J3DAnmTexPattern*)dComIfG_getObjectIDRes(mArcName, resId);
    JUT_ASSERT(0x1C3, a_btp != NULL);
    mBtpNum = i_btpNum;
    mBtpFrame = 0;
    mBlinkTimer = 0;
    return mBtpAnm.init(a_model->getModelData(), a_btp, 1, J3DFrameCtrl::EMode_NONE, 1.0f, 0, -1, i_modify, 0) ? true : false;
}

/* 00000A5C-00000A7C       .text init_texPttrnAnm__11daNpc_Gk1_cFScb */
bool daNpc_Gk1_c::init_texPttrnAnm(signed char i_btpNum, bool i_modify) {
    return setBtp(i_btpNum, i_modify);
}

/* 00000A7C-00000B18       .text play_btp_anm__11daNpc_Gk1_cFv */
void daNpc_Gk1_c::play_btp_anm() {
    u8 frameMax = mBtpAnm.getBtpAnm()->getFrameMax();
    if (mBtpNum != 0 || !cLib_calcTimer(&mBlinkTimer)) {
        mBtpFrame += 1;
        if (mBtpFrame >= frameMax) {
            if (mBtpNum != 0) {
                mBtpFrame = frameMax;
            } else {
                mBlinkTimer = cLib_getRndValue(0x3C, 0x5A);
                mBtpFrame = 0;
            }
        }
    }
}

/* 00000B18-00000BB4       .text setAnm_anm__11daNpc_Gk1_cFPQ211daNpc_Gk1_c9anm_prm_c */
void daNpc_Gk1_c::setAnm_anm(daNpc_Gk1_c::anm_prm_c* i_prm) {
    if (i_prm->bckNum < 0 || mBckNum == i_prm->bckNum) {
        return;
    }
    s32 resId = bckResID(i_prm->bckNum);
    dNpc_setAnmIDRes(mpMorf, i_prm->loopMode, i_prm->morf, i_prm->speed, resId, -1, mArcName);
    mBckNum = i_prm->bckNum;
    mbMorfAnimStopped = 0;
    m79D = 0;
    mPrevFrame = 0.0f;
}

/* 00000BB4-00000C20       .text setAnm__11daNpc_Gk1_cFv */
void daNpc_Gk1_c::setAnm() {
    static anm_prm_c a_anm_prm_tbl[3] = {
        {-1, -1, 0.0f, 0.0f, (u32)-1},
        {0, 0, 8.0f, 1.0f, 2},
        {-1, -1, 0.0f, 0.0f, (u32)-1},
    };
    init_texPttrnAnm(a_anm_prm_tbl[mStatus].btpNum, true);
    setAnm_anm(&a_anm_prm_tbl[mStatus]);
}

/* 00000C20-00000C24       .text chngAnmTag__11daNpc_Gk1_cFv */
void daNpc_Gk1_c::chngAnmTag() {
}

/* 00000C24-00000C28       .text ctrlAnmTag__11daNpc_Gk1_cFv */
void daNpc_Gk1_c::ctrlAnmTag() {
}

/* 00000C28-00000C68       .text chngAnmAtr__11daNpc_Gk1_cFUc */
void daNpc_Gk1_c::chngAnmAtr(unsigned char i_attr) {
    if (i_attr == mAnmAttr || i_attr > 5) {
        return;
    }
    mAnmAttr = i_attr;
    setAnm_ATR();
}

/* 00000C68-00000C74       .text ctrlAnmAtr__11daNpc_Gk1_cFv */
void daNpc_Gk1_c::ctrlAnmAtr() {
    switch (mAnmAttr) {
    case 5:
        break;
    }
}

/* 00000C74-00000CD8       .text setAnm_ATR__11daNpc_Gk1_cFv */
void daNpc_Gk1_c::setAnm_ATR() {
    static anm_prm_c a_anm_prm_tbl[5] = {
        {0, 0, 8.0f, 1.0f, 2},
        {1, 0, 8.0f, 1.0f, 2},
        {2, 0, 8.0f, 1.0f, 2},
        {3, 0, 8.0f, 1.0f, 2},
        {4, 0, 8.0f, 1.0f, 2},
    };
#if TARGET_PC
    // chngAnmAtr accepts attribute 5, which indexes one past the end of this table in the
    // original (it reads the next .data object). Ignore it instead of reading out of bounds.
    if (mAnmAttr >= ARRAY_SIZE(a_anm_prm_tbl)) {
        return;
    }
#endif
    init_texPttrnAnm(a_anm_prm_tbl[mAnmAttr].btpNum, true);
    setAnm_anm(&a_anm_prm_tbl[mAnmAttr]);
}

/* 00000CD8-00000D94       .text anmAtr__11daNpc_Gk1_cFUs */
void daNpc_Gk1_c::anmAtr(unsigned short i_msgStatus) {
    switch (i_msgStatus) {
    case fopMsgStts_MSG_TYPING_e: {
        if (mAnmAtrSet == 0) {
            chngAnmAtr(dComIfGp_getMesgAnimeAttrInfo());
            mAnmAtrSet += 1;
        }
        u8 tagInfo = dComIfGp_getMesgAnimeTagInfo();
        if (tagInfo != 0xFF && tagInfo != mMesgTagInfo) {
            dComIfGp_clearMesgAnimeTagInfo();
            mMesgTagInfo = tagInfo;
            chngAnmTag();
        }
        break;
    }
    case fopMsgStts_MSG_DISPLAYED_e:
        mAnmAtrSet = 0;
        break;
    }
    ctrlAnmAtr();
    ctrlAnmTag();
}

/* 00000D94-00000EAC       .text next_msgStatus__11daNpc_Gk1_cFPUl */
u16 daNpc_Gk1_c::next_msgStatus(u32* pMsgNo) {
    u16 status = fopMsgStts_MSG_CONTINUES_e;
    switch (*pMsgNo) {
    case 0x28A1:
        *pMsgNo = 0x28A2;
        break;
    case 0x28A2:
        *pMsgNo = 0x28A3;
        break;
    case 0x28A3:
        *pMsgNo = 0x28A4;
        break;
    case 0x28A4:
        *pMsgNo = 0x28A5;
        break;
    case 0x28A6:
        *pMsgNo = 0x28A7;
        break;
    case 0x28A7:
        *pMsgNo = 0x28A8;
        break;
    case 0x28A8:
        if (dComIfGs_isEventBit(dSv_event_flag_c::UNK_1640)) {
            status = fopMsgStts_MSG_ENDS_e;
        } else {
            *pMsgNo = 0x28A9;
        }
        break;
    case 0x28A9:
        *pMsgNo = 0x28AA;
        break;
    case 0x28AB:
        *pMsgNo = 0x28AC;
        break;
    case 0x28AC:
        *pMsgNo = 0x28AD;
        break;
    case 0x28AD:
        *pMsgNo = 0x28AE;
        break;
    case 0x28AF:
        *pMsgNo = 0x28B0;
        break;
    default:
        status = fopMsgStts_MSG_ENDS_e;
        break;
    }
    return status;
}

/* 00000EAC-00000F50       .text getMsg_GK1_0__11daNpc_Gk1_cFv */
u32 daNpc_Gk1_c::getMsg_GK1_0() {
    if (dComIfGs_isEventBit(dSv_event_flag_c::UNK_0B02) && !dComIfGs_isEventBit(dSv_event_flag_c::UNK_1680)) {
        return 0x28A1;
    }
    if (dKy_daynight_check() == 0) {
        return 0x28A6 + (dComIfGs_isEventBit(dSv_event_flag_c::UNK_1640) ? 1 : 0);
    }
    return dComIfGs_isEventBit(dSv_event_flag_c::UNK_0E08) ? 0x28AF : 0x28AB;
}

/* 00000F50-00000F8C       .text getMsg__11daNpc_Gk1_cFv */
u32 daNpc_Gk1_c::getMsg() {
    u32 msgNo = 0;
    switch (mSubType) {
    case 0:
        msgNo = getMsg_GK1_0();
        break;
    }
    return msgNo;
}

/* 00000F8C-00001018       .text eventOrder__11daNpc_Gk1_cFv */
void daNpc_Gk1_c::eventOrder() {
    if (mOrderType == 1 || mOrderType == 2) {
        eventInfo.onCondition(dEvtCnd_CANTALK_e);
        if (mOrderType == 1) {
            fopAcM_orderSpeakEvent(this);
        }
    } else if (mOrderType >= 3) {
        mEventIdx = mOrderType - 3;
        fopAcM_orderOtherEventId(this, mEventIdTbl[mEventIdx]);
    }
}

/* 00001018-000010CC       .text checkOrder__11daNpc_Gk1_cFv */
void daNpc_Gk1_c::checkOrder() {
    if (eventInfo.checkCommandDemoAccrpt()) {
        if (dComIfGp_evmng_startCheck(mEventIdTbl[mEventIdx]) && mOrderType >= 3) {
            mOrderType = 0;
            mAnmAttr = 0xFF;
            mMesgTagInfo = 0xFF;
        }
    } else if (eventInfo.getCommand() == dEvtCmd_INTALK_e) {
        if (mOrderType == 1 || mOrderType == 2) {
            mOrderType = 0;
            mbTalkReq = 1;
        }
    }
}

/* 000010CC-00001164       .text chk_talk__11daNpc_Gk1_cFv */
bool daNpc_Gk1_c::chk_talk() {
    if (dComIfGp_event_chkTalkXY()) {
        if (dComIfGp_evmng_ChkPresentEnd()) {
            mPreItemNo = dComIfGp_event_getPreItemNo();
            return true;
        }
        return false;
    }
    mPreItemNo = 0xFF;
    return true;
}

/* 00001164-000011A4       .text chk_parts_notMov__11daNpc_Gk1_cFv */
bool daNpc_Gk1_c::chk_parts_notMov() {
    bool moving = false;
    if (mPrevHeadY != m_jnt.getHead_y() || mPrevBackboneY != m_jnt.getBackbone_y() || mPrevAngleY != current.angle.y) {
        moving = true;
    }
    return moving;
}

/* 000011A4-000011F8       .text searchByID__11daNpc_Gk1_cFUiPi */
fopAc_ac_c* daNpc_Gk1_c::searchByID(fpc_ProcID i_procId, int* o_notFound) {
    fopAc_ac_c* actor = NULL;
    *o_notFound = 0;
    if (!fopAcM_SearchByID(i_procId, &actor)) {
        *o_notFound = 1;
    }
    return actor;
}

/* 000011F8-000013BC       .text lookBack__11daNpc_Gk1_cFv */
void daNpc_Gk1_c::lookBack() {
    cXyz dstPos;
    cXyz* dstPos_p;
    cXyz srcPos;
    s16 desiredYrot;
    mPrevHeadY = m_jnt.getHead_y();
    mPrevBackboneY = m_jnt.getBackbone_y();
    mPrevAngleY = current.angle.y;
    srcPos = current.pos;
    srcPos.y = eyePos.y;
    dstPos.set(0.0f, 0.0f, 0.0f);
    dstPos_p = NULL;
    desiredYrot = current.angle.y;
    bool headOnlyFollow = mbHeadOnlyFollow;

    switch (mLookBackState) {
    case 1:
        mLookPos = dNpc_playerEyePos(-20.0f);
        dstPos = mLookPos;
        dstPos_p = &dstPos;
        break;
    case 2:
        dstPos = mLookPos;
        dstPos_p = &dstPos;
        break;
    case 3:
        desiredYrot = m79A;
        break;
    case 4: {
        int notFound;
        fopAc_ac_c* target = searchByID(mLookTargetId, &notFound);
        if (target && notFound == 0) {
            mLookPos = target->current.pos;
            mLookPos.y = target->eyePos.y;
            dstPos = mLookPos;
            dstPos_p = &dstPos;
        }
        break;
    }
    }
    m_jnt.lookAtTarget_2(&current.angle.y, dstPos_p, srcPos, desiredYrot, l_HIO.mPrm.m12, headOnlyFollow);
}

/* 000013BC-0000143C       .text chkAttention__11daNpc_Gk1_cFv */
bool daNpc_Gk1_c::chkAttention() {
    dAttention_c& attention = dComIfGp_getAttention();
    if (attention.LockonTruth()) {
        return this == attention.LockonTarget(0);
    } else {
        return this == attention.ActionTarget(0);
    }
}

/* 0000143C-00001494       .text setAttention__11daNpc_Gk1_cFb */
void daNpc_Gk1_c::setAttention(bool i_setEyePos) {
    attention_info.position.set(current.pos.x, current.pos.y + l_HIO.mPrm.mAttnPosOffsetY, current.pos.z);
    if (!mbSetEyePos && !i_setEyePos) {
        return;
    }
    eyePos.set(mEyePos.x, mEyePos.y, mEyePos.z);
}

/* 00001494-0000151C       .text decideType__11daNpc_Gk1_cFi */
bool daNpc_Gk1_c::decideType(int) {
    if (mType > 0) {
        return true;
    }
    mType = 1;
    mSubType = 0;
    strcpy(mArcName, "Gk");
    bool ret = false;
    if (mType != -1 && mSubType != -1) {
        ret = true;
    }
    return ret;
}

/* 0000151C-000015BC       .text privateCut__11daNpc_Gk1_cFi */
void daNpc_Gk1_c::privateCut(int i_staffIdx) {
    static char* a_cut_tbl[] = {
        "dummy",
    };

    if (i_staffIdx != -1) {
        mActIdx = dComIfGp_evmng_getMyActIdx(i_staffIdx, a_cut_tbl, ARRAY_SSIZE(a_cut_tbl), 1, 0);
        if (mActIdx == -1) {
            dComIfGp_evmng_cutEnd(i_staffIdx);
        } else {
            dComIfGp_evmng_getIsAddvance(i_staffIdx);
            dComIfGp_evmng_cutEnd(i_staffIdx);
        }
    }
}

/* 000015BC-000015E0       .text endEvent__11daNpc_Gk1_cFv */
void daNpc_Gk1_c::endEvent() {
    dComIfGp_event_reset();
    mAnmAttr = 0xFF;
    mMesgTagInfo = 0xFF;
}

/* 000015E0-00001618       .text isEventEntry__11daNpc_Gk1_cFv */
s32 daNpc_Gk1_c::isEventEntry() {
    return dComIfGp_evmng_getMyStaffId(mEventCut.getActorName());
}

/* 00001618-0000169C       .text event_proc__11daNpc_Gk1_cFi */
void daNpc_Gk1_c::event_proc(int i_staffIdx) {
    if (dComIfGp_evmng_endCheck(mEventIdTbl[mEventIdx])) {
        endEvent();
    } else if (!mEventCut.cutProc()) {
        privateCut(i_staffIdx);
    }
}

/* 0000169C-00001748       .text set_action__11daNpc_Gk1_cFM11daNpc_Gk1_cFPCvPvPv_iPv */
BOOL daNpc_Gk1_c::set_action(ActionFunc i_action, void* i_param) {
    if (mCurrentAction != i_action) {
        if (mCurrentAction) {
            mActionPhase = 9;
            (this->*mCurrentAction)(i_param);
        }
        mCurrentAction = i_action;
        mActionPhase = 0;
        (this->*mCurrentAction)(i_param);
    }
    return TRUE;
}

/* 00001748-000017C8       .text setStt__11daNpc_Gk1_cFSc */
void daNpc_Gk1_c::setStt(signed char i_status) {
    s8 prevStatus = mStatus;
    mStatus = i_status;
    switch (mStatus) {
    case 1:
        mOrderType = 0;
        speedF = 0.0f;
        break;
    case 2:
        mOrderType = 0;
        mAnmAttr = 0xFF;
        mMesgTagInfo = 0xFF;
        mAnmAtrSet = 0;
        mPrevStatus = prevStatus;
        break;
    }
    setAnm();
}

/* 000017C8-000019E0       .text chk_attn__11daNpc_Gk1_cFv */
bool daNpc_Gk1_c::chk_attn() {
    daPy_py_c* player = (daPy_py_c*)dComIfGp_getPlayer(0);
    cXyz diff = current.pos - player->current.pos;
    cXyz diffXZ(diff.x, 0.0f, diff.z);
    f32 distXZ = diffXZ.abs();
    f32 diffY = current.pos.y - player->current.pos.y;
    s16 angle = cLib_targetAngleY(&current.pos, &player->current.pos) - current.angle.y;

    bool ret = false;
    bool inRange = false;
    if ((u8)mLookBackState == 1) {
        if (distXZ < 200.0f && abs(angle) / 182.04445f < 90.0f) {
            inRange = true;
        }
    } else {
        if (distXZ < 200.0f && abs(angle) / 182.04445f < 60.0f) {
            inRange = true;
        }
    }
    if (inRange && std::fabsf(diffY) < 300.0f) {
        ret = true;
    }
    return ret;
}

/* 000019E0-00001B74       .text wait_1__11daNpc_Gk1_cFv */
BOOL daNpc_Gk1_c::wait_1() {
    cXyz diff = current.pos - dComIfGp_getPlayer(0)->current.pos;
    cXyz diffXZ(diff.x, 0.0f, diff.z);
    mbTurnBack = diffXZ.abs() > 300.0f;
    if (mbTurnBack) {
        cLib_addCalcAngleS(&current.angle.y, mInitAngle.y, 4, 0x800, 0x80);
    }

    if (mbTalkReq) {
        if (chk_talk()) {
            setStt(2);
            mLookBackState = 1;
            mbHeadOnlyFollow = false;
            mbTurnBack = 0;
            m_jnt.setTrn();
        }
        return TRUE;
    }

    mOrderType = 2;
    mbHeadOnlyFollow = true;
    if (chk_attn()) {
        mLookBackState = 1;
    } else {
        mLookBackState = 0;
    }
    return TRUE;
}

/* 00001B74-00001C74       .text talk_1__11daNpc_Gk1_cFv */
BOOL daNpc_Gk1_c::talk_1() {
    bool moving = chk_parts_notMov();
    talk(1);
    if (!mpCurrMsg) {
        return TRUE;
    }
    switch (mpCurrMsg->mStatus) {
    case fopMsgStts_MSG_TYPING_e:
    case fopMsgStts_BOX_OPENING_e:
        break;
    case fopMsgStts_MSG_DESTROYED_e:
        switch (mCurrMsgNo) {
        case 0x28A5:
            dComIfGs_onEventBit(dSv_event_flag_c::UNK_1680);
            break;
        case 0x28AA:
            dComIfGs_onEventBit(dSv_event_flag_c::UNK_1640);
            break;
        }
        mPreItemNo = 0xFF;
        mbTalkReq = 0;
        setStt(mPrevStatus);
        m790 = cLib_getRndValue(0xF, 0x1E);
        endEvent();
        break;
    }
    return moving;
}

/* 00001C74-00001D30       .text wait_action1__11daNpc_Gk1_cFPv */
int daNpc_Gk1_c::wait_action1(void*) {
    switch (mActionPhase) {
    case 0:
        setStt(1);
        mbTurnBack = 1;
        mActionPhase += 1;
        break;
    case 1:
    case 2:
    case 3:
        mbAttention = chkAttention();
        switch (mStatus) {
        case 1:
            mbSetEyePos = wait_1();
            break;
        case 2:
            mbSetEyePos = talk_1();
            break;
        }
        break;
    case 9:
    default:
        break;
    }
    return 1;
}

/* 00001D30-00001E70       .text demo__11daNpc_Gk1_cFv */
bool daNpc_Gk1_c::demo() {
    if (demoActorID == 0) {
        if (mbInDemo) {
            mbInDemo = false;
        }
    } else {
        if (!mbInDemo) {
            mbInDemo = true;
            m7A1 = 0;
            m_jnt.setHead_y(0);
            m_jnt.setHead_x(0);
            m_jnt.setBackBone_y(0);
            m_jnt.setBackBone_x(0);
        }
        dDemo_actor_c* demo_actor_p = dComIfGp_demo_getActor(demoActorID);
        if (mBtpAnm.getBtpAnm()) {
            u8 frameMax = mBtpAnm.getBtpAnm()->getFrameMax();
            mBtpFrame += 1;
            if (mBtpFrame >= frameMax) {
                mBtpFrame = frameMax;
            }
        }
        J3DAnmTexPattern* btp_dat = demo_actor_p->getP_BtpData(mArcName);
        if (btp_dat) {
            mBtpAnm.init(mpMorf->getModel()->getModelData(), btp_dat, 1, J3DFrameCtrl::EMode_NONE, 1.0f, 0, -1, true, FALSE);
            mBtpNum = 1;
            mBtpFrame = 0;
        }
        dDemo_setDemoData(this, 0x6A, mpMorf, mArcName);
    }
    return mbInDemo;
}

/* 00001E70-00001F48       .text shadowDraw__11daNpc_Gk1_cFv */
void daNpc_Gk1_c::shadowDraw() {
    cXyz shadow_pos(current.pos.x, current.pos.y + 150.0f, current.pos.z);
    mShadowId = dComIfGd_setShadow(
        mShadowId,
        1,
        mpMorf->getModel(),
        &shadow_pos,
        800.0f,
        40.0f,
        current.pos.y,
        mObjAcch.GetGroundH(),
        mObjAcch.m_gnd,
        &tevStr,
        0,
        1.0f,
        dDlst_shadowControl_c::getSimpleTex()
    );
    if (mShadowId != 0) {
        if (mpHairModel) {
            dComIfGd_addRealShadow(mShadowId, mpHairModel);
        }
        if (mpHatModel) {
            dComIfGd_addRealShadow(mShadowId, mpHatModel);
        }
    }
}

/* 00001F48-00002064       .text _draw__11daNpc_Gk1_cFv */
BOOL daNpc_Gk1_c::_draw() {
    J3DModel* a_model = mpMorf->getModel();
    J3DModelData* a_mdl_data = a_model->getModelData();
    if (m7A0 != 0 || m7A2 != 0) {
        return TRUE;
    }
    g_env_light.settingTevStruct(TEV_TYPE_ACTOR, &current.pos, &tevStr);
    g_env_light.setLightTevColorType(a_model, &tevStr);
    mBtpAnm.entry(a_mdl_data, mBtpFrame);
    mpMorf->entryDL();
    mBtpAnm.remove(a_mdl_data);
    if (mpHairModel) {
        g_env_light.setLightTevColorType(mpHairModel, &tevStr);
        mDoExt_modelEntryDL(mpHairModel);
    }
    if (mpHatModel) {
        g_env_light.setLightTevColorType(mpHatModel, &tevStr);
        mDoExt_modelEntryDL(mpHatModel);
    }
    shadowDraw();
    dSnap_RegistFig(DSNAP_TYPE_UNK59, this, 1.0f, 1.0f, 1.0f);
    return TRUE;
}

/* 00002064-00002280       .text _execute__11daNpc_Gk1_cFv */
BOOL daNpc_Gk1_c::_execute() {
    if (!mbFirstExecute) {
        mInitPos = current.pos;
        mInitAngle = current.angle;
        mbFirstExecute = true;
    }
    m_jnt.setParam(l_HIO.mPrm.mMaxBackboneX, l_HIO.mPrm.mMaxBackboneY,
        l_HIO.mPrm.mMinBackboneX, l_HIO.mPrm.mMinBackboneY,
        l_HIO.mPrm.mMaxHeadX, l_HIO.mPrm.mMaxHeadY,
        l_HIO.mPrm.mMinHeadX, l_HIO.mPrm.mMinHeadY,
        l_HIO.mPrm.mMaxTurnStep);
    if (m7A0 != 0 && demoActorID == 0) {
        return TRUE;
    }
    checkOrder();
    if (!demo()) {
        s32 staffIdx = -1;
        if (dComIfGp_event_runCheck() && !eventInfo.checkCommandTalk()) {
            staffIdx = isEventEntry();
        }
        if (staffIdx >= 0) {
            event_proc(staffIdx);
        } else {
            (this->*mCurrentAction)(NULL);
        }
        lookBack();
        fopAcM_posMoveF(this, mStts.GetCCMoveP());
        mObjAcch.CrrPos(*dComIfG_Bgsp());
        play_animation();
    } else {
        m7A0 = 0;
    }
    eventOrder();
    mMdlAngle = current.angle;
    if (m7A1 == 0) {
        shape_angle = current.angle;
    }
    tevStr.mRoomNo = dComIfG_Bgsp()->GetRoomId(mObjAcch.m_gnd);
    tevStr.mEnvrIdxOverride = dComIfG_Bgsp()->GetPolyColor(mObjAcch.m_gnd);
    setMtx(false);
    if (!mbInDemo) {
        setCollision(90.0f, 200.0f);
    }
    return TRUE;
}

/* 00002280-000022D4       .text _delete__11daNpc_Gk1_cFv */
BOOL daNpc_Gk1_c::_delete() {
    dComIfG_resDelete(&mPhs, mArcName);
    if (heap && mpMorf) {
        mpMorf->stopZelAnime();
    }
    return TRUE;
}

/* 000022D4-00002520       .text _create__11daNpc_Gk1_cFv */
cPhs_State daNpc_Gk1_c::_create() {
    fopAcM_ct_Retail(this, daNpc_Gk1_c);
    static u32 a_siz_tbl[] = {
        0,
        0,
    };
    if (!decideType(fopAcM_GetParam(this) & 0xFF)) {
        return cPhs_ERROR_e;
    }
    cPhs_State state = dComIfG_resLoad(&mPhs, mArcName);
    mbLoadComplete = state == cPhs_COMPLEATE_e;
    if (!mbLoadComplete) {
        return state;
    }
    fopAcM_ct_Demo(this, daNpc_Gk1_c);
    if (!fopAcM_entrySolidHeap(this, CheckCreateHeap, a_siz_tbl[mType])) {
        return cPhs_ERROR_e;
    }
    fopAcM_SetMtx(this, mpMorf->getModel()->getBaseTRMtx());
    fopAcM_setCullSizeBox(this, -90.0f, -20.0f, -80.0f, 90.0f, 200.0f, 80.0f);
    if (createInit()) {
        return state;
    }
    return cPhs_ERROR_e;
}

/* 000027EC-00002AE8       .text bodyCreateHeap__11daNpc_Gk1_cFv */
BOOL daNpc_Gk1_c::bodyCreateHeap() {
    J3DModelData* a_mdl_dat = (J3DModelData*)dComIfG_getObjectIDRes(mArcName, dRes_ID_GK_BDL_GK_e);
    JUT_ASSERT(0x611, a_mdl_dat != NULL);
    mpMorf = JKR_NEW mDoExt_McaMorf(a_mdl_dat, NULL, NULL, NULL, -1, 1.0f, 0, -1, 1, NULL, 0x80000, 0x11020022);
    if (!mpMorf) {
        return FALSE;
    }
    if (!mpMorf->getModel()) {
        mpMorf = NULL;
        return FALSE;
    }
    if (!init_texPttrnAnm(0, false)) {
        mpMorf = NULL;
        return FALSE;
    }
    m_hed_jnt_num = a_mdl_dat->getJointName()->getIndex("head");
    JUT_ASSERT(0x625, m_hed_jnt_num >= 0);
    m_bbone_jnt_num = a_mdl_dat->getJointName()->getIndex("backbone");
    JUT_ASSERT(0x627, m_bbone_jnt_num >= 0);
    m_nck_jnt_num = a_mdl_dat->getJointName()->getIndex("neck");
    JUT_ASSERT(0x629, m_nck_jnt_num >= 0);
    mpMorf->getModel()->getModelData()->getJointNodePointer(m_hed_jnt_num)->setCallBack(nodeCB_Head);
    mpMorf->getModel()->getModelData()->getJointNodePointer(m_bbone_jnt_num)->setCallBack(nodeCB_BackBone);
    mpMorf->getModel()->getModelData()->getJointNodePointer(m_nck_jnt_num)->setCallBack(nodeCB_Neck);
    mpMorf->getModel()->setUserArea((uintptr_t)this);
    return TRUE;
}

/* 00002AE8-00002BA8       .text itemCreateHeap__11daNpc_Gk1_cFv */
BOOL daNpc_Gk1_c::itemCreateHeap() {
    J3DModelData* a_mdl_dat = (J3DModelData*)dComIfG_getObjectIDRes(mArcName, dRes_ID_GK_BDL_GK_HAIR_e);
    JUT_ASSERT(0x63E, a_mdl_dat != NULL);
    mpHairModel = mDoExt_J3DModel__create(a_mdl_dat, 0x80000, 0x11000022);
    if (!mpHairModel) {
        return FALSE;
    }
    return TRUE;
}

/* 00002BA8-00002C68       .text hat_CreateHeap__11daNpc_Gk1_cFv */
BOOL daNpc_Gk1_c::hat_CreateHeap() {
    J3DModelData* a_mdl_dat = (J3DModelData*)dComIfG_getObjectIDRes(mArcName, dRes_ID_GK_BDL_GK_HAT_e);
    JUT_ASSERT(0x64E, a_mdl_dat != NULL);
    mpHatModel = mDoExt_J3DModel__create(a_mdl_dat, 0x80000, 0x11000022);
    if (!mpHatModel) {
        return FALSE;
    }
    return TRUE;
}

/* 00002C68-00002D2C       .text CreateHeap__11daNpc_Gk1_cFv */
BOOL daNpc_Gk1_c::CreateHeap() {
    if (!bodyCreateHeap()) {
        return FALSE;
    }
    if (!itemCreateHeap()) {
        mpMorf = NULL;
        return FALSE;
    }
    if (!hat_CreateHeap()) {
        mpMorf = NULL;
        return FALSE;
    }
    mAcchCir.SetWall(30.0f, 90.0f);
    mObjAcch.Set(fopAcM_GetPosition_p(this), fopAcM_GetOldPosition_p(this), this, 1, &mAcchCir, fopAcM_GetSpeed_p(this), NULL, NULL);
    return TRUE;
}

/* 00002D2C-00002D4C       .text daNpc_Gk1_Create__FP10fopAc_ac_c */
static cPhs_State daNpc_Gk1_Create(fopAc_ac_c* i_this) {
    return ((daNpc_Gk1_c*)i_this)->_create();
}

/* 00002D4C-00002D6C       .text daNpc_Gk1_Delete__FP11daNpc_Gk1_c */
static BOOL daNpc_Gk1_Delete(daNpc_Gk1_c* i_this) {
    return ((daNpc_Gk1_c*)i_this)->_delete();
}

/* 00002D6C-00002D8C       .text daNpc_Gk1_Execute__FP11daNpc_Gk1_c */
static BOOL daNpc_Gk1_Execute(daNpc_Gk1_c* i_this) {
    return ((daNpc_Gk1_c*)i_this)->_execute();
}

/* 00002D8C-00002DAC       .text daNpc_Gk1_Draw__FP11daNpc_Gk1_c */
static BOOL daNpc_Gk1_Draw(daNpc_Gk1_c* i_this) {
    return ((daNpc_Gk1_c*)i_this)->_draw();
}

/* 00002DAC-00002DB4       .text daNpc_Gk1_IsDelete__FP11daNpc_Gk1_c */
static BOOL daNpc_Gk1_IsDelete(daNpc_Gk1_c*) {
    return TRUE;
}

static actor_method_class l_daNpc_Gk1_Method = {
    (process_method_func)daNpc_Gk1_Create,
    (process_method_func)daNpc_Gk1_Delete,
    (process_method_func)daNpc_Gk1_Execute,
    (process_method_func)daNpc_Gk1_IsDelete,
    (process_method_func)daNpc_Gk1_Draw,
};

actor_process_profile_definition g_profile_NPC_GK1 = {
    /* Layer ID     */ fpcLy_CURRENT_e,
    /* List ID      */ 0x0007,
    /* List Prio    */ fpcPi_CURRENT_e,
    /* Proc Name    */ fpcNm_NPC_GK1_e,
    /* Proc SubMtd  */ &g_fpcLf_Method.base,
    /* Size         */ sizeof(daNpc_Gk1_c),
    /* Size Other   */ 0,
    /* Parameters   */ 0,
    /* Leaf SubMtd  */ &g_fopAc_Method.base,
    /* Draw Prio    */ fpcDwPi_NPC_GK1_e,
    /* Actor SubMtd */ &l_daNpc_Gk1_Method,
    /* Status       */ 0x08 | fopAcStts_SHOWMAP_e | fopAcStts_NOCULLEXEC_e | fopAcStts_CULL_e | fopAcStts_UNK40000_e,
    /* Group        */ fopAc_ACTOR_e,
    /* Cull Type    */ fopAc_CULLBOX_CUSTOM_e,
};
