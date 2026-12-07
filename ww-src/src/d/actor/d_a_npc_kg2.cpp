/**
 * d_a_npc_kg2.cpp
 * NPC - Salvatore (Cannon Minigame)
 */

#include "d/dolzel_rel.h" // IWYU pragma: keep
#include "d/actor/d_a_npc_kg2.h"
#include "d/d_cc_d.h"
#include "d/d_com_inf_game.h"
#include "d/d_lib.h"
#include "d/d_npc.h"
#include "d/d_s_play.h"
#include "d/d_snap.h"
#include "f_op/f_op_actor_mng.h"
#include "f_op/f_op_msg.h"
#include "m_Do/m_Do_audio.h"
#include "m_Do/m_Do_ext.h"
#include "m_Do/m_Do_hostIO.h"
#include "m_Do/m_Do_mtx.h"

static dCcD_SrcCyl l_cyl_src = {
    // dCcD_SrcGObjInf
    {
        /* Flags             */ 0,
        /* SrcObjAt  Type    */ 0,
        /* SrcObjAt  Atp     */ 0,
        /* SrcObjAt  SPrm    */ 0,
        /* SrcObjTg  Type    */ AT_TYPE_ALL,
        /* SrcObjTg  SPrm    */ cCcD_TgSPrm_Set_e | cCcD_TgSPrm_IsEnemy_e,
        /* SrcObjCo  SPrm    */ cCcD_CoSPrm_Set_e | cCcD_CoSPrm_IsPlayer_e | cCcD_CoSPrm_VsGrpAll_e,
        /* SrcGObjAt Se      */ 0,
        /* SrcGObjAt HitMark */ dCcG_AtHitMark_None_e,
        /* SrcGObjAt Spl     */ dCcG_At_Spl_UNK0,
        /* SrcGObjAt Mtrl    */ 0,
        /* SrcGObjAt SPrm    */ 0,
        /* SrcGObjTg Se      */ 0,
        /* SrcGObjTg HitMark */ 0,
        /* SrcGObjTg Spl     */ dCcG_Tg_Spl_UNK0,
        /* SrcGObjTg Mtrl    */ 0,
        /* SrcGObjTg SPrm    */ dCcG_TgSPrm_NoHitMark_e,
        /* SrcGObjCo SPrm    */ 0,
    },
    // cM3dGCylS
    {{
        /* Center */ {0.0f, 0.0f, 0.0f},
        /* Radius */ 30.0f,
        /* Height */ 80.0f,
    }},
};



static daNpc_Kg2_HIO_c l_HIO;

static const int l_bck_ix_tbl[] = {
    0x11, 0x1A, 0x19, 0x14, 0x16, 0x12, 0x13, 0x15, 0x17, 0x18, 0x1B, 0x1C, 0x14, 0x16, 0x1D,
};

static const int l_btp_ix_tbl[] = {
    0x09, 0x0B, 0x0D, 0x0C, 0x0E,
};

/* 000000EC-00000194       .text __ct__15daNpc_Kg2_HIO_cFv */
daNpc_Kg2_HIO_c::daNpc_Kg2_HIO_c() {
    mNpc.m04 = -20.0f;
    mNpc.mMaxHeadX = 0x9C4;
    mNpc.mMaxHeadY = 0x1B58;
    mNpc.mMaxBackboneX = 0x7D0;
    mNpc.mMaxBackboneY = 0x1F40;
    mNpc.mMinHeadX = -0x9C4;
    mNpc.mMinHeadY = -0x1B58;
    mNpc.mMinBackboneX = -0x7D0;
    mNpc.mMinBackboneY = -0x1F40;
    mNpc.mMaxTurnStep = 0x1000;
    mNpc.mMaxHeadTurnVel = 0x3E8;
    mNpc.mAttnYOffset = 35.0f;
    mNpc.mMaxAttnAngleY = 0x4000;
    mNpc.m22 = 0;
    mNpc.mMaxAttnDistXZ = 400.0f;
    m30 = 0;
    mNo = -1;
}

/* 00000194-00000368       .text nodeCallBack__FP7J3DNodei */
static BOOL nodeCallBack(J3DNode* i_node, int i_calcTiming) {
    if (i_calcTiming == J3DNodeCBCalcTiming_In) {
        J3DModel* model = j3dSys.getModel();
        daNpc_Kg2_c* i_this = (daNpc_Kg2_c*)model->getUserArea();
        if (i_this != NULL) {
            u16 jntNo = ((J3DJoint*)i_node)->getJntNo();
            mDoMtx_stack_c::copy(model->getAnmMtx(jntNo));
            if (jntNo == i_this->getHeadJntNum()) {
                cXyz offset(24.0f + REG10_F(0), 5.0f + REG10_F(1), REG10_F(2));
                static cXyz l_offsetEyePos(24.0f, -16.0f, 0.0f);
                MTXMultVec(mDoMtx_stack_c::get(), &offset, i_this->getAttentionBasePos());
                mDoMtx_stack_c::XrotM(i_this->getHead_y());
                mDoMtx_stack_c::ZrotM(-i_this->getHead_x());
                MTXMultVec(mDoMtx_stack_c::get(), &l_offsetEyePos, i_this->getEyePos());
                MTXMultVec(mDoMtx_stack_c::get(), &offset, &i_this->attention_info.position);
                i_this->attention_info.position.y += l_HIO.mNpc.mAttnYOffset;
            } else if (jntNo == i_this->getBackboneJntNum()) {
                mDoMtx_stack_c::XrotM(i_this->getBackbone_y());
                mDoMtx_stack_c::ZrotM(-i_this->getBackbone_x());
            }
            cMtx_copy(mDoMtx_stack_c::get(), J3DSys::mCurrentMtx);
            model->setAnmMtx(jntNo, mDoMtx_stack_c::get());
        }
    }
    return TRUE;
}

