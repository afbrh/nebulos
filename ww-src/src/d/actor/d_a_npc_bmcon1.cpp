/**
 * d_a_npc_bmcon1.cpp
 * NPC - Willi & Obli (Flight Control Platform)
 */

#include "d/dolzel_rel.h" // IWYU pragma: keep
#include "d/actor/d_a_npc_bmcon1.h"
#include "d/actor/d_a_player.h"
#include "d/d_a_obj.h"
#include "d/d_com_inf_game.h"
#include "d/d_com_lib_game.h"
#include "d/d_kankyo.h"
#include "d/d_path.h"
#include "d/d_snap.h"
#include "f_op/f_op_actor_mng.h"
#include "f_op/f_op_msg_mng.h"
#include "JSystem/JUtility/JUTAssert.h"
#include "m_Do/m_Do_audio.h"
#include "m_Do/m_Do_mtx.h"
#include "res/Object/Bmcon1.h"

const char daNpcBmcon_c::m_arcname[] = "Bmcon1";

static const int l_bmd_ix_tbl[] = {
    dRes_ID_BMCON1_BDL_BM_e,
    dRes_ID_BMCON1_BDL_BM_e,
};

static const int l_head_bmd_ix_tbl[] = {
    dRes_ID_BMCON1_BDL_BMHEAD10_e,
    dRes_ID_BMCON1_BDL_BMHEAD08_e,
};

static const int l_arm_bmd_ix_tbl[] = {
    dRes_ID_BMCON1_BDL_BMARM_e,
    dRes_ID_BMCON1_BDL_BMARM_e,
};

static const int l_bck_ix_tbl[] = {
    dRes_ID_BMCON1_BCK_BM_WAIT01_e,
    dRes_ID_BMCON1_BCK_BM_WAIT02_e,
    dRes_ID_BMCON1_BCK_BM_TALK01_e,
    dRes_ID_BMCON1_BCK_BM_TALK02_e,
    dRes_ID_BMCON1_BCK_BM_TALK03_e,
    dRes_ID_BMCON1_BCK_BM_WALK_e,
    dRes_ID_BMCON1_BCK_BM_TRICON01_e,
    dRes_ID_BMCON1_BCK_BM_TRICON02_e,
};

static const int l_arm_bck_ix_tbl[] = {
    dRes_ID_BMCON1_BCK_BMARM_WAIT01_e,
    dRes_ID_BMCON1_BCK_BMARM_WAIT02_e,
    dRes_ID_BMCON1_BCK_BMARM_TALK01_e,
    dRes_ID_BMCON1_BCK_BMARM_TALK02_e,
    dRes_ID_BMCON1_BCK_BMARM_TALK03_e,
    dRes_ID_BMCON1_BCK_BMARM_WALK_e,
    dRes_ID_BMCON1_BCK_BMARM_TRICON01_e,
    dRes_ID_BMCON1_BCK_BMARM_TRICON02_e,
};

static const int l_btp_ix_tbl[] = {
    0,
};

static char* l_npc_staff_id[] = {
    "Bmcon1",
    "Bmcon2",
};

static const char* l_arcname_tbl[] = {
    "Bmcon1",
    "Bmcon1",
};

static sBmconAnmDat l_npc_anm_wait = {0x00, 0x08, -1};
static sBmconAnmDat l_npc_anm_wait2 = {0x01, 0x08, -1};
static sBmconAnmDat l_npc_anm_talk = {0x02, 0x08, -1};
static sBmconAnmDat l_npc_anm_talk2 = {0x03, 0x08, -1};
static sBmconAnmDat l_npc_anm_talk3 = {0x04, 0x08, -1};
static sBmconAnmDat l_npc_anm_walk = {0x05, 0x08, -1};
static sBmconAnmDat l_npc_anm_con1 = {0x06, 0x08, -1};
static sBmconAnmDat l_npc_anm_con2 = {0x07, 0x08, -1};

static sBmconAnmDat* l_npc_anm_tbl[] = {
    &l_npc_anm_wait,
    &l_npc_anm_wait2,
    &l_npc_anm_talk,
    &l_npc_anm_talk2,
    &l_npc_anm_talk3,
    &l_npc_anm_walk,
    &l_npc_anm_con1,
    &l_npc_anm_con2,
};

static sBmconNpcDat l_npc_dat[] = {
    {
        0x2000, 0x1B58, 0x0000, 0x1E78,
        (s16)0xF000, (s16)0xE4A8, 0x0000, (s16)0xE188,
        0x05DC, 0x0000,
        0.0f, 220.0f, 190.0f, 200.0f, 0.0f,
        0x4E20, 0x0514, 0x0190, 0x0000,
        60.0f, 0.5f, 3.0f,
        0x0006, 0x0400, 0x003C, 0x005A,
        0x00C8, 0x012C, 0x001E, 0x00, 0x01,
    },
    {
        0x2000, 0x1B58, 0x0000, 0x1E78,
        (s16)0xF000, (s16)0xE4A8, 0x0000, (s16)0xE188,
        0x05DC, 0x0000,
        25.0f, 220.0f, 190.0f, 220.0f, 0.0f,
        0x7FFF, 0x0514, 0x0190, 0x0000,
        60.0f, 0.5f, 3.0f,
        0x0006, 0x0400, 0x003C, 0x005A,
        0x00C8, 0x012C, 0x001E, 0x00, 0x01,
    },
};

static u32 l_msg_bmcon1_1st_appear[] = {0x2A96, 0x2A97, 0x2A98, 0x2A99, 0x0001};
static u32 l_msg_bmcon1_appear[] = {0x2A9C, 0x2A9D, 0x0003};
static u32 l_msg_bmcon1_not_appear[] = {0x2A9A, 0x0000};
static u32 l_msg_bmcon1_not_rupee[] = {0x2A9B, 0x0000};
static u32 l_msg_bmcon1_2nd[] = {0x2AAD, 0x2A9E, 0x0002};
static u32 l_msg_bmcon1_cleared[] = {0x2AAE, 0x0002};
static u32 l_msg_bmcon1_appear2[] = {0x2A9F, 0x0003};
static u32 l_msg_bmcon1_not_appear2[] = {0x2AA0, 0x0000};
static u32 l_msg_bmcon1_talk[] = {0x2A95, 0x0000};
static u32 l_msg_bmcon1_result[] = {0x2AA1, 0x2AA2, 0x2AA3, 0x2AA4, 0x2AA5};
static u32 l_msg_bmcon1_1st_goal[] = {0x2AA7, 0x2AA8, 0x2AA9, 0x0004, 0x2AAA, 0x0000};
static u32 l_msg_bmcon1_goal[] = {0x2AAB, 0x2AAC, 0x0005, 0x2AAA, 0x0000};
static u32 l_msg_bmcon2_2st_talk[] = {0x2AF9, 0x0000};
static u32 l_msg_bmcon2_cleared[] = {0x2AFE, 0x0000};
static u32 l_msg_bmcon2_appear[] = {0x2AFD, 0x2AFB, 0x2AFC, 0x0000};
static u32 l_msg_bmcon2_talk[] = {0x2AFA, 0x0000};

// Start of the flight course (the platform) and an unused second point.
static cXyz l_bmcon_pos_tbl[] = {
    cXyz(297080.0f, 1100.0f, -202920.0f),
    cXyz(278900.0f, 1100.0f, -221100.0f),
};

/* 000000EC-000002A4       .text __ct__12daNpcBmcon_cFv */
daNpcBmcon_c::daNpcBmcon_c() {
    mNpcNo = getPrmNpcNo();
    setResFlag(0);
    mMoveState = 0;
    mTargetSpeed = 0.0f;
    mWalkTimer = 0;
    mNextMorf = -1.0f;
    mLookMode = 0;
    mHeadOnlyFollow = true;
    mHomeAngleY = home.angle.y;
    mBckIdx = 1;
    field_0x7A0 = 0;
    mResult = 1;
    mGameStarted = 0;
}

