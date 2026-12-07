/**
 * d_a_npc_gp1.cpp
 * NPC - Maggie's Father (rich)
 */

#include "d/dolzel_rel.h" // IWYU pragma: keep
#include "d/actor/d_a_npc_gp1.h"
#include "d/actor/d_a_player.h"
#include "d/d_snap.h"
#include "d/d_path.h"
#include "m_Do/m_Do_ext.h"
#include "SSystem/SComponent/c_counter.h"
#include "JSystem/JUtility/JUTAssert.h"
#include "res/Object/Gp.h"

/* 000000EC-00000150       .text __ct__15daNpc_Gp1_HIO_cFv */
daNpc_Gp1_HIO_c::daNpc_Gp1_HIO_c() {
    static hio_prm_c a_prm_tbl = {
        /* mMaxHeadX        */ 0x2000,
        /* mMaxHeadY        */ 0x2A00,
        /* mMinHeadX        */ -0x0DAC,
        /* mMinHeadY        */ -0x2A00,
        /* mMaxBackboneX    */ 0x0000,
        /* mMaxBackboneY    */ 0x1C00,
        /* mMinBackboneX    */ 0x0000,
        /* mMinBackboneY    */ -0x1C00,
        /* mMaxTurnStep     */ 0x0400,
        /* mCalcAngleTarget */ 0x0400,
        /* mAttPosOffsetY   */ 233.0f,
        /* m18              */ 0,
        /* mTalkDist        */ 300.0f,
        /* mTurnScale       */ 6,
        /* mTurnMaxStep     */ 0x0400,
        /* mAnmSpeedRate    */ 0.4f,
        /* mMaxSpeed        */ 3.0f,
        /* mSpeedStep       */ 0.2f,
        /* mPassRadius      */ 20.0f,
    };
    memcpy(&mPrmTbl, &a_prm_tbl, sizeof(hio_prm_c));
    mNo = -1;
    field_0x8 = -1;
}

static daNpc_Gp1_HIO_c l_HIO;
static fopAc_ac_c* l_check_inf[20];
static int l_check_wrk;

/* 00000198-00000210       .text searchActor_Bm__FPvPv */
static void* searchActor_Bm(void* i_actor, void*) {
    if (l_check_wrk < (int)ARRAY_SIZE(l_check_inf) && fopAcM_IsActor(i_actor) && fopAcM_GetName(i_actor) == fpcNm_NPC_BM4_e) {
        l_check_inf[l_check_wrk] = (fopAc_ac_c*)i_actor;
        l_check_wrk++;
    }
    return NULL;
}

/* 00000210-0000025C       .text nodeCallBack_Gp1__FP7J3DNodei */
static BOOL nodeCallBack_Gp1(J3DNode* i_node, int i_calcTiming) {
    if (i_calcTiming == 0) {
        J3DModel* model = j3dSys.getModel();
        daNpc_Gp1_c* i_this = (daNpc_Gp1_c*)model->getUserArea();
        if (i_this != NULL) {
            i_this->nodeGp1Control(i_node, model);
        }
    }
    return TRUE;
}

/* 0000025C-000003AC       .text nodeGp1Control__11daNpc_Gp1_cFP7J3DNodeP8J3DModel */
void daNpc_Gp1_c::nodeGp1Control(J3DNode* i_node, J3DModel* i_model) {
    static cXyz a_eye_pos_off(24.0f, -24.0f, 0.0f);
    s32 jntNo = ((J3DJoint*)i_node)->getJntNo();
    mDoMtx_stack_c::copy(i_model->getAnmMtx(jntNo));
    if (jntNo == m_hed_jnt_num) {
        mDoMtx_stack_c::YrotM(-m_jnt.getHead_y());
        mDoMtx_stack_c::ZrotM(-m_jnt.getHead_x());
        mDoMtx_stack_c::multVec(&a_eye_pos_off, &mTransformedEyePos);
    }
    if (jntNo == m_bbone_jnt_num) {
        mDoMtx_stack_c::XrotM(m_jnt.getBackbone_y());
        mDoMtx_stack_c::ZrotM(m_jnt.getBackbone_x());
    }
    cMtx_copy(mDoMtx_stack_c::get(), j3dSys.mCurrentMtx);
    i_model->setAnmMtx(jntNo, mDoMtx_stack_c::get());
}

static char* l_evn_tbl[] = {
    "Kaere_Kaere",
    "Gp1_Get_Itm",
    "Giv_Rupee",
};

/* 000003E8-00000468       .text init_GP1_0__11daNpc_Gp1_cFv */
bool daNpc_Gp1_c::init_GP1_0() {
    if (dComIfGs_isEventBit(dSv_event_flag_c::UNK_2D01)) {
        set_action(&daNpc_Gp1_c::wait_action1, NULL);
        return true;
    }
    return false;
}

/* 00000468-00000638       .text createInit__11daNpc_Gp1_cFv */
bool daNpc_Gp1_c::createInit() {
    for (int i = 0; i < (int)ARRAY_SIZE(l_evn_tbl); i++) {
        mEventIdTable[i] = dComIfGp_evmng_getEventIdx(l_evn_tbl[i]);
    }
    attention_info.flags = fopAc_Attn_LOCKON_TALK_e | fopAc_Attn_ACTION_SPEAK_e;
    attention_info.distances[fopAc_Attn_TYPE_TALK_e] = 0xAB;
    attention_info.distances[fopAc_Attn_TYPE_SPEAK_e] = 0xAB;
    gravity = -4.5f;
    mLookPos = current.pos;

    int weight = 0xFF;
    u8 pathIdx = (fopAcM_GetParam(this) >> 16) & 0xFF;
    if (pathIdx != 0xFF) {
        mPathRun.setInf(pathIdx, fopAcM_GetRoomNo(this), 1);
        if (mPathRun.isPath()) {
            fopAcM_OffStatus(this, fopAcStts_NOCULLEXEC_e);
            weight = 0xD9;
        } else {
            return false;
        }
    }

    mEventCut.setActorInfo2("Gp1", this);
    mAnmNum = 8;

    bool init_success;
    switch (mSpecificType) {
    case 0:
        init_success = init_GP1_0();
        break;
    default:
        init_success = false;
        break;
    }
    if (!init_success) {
        return false;
    }
    m78A = current.angle;
    shape_angle = m78A;

    mStts.Init(weight, 0xFF, this);
    mCyl.SetStts(&mStts);
    mCyl.Set(dNpc_cyl_src);
    mpMorf->setMorf(0.0f);
    setMtx(true);
    return true;
}

