/**
 * d_a_npc_bms1.cpp
 * NPC - Bomb-Master Cannon (Windfall Bomb Shop shopkeeper)
 */

#include "d/dolzel_rel.h" // IWYU pragma: keep
#include "d/actor/d_a_npc_bms1.h"
#include "d/actor/d_a_player.h"
#include "d/d_a_obj.h"
#include "d/d_cc_d.h"
#include "d/d_com_inf_game.h"
#include "d/d_demo.h"
#include "d/d_item.h"
#include "d/d_kankyo.h"
#include "d/d_snap.h"
#include "f_op/f_op_actor_mng.h"
#include "f_op/f_op_msg_mng.h"
#include "JSystem/J3DGraphBase/J3DSys.h"
#include "JSystem/JUtility/JUTAssert.h"
#include "m_Do/m_Do_audio.h"
#include "m_Do/m_Do_controller_pad.h"
#include "m_Do/m_Do_mtx.h"
#include "res/Object/Bms.h"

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

const char daNpc_Bms1_c::m_arcname[] = "Bms";

static const int l_bck_ix_tbl[] = {
    dRes_INDEX_BMS_BCK_BY1_WAIT01_e,
    dRes_INDEX_BMS_BCK_BY1_WAIT02_e,
    dRes_INDEX_BMS_BCK_BY1_TALK01_e,
    dRes_INDEX_BMS_BCK_BY1_TALK02_e,
    dRes_INDEX_BMS_BCK_BY1_BOW_e,
    dRes_INDEX_BMS_BCK_BY1_TALK01_e,
    dRes_INDEX_BMS_BCK_BY1_TALK02_e,
};

static const int l_btp_ix_tbl[] = {
    dRes_INDEX_BMS_BTP_MABA01_e,
    dRes_INDEX_BMS_BTP_BY_T01_e,
};

static fpc_ProcID l_msgId;
static msg_class* l_msg;
static daNpc_Bms1_HIO_c l_HIO;

/* 000000EC-00000108       .text __ct__21daNpc_Bms1_childHIO_cFv */
daNpc_Bms1_childHIO_c::daNpc_Bms1_childHIO_c() {}

/* 00000108-00000148       .text daNpc_Bms1_shopMsgCheck__FUl */
static BOOL daNpc_Bms1_shopMsgCheck(u32 msgNo) {
    if ((msgNo >= 0x2788 && msgNo <= 0x2790) || (msgNo >= 0x277A && msgNo <= 0x2781) || msgNo == 0x2783 ||
        msgNo == 0x2776)
    {
        return TRUE;
    }
    return FALSE;
}

/* 00000148-00000188       .text daNpc_Bms1_shopStickMoveMsgCheck__FUl */
static BOOL daNpc_Bms1_shopStickMoveMsgCheck(u32 msgNo) {
    if ((msgNo >= 0x2788 && msgNo <= 0x278A) || (msgNo >= 0x277A && msgNo <= 0x277C) || msgNo == 0x2783 ||
        msgNo == 0x2776)
    {
        return TRUE;
    }
    return FALSE;
}

/* 00000188-000002A0       .text __ct__16daNpc_Bms1_HIO_cFv */
daNpc_Bms1_HIO_c::daNpc_Bms1_HIO_c() {
    mChild[0].mNpc.m04 = -50.0f;
    mChild[0].mNpc.mMaxHeadX = 0x1388;
    mChild[0].mNpc.mMaxHeadY = 0x2710;
    mChild[0].mNpc.mMaxBackboneX = 0;
    mChild[0].mNpc.mMaxBackboneY = 0x834;
    mChild[0].mNpc.mMinHeadX = -0x1FFE;
    mChild[0].mNpc.mMinHeadY = 0;
    mChild[0].mNpc.mMinBackboneX = 0;
    mChild[0].mNpc.mMinBackboneY = 0;
    mChild[0].mNpc.mMaxTurnStep = 0x1000;
    mChild[0].mNpc.mMaxHeadTurnVel = 0x800;
    mChild[0].mNpc.mAttnYOffset = 40.0f;
    mChild[0].mNpc.m22 = 0;
    mChild[0].mNpc.mMaxAttnDistXZ = 300.0f;
    mChild[0].mCursorScale0 = 0.65f;
    mChild[0].mCursorScale1 = 0.9f;
    mChild[0].mCursorScale2 = 0.5f;
    mChild[0].mCursorScale3 = 27.0f;
    mChild[0].mCursorScale4 = 20.0f;
    mChild[0].mHairSpring = 0.45f;
    mChild[0].mHairDamping = 0.8f;
    mChild[0].mHairSlerp = 0.9f;
    mChild[0].mHairStretch = 0.00005f;
    mNo = -1;
    mCount = -1;
}

/* 00000300-000004C4       .text nodeCallBack_Bms__FP7J3DNodei */
static BOOL nodeCallBack_Bms(J3DNode* node, int calcTiming) {
    if (calcTiming == J3DNodeCBCalcTiming_In) {
        J3DModel* model = j3dSys.getModel();
        daNpc_Bms1_c* i_this = (daNpc_Bms1_c*)model->getUserArea();
        J3DJoint* joint = (J3DJoint*)node;
        int jntNo = joint->getJntNo();
        if (i_this != NULL) {
            MTXCopy(model->getAnmMtx(jntNo), *calc_mtx);
            if (jntNo == i_this->getHeadJntNum()) {
                cXyz offset(0.0f, 0.0f, 0.0f);
                cMtx_YrotM(*calc_mtx, -(i_this->getHead_y() + i_this->mHeadAnm.field_0x00.y));
                cMtx_ZrotM(*calc_mtx, -(i_this->getHead_x() + i_this->mHeadAnm.field_0x00.x));
                cXyz pos;
                MtxPosition(&offset, &pos);
                i_this->setAttentionBasePos(pos);
                offset.set(28.0f, -20.0f, 0.0f); // (the original's @4260 is 28.0f)
                MtxPosition(&offset, &pos);
                i_this->setEyePos(pos);
            } else if (jntNo == i_this->getBackboneJntNum()) {
                cMtx_XrotM(*calc_mtx, i_this->getBackbone_y());
                cMtx_ZrotM(*calc_mtx, i_this->getBackbone_x());
            }
            cMtx_copy(*calc_mtx, J3DSys::mCurrentMtx);
            model->setAnmMtx(jntNo, *calc_mtx);
        }
    }
    return TRUE;
}