/* 00000690-000007F0       .text daNpc_Bmcon_nodeCallBack__FP7J3DNodei */
static BOOL daNpc_Bmcon_nodeCallBack(J3DNode* node, int calcTiming) {
    if (calcTiming == J3DNodeCBCalcTiming_In) {
        J3DModel* model = j3dSys.getModel();
        daNpcBmcon_c* i_this = (daNpcBmcon_c*)model->getUserArea();
        J3DJoint* joint = (J3DJoint*)node;
        int jntNo = joint->getJntNo();

        MTXCopy(model->getAnmMtx(jntNo), *calc_mtx);
        if (jntNo == i_this->get_nec_jnt_num()) {
            cMtx_XrotM(*calc_mtx, i_this->m_jnt.getHead_y());
            cMtx_ZrotM(*calc_mtx, -i_this->m_jnt.getHead_x());
        }
        if (jntNo == i_this->m_jnt.getBackboneJntNum()) {
            cMtx_XrotM(*calc_mtx, i_this->m_jnt.getBackbone_y());
            cMtx_ZrotM(*calc_mtx, -i_this->m_jnt.getBackbone_x());
        }
        if (jntNo == i_this->get_arm_L_jnt_num()) {
            MTXCopy(*calc_mtx, i_this->mArmLMtx);
        }
        if (jntNo == i_this->get_arm_R_jnt_num()) {
            MTXCopy(*calc_mtx, i_this->mArmRMtx);
        }
        MTXCopy(*calc_mtx, model->getAnmMtx(jntNo));
        MTXCopy(*calc_mtx, J3DSys::mCurrentMtx);
    }
    return TRUE;
}

/* 000007F0-00000834       .text daNpc_Arm_nodeCallBack__FP7J3DNodei */
static BOOL daNpc_Arm_nodeCallBack(J3DNode* node, int calcTiming) {
    if (calcTiming == J3DNodeCBCalcTiming_In) {
        J3DModel* model = j3dSys.getModel();
        daNpcBmcon_c* i_this = (daNpcBmcon_c*)model->getUserArea();
        i_this->nodeArmControl(node, model);
    }
    return TRUE;
}

/* 00000834-000008E4       .text nodeArmControl__12daNpcBmcon_cFP7J3DNodeP8J3DModel */
void daNpcBmcon_c::nodeArmControl(J3DNode* node, J3DModel* model) {
    J3DJoint* joint = (J3DJoint*)node;
    int jntNo = joint->getJntNo();
    mDoMtx_stack_c::copy(model->getAnmMtx(jntNo));
    // The separate arm model follows the arm joints of the body model.
    if (jntNo == m_armL1_jnt_num) {
        MTXCopy(mArmLMtx, J3DSys::mCurrentMtx);
        MTXCopy(mArmLMtx, model->getAnmMtx(jntNo));
    }
    if (jntNo == m_armR1_jnt_num) {
        MTXCopy(mArmRMtx, J3DSys::mCurrentMtx);
        MTXCopy(mArmRMtx, model->getAnmMtx(jntNo));
    }
}

/* 000008E4-00000904       .text CheckCreateHeap__FP10fopAc_ac_c */
static BOOL CheckCreateHeap(fopAc_ac_c* i_this) {
    return ((daNpcBmcon_c*)i_this)->createHeap();
}

/* 00000904-00000994       .text phase_1__FP12daNpcBmcon_c */
static cPhs_State phase_1(daNpcBmcon_c* i_this) {
    fopAcM_ct(i_this, daNpcBmcon_c);
    fopAc_ac_c* player = dComIfGp_getLinkPlayer();
    if (player == NULL || fpcM_IsCreating(fopAcM_GetID(player))) {
        return cPhs_INIT_e;
    }
    i_this->setResFlag(1);
    return cPhs_NEXT_e;
}

/* 00000994-00000A14       .text phase_2__FP12daNpcBmcon_c */
static cPhs_State phase_2(daNpcBmcon_c* i_this) {
    cPhs_State state = dComIfG_resLoad(i_this->getPhaseP(), l_arcname_tbl[i_this->getNpcNo()]);
    if (state == cPhs_COMPLEATE_e) {
        if (fopAcM_entrySolidHeap(i_this, CheckCreateHeap, 0)) {
            state = i_this->createInit();
        } else {
            i_this->mpMorf = NULL;
            return cPhs_ERROR_e;
        }
    }
    return state;
}

/* 00000A14-00000A44       .text _create__12daNpcBmcon_cFv */
cPhs_State daNpcBmcon_c::_create() {
    static cPhs__Handler l_method[] = {
        (cPhs__Handler)&phase_1,
        (cPhs__Handler)&phase_2,
        NULL,
    };
    return dComLbG_PhaseHandler(&mPhsMethod, l_method, this);
}

/* 00000A44-0000105C       .text createHeap__12daNpcBmcon_cFv */
BOOL daNpcBmcon_c::createHeap() {
    const char* arcName = l_arcname_tbl[mNpcNo];
    J3DModelData* modelData = (J3DModelData*)dComIfG_getObjectIDRes(arcName, l_bmd_ix_tbl[mNpcNo]);
    mpMorf = JKR_NEW mDoExt_McaMorf(
        modelData,
        NULL,
        NULL,
        (J3DAnmTransform*)dComIfG_getObjectIDRes(arcName, l_bck_ix_tbl[mBckIdx]),
        J3DFrameCtrl::EMode_LOOP,
        1.0f,
        0,
        -1,
        1,
        NULL,
        0x80000,
        0x11000002
    );

    J3DModelData* armModelData = (J3DModelData*)dComIfG_getObjectIDRes(arcName, l_arm_bmd_ix_tbl[mNpcNo]);
    mpArmMorf = JKR_NEW mDoExt_McaMorf(
        armModelData,
        NULL,
        NULL,
        (J3DAnmTransform*)dComIfG_getObjectIDRes(arcName, l_arm_bck_ix_tbl[mBckIdx]),
        J3DFrameCtrl::EMode_LOOP,
        1.0f,
        0,
        -1,
        1,
        NULL,
        0x80000,
        0x11000002
    );
#if TARGET_PC
    if (mpMorf == NULL || mpMorf->getModel() == NULL) {
        return FALSE;
    }
#endif
    if (mpArmMorf == NULL || mpArmMorf->getModel() == NULL) {
        return FALSE;
    }

    mpHeadModel = mDoExt_J3DModel__create(
        (J3DModelData*)dComIfG_getObjectIDRes(arcName, l_head_bmd_ix_tbl[mNpcNo]), 0x80000, 0x37441422
    );
    if (mpHeadModel == NULL) {
        return FALSE;
    }

    m_jnt.setHeadJntNum(modelData->getJointName()->getIndex("head"));
    JUT_ASSERT(0x3EF, m_jnt.getHeadJntNum() >= 0);
    m_jnt.setBackboneJntNum(modelData->getJointName()->getIndex("backbone"));
    JUT_ASSERT(0x3F3, m_jnt.getBackboneJntNum() >= 0);
    m_nec_jnt_num = modelData->getJointName()->getIndex("neck");
    JUT_ASSERT(0x3FA, m_nec_jnt_num >= 0);
    m_arm_L_jnt_num = modelData->getJointName()->getIndex("armL");
    JUT_ASSERT(0x3FE, m_arm_L_jnt_num >= 0);
    m_arm_R_jnt_num = modelData->getJointName()->getIndex("armR");
    JUT_ASSERT(0x400, m_arm_R_jnt_num >= 0);
    m_armL1_jnt_num = armModelData->getJointName()->getIndex("armLloc");
    JUT_ASSERT(0x404, m_armL1_jnt_num >= 0);
    m_armR1_jnt_num = armModelData->getJointName()->getIndex("armRloc");
    JUT_ASSERT(0x406, m_armR1_jnt_num >= 0);

    for (u16 i = 0; i < modelData->getJointNum(); i++) {
        if (i == m_jnt.getHeadJntNum() || i == m_jnt.getBackboneJntNum() || i == m_nec_jnt_num ||
            i == m_arm_L_jnt_num || i == m_arm_R_jnt_num)
        {
            modelData->getJointNodePointer(i)->setCallBack(daNpc_Bmcon_nodeCallBack);
        }
    }
    mpMorf->getModel()->setUserArea((uintptr_t)this);

    for (u16 i = 0; i < armModelData->getJointNum(); i++) {
        if (i == m_armL1_jnt_num || i == m_armR1_jnt_num) {
            armModelData->getJointNodePointer(i)->setCallBack(daNpc_Arm_nodeCallBack);
        }
    }
    mpArmMorf->getModel()->setUserArea((uintptr_t)this);

    mAcchCir.SetWall(30.0f, 30.0f);
    mObjAcch.Set(fopAcM_GetPosition_p(this), fopAcM_GetOldPosition_p(this), this, 1, &mAcchCir,
                 fopAcM_GetSpeed_p(this), fopAcM_GetAngle_p(this), fopAcM_GetShapeAngle_p(this));
    return TRUE;
}