/* 000003A4-0000048C       .text set_mtx__11daNpc_Kg2_cFv */
void daNpc_Kg2_c::set_mtx() {
    J3DModel* model = mpMorf->getModel();
    mDoMtx_stack_c::transS(current.pos);
    mDoMtx_stack_c::YrotM(current.angle.y);
    model->setBaseTRMtx(mDoMtx_stack_c::get());
    mpMorf->calc();
    if (mbHandModelDraw) {
        mDoMtx_stack_c::copy(model->getAnmMtx(m_handL_num));
        mDoMtx_stack_c::transM(23.46f, -22.26f, -47.05f);
        mDoMtx_stack_c::XYZrotM(0x1F4B, -0x4F00, 0x1F4B);
        mpHandModel->setBaseTRMtx(mDoMtx_stack_c::get());
    }
}

/* 0000048C-000005A0       .text initTexPatternAnm__11daNpc_Kg2_cFb */
BOOL daNpc_Kg2_c::initTexPatternAnm(bool i_modify) {
    J3DModelData* modelData = mpMorf->getModel()->getModelData();
    m_btp = (J3DAnmTexPattern*)dComIfG_getObjectRes("Kg", l_btp_ix_tbl[mBtpIdx]);
    JUT_ASSERT(299, m_btp != 0);
    if (!mBtpAnm.init(modelData, m_btp, TRUE, J3DFrameCtrl::EMode_LOOP, 1.0f, 0, -1, i_modify, FALSE)) {
        return FALSE;
    }
    mBtpFrame = 0;
    mBlinkTimer = 0;
    return TRUE;
}

/* 000005A0-000006EC       .text playTexPatternAnm__11daNpc_Kg2_cFv */
void daNpc_Kg2_c::playTexPatternAnm() {
    if (mbNight == 1 && mBtpIdx == 0 && mBtpFrame == 2) {
        mBtpFrame = 0;
        mBtpIdx = 4;
        initTexPatternAnm(true);
        return;
    }
    if (cLib_calcTimer(&mBlinkTimer) == 0) {
        if (mBtpIdx == 4) {
            if (mBtpFrame == 0) {
                mBtpFrame = 1;
                mBlinkTimer = 150.0f + cM_rndF(150.0f);
            } else {
                mBtpFrame = 0;
                mBlinkTimer = (s16)(150.0f + cM_rndF(150.0f)) * 2;
            }
        } else {
            s16 frameMax = m_btp->getFrameMax();
            if (mBtpFrame >= frameMax) {
                mBtpFrame -= frameMax;
                mBlinkTimer = 30.0f + cM_rndF(100.0f);
            } else {
                mBtpFrame++;
            }
        }
    }
}

/* 000006EC-00000838       .text setAnm__11daNpc_Kg2_cFScf */
void daNpc_Kg2_c::setAnm(s8 i_anmIdx, f32 i_morf) {
    static int a_play_mode_tbl[] = {
        J3DFrameCtrl::EMode_LOOP, J3DFrameCtrl::EMode_LOOP, J3DFrameCtrl::EMode_LOOP, J3DFrameCtrl::EMode_NONE,
        J3DFrameCtrl::EMode_LOOP, J3DFrameCtrl::EMode_LOOP, J3DFrameCtrl::EMode_LOOP, J3DFrameCtrl::EMode_LOOP,
        J3DFrameCtrl::EMode_LOOP, J3DFrameCtrl::EMode_NONE, J3DFrameCtrl::EMode_LOOP, J3DFrameCtrl::EMode_LOOP,
        J3DFrameCtrl::EMode_NONE, J3DFrameCtrl::EMode_NONE, J3DFrameCtrl::EMode_LOOP,
    };
    static f32 a_morf_frame_tbl[] = {
        8.0f, 8.0f, 8.0f, 8.0f, 8.0f, 8.0f, 8.0f, 8.0f, 8.0f, 8.0f, 8.0f, 8.0f, 8.0f, 8.0f, 8.0f,
    };
    static f32 a_play_speed_tbl[] = {
        1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, -1.0f, 1.0f, 1.0f,
    };

    if (i_morf < 0.0f) {
        i_morf = a_morf_frame_tbl[i_anmIdx];
    }
    if (i_anmIdx != mAnmIdx && mAnmIdx != -1) {
        mAnmIdx = i_anmIdx;
        dNpc_setAnm(mpMorf, a_play_mode_tbl[mAnmIdx], i_morf, a_play_speed_tbl[mAnmIdx], l_bck_ix_tbl[mAnmIdx], -1, "Kg");
        if (mAnmIdx == 12) {
            // This one plays backwards, starting from its last frame.
            mpMorf->setFrame(mpMorf->getEndFrame() - 1.0f);
            mpMorf->setPlaySpeed(-1.0f);
        }
    }
    if (mAnmIdx == 2) {
        m_jnt.offHeadLock();
        m_jnt.onBackBoneLock();
    } else {
        m_jnt.onHeadLock();
        m_jnt.onBackBoneLock();
    }
}