// Simple spring simulation for one hair braid: the joint is rotated (quaternion) so that its tip
// follows a damped point, and it stretches with the tip's speed.
static void daNpc_Bms1_hairCalc(J3DModel* model, int jntNo, cXyz& scale, f32& stretch, bool stretchX,
                                cXyz& tipPos, cXyz& tipVel, Quaternion& quat)
{
    static cXyz zero(cXyz::Zero);
    static cXyz offset_top(40.0f, 0.0f, 0.0f); // (the original loads @4187 = 40.0f)
    daNpc_Bms1_childHIO_c& hio = l_HIO.mChild[0];

    mDoMtx_stack_c::copy(model->getAnmMtx(jntNo));
    if (stretchX) {
        mDoMtx_stack_c::scaleM(scale.x * stretch, scale.y, scale.z);
    } else {
        mDoMtx_stack_c::scaleM(scale.x, scale.y * stretch, scale.z);
    }

    Mtx mtx;
    cMtx_copy(mDoMtx_stack_c::get(), mtx);
    cXyz trans(mtx[0][3], mtx[1][3], mtx[2][3]);
    mtx[0][3] = mtx[1][3] = mtx[2][3] = 0.0f;
    mDoMtx_stack_c::transS(trans);
    mDoMtx_stack_c::quatM(&quat);
    mDoMtx_stack_c::concat(mtx);

    cXyz top;
    cXyz base;
    mDoMtx_stack_c::multVec(&offset_top, &top);
    mDoMtx_stack_c::multVec(&zero, &base);
    model->setAnmMtx(jntNo, mDoMtx_stack_c::get());

    if (tipPos.isZero()) {
        tipPos = top;
    }
    cXyz accel = (top - tipPos) * hio.mHairSpring;
    VECAdd(&tipVel, &accel, &tipVel);
    VECScale(&tipVel, &tipVel, hio.mHairDamping);
    VECAdd(&tipPos, &tipVel, &tipPos);

    cXyz target = tipPos;
    VECSubtract(&top, &base, &top);
    VECSubtract(&target, &base, &target);
    Quaternion rot;
    daObj::quat_rotVec(&rot, top, target);
    C_QUATSlerp(&quat, &rot, &quat, hio.mHairSlerp);

    stretch = 1.0f - hio.mHairStretch * VECDotProduct(&target, &tipVel);
    stretch = cLib_minMaxLimit(stretch, 0.5f, 1.5f);
}

/* 000004C4-00000A00       .text nodeCallBack_BmsHead__FP7J3DNodei */
static BOOL nodeCallBack_BmsHead(J3DNode* node, int calcTiming) {
    if (calcTiming == J3DNodeCBCalcTiming_In) {
        J3DModel* model = j3dSys.getModel();
        daNpc_Bms1_c* i_this = (daNpc_Bms1_c*)model->getUserArea();
        J3DJoint* joint = (J3DJoint*)node;
        int jntNo = joint->getJntNo();
        if (i_this != NULL) {
            if (jntNo == i_this->getHairLJntNum()) {
                daNpc_Bms1_hairCalc(model, jntNo, i_this->mHairLScale, i_this->mHairLStretch, true,
                                    i_this->mHairLPos, i_this->mHairLVel, i_this->mHairLQuat);
            } else if (jntNo == i_this->getHairRJntNum()) {
                daNpc_Bms1_hairCalc(model, jntNo, i_this->mHairRScale, i_this->mHairRStretch, false,
                                    i_this->mHairRPos, i_this->mHairRVel, i_this->mHairRQuat);
            }
        }
    }
    return TRUE;
}

/* 00000A00-00000C4C       .text set_mtx__12daNpc_Bms1_cFv */
void daNpc_Bms1_c::set_mtx() {
    J3DModel* model = mpMorf->getModel();
    if (mType == 0) {
        // Sitting on top of the barrel.
        cXyz offset(0.0f, 100.0f, 35.0f);
        mDoMtx_stack_c::transS(current.pos);
        mDoMtx_stack_c::YrotM(current.angle.y);
        mDoMtx_stack_c::transM(offset.x, offset.y, offset.z);
    } else {
        mDoMtx_stack_c::transS(current.pos);
        mDoMtx_stack_c::YrotM(current.angle.y);
    }
    model->setBaseTRMtx(mDoMtx_stack_c::get());

    mDoMtx_stack_c::copy(model->getAnmMtx(m_head_jnt_num));
    mpHeadModel->setBaseTRMtx(mDoMtx_stack_c::get());
    if (mType == 1) {
        mDoMtx_stack_c::copy(model->getAnmMtx(m_head_jnt_num));
        mpEyeModel->setBaseTRMtx(mDoMtx_stack_c::get());
        mDoMtx_stack_c::copy(model->getAnmMtx(m_head_jnt_num));
        mpMaskModel->setBaseTRMtx(mDoMtx_stack_c::get());
    } else if (dComIfGs_isEventBit(dSv_event_flag_c::ENDLESS_NIGHT)) {
        mDoMtx_stack_c::copy(model->getAnmMtx(m_head_jnt_num));
        mpEyeModel->setBaseTRMtx(mDoMtx_stack_c::get());
    }

    if (mpLowModel != NULL) {
        mDoMtx_stack_c::copy(model->getAnmMtx(m_leg_jnt_num));
        mpLowModel->setBaseTRMtx(mDoMtx_stack_c::get());
    }
    if (mpTaruModel != NULL) {
        mDoMtx_stack_c::transS(current.pos);
        mpTaruModel->setBaseTRMtx(mDoMtx_stack_c::get());
    }
}

/* 00000C4C-00000D54       .text initTexPatternAnm__12daNpc_Bms1_cFb */
BOOL daNpc_Bms1_c::initTexPatternAnm(bool i_modify) {
    J3DModelData* modelData = mpHeadModel->getModelData();
    m_head_tex_pattern = (J3DAnmTexPattern*)dComIfG_getObjectRes(m_arcname, l_btp_ix_tbl[mTexAnmIdx]);
    JUT_ASSERT(0x23E, m_head_tex_pattern != NULL);
    if (!mBtpAnm.init(modelData, m_head_tex_pattern, TRUE, J3DFrameCtrl::EMode_LOOP, 1.0f, 0, -1, i_modify, FALSE)) {
        return FALSE;
    }
    mBtpFrame = 0;
    mBlinkTimer = 0;
    return TRUE;
}

/* 00000D54-00000DE0       .text playTexPatternAnm__12daNpc_Bms1_cFv */
void daNpc_Bms1_c::playTexPatternAnm() {
    if (cLib_calcTimer(&mBlinkTimer) == 0) {
        if (mBtpFrame >= m_head_tex_pattern->getFrameMax()) {
            mBtpFrame -= m_head_tex_pattern->getFrameMax();
            mBlinkTimer = cM_rndF(100.0f) + 30.0f;
        } else {
            mBtpFrame++;
        }
    }
}

/* 00000DE0-00000E78       .text setAnm__12daNpc_Bms1_cFScf */
void daNpc_Bms1_c::setAnm(s8 index, f32 morf) {
    static int play_mode_tbl[] = {
        J3DFrameCtrl::EMode_LOOP,
        J3DFrameCtrl::EMode_LOOP,
        J3DFrameCtrl::EMode_LOOP,
        J3DFrameCtrl::EMode_LOOP,
        J3DFrameCtrl::EMode_LOOP,
        J3DFrameCtrl::EMode_LOOP,
        J3DFrameCtrl::EMode_LOOP,
    };
    static f32 morf_frame_tbl[] = {8.0f, 8.0f, 8.0f, 8.0f, 8.0f, 8.0f, 8.0f};
    static f32 play_speed_tbl[] = {1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f};

    if (morf < 0.0f) {
        morf = morf_frame_tbl[index];
    }
    if (index != mAnmIdx || mAnmIdx == -1) {
        mAnmIdx = index;
        dNpc_setAnm_2(mpMorf, play_mode_tbl[index], morf, play_speed_tbl[index], l_bck_ix_tbl[index], 0, m_arcname);
    }
}

/* 00000E78-00000EBC       .text setTexAnm__12daNpc_Bms1_cFSc */
void daNpc_Bms1_c::setTexAnm(s8 index) {
    if (mTexAnmIdx != index || mTexAnmIdx == -1) {
        mTexAnmIdx = index;
        initTexPatternAnm(true);
    }
}