/* 00000638-00000758       .text setMtx__11daNpc_Gp1_cFb */
void daNpc_Gp1_c::setMtx(bool i_setEyePos) {
    if (!mbInDemo) {
        plyTexPttrnAnm();
        mbMorfAnimStopped = mpMorf->play(&eyePos, 0, 0);
        if (mpMorf->getFrame() < mPrevMorfFrame) {
            mbMorfAnimStopped = true;
        }
        mPrevMorfFrame = mpMorf->getFrame();
        ctrl_WAITanm();
        mObjAcch.CrrPos(*dComIfG_Bgsp());
    }
    tevStr.mRoomNo = dComIfG_Bgsp()->GetRoomId(mObjAcch.m_gnd);
    tevStr.mEnvrIdxOverride = dComIfG_Bgsp()->GetPolyColor(mObjAcch.m_gnd);

    mDoMtx_stack_c::transS(current.pos);
    mDoMtx_stack_c::YrotM(m78A.y);
    mpMorf->getModel()->setBaseTRMtx(mDoMtx_stack_c::get());
    mpMorf->calc();
    setAttention(i_setEyePos);
}

/* 00000758-0000076C       .text anmNum_toResID__11daNpc_Gp1_cFi */
int daNpc_Gp1_c::anmNum_toResID(int i_anmNum) {
    static const int a_bck_resID_tbl[] = {
        dRes_ID_GP_BCK_WAIT01_e,
        dRes_ID_GP_BCK_WAIT01_e,
        dRes_ID_GP_BCK_TALK02_e,
        dRes_ID_GP_BCK_TALK03_e,
        dRes_ID_GP_BCK_HAIR_e,
        dRes_ID_GP_BCK_GRIN_e,
        dRes_ID_GP_BCK_GIVE_e,
        dRes_ID_GP_BCK_WALK_e,
    };
    return a_bck_resID_tbl[i_anmNum];
}

/* 0000076C-00000780       .text btpNum_toResID__11daNpc_Gp1_cFi */
int daNpc_Gp1_c::btpNum_toResID(int i_btpNum) {
    static const int a_btp_resID_tbl[] = {
        dRes_ID_GP_BTP_MABA01_e,
    };
    return a_btp_resID_tbl[i_btpNum];
}

/* 00000780-00000890       .text setBtp__11daNpc_Gp1_cFbi */
bool daNpc_Gp1_c::setBtp(bool i_modify, int i_btpNum) {
    J3DModelData* modelData = mpMorf->getModel()->getModelData();
    m_hed_tex_pttrn = (J3DAnmTexPattern*)dComIfG_getObjectIDRes("Gp", btpNum_toResID(i_btpNum));
    JUT_ASSERT(435, m_hed_tex_pttrn != NULL);

    bool ret = mBtpAnm.init(modelData, m_hed_tex_pttrn, TRUE, J3DFrameCtrl::EMode_LOOP, 1.0f, 0, -1, i_modify, FALSE) == 1;
    if (ret) {
        mBtpFrame = 0;
        mBlinkTimer = 0;
    }
    return ret;
}

/* 00000890-000008B8       .text iniTexPttrnAnm__11daNpc_Gp1_cFb */
bool daNpc_Gp1_c::iniTexPttrnAnm(bool i_modify) {
    return setBtp(i_modify, mBtpNum);
}

/* 000008B8-00000964       .text plyTexPttrnAnm__11daNpc_Gp1_cFv */
void daNpc_Gp1_c::plyTexPttrnAnm() {
    if (mBtpNum != 0 || !cLib_calcTimer(&mBlinkTimer)) {
        mBtpFrame++;
        if (mBtpFrame >= m_hed_tex_pttrn->getFrameMax()) {
            if (mBtpNum != 0) {
                mBtpFrame = m_hed_tex_pttrn->getFrameMax();
            } else {
                mBlinkTimer = cM_rndF(60.0f) + 30.0f;
                mBtpFrame = 0;
            }
        }
    }
}

/* 00000964-000009A0       .text setAnm_tex__11daNpc_Gp1_cFSc */
void daNpc_Gp1_c::setAnm_tex(s8 i_btpNum) {
    if (mBtpNum != i_btpNum) {
        mBtpNum = i_btpNum;
        iniTexPttrnAnm(true);
    }
}

/* 000009A0-00000A78       .text setAnm_anm__11daNpc_Gp1_cFPQ211daNpc_Gp1_c9anm_prm_c */
BOOL daNpc_Gp1_c::setAnm_anm(daNpc_Gp1_c::anm_prm_c* i_anmPrmP) {
    if (mAnmNum == i_anmPrmP->mAnmNum) {
        return TRUE;
    }
    mAnmNum = i_anmPrmP->mAnmNum;
    dNpc_setAnmIDRes(mpMorf, i_anmPrmP->mLoopMode, i_anmPrmP->mMorf, i_anmPrmP->mSpeed, anmNum_toResID(mAnmNum), -1, "Gp");
    if (mAnmNum == 0) {
        mHairTimer = cM_rndF(120.0f) + 180.0f;
    }
    mPrevMorfFrame = 0.0f;
    mAnmLoopCount = 0;
    mbMorfAnimStopped = 0;
    return TRUE;
}

