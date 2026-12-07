/**
 * d_a_npc_sv.cpp
 * NPC - Salvage Corp group members
 */

#include "d/dolzel_rel.h" // IWYU pragma: keep
#include "d/actor/d_a_npc_sv.h"
#include "m_Do/m_Do_ext.h"
#include "m_Do/m_Do_mtx.h"
#include "m_Do/m_Do_audio.h"
#include "d/actor/d_a_obj_ikada.h"
#include "d/d_com_inf_game.h"
#include "d/d_com_lib_game.h"
#include "d/d_item_data.h"

const char daNpcSv_c::m_arcname[] = "Sv";

static const int l_bmd_ix_tbl[] = {
    0x01,
    0x01,
    0x01,
    0x01,
};

static const int l_bck_ix_tbl[][6] = {
    {0x0C, 0x08, 0x09, 0x0A, 0x0E, 0x06},
    {0x0D, 0x05, 0x0B, 0x04, 0x03, 0x07},
    {0x0D, 0x05, 0x0B, 0x04, 0x03, 0x07},
    {0x0D, 0x05, 0x0B, 0x04, 0x03, 0x07},
};

static char* l_npc_staff_id[] = {
    "Sv0",
    "Sv1",
    "Sv2",
    "Sv3",
};

static const char* l_arcname_tbl[] = {
    "Sv",
    "Sv",
    "Sv",
    "Sv",
};

static sSvAnmDat l_npc_anm_wait[] = {
    {0x00, 0x08, 0xFF},
};

static sSvAnmDat l_npc_anm_talk[] = {
    {0x01, 0x08, 0xFF},
};

static sSvAnmDat l_npc_anm_talk2[] = {
    {0x02, 0x08, 0xFF},
};

static sSvAnmDat l_npc_anm_talk3[] = {
    {0x03, 0x08, 0xFF},
};

static sSvAnmDat l_npc_anm_ya1[] = {
    {0x04, 0x08, 0x01},
    {0x00, 0x08, 0xFF},
};

static sSvAnmDat l_npc_anm_ya2[] = {
    {0x04, 0x08, 0x01},
    {0x01, 0x08, 0xFF},
};

static sSvAnmDat l_npc_anm_mawasi[] = {
    {0x05, 0x00, 0xFF},
};

static sSvAnmDat l_npc_anm_kyoro[] = {
    {0x01, 0x08, 0xFF},
};

static sSvAnmDat l_npc_anm_unun[] = {
    {0x02, 0x08, 0x01},
    {0xFF, 0x08, 0x00},
};

static sSvAnmDat l_npc_anm_sisi[] = {
    {0x03, 0x08, 0x01},
    {0xFF, 0x08, 0x00},
};

static sSvAnmDat l_npc_anm_byebye[] = {
    {0x04, 0x08, 0x01},
    {0xFF, 0x08, 0x00},
};

static sSvAnmDat l_npc_anm_shi[] = {
    {0x05, 0x08, 0x01},
    {0xFF, 0x08, 0x00},
};

static sSvAnmDat* l_npc_anm_sv1_tbl[] = {
    l_npc_anm_wait,
    l_npc_anm_kyoro,
    l_npc_anm_unun,
    l_npc_anm_sisi,
    l_npc_anm_byebye,
    l_npc_anm_shi,
};

static u32 l_npc_se_sv1_tbl[] = {
    0,
    0,
    JA_SE_CV_SALV_CRUE_AGREE,
    JA_SE_CV_SALV_CRUE_SI,
    JA_SE_CV_SALV_CRUE_BYE,
    0,
};

struct NpcDatStruct {
    /* 0x00 */ s16 mMax_head_x;
    /* 0x02 */ s16 mMax_head_y;
    /* 0x04 */ s16 mMax_backbone_x;
    /* 0x06 */ s16 mMax_backbone_y;
    /* 0x08 */ s16 mMin_head_x;
    /* 0x0A */ s16 mMin_head_y;
    /* 0x0C */ s16 mMin_backbone_x;
    /* 0x0E */ s16 mMin_backbone_y;
    /* 0x10 */ s16 mMax_turn_step;
    /* 0x12 */ s16 field_0x12;
    /* 0x14 */ f32 mModelOffsX;
    /* 0x18 */ f32 mModelOffsY;
    /* 0x1C */ f32 mModelOffsZ;
    /* 0x20 */ f32 mPlayerEyeOffs;
    /* 0x24 */ f32 mAttnOffsY;
    /* 0x28 */ f32 mEyeOffsY;
    /* 0x2C */ f32 mAttnDist;
    /* 0x30 */ f32 mLookDist;
    /* 0x34 */ s16 mAttnAngle;
    /* 0x36 */ s16 mTurnSpeed;
    /* 0x38 */ f32 mCylR;
    /* 0x3C */ f32 mCylH;
    /* 0x40 */ s16 mLookTimer;
    /* 0x42 */ u8 m42;
    /* 0x43 */ u8 m43;
}; // Size: 0x44

static NpcDatStruct l_npc_dat[] = {
    {
        0x0FA0, 0x1770, 0x0000, 0x1F40,
        (s16)0x0000, (s16)0xE890, (s16)0xF448, (s16)0xE0C0,
        0x03E8, 0,
        0.0f, -5.0f, 0.0f,
        0.0f,
        185.0f, 150.0f,
        600.0f, 1500.0f,
        0x7FFF, 0x03E8,
        60.0f, 150.0f,
        0x001E, 1, 1,
    },
    {
        0x1000, 0x0000, 0x0000, 0x0000,
        (s16)0xF000, 0x0000, 0x0000, 0x0000,
        0x0800, 0,
        0.0f, 0.0f, 0.0f,
        0.0f,
        180.0f, 150.0f,
        0.0f, 0.0f,
        0x7FFF, 0x0800,
        60.0f, 150.0f,
        0x001E, 0, 1,
    },
    {
        0x1000, 0x0000, 0x0000, 0x0000,
        (s16)0xF000, 0x0000, 0x0000, 0x0000,
        0x0800, 0,
        0.0f, 0.0f, 0.0f,
        0.0f,
        180.0f, 150.0f,
        0.0f, 0.0f,
        0x7FFF, 0x0800,
        60.0f, 150.0f,
        0x001E, 0, 1,
    },
    {
        0x1000, 0x0000, 0x0000, 0x0000,
        (s16)0xF000, 0x0000, 0x0000, 0x0000,
        0x0800, 0,
        0.0f, 0.0f, 0.0f,
        0.0f,
        180.0f, 150.0f,
        0.0f, 0.0f,
        0x4000, 0x0800,
        60.0f, 150.0f,
        0x001E, 0, 1,
    },
};