/* 00000EBC-00001100       .text setAnmFromMsgTag__12daNpc_Bms1_cFv */
void daNpc_Bms1_c::setAnmFromMsgTag() {
    if (mType == 1) {
        return;
    }

    switch (dComIfGp_getMesgAnimeAttrInfo()) {
    case 0:
        setAnm(0, -1.0f);
        break;
    case 1:
        setAnm(1, -1.0f);
        break;
    case 2:
        setAnm(2, -1.0f);
        break;
    case 3:
        setAnm(3, -1.0f);
        break;
    case 4:
        setAnm(4, -1.0f);
        mAnmCount = 1;
        break;
    case 5:
        setAnm(5, -1.0f);
        mAnmCount = 3;
        break;
    case 6:
        setAnm(6, -1.0f);
        mAnmCount = 3;
        break;
    }

    if (mAnmIdx == 5) {
        if (mpMorf->checkFrame(mpMorf->getEndFrame() - 1.0f) && --mAnmCount <= 0) {
            setAnm(0, 13.0f);
        }
    } else if (mAnmIdx == 6) {
        if (mpMorf->checkFrame(mpMorf->getEndFrame() - 1.0f) && --mAnmCount <= 0) {
            setAnm(1, -1.0f);
        }
    } else if (mAnmIdx == 4) {
        if (mpMorf->checkFrame(mpMorf->getEndFrame() - 1.0f) && --mAnmCount <= 0) {
            setAnm(1, -1.0f);
        }
    }
    dComIfGp_setMesgAnimeAttrInfo(0xFF);
}

/* 00001100-000011D8       .text chkAttention__12daNpc_Bms1_cF4cXyzs */
BOOL daNpc_Bms1_c::chkAttention(cXyz pos, s16) {
    fopAc_ac_c* player = dComIfGp_getPlayer(0);
    f32 maxDist = l_HIO.mChild[0].mNpc.mMaxAttnDistXZ;
    cXyz diff = player->current.pos - pos;
    cXyz front(cM_ssin(current.angle.y), 0.0f, cM_scos(current.angle.y));
    return maxDist > front.inprod(diff);
}

/* 000011D8-00001278       .text eventOrder__12daNpc_Bms1_cFv */
void daNpc_Bms1_c::eventOrder() {
    if (mOrder == 4) {
        fopAcM_orderOtherEvent2(this, (char*)"BMS_LAND_DEMO", dEvtFlag_NOPARTNER_e);
    } else if (mOrder == 3) {
        fopAcM_orderOtherEvent2(this, (char*)"BMS_GET_DEMO", dEvtFlag_NOPARTNER_e);
    } else if (mOrder == 1 || mOrder == 2) {
        eventInfo.onCondition(dEvtCnd_CANTALK_e);
        if (mOrder == 1) {
            fopAcM_orderSpeakEvent(this);
        }
    }
}

/* 00001278-000014AC       .text checkOrder__12daNpc_Bms1_cFv */
void daNpc_Bms1_c::checkOrder() {
    if (eventInfo.checkCommandDemoAccrpt()) {
        if (mOrder == 4) {
            mOrder = 0;
            mShopCam.Reset();
            setAction(&daNpc_Bms1_c::event_action, NULL);
        } else if (mOrder == 3) {
            mOrder = 0;
            mShopCam.Reset();
            setAction(&daNpc_Bms1_c::getdemo_action, NULL);
        }
    } else if (eventInfo.checkCommandTalk()) {
        if (mOrder == 1 || mOrder == 2) {
            mOrder = 0;
            mTalking = 1;
            talkInit();
            mShopCam.shop_cam_action_init();
            cXyz pos(-70.0f, 0.0f, 150.0f);
            daPy_getPlayerActorClass()->setPlayerPosAndAngle(&pos, -0x7000);
        }
    } else {
        mShopCam.Save();
    }
}

/* 000014AC-000017FC       .text next_msgStatus__12daNpc_Bms1_cFPUl */
u16 daNpc_Bms1_c::next_msgStatus(u32* pMsgNo) {
    u16 msgStatus = fopMsgStts_MSG_CONTINUES_e;
    u32 msgNo = *pMsgNo;

    switch (msgNo) {
    case 0x2775:
    case 0x2777:
    case 0x2780:
    case 0x2782:
        *pMsgNo += 1;
        break;
    case 0x2784:
        *pMsgNo = 0x2786;
        break;
    case 0x2776:
        if (CPad_CHECK_TRIG_B(0)) {
            *pMsgNo = 0x2779;
        } else {
            dComIfGp_setDoStatusForce(dActStts_CHOOSE_e);
            dComIfGp_setAStatusForce(dActStts_CANCEL_e);
            msgStatus = fopMsgStts_MSG_DISPLAYED_e;
        }
        break;
    case 0x2783:
        if (CPad_CHECK_TRIG_B(0)) {
            *pMsgNo = 0x2787;
        } else {
            dComIfGp_setDoStatusForce(dActStts_CHOOSE_e);
            dComIfGp_setAStatusForce(dActStts_CANCEL_e);
            msgStatus = fopMsgStts_MSG_DISPLAYED_e;
        }
        break;
    case 0x277A:
    case 0x277B:
    case 0x277C:
        // Item description: B leaves, otherwise go on to the "buy?" question.
        if (CPad_CHECK_TRIG_B(0)) {
            *pMsgNo = 0x2779;
        } else {
            dComIfGp_setDoStatusForce(dActStts_CHOOSE_e);
            dComIfGp_setAStatusForce(dActStts_CANCEL_e);
            *pMsgNo += 3;
        }
        break;
    case 0x2788:
    case 0x2789:
    case 0x278A:
        if (CPad_CHECK_TRIG_B(0)) {
            *pMsgNo = 0x2787;
        } else {
            dComIfGp_setDoStatusForce(dActStts_CHOOSE_e);
            dComIfGp_setAStatusForce(dActStts_CANCEL_e);
            *pMsgNo += 3;
        }
        break;
    case 0x2778:
    case 0x2781:
        *pMsgNo = 0x2776;
        break;
    case 0x2786:
    case 0x278E:
    case 0x278F:
    case 0x2790:
        *pMsgNo = 0x2783;
        break;
    case 0x277D:
    case 0x277E:
    case 0x277F:
        if (dComIfGp_checkMesgCancelButton()) {
            *pMsgNo = msgNo - 3;
        } else if (l_msg->mSelectNum == 0) {
            *pMsgNo = 0x2780;
        } else {
            *pMsgNo -= 3;
        }
        break;
    case 0x278B:
    case 0x278C:
    case 0x278D:
        if (dComIfGp_checkMesgCancelButton()) {
            *pMsgNo = msgNo - 3;
        } else if (l_msg->mSelectNum == 0) {
            s16 price = dComIfGp_getMessageRupee();
            u8 error = dShop_BoughtErrorStatus(&mShopItems, 0, price);
            if (error & Shop_BuyCond_RUPEES_e) {
                *pMsgNo = 0x278E;
            } else if (error & Shop_BuyCond_MAXIMUM_e) {
                *pMsgNo = 0x278F;
            } else {
                fopAcM_seStart(this, JA_SE_SHOP_BOUGHT, 0);
                mShopItems.hideSelectItem();
                mBoughtItemNo = mShopItems.getSelectItemNo();
                dComIfGp_setItemRupeeCount(-price);
                if (!checkItemGet(mShopItems.getSelectItemNo(), TRUE)) {
                    // New item: hand it over with the get-item demo.
                    mOrder = 3;
                    msgStatus = fopMsgStts_MSG_ENDS_e;
                } else {
                    execItemGet(mShopItems.getSelectItemNo());
                    *pMsgNo = 0x2790;
                }
            }
        } else {
            *pMsgNo -= 3;
        }
        break;
    default:
        msgStatus = fopMsgStts_MSG_ENDS_e;
        break;
    }
    return msgStatus;
}