/* 0000105C-0000107C       .text daNpcBmcon_XyCheckCB__FPvi */
static s16 daNpcBmcon_XyCheckCB(void* i_this, int i_itemBtn) {
    return ((daNpcBmcon_c*)i_this)->XyCheckCB(i_itemBtn);
}

/* 0000107C-00001468       .text createInit__12daNpcBmcon_cFv */
cPhs_State daNpcBmcon_c::createInit() {
    int weight = 0xFF;
    u8 railID = getPrmRailID();
    if (railID != 0xFF) {
        mPathRun.setInf(railID, current.roomNo, TRUE);
        if (mPathRun.getPath() == NULL) {
            return cPhs_ERROR_e;
        }
        dPath_GetNextRoomPath(mPathRun.getPath(), -1);
        fopAcM_OffStatus(this, fopAcStts_NOCULLEXEC_e);
        cXyz point = mPathRun.getPoint(mPathRun.getIdx());
        old.pos = point;
        current.pos = old.pos;
        mPathRun.incIdxLoop();
        mWalkTimer = 1;
        weight = 0xFE;
    }

    gravity = -9.0f;
    setAnmTbl(l_npc_anm_tbl[mBckIdx]);

    switch (mNpcNo) {
    case 0:
        mEventIdx[0] = dComIfGp_evmng_getEventIdx("BMCON_RESULT");
        mEventIdx[1] = dComIfGp_evmng_getEventIdx("BMCON_GET_ITEM");
        if (dComIfGs_isTmpBit(0x0210)) {
            dComIfGs_offTmpBit(0x0210);
            daPy_py_c* player = (daPy_py_c*)dComIfGp_getLinkPlayer();
            fopAcM_orderChangeEventId(player, this, mEventIdx[0], 0, 0xFFFF);
            player->onNoResetFlg1(daPy_py_c::daPyFlg1_WATER_DROP);
        }
        break;
    case 1:
        mEventIdx[0] = dComIfGp_evmng_getEventIdx("BMCON_END");
        mEventIdx[1] = dComIfGp_evmng_getEventIdx("BMCON_END2");
        break;
    }

    eventInfo.setXyCheckCB(daNpcBmcon_XyCheckCB);
    mEventCut.setActorInfo2(l_npc_staff_id[mNpcNo], this);
    mLookAtMaxVel = 0;
    mTalking = 0;
    mPlayerNear = 0;
    mNear = 0;
    fopAcM_SetMtx(this, mpMorf->getModel()->getBaseTRMtx());
    fopAcM_setCullSizeBox(this, -70.0f, 0.0f, -70.0f, 70.0f, 200.0f, 70.0f);
    attention_info.distances[fopAc_Attn_TYPE_TALK_e] = 0xA9;
    attention_info.distances[fopAc_Attn_TYPE_SPEAK_e] = 0xA9;
    attention_info.flags = fopAc_Attn_LOCKON_TALK_e | fopAc_Attn_ACTION_SPEAK_e;

    sBmconNpcDat& dat = l_npc_dat[mNpcNo];
    m_jnt.setParam(dat.mMax_backbone_x, dat.mMax_backbone_y, dat.mMin_backbone_x, dat.mMin_backbone_y,
                   dat.mMax_head_x, dat.mMax_head_y, dat.mMin_head_x, dat.mMin_head_y, dat.mMax_turn_step);
    mTurnBody = dat.field_0x4A;
    mFollowPlayer = dat.field_0x4B;
    mAttnDist = dat.mAttnDist;
    mAttnAngle = dat.mAttnAngle;

    mObjAcch.CrrPos(*dComIfG_Bgsp());
    if (mObjAcch.GetGroundH() != -1000000000.0f) {
        home.pos.y = mObjAcch.GetGroundH();
        current.pos.y = mObjAcch.GetGroundH();
    }
    setMtx();
    mpMorf->getModel()->calc();

    mStts.Init(weight, 0xFF, this);
    mCyl.Set(dNpc_cyl_src);
    mCyl.SetStts(&mStts);
    setCollision(&mCyl, current.pos, l_npc_dat[mNpcNo].mCylRadius, 150.0f);
    return cPhs_COMPLEATE_e;
}

/* 00001468-000014D8       .text _delete__12daNpcBmcon_cFv */
bool daNpcBmcon_c::_delete() {
    if (mResFlag != 0) {
        dComIfG_resDelete(&mPhs, l_arcname_tbl[mNpcNo]);
    }
    if (heap != NULL && mpMorf != NULL) {
        mpMorf->stopZelAnime();
    }
    return true;
}

/* 000014D8-00001694       .text _draw__12daNpcBmcon_cFv */
bool daNpcBmcon_c::_draw() {
    J3DModel* model = mpMorf->getModel();
    J3DModel* armModel = mpArmMorf->getModel();
    J3DModel* headModel = mpHeadModel;

    g_env_light.settingTevStruct(TEV_TYPE_ACTOR, &current.pos, &tevStr);
    g_env_light.setLightTevColorType(model, &tevStr);
    g_env_light.setLightTevColorType(armModel, &tevStr);
    g_env_light.setLightTevColorType(headModel, &tevStr);

    mpMorf->updateDL();
    mpArmMorf->updateDL();
    MTXCopy(model->getAnmMtx(m_jnt.getHeadJntNum()), headModel->getBaseTRMtx());
    mDoExt_modelUpdateDL(headModel);

    cXyz shadowPos(current.pos.x, current.pos.y + 150.0f, current.pos.z);
    mShadowId = dComIfGd_setShadow(mShadowId, 1, mpMorf->getModel(), &shadowPos, 800.0f, 20.0f,
                                   current.pos.y, mObjAcch.GetGroundH(), mObjAcch.m_gnd, &tevStr);
    if (mShadowId != 0) {
        dComIfGd_addRealShadow(mShadowId, headModel);
        dComIfGd_addRealShadow(mShadowId, armModel);
    }

    switch (mNpcNo) {
    case 0:
        dSnap_RegistFig(DSNAP_TYPE_UNK95, this, 1.0f, 1.0f, 1.0f);
        break;
    case 1:
        dSnap_RegistFig(DSNAP_TYPE_UNK94, this, 1.0f, 1.0f, 1.0f);
        break;
    }
    return true;
}