/* 00000838-000009E8       .text subAnm__11daNpc_Kg2_cFv */
void daNpc_Kg2_c::subAnm() {
    if (mBtpIdx == 4) {
        mDoAud_seStart(0x4114, &eyePos, 0, dComIfGp_getReverb(fopAcM_GetRoomNo(this)));
    }
    if ((mAnmIdx == 3 || mAnmIdx == 13) && mpMorf->checkFrame(1.0f)) {
        mbHandModelDraw = 1;
        if (mAnmIdx == 3) {
            mHandBtpFrame = 3;
        } else {
            mHandBtpFrame = 4;
        }
    } else if (mAnmIdx == 9 && mpMorf->checkFrame(30.0f)) {
        mbHandModelDraw = 1;
        mHandBtpFrame = 2;
    } else if (mAnmIdx == 12 && mpMorf->checkFrame(1.0f)) {
        mbHandModelDraw = 0;
        setAnm(1, -1.0f);
    } else if (mAnmIdx == 13 && mpMorf->checkFrame(mpMorf->getEndFrame() - 1.0f)) {
        setAnm(4, -1.0f);
    }
}

/* 000009E8-00000B3C       .text chkAttention__11daNpc_Kg2_cF4cXyzs */
bool daNpc_Kg2_c::chkAttention(cXyz i_pos, s16 i_angle) {
    fopAc_ac_c* player = dComIfGp_getPlayer(0);
    f32 maxDist = l_HIO.mNpc.mMaxAttnDistXZ;
    int maxAngle = l_HIO.mNpc.mMaxAttnAngleY;
    f32 dx = player->current.pos.x - i_pos.x;
    f32 dz = player->current.pos.z - i_pos.z;
    f32 dist = std::sqrtf(dx * dx + dz * dz);
    s16 angle = cM_atan2s(dx, dz);
    if (mbAttention) {
        maxDist += 40.0f;
        maxAngle += 0x71C;
    }
    bool ret = false;
    if (maxAngle > abs((s16)(angle - i_angle)) && maxDist > dist) {
        ret = true;
    }
    return ret;
}

/* 00000B3C-00000BC0       .text eventOrder__11daNpc_Kg2_cFv */
void daNpc_Kg2_c::eventOrder() {
    if (mEventOrder == 1 || mEventOrder == 2) {
        eventInfo.onCondition(dEvtCnd_CANTALK_e);
        if (mEventOrder == 1) {
            fopAcM_orderSpeakEvent(this);
        }
    } else if (mEventOrder == 3) {
        fopAcM_orderOtherEventId(this, mEventIdx[mEventNo], 0xFF, 0xFFFF, 0, 1);
    }
}

/* 00000BC0-00000CC4       .text checkOrder__11daNpc_Kg2_cFv */
void daNpc_Kg2_c::checkOrder() {
    if (eventInfo.checkCommandDemoAccrpt()) {
        setAction(&daNpc_Kg2_c::event_wait_action, NULL);
        mEventOrder = 0;
    } else if (eventInfo.checkCommandTalk()) {
        if (mEventOrder == 1 || mEventOrder == 2) {
            mEventOrder = 0;
            mbTalkReq = 1;
        }
    }
}

/* 00000CC4-00000E38       .text getMsg__11daNpc_Kg2_cFv */
u32 daNpc_Kg2_c::getMsg() {
    if (mMsgNo != 0) {
        u8 reg = dComIfGs_getEventReg(0xB703);
        if (mMsgNo == 0x3145) {
            if (m735 == 1) {
                mMsgNo = 0x314B;
            } else if (dComIfGs_isEventBit(0x2508)) {
                mMsgNo = 0x314C;
            }
        } else if (mMsgNo == 0x3150) {
            if (reg != 0) {
                mMsgNo = 0x3154;
            }
        } else if (mMsgNo == 0x3152) {
            if (reg == 1) {
                mMsgNo = 0x3156;
            } else if (reg >= 2) {
                mMsgNo = 0x3158;
            }
        }
        u32 msgNo = mMsgNo;
        mMsgNo = 0;
        return msgNo;
    }
    if (mbNight == 1) {
        return 0x315B;
    }
    if (dComIfGs_isEventBit(0x2540) && !dComIfGs_isEventBit(0x2520)) {
        dComIfGs_onEventBit(0x2520);
        return 0x3140;
    }
    if (mbTalked == 0) {
        mbTalked = 1;
        return 0x3139;
    }
    return 0x313A;
}

