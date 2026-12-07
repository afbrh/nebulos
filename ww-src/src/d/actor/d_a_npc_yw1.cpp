/**
 * d_a_npc_yw1.cpp
 * NPC - Sue-Belle
 */

#include "d/dolzel_rel.h" // IWYU pragma: keep
#include "d/actor/d_a_npc_yw1.h"
#include "d/actor/d_a_npc_bm1.h"
#include "d/d_snap.h"
#include "d/d_kankyo_wether.h"
#include "m_Do/m_Do_ext.h"
#include "m_Do/m_Do_mtx.h"
#include "JSystem/JUtility/JUTAssert.h"
#include "f_pc/f_pc_executor.h"
#include "res/Object/Yw.h"

static daNpc_Yw1_HIO_c l_HIO;
static fopAc_ac_c* l_check_inf[20];
static int l_check_wrk;

static const cXyz l_eye_offset(15.0f, 10.0f, 0.0f);
static const cXyz l_head_center_offset(15.0f, 0.0f, 0.0f);
static const cXyz l_neck_front(0.0f, 1.0f, 0.0f);
static const cXyz l_neck_top(1.0f, 0.0f, 0.0f);
static cXyz l_hed_front(0.0f, 1.0f, 0.0f);

#define YW1_PRM (l_HIO.mChild[mType].mPrmTbl)

/* 00000150-000001DC       .text __ct__15daNpc_Yw1_HIO_cFv */
daNpc_Yw1_HIO_c::daNpc_Yw1_HIO_c() {
    static daNpc_Yw1_childHIO_c::hio_prm_c a_prm_tbl = {
        /* mMaxHeadX       */ 0x2000,
        /* mMaxHeadY       */ 0x1E78,
        /* mMinHeadX       */ -0x2000,
        /* mMinHeadY       */ -0x1E78,
        /* mMaxBackboneX   */ 0x0000,
        /* mMaxBackboneY   */ 0x20D0,
        /* mMinBackboneX   */ 0x0000,
        /* mMinBackboneY   */ -0x20D0,
        /* mMaxTurnStep    */ 0x0640,
        /* mMaxHeadTurnVel */ 0x04B0,
        /* mAttnOffsetY    */ 170.0f,
        /* mbDebugDraw     */ 0,
        /* mAreaDist       */ 300.0f,
        /* mWalkTurnScale  */ 6,
        /* mWalkTurnStep   */ 0x0400,
        /* mWalkAnmRate    */ 0.95f,
        /* mWalkSpeed      */ 1.2f,
        /* mWalkAccel      */ 0.5f,
    };
    mChild[0].m34 = 0;
    memcpy(&mChild[0].mPrmTbl, &a_prm_tbl, sizeof(daNpc_Yw1_childHIO_c::hio_prm_c));
    mNo = -1;
    m08 = -1;
}

/* 00000238-00000284       .text nodeCB_Hair__FP7J3DNodei */
static BOOL nodeCB_Hair(J3DNode* node, int calcTiming) {
    if (calcTiming == J3DNodeCBCalcTiming_In) {
        J3DModel* model = j3dSys.getModel();
        daNpc_Yw1_c* i_this = (daNpc_Yw1_c*)model->getUserArea();
        if (i_this != NULL) {
            i_this->_nodeCB_Hair(node, model);
        }
    }
    return TRUE;
}

/* 00000284-00000414       .text _nodeCB_Hair__11daNpc_Yw1_cFP7J3DNodeP8J3DModel */
void daNpc_Yw1_c::_nodeCB_Hair(J3DNode* node, J3DModel* model) {
    J3DJoint* joint = (J3DJoint*)node;
    int jntNo = joint->getJntNo();
    mDoMtx_stack_c::copy(model->getAnmMtx(jntNo));
    if (m_hair1 == jntNo) {
        mDoMtx_stack_c::YrotM(mHair1AngleY);
        mDoMtx_stack_c::ZrotM(mHair1AngleZ + (mNeckAngleX + mHair1Swing));
    } else if (m_hair2 == jntNo) {
        mDoMtx_stack_c::YrotM(mHair2AngleY);
        mDoMtx_stack_c::ZrotM(mHair2AngleZ + mHair2Swing);
    } else if (m_hair3 == jntNo) {
        mDoMtx_stack_c::YrotM(mHair3AngleY);
        mDoMtx_stack_c::ZrotM(mHair3AngleZ + mHair3Swing);
    }
    cMtx_copy(mDoMtx_stack_c::get(), J3DSys::mCurrentMtx);
    model->setAnmMtx(jntNo, mDoMtx_stack_c::get());
}

/* 00000450-0000049C       .text nodeCB_Head__FP7J3DNodei */
static BOOL nodeCB_Head(J3DNode* node, int calcTiming) {
    if (calcTiming == J3DNodeCBCalcTiming_In) {
        J3DModel* model = j3dSys.getModel();
        daNpc_Yw1_c* i_this = (daNpc_Yw1_c*)model->getUserArea();
        if (i_this != NULL) {
            i_this->_nodeCB_Head(node, model);
        }
    }
    return TRUE;
}

/* 0000049C-000005BC       .text _nodeCB_Head__11daNpc_Yw1_cFP7J3DNodeP8J3DModel */
void daNpc_Yw1_c::_nodeCB_Head(J3DNode* node, J3DModel* model) {
    static cXyz a_eye_pos_off(18.0f, 20.0f, 0.0f);

    J3DJoint* joint = (J3DJoint*)node;
    int jntNo = joint->getJntNo();
    mDoMtx_stack_c::copy(model->getAnmMtx(jntNo));
    mHeadPos.set(mDoMtx_stack_c::get()[0][3], mDoMtx_stack_c::get()[1][3], mDoMtx_stack_c::get()[2][3]);
    mDoMtx_stack_c::XrotM(m_jnt.getHead_y());
    mDoMtx_stack_c::ZrotM(-m_jnt.getHead_x());
    mDoMtx_stack_c::multVec(&a_eye_pos_off, &mHeadEyePos);
    cMtx_copy(mDoMtx_stack_c::get(), J3DSys::mCurrentMtx);
    model->setAnmMtx(jntNo, mDoMtx_stack_c::get());
}

/* 000005BC-00000608       .text nodeCB_BackBone__FP7J3DNodei */
static BOOL nodeCB_BackBone(J3DNode* node, int calcTiming) {
    if (calcTiming == J3DNodeCBCalcTiming_In) {
        J3DModel* model = j3dSys.getModel();
        daNpc_Yw1_c* i_this = (daNpc_Yw1_c*)model->getUserArea();
        if (i_this != NULL) {
            i_this->_nodeCB_BackBone(node, model);
        }
    }
    return TRUE;
}

/* 00000608-000006A8       .text _nodeCB_BackBone__11daNpc_Yw1_cFP7J3DNodeP8J3DModel */
void daNpc_Yw1_c::_nodeCB_BackBone(J3DNode* node, J3DModel* model) {
    J3DJoint* joint = (J3DJoint*)node;
    int jntNo = joint->getJntNo();
    mDoMtx_stack_c::copy(model->getAnmMtx(jntNo));
    mDoMtx_stack_c::XrotM(m_jnt.getBackbone_y());
    mDoMtx_stack_c::ZrotM(-m_jnt.getBackbone_x());
    cMtx_copy(mDoMtx_stack_c::get(), J3DSys::mCurrentMtx);
    model->setAnmMtx(jntNo, mDoMtx_stack_c::get());
}

/* 000006A8-000006C8       .text CheckCreateHeap__FP10fopAc_ac_c */
static BOOL CheckCreateHeap(fopAc_ac_c* i_this) {
    return ((daNpc_Yw1_c*)i_this)->CreateHeap();
}

/* 000006C8-00000740       .text searchActor_Bm1__FPvPv */
static void* searchActor_Bm1(void* i_actor, void*) {
    if (l_check_wrk < (int)ARRAY_SIZE(l_check_inf) && fopAc_IsActor(i_actor) &&
        fopAcM_GetName(i_actor) == fpcNm_NPC_BM1_e)
    {
        l_check_inf[l_check_wrk] = (fopAc_ac_c*)i_actor;
        l_check_wrk++;
    }
    return NULL;
}