typedef u8 (daNpcBmcon_c::*ExecuteInit_t)();
static ExecuteInit_t l_execute_init[] = {
    &daNpcBmcon_c::executeWaitInit,
    &daNpcBmcon_c::executeTalkInit,
    &daNpcBmcon_c::executeWalkInit,
    &daNpcBmcon_c::executeTurnInit,
};

typedef void (daNpcBmcon_c::*MoveProc_t)();
static MoveProc_t moveProc[] = {
    &daNpcBmcon_c::executeWait,
    &daNpcBmcon_c::executeTalk,
    &daNpcBmcon_c::executeWalk,
    &daNpcBmcon_c::executeTurn,
};

/* 00001694-00001878       .text _execute__12daNpcBmcon_cFv */
bool daNpcBmcon_c::_execute() {
    chkAttention();
    checkOrder();
    if (!dComIfGp_event_runCheck() || eventInfo.checkCommandTalk()) {
        (this->*moveProc[mMoveState])();
    } else {
        eventMove();
    }
    eventOrder();
    playAnm();

    if (mBckIdx == 5) {
        cLib_chaseF(&speedF, mTargetSpeed, 0.3f);
        f32 rate = speedF * l_npc_dat[mNpcNo].mWalkAnmRate;
        if (rate < 0.5f) {
            rate = 0.5f;
        }
        mpMorf->setPlaySpeed(rate);
        mpArmMorf->setPlaySpeed(rate);
    } else {
        cLib_chaseF(&speedF, mTargetSpeed, 0.1f);
    }

    fopAcM_posMoveF(this, mStts.GetCCMoveP());
    mObjAcch.CrrPos(*dComIfG_Bgsp());
    setCollision(&mCyl, current.pos, l_npc_dat[mNpcNo].mCylRadius, 150.0f);
    attention_info.position.set(current.pos.x, current.pos.y + l_npc_dat[mNpcNo].mAttnYOffset, current.pos.z);
    eyePos.set(current.pos.x, current.pos.y + l_npc_dat[mNpcNo].mEyePosYOffset, current.pos.z);
    lookBack();
    setMtx();
    return false;
}

/* 00001878-00001BC8       .text executeCommon__12daNpcBmcon_cFv */
u8 daNpcBmcon_c::executeCommon() {
    if (mPlayerNear != 0 && mGameStarted == 0) {
        mOrder = 1;
    } else {
        mOrder = 0;
    }

    if (mTalking == 1 && mMoveState != 1) {
        executeSetMode(1);
    }

    switch (mNpcNo) {
    case 1:
        // Obli watches the flight during the Bird-Man contest.
        if (dComIfGp_getStartStageLayer() == 2 || dComIfGp_getStartStageLayer() == 3) {
            cXyz flyDist = calcFlyDist();
            if (!(mBgmFlags & 1) && flyDist.x > 10.0f) {
                mBgmFlags |= 1;
                mDoAud_bgmStart(JA_BGM_BIRDMAN);
                mDoAud_seStart(JA_SE_BIRDMAN_TAKE_OFF, NULL, 0, 0);
            }

            if (mResult == 1) {
                if (flyDist.x > 25710.0f && flyDist.z < 1131.0f && flyDist.z > -1131.0f) {
                    mResult = 0;
                    dComIfGp_setItemMagicCount(-dComIfGs_getMaxMagic());
                } else if (flyDist.x < -1948.0f || flyDist.x > 25710.0f || flyDist.z < -3534.0f || flyDist.z > 3534.0f) {
                    mResult = 2;
                    dComIfGp_setItemMagicCount(-dComIfGs_getMaxMagic());
                }
            }

            if (dComIfGp_checkPlayerStatus0(0, daPyStts0_SWIM_e)) {
                mFlyDist = flyDist.x / 100.0f;
                if (mFlyDist < 0) {
                    mResult = 3;
                }
                dComIfGs_setTmpReg(0xF903, mResult);
                if (mResult == 0 || mResult == 1) {
                    mOrder = 3;
                } else {
                    mOrder = 4;
                }
                setFlyDistNow(mFlyDist);
                if (mResult != 2 && mFlyDist > getFlyDistMax()) {
                    setFlyDistMax(mFlyDist);
                }

                cXyz point = mPathRun.getPoint(mPathRun.getIdx());
                old.pos = point;
                current.pos = old.pos;
                mHomeAngleY = -0x6000;
                current.angle.y = -0x6000;
                if (!(mBgmFlags & 2)) {
                    mBgmFlags |= 2;
                    mDoAud_bgmStop(0x5A);
                }
            }
        }
        break;
    }
    return mTalking;
}

/* 00001BC8-00001C1C       .text executeSetMode__12daNpcBmcon_cFUc */
void daNpcBmcon_c::executeSetMode(u8 mode) {
    mTargetSpeed = 0.0f;
    mMoveState = (this->*l_execute_init[mode])();
}

/* 00001C1C-00001CC8       .text executeWaitInit__12daNpcBmcon_cFv */
u8 daNpcBmcon_c::executeWaitInit() {
    speedF = 0.0f;
    if (mNpcNo != 0) {
        setAnmTbl(&l_npc_anm_wait2);
    } else {
        setAnmTbl(&l_npc_anm_wait);
    }
    sBmconNpcDat& dat = l_npc_dat[mNpcNo];
    m_jnt.setParam(dat.mMax_backbone_x, dat.mMax_backbone_y, dat.mMin_backbone_x, dat.mMin_backbone_y,
                   dat.mMax_head_x, dat.mMax_head_y, dat.mMin_head_x, dat.mMin_head_y, dat.mMax_turn_step);
    return 0;
}

/* 00001CC8-00001D38       .text executeWait__12daNpcBmcon_cFv */
void daNpcBmcon_c::executeWait() {
    if (!executeCommon() && mNpcNo == 1 && mPlayerNear != 0 && !dComIfGs_isEventBit(0x2A40)) {
        mOrder = 2;
    }
}

/* 00001D38-00001D48       .text executeTalkInit__12daNpcBmcon_cFv */
u8 daNpcBmcon_c::executeTalkInit() {
    mTurnBody = 1;
    return 1;
}

/* 00001D48-00001E40       .text executeTalk__12daNpcBmcon_cFv */
void daNpcBmcon_c::executeTalk() {
    executeCommon();
    if (talk2(1) == fopMsgStts_BOX_CLOSED_e) {
        mTalking = 0;
        executeSetMode(0);
        mTurnBody = l_npc_dat[mNpcNo].field_0x4A;
        mFollowPlayer = l_npc_dat[mNpcNo].field_0x4B;
        if (mGameStart != 0) {
            // Paid for the Bird-Man contest: warp to the take-off layer of the sea stage.
            mGameStarted = 1;
            mOrder = 0;
            dComIfGp_setNextStage("sea", 1, 14, 2, 0.0f, 0, TRUE, 0);
        } else {
            dComIfGp_event_reset();
        }
    } else {
        setAnmFromMsgTag();
    }
}

/* 00001E40-00001E6C       .text executeWalkInit__12daNpcBmcon_cFv */
u8 daNpcBmcon_c::executeWalkInit() {
    setAnmTbl(&l_npc_anm_walk);
    return 2;
}