/* 00000A78-00000AE4       .text setAnm_NUM__11daNpc_Gp1_cFii */
void daNpc_Gp1_c::setAnm_NUM(int i_anmIdx, int i_setTex) {
    static anm_prm_c a_anm_prm_tbl[9] = {
        {0, 0, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {1, 0, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {2, 0, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {3, 0, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {4, 0, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_NONE},
        {5, 0, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {6, 0, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_NONE},
        {0, 0, 0, 0.0f, 0.0f, J3DFrameCtrl::EMode_NONE},
        {0, 0, 0, 0.0f, 0.0f, J3DFrameCtrl::EMode_NONE},
    };
    if (i_setTex != 0) {
        setAnm_tex(a_anm_prm_tbl[i_anmIdx].mBtpNum);
    }
    setAnm_anm(&a_anm_prm_tbl[i_anmIdx]);
}

/* 00000AE4-00000B64       .text setAnm__11daNpc_Gp1_cFv */
bool daNpc_Gp1_c::setAnm() {
    static anm_prm_c a_anm_prm_tbl[6] = {
        {-1, -1, 0, 0.0f, 0.0f, -1},
        {0, 0, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {-1, -1, 0, 0.0f, 0.0f, -1},
        {0, 0, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {7, 0, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {4, 0, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_NONE},
    };
    if (a_anm_prm_tbl[mStatus].mBtpNum >= 0) {
        setAnm_tex(a_anm_prm_tbl[mStatus].mBtpNum);
    }
    if (a_anm_prm_tbl[mStatus].mAnmNum >= 0) {
        setAnm_anm(&a_anm_prm_tbl[mStatus]);
    }
    return true;
}

/* 00000B64-00000B68       .text chg_anmTag__11daNpc_Gp1_cFv */
void daNpc_Gp1_c::chg_anmTag() {}

/* 00000B68-00000B6C       .text control_anmTag__11daNpc_Gp1_cFv */
void daNpc_Gp1_c::control_anmTag() {}

/* 00000B6C-00000BB0       .text chg_anmAtr__11daNpc_Gp1_cFUc */
void daNpc_Gp1_c::chg_anmAtr(u8 i_anmAtr) {
    if (i_anmAtr >= 7 || i_anmAtr == m80F) {
        return;
    }
    m80F = i_anmAtr;
    setAnm_ATR(1);
}

/* 00000BB0-00000D00       .text control_anmAtr__11daNpc_Gp1_cFv */
void daNpc_Gp1_c::control_anmAtr() {
    switch (m80F) {
    case 1:
        if (mbMorfAnimStopped) {
            m80F = 0;
            setAnm_NUM(0, 1);
        }
        break;
    case 5:
        if (!mbMorfAnimStopped) {
            if (mpMorf->checkFrame(80.0f)) {
                create_rupee();
                mDoAud_seStart(JA_SE_OBJ_LUPY_OUT, NULL, 0, dComIfGp_getReverb(fopAcM_GetRoomNo(this)));
                mRupeeNum = 0;
            }
        } else {
            m80F = 0;
            setAnm_NUM(0, 1);
        }
        break;
    case 6:
        if (mbMorfAnimStopped) {
            mAnmLoopCount++;
            if (mAnmLoopCount >= 2) {
                m80F = 0;
                setAnm_NUM(0, 1);
            }
        }
        break;
    default:
        break;
    }
}

/* 00000D00-00000D68       .text setAnm_ATR__11daNpc_Gp1_cFi */
void daNpc_Gp1_c::setAnm_ATR(int i_setTex) {
    static anm_prm_c a_anm_prm_tbl[7] = {
        {0, 0, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {5, 0, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {2, 0, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {3, 0, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {5, 0, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {6, 0, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_NONE},
        {2, 0, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
    };
    if (i_setTex != 0) {
        setAnm_tex(a_anm_prm_tbl[m80F].mBtpNum);
    }
    setAnm_anm(&a_anm_prm_tbl[m80F]);
}

/* 00000D68-00000E2C       .text anmAtr__11daNpc_Gp1_cFUs */
void daNpc_Gp1_c::anmAtr(u16 i_msgStatus) {
    switch (i_msgStatus) {
    case fopMsgStts_MSG_TYPING_e: {
        if (m81A == 0) {
            m80F = 0xFF;
            chg_anmAtr(dComIfGp_getMesgAnimeAttrInfo());
            m81A++;
        }
        u8 tagInfo = dComIfGp_getMesgAnimeTagInfo();
        dComIfGp_clearMesgAnimeTagInfo();
        if (tagInfo != 0xFF && mMesgAnimeTagInfo != tagInfo) {
            mMesgAnimeTagInfo = tagInfo;
            chg_anmTag();
        }
        break;
    }
    case 0xE:
        m81A = 0;
        break;
    default:
        break;
    }
    control_anmTag();
    control_anmAtr();
}

/* 00000E2C-00000EC4       .text eventOrder__11daNpc_Gp1_cFv */
void daNpc_Gp1_c::eventOrder() {
    if (m813 == 1 || m813 == 2) {
        eventInfo.onCondition(dEvtCnd_CANTALK_e);
        eventInfo.onCondition(dEvtCnd_CANTALKITEM_e);
        if (m813 == 1) {
            fopAcM_orderSpeakEvent(this);
        }
    } else if (m813 >= 3) {
        mEventIdx = m813 - 3;
        fopAcM_orderOtherEventId(this, mEventIdTable[mEventIdx]);
    }
}

/* 00000EC4-00000F5C       .text checkOrder__11daNpc_Gp1_cFv */
void daNpc_Gp1_c::checkOrder() {
    if (eventInfo.checkCommandDemoAccrpt()) {
        if (dComIfGp_evmng_startCheck(mEventIdTable[mEventIdx])) {
            m813 = 0;
        }
    } else if (eventInfo.checkCommandTalk()) {
        if (m813 == 1 || m813 == 2) {
            m813 = 0;
            m809 = true;
        }
    }
}

/* 00000F5C-00001008       .text chk_talk__11daNpc_Gp1_cFv */
bool daNpc_Gp1_c::chk_talk() {
    bool ret = true;
    mItemNo = 0xFF;
    if (dComIfGp_event_chkTalkXY()) {
        if (dComIfGp_evmng_ChkPresentEnd()) {
            mItemNo = dComIfGp_event_getPreItemNo();
        } else {
            ret = false;
        }
        mItemNo = dComIfGp_event_getPreItemNo();
    }
    return ret;
}

/* 00001008-00001048       .text chk_partsNotMove__11daNpc_Gp1_cFv */
bool daNpc_Gp1_c::chk_partsNotMove() {
    return mJointHeadY == m_jnt.getHead_y() &&
           mJointBackboneY == m_jnt.getBackbone_y() &&
           mActorAngleY == current.angle.y;
}

/* 00001048-00001168       .text chk_forceTlkArea__11daNpc_Gp1_cFv */
bool daNpc_Gp1_c::chk_forceTlkArea() {
    fopAc_ac_c* player = dComIfGp_getPlayer(0);
    f32 dist = (player->current.pos - current.pos).absXZ();
    f32 dy = player->current.pos.y - current.pos.y;
    bool ret = false;
    if (-1.0f < dy && dy <= 100.0f && dist < l_HIO.mPrmTbl.mTalkDist) {
        ret = true;
    }
    return ret;
}

/* 00001168-00001308       .text lookBack__11daNpc_Gp1_cFv */
void daNpc_Gp1_c::lookBack() {
    cXyz dstPos;
    cXyz* dstPos_p;
    cXyz srcPos;
    s16 desiredYRot;

    mJointHeadY = m_jnt.getHead_y();
    mJointBackboneY = m_jnt.getBackbone_y();
    mActorAngleY = current.angle.y;
    srcPos = current.pos;
    srcPos.y = eyePos.y;
    dstPos.set(0.0f, 0.0f, 0.0f);
    dstPos_p = NULL;
    desiredYRot = current.angle.y;
    bool headOnlyFollow = mHeadOnlyFollow;

    switch (mLookBackState) {
    case 1:
        dstPos = dNpc_playerEyePos(-20.0f);
        dstPos_p = &dstPos;
        srcPos = current.pos;
        srcPos.y = eyePos.y;
        break;
    case 2:
        dstPos = mLookPos;
        dstPos_p = &dstPos;
        break;
    case 3:
        desiredYRot = mTargetYRot;
        break;
    }

    cLib_addCalcAngleS2(&mLookAtMaxVel, l_HIO.mPrmTbl.mCalcAngleTarget, 4, 0x800);
    if (!m_jnt.trnChk()) {
        mLookAtMaxVel = 0;
    }
    m_jnt.lookAtTarget(&current.angle.y, dstPos_p, srcPos, desiredYRot, mLookAtMaxVel, headOnlyFollow);
}

/* 00001308-00001504       .text next_msgStatus__11daNpc_Gp1_cFPUl */
u16 daNpc_Gp1_c::next_msgStatus(u32* pMsgNo) {
    u16 ret = fopMsgStts_MSG_CONTINUES_e;
    u8 necklaceNum = dComIfGs_getBeastNum(dBeastIdx_SKULL_NECKLACE_e);
    switch (*pMsgNo) {
    case 0x1E15:
        *pMsgNo = 0x1E16;
        break;
    case 0x1E16:
        *pMsgNo = 0x1E17;
        break;
    case 0x1E17:
        *pMsgNo = 0x1E18;
        break;
    case 0x1E19:
        *pMsgNo = 0x1E1A;
        break;
    case 0x1E1A:
        *pMsgNo = 0x1E1B;
        break;
    case 0x1E1B:
        *pMsgNo = 0x1E1C;
        break;
    case 0x1E20:
        *pMsgNo = 0x1E21;
        break;
    case 0x1E21:
        if (necklaceNum >= 20) {
            *pMsgNo = 0x1E22;
        } else {
            *pMsgNo = 0x1E30;
        }
        break;
    case 0x1E22:
    case 0x1E28:
        *pMsgNo = 0x1E24;
        mbTakeNecklace = true;
        mNecklaceNum = 20;
        break;
    case 0x1E24:
        *pMsgNo = 0x1E25;
        break;
    case 0x1E26:
        *pMsgNo = 0x1E27;
        break;
    case 0x1E29:
        *pMsgNo = 0x1E2A;
        mNecklaceNum = necklaceNum;
        mbTakeNecklace = true;
        break;
    case 0x1E2A:
        if (mNecklaceNum >= 16) {
            *pMsgNo = 0x1E2D;
            mRupeeNum = 3;
        } else if (mNecklaceNum >= 6) {
            *pMsgNo = 0x1E2C;
            mRupeeNum = 2;
        } else {
            *pMsgNo = 0x1E2B;
            mRupeeNum = 1;
        }
        break;
    case 0x1E30:
        *pMsgNo = 0x1E23;
        break;
    case 0x1EE6:
        *pMsgNo = 0x1EE7;
        break;
    default:
        ret = fopMsgStts_MSG_ENDS_e;
        break;
    }
    return ret;
}

/* 00001504-0000166C       .text getMsg_GP1_0__11daNpc_Gp1_cFv */
u32 daNpc_Gp1_c::getMsg_GP1_0() {
    if (mItemNo == dItemNo_SKULL_NECKLACE_e) {
        if (dComIfGs_isEventBit(dSv_event_flag_c::UNK_1420)) {
            return 0x1E29;
        }
        if (dComIfGs_isEventBit(dSv_event_flag_c::UNK_1804)) {
            return dComIfGs_getBeastNum(dBeastIdx_SKULL_NECKLACE_e) < 20 ? 0x1E30 : 0x1E28;
        }
        return 0x1E20;
    }
    if (mItemNo != 0xFF) {
        return 0x1E2F;
    }
    if (m7FA) {
        m7FA = 0;
        return 0x1E26;
    }
    if (!dComIfGs_isEventBit(dSv_event_flag_c::UNK_1501)) {
        return 0x1E15;
    }
    if (dComIfGs_isEventBit(dSv_event_flag_c::UNK_1808)) {
        if (dComIfGs_checkReserveItem(dItemNo_MOBLINS_LETTER_e)) {
            return 0x1E1D;
        }
        return 0x1E1F - (dComIfGs_getEventReg(dSv_event_flag_c::UNK_C5FF) >= 10 ? 1 : 0);
    }
    return dComIfGs_isEventBit(dSv_event_flag_c::UNK_1920) ? 0x1E1B : 0x1E19;
}

/* 0000166C-000016A8       .text getMsg__11daNpc_Gp1_cFv */
u32 daNpc_Gp1_c::getMsg() {
    u32 ret = 0;
    switch (mSpecificType) {
    case 0:
        ret = getMsg_GP1_0();
        break;
    }
    return ret;
}

/* 000016A8-00001728       .text chkAttention__11daNpc_Gp1_cFv */
bool daNpc_Gp1_c::chkAttention() {
    dAttention_c& attention = dComIfGp_getAttention();
    if (attention.LockonTruth()) {
        return this == attention.LockonTarget(0);
    }
    return this == attention.ActionTarget(0);
}

/* 00001728-00001790       .text setAttention__11daNpc_Gp1_cFb */
void daNpc_Gp1_c::setAttention(bool i_setEyePos) {
    attention_info.position.set(current.pos.x, current.pos.y + l_HIO.mPrmTbl.mAttPosOffsetY, current.pos.z);
    if (!mbSetEyePos && !i_setEyePos) {
        return;
    }
    eyePos.set(mTransformedEyePos.x, mTransformedEyePos.y, mTransformedEyePos.z);
    eyePos.y += mEyeOffset;
}

/* 00001790-000017C4       .text searchByID__11daNpc_Gp1_cFUi */
fopAc_ac_c* daNpc_Gp1_c::searchByID(fpc_ProcID i_procID) {
    fopAc_ac_c* actor = NULL;
    fopAcM_SearchByID(i_procID, &actor);
    return actor;
}

/* 000017C4-00001874       .text partner_srch_sub__11daNpc_Gp1_cFPFPvPv_Pv */
bool daNpc_Gp1_c::partner_srch_sub(fpcLyIt_JudgeFunc i_searchFunc) {
    bool ret = false;
    mPartnerProcID = fpcM_ERROR_PROCESS_ID_e;
    l_check_wrk = 0;
    for (int i = 0; i < (int)ARRAY_SIZE(l_check_inf); i++) {
        l_check_inf[i] = NULL;
    }
    fpcM_Search(i_searchFunc, this);
    if (l_check_wrk != 0) {
        mPartnerProcID = fopAcM_GetID(l_check_inf[0]);
        ret = true;
    }
    return ret;
}

/* 00001874-00001918       .text partner_srch__11daNpc_Gp1_cFv */
void daNpc_Gp1_c::partner_srch() {
    if (m819 != 1) {
        return;
    }
    bool found;
    switch (mStatus) {
    case 3: {
        found = partner_srch_sub(searchActor_Bm);
        if (found) {
            fopAc_ac_c* partner = searchByID(mPartnerProcID);
            if (partner != NULL) {
                current.angle.y = cLib_targetAngleY(&current.pos, &partner->current.pos);
            }
        }
        break;
    }
    default:
        found = true;
        break;
    }
    if (found) {
        m819++;
    }
}

/* 00001918-000019AC       .text ctrl_WAITanm__11daNpc_Gp1_cFv */
void daNpc_Gp1_c::ctrl_WAITanm() {
    switch (mAnmNum) {
    case 0:
        if (!cLib_calcTimer(&mHairTimer)) {
            setAnm_NUM(4, 1);
        }
        break;
    case 4:
        if (mbMorfAnimStopped) {
            setAnm_NUM(0, 1);
            mpMorf->setMorf(0.0f);
        }
        break;
    }
}

/* 000019AC-00001B1C       .text gp_movPass__11daNpc_Gp1_cFv */
int daNpc_Gp1_c::gp_movPass() {
    int ret = 0;
    if (mPathRun.isPath() && dPath_ChkClose(mPathRun.getPath())) {
        if (mPathRun.chkPointPass(current.pos, mPathRun.getDir() != 0)) {
            mPathRun.nextIdxAuto();
            ret = 1;
        }
        return ret;
    }

    f32 dist = (mPathPoint - current.pos).absXZ();
    if (dist <= mPassRadius) {
        ret = 1;
        if (mPathRun.isPath() && !mPathRun.nextIdxAuto()) {
            ret = 2;
        }
    }
    return ret;
}

/* 00001B1C-00001B80       .text gp_clcMovSpd__11daNpc_Gp1_cFv */
void daNpc_Gp1_c::gp_clcMovSpd() {
    cLib_addCalcAngleS(&current.angle.y, cLib_targetAngleY(&current.pos, &mPathPoint),
                       l_HIO.mPrmTbl.mTurnScale, l_HIO.mPrmTbl.mTurnMaxStep, 0);
    cLib_chaseF(&speedF, mMaxSpeed, mSpeedStep);
}

/* 00001B80-00001C40       .text gp_nMove__11daNpc_Gp1_cFv */
void daNpc_Gp1_c::gp_nMove() {
    if (mbPathPassed) {
        m7FE = true;
        return;
    }
    switch (mbWalk) {
    case 1: {
        gp_clcMovSpd();
        f32 playSpeed = speedF * l_HIO.mPrmTbl.mAnmSpeedRate;
        if (playSpeed < 0.5f) {
            playSpeed = 0.5f;
        }
        mpMorf->setPlaySpeed(playSpeed);
        switch (gp_movPass()) {
        case 1:
            mbPathPassed = true;
            break;
        case 2:
            mbPathPassed = true;
            mbWalk = 0;
            break;
        }
        break;
    }
    }
}

/* 00001C40-00001ED8       .text create_rupee__11daNpc_Gp1_cFv */
bool daNpc_Gp1_c::create_rupee() {
    cXyz scale(0.2f, 0.2f, 0.2f);
    csXyz angle(0, 0, 0);
    mDoMtx_stack_c::copy(mpMorf->getModel()->getAnmMtx(m_hnd_L_jnt_num));
    cXyz pos;
    pos.set(mDoMtx_stack_c::get()[0][3], mDoMtx_stack_c::get()[1][3], mDoMtx_stack_c::get()[2][3]);

    s32 counter = g_Counter.mCounter0;
    for (int i = 0; i < mRupeeNum; i++, counter++) {
        f32 a_angle_tbl[3] = {-30.0f, 0.0f, 30.0f};
        s16 angleOffs = a_angle_tbl[counter % 3] + (cM_rndF(30.0f) - 15.0f);
        angle.y = current.angle.y + (s16)(angleOffs * 182.04445f);
        fopAc_ac_c* rupee = (fopAc_ac_c*)fopAcM_fastCreateItem(&pos, dItemNo_RED_RUPEE_e, fopAcM_GetRoomNo(this), NULL, NULL,
                                                               cM_rndFX(3.0f) + 10.0f, cM_rndFX(6.0f) + 33.0f, -2.0f);
        if (rupee == NULL) {
            break;
        }
        rupee->actor_status |= fopAcStts_UNK4000_e;
        rupee->scale = scale;
        rupee->current.angle = angle;
        rupee->shape_angle = angle;
    }
    return true;
}

/* 00001ED8-00001EF4       .text charDecide__11daNpc_Gp1_cFi */
bool daNpc_Gp1_c::charDecide(int) {
    mType = 0;
    mSpecificType = -1;
    mSpecificType = 0;
    return true;
}

/* 00001EF4-00001F40       .text eInit_INI_KAERE_KAERE___11daNpc_Gp1_cFv */
void daNpc_Gp1_c::eInit_INI_KAERE_KAERE_() {
    fopAc_ac_c* partner = searchByID(mPartnerProcID);
    if (partner != NULL) {
        dComIfGp_event_setItemPartner(partner);
    }
}

/* 00001F40-00001F4C       .text eInit_END_KAERE_KAERE___11daNpc_Gp1_cFv */
void daNpc_Gp1_c::eInit_END_KAERE_KAERE_() {
    current.angle.y = mInitialAngle.y;
}

/* 00001F4C-00001FE0       .text event_actionInit__11daNpc_Gp1_cFi */
void daNpc_Gp1_c::event_actionInit(int i_staffIdx) {
    int* act_no_p = dComIfGp_evmng_getMyIntegerP(i_staffIdx, "ActNo");
    if (act_no_p == NULL) {
        return;
    }
    mActNo = *act_no_p;
    mbSetEyePos = FALSE;
    switch (mActNo) {
    case 0:
        eInit_INI_KAERE_KAERE_();
        break;
    case 1:
        eInit_END_KAERE_KAERE_();
        break;
    }
}

/* 00001FE0-00001FF4       .text event_action__11daNpc_Gp1_cFv */
bool daNpc_Gp1_c::event_action() {
    return true;
}

/* 00001FF4-000020E0       .text privateCut__11daNpc_Gp1_cFi */
void daNpc_Gp1_c::privateCut(int i_staffIdx) {
    static char* a_cut_tbl[] = {
        "ACTION",
    };

    if (i_staffIdx == -1) {
        return;
    }

    mActionIndex = dComIfGp_evmng_getMyActIdx(i_staffIdx, a_cut_tbl, ARRAY_SIZE(a_cut_tbl), TRUE, 0);
    if (mActionIndex == -1) {
        dComIfGp_evmng_cutEnd(i_staffIdx);
        return;
    }

    if (dComIfGp_evmng_getIsAddvance(i_staffIdx)) {
        switch (mActionIndex) {
        case 0:
            event_actionInit(i_staffIdx);
            break;
        }
    }

    bool endCut;
    switch (mActionIndex) {
    case 0:
        endCut = event_action();
        break;
    default:
        endCut = true;
        break;
    }
    if (endCut) {
        dComIfGp_evmng_cutEnd(i_staffIdx);
    }
}

/* 000020E0-00002100       .text endEvent__11daNpc_Gp1_cFv */
void daNpc_Gp1_c::endEvent() {
    dComIfGp_event_reset();
    m80F = 0xFF;
}

/* 00002100-00002138       .text isEventEntry__11daNpc_Gp1_cFv */
BOOL daNpc_Gp1_c::isEventEntry() {
    return dComIfGp_evmng_getMyStaffId(mEventCut.getActorName(), NULL);
}

/* 00002138-00002268       .text event_proc__11daNpc_Gp1_cFi */
void daNpc_Gp1_c::event_proc(int i_staffIdx) {
    if (dComIfGp_evmng_endCheck(mEventIdTable[mEventIdx])) {
        switch (mEventIdx) {
        case 0: // Kaere_Kaere
            dComIfGs_onEventBit(dSv_event_flag_c::UNK_1808);
            fopAcM_OnStatus(this, fopAcStts_NOCULLEXEC_e);
            setStt(1);
            mActTimer = 0;
            mWalkCount = (g_Counter.mCounter0 & 3) + 2;
            break;
        case 1: // Gp1_Get_Itm
            dComIfGs_onEventBit(dSv_event_flag_c::UNK_1420);
            m813 = 1;
            m7FA = 1;
            break;
        case 2: // Giv_Rupee
            setStt(1);
            break;
        }
        endEvent();
    } else {
        if (!mEventCut.cutProc()) {
            privateCut(i_staffIdx);
        }
        lookBack();
    }
}

/* 00002268-00002314       .text set_action__11daNpc_Gp1_cFM11daNpc_Gp1_cFPCvPvPv_iPv */
BOOL daNpc_Gp1_c::set_action(ProcFunc i_action, void* i_data) {
    if (mCurrProcFunc != i_action) {
        if (mCurrProcFunc) {
            m819 = 9;
            (this->*mCurrProcFunc)(i_data);
        }
        mCurrProcFunc = i_action;
        m819 = 0;
        (this->*mCurrProcFunc)(i_data);
    }
    return TRUE;
}

/* 00002314-0000240C       .text setStt__11daNpc_Gp1_cFSc */
void daNpc_Gp1_c::setStt(s8 i_status) {
    s8 prevStatus = mStatus;
    mTalkTimer = 0;
    mStatus = i_status;
    switch (mStatus) {
    case 1:
        mActTimer = 90;
        break;
    case 2:
        m80F = 0xFF;
        mLookBackState = 1;
        m_jnt.setTrn();
        mPrevStatus = prevStatus;
        return;
    case 4:
        mLookBackState = 0;
        mbWalk = 1;
        mActTimer = cM_rndF(120.0f) + 180.0f;
        mMaxSpeed = l_HIO.mPrmTbl.mMaxSpeed;
        mSpeedStep = l_HIO.mPrmTbl.mSpeedStep;
        mPassRadius = l_HIO.mPrmTbl.mPassRadius;
        break;
    case 5:
        mLookBackState = 0;
        break;
    }
    setAnm();
}

/* 0000240C-0000255C       .text wait_1__11daNpc_Gp1_cFv */
BOOL daNpc_Gp1_c::wait_1() {
    mHairTimer = cM_rndF(120.0f) + 180.0f;
    if (m809 && mAnmNum != 4) {
        if (chk_talk()) {
            setStt(2);
            mHeadOnlyFollow = false;
        }
        return TRUE;
    }
    if (m813 != 1 && m813 < 3) {
        m813 = 2;
    }
    if (chk_forceTlkArea() || mbAttention) {
        mTalkTimer = 60;
    }
    if (cLib_calcTimer(&mTalkTimer)) {
        mLookBackState = 1;
        return TRUE;
    }
    if (!cLib_calcTimer(&mActTimer)) {
        setStt(4);
        return TRUE;
    }
    mLookBackState = 2;
    mLookPos.set(-2.0f, eyePos.y, 940.0f);
    m_jnt.setTrn();
    return TRUE;
}

/* 0000255C-00002724       .text talk_1__11daNpc_Gp1_cFv */
BOOL daNpc_Gp1_c::talk_1() {
    bool ret = chk_partsNotMove();
    talk(1);
    if (mpCurrMsg != NULL) {
        switch (mpCurrMsg->mStatus) {
        case fopMsgStts_BOX_OPENING_e:
        case fopMsgStts_MSG_TYPING_e:
            if (mbTakeNecklace) {
                dComIfGp_evmng_CancelPresent();
                if (mNecklaceNum != 0) {
                    u8 reg = dComIfGs_getEventReg(dSv_event_flag_c::UNK_C5FF);
                    dComIfGp_setItemBeastNumCount(dBeastIdx_SKULL_NECKLACE_e, -mNecklaceNum);
                    int total = reg + mNecklaceNum;
                    dComIfGs_setEventReg(dSv_event_flag_c::UNK_C5FF, total > 0x7F ? 0x7F : total);
                }
                mbTakeNecklace = false;
            }
            break;
        case fopMsgStts_MSG_DESTROYED_e:
            switch (mCurrMsgNo) {
            case 0x1E18:
                dComIfGs_onEventBit(dSv_event_flag_c::UNK_1501);
                break;
            case 0x1E1C:
                dComIfGs_onEventBit(dSv_event_flag_c::UNK_1920);
                break;
            case 0x1E23:
                dComIfGs_onEventBit(dSv_event_flag_c::UNK_1804);
                break;
            case 0x1E25:
                m813 = 4;
                break;
            case 0x1E2B:
            case 0x1E2C:
            case 0x1E2D:
                m813 = 5;
                break;
            }
            mItemNo = 0xFF;
            m809 = false;
            setStt(mPrevStatus);
            mTalkTimer = 60;
            endEvent();
            break;
        }
    }
    return ret;
}

/* 00002724-0000288C       .text walk_1__11daNpc_Gp1_cFv */
BOOL daNpc_Gp1_c::walk_1() {
    if (m809 || chk_forceTlkArea() || !cLib_calcTimer(&mActTimer)) {
        mMaxSpeed = 0.0f;
    }
    if (m813 != 1 && m813 < 3) {
        m813 = 2;
    }
    if (mbPathPassed) {
        mbPathPassed = false;
        if (mbWalk == 0) {
            mPathRun.setIdx(0);
            mbWalk = 1;
        }
    }
    mPathPoint = mPathRun.getPoint(mPathRun.getIdx());
    if ((int)mMaxSpeed == 0 && (int)speedF == 0) {
        if (m809 || cLib_calcTimer(&mWalkCount)) {
            setStt(1);
        } else {
            setStt(5);
            mWalkCount = (g_Counter.mCounter0 & 3) + 2;
        }
        speedF = 0.0f;
        mSpeedStep = 0.0f;
        mbWalk = 0;
    }
    return TRUE;
}

/* 0000288C-00002930       .text hair_1__11daNpc_Gp1_cFv */
BOOL daNpc_Gp1_c::hair_1() {
    if (mbMorfAnimStopped) {
        if (m809 || chk_forceTlkArea()) {
            setStt(1);
        } else {
            setStt(4);
        }
        return TRUE;
    }
    if (!m809 && m813 != 1 && m813 < 3) {
        m813 = 2;
    }
    return TRUE;
}

/* 00002930-00002988       .text wait_2__11daNpc_Gp1_cFv */
BOOL daNpc_Gp1_c::wait_2() {
    if (m813 != 1 && m813 < 3) {
        f32 dy = dComIfGp_getPlayer(0)->current.pos.y - current.pos.y;
        m813 = 0;
        if (dy > -1.0f) {
            m813 = 3;
        }
    }
    return TRUE;
}

/* 00002988-00002B2C       .text wait_action1__11daNpc_Gp1_cFPv */
BOOL daNpc_Gp1_c::wait_action1(void*) {
    switch (m819) {
    case 0:
        if (dNpc_chkArasoi()) {
            fopAcM_OffStatus(this, fopAcStts_NOCULLEXEC_e);
            setStt(3);
        } else {
            fopAcM_OnStatus(this, fopAcStts_NOCULLEXEC_e);
            setStt(1);
            mWalkCount = (g_Counter.mCounter0 & 3) + 2;
        }
        m819++;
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
        case 4:
            mbSetEyePos = walk_1();
            break;
        case 5:
            mbSetEyePos = hair_1();
            break;
        case 3:
            mbSetEyePos = wait_2();
            break;
        }
        if (m813 != 1 && m813 < 3 && !dComIfGs_isEventBit(dSv_event_flag_c::UNK_1501) && !m809 && chk_forceTlkArea()) {
            m813 = 1;
        }
        lookBack();
        break;
    case 9:
    default:
        break;
    }
    return TRUE;
}

/* 00002B2C-00002C6C       .text demo__11daNpc_Gp1_cFv */
bool daNpc_Gp1_c::demo() {
    if (demoActorID == 0) {
        if (mbInDemo) {
            mbInDemo = false;
        }
    } else {
        mbInDemo = true;
        dDemo_actor_c* demo_actor = dComIfGp_demo_getActor(demoActorID);
        if (m_hed_tex_pttrn != NULL) {
            mBtpFrame++;
            if (mBtpFrame >= m_hed_tex_pttrn->getFrameMax()) {
                mBtpFrame = m_hed_tex_pttrn->getFrameMax();
            }
        }
        J3DAnmTexPattern* demo_btp = demo_actor->getP_BtpData("Gp");
        if (demo_btp != NULL) {
            m_hed_tex_pttrn = demo_btp;
            if (mBtpAnm.init(mpMorf->getModel()->getModelData(), m_hed_tex_pttrn, TRUE, J3DFrameCtrl::EMode_LOOP, 1.0f, 0, -1, true, FALSE)) {
                mBtpNum = 1;
                mBtpFrame = 0;
            }
        }
        dDemo_setDemoData(this, 0x6A, mpMorf, "Gp");
    }
    return mbInDemo;
}

/* 00002C6C-00002E24       .text _draw__11daNpc_Gp1_cFv */
BOOL daNpc_Gp1_c::_draw() {
    J3DModel* model = mpMorf->getModel();
    J3DModelData* modelData = model->getModelData();
    if (m7FC || m7FF) {
        return TRUE;
    }

    g_env_light.settingTevStruct(TEV_TYPE_ACTOR, &current.pos, &tevStr);
    g_env_light.setLightTevColorType(model, &tevStr);
    mBtpAnm.entry(modelData, mBtpFrame);
    mpMorf->entryDL();
    mBtpAnm.remove(modelData);
    dNpc_setShadowModel(mpShadowModel, modelData, model);

    cXyz shadowPos(current.pos.x, current.pos.y + 150.0f, current.pos.z);
    mShadowId = dComIfGd_setRealShadow(mShadowId, 1, mpShadowModel, &shadowPos, 800.0f, current.pos.y - mObjAcch.GetGroundH(), NULL);
    if (mShadowId == 0) {
        dComIfGd_setSimpleShadow(&current.pos, mObjAcch.GetGroundH(), 40.0f, &BG_TRI_PLA_DEREF(dComIfG_Bgsp()->GetTriPla(mObjAcch.m_gnd))->mNormal);
    }

    if (l_HIO.mPrmTbl.m18 != 0) {
        // Debug drawing of the eye position (empty in retail builds).
        cXyz eye = current.pos;
        eye.y = eyePos.y;
        (void)eye;
    }
    dSnap_RegistFig(DSNAP_TYPE_UNK5B, this, 1.0f, 1.0f, 1.0f);
    return TRUE;
}

/* 00002E24-00003008       .text _execute__11daNpc_Gp1_cFv */
BOOL daNpc_Gp1_c::_execute() {
    if (!mbRanExecute) {
        mInitialPos = current.pos;
        mInitialAngle = current.angle;
        mbRanExecute = true;
    }
    m_jnt.setParam(l_HIO.mPrmTbl.mMaxBackboneX, l_HIO.mPrmTbl.mMaxBackboneY,
                   l_HIO.mPrmTbl.mMinBackboneX, l_HIO.mPrmTbl.mMinBackboneY,
                   l_HIO.mPrmTbl.mMaxHeadX, l_HIO.mPrmTbl.mMaxHeadY,
                   l_HIO.mPrmTbl.mMinHeadX, l_HIO.mPrmTbl.mMinHeadY,
                   l_HIO.mPrmTbl.mMaxTurnStep);
    if (m7FC && demoActorID == 0) {
        return TRUE;
    }
    m7FE = false;
    m7FC = false;
    partner_srch();
    checkOrder();
    if (!demo()) {
        int staffIdx = -1;
        if (dComIfGp_event_runCheck() && !eventInfo.checkCommandTalk()) {
            staffIdx = isEventEntry();
        }
        if (staffIdx >= 0) {
            event_proc(staffIdx);
        } else {
            (this->*mCurrProcFunc)(NULL);
        }
        if (!m7FE) {
            gp_nMove();
            fopAcM_posMoveF(this, mStts.GetCCMoveP());
        }
        if (!m7FD) {
            m78A = current.angle;
            shape_angle = m78A;
        }
    }
    eventOrder();
    setMtx(false);
    if (!mbInDemo) {
        setCollision(70.0f, 230.0f);
    }
    return TRUE;
}

/* 00003008-00003064       .text _delete__11daNpc_Gp1_cFv */
BOOL daNpc_Gp1_c::_delete() {
    dComIfG_resDelete(&mPhs, "Gp");
    if (heap != NULL && mpMorf != NULL) {
        mpMorf->stopZelAnime();
    }
    return TRUE;
}

/* 00003064-00003084       .text CheckCreateHeap__FP10fopAc_ac_c */
static BOOL CheckCreateHeap(fopAc_ac_c* i_this) {
    return ((daNpc_Gp1_c*)i_this)->CreateHeap();
}

/* 00003084-000031A4       .text _create__11daNpc_Gp1_cFv */
cPhs_State daNpc_Gp1_c::_create() {
    static int a_size_tbl[] = {
        0x272E0,
    };

    fopAcM_ct(this, daNpc_Gp1_c);
    cPhs_State state = dComIfG_resLoad(&mPhs, "Gp");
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
    fopAcM_setCullSizeBox(this, -70.0f, -20.0f, -70.0f, 50.0f, 240.0f, 50.0f);
    if (!createInit()) {
        return cPhs_ERROR_e;
    }
    return state;
}

/* 000035D4-00003844       .text create_Anm__11daNpc_Gp1_cFv */
J3DModelData* daNpc_Gp1_c::create_Anm() {
    J3DModelData* a_mdl_dat = (J3DModelData*)dComIfG_getObjectIDRes("Gp", dRes_ID_GP_BDL_GP_e);
    JUT_ASSERT(2159, a_mdl_dat != NULL);
    mpMorf = JKR_NEW mDoExt_McaMorf(
        a_mdl_dat,
        NULL,
        NULL,
        (J3DAnmTransform*)dComIfG_getObjectIDRes("Gp", dRes_ID_GP_BCK_WAIT01_e),
        J3DFrameCtrl::EMode_LOOP,
        1.0f,
        0,
        -1,
        1,
        NULL,
        0x80000,
        0x11020022
    );
    if (mpMorf == NULL) {
        return NULL;
    }
    if (mpMorf->getModel() == NULL) {
        mpMorf = NULL;
        return NULL;
    }

    m_hed_jnt_num = a_mdl_dat->getJointName()->getIndex("head");
    JUT_ASSERT(2179, m_hed_jnt_num >= 0);
    m_bbone_jnt_num = a_mdl_dat->getJointName()->getIndex("backbone");
    JUT_ASSERT(2182, m_bbone_jnt_num >= 0);
    m_hnd_L_jnt_num = a_mdl_dat->getJointName()->getIndex("handL");
    JUT_ASSERT(2185, m_hnd_L_jnt_num >= 0);
    return a_mdl_dat;
}

/* 00003844-000039A0       .text CreateHeap__11daNpc_Gp1_cFv */
BOOL daNpc_Gp1_c::CreateHeap() {
    J3DModelData* modelData = create_Anm();
    if (modelData == NULL) {
        return FALSE;
    }
    mBtpNum = 0;
    if (!iniTexPttrnAnm(false)) {
        mpMorf = NULL;
        return FALSE;
    }
    mpShadowModel = mDoExt_J3DModel__create(modelData, 0x20000, 0x11020203);
    if (mpShadowModel == NULL) {
        mpMorf = NULL;
        return FALSE;
    }
    for (u16 i = 0; i < modelData->getJointNum(); i++) {
        if (i == m_hed_jnt_num || i == m_bbone_jnt_num) {
            mpMorf->getModel()->getModelData()->getJointNodePointer(i)->setCallBack(nodeCallBack_Gp1);
        }
    }
    mpMorf->getModel()->setUserArea((uintptr_t)this);
    mAcchCir.SetWall(30.0f, 70.0f);
    mObjAcch.Set(fopAcM_GetPosition_p(this), fopAcM_GetOldPosition_p(this), this, 1, &mAcchCir, fopAcM_GetSpeed_p(this), NULL, NULL);
    return TRUE;
}

/* 000039A0-000039C0       .text daNpc_Gp1_Create__FP10fopAc_ac_c */
static cPhs_State daNpc_Gp1_Create(fopAc_ac_c* i_this) {
    return ((daNpc_Gp1_c*)i_this)->_create();
}

/* 000039C0-000039E0       .text daNpc_Gp1_Delete__FP11daNpc_Gp1_c */
static BOOL daNpc_Gp1_Delete(daNpc_Gp1_c* i_this) {
    return ((daNpc_Gp1_c*)i_this)->_delete();
}

/* 000039E0-00003A00       .text daNpc_Gp1_Execute__FP11daNpc_Gp1_c */
static BOOL daNpc_Gp1_Execute(daNpc_Gp1_c* i_this) {
    return ((daNpc_Gp1_c*)i_this)->_execute();
}

/* 00003A00-00003A20       .text daNpc_Gp1_Draw__FP11daNpc_Gp1_c */
static BOOL daNpc_Gp1_Draw(daNpc_Gp1_c* i_this) {
    return ((daNpc_Gp1_c*)i_this)->_draw();
}

/* 00003A20-00003A28       .text daNpc_Gp1_IsDelete__FP11daNpc_Gp1_c */
static BOOL daNpc_Gp1_IsDelete(daNpc_Gp1_c*) {
    return TRUE;
}

static actor_method_class l_daNpc_Gp1_Method = {
    (process_method_func)daNpc_Gp1_Create,
    (process_method_func)daNpc_Gp1_Delete,
    (process_method_func)daNpc_Gp1_Execute,
    (process_method_func)daNpc_Gp1_IsDelete,
    (process_method_func)daNpc_Gp1_Draw,
};

actor_process_profile_definition g_profile_NPC_GP1 = {
    /* Layer ID     */ fpcLy_CURRENT_e,
    /* List ID      */ 0x0007,
    /* List Prio    */ fpcPi_CURRENT_e,
    /* Proc Name    */ fpcNm_NPC_GP1_e,
    /* Proc SubMtd  */ &g_fpcLf_Method.base,
    /* Size         */ sizeof(daNpc_Gp1_c),
    /* Size Other   */ 0,
    /* Parameters   */ 0,
    /* Leaf SubMtd  */ &g_fopAc_Method.base,
    /* Draw Prio    */ fpcDwPi_NPC_GP1_e,
    /* Actor SubMtd */ &l_daNpc_Gp1_Method,
    /* Status       */ 0x07 | fopAcStts_SHOWMAP_e | fopAcStts_NOCULLEXEC_e | fopAcStts_CULL_e | fopAcStts_UNK40000_e,
    /* Group        */ fopAc_NPC_e,
    /* Cull Type    */ fopAc_CULLBOX_CUSTOM_e,
};