/* 000017FC-00001860       .text getMsg__12daNpc_Bms1_cFv */
u32 daNpc_Bms1_c::getMsg() {
    u32 msgNo;
    if (mNextMsgNo != 0) {
        msgNo = mNextMsgNo;
        mNextMsgNo = 0;
    } else if (!dComIfGs_isEventBit(dSv_event_flag_c::ENDLESS_NIGHT)) {
        msgNo = 0x2775;
    } else {
        msgNo = 0x2782;
    }
    return msgNo;
}

/* 00001860-0000191C       .text setCollision__12daNpc_Bms1_cFv */
void daNpc_Bms1_c::setCollision() {
    cXyz offset(0.0f, 0.0f, 0.0f);
    offset.z = -16.0f;
    MtxTrans(current.pos.x, current.pos.y, current.pos.z, 0);
    cMtx_YrotM(*calc_mtx, mInitAngle.y);
    cXyz center;
    MtxPosition(&offset, &center);
    mCyl.SetC(center);
    mCyl.SetR(46.0f);
    mCyl.SetH(130.0f);
    dComIfG_Ccsp()->Set(&mCyl);
}

/* 0000191C-00001928       .text talkInit__12daNpc_Bms1_cFv */
void daNpc_Bms1_c::talkInit() {
    mTalkState = 0;
}

/* 00001928-00001A34       .text normal_talk__12daNpc_Bms1_cFv */
u16 daNpc_Bms1_c::normal_talk() {
    u16 status = l_msg->mStatus;
    if (status == fopMsgStts_MSG_DISPLAYED_e) {
        l_msg->mStatus = next_msgStatus(&mMsgNo);
        if (l_msg->mStatus == fopMsgStts_MSG_CONTINUES_e) {
            fopMsgM_messageSet(mMsgNo);
        }
    } else if (status == fopMsgStts_BOX_CLOSED_e) {
        l_msg->mStatus = fopMsgStts_MSG_DESTROYED_e;
    } else if (status == fopMsgStts_MSG_PREPARING_e) {
        fopMsgM_demoMsgFlagOn();
    }

    cXyz zoomPos = mShopCam.getItemZoomPos(100.0f);
    mShopItems.Item_ZoomUp(zoomPos);
    mpShopCursor->hide();
    if (dComIfGp_checkMesgSendButton()) {
        mMsgNo = l_msg->mMsgNo;
    }
    return status;
}

/* 00001A34-00001B88       .text shop_talk__12daNpc_Bms1_cFv */
u16 daNpc_Bms1_c::shop_talk() {
    mpShopCursor->show();
    if (dShop_now_triggercheck(l_msg, &mStick, &mShopItems, &mMsgNo, NULL, NULL)) {
        mShopTrigger = 1;
        mShopMsgNo = 0;
        if (mShopItems.mSelectedItemIdx >= 0 && !checkItemGet(dItemNo_PEARL_NAYRU_e, TRUE)) {
            mHeadAnm.swing_vertical_init(1, 0x1800, 0x1000, 1);
        }
    }

    u16 status = l_msg->mStatus;
    if (status == fopMsgStts_MSG_DISPLAYED_e || status == fopMsgStts_MSG_CONTINUES_e) {
        if (mShopTrigger) {
            mShopTrigger = 0;
        } else {
            mShopMsgNo = mMsgNo;
            l_msg->mStatus = next_msgStatus(&mShopMsgNo);
            if (l_msg->mStatus == fopMsgStts_MSG_CONTINUES_e) {
                fopMsgM_messageSet(mShopMsgNo);
            }
        }
    } else if (status == fopMsgStts_BOX_CLOSED_e) {
        l_msg->mStatus = fopMsgStts_MSG_DESTROYED_e;
        mShopItems.mSelectedItemIdx = -1;
    } else if (status == fopMsgStts_MSG_PREPARING_e) {
        fopMsgM_demoMsgFlagOn();
    }
    return status;
}

/* 00001B88-00001D68       .text talk__12daNpc_Bms1_cFv */
u16 daNpc_Bms1_c::talk() {
    u16 status = 0xFF;
    if (mTalkState == 0) {
        l_msgId = fpcM_ERROR_PROCESS_ID_e;
        l_msg = NULL;
        mMsgNo = getMsg();
        mShopMsgNo = 0;
        mTalkState = 1;
        mBoughtItemNo = 0xFF;
    } else if (mTalkState != -1) {
        if (l_msgId == fpcM_ERROR_PROCESS_ID_e) {
            l_msgId = fopMsgM_messageSet(mMsgNo, this);
        } else if (l_msg == NULL) {
            l_msg = fopMsgM_SearchByID(l_msgId);
            if (l_msg != NULL) {
                if (!daNpc_Bms1_shopStickMoveMsgCheck(mMsgNo)) {
                    mTalkState = 2;
                } else {
                    mTalkState = 3;
                }
            }
        } else {
            setAnmFromMsgTag();
            switch (mTalkState) {
            case 2:
                status = normal_talk();
                break;
            case 3:
                status = shop_talk();
                break;
            }

            if (dComIfGp_checkMesgSendButton()) {
                mMsgNo = l_msg->mMsgNo;
                if (!daNpc_Bms1_shopStickMoveMsgCheck(mMsgNo)) {
                    if (!daNpc_Bms1_shopMsgCheck(mMsgNo)) {
                        mShopItems.mSelectedItemIdx = -1;
                        mShopItems.showItem();
                    }
                    mTalkState = 2;
                } else {
                    if (mMsgNo == 0x2776 || mMsgNo == 0x2783) {
                        mShopItems.mSelectedItemIdx = -1;
                        mShopItems.showItem();
                    }
                    mTalkState = 3;
                }
            }
        }
    }
    mShopCam.m54 = mShopItems.mSelectedItemIdx;
    return status;
}

/* 00001D68-00002104       .text CreateInit__12daNpc_Bms1_cFv */
BOOL daNpc_Bms1_c::CreateInit() {
    mInitAngle = current.angle;
    attention_info.flags = fopAc_Attn_LOCKON_TALK_e | fopAc_Attn_ACTION_SPEAK_e;
    attention_info.distances[fopAc_Attn_TYPE_TALK_e] = 0xAD;
    attention_info.distances[fopAc_Attn_TYPE_SPEAK_e] = 0xAD;
    gravity = -30.0f;

    switch (mType) {
    case 0:
        setAction(&daNpc_Bms1_c::wait_action, NULL);
        break;
    case 1:
        setAction(&daNpc_Bms1_c::wait_action, NULL);
        break;
    }

    mAttentionBasePos = current.pos;
    mStts.Init(0xFF, 0xFF, this);
    mCyl.Set(l_cyl_src);
    mCyl.SetStts(&mStts);
    field_0x8A2 = 0;
    mShopTrigger = 0;
    mNextMsgNo = 0;
    mBoughtItemNo = 0xFF;

    int shopIdx = (checkItemGet(dItemNo_PEARL_NAYRU_e, TRUE) != 0) + 1;
    if (mType == 1) {
        mHairLScale.set(1.2f, 0.9f, 0.9f);
        mHairRScale.set(0.7f, 0.6f, 0.6f);
    } else if (checkItemGet(dItemNo_PEARL_NAYRU_e, TRUE)) {
        mHairLScale.set(0.4f, 0.4f, 0.4f);
        mHairRScale.set(0.4f, 0.4f, 0.4f);
    } else {
        mHairLScale.set(1.2f, 0.9f, 0.9f);
        mHairRScale.set(0.7f, 0.6f, 0.6f);
    }
    mHairLStretch = 1.0f;
    mHairRStretch = 1.0f;
    mHairLQuat = ZeroQuat;
    mHairRQuat = ZeroQuat;

    mShopCam.setCamDataIdx(shopIdx);
    mShopItems.setItemDataIdx(shopIdx);
    mShopCam.setCamAction(NULL);
    mShopItems.setItemSetDataList();
    mShopItems.createItem(3, current.roomNo);

    mDemoActive = 0;
    mPlayerGroundY = current.pos.y;
    mEventCut.setActorInfo((char*)"Bms1", this);
    mEventCut.setJntCtrlPtr(&mJntCtrl);
    mpMorf->calc();
    set_mtx();
    return TRUE;
}