/* 00001E6C-00002050       .text executeWalk__12daNpcBmcon_cFv */
void daNpcBmcon_c::executeWalk() {
    if (executeCommon()) {
        return;
    }

    bool pathEnd = false;
    if (mPathRun.chkPointPass(current.pos, mPathRun.getDir() != 0) && !mPathRun.nextIdxAuto()) {
        pathEnd = true;
    }

    s16 angle;
    if (!pathEnd) {
        cXyz point = mPathRun.getPoint(mPathRun.getIdx());
        dNpc_calc_DisXZ_AngY(current.pos, point, NULL, &angle);
        mHomeAngleY = angle;
        mTargetYRot = angle;
        mHeadOnlyFollow = false;
        mLookSpeed = l_npc_dat[mNpcNo].mWalkLookSpeed;
        mLookMode = 2;
        m_jnt.setTrn();
        mTargetSpeed = l_npc_dat[mNpcNo].mWalkSpeed;
    } else {
        mPathRun.turnDir();
        cXyz point = mPathRun.getPoint(mPathRun.getIdx());
        dNpc_calc_DisXZ_AngY(current.pos, point, NULL, &angle);
        mHomeAngleY = angle;
        mPathRun.setInf(0xFF, current.roomNo, TRUE);
        executeSetMode(0);
    }
}

/* 00002050-00002194       .text executeTurnInit__12daNpcBmcon_cFv */
u8 daNpcBmcon_c::executeTurnInit() {
    cXyz point = mPathRun.getPoint(mPathRun.getIdx());
    s16 angle;
    dNpc_calc_DisXZ_AngY(current.pos, point, NULL, &angle);
    if (angle == current.angle.y) {
        setAnmTbl(&l_npc_anm_walk);
        sBmconNpcDat& dat = l_npc_dat[mNpcNo];
        mWalkTimer = dat.mWalkTimeMin + cM_rndF(dat.mWalkTimeMax - dat.mWalkTimeMin);
        return 2;
    }
    return 3;
}

/* 00002194-00002264       .text executeTurn__12daNpcBmcon_cFv */
void daNpcBmcon_c::executeTurn() {
    if (executeCommon()) {
        return;
    }
    cXyz point = mPathRun.getPoint(mPathRun.getIdx());
    s16 angle;
    dNpc_calc_DisXZ_AngY(current.pos, point, NULL, &angle);
    mTargetYRot = angle;
    mHeadOnlyFollow = false;
    mLookMode = 2;
    m_jnt.setTrn();
    if (current.angle.y == angle) {
        executeSetMode(2);
    }
}

/* 00002264-00002360       .text checkOrder__12daNpcBmcon_cFv */
void daNpcBmcon_c::checkOrder() {
    if (eventInfo.checkCommandDemoAccrpt()) {
        if (dComIfGp_evmng_startCheck(mEventIdx[0]) && mOrder == 3) {
            mOrder = 0;
        } else if (dComIfGp_evmng_startCheck(mEventIdx[1]) && mOrder == 4) {
            mOrder = 0;
        } else if (dComIfGp_evmng_startCheck(mEventIdx[1]) && mOrder == 6) {
            mOrder = 0;
        }
    } else if (eventInfo.checkCommandTalk()) {
        if (mOrder == 2 || mOrder == 1) {
            mTalking = 1;
            executeSetMode(1);
        }
    }
}

/* 00002360-00002444       .text eventOrder__12daNpcBmcon_cFv */
void daNpcBmcon_c::eventOrder() {
    if (mOrder == 2 || mOrder == 1) {
        eventInfo.onCondition(dEvtCnd_CANTALK_e);
        eventInfo.onCondition(dEvtCnd_CANTALKITEM_e);
        if (mOrder == 2) {
            fopAcM_orderSpeakEvent(this);
        }
    } else if (mOrder == 3) {
        fopAcM_orderChangeEventId(dComIfGp_getPlayer(0), this, mEventIdx[0], 0, 0xFFFF);
    } else if (mOrder == 4) {
        fopAcM_orderChangeEventId(dComIfGp_getPlayer(0), this, mEventIdx[1], 0, 0xFFFF);
    } else if (mOrder == 6) {
        fopAcM_orderChangeEventId(dComIfGp_getPlayer(0), this, mEventIdx[1], 0, 0xFFFF);
    }
}

/* 00002444-000024C8       .text eventMove__12daNpcBmcon_cFv */
void daNpcBmcon_c::eventMove() {
    if (!chkEndEvent()) {
        bool attnFlag = mEventCut.getAttnFlag();
        if (mEventCut.cutProc()) {
            if (!mEventCut.getAttnFlag()) {
                mEventCut.setAttnFlag(attnFlag);
            }
        } else {
            privateCut();
            setAnmFromMsgTag();
        }
    } else {
        executeSetMode(0);
    }
}

/* 000024C8-000025F8       .text privateCut__12daNpcBmcon_cFv */
void daNpcBmcon_c::privateCut() {
    static char* cut_name_tbl[] = {
        "MES_SET",
        "GET_ITEM",
    };
    int staff_idx = dComIfGp_evmng_getMyStaffId(l_npc_staff_id[mNpcNo]);
    if (staff_idx == -1) {
        return;
    }
    mActIdx = dComIfGp_evmng_getMyActIdx(staff_idx, cut_name_tbl, 2, 1, 0);
    if (mActIdx == -1) {
        dComIfGp_evmng_cutEnd(staff_idx);
        return;
    }
    if (dComIfGp_evmng_getIsAddvance(staff_idx)) {
        switch (mActIdx) {
        case 0:
            eventMesSetInit(staff_idx);
            break;
        case 1:
            eventGetItemInit();
            break;
        }
    }
    BOOL end;
    switch (mActIdx) {
    case 0:
        end = eventMesSet();
        break;
    default:
        end = TRUE;
        break;
    }
    if (end) {
        dComIfGp_evmng_cutEnd(staff_idx);
    }
}

/* 000025F8-00002A48       .text eventMesSetInit__12daNpcBmcon_cFi */
void daNpcBmcon_c::eventMesSetInit(int staffIdx) {
    int* pData = dComIfGp_evmng_getMyIntegerP(staffIdx, "MsgNo");
    if (pData == NULL) {
        mpMsgNo++;
        setMessage(*mpMsgNo);
        return;
    }

    mpMsgNo = NULL;
    switch (*pData) {
    case 0:
        setMessage(getMsg());
        break;
    case 1:
        // Result of the flight, told right after landing.
        switch (mResult) {
        case 0:
            dComIfGp_setMessageCountNumber(mFlyDist);
            setMessage(0x2AB2);
            dComIfGp_getVibration().StartShock(8, 1, cXyz(0.0f, 1.0f, 0.0f));
            dComIfGp_getVibration().StartShock(4, 0x1E, cXyz(0.0f, 1.0f, 0.0f));
            mDoAud_seStart(JA_SE_BIRDMAN_GOAL_END, NULL, 0, 0);
            break;
        case 1:
            dComIfGp_setMessageCountNumber(mFlyDist);
            setMessage(0x2AB3);
            dComIfGp_getVibration().StartShock(8, 1, cXyz(0.0f, 1.0f, 0.0f));
            dComIfGp_getVibration().StartShock(4, 0x1E, cXyz(0.0f, 1.0f, 0.0f));
            mDoAud_seStart(JA_SE_BIRDMAN_FALL_END, NULL, 0, 0);
            break;
        case 2:
            setMessage(0x2AB0);
            break;
        case 3:
            setMessage(0x2AB5);
            break;
        }
        dComIfGs_onEventBit(0x2901);
        dComIfGs_onTmpBit(0x0210);
        break;
    case 2:
        switch (mResult) {
        case 0:
            setMessage(0x2AB4);
            break;
        case 1:
            dComIfGp_setMessageCountNumber(mFlyDist);
            setMessage(0x2AA6);
            break;
        case 2:
            setMessage(0x2AB0);
            break;
        case 3:
            setMessage(0x2AB5);
            break;
        }
        break;
    case 10:
        switch (dComIfGs_getTmpReg(0xF903)) {
        case 0:
            if (dComIfGs_isEventBit(0x2B40)) {
                mpMsgNo = l_msg_bmcon1_goal;
            } else {
                dComIfGs_onEventBit(0x2B40);
                mpMsgNo = l_msg_bmcon1_1st_goal;
            }
            break;
        case 1:
            if (dComIfGs_isEventBit(0x2B40)) {
                setMessage(0x2AAF);
            } else {
                int rank = (getFlyDistNow() * 6) / 256;
                if (rank > 4) {
                    rank = 4;
                }
#if TARGET_PC
                if (rank < 0) {
                    rank = 0;
                }
#endif
                setMessage(l_msg_bmcon1_result[rank]);
            }
            break;
        case 2:
            setMessage(0x2AB1);
            break;
        case 3:
            setMessage(0x2AB6);
            break;
        }
        break;
    default:
        setMessage(*pData);
        break;
    }

    if (mpMsgNo != NULL) {
        setMessage(*mpMsgNo);
    }
}