static u32 l_msg_sv_p1_1st_talk1[] = {
    0x34BD, 0x34BE, 0x34BF, 0x34C0, 0x0002, 0x34C1, 0x34C2, 0x34C3,
    0x0001, 0x34C4, 0x34E8, 0x0002, 0x34C5, 0x0004, 0x0000,
};

static u32 l_msg_sv_p1_1st_talk2[] = {
    0x34BD, 0x34BE, 0x34BF, 0x34C0, 0x0002, 0x34C1, 0x34C2, 0x34C3,
    0x0001, 0x34C6, 0x34E9, 0x0002, 0x34C7, 0x0004, 0x0000,
};

static u32 l_msg_sv_p1_2nd_talk1[] = {
    0x34C8, 0x34C9, 0x34EA, 0x0002, 0x34CA, 0x0004, 0x0000,
};

static u32 l_msg_sv_p1_2nd_talk2[] = {
    0x34C8, 0x34CB, 0x0002, 0x34CC, 0x0004, 0x0000,
};

static u32 l_msg_sv_p1_3rd_talk1[] = {
    0x34CD, 0x34D0, 0x0002, 0x34D1, 0x0003, 0x0000,
};

static u32 l_msg_sv_p1_3rd_talk2[] = {
    0x34CD, 0x34CE, 0x0002, 0x34CF, 0x0003, 0x0000,
};

static u32 l_msg_sv_p2_1st_talk[] = {
    0x34D9, 0x34DA, 0x34DB, 0x0002, 0x34DC, 0x0004, 0x0000,
};

static u32 l_msg_sv_p2_2nd_talk[] = {
    0x34DD, 0x34DE, 0x0002, 0x34DF, 0x0003, 0x0000,
};

static u32 l_msg_sv_p3_1st_talk[] = {
    0x34D2, 0x34D3, 0x34D4, 0x0002, 0x34D5, 0x0004, 0x0000,
};

static u32 l_msg_sv_p3_2nd_talk[] = {
    0x34D6, 0x34D7, 0x0002, 0x34D8, 0x0003, 0x0000,
};

static u32 l_msg_sv_p4_1st_talk[] = {
    0x34E0, 0x34E1, 0x34E2, 0x34E3, 0x34E4, 0x0005, 0x0000,
};

static u32 l_msg_sv_p4_2nd_talk[] = {
    0x34E5, 0x34E6, 0x34E7, 0x0005, 0x0000,
};

static u32* l_msg_sv_talk_tbl[] = {
    l_msg_sv_p1_1st_talk1,
    l_msg_sv_p1_1st_talk2,
    l_msg_sv_p1_2nd_talk1,
    l_msg_sv_p1_2nd_talk2,
    l_msg_sv_p1_3rd_talk1,
    l_msg_sv_p1_3rd_talk2,
    l_msg_sv_p2_1st_talk,
    l_msg_sv_p2_2nd_talk,
    l_msg_sv_p3_1st_talk,
    l_msg_sv_p3_2nd_talk,
    l_msg_sv_p4_1st_talk,
    l_msg_sv_p4_2nd_talk,
};

static u16 l_msg_sv_flag_tbl[] = {
    0x0001, 0x0001, 0x0002, 0x0002, 0x0000, 0x0000,
    0x0004, 0x0000, 0x0008, 0x0000, 0x0010, 0x0000,
};

static s16 l_event_id_tbl[] = {
    0, 0, 1, 1, 1, 1,
    1, 1, 1, 1, 2, 2,
};

static int l_get_item_no[] = {
    dItemNo_COLLECT_MAP_26_e,
};

/* 00000078-0000021C       .text __ct__9daNpcSv_cFv */
daNpcSv_c::daNpcSv_c() {
    mNpcNo = getPrmNpcNo();
    mResFlag = 0;
    mMode = 0;
    mNextMorf = -1.0f;
    mLookMode = 0;
    mHeadOnlyFollow = true;
    m742 = 1;
    mBaseAngleY = home.angle.y;
    mAnmIdx = 0;
    mTalkFlag = 0;
    mIkadaFrame = 0;
    if (dComIfGs_checkGetItem(dItemNo_COLLECT_MAP_26_e)) {
        mTalkFlag |= 0x20;
    }
}

/* 00000528-00000640       .text daNpc_People_nodeCallBack__FP7J3DNodei */
static BOOL daNpc_People_nodeCallBack(J3DNode* node, int calcTiming) {
    if (calcTiming == J3DNodeCBCalcTiming_In) {
        J3DModel* model = j3dSys.getModel();
        daNpcSv_c* i_this = (daNpcSv_c*)model->getUserArea();
        J3DJoint* joint = (J3DJoint*)node;
        s32 jntNo = joint->getJntNo();

        MTXCopy(model->getAnmMtx(jntNo), *calc_mtx);

        if (jntNo == i_this->m_jnt.getHeadJntNum()) {
            mDoMtx_XrotM(*calc_mtx, i_this->m_jnt.getHead_y());
            mDoMtx_ZrotM(*calc_mtx, -i_this->m_jnt.getHead_x());
        }

        if (jntNo == i_this->m_jnt.getBackboneJntNum()) {
            mDoMtx_XrotM(*calc_mtx, i_this->m_jnt.getBackbone_y());
            mDoMtx_ZrotM(*calc_mtx, -i_this->m_jnt.getBackbone_x());
        }

        model->setAnmMtx(jntNo, *calc_mtx);
        MTXCopy(*calc_mtx, J3DSys::mCurrentMtx);
    }
    return TRUE;
}

/* 00000640-00000660       .text CheckCreateHeap__FP10fopAc_ac_c */
static BOOL CheckCreateHeap(fopAc_ac_c* i_this) {
    return static_cast<daNpcSv_c*>(i_this)->createHeap();
}