/* 00000E38-00001028       .text next_msgStatus__11daNpc_Kg2_cFPUl */
u16 daNpc_Kg2_c::next_msgStatus(u32* pMsgNo) {
    u16 status = fopMsgStts_MSG_CONTINUES_e;
    switch (*pMsgNo) {
    case 0x3139:
        if (dComIfGs_getEventReg(0xB703) == 0) {
            *pMsgNo = 0x313E;
        } else if ((int)dLib_getIplDaysFromSaveTime() < 4) {
            *pMsgNo = 0x313B;
        } else if (dComIfGs_isTmpBit(0x102)) {
            *pMsgNo = 0x313C;
        } else {
            dComIfGs_onTmpBit(0x102);
            *pMsgNo = 0x313D;
        }
        break;
    case 0x313A:
    case 0x313B:
    case 0x313C:
    case 0x313D:
    case 0x313E:
        *pMsgNo = 0x313F;
        break;
    case 0x313F:
    case 0x314F:
        if (mpCurrMsg->mSelectNum == 0) {
            if (dComIfGs_getRupee() < 50) {
                *pMsgNo = 0x3143;
            } else {
                dComIfGp_setItemRupeeCount(-50);
                dComIfGp_setAStatusForce(dActStts_NEXT_e);
                *pMsgNo = 0x3144;
            }
        } else {
            *pMsgNo = 0x3142;
        }
        break;
    case 0x3141:
        if (mbTalked == 0) {
            mbTalked = 1;
            *pMsgNo = 0x3139;
        } else {
            *pMsgNo = 0x313A;
        }
        break;
    case 0x3149:
        if (mpCurrMsg->mSelectNum == 0) {
            dComIfGs_onEventBit(0x2508);
            m735 = 1;
            *pMsgNo = 0x314B;
        } else {
            *pMsgNo = 0x314A;
        }
        break;
    case 0x314A:
        *pMsgNo = 0x3148;
        break;
    case 0x314D:
        *pMsgNo = 0x3147;
        break;
    case 0x3140:
    case 0x3145:
    case 0x3146:
    case 0x3147:
    case 0x3148:
    case 0x314C:
    case 0x314E:
    case 0x3150:
    case 0x3152:
    case 0x3154:
    case 0x3156:
    case 0x3158:
        *pMsgNo = *pMsgNo + 1;
        break;
    default:
        status = fopMsgStts_MSG_ENDS_e;
        break;
    }
    return status;
}

/* 00001028-000012EC       .text anmAtr__11daNpc_Kg2_cFUs */
void daNpc_Kg2_c::anmAtr(u16) {
    static const s8 a_anm_tbl[] = {0, 1, 2, 3, 5, 6, 7, 8, 9, 10, 11, 14};
    static const s8 a_btp_tbl[] = {0, 0, 1, 0, 1, 1, 2, 3, 0, 1, 2, 2};

    u8 attr = dComIfGp_getMesgAnimeAttrInfo();
    if (mbNight == 1) {
        return;
    }
    if (attr < ARRAY_SIZE(a_anm_tbl)) {
        setAnm(a_anm_tbl[attr], -1.0f);
        mBtpIdx = a_btp_tbl[attr];
        initTexPatternAnm(true);
    }
    if (mAnmIdx == 3 && mpMorf->checkFrame(mpMorf->getEndFrame() - 1.0f)) {
        setAnm(4, -1.0f);
        mBtpIdx = 0;
        initTexPatternAnm(true);
    }
    dComIfGp_clearMesgAnimeAttrInfo();
}

/* 000012EC-00001308       .text setAttention__11daNpc_Kg2_cFv */
void daNpc_Kg2_c::setAttention() {
    eyePos.set(mEyePos.x, mEyePos.y, mEyePos.z);
}

/* 00001308-00001448       .text lookBack__11daNpc_Kg2_cFv */
void daNpc_Kg2_c::lookBack() {
    cXyz srcPos(0.0f, 0.0f, 0.0f);
    cXyz dstPos;
    cXyz* dstPos_p = NULL;
    s16 angleY = current.angle.y;
    switch (mMode) {
    case 1:
    case 2:
        if (mMode == 2) {
            m_jnt.setTrn();
        }
        if (mbAttention) {
            dstPos = dNpc_playerEyePos(l_HIO.mNpc.m04);
            dstPos_p = &dstPos;
            srcPos = current.pos;
            srcPos.y = eyePos.y;
        }
        break;
    }
    if (m_jnt.trnChk()) {
        cLib_addCalcAngleS2(&mHeadTurnSpeed, l_HIO.mNpc.mMaxHeadTurnVel, 4, 0x800);
    } else {
        mHeadTurnSpeed = 0;
    }
    m_jnt.lookAtTarget(&current.angle.y, dstPos_p, srcPos, angleY, mHeadTurnSpeed, true);
}

/* 00001448-00001468       .text CallbackCreateHeap__FP10fopAc_ac_c */
static BOOL CallbackCreateHeap(fopAc_ac_c* i_this) {
    return ((daNpc_Kg2_c*)i_this)->CreateHeap();
}