/* 00002104-00002144       .text setAttention__12daNpc_Bms1_cFb */
void daNpc_Bms1_c::setAttention(bool i_force) {
    if (i_force || mAttnSetCount < 2) {
        attention_info.position.set(mAttentionBasePos.x,
                                    mAttentionBasePos.y + l_HIO.mChild[0].mNpc.mAttnYOffset,
                                    mAttentionBasePos.z);
    }
}

/* 00002144-000021F4       .text checkPlayerLanding__12daNpc_Bms1_cFv */
BOOL daNpc_Bms1_c::checkPlayerLanding() {
    daPy_py_c* player = daPy_getPlayerActorClass();
    f32 playerY = player->current.pos.y;
    BOOL landed = FALSE;
    // The player dropped from high up (onto the shop counter).
    if (mPlayerGroundY - playerY > 200.0f && player->checkPlayerFly() == 0) {
        landed = TRUE;
    }
    if (player->checkPlayerFly() == 0) {
        mPlayerGroundY = playerY;
    }
    return landed;
}

/* 000021F4-00002424       .text lookBack__12daNpc_Bms1_cFv */
void daNpc_Bms1_c::lookBack() {
    cXyz srcPos(0.0f, 0.0f, 0.0f);
    cXyz dstPos;
    cXyz* pDstPos = NULL;
    s16 desiredYRot = current.angle.y;

    switch (mMode) {
    case 1:
        if (mHasAttention) {
            dstPos = dNpc_playerEyePos(l_HIO.mChild[0].mNpc.m04);
            pDstPos = &dstPos;
            srcPos = current.pos;
            srcPos.y = eyePos.y;
        } else {
            pDstPos = NULL;
        }
        break;
    case 2:
        if (mShopItems.mSelectedItemIdx == -1) {
            dstPos = mShopCam.getItemZoomPos(100.0f);
        } else {
            cXyz basePos = mShopItems.getSelectItemBasePos();
            dstPos = mShopItems.getSelectItemPos();
            mpShopCursor->setPos(basePos);
            daNpc_Bms1_childHIO_c& hio = l_HIO.mChild[0];
            mpShopCursor->setScale(hio.mCursorScale0, hio.mCursorScale1, hio.mCursorScale2, hio.mCursorScale3,
                                   hio.mCursorScale4);
            mpShopCursor->anm_play();
        }
        pDstPos = &dstPos;
        srcPos = current.pos;
        srcPos.y = eyePos.y;
        break;
    }

    if (mJntCtrl.trnChk()) {
        cLib_addCalcAngleS2(&mLookAtMaxVel, l_HIO.mChild[0].mNpc.mMaxHeadTurnVel, 4, 0x800);
    } else {
        mLookAtMaxVel = 0;
    }
    mJntCtrl.lookAtTarget(&current.angle.y, pDstPos, srcPos, desiredYRot, mLookAtMaxVel, true);
}

/* 00002424-0000249C       .text wait01__12daNpc_Bms1_cFv */
BOOL daNpc_Bms1_c::wait01() {
    if (mTalking) {
        mPrevMode = mMode;
        mMode = 2;
    } else if (mHasAttention) {
        if (mType == 1) {
            mOrder = 0;
        } else {
            mOrder = 2;
        }
    }
    return mpMorf->isMorf();
}

/* 0000249C-00002590       .text talk01__12daNpc_Bms1_cFv */
BOOL daNpc_Bms1_c::talk01() {
    u16 status = talk();
    if (status == fopMsgStts_BOX_CLOSED_e) {
        daPy_py_c* player = daPy_getPlayerActorClass();
        mMode = mPrevMode;
        dComIfGp_event_reset();
        mShopCam.Reset();
        player->offPlayerNoDraw();
        mTalking = 0;
    } else if (daNpc_Bms1_shopMsgCheck(mMsgNo) && status == fopMsgStts_SELECT_2_e) {
        if (mShopItems.getSelectItemBuyMsg() == mMsgNo) {
            dComIfGp_setDoStatusForce(dActStts_CHOOSE_e);
            dComIfGp_setAStatusForce(dActStts_CANCEL_e);
        }
    }
    return mpMorf->isMorf();
}

/* 00002590-00002764       .text getdemo_action__12daNpc_Bms1_cFPv */
BOOL daNpc_Bms1_c::getdemo_action(void*) {
    int staffIdx = dComIfGp_evmng_getMyStaffId("Bms1");
    if (mActionStatus == ACTION_STARTING) {
        daPy_getPlayerActorClass()->offPlayerNoDraw();
        mMode = mPrevMode;
        mShopCam.Reset();
        fpc_ProcID itemId = fopAcM_createItemForPresentDemo(&current.pos, mShopItems.getSelectItemNo(), 0, -1,
                                                            current.roomNo);
        if (itemId != fpcM_ERROR_PROCESS_ID_e) {
            dComIfGp_event_setItemPartnerId(itemId);
        }
        dComIfGp_evmng_cutEnd(staffIdx);
        mActionStatus++;
    } else if (mActionStatus != ACTION_ENDING) {
        fopMsgM_demoMsgFlagOn();
        dComIfGp_evmng_cutEnd(staffIdx);
        if (dComIfGp_evmng_endCheck("BMS_GET_DEMO")) {
            mOrder = 1;
            dComIfGp_event_reset();
            mNextMsgNo = 0x2790;
            setAction(&daNpc_Bms1_c::wait_action, NULL);
        }
    }
    return TRUE;
}

/* 00002764-00002918       .text wait_action__12daNpc_Bms1_cFPv */
BOOL daNpc_Bms1_c::wait_action(void*) {
    if (mActionStatus == ACTION_STARTING) {
        mMode = 1;
        mActionStatus++;
    } else if (mActionStatus != ACTION_ENDING) {
        mHasAttention = chkAttention(current.pos, current.angle.y + getHead_y() + getBackbone_y());
        if (mType == 1 && mpMorf->checkFrame(mpMorf->getEndFrame() - 1.0f) && cLib_calcTimer(&mAnmCount) == 0) {
            mAnmCount = 3;
            fopAcM_seStart(this, JA_SE_CV_BO_STRUGGLE, 0);
        }

        switch (mMode) {
        case 1:
            wait01();
            break;
        case 2:
            talk01();
            break;
        }

        lookBack();
        if (checkPlayerLanding() && mType != 1) {
            mOrder = 4;
        }
        setAttention(true);
    }
    return TRUE;
}