/* 00000660-000006B8       .text phase_1__FP9daNpcSv_c */
static cPhs_State phase_1(daNpcSv_c* i_this) {
    fopAcM_ct(i_this, daNpcSv_c);
    i_this->setResFlag(1);
    return cPhs_NEXT_e;
}

/* 000006B8-00000738       .text phase_2__FP9daNpcSv_c */
static cPhs_State phase_2(daNpcSv_c* i_this) {
    cPhs_State phase_state = dComIfG_resLoad(i_this->getPhaseP(), l_arcname_tbl[i_this->getNpcNo()]);
    if (phase_state == cPhs_COMPLEATE_e) {
        if (fopAcM_entrySolidHeap(i_this, CheckCreateHeap, 0x3800)) {
            return i_this->createInit();
        } else {
            i_this->mpMorf = NULL;
            return cPhs_ERROR_e;
        }
    }
    return phase_state;
}

/* 00000738-00000768       .text _create__9daNpcSv_cFv */
cPhs_State daNpcSv_c::_create() {
    static cPhs__Handler l_method[] = {
        (cPhs__Handler)phase_1,
        (cPhs__Handler)phase_2,
        NULL,
    };
    return dComLbG_PhaseHandler(&mPhs, l_method, this);
}

/* 00000768-00000A04       .text createHeap__9daNpcSv_cFv */
BOOL daNpcSv_c::createHeap() {
    J3DModelData* modelData = (J3DModelData*)dComIfG_getObjectIDRes(l_arcname_tbl[mNpcNo], l_bmd_ix_tbl[mNpcNo]);
    mpMorf = JKR_NEW mDoExt_McaMorf(
        modelData,
        NULL, NULL,
        (J3DAnmTransform*)dComIfG_getObjectIDRes(l_arcname_tbl[mNpcNo], l_bck_ix_tbl[mNpcNo][mAnmIdx]),
        J3DFrameCtrl::EMode_LOOP, 1.0f, 0, -1, 1, NULL,
        0x80000, 0x37441422
    );

    if (mpMorf == NULL || mpMorf->getModel() == NULL) {
        return FALSE;
    }

    m_jnt.setHeadJntNum(modelData->getJointName()->getIndex("head"));
    JUT_ASSERT(946, m_jnt.getHeadJntNum() >= 0);
    m_jnt.setBackboneJntNum(modelData->getJointName()->getIndex("backbone"));
    JUT_ASSERT(950, m_jnt.getBackboneJntNum() >= 0);

    for (u16 i = 0; i < modelData->getJointNum(); i++) {
        if (i == m_jnt.getHeadJntNum() || i == m_jnt.getBackboneJntNum()) {
            modelData->getJointNodePointer(i)->setCallBack(daNpc_People_nodeCallBack);
        }
    }

    mpMorf->getModel()->setUserArea((uintptr_t)this);
    mAcchCir.SetWall(30.0f, 30.0f);
    mObjAcch.Set(fopAcM_GetPosition_p(this), fopAcM_GetOldPosition_p(this), this, 1, &mAcchCir, fopAcM_GetSpeed_p(this), fopAcM_GetAngle_p(this), fopAcM_GetShapeAngle_p(this));
    return TRUE;
}

/* 00000A04-00000C74       .text createInit__9daNpcSv_cFv */
cPhs_State daNpcSv_c::createInit() {
    gravity = -9.0f;
    setAnmTbl(l_npc_anm_wait);
    mEventIdx[0] = dComIfGp_evmng_getEventIdx("SV_TALK_P1_1ST", 0xFF);
    mEventIdx[1] = dComIfGp_evmng_getEventIdx("SV_TALK_P1_2ND", 0xFF);
    mEventIdx[2] = dComIfGp_evmng_getEventIdx("SV_TALK_P4_1ST", 0xFF);
    eventInfo.setEventId(mEventIdx[l_event_id_tbl[getTalkNo()]]);
    mEventCut.setActorInfo2(l_npc_staff_id[mNpcNo], this);
    mTurnSpeed = 0;
    mTalkOrdered = 0;
    mbAttention = 0;
    mPlayerNear = 0;
    fopAcM_SetMtx(this, mpMorf->getModel()->getBaseTRMtx());
    fopAcM_setCullSizeBox(this, -70.0f, 0.0f, -70.0f, 70.0f, 200.0f, 70.0f);
    attention_info.distances[fopAc_Attn_TYPE_TALK_e] = 0xB1;
    attention_info.distances[fopAc_Attn_TYPE_SPEAK_e] = 0xB1;
    attention_info.flags = fopAc_Attn_LOCKON_TALK_e | fopAc_Attn_ACTION_SPEAK_e;
    m_jnt.setParam(
        l_npc_dat[mNpcNo].mMax_backbone_x,
        l_npc_dat[mNpcNo].mMax_backbone_y,
        l_npc_dat[mNpcNo].mMin_backbone_x,
        l_npc_dat[mNpcNo].mMin_backbone_y,
        l_npc_dat[mNpcNo].mMax_head_x,
        l_npc_dat[mNpcNo].mMax_head_y,
        l_npc_dat[mNpcNo].mMin_head_x,
        l_npc_dat[mNpcNo].mMin_head_y,
        l_npc_dat[mNpcNo].mMax_turn_step
    );
    m743 = l_npc_dat[mNpcNo].m42;
    m744 = l_npc_dat[mNpcNo].m43;
    mAttnDist = l_npc_dat[mNpcNo].mAttnDist;
    mAttnAngle = l_npc_dat[mNpcNo].mAttnAngle;
    setMtx();
    mpMorf->getModel()->calc();
    mStts.Init(0xFF, 0xFF, this);
    mCyl.Set(dNpc_cyl_src);
    mCyl.SetStts(&mStts);
    setCollision(&mCyl, current.pos, l_npc_dat[mNpcNo].mCylR, l_npc_dat[mNpcNo].mCylH);
    return cPhs_COMPLEATE_e;
}