/* 00002A48-00002ADC       .text eventMesSet__12daNpcBmcon_cFv */
BOOL daNpcBmcon_c::eventMesSet() {
    u16 status = talk2(0);
    if (status == fopMsgStts_BOX_CLOSED_e) {
        if (mItemFlags & 1) {
            mItemFlags &= ~1;
            mItemNo = 7;
            mOrder = 6;
        } else if (mItemFlags & 2) {
            mItemFlags &= ~2;
            mItemNo = 5;
            mOrder = 6;
        }
    }
    return status == fopMsgStts_BOX_CLOSED_e;
}

/* 00002ADC-00002B38       .text eventGetItemInit__12daNpcBmcon_cFv */
void daNpcBmcon_c::eventGetItemInit() {
    fpc_ProcID itemId = fopAcM_createItemForPresentDemo(&current.pos, mItemNo, 0, -1, current.roomNo);
    if (itemId != fpcM_ERROR_PROCESS_ID_e) {
        dComIfGp_event_setItemPartnerId(itemId);
    }
}

/* 00002B38-00002C8C       .text talk2__12daNpcBmcon_cFi */
u16 daNpcBmcon_c::talk2(int i_param) {
    u16 msg_status = 0xFF;
    if (mCurrMsgBsPcId == fpcM_ERROR_PROCESS_ID_e) {
        if (i_param == 1) {
            mCurrMsgNo = getMsg();
        }
        mCurrMsgBsPcId = fopMsgM_messageSet(mCurrMsgNo, this);
        mpCurrMsg = NULL;
        mPrevMsgStatus = 0xFFFF;
    } else if (mpCurrMsg != NULL) {
        msg_status = mpCurrMsg->mStatus;
        switch (msg_status) {
        case fopMsgStts_MSG_DISPLAYED_e:
            mpCurrMsg->mStatus = next_msgStatus(&mCurrMsgNo);
            if (mpCurrMsg->mStatus == fopMsgStts_MSG_CONTINUES_e) {
                fopMsgM_messageSet(mCurrMsgNo);
            }
            break;
        case fopMsgStts_MSG_TYPING_e:
            if (mPrevMsgStatus == fopMsgStts_MSG_CONTINUES_e || mPrevMsgStatus == fopMsgStts_BOX_OPENING_e) {
                chkMsg();
            }
            break;
        case fopMsgStts_BOX_CLOSED_e:
            mpCurrMsg->mStatus = fopMsgStts_MSG_DESTROYED_e;
            mCurrMsgBsPcId = fpcM_ERROR_PROCESS_ID_e;
            break;
        }
        mPrevMsgStatus = msg_status;
        anmAtr(msg_status);
    } else {
        mpCurrMsg = fopMsgM_SearchByID(mCurrMsgBsPcId);
    }
    return msg_status;
}

/* 00002C8C-00002E58       .text next_msgStatus__12daNpcBmcon_cFPUl */
u16 daNpcBmcon_c::next_msgStatus(u32* pMsgNo) {
    u16 ret = fopMsgStts_MSG_CONTINUES_e;
    if (*pMsgNo == 0x2AB4) {
        *pMsgNo = 0x2AFF;
        return ret;
    }
    if (mpMsgNo == NULL) {
        return fopMsgStts_MSG_ENDS_e;
    }

    mpMsgNo++;
    switch (*mpMsgNo) {
    case 0:
        mpMsgNo = NULL;
        ret = fopMsgStts_MSG_ENDS_e;
        break;
    case 1:
        // "Do you want to try?" (first time)
        if (mpCurrMsg->mSelectNum == 0) {
            if (dComIfGs_getRupee() < dComIfGp_getMessageRupee()) {
                mpMsgNo = l_msg_bmcon1_not_rupee;
            } else {
                mpMsgNo = l_msg_bmcon1_appear;
                dComIfGp_setItemRupeeCount(-dComIfGp_getMessageRupee());
            }
        } else {
            mpMsgNo = l_msg_bmcon1_not_appear;
        }
        *pMsgNo = *mpMsgNo;
        break;
    case 2:
        // "Do you want to try?" (again)
        if (mpCurrMsg->mSelectNum == 0) {
            if (dComIfGs_getRupee() < dComIfGp_getMessageRupee()) {
                mpMsgNo = l_msg_bmcon1_not_rupee;
            } else {
                mpMsgNo = l_msg_bmcon1_appear2;
                dComIfGp_setItemRupeeCount(-dComIfGp_getMessageRupee());
            }
        } else {
            mpMsgNo = l_msg_bmcon1_not_appear2;
        }
        *pMsgNo = *mpMsgNo;
        break;
    case 3:
        // Paid: refill the magic meter and start the contest when the message closes.
        dComIfGp_setItemMagicCount(dComIfGs_getMaxMagic());
        mGameStart = 1;
        mpMsgNo = NULL;
        ret = fopMsgStts_MSG_ENDS_e;
        break;
    case 4:
        mItemFlags |= 1;
        ret = fopMsgStts_MSG_ENDS_e;
        break;
    case 5:
        mItemFlags |= 2;
        ret = fopMsgStts_MSG_ENDS_e;
        break;
    default:
        *pMsgNo = *mpMsgNo;
        break;
    }
    return ret;
}

/* 00002E58-0000301C       .text getMsg__12daNpcBmcon_cFv */
u32 daNpcBmcon_c::getMsg() {
    u32 ret = 0;
    mpMsgNo = NULL;
    if (!dComIfGp_event_chkTalkXY()) {
        switch (mNpcNo) {
        case 0:
            if (mGameStart != 0) {
                mpMsgNo = l_msg_bmcon1_talk;
            } else if (!dComIfGs_isEventBit(0x2901)) {
                mpMsgNo = l_msg_bmcon1_1st_appear;
            } else if (isClear()) {
                mpMsgNo = l_msg_bmcon1_cleared;
                dComIfGp_setMessageCountNumber(getFlyDistMax());
            } else {
                dComIfGp_setMessageCountNumber(getFlyDistMax());
                mpMsgNo = l_msg_bmcon1_2nd;
            }
            break;
        case 1:
            if (!dComIfGs_isEventBit(0x2A40)) {
                mpMsgNo = l_msg_bmcon2_2st_talk;
                dComIfGs_onEventBit(0x2A40);
            } else if (isClear()) {
                mpMsgNo = l_msg_bmcon2_cleared;
            } else if (dComIfGs_isEventBit(0x2901)) {
                dComIfGp_setMessageCountNumber(getFlyDistMax());
                mpMsgNo = l_msg_bmcon2_appear;
            } else {
                mpMsgNo = l_msg_bmcon2_talk;
            }
            break;
        }
    }
    if (mpMsgNo != NULL) {
        ret = *mpMsgNo;
    }
    return ret;
}