/* 00001468-0000180C       .text CreateHeap__11daNpc_Kg2_cFv */
BOOL daNpc_Kg2_c::CreateHeap() {
    J3DModelData* modelData = (J3DModelData*)dComIfG_getObjectRes("Kg", 5);
    JUT_ASSERT(913, modelData != 0);

    mpMorf = JKR_NEW mDoExt_McaMorf(
        modelData, NULL, NULL, (J3DAnmTransform*)dComIfG_getObjectRes("Kg", 0x1A), J3DFrameCtrl::EMode_LOOP, 1.0f, 0, -1, 1,
        NULL, 0x00000000, 0x11020203
    );
    if (mpMorf == NULL || mpMorf->getModel() == NULL) {
        return FALSE;
    }

    m_jnt.setHeadJntNum(modelData->getJointName()->getIndex("head"));
    JUT_ASSERT(929, m_jnt.getHeadJntNum() >= 0);
    m_jnt.setBackboneJntNum(modelData->getJointName()->getIndex("backbone2"));
    JUT_ASSERT(934, m_jnt.getBackboneJntNum() >= 0);
    m_handL_num = modelData->getJointName()->getIndex("handL");
    JUT_ASSERT(938, m_handL_num >= 0);

    mBtpIdx = 0;
    if (!initTexPatternAnm(false)) {
        return FALSE;
    }

    J3DModelData* handModelData = (J3DModelData*)dComIfG_getObjectRes("Kg", 6);
    mpHandModel = mDoExt_J3DModel__create(handModelData, 0x80000, 0x11020002);
    if (mpHandModel == NULL) {
        return FALSE;
    }
    if (!mHandBtpAnm.init(handModelData, (J3DAnmTexPattern*)dComIfG_getObjectRes("Kg", 10), TRUE, J3DFrameCtrl::EMode_LOOP, 0.0f, 0, -1, false, FALSE)) {
        return FALSE;
    }

    J3DModelData* morfModelData = mpMorf->getModel()->getModelData();
    morfModelData->getJointNodePointer(m_jnt.getHeadJntNum())->setCallBack(nodeCallBack);
    morfModelData->getJointNodePointer(m_jnt.getBackboneJntNum())->setCallBack(nodeCallBack);
    mpMorf->getModel()->setUserArea((uintptr_t)this);

    mAcchCir.SetWall(30.0f, 0.0f);
    mObjAcch.Set(&current.pos, &old.pos, this, 1, &mAcchCir, &speed, NULL, NULL);
    return TRUE;
}

/* 0000180C-00001A9C       .text CreateInit__11daNpc_Kg2_cFv */
BOOL daNpc_Kg2_c::CreateInit() {
    mInitAngle = current.angle;
    attention_info.flags = fopAc_Attn_LOCKON_TALK_e | fopAc_Attn_ACTION_SPEAK_e;
    attention_info.distances[1] = 0x6E;
    attention_info.distances[3] = 0x6E;
    gravity = -30.0f;
    setAction(&daNpc_Kg2_c::wait_action, NULL);
    mEyePos = current.pos;

    mStts.Init(0xFF, 0xFF, this);
    mCyl.Set(l_cyl_src);
    mCyl.SetStts(&mStts);
    setCollision(60.0f, 150.0f);

    mEventCut.setActorInfo2("Kg2", this);
    mEventCut.setJntCtrlPtr(&m_jnt);

    mbTalked = 0;
    m735 = 0;
    mbHandModelDraw = 0;
    mHandBtpFrame = 0;
    mMsgNo = 0;
    m_jnt.onHeadLock();
    m_jnt.onBackBoneLock();
    mEventOrder = 0;
    mEventNo = 4;
    mEventIdx[0] = dComIfGp_evmng_getEventIdx("KG2_START_DEMO", 0xFF);
    mEventIdx[1] = dComIfGp_evmng_getEventIdx("KG2_CLEAR_DEMO", 0xFF);
    mEventIdx[2] = dComIfGp_evmng_getEventIdx("KG2_GETDEMO", 0xFF);
    mEventIdx[3] = dComIfGp_evmng_getEventIdx("CANON_GAME", 0xFF);

    set_mtx();

    f32 time = dComIfGs_getTime();
    if (time >= 105.0f && time < 300.0f) {
        mbNight = 0;
        setAnm(1, -1.0f);
    } else {
        mbNight = 1;
        setAnm(13, 0.0f);
    }

    l_kg2_pointer = this;
    return TRUE;
}

/* 00001A9C-00001BDC       .text wait01__11daNpc_Kg2_cFv */
void daNpc_Kg2_c::wait01() {
    f32 time = dComIfGs_getTime();
    if (time >= 105.0f && time < 300.0f) {
        if (mbNight == 1) {
            mbNight = 0;
            setAnm(12, -1.0f);
            mBtpIdx = 0;
            initTexPatternAnm(true);
        }
    } else if (mbNight == 0) {
        mbNight = 1;
        setAnm(13, -1.0f);
        mBtpIdx = 0;
        initTexPatternAnm(true);
    }

    if (mbTalkReq) {
        mMode = 2;
    } else {
        f32 dy = std::fabsf(current.pos.y - dComIfGp_getPlayer(0)->current.pos.y);
        if (mbAttention && dy < 50.0f && mAnmIdx != 13 && mAnmIdx != 12) {
            mEventOrder = 2;
        }
    }
}