/* 00000C74-00000CD8       .text _delete__9daNpcSv_cFv */
bool daNpcSv_c::_delete() {
    dComIfG_resDelete(&mPhsArcname, l_arcname_tbl[mNpcNo]);
    if (heap != NULL && mpMorf != NULL) {
        mpMorf->stopZelAnime();
    }
    return true;
}

/* 00000CD8-00000DAC       .text _draw__9daNpcSv_cFv */
bool daNpcSv_c::_draw() {
    J3DModel* model = mpMorf->getModel();
    g_env_light.settingTevStruct(TEV_TYPE_ACTOR, &current.pos, &tevStr);
    g_env_light.setLightTevColorType(model, &tevStr);
    mpMorf->updateDL();

    cXyz shadowPos(current.pos.x, current.pos.y + 150.0f, current.pos.z);
    mShadowId = dComIfGd_setShadow(
        mShadowId, 1, mpMorf->getModel(), &shadowPos, 800.0f, 20.0f,
        current.pos.y, mObjAcch.GetGroundH(), mObjAcch.m_gnd, &tevStr
    );
    return true;
}

static daNpcSv_c::InitFunc_t l_execute_init[] = {
    &daNpcSv_c::executeWaitInit,
    &daNpcSv_c::executeTalkInit,
};

static daNpcSv_c::MoveFunc_t moveProc[] = {
    &daNpcSv_c::executeWait,
    &daNpcSv_c::executeTalk,
};

/* 00000DAC-00000F90       .text _execute__9daNpcSv_cFv */
bool daNpcSv_c::_execute() {
    daObj_Ikada_c* ikada;
    fopAcM_SearchByID(parentActorID, (fopAc_ac_c**)&ikada);

    chkAttention();
    checkOrder();

    if (!dComIfGp_event_runCheck()) {
        (this->*moveProc[mMode])();
    } else {
        eventMove();
    }

    eventOrder();

    if (mNpcNo == 0 && mAnmIdx == 5) {
        // Turning the crane handle: follow the raft's crane animation frame.
        mpMorf->setFrame((s16)mIkadaFrame);
    } else {
        playAnm();
    }

    if (ikada != NULL) {
        mIkadaFrame = ikada->m1154;
    }

    mObjAcch.CrrPos(*dComIfG_Bgsp());
    setCollision(&mCyl, current.pos, l_npc_dat[mNpcNo].mCylR, l_npc_dat[mNpcNo].mCylH);

    attention_info.position.set(current.pos.x, current.pos.y + l_npc_dat[mNpcNo].mAttnOffsY, current.pos.z);
    eyePos.set(current.pos.x, current.pos.y + l_npc_dat[mNpcNo].mEyeOffsY, current.pos.z);

    lookBack();
    setMtx();
    return false;
}

/* 00000F90-00000FB8       .text executeCommon__9daNpcSv_cFv */
BOOL daNpcSv_c::executeCommon() {
    if (mbAttention) {
        mTalkState = 1;
    } else {
        mTalkState = 0;
    }
    return FALSE;
}

/* 00000FB8-00001000       .text executeSetMode__9daNpcSv_cFUc */
void daNpcSv_c::executeSetMode(u8 mode) {
    mMode = (this->*l_execute_init[mode])();
}

/* 00001000-00001080       .text executeWaitInit__9daNpcSv_cFv */
s32 daNpcSv_c::executeWaitInit() {
    setAnmTbl(l_npc_anm_wait);
    m_jnt.setParam(
        l_npc_dat[mNpcNo].mMax_backbone_x,
        l_npc_dat[mNpcNo].mMax_backbone_y,
        l_npc_dat[mNpcNo].mMin_backbone_x,
        l_npc_dat[mNpcNo].mMin_backbone_y,
        l_npc_dat[mNpcNo].mMax_head_x,
        l_npc_dat[mNpcNo].mMax_head_y,
        l_npc_dat[mNpcNo].mMin_head_x,
        l_npc_dat[mNpcNo].mMin_head_y,
        l_npc_dat[mNpcNo].mMax_turn_step
    );
    return 0;
}

/* 00001080-0000131C       .text executeWait__9daNpcSv_cFv */
void daNpcSv_c::executeWait() {
    daObj_Ikada_c* ikada;
    fopAcM_SearchByID(parentActorID, (fopAc_ac_c**)&ikada);
    if (ikada == NULL) {
        return;
    }

    if (mNpcNo == 0) {
        // The crane operator: stop turning the handle while the player is close.
        if (mPlayerNear) {
            mTalkState = 1;
            if (mPlayerNear != mPrevPlayerNear) {
                mTurnStop = 1;
            }
            ikada->m1166 = 1;
        } else {
            mTalkState = 0;
            mTurnStop = 0;
            ikada->m1166 = 0;
        }

        if (mTurnStop) {
            setAnmTbl(l_npc_anm_wait);
        } else {
            mTargetAngleY = ikada->shape_angle.y;
            current.angle.x = ikada->shape_angle.x;
            current.angle.z = ikada->shape_angle.z;
            mLookMode = 2;
            mHeadOnlyFollow = false;
            m_jnt.setTrn();
            setAnmTbl(l_npc_anm_mawasi);
        }
        mPrevPlayerNear = mPlayerNear;
    } else {
        m743 = 1;
        s32 mode = ikada->mCurMode;
        if (mode == 8 || mode == 9 || mode == 5) {
            mTargetAngleY = ikada->shape_angle.y;
            mLookMode = 2;
            mHeadOnlyFollow = false;
            m_jnt.setTrn();
        } else if (mode == 4 || mode == 6) {
            if (ikada->m1168 == 0) {
                mTargetAngleY = ikada->shape_angle.y + 0x4000;
            } else {
                mTargetAngleY = ikada->shape_angle.y - 0x4000;
            }
            mLookMode = 2;
            mHeadOnlyFollow = false;
            m_jnt.setTrn();
        } else {
            s16 angle;
            if (ikada->m1168 == 0) {
                angle = ikada->shape_angle.y + 0x4000;
            } else {
                angle = ikada->shape_angle.y - 0x4000;
            }
            if (current.angle.y == angle) {
                // Facing the side of the raft: look at the crane (daObj_Ikada_c::getCranePos()).
                mLookAtPos = ikada->m0474;
                mLookMode = 1;
                mHeadOnlyFollow = true;
                m743 = 0;
            } else {
                mTargetAngleY = angle;
                mLookMode = 2;
                mHeadOnlyFollow = false;
                m_jnt.setTrn();
            }
        }

        if (ikada->mCurMode == 7) {
            if (mCraneAnm == 0) {
                mCraneAnm = 1;
                setAnmTbl(l_npc_anm_sv1_tbl[1]);
            }
        } else if (mCraneAnm == 1) {
            mCraneAnm = 0;
            setAnmTbl(l_npc_anm_sv1_tbl[0]);
        }
    }
}