/* 00000740-00000844       .text init_YW1_0__11daNpc_Yw1_cFv */
BOOL daNpc_Yw1_c::init_YW1_0() {
    if (!dComIfGs_isEventBit(dSv_event_flag_c::UNK_0520) && !dComIfGs_isEventBit(dSv_event_flag_c::UNK_0001)) {
        if (!mPathRun.isPath()) {
            return FALSE;
        }
        mbTsuboAnmReq = true;
        mTsuboId = fopAcM_create(fpcNm_TSUBO_e, 0x7F063F, &current.pos, fopAcM_GetRoomNo(this));
        set_action(&daNpc_Yw1_c::wait_action1, NULL);
        set_pthPoint(0);
        return mTsuboId != fpcM_ERROR_PROCESS_ID_e;
    }
    return FALSE;
}

/* 00000844-000008F8       .text init_YW1_1__11daNpc_Yw1_cFv */
BOOL daNpc_Yw1_c::init_YW1_1() {
    if (!dComIfGs_isEventBit(dSv_event_flag_c::UNK_0520)) {
        if (!dComIfGs_isEventBit(dSv_event_flag_c::UNK_0001)) {
            // Hide the map icon until the event is passed.
            actor_status &= ~0x3F;
        }
        set_action(&daNpc_Yw1_c::wait_action2, NULL);
        mbHidden = true;
        return TRUE;
    }
    return FALSE;
}

/* 000008F8-000009A4       .text init_YW1_2__11daNpc_Yw1_cFv */
BOOL daNpc_Yw1_c::init_YW1_2() {
    if (dComIfGs_isEventBit(dSv_event_flag_c::UNK_0520) &&
        (dKy_daynight_check() == 1 || !dComIfGs_isEventBit(0x2A20)))
    {
        set_action(&daNpc_Yw1_c::wait_action2, NULL);
        return TRUE;
    }
    return FALSE;
}

/* 000009A4-00000AB4       .text init_YW1_3__11daNpc_Yw1_cFv */
BOOL daNpc_Yw1_c::init_YW1_3() {
    if (dComIfGs_isEventBit(dSv_event_flag_c::UNK_0520) && dKy_daynight_check() == 0) {
        if (!mPathRun.isPath()) {
            return FALSE;
        }
        if (dComIfGs_isEventBit(0x2A20)) {
            mbTsuboAnmReq = true;
            mTsuboId = fopAcM_create(fpcNm_TSUBO_e, 0x7F063F, &current.pos, fopAcM_GetRoomNo(this));
            set_action(&daNpc_Yw1_c::wait_action1, NULL);
            set_pthPoint(0);
            return mTsuboId != fpcM_ERROR_PROCESS_ID_e;
        }
    }
    return FALSE;
}

/* 00000AB4-00000C9C       .text createInit__11daNpc_Yw1_cFv */
BOOL daNpc_Yw1_c::createInit() {
    mEventCut.setActorInfo2("Yw1", this);
    attention_info.flags = fopAc_Attn_LOCKON_TALK_e | fopAc_Attn_ACTION_SPEAK_e;
    attention_info.distances[fopAc_Attn_TYPE_TALK_e] = 0xAB;
    attention_info.distances[fopAc_Attn_TYPE_SPEAK_e] = 0xAB;

    int weight = 0xFF;
    u8 pathIdx = (fopAcM_GetParam(this) >> 16) & 0xFF;
    if (pathIdx != 0xFF) {
        mPathRun.setInf(pathIdx, current.roomNo, 1);
        if (mPathRun.isPath()) {
            fopAcM_OffStatus(this, fopAcStts_NOCULLEXEC_e);
            weight = 0xF0;
        } else {
            return FALSE;
        }
    }

    mBckNum = 7;

    BOOL ret;
    switch (mSubType) {
    case 0:
        ret = init_YW1_0();
        break;
    case 1:
        ret = init_YW1_1();
        break;
    case 2:
        ret = init_YW1_2();
        break;
    case 3:
        ret = init_YW1_3();
        break;
    default:
        ret = FALSE;
        break;
    }
    if (!ret) {
        return FALSE;
    }

    mAngle = current.angle;
    shape_angle = mAngle;
    gravity = -4.5f;
    mStts.Init(weight, 0xFF, this);
    mCyl.SetStts(&mStts);
    mCyl.Set(dNpc_cyl_src);
    play_animation();
    mObjAcch.CrrPos(*dComIfG_Bgsp());
    tevStr.mRoomNo = dComIfG_Bgsp()->GetRoomId(mObjAcch.m_gnd);
    tevStr.mEnvrIdxOverride = dComIfG_Bgsp()->GetPolyColor(mObjAcch.m_gnd);
    mpMorf->setMorf(0.0f);
    setMtx(true);
    return TRUE;
}

/* 00000C9C-00000D44       .text play_animation__11daNpc_Yw1_cFv */
void daNpc_Yw1_c::play_animation() {
    u32 sndId = 0;
    play_texPttrnAnm();
    if (mObjAcch.ChkGroundHit()) {
        sndId = dComIfG_Bgsp()->GetMtrlSndId(mObjAcch.m_gnd);
    }
    mbAnmEnd = mpMorf->play(&eyePos, sndId, dComIfGp_getReverb(fopAcM_GetRoomNo(this)));
    if (mpMorf->getFrame() < mPrevMorfFrame) {
        mbAnmEnd = true;
    }
    mPrevMorfFrame = mpMorf->getFrame();
}

/* 00000D44-00000E4C       .text upLift__11daNpc_Yw1_cFv */
u8 daNpc_Yw1_c::upLift() {
    int notFound;
    fopAc_ac_c* tsubo = searchByID(mTsuboId, &notFound);
    mbNoTsubo = notFound == 1;
    if (tsubo != NULL) {
        if (!fopAcM_CheckStatus(tsubo, 0x2000)) {
            fopAcM_setCarryNow(tsubo, FALSE);
        }

        cXyz offset(34.0f, -4.0f, 0.0f);
        MtxP headMtx = mpMorf->getModel()->getAnmMtx(m_hed_jnt_num);
        cXyz front;
        cMtx_multVecSR(headMtx, &l_hed_front, &front);
        tsubo->shape_angle.y = cM_atan2s(front.x, front.z);
        mDoMtx_stack_c::copy(headMtx);
        mDoMtx_stack_c::multVec(&offset, &tsubo->current.pos);
    }
    return mbNoTsubo;
}

/* 00000E4C-00000F48       .text setMtx__11daNpc_Yw1_cFb */
void daNpc_Yw1_c::setMtx(bool i_setEyePos) {
    J3DModel* model = mpMorf->getModel();
    model->setBaseScale(scale);
    mDoMtx_stack_c::transS(current.pos);
    mDoMtx_stack_c::ZXYrotM(mAngle);
    model->setBaseTRMtx(mDoMtx_stack_c::get());
    mpMorf->calc();
    setHairAngle();
    mpHeadModel->setBaseTRMtx(mpMorf->getModel()->getAnmMtx(m_hed_jnt_num));
    mpHeadModel->calc();
    upLift();
    setAttention(i_setEyePos);
}

/* 00000F48-00000F5C       .text bckResID__11daNpc_Yw1_cFi */
int daNpc_Yw1_c::bckResID(int i_bckNum) {
    static const int a_res_id_tbl[] = {
        dRes_ID_YW_BCK_WAIT01_e,
        dRes_ID_YW_BCK_YW_TWAIT_e,
        dRes_ID_YW_BCK_YW_TWALK_e,
        dRes_ID_YW_BCK_YW_TTALK_e,
        dRes_ID_YW_BCK_YW_TALK01_e,
        dRes_ID_YW_BCK_YW_WAIT02_e,
        dRes_ID_YW_BCK_YW_TALK02_e,
    };
    return a_res_id_tbl[i_bckNum];
}