/* 00002918-00002A98       .text event_action__12daNpc_Bms1_cFPv */
BOOL daNpc_Bms1_c::event_action(void*) {
    if (mActionStatus == ACTION_STARTING) {
        if (mType != 1) {
            if (dComIfGs_isEventBit(dSv_event_flag_c::ENDLESS_NIGHT)) {
                setAnm(1, -1.0f);
            } else {
                setAnm(0, -1.0f);
            }
        }
        mActionStatus++;
    } else if (mActionStatus != ACTION_ENDING) {
        privateCut();
        if (dComIfGp_evmng_endCheck("BMS_LAND_DEMO")) {
            mOrder = 0;
            dComIfGp_event_reset();
            setAction(&daNpc_Bms1_c::wait_action, NULL);
        }
    }
    return TRUE;
}

/* 00002A98-00002B94       .text evn_talk_init__12daNpc_Bms1_cFi */
BOOL daNpc_Bms1_c::evn_talk_init(int staffIdx) {
    int* pMsgNo = dComIfGp_evmng_getMyIntegerP(staffIdx, (char*)"MsgNo");
    int* pEndMsgNo = dComIfGp_evmng_getMyIntegerP(staffIdx, (char*)"EndMsgNo");
    l_msgId = fpcM_ERROR_PROCESS_ID_e;
    l_msg = NULL;
    if (pMsgNo != NULL) {
        mMsgNo = *pMsgNo;
        if (mMsgNo == 0x2791 && dComIfGs_isEventBit(dSv_event_flag_c::ENDLESS_NIGHT)) {
            mMsgNo = 0x2792;
        }
    } else {
        mMsgNo = 0;
    }
    if (pEndMsgNo != NULL) {
        mEndMsgNo = *pEndMsgNo;
    } else {
        mEndMsgNo = 0;
    }
    return TRUE;
}

/* 00002B94-00002BFC       .text evn_continue_talk_init__12daNpc_Bms1_cFi */
BOOL daNpc_Bms1_c::evn_continue_talk_init(int staffIdx) {
    int* pEndMsgNo = dComIfGp_evmng_getMyIntegerP(staffIdx, (char*)"EndMsgNo");
    if (pEndMsgNo != NULL) {
        mEndMsgNo = *pEndMsgNo;
    } else {
        mEndMsgNo = 0;
    }
    return TRUE;
}

/* 00002BFC-00002DD8       .text evn_talk__12daNpc_Bms1_cFv */
BOOL daNpc_Bms1_c::evn_talk() {
    if (l_msgId == fpcM_ERROR_PROCESS_ID_e) {
        l_msgId = fopMsgM_messageSet(mMsgNo, &eyePos);
    } else if (l_msg == NULL) {
        l_msg = fopMsgM_SearchByID(l_msgId);
        fopMsgM_demoMsgFlagOn();
    } else {
        setAnmFromMsgTag();
        u16 status = l_msg->mStatus;
        if (status == fopMsgStts_MSG_DISPLAYED_e) {
            l_msg->mStatus = next_msgStatus(&mMsgNo);
            if (l_msg->mStatus == fopMsgStts_MSG_CONTINUES_e) {
                fopMsgM_messageSet(mMsgNo);
            }
        } else if (status == fopMsgStts_BOX_CLOSED_e) {
            // Leftover from the Beedle shop code (beast item trades); never used by these messages.
            if (mMsgNo == 0x1DCA) {
                int beastIdx;
                s16 num;
                if (mBeastItemNo == 0x49) {
                    beastIdx = 4;
                    num = -10;
                } else if (mBeastItemNo == 0x4A) {
                    beastIdx = 5;
                    num = -20;
                } else {
                    beastIdx = 6;
                    num = -30;
                }
                dComIfGp_setItemBeastNumCount(beastIdx, num);
            } else if (mMsgNo == 0x1DC4) {
                int beastIdx;
                if (mBeastItemNo == 0x49) {
                    beastIdx = 4;
                } else if (mBeastItemNo == 0x4A) {
                    beastIdx = 5;
                } else {
                    beastIdx = 6;
                }
                dComIfGp_setItemBeastNumCount(beastIdx, -10);
            }
            l_msg->mStatus = fopMsgStts_MSG_DESTROYED_e;
            l_msg = NULL;
            l_msgId = fpcM_ERROR_PROCESS_ID_e;
            return TRUE;
        } else if (status == fopMsgStts_BOX_OPENING_e || status == fopMsgStts_MSG_TYPING_e) {
            if (mMsgNo == mEndMsgNo) {
                mEndMsgNo = 0;
                return TRUE;
            }
        }
    }
    return FALSE;
}

/* 00002DD8-00002E30       .text evn_viblation_init__12daNpc_Bms1_cFi */
BOOL daNpc_Bms1_c::evn_viblation_init(int) {
    dComIfGp_getVibration().StartShock(5, -0x11, cXyz(0.0f, 1.0f, 0.0f));
    return TRUE;
}

/* 00002E30-00002E68       .text evn_head_swing_init__12daNpc_Bms1_cFi */
BOOL daNpc_Bms1_c::evn_head_swing_init(int) {
    mHeadAnm.swing_vertical_init(1, 0x1800, 0x1000, 1);
    return TRUE;
}

/* 00002E68-00002FBC       .text privateCut__12daNpc_Bms1_cFv */
BOOL daNpc_Bms1_c::privateCut() {
    static char* cut_name_tbl[] = {
        "TALKMSG",
        "CONTINUE_TALK",
        "VIBLATE",
        "HEADSWING",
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
                evn_talk_init(staffIdx);
                break;
            case 1:
                evn_continue_talk_init(staffIdx);
                break;
            case 2:
                evn_viblation_init(staffIdx);
                break;
            case 3:
                evn_head_swing_init(staffIdx);
                break;
            }
        }

        BOOL end;
        switch (actIdx) {
        case 0:
        case 1:
            end = evn_talk();
            break;
        default:
            end = TRUE;
            break;
        }
        if (end) {
            dComIfGp_evmng_cutEnd(staffIdx);
        }
    }
    return TRUE;
}

/* 00002FBC-000030A4       .text demo_move__12daNpc_Bms1_cFv */
BOOL daNpc_Bms1_c::demo_move() {
    dDemo_actor_c* demoActor = dComIfGp_demo_getActor(demoActorID);
    if (demoActor == NULL) {
        if (mDemoActive == 1) {
            demo_end_init();
        }
        return FALSE;
    }

    mDemoActive = 1;
    J3DAnmTexPattern* btp = demoActor->getP_BtpData(m_arcname);
    if (btp != NULL) {
        mBtpAnm.init(mpHeadModel->getModelData(), btp, TRUE, J3DFrameCtrl::EMode_LOOP, 1.0f, 0, -1, true, FALSE);
    }
    dDemo_setDemoData(this, 0x6A, mpMorf, m_arcname);
    return TRUE;
}

/* 000030A4-000030B0       .text demo_end_init__12daNpc_Bms1_cFv */
void daNpc_Bms1_c::demo_end_init() {
    mDemoActive = 0;
}