/* 0000131C-00001338       .text executeTalkInit__9daNpcSv_cFv */
s32 daNpcSv_c::executeTalkInit() {
    if (m742) {
        return 1;
    }
    return mMode;
}

/* 00001338-000013B8       .text executeTalk__9daNpcSv_cFv */
void daNpcSv_c::executeTalk() {
    executeCommon();
    if (talk2(1, this) == fopMsgStts_BOX_CLOSED_e) {
        mTalkOrdered = 0;
        mTurnStop = 0;
        executeSetMode(0);
        dComIfGp_event_reset();
    } else {
        setAnmFromMsgTag();
    }
}

/* 000013B8-000013EC       .text checkOrder__9daNpcSv_cFv */
void daNpcSv_c::checkOrder() {
    if (eventInfo.checkCommandDemoAccrpt()) {
        return;
    }
    if (eventInfo.checkCommandTalk() && (mTalkState == 2 || mTalkState == 1)) {
        mTalkOrdered = 1;
    }
}

/* 000013EC-00001458       .text eventOrder__9daNpcSv_cFv */
void daNpcSv_c::eventOrder() {
    if ((mTalkState == 2 || mTalkState == 1) && isTalkOK()) {
        eventInfo.onCondition(dEvtCnd_CANTALK_e);
        if (mTalkState == 2) {
            fopAcM_orderSpeakEvent(this);
        }
    }
}

/* 00001458-00001570       .text eventMove__9daNpcSv_cFv */
void daNpcSv_c::eventMove() {
    if (dComIfGp_evmng_endCheck(mEventIdx[0]) || dComIfGp_evmng_endCheck(mEventIdx[1]) || dComIfGp_evmng_endCheck(mEventIdx[2])) {
        eventInfo.setEventId(mEventIdx[l_event_id_tbl[getTalkNo()]]);
        dComIfGp_event_reset();
        mEventFlag &= ~2;
        mTalkOrdered = 0;
        mTurnStop = 0;
        executeSetMode(0);
    } else {
        bool oldFlag = mEventCut.getAttnFlag();
        if (mEventCut.cutProc()) {
            if (!mEventCut.getAttnFlag()) {
                mEventCut.setAttnFlag(oldFlag);
            }
        } else {
            privateCut();
            if (mNpcNo == 0) {
                setAnmFromMsgTag();
            }
        }
    }
}

/* 00001570-00001744       .text privateCut__9daNpcSv_cFv */
void daNpcSv_c::privateCut() {
    static char* cut_name_tbl[] = {
        "MES_SET",
        "GET_ITEM",
        "SET_ANGLE",
        "ATTENTION",
        "TURN_OK",
    };

    int staffIdx = dComIfGp_evmng_getMyStaffId(l_npc_staff_id[mNpcNo]);
    if (staffIdx != -1) {
        mActIdx = dComIfGp_evmng_getMyActIdx(staffIdx, cut_name_tbl, ARRAY_SIZE(cut_name_tbl), TRUE, 0);
        if (mActIdx == -1) {
            dComIfGp_evmng_cutEnd(staffIdx);
        } else {
            if (dComIfGp_evmng_getIsAddvance(staffIdx)) {
                switch (mActIdx) {
                case 0:
                    eventMesSetInit(staffIdx);
                    break;
                case 1:
                    eventGetItemInit(staffIdx);
                    break;
                case 2:
                    eventSetAngleInit();
                    break;
                case 3:
                    eventAttentionInit(staffIdx);
                    break;
                case 4:
                    eventTurnOkInit();
                    break;
                }
            }

            bool done;
            switch (mActIdx) {
            case 0:
                done = eventMesSet();
                break;
            case 1:
                done = eventGetItem();
                break;
            case 3:
                done = eventAttention();
                break;
            default:
                done = true;
                break;
            }

            if (done) {
                dComIfGp_evmng_cutEnd(staffIdx);
            }
        }
    }

    if (mEventFlag & 2) {
        mTargetAngleY = mSetAngleY;
        mLookMode = 2;
        mHeadOnlyFollow = false;
        m_jnt.setTrn();
    }
}

/* 00001744-00001814       .text eventMesSetInit__9daNpcSv_cFi */
void daNpcSv_c::eventMesSetInit(int staffIdx) {
    int* pData = dComIfGp_evmng_getMyIntegerP(staffIdx, "MsgNo");
    if (pData != NULL) {
        mpMsgTbl = NULL;
        switch (*pData) {
        case 0:
            setMessage(getMsg());
            break;
        default:
            setMessage(*pData);
            break;
        }
    } else {
        mpMsgTbl++;
        setMessage(*mpMsgTbl);
    }
    dComIfGp_event_setTalkPartner(this);
}

/* 00001814-0000184C       .text eventMesSet__9daNpcSv_cFv */
bool daNpcSv_c::eventMesSet() {
    return talk2(0, this) == fopMsgStts_BOX_CLOSED_e;
}

/* 0000184C-000018F0       .text eventGetItemInit__9daNpcSv_cFi */
void daNpcSv_c::eventGetItemInit(int staffIdx) {
    int* pData = dComIfGp_evmng_getMyIntegerP(staffIdx, "ItemNo");
    int itemNo;
    if (pData != NULL) {
        itemNo = l_get_item_no[*pData];
    } else {
        itemNo = mItemNo;
    }
    fpc_ProcID itemID = fopAcM_createItemForPresentDemo(&current.pos, itemNo, 0, -1, current.roomNo, NULL, NULL);
    if (itemID != fpcM_ERROR_PROCESS_ID_e) {
        dComIfGp_event_setItemPartnerId(itemID);
    }
}