/* 0000301C-00003098       .text chkMsg__12daNpcBmcon_cFv */
void daNpcBmcon_c::chkMsg() {
    switch (mCurrMsgNo) {
    case 0x2AB2:
        mDoAud_bgmStart(JA_BGM_BIRDMAN_GOAL);
        break;
    case 0x2AB3:
        mDoAud_bgmStart(JA_BGM_BIRDMAN_FAIL);
        break;
    }
}

/* 00003098-000030A0       .text setMessage__12daNpcBmcon_cFUl */
void daNpcBmcon_c::setMessage(u32 msgNo) {
    mCurrMsgNo = msgNo;
}

/* 000030A0-00003158       .text setAnmFromMsgTag__12daNpcBmcon_cFv */
void daNpcBmcon_c::setAnmFromMsgTag() {
    switch (dComIfGp_getMesgAnimeAttrInfo()) {
    case 0:
        setAnmTbl(&l_npc_anm_wait);
        break;
    case 5:
        setAnmTbl(&l_npc_anm_wait2);
        break;
    case 6:
        setAnmTbl(&l_npc_anm_talk);
        break;
    case 9:
        setAnmTbl(&l_npc_anm_talk2);
        break;
    case 14:
        mFollowPlayer = 0;
        setAnmTbl(&l_npc_anm_talk3);
        break;
    case 18:
        setAnmTbl(&l_npc_anm_con1);
        break;
    case 19:
        setAnmTbl(&l_npc_anm_con2);
        break;
    }
    dComIfGp_setMesgAnimeAttrInfo(0xFF);
}

/* 00003158-00003178       .text getPrmNpcNo__12daNpcBmcon_cFv */
u8 daNpcBmcon_c::getPrmNpcNo() {
    s8 npcNo = argument;
    if (npcNo < 0 || npcNo >= 2) {
        return 0;
    }
    return npcNo;
}

/* 00003178-000031A4       .text getPrmRailID__12daNpcBmcon_cFv */
u8 daNpcBmcon_c::getPrmRailID() {
    return daObj::PrmAbstract<Prm_e>(this, PRM_RAIL_ID_W, PRM_RAIL_ID_S);
}

/* 000031A4-0000322C       .text setMtx__12daNpcBmcon_cFv */
void daNpcBmcon_c::setMtx() {
    J3DModel* model = mpMorf->getModel();
    model->setBaseScale(scale);
    mDoMtx_stack_c::transS(current.pos);
    mDoMtx_stack_c::YrotM(current.angle.y);
    mpMorf->getModel()->setBaseTRMtx(mDoMtx_stack_c::get());
}

/* 0000322C-0000356C       .text chkAttention__12daNpcBmcon_cFv */
void daNpcBmcon_c::chkAttention() {
    mNear = 0;
    if (mEventCut.getAttnFlag()) {
        mEyePos = mEventCut.getAttnPos();
        mLookMode = 1;
        if (mTurnBody != 0) {
            mHeadOnlyFollow = false;
            m_jnt.setTrn();
        } else {
            mHeadOnlyFollow = true;
        }
        if (mPlayerNear == 0) {
            mPlayerNear = 1;
        }
    } else {
        fopAc_ac_c* player = dComIfGp_getLinkPlayer();
        f32 attnDist = mAttnDist;
        s32 attnAngle = mAttnAngle;
        f32 distXZ;
        s16 angle;
        dNpc_calc_DisXZ_AngY(current.pos, player->current.pos, &distXZ, &angle);
        if (mPlayerNear != 0) {
            attnDist += 40.0f;
            attnAngle += 0x71C;
        }
        angle -= shape_angle.y;
        if (attnDist > distXZ && attnAngle > abs(angle) && player->current.pos.y > current.pos.y - 200.0f) {
            mEyePos = dNpc_playerEyePos(l_npc_dat[mNpcNo].mEyeYOffset);
            mLookMode = 1;
            if (mTurnBody != 0) {
                mHeadOnlyFollow = false;
            } else {
                mHeadOnlyFollow = true;
            }
            if (mFollowPlayer == 0) {
                mTargetYRot = mHomeAngleY;
                mHeadOnlyFollow = false;
                mLookMode = 2;
                m_jnt.setTrn();
            }
            if (mPlayerNear == 0) {
                mPlayerNear = 1;
            }
        } else {
            if (mPlayerNear == 1) {
                mPlayerNear = 0;
                mLookAwayTimer = l_npc_dat[mNpcNo].mLookAwayTime;
            }
            if (l_npc_dat[mNpcNo].mNearDist > distXZ) {
                mEyePos = dNpc_playerEyePos(l_npc_dat[mNpcNo].mEyeYOffset);
                mLookMode = 1;
                if (mTurnBody != 0) {
                    mHeadOnlyFollow = false;
                } else {
                    mHeadOnlyFollow = true;
                }
                if (mFollowPlayer == 0) {
                    mTargetYRot = mHomeAngleY;
                    mHeadOnlyFollow = false;
                    mLookMode = 2;
                    m_jnt.setTrn();
                }
                mNear = 1;
            } else {
                mLookMode = 0;
                if (mLookAwayTimer != 0) {
                    mLookAwayTimer--;
                } else {
                    mTargetYRot = mHomeAngleY;
                    mHeadOnlyFollow = false;
                    mLookMode = 2;
                    m_jnt.setTrn();
                }
            }
        }
    }
    mLookSpeed = l_npc_dat[mNpcNo].mLookSpeed;
}

/* 0000356C-000036B8       .text lookBack__12daNpcBmcon_cFv */
void daNpcBmcon_c::lookBack() {
    s16 target = mLookSpeed;
    s16 desiredYRot = current.angle.y;
    cXyz* dstPos = NULL;
    cXyz newDes;
    cXyz eyePosFollow = eyePos;
    bool headOnlyFollow = mHeadOnlyFollow;

    switch (mLookMode) {
    case 1:
        newDes = mEyePos;
        dstPos = &newDes;
        break;
    case 2:
        desiredYRot = mTargetYRot;
        break;
    }

    if (mTalking != 0 && mTurnBody != 0) {
        headOnlyFollow = false;
        m_jnt.setTrn();
    }
    if (m_jnt.trnChk()) {
        if (mEventCut.getTurnSpeed() != 0) {
            target = mEventCut.getTurnSpeed();
        }
        cLib_addCalcAngleS2(&mLookAtMaxVel, target, 4, 0x800);
    } else {
        mLookAtMaxVel = 0;
    }
    m_jnt.lookAtTarget(&current.angle.y, dstPos, eyePosFollow, desiredYRot, mLookAtMaxVel, headOnlyFollow);
    shape_angle = current.angle;
}

/* 000036B8-00003794       .text playAnm__12daNpcBmcon_cFv */
void daNpcBmcon_c::playAnm() {
    mAnmFlags &= ~1;
    mpArmMorf->play(NULL, 0, 0);
    if (mpMorf->play(NULL, 0, 0) && mpAnmDat != NULL && mAnmTimer > 0) {
        mAnmTimer--;
        if (mAnmTimer == 0) {
            mpAnmDat++;
            if (setAnmTbl(mpAnmDat)) {
                mAnmFlags |= 1;
            }
        } else {
            setAnm(mpAnmDat->mBckIdx, J3DFrameCtrl::EMode_NONE, 0.0f);
        }
    }
}