/* 00000F5C-00000F70       .text btpResID__11daNpc_Yw1_cFi */
int daNpc_Yw1_c::btpResID(int i_btpNum) {
    static const int a_res_id_tbl[] = {
        dRes_ID_YW_BTP_YWHEAD01_e,
    };
    return a_res_id_tbl[i_btpNum];
}

/* 00000F70-00001078       .text init_texPttrnAnm__11daNpc_Yw1_cFScb */
bool daNpc_Yw1_c::init_texPttrnAnm(s8 i_btpNum, bool i_modify) {
    J3DModel* model = mpHeadModel;
    if (i_btpNum < 0) {
        return false;
    }

    J3DAnmTexPattern* a_btp = (J3DAnmTexPattern*)dComIfG_getObjectIDRes("Yw", btpResID(i_btpNum));
    JUT_ASSERT(0x28A, a_btp != NULL);
    mBtpNum = i_btpNum;
    mBtpFrame = 0;
    mBlinkTimer = 0;
    return mBtpAnm.init(model->getModelData(), a_btp, TRUE, J3DFrameCtrl::EMode_NONE, 1.0f, 0, -1, i_modify, FALSE) != 0;
}

/* 00001078-00001108       .text play_texPttrnAnm__11daNpc_Yw1_cFv */
void daNpc_Yw1_c::play_texPttrnAnm() {
    if (mBtpNum != 0 || cLib_calcTimer(&mBlinkTimer) == 0) {
        mBtpFrame++;
        s16 frameMax = mBtpAnm.getBtpAnm()->getFrameMax();
        if (mBtpFrame >= frameMax) {
            if (mBtpNum != 0) {
                mBtpFrame = frameMax;
            } else {
                mBlinkTimer = cLib_getRndValue(60, 90);
                mBtpFrame = 0;
            }
        }
    }
}

/* 00001108-000011AC       .text setAnm_anm__11daNpc_Yw1_cFPQ211daNpc_Yw1_c9anm_prm_c */
void daNpc_Yw1_c::setAnm_anm(daNpc_Yw1_c::anm_prm_c* i_prm) {
    if (i_prm->mBckNum < 0 || mBckNum == i_prm->mBckNum) {
        return;
    }
    dNpc_setAnmIDRes(mpMorf, i_prm->mLoopMode, i_prm->mMorf, i_prm->mSpeed, bckResID(i_prm->mBckNum), -1, "Yw");
    mBckNum = i_prm->mBckNum;
    mbAnmEnd = 0;
    m771 = 0;
    mPrevMorfFrame = 0.0f;
}