/* 000018F0-000018F8       .text eventGetItem__9daNpcSv_cFv */
bool daNpcSv_c::eventGetItem() {
    return true;
}

/* 000018F8-000019E0       .text eventSetAngleInit__9daNpcSv_cFv */
void daNpcSv_c::eventSetAngleInit() {
    fopAc_ac_c* ikada;
    fopAcM_SearchByID(parentActorID, &ikada);
    if (ikada != NULL) {
        fopAc_ac_c* player = dComIfGp_getLinkPlayer();
        s16 angle;
        dNpc_calc_DisXZ_AngY(ikada->current.pos, player->current.pos, NULL, &angle);
        angle -= ikada->shape_angle.y;
        if (angle > 0) {
            mSetAngleY = ikada->shape_angle.y + 0x4000;
        } else {
            mSetAngleY = ikada->shape_angle.y - 0x4000;
        }
        mBaseAngleY = mSetAngleY;
    } else {
        mSetAngleY = mBaseAngleY;
    }
    mEventFlag |= 2;
}

/* 000019E0-00001A74       .text eventAttentionInit__9daNpcSv_cFi */
void daNpcSv_c::eventAttentionInit(int staffIdx) {
    int* pData = dComIfGp_evmng_getMyIntegerP(staffIdx, "Timer");
    if (pData != NULL) {
        mAttnTimer = *pData;
    } else {
        mAttnTimer = 12;
    }
    mCraneAnm = 0;
    if (mNpcNo == 2) {
        dComIfGp_event_setTalkPartner(this);
    }
}

/* 00001A74-00001BC8       .text eventAttention__9daNpcSv_cFv */
bool daNpcSv_c::eventAttention() {
    if (mAttnTimer != 0) {
        mAttnTimer--;
        if (mAttnTimer == 0) {
            daNpcSv_c* sv0 = (daNpcSv_c*)fopAcM_searchFromName(l_npc_staff_id[0], 0, 0);
            if (sv0 != NULL) {
                setAnmTbl(l_npc_anm_sv1_tbl[sv0->getMsgPtn()]);
                if (mNpcNo == 1) {
                    mDoAud_seStart(l_npc_se_sv1_tbl[sv0->getMsgPtn()]);
                }
            } else {
                setAnmTbl(l_npc_anm_sv1_tbl[2]);
                mDoAud_seStart(l_npc_se_sv1_tbl[2]);
            }
        }
    } else if (mAnmFlag & 1) {
        setAnmTbl(l_npc_anm_sv1_tbl[0]);
        return true;
    }
    return false;
}

/* 00001BC8-00001BD4       .text eventTurnOkInit__9daNpcSv_cFv */
void daNpcSv_c::eventTurnOkInit() {
    m743 = 1;
}

/* 00001BD4-00001CF0       .text talk2__9daNpcSv_cFiP10fopAc_ac_c */
u16 daNpcSv_c::talk2(int i_param, fopAc_ac_c* i_talkPartner) {
    u16 status = 0xFF;
    if (mCurrMsgBsPcId == fpcM_ERROR_PROCESS_ID_e) {
        if (i_param == 1) {
            mCurrMsgNo = getMsg();
        }
        mCurrMsgBsPcId = fopMsgM_messageSet(mCurrMsgNo, i_talkPartner);
        mpCurrMsg = NULL;
    } else if (mpCurrMsg != NULL) {
        status = mpCurrMsg->mStatus;
        switch (status) {
        case fopMsgStts_MSG_DISPLAYED_e:
            mpCurrMsg->mStatus = next_msgStatus(&mCurrMsgNo);
            if (mpCurrMsg->mStatus == fopMsgStts_MSG_CONTINUES_e) {
                fopMsgM_messageSet(mCurrMsgNo);
            }
            break;
        case fopMsgStts_BOX_CLOSED_e:
            mpCurrMsg->mStatus = fopMsgStts_MSG_DESTROYED_e;
            mCurrMsgBsPcId = fpcM_ERROR_PROCESS_ID_e;
            break;
        }
        anmAtr(status);
    } else {
        mpCurrMsg = fopMsgM_SearchByID(mCurrMsgBsPcId);
    }
    return status;
}

/* 00001CF0-00001DC8       .text next_msgStatus__9daNpcSv_cFPUl */
u16 daNpcSv_c::next_msgStatus(u32* pMsgNo) {
    u16 status = fopMsgStts_MSG_CONTINUES_e;
    if (*pMsgNo == 0) {
        return fopMsgStts_MSG_ENDS_e;
    }

    if (mpMsgTbl != NULL) {
        mpMsgTbl++;
        switch (*mpMsgTbl) {
        case 0:
            mpMsgTbl = NULL;
            status = fopMsgStts_MSG_ENDS_e;
            break;
        case 1:
            status = fopMsgStts_MSG_ENDS_e;
            break;
        case 2:
            mMsgPtn = 2;
            status = fopMsgStts_MSG_ENDS_e;
            break;
        case 3:
            mMsgPtn = 3;
            status = fopMsgStts_MSG_ENDS_e;
            break;
        case 4:
            mMsgPtn = 4;
            status = fopMsgStts_MSG_ENDS_e;
            break;
        case 5:
            mMsgPtn = 5;
            status = fopMsgStts_MSG_ENDS_e;
            break;
        default:
            *pMsgNo = *mpMsgTbl;
            break;
        }
    } else {
        status = fopMsgStts_MSG_ENDS_e;
    }
    return status;
}

/* 00001DC8-00001EB4       .text getMsg__9daNpcSv_cFv */
u32 daNpcSv_c::getMsg() {
    u32 msgNo = 0;
    mpMsgTbl = NULL;
    if (!dComIfGp_event_chkTalkXY()) {
        mpMsgTbl = l_msg_sv_talk_tbl[mTalkNo];
        mTalkFlag |= l_msg_sv_flag_tbl[mTalkNo];
        if (mTalkFlag & 0x10) {
            dComIfGs_onEventBit(0x2F80);
        }
    }

    if (mpMsgTbl != NULL) {
        msgNo = *mpMsgTbl;
    }

    if (msgNo == 0) {
        setAnmTbl(l_npc_anm_talk);
    }
    return msgNo;
}