/* 00003794-000038C0       .text setAnm__12daNpcBmcon_cFUcif */
void daNpcBmcon_c::setAnm(u8 bckIdx, int loopMode, f32 morf) {
    if (mNextMorf >= 0.0f) {
        morf = mNextMorf;
        mNextMorf = -1.0f;
    }
    const char* arcName = l_arcname_tbl[mNpcNo];
    mpMorf->setAnm((J3DAnmTransform*)dComIfG_getObjectIDRes(arcName, l_bck_ix_tbl[bckIdx]), loopMode, morf,
                   1.0f, 0.0f, -1.0f, NULL);
    mpArmMorf->setAnm((J3DAnmTransform*)dComIfG_getObjectIDRes(arcName, l_arm_bck_ix_tbl[bckIdx]), loopMode,
                      morf, 1.0f, 0.0f, -1.0f, NULL);
    mBckIdx = bckIdx;
}

/* 000038C0-00003960       .text setAnmTbl__12daNpcBmcon_cFP12sBmconAnmDat */
BOOL daNpcBmcon_c::setAnmTbl(sBmconAnmDat* i_anmDat) {
    if (i_anmDat->mBckIdx == 0xFF) {
        mpAnmDat = NULL;
        return TRUE;
    }
    mpAnmDat = i_anmDat;
    mAnmTimer = mpAnmDat->mTimer;
    int loopMode = J3DFrameCtrl::EMode_LOOP;
    if (mAnmTimer > 0) {
        loopMode = J3DFrameCtrl::EMode_NONE;
    }
    if (mBckIdx != mpAnmDat->mBckIdx || loopMode == J3DFrameCtrl::EMode_NONE) {
        setAnm(mpAnmDat->mBckIdx, loopMode, mpAnmDat->mMorf);
    }
    return FALSE;
}

/* 00003960-00003968       .text XyCheckCB__12daNpcBmcon_cFi */
s16 daNpcBmcon_c::XyCheckCB(int) {
    return FALSE;
}

/* 00003968-000039E0       .text setCollision__12daNpcBmcon_cFP8dCcD_Cyl4cXyzff */
void daNpcBmcon_c::setCollision(dCcD_Cyl* cyl, cXyz center, f32 radius, f32 height) {
    cyl->SetC(center);
    cyl->SetR(radius);
    cyl->SetH(height);
    dComIfG_Ccsp()->Set(cyl);
}

/* 000039E0-00003A7C       .text calcFlyDist__12daNpcBmcon_cFv */
cXyz daNpcBmcon_c::calcFlyDist() {
    // Player position relative to the platform, rotated so +X points along the flight course.
    cXyz pos = dComIfGp_getLinkPlayer()->current.pos;
    VECSubtract(&pos, &l_bmcon_pos_tbl[0], &pos);
    mDoMtx_stack_c::YrotS(-0x6000);
    cXyz dist;
    mDoMtx_stack_c::multVec(&pos, &dist);
    return dist;
}

/* 00003A7C-00003AE8       .text getFlyDistMax__12daNpcBmcon_cFv */
s16 daNpcBmcon_c::getFlyDistMax() {
    u8 lo = dComIfGs_getEventReg(0xA7FF);
    u8 hi = dComIfGs_getEventReg(0xA8FF);
    return (s16)(lo + (hi << 8));
}

/* 00003AE8-00003B6C       .text setFlyDistMax__12daNpcBmcon_cFs */
void daNpcBmcon_c::setFlyDistMax(s16 dist) {
    dComIfGs_setEventReg(0xA7FF, dist % 256);
    dComIfGs_setEventReg(0xA8FF, dist / 256);
}

/* 00003B6C-00003BD8       .text getFlyDistNow__12daNpcBmcon_cFv */
s16 daNpcBmcon_c::getFlyDistNow() {
    u8 lo = dComIfGs_getTmpReg(0xFBFF);
    u8 hi = dComIfGs_getTmpReg(0xFAFF);
    return (s16)(lo + (hi << 8));
}

/* 00003BD8-00003C5C       .text setFlyDistNow__12daNpcBmcon_cFs */
void daNpcBmcon_c::setFlyDistNow(s16 dist) {
    dComIfGs_setTmpReg(0xFBFF, dist % 256);
    dComIfGs_setTmpReg(0xFAFF, dist / 256);
}

/* 00003C5C-00003DC4       .text chkEndEvent__12daNpcBmcon_cFv */
BOOL daNpcBmcon_c::chkEndEvent() {
    switch (mNpcNo) {
    case 0:
        if (dComIfGp_evmng_endCheck(mEventIdx[0]) && dComIfGs_getTmpReg(0xF903) != 0) {
            dComIfGp_event_reset();
            mFollowPlayer = l_npc_dat[mNpcNo].field_0x4B;
            return TRUE;
        }
        if (dComIfGp_evmng_endCheck(mEventIdx[1])) {
            dComIfGp_event_reset();
            mFollowPlayer = l_npc_dat[mNpcNo].field_0x4B;
            return TRUE;
        }
        break;
    case 1:
        if (dComIfGp_evmng_endCheck(mEventIdx[0]) || dComIfGp_evmng_endCheck(mEventIdx[1])) {
            dComIfGp_event_reset();
            mFollowPlayer = l_npc_dat[mNpcNo].field_0x4B;
            return TRUE;
        }
        break;
    }
    return FALSE;
}

/* 00003DC4-00003DFC       .text isClear__12daNpcBmcon_cFv */
BOOL daNpcBmcon_c::isClear() {
    return dComIfGs_isEventBit(0x2B40) != 0;
}

/* 00003DFC-00003E1C       .text daNpc_BmconCreate__FPv */
static cPhs_State daNpc_BmconCreate(void* i_this) {
    return ((daNpcBmcon_c*)i_this)->_create();
}

/* 00003E1C-00003E40       .text daNpc_BmconDelete__FPv */
static BOOL daNpc_BmconDelete(void* i_this) {
    return ((daNpcBmcon_c*)i_this)->_delete();
}

/* 00003E40-00003E64       .text daNpc_BmconExecute__FPv */
static BOOL daNpc_BmconExecute(void* i_this) {
    return ((daNpcBmcon_c*)i_this)->_execute();
}

/* 00003E64-00003E88       .text daNpc_BmconDraw__FPv */
static BOOL daNpc_BmconDraw(void* i_this) {
    return ((daNpcBmcon_c*)i_this)->_draw();
}

/* 00003E88-00003E90       .text daNpc_BmconIsDelete__FPv */
static BOOL daNpc_BmconIsDelete(void*) {
    return TRUE;
}

static actor_method_class daNpc_BmconMethodTable = {
    (process_method_func)daNpc_BmconCreate,
    (process_method_func)daNpc_BmconDelete,
    (process_method_func)daNpc_BmconExecute,
    (process_method_func)daNpc_BmconIsDelete,
    (process_method_func)daNpc_BmconDraw,
};

actor_process_profile_definition g_profile_NPC_BMCON1 = {
    /* Layer ID     */ fpcLy_CURRENT_e,
    /* List ID      */ 0x0007,
    /* List Prio    */ fpcPi_CURRENT_e,
    /* Proc Name    */ fpcNm_NPC_BMCON1_e,
    /* Proc SubMtd  */ &g_fpcLf_Method.base,
    /* Size         */ sizeof(daNpcBmcon_c),
    /* Size Other   */ 0,
    /* Parameters   */ 0,
    /* Leaf SubMtd  */ &g_fopAc_Method.base,
    /* Draw Prio    */ fpcDwPi_NPC_BMCON1_e,
    /* Actor SubMtd */ &daNpc_BmconMethodTable,
    /* Status       */ fopAcStts_CULL_e | fopAcStts_UNK40000_e,
    /* Group        */ fopAc_ACTOR_e,
    /* Cull Type    */ fopAc_CULLBOX_CUSTOM_e,
};