/* 00001BDC-00001CA4       .text talk01__11daNpc_Kg2_cFv */
void daNpc_Kg2_c::talk01() {
    if (talk(1) == fopMsgStts_BOX_CLOSED_e) {
        mMode = 1;
        dComIfGp_event_onEventFlag(8);
        mbTalkReq = 0;
        if (mCurrMsgNo == 0x3144) {
            // Paid for the game: start KG2_START_DEMO.
            mEventOrder = 3;
            mEventNo = 0;
        } else if (mbNight == 0) {
            setAnm(1, -1.0f);
            mBtpIdx = 0;
            initTexPatternAnm(true);
        } else {
            setAnm(4, -1.0f);
        }
    }
}

/* 00001CA4-00001D88       .text evn_setAnm_init__11daNpc_Kg2_cFi */
BOOL daNpc_Kg2_c::evn_setAnm_init(int i_staffIdx) {
    int* anmNo_p = dComIfGp_evmng_getMyIntegerP(i_staffIdx, "AnmNo");
    int* count_p = dComIfGp_evmng_getMyIntegerP(i_staffIdx, "count");
    f32* hokan_p = dComIfGp_evmng_getMyFloatP(i_staffIdx, "hokan");
    if (anmNo_p != NULL) {
        f32 morf = -1.0f;
        if (hokan_p != NULL) {
            morf = *hokan_p;
        }
        setAnm(*anmNo_p, morf);
        if (count_p != NULL) {
            mEvnAnmCount = *count_p;
        } else {
            mEvnAnmCount = 0;
        }
    }
    return TRUE;
}

/* 00001D88-00001E4C       .text evn_setAnm__11daNpc_Kg2_cFv */
BOOL daNpc_Kg2_c::evn_setAnm() {
    if (mAnmIdx == 12) {
        if (mpMorf->checkFrame(1.0f)) {
            mEvnAnmCount--;
        }
    } else if (mpMorf->checkFrame(mpMorf->getEndFrame() - 1.0f)) {
        mEvnAnmCount--;
    }
    return mEvnAnmCount <= 0;
}

/* 00001E4C-00001F14       .text evn_jnt_lock_init__11daNpc_Kg2_cFi */
BOOL daNpc_Kg2_c::evn_jnt_lock_init(int i_staffIdx) {
    int* prm_p = dComIfGp_evmng_getMyIntegerP(i_staffIdx, "prm");
    int prm = 0;
    if (prm_p != NULL) {
        prm = *prm_p;
    }
    switch (prm) {
    case 0:
        m_jnt.offHeadLock();
        m_jnt.offBackBoneLock();
        break;
    case 1:
        m_jnt.onHeadLock();
        m_jnt.offBackBoneLock();
        break;
    case 2:
        m_jnt.offHeadLock();
        m_jnt.onBackBoneLock();
        break;
    case 3:
        m_jnt.onHeadLock();
        m_jnt.onBackBoneLock();
        break;
    }
    return TRUE;
}

/* 00001F14-00001F88       .text evn_talk_init__11daNpc_Kg2_cFi */
BOOL daNpc_Kg2_c::evn_talk_init(int i_staffIdx) {
    int* msgNum_p = dComIfGp_evmng_getMyIntegerP(i_staffIdx, "msg_num");
    mCurrMsgBsPcId = fpcM_ERROR_PROCESS_ID_e;
    mpCurrMsg = NULL;
    if (msgNum_p != NULL) {
        mMsgNo = *msgNum_p;
    } else {
        mMsgNo = 0;
    }
    return TRUE;
}

/* 00001F88-00001FBC       .text evn_talk__11daNpc_Kg2_cFv */
BOOL daNpc_Kg2_c::evn_talk() {
    return talk(1) == fopMsgStts_BOX_CLOSED_e;
}

/* 00001FBC-00002070       .text evn_createItem_init__11daNpc_Kg2_cFi */
BOOL daNpc_Kg2_c::evn_createItem_init(int) {
    u8 itemNo;
    switch (dComIfGs_getEventReg(0xB703)) {
    case 0:
    case 1:
        itemNo = 0x07;
        break;
    case 2:
        itemNo = 0xD7;
        break;
    default:
        itemNo = 0x06;
        break;
    }
    fpc_ProcID itemId = fopAcM_createItemForPresentDemo(&current.pos, itemNo, 0, -1, fopAcM_GetRoomNo(this), NULL, NULL);
    if (itemId != fpcM_ERROR_PROCESS_ID_e) {
        dComIfGp_event_setItemPartnerId(itemId);
    }
    return TRUE;
}