/* 000030B0-00003314       .text _draw__12daNpc_Bms1_cFv */
BOOL daNpc_Bms1_c::_draw() {
    J3DModel* model = mpMorf->getModel();
    J3DModelData* headModelData = mpHeadModel->getModelData();

    g_env_light.settingTevStruct(TEV_TYPE_ACTOR, &current.pos, &tevStr);
    g_env_light.setLightTevColorType(model, &tevStr);
    mBtpAnm.entry(headModelData, mBtpFrame);
    g_env_light.setLightTevColorType(mpHeadModel, &tevStr);
    mpMorf->entryDL();
    mDoExt_modelUpdateDL(mpHeadModel);

    if (mType == 1) {
        g_env_light.setLightTevColorType(mpEyeModel, &tevStr);
        mDoExt_modelUpdateDL(mpEyeModel);
        g_env_light.setLightTevColorType(mpMaskModel, &tevStr);
        mDoExt_modelUpdateDL(mpMaskModel);
    } else if (dComIfGs_isEventBit(dSv_event_flag_c::ENDLESS_NIGHT)) {
        g_env_light.setLightTevColorType(mpEyeModel, &tevStr);
        mDoExt_modelUpdateDL(mpEyeModel);
    }
    if (mpLowModel != NULL) {
        g_env_light.setLightTevColorType(mpLowModel, &tevStr);
        mDoExt_modelUpdateDL(mpLowModel);
    }
    if (mpTaruModel != NULL) {
        g_env_light.setLightTevColorType(mpTaruModel, &tevStr);
        mDoExt_modelUpdateDL(mpTaruModel);
    }
    mBtpAnm.remove(headModelData);

    cXyz shadowPos(current.pos.x, current.pos.y + 130.0f, current.pos.z);
    mShadowId = dComIfGd_setShadow(mShadowId, 1, mpMorf->getModel(), &shadowPos, 800.0f, 20.0f, current.pos.y,
                                   mAcch.GetGroundH(), mAcch.m_gnd, &tevStr);
    if (mShadowId != 0) {
        dComIfGd_addRealShadow(mShadowId, mpHeadModel);
    }

    if (mShopItems.mSelectedItemIdx >= 0) {
        mpShopCursor->draw();
    }

    cXyz snapPos = current.pos;
    if (mType == 1) {
        snapPos.y -= 90.0f;
    }
    dSnap_RegistFig(DSNAP_TYPE_UNK5C, this, snapPos, current.angle.y, 1.0f, 1.0f, 1.0f);
    return TRUE;
}

/* 00003314-00003474       .text _execute__12daNpc_Bms1_cFv */
BOOL daNpc_Bms1_c::_execute() {
    dNpc_HIO_c& npcHIO = l_HIO.mChild[0].mNpc;
    mJntCtrl.setParam(npcHIO.mMaxBackboneX, npcHIO.mMaxBackboneY, npcHIO.mMinBackboneX, npcHIO.mMinBackboneY,
                      npcHIO.mMaxHeadX, npcHIO.mMaxHeadY, npcHIO.mMinHeadX, npcHIO.mMinHeadY,
                      npcHIO.mMaxTurnStep);
    playTexPatternAnm();
    mAnmLooped = mpMorf->play(&eyePos, 0, 0);
    mpMorf->calc();
    if (mpMorf->getFrame() < mPrevFrame) {
        mAnmLooped = 1;
    }
    mPrevFrame = mpMorf->getFrame();

    if (!demo_move()) {
        checkOrder();
        (this->*mCurrActionFunc)(NULL);
        mShopCam.move();
        mShopItems.Item_Move();
        eventOrder();
    }

    mHeadAnm.move();
    fopAcM_posMoveF(this, mStts.GetCCMoveP());
    mAcch.CrrPos(*dComIfG_Bgsp());
    tevStr.mRoomNo = dComIfG_Bgsp()->GetRoomId(mAcch.m_gnd);
    tevStr.mEnvrIdxOverride = dComIfG_Bgsp()->GetPolyColor(mAcch.m_gnd);
    set_mtx();
    setCollision();
    return TRUE;
}

/* 00003474-00003514       .text _delete__12daNpc_Bms1_cFv */
BOOL daNpc_Bms1_c::_delete() {
    if (mNoResLoad == 1) {
        return TRUE;
    }
    dComIfG_resDelete(&mPhs, m_arcname);
    if (heap != NULL && mpMorf != NULL) {
        mpMorf->stopZelAnime();
    }
    if (l_HIO.mCount >= 0 && --l_HIO.mCount < 0) {
        mDoHIO_deleteChild(l_HIO.mNo);
    }
    return TRUE;
}

/* 00003514-00003534       .text CheckCreateHeap__FP10fopAc_ac_c */
static BOOL CheckCreateHeap(fopAc_ac_c* i_this) {
    return ((daNpc_Bms1_c*)i_this)->CreateHeap();
}

/* 00003534-00003718       .text _create__12daNpc_Bms1_cFv */
cPhs_State daNpc_Bms1_c::_create() {
    fopAcM_ct(this, daNpc_Bms1_c);

    // Type 0 is the daytime shopkeeper (sitting on the barrel), type 1 the one tied up during the endless night.
    mType = fopAcM_GetParam(this) >> 24;
    if (mType == 0) {
        if (dComIfGs_isEventBit(dSv_event_flag_c::ENDLESS_NIGHT) && !checkItemGet(dItemNo_PEARL_NAYRU_e, TRUE)) {
            mNoResLoad = 1;
            return cPhs_ERROR_e;
        }
        mNoResLoad = 0;
    } else {
        if (dComIfGs_isEventBit(dSv_event_flag_c::ENDLESS_NIGHT) && !checkItemGet(dItemNo_PEARL_NAYRU_e, TRUE)) {
            mNoResLoad = 0;
        } else {
            mNoResLoad = 1;
            return cPhs_ERROR_e;
        }
    }

    cPhs_State state = dComIfG_resLoad(&mPhs, m_arcname);
    if (state == cPhs_COMPLEATE_e) {
        if (mType == 0) {
            mType = 0;
        } else {
            mType = 1;
        }
        if (!fopAcM_entrySolidHeap(this, CheckCreateHeap, 0x18000)) {
            return cPhs_ERROR_e;
        }
        fopAcM_SetMtx(this, mpMorf->getModel()->getBaseTRMtx());
        if (l_HIO.mCount < 0) {
            l_HIO.mNo = mDoHIO_createChild("ボム屋店員", &l_HIO); // "Bomb shop clerk"
        }
        l_HIO.mCount++;
        if (!CreateInit()) {
            return cPhs_ERROR_e;
        }
    }
    return state;
}