/* 00001EB4-00001EBC       .text setMessage__9daNpcSv_cFUl */
void daNpcSv_c::setMessage(u32 msgNo) {
    mCurrMsgNo = msgNo;
}

/* 00001EBC-00001F74       .text setAnmFromMsgTag__9daNpcSv_cFv */
void daNpcSv_c::setAnmFromMsgTag() {
    switch (dComIfGp_getMesgAnimeAttrInfo()) {
    case 0:
        setAnmTbl(l_npc_anm_wait);
        break;
    case 1:
        setAnmTbl(l_npc_anm_ya1);
        break;
    case 2:
        setAnmTbl(l_npc_anm_talk);
        break;
    case 3:
        setAnmTbl(l_npc_anm_talk2);
        break;
    case 4:
        setAnmTbl(l_npc_anm_talk3);
        break;
    case 5:
        setAnmTbl(l_npc_anm_ya2);
        break;
    }
    dComIfGp_setMesgAnimeAttrInfo(0xFF);
}

/* 00001F74-00001F94       .text getPrmNpcNo__9daNpcSv_cFv */
u8 daNpcSv_c::getPrmNpcNo() {
    s8 prm = (s8)argument;
    if (prm >= 0 && prm < 4) {
        return argument;
    }
    return 0;
}

/* 00001F94-0000209C       .text setMtx__9daNpcSv_cFv */
void daNpcSv_c::setMtx() {
    mpMorf->getModel()->setBaseScale(scale);
    cXyz offset(l_npc_dat[mNpcNo].mModelOffsX, l_npc_dat[mNpcNo].mModelOffsY, l_npc_dat[mNpcNo].mModelOffsZ);
    mDoMtx_stack_c::YrotS(current.angle.y);
    mDoMtx_stack_c::multVec(&offset, &offset);
    mDoMtx_stack_c::transS(current.pos.x + offset.x, current.pos.y + offset.y, current.pos.z + offset.z);
    mDoMtx_stack_c::XYZrotM(current.angle.x, 0, current.angle.z);
    mDoMtx_stack_c::YrotM(current.angle.y);
    mpMorf->getModel()->setBaseTRMtx(mDoMtx_stack_c::get());
}

/* 0000209C-000023D4       .text chkAttention__9daNpcSv_cFv */
void daNpcSv_c::chkAttention() {
    mPlayerNear = 0;

    if (mEventCut.getAttnFlag()) {
        mLookAtPos = mEventCut.getAttnPos();
        mLookMode = 1;
        if (m743 != 0) {
            mHeadOnlyFollow = false;
            m_jnt.setTrn();
        } else {
            mHeadOnlyFollow = true;
        }
        if (mbAttention == 0) {
            mbAttention = 1;
        }
    } else {
        fopAc_ac_c* player = dComIfGp_getLinkPlayer();
        f32 attnDist = mAttnDist;
        int attnAngle = mAttnAngle;
        f32 dist;
        s16 angle;

        dNpc_calc_DisXZ_AngY(current.pos, player->current.pos, &dist, &angle);

        if (mbAttention != 0) {
            attnDist += 100.0f;
            attnAngle += 0x71C;
        }

        angle -= shape_angle.y;
        if (attnDist > dist && attnAngle > abs(angle)) {
            mLookAtPos = dNpc_playerEyePos(l_npc_dat[mNpcNo].mPlayerEyeOffs);
            mLookMode = 1;
            if (m743 != 0) {
                mHeadOnlyFollow = false;
            } else {
                mHeadOnlyFollow = true;
            }
            if (m744 == 0) {
                mTargetAngleY = mBaseAngleY;
                mHeadOnlyFollow = false;
                mLookMode = 2;
                m_jnt.setTrn();
            }
            if (mbAttention == 0) {
                mbAttention = 1;
            }
            mPlayerNear = 1;
        } else {
            if (mbAttention == 1) {
                mbAttention = 0;
                mLookTimer = l_npc_dat[mNpcNo].mLookTimer;
            }
            if (l_npc_dat[mNpcNo].mLookDist > dist) {
                mLookAtPos = dNpc_playerEyePos(l_npc_dat[mNpcNo].mPlayerEyeOffs);
                mLookMode = 1;
                if (m743 != 0) {
                    mHeadOnlyFollow = false;
                } else {
                    mHeadOnlyFollow = true;
                }
                if (m744 == 0) {
                    mTargetAngleY = mBaseAngleY;
                    mHeadOnlyFollow = false;
                    mLookMode = 2;
                    m_jnt.setTrn();
                }
                mPlayerNear = 1;
            } else {
                mLookMode = 0;
                if (m6D8 == 0) {
                    if (mLookTimer != 0) {
                        mLookTimer--;
                    } else {
                        mTargetAngleY = mBaseAngleY;
                        mHeadOnlyFollow = false;
                        mLookMode = 2;
                        m_jnt.setTrn();
                    }
                }
            }
        }
    }

    mTurnSpeedTarget = l_npc_dat[mNpcNo].mTurnSpeed;
}

/* 000023D4-00002520       .text lookBack__9daNpcSv_cFv */
void daNpcSv_c::lookBack() {
    s16 target = mTurnSpeedTarget;
    s16 desiredYRot = current.angle.y;
    cXyz* dstPos = NULL;
    cXyz lookPos;
    cXyz eye = eyePos;
    bool headOnlyFollow = mHeadOnlyFollow;

    switch (mLookMode) {
    case 1:
        lookPos = mLookAtPos;
        dstPos = &lookPos;
        break;
    case 2:
        desiredYRot = mTargetAngleY;
        break;
    case 0:
    default:
        break;
    }

    if (mTalkOrdered && m743) {
        headOnlyFollow = false;
        m_jnt.setTrn();
    }

    if (m_jnt.trnChk()) {
        if (mEventCut.getTurnSpeed() != 0) {
            target = mEventCut.getTurnSpeed();
        }
        cLib_addCalcAngleS2(&mTurnSpeed, target, 4, 0x800);
    } else {
        mTurnSpeed = 0;
    }

    m_jnt.lookAtTarget(&current.angle.y, dstPos, eye, desiredYRot, mTurnSpeed, headOnlyFollow);
    shape_angle = current.angle;
}