/* 00002070-000021EC       .text privateCut__11daNpc_Kg2_cFv */
BOOL daNpc_Kg2_c::privateCut() {
    static char* cut_name_tbl[] = {
        "SETANM",
        "JNTLOCK",
        "SHOWITEM",
        "KGTALK",
        "CREATEITEM",
    };

    int staffIdx = dComIfGp_evmng_getMyStaffId(mEventCut.getActorName());
    if (staffIdx == -1) {
        return FALSE;
    }

    int actIdx = dComIfGp_evmng_getMyActIdx(staffIdx, cut_name_tbl, ARRAY_SIZE(cut_name_tbl), TRUE, 0);
    if (actIdx == -1) {
        dComIfGp_evmng_cutEnd(staffIdx);
    } else {
        if (dComIfGp_evmng_getIsAddvance(staffIdx)) {
            switch (actIdx) {
            case 0:
                evn_setAnm_init(staffIdx);
                break;
            case 1:
                evn_jnt_lock_init(staffIdx);
                break;
            case 2:
                break;
            case 3:
                evn_talk_init(staffIdx);
                break;
            case 4:
                evn_createItem_init(staffIdx);
                break;
            }
        }

        BOOL done;
        switch (actIdx) {
        case 0:
            done = evn_setAnm();
            break;
        case 2:
            done = TRUE;
            break;
        case 3:
            done = evn_talk();
            break;
        default:
            done = TRUE;
            break;
        }
        if (done) {
            dComIfGp_evmng_cutEnd(staffIdx);
        }
    }
    return TRUE;
}

/* 000021EC-00002250       .text processMove__11daNpc_Kg2_cFv */
BOOL daNpc_Kg2_c::processMove() {
    (this->*mAction)(NULL);
    if (mEventCut.cutProc() || privateCut()) {
        return TRUE;
    }
    return FALSE;
}

/* 00002250-00002334       .text wait_action__11daNpc_Kg2_cFPv */
BOOL daNpc_Kg2_c::wait_action(void*) {
    if (mActionStatus == 0) {
        mMode = 1;
        mActionStatus++;
    } else if (mActionStatus != -1) {
        mbAttention = chkAttention(current.pos, current.angle.y + m_jnt.getHead_y() + m_jnt.getBackbone_y());
        mEventOrder = 0;
        switch (mMode) {
        case 1:
            wait01();
            break;
        case 2:
            talk01();
            break;
        }
        lookBack();
        setAttention();
    }
    return TRUE;
}

/* 00002334-00002590       .text event_wait_action__11daNpc_Kg2_cFPv */
BOOL daNpc_Kg2_c::event_wait_action(void*) {
    if (mActionStatus == 0) {
        mMode = 1;
        mActionStatus++;
    } else if (mActionStatus != -1) {
        mbAttention = chkAttention(current.pos, current.angle.y + m_jnt.getHead_y() + m_jnt.getBackbone_y());
        lookBack();
        setAttention();
        if (dComIfGp_evmng_endCheck(mEventIdx[mEventNo])) {
            if (mEventNo == 0) {
                // KG2_START_DEMO finished: start the cannon game.
                mEventOrder = 3;
                mEventNo = 3;
            } else if (mEventNo == 3) {
                // CANON_GAME finished.
                if (canon_game_result == 1) {
                    mEventOrder = 3;
                    mEventNo = 1;
                } else {
                    mEventOrder = 1;
                    mMsgNo = 0x314E;
                }
            } else if (mEventNo == 1) {
                // KG2_CLEAR_DEMO finished: hand out the prize.
                mEventOrder = 3;
                mEventNo = 2;
                int count = dComIfGs_getEventReg(0xB703) + 1;
                u8 newCount = 3;
                if (count <= 3) {
                    newCount = count;
                }
                dComIfGs_setEventReg(0xB703, newCount);
            } else if (mEventNo == 2) {
                mEventOrder = 1;
                mMsgNo = 0x315A;
            } else {
                mEventNo = 4;
            }
            dComIfGp_event_onEventFlag(8);
            setAction(&daNpc_Kg2_c::wait_action, NULL);
        }
    }
    return TRUE;
}

/* 00002590-000027BC       .text _create__11daNpc_Kg2_cFv */
cPhs_State daNpc_Kg2_c::_create() {
    fopAcM_ct(this, daNpc_Kg2_c);

    cPhs_State phase = dComIfG_resLoad(&mPhs, "Kg");
    if (phase == cPhs_COMPLEATE_e) {
        if (!fopAcM_entrySolidHeap(this, CallbackCreateHeap, 0x2D00)) {
            return cPhs_ERROR_e;
        }
        fopAcM_SetMtx(this, mpMorf->getModel()->getBaseTRMtx());
        if (l_HIO.mNo < 0) {
            l_HIO.mNo = mDoHIO_createChild("海戦ゲーム親父２", &l_HIO); // Sea battle game old man 2
        }
        if (!CreateInit()) {
            return cPhs_ERROR_e;
        }
    }
    return phase;
}

/* 00002B6C-00002BFC       .text _delete__11daNpc_Kg2_cFv */
BOOL daNpc_Kg2_c::_delete() {
    dComIfG_resDelete(&mPhs, "Kg");
    if (heap != NULL && mpMorf != NULL) {
        mpMorf->stopZelAnime();
    }
    l_kg2_pointer = NULL;
    if (l_HIO.mNo >= 0) {
        mDoHIO_deleteChild(l_HIO.mNo);
        l_HIO.mNo = -1;
    }
    return TRUE;
}