/* 000011AC-0000121C       .text setAnm_NUM__11daNpc_Yw1_cFii */
void daNpc_Yw1_c::setAnm_NUM(int i_idx, int i_setTex) {
    static anm_prm_c a_anm_prm_tbl[] = {
        {0, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {1, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {2, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {3, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {4, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {5, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {6, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
    };

    if (i_setTex) {
        init_texPttrnAnm(a_anm_prm_tbl[i_idx].mBtpNum, true);
    }
    setAnm_anm(&a_anm_prm_tbl[i_idx]);
}

/* 0000121C-00001288       .text setAnm__11daNpc_Yw1_cFv */
void daNpc_Yw1_c::setAnm() {
    static anm_prm_c a_anm_prm_tbl[] = {
        {-1, -1, 0.0f, 0.0f, -1},
        {5, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {-1, -1, 0.0f, 0.0f, -1},
        {2, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {5, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {2, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {5, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
    };

    init_texPttrnAnm(a_anm_prm_tbl[mStatus].mBtpNum, true);
    setAnm_anm(&a_anm_prm_tbl[mStatus]);
}

/* 00001288-0000128C       .text chngAnmTag__11daNpc_Yw1_cFv */
void daNpc_Yw1_c::chngAnmTag() {}

/* 0000128C-00001290       .text ctrlAnmTag__11daNpc_Yw1_cFv */
void daNpc_Yw1_c::ctrlAnmTag() {}

/* 00001290-000012D0       .text chngAnmAtr__11daNpc_Yw1_cFUc */
void daNpc_Yw1_c::chngAnmAtr(u8 i_atr) {
    if (i_atr == mAnmAtr || i_atr > 7) {
        return;
    }
    mAnmAtr = i_atr;
    setAnm_ATR();
}

/* 000012D0-000012D4       .text ctrlAnmAtr__11daNpc_Yw1_cFv */
void daNpc_Yw1_c::ctrlAnmAtr() {}

/* 000012D4-00001338       .text setAnm_ATR__11daNpc_Yw1_cFv */
void daNpc_Yw1_c::setAnm_ATR() {
    static anm_prm_c a_anm_prm_tbl[] = {
        {0, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {1, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {2, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {3, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {4, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {5, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {6, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        // Attribute 7 is accepted by chngAnmAtr but has no entry in the original table (it reads
        // past the end). Keep it harmless on PC.
        {-1, -1, 0.0f, 0.0f, -1},
    };

    init_texPttrnAnm(a_anm_prm_tbl[mAnmAtr].mBtpNum, true);
    setAnm_anm(&a_anm_prm_tbl[mAnmAtr]);
}

/* 00001338-000013F4       .text anmAtr__11daNpc_Yw1_cFUs */
void daNpc_Yw1_c::anmAtr(u16 i_msgStatus) {
    switch (i_msgStatus) {
    case fopMsgStts_MSG_TYPING_e: {
        if (mAtrCount == 0) {
            chngAnmAtr(dComIfGp_getMesgAnimeAttrInfo());
            mAtrCount++;
        }
        u8 tag = dComIfGp_getMesgAnimeTagInfo();
        if (tag != 0xFF && tag != mAnmTag) {
            dComIfGp_clearMesgAnimeTagInfo();
            mAnmTag = tag;
            chngAnmTag();
        }
        break;
    }
    case fopMsgStts_MSG_DISPLAYED_e:
        mAtrCount = 0;
        break;
    }
    ctrlAnmAtr();
    ctrlAnmTag();
}

/* 000013F4-0000148C       .text next_msgStatus__11daNpc_Yw1_cFPUl */
u16 daNpc_Yw1_c::next_msgStatus(u32* pMsgNo) {
    u16 ret = fopMsgStts_MSG_CONTINUES_e;
    switch (*pMsgNo) {
    case 0x8A3:
        if (!dComIfGs_isEventBit(0x2A20)) {
            *pMsgNo = 0x8A4;
        } else if (!dKy_daynight_check()) {
            *pMsgNo = 0x8A6;
        } else {
            *pMsgNo = 0x8A5;
        }
        break;
    default:
        ret = fopMsgStts_MSG_ENDS_e;
        break;
    }
    return ret;
}

/* 0000148C-00001588       .text getMsg_YW1_0__11daNpc_Yw1_cFv */
u32 daNpc_Yw1_c::getMsg_YW1_0() {
    if (mbPaid) {
        return 0x8A0;
    }
    if (mbNoTsubo) {
        return 0x89F;
    }
    if (dComIfGs_isEventBit(dSv_event_flag_c::UNK_0001)) {
        return dComIfGs_isEventBit(dSv_event_flag_c::UNK_0140) ? 0x89C : 0x89B;
    }
    if (mPathRun.isPath() && mbPathEnd == 1) {
        return mPathRun.getDir() == 1 ? 0x8A2 : 0x8A1;
    }
    if (dComIfGs_isEventBit(dSv_event_flag_c::UNK_0180)) {
        return 0x89A;
    }
    return dComIfGs_isEventBit(dSv_event_flag_c::UNK_2A80) ? 0x8AA : 0x899;
}

/* 00001588-00001600       .text getMsg_YW1_1__11daNpc_Yw1_cFv */
u32 daNpc_Yw1_c::getMsg_YW1_1() {
    if (dComIfGs_isEventBit(dSv_event_flag_c::UNK_0E20)) {
        return dComIfGs_isEventBit(dSv_event_flag_c::UNK_0120) ? 0x89E : 0x89D;
    }
    return dComIfGs_isEventBit(dSv_event_flag_c::UNK_0140) ? 0x89C : 0x89B;
}

/* 00001600-00001678       .text getMsg_YW1_2__11daNpc_Yw1_cFv */
u32 daNpc_Yw1_c::getMsg_YW1_2() {
    if (!dComIfGs_isEventBit(0x3A40)) {
        return 0x8A3;
    }
    if (!dComIfGs_isEventBit(0x2A20)) {
        return 0x8A7;
    }
    return dKy_daynight_check() == 0 ? 0x8A9 : 0x8A8;
}

/* 00001678-000016F0       .text getMsg_YW1_3__11daNpc_Yw1_cFv */
u32 daNpc_Yw1_c::getMsg_YW1_3() {
    if (mbPaid) {
        return 0x8A0;
    }
    if (mbNoTsubo) {
        return 0x89F;
    }
    if (mPathRun.isPath() && mbPathEnd == 1) {
        return mPathRun.getDir() == 1 ? 0x8A2 : 0x8A1;
    }
    return getMsg_YW1_2();
}

/* 000016F0-00001770       .text getMsg__11daNpc_Yw1_cFv */
u32 daNpc_Yw1_c::getMsg() {
    u32 msgNo = 0;
    switch (mSubType) {
    case 0:
        msgNo = getMsg_YW1_0();
        break;
    case 1:
        msgNo = getMsg_YW1_1();
        break;
    case 2:
        msgNo = getMsg_YW1_2();
        break;
    case 3:
        msgNo = getMsg_YW1_3();
        break;
    }
    return msgNo;
}

/* 00001770-000017C0       .text eventOrder__11daNpc_Yw1_cFv */
void daNpc_Yw1_c::eventOrder() {
    if (mEventState == 1 || mEventState == 2) {
        eventInfo.onCondition(dEvtCnd_CANTALK_e);
        if (mEventState == 1) {
            fopAcM_orderSpeakEvent(this);
        }
    }
}

/* 000017C0-00001800       .text checkOrder__11daNpc_Yw1_cFv */
void daNpc_Yw1_c::checkOrder() {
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

/* 00001800-00001898       .text chk_talk__11daNpc_Yw1_cFv */
bool daNpc_Yw1_c::chk_talk() {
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

/* 00001898-000018D8       .text chk_parts_notMov__11daNpc_Yw1_cFv */
bool daNpc_Yw1_c::chk_parts_notMov() {
    return mPrevHeadY == m_jnt.getHead_y() && mPrevBackboneY == m_jnt.getBackbone_y() &&
           mPrevAngleY == current.angle.y;
}

/* 000018D8-00001938       .text searchByID__11daNpc_Yw1_cFUiPi */
fopAc_ac_c* daNpc_Yw1_c::searchByID(fpc_ProcID i_id, int* o_notFound) {
    fopAc_ac_c* actor = NULL;
    if (o_notFound != NULL) {
        *o_notFound = 0;
    }
    if (!fopAcM_SearchByID(i_id, &actor) && o_notFound != NULL) {
        *o_notFound = 1;
    }
    return actor;
}

/* 00001938-000019E8       .text partner_search_sub__11daNpc_Yw1_cFPFPvPv_Pv */
bool daNpc_Yw1_c::partner_search_sub(void* (*i_searchFunc)(void*, void*)) {
    bool ret = false;
    mBm1Id = fpcM_ERROR_PROCESS_ID_e;

    l_check_wrk = 0;
    for (int i = 0; i < (int)ARRAY_SIZE(l_check_inf); i++) {
        l_check_inf[i] = NULL;
    }
    fpcEx_Search(i_searchFunc, this);

    if (l_check_wrk != 0) {
        mBm1Id = l_check_inf[0] != NULL ? fopAcM_GetID(l_check_inf[0]) : fpcM_ERROR_PROCESS_ID_e;
        ret = true;
    }
    return ret;
}

/* 000019E8-00001A54       .text partner_search__11daNpc_Yw1_cFv */
void daNpc_Yw1_c::partner_search() {
    if (mActionStep == 1) {
        bool found;
        switch (mSubType) {
        case 0:
            found = partner_search_sub(searchActor_Bm1);
            break;
        default:
            found = true;
            break;
        }
        if (found) {
            mActionStep++;
        }
    }
}

/* 00001A54-00001C2C       .text lookBack__11daNpc_Yw1_cFv */
void daNpc_Yw1_c::lookBack() {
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
        break;
    case 2:
        dstPos = mLookPos;
        dstPos_p = &dstPos;
        break;
    case 3:
        targetY = mLookTargetAngleY;
        break;
    case 4: {
        fopAc_ac_c* actor = searchByID(mLookActorId, NULL);
        if (actor != NULL) {
            mLookPos = actor->current.pos;
            mLookPos.y = actor->eyePos.y;
            dstPos = mLookPos;
            dstPos_p = &dstPos;
        }
        break;
    }
    }

    cLib_addCalcAngleS2(&mLookAtMaxVel, YW1_PRM.mMaxHeadTurnVel, 4, 0x800);
    if (!m_jnt.trnChk()) {
        mLookAtMaxVel = 0;
    }
    m_jnt.lookAtTarget(&current.angle.y, dstPos_p, srcPos, targetY, mLookAtMaxVel, headOnly);
}

/* 00001C2C-00001CAC       .text chkAttention__11daNpc_Yw1_cFv */
bool daNpc_Yw1_c::chkAttention() {
    dAttention_c& attention = dComIfGp_getAttention();
    if (attention.LockonTruth()) {
        return this == attention.LockonTarget(0);
    }
    return this == attention.ActionTarget(0);
}

/* 00001CAC-00001D28       .text setAttention__11daNpc_Yw1_cFb */
void daNpc_Yw1_c::setAttention(bool i_setEyePos) {
    cXyz pos = current.pos;
    attention_info.position.set(pos.x, pos.y + YW1_PRM.mAttnOffsetY, pos.z);
    if (mbSetEyePos || i_setEyePos) {
        eyePos.set(mHeadEyePos.x, mHeadEyePos.y, mHeadEyePos.z);
    }
}

/* 00001D28-00001DC4       .text decideType__11daNpc_Yw1_cFi */
bool daNpc_Yw1_c::decideType(int i_type) {
    mType = 0;
    mSubType = -1;
    switch (i_type) {
    case 0:
        mSubType = 0;
        break;
    case 1:
        mSubType = 1;
        break;
    case 2:
        mSubType = 2;
        break;
    case 3:
        mSubType = 3;
        break;
    default:
        return false;
    }
    return mType != -1 && mSubType != -1;
}

/* 00001DC4-00001E64       .text privateCut__11daNpc_Yw1_cFi */
void daNpc_Yw1_c::privateCut(int i_staffIdx) {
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

/* 00001E64-00001E88       .text endEvent__11daNpc_Yw1_cFv */
void daNpc_Yw1_c::endEvent() {
    dComIfGp_event_reset();
    mAnmAtr = 0xFF;
    mAnmTag = 0xFF;
}

/* 00001E88-00001EC0       .text isEventEntry__11daNpc_Yw1_cFv */
int daNpc_Yw1_c::isEventEntry() {
    return dComIfGp_evmng_getMyStaffId(mEventCut.getActorName());
}

/* 00001EC0-00001F18       .text event_proc__11daNpc_Yw1_cFi */
void daNpc_Yw1_c::event_proc(int i_staffIdx) {
    if (!mEventCut.cutProc()) {
        privateCut(i_staffIdx);
    }
    lookBack();
}

/* 00001F18-00001FC4       .text set_action__11daNpc_Yw1_cFM11daNpc_Yw1_cFPCvPvPv_iPv */
BOOL daNpc_Yw1_c::set_action(ProcFunc i_proc, void* i_arg) {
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

/* 00001FC4-0000205C       .text setStt__11daNpc_Yw1_cFSc */
void daNpc_Yw1_c::setStt(s8 i_status) {
    s8 prevStatus = mStatus;
    mStatus = i_status;
    switch (mStatus) {
    case 2:
        mAnmAtr = 0xFF;
        mAnmTag = 0xFF;
        mAtrCount = 0;
        mPrevStatus = prevStatus;
        break;
    case 3:
    case 5:
        mbHeadOnlyFollow = true;
        break;
    }
    setAnm();
    chngTsuboAnm();
}

/* 0000205C-0000212C       .text chngTsuboAnm__11daNpc_Yw1_cFv */
void daNpc_Yw1_c::chngTsuboAnm() {
    if (!mbTsuboAnmReq) {
        return;
    }

    if (!mbNoTsubo) {
        // Carrying the pot: swap to the "with pot" animations.
        switch (mBckNum) {
        case 4:
            setAnm_NUM(3, 1);
            break;
        case 5:
            setAnm_NUM(1, 1);
            break;
        }
    } else {
        // The pot is gone: swap back to the normal animations.
        switch (mBckNum) {
        case 1:
            setAnm_NUM(5, 1);
            break;
        case 3:
            setAnm_NUM(4, 1);
            break;
        }
        mbTsuboAnmReq = false;
    }
}

/* 0000212C-000022B8       .text chk_areaIN__11daNpc_Yw1_cFffs4cXyz */
bool daNpc_Yw1_c::chk_areaIN(f32 i_dist, f32 i_height, s16 i_angle, cXyz i_pos) {
    fopAc_ac_c* player = dComIfGp_getLinkPlayer();
    cXyz diff = player->current.pos - i_pos;
    cXyz diffXZ(diff.x, 0.0f, diff.z);
    f32 distXZ = diffXZ.abs();
    f32 dy = player->current.pos.y - i_pos.y;
    s16 angle = cLib_targetAngleY(&current.pos, &player->current.pos) - current.angle.y;
    if (distXZ < i_dist && std::fabsf(dy) < i_height && abs(angle) < i_angle) {
        return true;
    }
    return false;
}

/* 000022B8-00002360       .text set_pthPoint__11daNpc_Yw1_cFUc */
void daNpc_Yw1_c::set_pthPoint(u8 i_idx) {
    if (!mPathRun.isPath()) {
        return;
    }
    mPathRun.setIdx(i_idx);
    current.pos = mPathRun.getPoint(mPathRun.getIdx());
    if (mPathRun.nextIdx()) {
        cXyz nextPos = mPathRun.getPoint(mPathRun.getIdx());
        current.angle.y = cLib_targetAngleY(&current.pos, &nextPos);
    }
}

/* 00002360-00002D94       .text setHairAngle__11daNpc_Yw1_cFv */
void daNpc_Yw1_c::setHairAngle() {
    MtxP headMtx = mpMorf->getModel()->getAnmMtx(m_hed_jnt_num);

    cXyz headCenter;
    cXyz faceEye;
    cMtx_multVec(headMtx, &l_head_center_offset, &headCenter);
    cMtx_multVec(headMtx, &l_eye_offset, &faceEye);
    cXyz faceDir = faceEye - headCenter;
    s16 faceAngleY = cM_atan2s(faceDir.x, faceDir.z);
    f32 sinY = cM_ssin(faceAngleY);
    f32 cosY = cM_scos(faceAngleY);

    cXyz headPos(headMtx[0][3], headMtx[1][3], headMtx[2][3]);
    cXyz windVec;
    f32 windPow;
    dKyw_get_AllWind_vec(&headPos, &windVec, &windPow);
    f32 windPow2 = windPow * windPow;

    cXyz neckFront;
    cXyz neckTop;
    cMtx_multVecSR(headMtx, &l_neck_front, &neckFront);
    cMtx_multVecSR(headMtx, &l_neck_top, &neckTop);

    s16 prevNeckX = mNeckAngleX;
    s16 prevNeckY = mNeckAngleY;
    if (neckTop.y < 0.0f) {
        mNeckAngleX = cM_atan2s(neckFront.y, -neckFront.absXZ());
        mNeckAngleY = cM_atan2s(neckFront.x, neckFront.z) + 0x8000;
    } else {
        mNeckAngleX = cM_atan2s(neckFront.y, neckFront.absXZ());
        mNeckAngleY = cM_atan2s(neckFront.x, neckFront.z);
    }
    if (std::fabsf(neckFront.y) > 0.7f) {
        mNeckAngleY = prevNeckY;
    }

    s16 neckDX = (s16)(mNeckAngleX - prevNeckX) / 2;
    s16 neckDY = (s16)(mNeckAngleY - prevNeckY) / 2;
    if (neckDX > 0x200) {
        neckDX = 0x200;
    } else if (neckDX < -0x200) {
        neckDX = -0x200;
    }
    if (neckDY > 0x800) {
        neckDY = 0x800;
    } else if (neckDY < -0x800) {
        neckDY = -0x800;
    }

    cXyz rel;
    rel.x = mPrevHeadPos.x - headPos.x;
    rel.y = (mPrevHeadPos.y - headPos.y) - 7.5f;
    rel.z = mPrevHeadPos.z - headPos.z;
    rel += windVec * windPow2;
    if (std::fabsf(rel.x) < 0.01f) {
        rel.x = 0.0f;
    }
    if (std::fabsf(rel.z) < 0.01f) {
        rel.z = 0.0f;
    }

    // Hair segment 1: follows the head movement.
    s16 prevHair1Z = mHair1AngleZ;
    s16 prevHair1Y = mHair1AngleY;
    f32 front = rel.z * cosY + rel.x * sinY;
    s16 target = cM_atan2s(-front, -rel.y);
    if (mHair1AngleZ < 0) {
        target = 0;
    } else if (target < 0 && target > -0x7800) {
        target = 0;
    } else if (target > 0x7800 || target <= -0x7800) {
        target = 0x7800;
    }
    cLib_addCalcAngleS2(&mHair1AngleZ, target, 5, 0x400);
    mHair1AngleZ = mHair1AngleZ + neckDX + mHair1VelZ;

    f32 planeDist = std::sqrtf(front * front + rel.y * rel.y);
    target = cM_atan2s(-(rel.x * cosY - rel.z * sinY), planeDist);
    if (target > 0x3800) {
        target = 0x3800;
    } else if (target < -0x3800) {
        target = -0x3800;
    }
    cLib_addCalcAngleS2(&mHair1AngleY, target, 5, 0x400);
    mHair1AngleY = mHair1AngleY + (mHair1VelY - neckDY);

    mHair1VelZ = 0.2f * (s16)(mHair1AngleZ - prevHair1Z);
    mHair1VelY = 0.2f * (s16)(mHair1AngleY - prevHair1Y);

    // Hair segment 2: lags behind segment 1.
    mHair2AngleZ -= (s16)(mHair1AngleZ - prevHair1Z);
    mHair2AngleY -= (s16)(mHair1AngleY - prevHair1Y);
    s16 prevHair2Z = mHair2AngleZ;
    s16 prevHair2Y = mHair2AngleY;
    cLib_addCalcAngleS2(&mHair2AngleZ, 0, 5, 0x400);
    cLib_addCalcAngleS2(&mHair2AngleY, 0, 5, 0x400);
    mHair2AngleZ = mHair2AngleZ + neckDX + mHair2VelZ;
    mHair2AngleY = mHair2AngleY + (mHair2VelY - neckDY);
    mHair2VelZ = 0.2f * (s16)(mHair2AngleZ - prevHair2Z);
    mHair2VelY = 0.2f * (s16)(mHair2AngleY - prevHair2Y);

    // Hair segment 3: lags behind segment 2.
    mHair3AngleZ -= (s16)(mHair2AngleZ - prevHair2Z);
    mHair3AngleY -= (s16)(mHair2AngleY - prevHair2Y);
    s16 prevHair3Z = mHair3AngleZ;
    s16 prevHair3Y = mHair3AngleY;
    cLib_addCalcAngleS2(&mHair3AngleZ, 0, 5, 0x400);
    cLib_addCalcAngleS2(&mHair3AngleY, 0, 5, 0x400);
    mHair3AngleZ = mHair3AngleZ + neckDX + mHair3VelZ;
    mHair3AngleY = mHair3AngleY + (mHair3VelY - neckDY);
    mHair3VelZ = 0.2f * (s16)(mHair3AngleZ - prevHair3Z);
    mHair3VelY = 0.2f * (s16)(mHair3AngleY - prevHair3Y);

    // Idle swing, stronger with wind and head movement.
    f32 headMove = (mPrevHeadPos - headPos).abs();
    f32 swing = (windPow2 + 0.65f * headMove) * 0.25f;
    if (swing > 1.0f) {
        swing = 1.0f;
    }
    int step = (int)(1500.0f + 4096.0f * swing);
    mSwingPhase += step;
    mHair1Swing = 2280.0f * swing * cM_scos(mSwingPhase);
    mHair2Swing = 3908.0f * swing * cM_scos((s16)(int)((f32)mSwingPhase - 3.0f * (f32)(s16)step));
    mHair3Swing = 7568.0f * swing * cM_scos((s16)(int)((f32)mSwingPhase - 6.0f * (f32)(s16)step));

    mPrevHeadPos = headPos;
}

/* 00002D94-00002DEC       .text chk_brkTsubo__11daNpc_Yw1_cFv */
u8 daNpc_Yw1_c::chk_brkTsubo() {
    if (mbNoTsubo) {
        setStt(4);
        speedF = 0.0f;
        mLookBackState = 0;
        mbHeadOnlyFollow = false;
    }
    return mbNoTsubo;
}

/* 00002DEC-00002E28       .text chk_bm1Odoroki__11daNpc_Yw1_cFv */
u8 daNpc_Yw1_c::chk_bm1Odoroki() {
    daNpc_Bm1_c* bm1 = (daNpc_Bm1_c*)searchByID(mBm1Id, NULL);
    if (bm1 != NULL) {
        return bm1->getOdoroki();
    }
    return FALSE;
}

/* 00002E28-00002F90       .text wait_1__11daNpc_Yw1_cFv */
BOOL daNpc_Yw1_c::wait_1() {
    if (chk_brkTsubo()) {
        return TRUE;
    }

    if (mbTalkReq) {
        if (chk_talk()) {
            setStt(2);
            mLookBackState = 1;
            mbHeadOnlyFollow = false;
            m_jnt.setTrn();
        }
        return TRUE;
    }

    if (chk_bm1Odoroki()) {
        mLookBackState = 4;
        mLookActorId = mBm1Id;
        return TRUE;
    }

    mEventState = 2;
    chngTsuboAnm();
    if (chk_areaIN(100.0f + YW1_PRM.mAreaDist, 100.0f, 0x4400, current.pos)) {
        mWaitTimer = cLib_getRndValue(10, 20);
    } else if (cLib_calcTimer(&mWaitTimer) == 0) {
        setStt(3);
        mLookBackState = 0;
        mbHeadOnlyFollow = true;
        return TRUE;
    }
    mLookBackState = 1;
    return TRUE;
}

/* 00002F90-0000309C       .text wait_2__11daNpc_Yw1_cFv */
BOOL daNpc_Yw1_c::wait_2() {
    if (mbTalkReq) {
        if (chk_talk()) {
            setStt(2);
            mLookBackState = 1;
            mbHeadOnlyFollow = false;
            m_jnt.setTrn();
        }
        return TRUE;
    }

    if (chk_bm1Odoroki()) {
        mLookBackState = 4;
        mLookActorId = mBm1Id;
        mbHeadOnlyFollow = false;
        m_jnt.setTrn();
        return TRUE;
    }

    mEventState = 2;
    mbHeadOnlyFollow = true;
    cLib_addCalcAngleS(&current.angle.y, mInitialAngle.y, 4, 0x800, 0x80);
    if (mHasAttention) {
        mWaitTimer = cLib_getRndValue(10, 20);
    }
    if (cLib_calcTimer(&mWaitTimer) != 0) {
        mLookBackState = 1;
    } else {
        mLookBackState = 0;
    }
    return TRUE;
}

/* 0000309C-00003174       .text wait_3__11daNpc_Yw1_cFv */
BOOL daNpc_Yw1_c::wait_3() {
    if (mbTalkReq) {
        if (chk_talk()) {
            setStt(2);
            mLookBackState = 1;
            mbHeadOnlyFollow = false;
            m_jnt.setTrn();
        }
        return TRUE;
    }

    mEventState = 2;
    mbHeadOnlyFollow = true;
    cLib_addCalcAngleS(&current.angle.y, mInitialAngle.y, 4, 0x800, 0x80);
    if (mHasAttention) {
        mWaitTimer = cLib_getRndValue(10, 20);
    }
    if (cLib_calcTimer(&mWaitTimer) != 0) {
        mLookBackState = 1;
    } else {
        mLookBackState = 0;
    }
    return TRUE;
}

/* 00003174-0000347C       .text walk_1__11daNpc_Yw1_cFv */
BOOL daNpc_Yw1_c::walk_1() {
    if (chk_brkTsubo()) {
        return TRUE;
    }

    if (!mbPathEnd) {
        cXyz pos = current.pos;
        if (mPathRun.chkPointPass(pos, mPathRun.getDir() != 0)) {
            mbPathEnd = !mPathRun.nextIdx();
        }
    }

    f32 targetSpeed;
    if (!mbPathEnd && !chk_areaIN(YW1_PRM.mAreaDist, 100.0f, 0x4000, current.pos) && !mbTalkReq &&
        !chk_bm1Odoroki())
    {
        cXyz point = mPathRun.getPoint(mPathRun.getIdx());
        cLib_addCalcAngleS(&current.angle.y, cLib_targetAngleY(&current.pos, &point), YW1_PRM.mWalkTurnScale,
                           YW1_PRM.mWalkTurnStep, 0);
        targetSpeed = YW1_PRM.mWalkSpeed;
    } else {
        targetSpeed = 0.0f;
    }

    cLib_chaseF(&speedF, targetSpeed, YW1_PRM.mWalkAccel);
    f32 rate = speedF * YW1_PRM.mWalkAnmRate;
    if (rate < 0.5f) {
        rate = 0.5f;
    }
    mpMorf->setPlaySpeed(rate);

    if ((int)targetSpeed == 0 && (int)speedF == 0) {
        speedF = 0.0f;
        if (mbTalkReq) {
            if (chk_talk()) {
                setStt(2);
                mLookBackState = 1;
                mbHeadOnlyFollow = false;
                m_jnt.setTrn();
            }
            return TRUE;
        }
        if (mbPathEnd) {
            setStt(5);
            mLookBackState = 0;
            return TRUE;
        }
        setStt(1);
        mLookBackState = 1;
        mbHeadOnlyFollow = false;
        m_jnt.setTrn();
        return TRUE;
    }

    mEventState = 2;
    mLookBackState = 0;
    return TRUE;
}

/* 0000347C-00003594       .text turn_1__11daNpc_Yw1_cFv */
BOOL daNpc_Yw1_c::turn_1() {
    if (chk_brkTsubo()) {
        return TRUE;
    }

    if (mbTalkReq) {
        if (chk_talk()) {
            setStt(2);
        }
        return TRUE;
    }

    mEventState = 2;
    cXyz point = mPathRun.getPoint(mPathRun.getIdx());
    s16 targetY = cLib_targetAngleY(&current.pos, &point);
    cLib_chaseAngleS(&current.angle.y, targetY, YW1_PRM.mWalkTurnStep);
    if (current.angle.y == targetY) {
        setStt(3);
        mLookBackState = 0;
        mPathRun.turnDir();
        mbPathEnd = false;
    }
    return TRUE;
}

/* 00003594-000036F0       .text talk_1__11daNpc_Yw1_cFv */
BOOL daNpc_Yw1_c::talk_1() {
    bool ret = chk_parts_notMov();
    talk(1);
    if (mpCurrMsg == NULL) {
        return ret;
    }

    switch (mpCurrMsg->mStatus) {
    case fopMsgStts_BOX_OPENING_e:
    case fopMsgStts_MSG_TYPING_e:
        break;
    case fopMsgStts_MSG_DESTROYED_e:
        switch (mCurrMsgNo) {
        case 0x899:
        case 0x8AA:
            dComIfGs_onEventBit(dSv_event_flag_c::UNK_0180);
            break;
        case 0x89B:
            dComIfGs_onEventBit(dSv_event_flag_c::UNK_0140);
            break;
        case 0x89D:
            dComIfGs_onEventBit(dSv_event_flag_c::UNK_0120);
            break;
        case 0x89F:
            dComIfGp_setItemRupeeCount(-10);
            mbPaid = true;
            break;
        case 0x8A4:
        case 0x8A5:
        case 0x8A6:
            dComIfGs_onEventBit(0x3A40);
            break;
        }
        mItemNo = 0xFF;
        mbTalkReq = false;
        setStt(mPrevStatus);
        mWaitTimer = cLib_getRndValue(10, 20);
        endEvent();
        break;
    }
    return ret;
}

/* 000036F0-00003848       .text wait_action1__11daNpc_Yw1_cFPv */
BOOL daNpc_Yw1_c::wait_action1(void*) {
    switch (mActionStep) {
    case 0:
        setStt(3);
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
        case 4:
            mbSetEyePos = wait_2();
            break;
        case 3:
            mbSetEyePos = walk_1();
            break;
        case 5:
            mbSetEyePos = turn_1();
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

    if (dComIfGs_isEventBit(dSv_event_flag_c::UNK_0001) && mSubType == 0) {
        int notFound;
        fopAc_ac_c* tsubo = searchByID(mTsuboId, &notFound);
        if (notFound == 0 && tsubo != NULL) {
            fopAcM_delete(tsubo);
        }
        fopAcM_delete(this);
    }
    return TRUE;
}

/* 00003848-00003904       .text wait_action2__11daNpc_Yw1_cFPv */
BOOL daNpc_Yw1_c::wait_action2(void*) {
    switch (mActionStep) {
    case 0:
        setStt(6);
        mActionStep++;
        break;
    case 1:
    case 2:
    case 3:
        mHasAttention = chkAttention();
        switch (mStatus) {
        case 6:
            mbSetEyePos = wait_3();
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

/* 00003904-00003A50       .text demo__11daNpc_Yw1_cFv */
u8 daNpc_Yw1_c::demo() {
    if (demoActorID == 0) {
        if (mbDemo) {
            mbDemo = false;
        }
    } else {
        if (!mbDemo) {
            mbDemo = true;
            mbNoShapeAngle = false;
            m_jnt.setHead_y(0);
            m_jnt.setHead_x(0);
            m_jnt.setBackBone_y(0);
            m_jnt.setBackBone_x(0);
        }

        dDemo_actor_c* demoActor = dComIfGp_demo_getActor(demoActorID);
        J3DAnmTexPattern* btp = mBtpAnm.getBtpAnm();
        if (btp != NULL) {
            mBtpFrame++;
            s16 frameMax = btp->getFrameMax();
            if (mBtpFrame >= frameMax) {
                mBtpFrame = frameMax;
            }
        }

        btp = demoActor->getP_BtpData("Yw");
        if (btp != NULL) {
            mBtpAnm.init(mpHeadModel->getModelData(), btp, TRUE, J3DFrameCtrl::EMode_NONE, 1.0f, 0, -1, true,
                         FALSE);
            mBtpNum = 1;
            mBtpFrame = 0;
        }

        dDemo_setDemoData(this,
                          dDemo_actor_c::ENABLE_TRANS_e | dDemo_actor_c::ENABLE_ROTATE_e |
                              dDemo_actor_c::ENABLE_ANM_e | dDemo_actor_c::ENABLE_ANM_FRAME_e,
                          mpMorf, "Yw");
    }
    return mbDemo;
}

/* 00003A50-00003B4C       .text shadowDraw__11daNpc_Yw1_cFv */
void daNpc_Yw1_c::shadowDraw() {
    int notFound;
    fopAc_ac_c* tsubo = searchByID(mTsuboId, &notFound);
    cXyz pos(current.pos.x, current.pos.y + 150.0f, current.pos.z);
    mShadowId = dComIfGd_setShadow(mShadowId, 1, mpMorf->getModel(), &pos, 800.0f, 40.0f,
                                   current.pos.y, mObjAcch.GetGroundH(), mObjAcch.m_gnd, &tevStr,
                                   0, 1.0f, dDlst_shadowControl_c::getSimpleTex());
    if (mShadowId != 0) {
        if (notFound == 0 && tsubo != NULL && tsubo->model != NULL) {
            dComIfGd_addRealShadow(mShadowId, tsubo->model);
        }
        dComIfGd_addRealShadow(mShadowId, mpHeadModel);
    }
}

/* 00003B4C-00003C84       .text _draw__11daNpc_Yw1_cFv */
BOOL daNpc_Yw1_c::_draw() {
    J3DModel* headModel = mpHeadModel;
    J3DModelData* headModelData = headModel->getModelData();
    J3DModel* model = mpMorf->getModel();

    if (mbHidden || mbNoDraw) {
        return TRUE;
    }

    g_env_light.settingTevStruct(TEV_TYPE_ACTOR, &current.pos, &tevStr);
    g_env_light.setLightTevColorType(model, &tevStr);
    g_env_light.setLightTevColorType(headModel, &tevStr);
    mpMorf->entryDL();
    mBtpAnm.entry(headModelData, mBtpFrame);
    mDoExt_modelEntryDL(headModel);
    mBtpAnm.remove(headModelData);

    shadowDraw();
    dSnap_RegistFig(DSNAP_TYPE_UNK4B, this, 1.0f, 1.0f, 1.0f);
    // YW1_PRM.mbDebugDraw only feeds a stripped debug draw of the eye position.
    return TRUE;
}

/* 00003C84-00003EDC       .text _execute__11daNpc_Yw1_cFv */
BOOL daNpc_Yw1_c::_execute() {
    if (!mbExecuted) {
        mInitialPos = current.pos;
        mInitialAngle = current.angle;
        mbExecuted = true;
    }

    m_jnt.setParam(YW1_PRM.mMaxBackboneX, YW1_PRM.mMaxBackboneY, YW1_PRM.mMinBackboneX,
                   YW1_PRM.mMinBackboneY, YW1_PRM.mMaxHeadX, YW1_PRM.mMaxHeadY, YW1_PRM.mMinHeadX,
                   YW1_PRM.mMinHeadY, YW1_PRM.mMaxTurnStep);

    if (mbHidden && demoActorID == 0) {
        if (!dComIfGs_isEventBit(dSv_event_flag_c::UNK_0001)) {
            return TRUE;
        }
        if (mSubType == 1) {
            // Restore the map icon.
            actor_status = (actor_status & ~0x3F) | 0x28;
        }
        mbHidden = false;
    }

    partner_search();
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
        fopAcM_posMoveF(this, mStts.GetCCMoveP());
        play_animation();
        mObjAcch.CrrPos(*dComIfG_Bgsp());
    }

    eventOrder();
    mAngle = current.angle;
    if (!mbNoShapeAngle) {
        shape_angle = current.angle;
    }
    tevStr.mRoomNo = dComIfG_Bgsp()->GetRoomId(mObjAcch.m_gnd);
    tevStr.mEnvrIdxOverride = dComIfG_Bgsp()->GetPolyColor(mObjAcch.m_gnd);
    setMtx(false);
    setCollision(30.0f, 150.0f);
    return TRUE;
}

/* 00003EDC-00003F38       .text _delete__11daNpc_Yw1_cFv */
BOOL daNpc_Yw1_c::_delete() {
    dComIfG_resDelete(&mPhs, "Yw");
    if (heap != NULL && mpMorf != NULL) {
        mpMorf->stopZelAnime();
    }
    return TRUE;
}

/* 00003F38-0000417C       .text _create__11daNpc_Yw1_cFv */
cPhs_State daNpc_Yw1_c::_create() {
    static u32 a_siz_tbl[] = {
        0,
    };

    fopAcM_ct(this, daNpc_Yw1_c);

    cPhs_State state = dComIfG_resLoad(&mPhs, "Yw");
    if (state != cPhs_COMPLEATE_e) {
        return state;
    }

    if (!decideType(fopAcM_GetParam(this) & 0xFF)) {
        return cPhs_ERROR_e;
    }

    if (!fopAcM_entrySolidHeap(this, CheckCreateHeap, a_siz_tbl[mType])) {
        return cPhs_ERROR_e;
    }

    fopAcM_SetMtx(this, mpMorf->getModel()->getBaseTRMtx());
    fopAcM_setCullSizeBox(this, -40.0f, -20.0f, -40.0f, 40.0f, 210.0f, 40.0f);

    if (!createInit()) {
        return cPhs_ERROR_e;
    }
    return state;
}

/* 00004448-0000469C       .text bodyCreateHeap__11daNpc_Yw1_cFv */
BOOL daNpc_Yw1_c::bodyCreateHeap() {
    J3DModelData* a_mdl_dat = (J3DModelData*)dComIfG_getObjectIDRes("Yw", dRes_ID_YW_BDL_YW_e);
    JUT_ASSERT(0x96F, a_mdl_dat != NULL);

    mpMorf = JKR_NEW mDoExt_McaMorf(a_mdl_dat, NULL, NULL, NULL, J3DFrameCtrl::EMode_NULL, 1.0f, 0, -1, 1, NULL,
                                0x80000, 0x11020022);
    if (mpMorf == NULL) {
        return FALSE;
    }
    if (mpMorf->getModel() == NULL) {
        mpMorf = NULL;
        return FALSE;
    }

    m_hed_jnt_num = a_mdl_dat->getJointName()->getIndex("head");
    JUT_ASSERT(0x97D, m_hed_jnt_num >= 0);
    m_bbone_jnt_num = a_mdl_dat->getJointName()->getIndex("backbone");
    JUT_ASSERT(0x97F, m_bbone_jnt_num >= 0);

    mpMorf->getModel()->getModelData()->getJointNodePointer(m_hed_jnt_num)->setCallBack(nodeCB_Head);
    mpMorf->getModel()->getModelData()->getJointNodePointer(m_bbone_jnt_num)->setCallBack(nodeCB_BackBone);
    mpMorf->getModel()->setUserArea((uintptr_t)this);
    return TRUE;
}

/* 0000469C-00004930       .text headCreateHeap__11daNpc_Yw1_cFv */
BOOL daNpc_Yw1_c::headCreateHeap() {
    static const int a_hed_bdl_resID_tbl[] = {
        dRes_ID_YW_BDL_YWHEAD01_e,
    };
    static const s8 a_tex_pttrn_num_tbl[] = {
        0,
    };

    J3DModelData* a_mdl_dat = (J3DModelData*)dComIfG_getObjectIDRes("Yw", a_hed_bdl_resID_tbl[mType]);
    JUT_ASSERT(0x99C, a_mdl_dat != NULL);

    mpHeadModel = mDoExt_J3DModel__create(a_mdl_dat, 0x80000, 0x15020022);
    if (mpHeadModel == NULL) {
        return FALSE;
    }

    if (!init_texPttrnAnm(a_tex_pttrn_num_tbl[mType], false)) {
        return FALSE;
    }

    m_hair1 = a_mdl_dat->getJointName()->getIndex("hair1");
    JUT_ASSERT(0x9AD, m_hair1 >= 0);
    m_hair2 = a_mdl_dat->getJointName()->getIndex("hair2");
    JUT_ASSERT(0x9AF, m_hair2 >= 0);
    m_hair3 = a_mdl_dat->getJointName()->getIndex("hair3");
    JUT_ASSERT(0x9B1, m_hair3 >= 0);

    mpHeadModel->getModelData()->getJointNodePointer(m_hair1)->setCallBack(nodeCB_Hair);
    mpHeadModel->getModelData()->getJointNodePointer(m_hair2)->setCallBack(nodeCB_Hair);
    mpHeadModel->getModelData()->getJointNodePointer(m_hair3)->setCallBack(nodeCB_Hair);
    mpHeadModel->setUserArea((uintptr_t)this);
    return TRUE;
}

/* 00004930-000049D0       .text CreateHeap__11daNpc_Yw1_cFv */
BOOL daNpc_Yw1_c::CreateHeap() {
    if (!bodyCreateHeap()) {
        return FALSE;
    }
    if (!headCreateHeap()) {
        mpMorf = NULL;
        return FALSE;
    }

    mAcchCir.SetWall(30.0f, 30.0f);
    mObjAcch.Set(fopAcM_GetPosition_p(this), fopAcM_GetOldPosition_p(this), this, 1, &mAcchCir,
                 fopAcM_GetSpeed_p(this));
    return TRUE;
}

/* 000049D0-000049F0       .text daNpc_Yw1_Create__FP10fopAc_ac_c */
static cPhs_State daNpc_Yw1_Create(fopAc_ac_c* i_this) {
    return ((daNpc_Yw1_c*)i_this)->_create();
}

/* 000049F0-00004A10       .text daNpc_Yw1_Delete__FP11daNpc_Yw1_c */
static BOOL daNpc_Yw1_Delete(daNpc_Yw1_c* i_this) {
    return ((daNpc_Yw1_c*)i_this)->_delete();
}

/* 00004A10-00004A30       .text daNpc_Yw1_Execute__FP11daNpc_Yw1_c */
static BOOL daNpc_Yw1_Execute(daNpc_Yw1_c* i_this) {
    return ((daNpc_Yw1_c*)i_this)->_execute();
}

/* 00004A30-00004A50       .text daNpc_Yw1_Draw__FP11daNpc_Yw1_c */
static BOOL daNpc_Yw1_Draw(daNpc_Yw1_c* i_this) {
    return ((daNpc_Yw1_c*)i_this)->_draw();
}

/* 00004A50-00004A58       .text daNpc_Yw1_IsDelete__FP11daNpc_Yw1_c */
static BOOL daNpc_Yw1_IsDelete(daNpc_Yw1_c*) {
    return TRUE;
}

static actor_method_class l_daNpc_Yw1_Method = {
    (process_method_func)daNpc_Yw1_Create,
    (process_method_func)daNpc_Yw1_Delete,
    (process_method_func)daNpc_Yw1_Execute,
    (process_method_func)daNpc_Yw1_IsDelete,
    (process_method_func)daNpc_Yw1_Draw,
};

actor_process_profile_definition g_profile_NPC_YW1 = {
    /* Layer ID     */ fpcLy_CURRENT_e,
    /* List ID      */ 0x0007,
    /* List Prio    */ fpcPi_CURRENT_e,
    /* Proc Name    */ fpcNm_NPC_YW1_e,
    /* Proc SubMtd  */ &g_fpcLf_Method.base,
    /* Size         */ sizeof(daNpc_Yw1_c),
    /* Size Other   */ 0,
    /* Parameters   */ 0,
    /* Leaf SubMtd  */ &g_fopAc_Method.base,
    /* Draw Prio    */ fpcDwPi_NPC_YW1_e,
    /* Actor SubMtd */ &l_daNpc_Yw1_Method,
    /* Status       */ 0x08 | fopAcStts_SHOWMAP_e | fopAcStts_NOCULLEXEC_e | fopAcStts_CULL_e | fopAcStts_UNK40000_e,
    /* Group        */ fopAc_ACTOR_e,
    /* Cull Type    */ fopAc_CULLBOX_CUSTOM_e,
};