/* 00002520-000025E8       .text playAnm__9daNpcSv_cFv */
void daNpcSv_c::playAnm() {
    mAnmFlag &= ~1;
    if (mpMorf->play(NULL, 0, 0)) {
        if (mpAnmDat != NULL && mAnmLoop > 0) {
            mAnmLoop--;
            if (mAnmLoop == 0) {
                mpAnmDat++;
                if (setAnmTbl(mpAnmDat)) {
                    mAnmFlag |= 1;
                }
            } else {
                setAnm(mpAnmDat->mAnmIdx, 0, 0.0f);
            }
        }
    }
}

/* 000025E8-000026C8       .text setAnm__9daNpcSv_cFUcif */
void daNpcSv_c::setAnm(u8 anmIdx, int loopMode, f32 morf) {
    if (mNextMorf >= 0.0f) {
        morf = mNextMorf;
        mNextMorf = -1.0f;
    }

    mpMorf->setAnm(
        (J3DAnmTransform*)dComIfG_getObjectIDRes(l_arcname_tbl[mNpcNo], l_bck_ix_tbl[mNpcNo][anmIdx]),
        loopMode, morf, 1.0f, 0.0f, -1.0f, NULL
    );
    mAnmIdx = anmIdx;
}

/* 000026C8-00002768       .text setAnmTbl__9daNpcSv_cFP9sSvAnmDat */
bool daNpcSv_c::setAnmTbl(sSvAnmDat* anmDat) {
    if (anmDat->mAnmIdx == 0xFF) {
        mpAnmDat = NULL;
        return true;
    }

    mpAnmDat = anmDat;
    mAnmLoop = mpAnmDat->mLoopNum;

    int loopMode = J3DFrameCtrl::EMode_LOOP;
    if (mAnmLoop > 0) {
        loopMode = J3DFrameCtrl::EMode_NONE;
    }

    if (mAnmIdx != mpAnmDat->mAnmIdx || loopMode == J3DFrameCtrl::EMode_NONE) {
        setAnm(mpAnmDat->mAnmIdx, loopMode, mpAnmDat->mMorf);
    }
    return false;
}

/* 00002768-000027E0       .text setCollision__9daNpcSv_cFP8dCcD_Cyl4cXyzff */
void daNpcSv_c::setCollision(dCcD_Cyl* cyl, cXyz center, f32 radius, f32 height) {
    cyl->SetC(center);
    cyl->SetR(radius);
    cyl->SetH(height);
    dComIfG_Ccsp()->Set(cyl);
}

/* 000027E0-0000293C       .text getTalkNo__9daNpcSv_cFv */
u8 daNpcSv_c::getTalkNo() {
    BOOL hasHook = dComIfGs_checkGetItem(dItemNo_GRAPPLING_HOOK_e) != 0;
    mTalkNo = 0;
    if (!(mTalkFlag & 0x20)) {
        if (!(mTalkFlag & 0x01)) {
            mTalkNo = hasHook ? 1 : 0;
        } else if (!(mTalkFlag & 0x02)) {
            mTalkNo = hasHook ? 3 : 2;
        } else {
            mTalkNo = hasHook ? 5 : 4;
        }
    } else if (!hasHook) {
        mTalkNo = (mTalkFlag & 0x04) ? 7 : 6;
    } else if (!dComIfGs_isCollect(0, 1)) {
        mTalkNo = (mTalkFlag & 0x08) ? 9 : 8;
    } else {
        mTalkNo = dComIfGs_isEventBit(0x2F80) ? 11 : 10;
    }
    return mTalkNo;
}

/* 0000293C-00002958       .text isTalkOK__9daNpcSv_cFv */
BOOL daNpcSv_c::isTalkOK() {
    return !dComIfGp_checkPlayerStatus0(0, daPyStts0_SWIM_e);
}

/* 00002958-00002978       .text daNpc_PeopleCreate__FPv */
static cPhs_State daNpc_PeopleCreate(void* i_this) {
    return ((daNpcSv_c*)i_this)->_create();
}

/* 00002978-0000299C       .text daNpc_PeopleDelete__FPv */
static BOOL daNpc_PeopleDelete(void* i_this) {
    return ((daNpcSv_c*)i_this)->_delete();
}

/* 0000299C-000029C0       .text daNpc_PeopleExecute__FPv */
static BOOL daNpc_PeopleExecute(void* i_this) {
    return ((daNpcSv_c*)i_this)->_execute();
}

/* 000029C0-000029E4       .text daNpc_PeopleDraw__FPv */
static BOOL daNpc_PeopleDraw(void* i_this) {
    return ((daNpcSv_c*)i_this)->_draw();
}

/* 000029E4-000029EC       .text daNpc_PeopleIsDelete__FPv */
static BOOL daNpc_PeopleIsDelete(void*) {
    return TRUE;
}

static actor_method_class daNpc_PeopleMethodTable = {
    (process_method_func)daNpc_PeopleCreate,
    (process_method_func)daNpc_PeopleDelete,
    (process_method_func)daNpc_PeopleExecute,
    (process_method_func)daNpc_PeopleIsDelete,
    (process_method_func)daNpc_PeopleDraw,
};

actor_process_profile_definition g_profile_NPC_SV = {
    /* Layer ID     */ fpcLy_CURRENT_e,
    /* List ID      */ 0x0007,
    /* List Prio    */ fpcPi_CURRENT_e,
    /* Proc Name    */ fpcNm_NPC_SV_e,
    /* Proc SubMtd  */ &g_fpcLf_Method.base,
    /* Size         */ sizeof(daNpcSv_c),
    /* Size Other   */ 0,
    /* Parameters   */ 0,
    /* Leaf SubMtd  */ &g_fopAc_Method.base,
    /* Draw Prio    */ fpcDwPi_NPC_SV_e,
    /* Actor SubMtd */ &daNpc_PeopleMethodTable,
    /* Status       */ fopAcStts_CULL_e | fopAcStts_UNK40000_e,
    /* Group        */ fopAc_ACTOR_e,
    /* Cull Type    */ fopAc_CULLBOX_CUSTOM_e,
};