/* 00002BFC-00002D14       .text _execute__11daNpc_Kg2_cFv */
BOOL daNpc_Kg2_c::_execute() {
    m_jnt.setParam(
        l_HIO.mNpc.mMaxBackboneX, l_HIO.mNpc.mMaxBackboneY, l_HIO.mNpc.mMinBackboneX, l_HIO.mNpc.mMinBackboneY,
        l_HIO.mNpc.mMaxHeadX, l_HIO.mNpc.mMaxHeadY, l_HIO.mNpc.mMinHeadX, l_HIO.mNpc.mMinHeadY,
        l_HIO.mNpc.mMaxTurnStep
    );
    playTexPatternAnm();
    mpMorf->play(&eyePos, 0, 0);
    mpMorf->calc();
    checkOrder();
    processMove();
    eventOrder();
    subAnm();
    fopAcM_posMoveF(this, mStts.GetCCMoveP());
    mObjAcch.CrrPos(*dComIfG_Bgsp());
    tevStr.mRoomNo = dComIfG_Bgsp()->GetRoomId(mObjAcch.m_gnd);
    tevStr.mEnvrIdxOverride = dComIfG_Bgsp()->GetPolyColor(mObjAcch.m_gnd);
    set_mtx();
    setCollision(60.0f, 150.0f);
    return TRUE;
}

/* 00002D14-00002E74       .text _draw__11daNpc_Kg2_cFv */
BOOL daNpc_Kg2_c::_draw() {
    J3DModel* model = mpMorf->getModel();
    J3DModelData* modelData = model->getModelData();

    g_env_light.settingTevStruct(TEV_TYPE_ACTOR, &current.pos, &tevStr);
    g_env_light.setLightTevColorType(model, &tevStr);
    mBtpAnm.entry(modelData, mBtpFrame);
    mpMorf->entryDL();
    mBtpAnm.remove(modelData);

    if (mbHandModelDraw) {
        J3DModelData* handModelData = mpHandModel->getModelData();
        g_env_light.setLightTevColorType(mpHandModel, &tevStr);
        mHandBtpAnm.entry(handModelData, mHandBtpFrame);
        mDoExt_modelUpdateDL(mpHandModel);
        mHandBtpAnm.remove(handModelData);
    }

    cXyz shadowPos(current.pos.x, current.pos.y + 150.0f, current.pos.z);
    mShadowId = dComIfGd_setShadow(
        mShadowId, 1, mpMorf->getModel(), &shadowPos, 800.0f, 20.0f, current.pos.y, mObjAcch.GetGroundH(), mObjAcch.m_gnd,
        &tevStr, 0, 1.0f, dDlst_shadowControl_c::getSimpleTex()
    );
    dSnap_RegistFig(DSNAP_TYPE_UNK81, this, current.pos, current.angle.y, 1.0f, 1.0f, 1.0f);
    return TRUE;
}

/* 00002E74-00002E94       .text daNpc_Kg2_Create__FP10fopAc_ac_c */
static cPhs_State daNpc_Kg2_Create(fopAc_ac_c* i_this) {
    return ((daNpc_Kg2_c*)i_this)->_create();
}

/* 00002E94-00002EB4       .text daNpc_Kg2_Delete__FP11daNpc_Kg2_c */
static BOOL daNpc_Kg2_Delete(daNpc_Kg2_c* i_this) {
    return ((daNpc_Kg2_c*)i_this)->_delete();
}

/* 00002EB4-00002ED4       .text daNpc_Kg2_Execute__FP11daNpc_Kg2_c */
static BOOL daNpc_Kg2_Execute(daNpc_Kg2_c* i_this) {
    return ((daNpc_Kg2_c*)i_this)->_execute();
}

/* 00002ED4-00002EF4       .text daNpc_Kg2_Draw__FP11daNpc_Kg2_c */
static BOOL daNpc_Kg2_Draw(daNpc_Kg2_c* i_this) {
    return ((daNpc_Kg2_c*)i_this)->_draw();
}

/* 00002EF4-00002EFC       .text daNpc_Kg2_IsDelete__FP11daNpc_Kg2_c */
static BOOL daNpc_Kg2_IsDelete(daNpc_Kg2_c*) {
    return TRUE;
}

static actor_method_class l_daNpc_Kg2_Method = {
    (process_method_func)daNpc_Kg2_Create,
    (process_method_func)daNpc_Kg2_Delete,
    (process_method_func)daNpc_Kg2_Execute,
    (process_method_func)daNpc_Kg2_IsDelete,
    (process_method_func)daNpc_Kg2_Draw,
};

actor_process_profile_definition g_profile_NPC_KG2 = {
    /* Layer ID     */ fpcLy_CURRENT_e,
    /* List ID      */ 0x0007,
    /* List Prio    */ fpcPi_CURRENT_e,
    /* Proc Name    */ fpcNm_NPC_KG2_e,
    /* Proc SubMtd  */ &g_fpcLf_Method.base,
    /* Size         */ sizeof(daNpc_Kg2_c),
    /* Size Other   */ 0,
    /* Parameters   */ 0,
    /* Leaf SubMtd  */ &g_fopAc_Method.base,
    /* Draw Prio    */ fpcDwPi_NPC_KG2_e,
    /* Actor SubMtd */ &l_daNpc_Kg2_Method,
    /* Status       */ fopAcStts_NOCULLEXEC_e | fopAcStts_CULL_e | fopAcStts_UNK40000_e,
    /* Group        */ fopAc_ACTOR_e,
    /* Cull Type    */ fopAc_CULLBOX_12_e,
};