/* 00003CE8-000043B8       .text CreateHeap__12daNpc_Bms1_cFv */
BOOL daNpc_Bms1_c::CreateHeap() {
    J3DModelData* modelData;
    J3DAnmTransform* bck;
    if (mType == 0) {
        modelData = (J3DModelData*)dComIfG_getObjectRes(m_arcname, dRes_INDEX_BMS_BDL_BY1_e);
        if (!checkItemGet(dItemNo_PEARL_NAYRU_e, TRUE)) {
            bck = (J3DAnmTransform*)dComIfG_getObjectRes(m_arcname, dRes_INDEX_BMS_BCK_BY1_WAIT01_e);
        } else {
            bck = (J3DAnmTransform*)dComIfG_getObjectRes(m_arcname, dRes_INDEX_BMS_BCK_BY1_WAIT02_e);
        }
    } else {
        modelData = (J3DModelData*)dComIfG_getObjectRes(m_arcname, dRes_INDEX_BMS_BDL_BY2_e);
        bck = (J3DAnmTransform*)dComIfG_getObjectRes(m_arcname, dRes_INDEX_BMS_BCK_BY2_WAIT00_e);
        mAnmCount = 3;
    }

    mpMorf = JKR_NEW mDoExt_McaMorf(modelData, NULL, NULL, bck, J3DFrameCtrl::EMode_LOOP, 1.0f, 0, -1, 1, NULL, 0,
                                0x11020203);
    if (mpMorf == NULL || mpMorf->getModel() == NULL) {
        mpMorf = NULL;
        return FALSE;
    }

    m_head_jnt_num = modelData->getJointName()->getIndex("head");
    JUT_ASSERT(0x823, m_head_jnt_num >= 0);
    m_backbone_jnt_num = modelData->getJointName()->getIndex("backbone");
    JUT_ASSERT(0x826, m_backbone_jnt_num >= 0);
    if (mType == 0) {
        m_leg_jnt_num = modelData->getJointName()->getIndex("center");
        JUT_ASSERT(0x82B, m_leg_jnt_num >= 0);
    }

    J3DModelData* headModelData = (J3DModelData*)dComIfG_getObjectRes(m_arcname, dRes_INDEX_BMS_BDL_BY_HEAD_e);
    mpHeadModel = mDoExt_J3DModel__create(headModelData, 0x80000, 0x11020002);
    if (mpHeadModel == NULL) {
        return FALSE;
    }
    m_hairL_jnt_num = headModelData->getJointName()->getIndex("hairL");
    JUT_ASSERT(0x83E, m_hairL_jnt_num >= 0);
    m_hairR_jnt_num = headModelData->getJointName()->getIndex("hairR");
    JUT_ASSERT(0x841, m_hairR_jnt_num >= 0);

    mTexAnmIdx = 1;
    if (!initTexPatternAnm(false)) {
        return FALSE;
    }
    switch (mType) {
    case 0:
        if (dComIfGs_isEventBit(dSv_event_flag_c::ENDLESS_NIGHT)) {
            setTexAnm(1);
        } else {
            setTexAnm(0);
        }
        break;
    case 1:
        setTexAnm(1);
        break;
    }

    mpEyeModel = mDoExt_J3DModel__create((J3DModelData*)dComIfG_getObjectRes(m_arcname, dRes_INDEX_BMS_BDL_BY_EYE_e),
                                         0, 0x11020203);
    if (mpEyeModel == NULL) {
        return FALSE;
    }
    mpMaskModel = mDoExt_J3DModel__create((J3DModelData*)dComIfG_getObjectRes(m_arcname, dRes_INDEX_BMS_BDL_BY_MASK_e),
                                          0, 0x11020203);
#if TARGET_PC
    if (mpMaskModel == NULL) {
        return FALSE;
    }
#endif

    if (mType == 0) {
        J3DModelData* lowModelData;
        if (dComIfGs_isEventBit(dSv_event_flag_c::ENDLESS_NIGHT)) {
            lowModelData = (J3DModelData*)dComIfG_getObjectRes(m_arcname, dRes_INDEX_BMS_BDL_BY_LOW2_e);
        } else {
            lowModelData = (J3DModelData*)dComIfG_getObjectRes(m_arcname, dRes_INDEX_BMS_BDL_BY_LOW1_e);
        }
        mpLowModel = mDoExt_J3DModel__create(lowModelData, 0, 0x11020203);
        if (mpLowModel == NULL) {
            return FALSE;
        }
        mpTaruModel = mDoExt_J3DModel__create(
            (J3DModelData*)dComIfG_getObjectRes(m_arcname, dRes_INDEX_BMS_BDL_PTARU_e), 0, 0x11020203);
        if (mpTaruModel == NULL) {
            return FALSE;
        }
    } else {
        mpLowModel = NULL;
#if TARGET_PC
        mpTaruModel = NULL;
#endif
    }

    for (u16 i = 0; i < modelData->getJointNum(); i++) {
        if (i == m_head_jnt_num || i == m_backbone_jnt_num) {
            mpMorf->getModel()->getModelData()->getJointNodePointer(i)->setCallBack(nodeCallBack_Bms);
        }
    }
    mpMorf->getModel()->setUserArea((uintptr_t)this);

    for (u16 i = 0; i < mpHeadModel->getModelData()->getJointNum(); i++) {
        if (i == m_hairL_jnt_num || i == m_hairR_jnt_num) {
            mpHeadModel->getModelData()->getJointNodePointer(i)->setCallBack(nodeCallBack_BmsHead);
        }
    }
    mpHeadModel->setUserArea((uintptr_t)this);

    mAcchCir.SetWall(30.0f, 0.0f);
    mAcch.Set(&current.pos, &old.pos, this, 1, &mAcchCir, &speed, NULL, NULL);

    mpShopCursor = ShopCursor_create(
        (J3DModelData*)dComIfG_getObjectRes(m_arcname, dRes_INDEX_BMS_BMD_SHOP_CURSOR01_e),
        (J3DAnmTevRegKey*)dComIfG_getObjectRes(m_arcname, dRes_INDEX_BMS_BRK_SHOP_CURSOR01_e),
        l_HIO.mChild[0].mCursorScale0);
    return mpShopCursor != NULL;
}

/* 000043B8-000043D8       .text daNpc_Bms1_Create__FP10fopAc_ac_c */
static cPhs_State daNpc_Bms1_Create(fopAc_ac_c* i_this) {
    return ((daNpc_Bms1_c*)i_this)->_create();
}

/* 000043D8-000043F8       .text daNpc_Bms1_Delete__FP12daNpc_Bms1_c */
static BOOL daNpc_Bms1_Delete(daNpc_Bms1_c* i_this) {
    return ((daNpc_Bms1_c*)i_this)->_delete();
}

/* 000043F8-00004418       .text daNpc_Bms1_Execute__FP12daNpc_Bms1_c */
static BOOL daNpc_Bms1_Execute(daNpc_Bms1_c* i_this) {
    return ((daNpc_Bms1_c*)i_this)->_execute();
}

/* 00004418-00004438       .text daNpc_Bms1_Draw__FP12daNpc_Bms1_c */
static BOOL daNpc_Bms1_Draw(daNpc_Bms1_c* i_this) {
    return ((daNpc_Bms1_c*)i_this)->_draw();
}

/* 00004438-00004440       .text daNpc_Bms1_IsDelete__FP12daNpc_Bms1_c */
static BOOL daNpc_Bms1_IsDelete(daNpc_Bms1_c*) {
    return TRUE;
}

static actor_method_class l_daNpc_Bms1_Method = {
    (process_method_func)daNpc_Bms1_Create,
    (process_method_func)daNpc_Bms1_Delete,
    (process_method_func)daNpc_Bms1_Execute,
    (process_method_func)daNpc_Bms1_IsDelete,
    (process_method_func)daNpc_Bms1_Draw,
};

actor_process_profile_definition g_profile_NPC_BMS1 = {
    /* Layer ID     */ fpcLy_CURRENT_e,
    /* List ID      */ 0x0007,
    /* List Prio    */ fpcPi_CURRENT_e,
    /* Proc Name    */ fpcNm_NPC_BMS1_e,
    /* Proc SubMtd  */ &g_fpcLf_Method.base,
    /* Size         */ sizeof(daNpc_Bms1_c),
    /* Size Other   */ 0,
    /* Parameters   */ 0,
    /* Leaf SubMtd  */ &g_fopAc_Method.base,
    /* Draw Prio    */ fpcDwPi_NPC_BMS1_e,
    /* Actor SubMtd */ &l_daNpc_Bms1_Method,
    /* Status       */ fopAcStts_CULL_e | fopAcStts_UNK40000_e,
    /* Group        */ fopAc_ACTOR_e,
    /* Cull Type    */ fopAc_CULLBOX_12_e,
};
