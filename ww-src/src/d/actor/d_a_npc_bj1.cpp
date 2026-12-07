/**
 * d_a_npc_bj1.cpp
 * NPC - Generic Koroks
 */

#include "d/dolzel_rel.h" // IWYU pragma: keep
#include "d/actor/d_a_npc_bj1.h"
#include "d/actor/d_a_jbo.h"
#include "d/actor/d_a_player.h"
#include "d/d_com_inf_game.h"
#include "d/d_demo.h"
#include "d/d_item.h"
#include "d/d_kankyo.h"
#include "d/d_kankyo_wether.h"
#include "d/d_path.h"
#include "d/d_snap.h"
#include "f_op/f_op_actor_mng.h"
#include "f_op/f_op_msg_mng.h"
#include "f_pc/f_pc_executor.h"
#include "JSystem/J3DGraphBase/J3DSys.h"
#include "JSystem/JParticle/JPAEmitter.h"
#include "JSystem/JUtility/JUTAssert.h"
#include "m_Do/m_Do_audio.h"
#include "m_Do/m_Do_mtx.h"
#include "res/Object/Bj.h"

static daNpc_Bj1_HIO_c l_HIO;
static fopAc_ac_c* l_check_inf[20];
static int l_check_wrk;

static char* l_evn_tbl[] = {
    "Mak_Drg",
    "Get_Blu_Btl",
    "Calling",
};

/* 000000EC-00000108       .text __ct__20daNpc_Bj1_childHIO_cFv */
daNpc_Bj1_childHIO_c::daNpc_Bj1_childHIO_c() {}

/* 00000150-0000020C       .text __ct__15daNpc_Bj1_HIO_cFv */
daNpc_Bj1_HIO_c::daNpc_Bj1_HIO_c() {
    static daNpc_Bj1_childHIO_c::hio_prm_c a_prm_tbl[] = {
        // Bj1
        {
            0x1388, 0x1388, (s16)0xE000, (s16)0xEC78, 0x0000, 0x1C70, 0x0000, (s16)0xE390, 0x0400, 0x0400,
            130.0f, 0, 300.0f,
            0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
            0, 0, 0, 0, 0.0f, 0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f,
        },
        // Bj2
        {
            0x1388, 0x1388, (s16)0xFD44, (s16)0xEC78, 0x0000, 0x1C70, 0x0000, (s16)0xE390, 0x0400, 0x0400,
            100.0f, 0, 300.0f,
            0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
            0, 0, 0, 0, 0.0f, 0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f,
        },
        // Bj3
        {
            0x1388, 0x1388, (s16)0xE000, (s16)0xEC78, 0x0000, 0x1C70, 0x0000, (s16)0xE390, 0x0400, 0x0400,
            150.0f, 0, 300.0f,
            0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
            0, 0, 0, 0, 0.0f, 0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f,
        },
        // Bj4 (flies with the propeller leaf)
        {
            0x1388, 0x1B58, (s16)0xFF38, (s16)0xF830, 0x0000, 0x0000, 0x0000, 0x0000, 0x0400, 0x0400,
            100.0f, 0, 300.0f,
            0x005A, 0x0006, 0x0400, 0x0000, 4.0f, 5.0f, 0.2f, 4.0f, 0.2f, 1.0f,
            0x2328, 0x00C8, 0x1000, 0x1388, 250.0f, 0x7FFF, 0x0000, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f,
        },
        // Bj5
        {
            0x1388, 0x0BB8, 0x0064, (s16)0xF448, 0x0000, 0x1388, 0x0000, (s16)0xEC78, 0x0400, 0x0400,
            110.0f, 0, 300.0f,
            0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
            0, 0, 0, 0, 0.0f, 0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f,
        },
        // Bj6
        {
            0x1388, 0x1388, (s16)0xFF9C, (s16)0xEC78, 0x0000, 0x07D0, 0x0000, (s16)0xF830, 0x0400, 0x0400,
            130.0f, 0, 300.0f,
            0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
            0, 0, 0, 0, 0.0f, 0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f,
        },
        // Bj7 (Makar's-style walking Korok)
        {
            0x1388, 0x1388, (s16)0xE000, (s16)0xEC78, 0x0000, 0x1C70, 0x0000, (s16)0xE390, 0x0400, 0x0400,
            125.0f, 0, 300.0f,
            0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
            0, 0, 0, 0, 0.0f, 0x0000, 0x0006, 0x0400, 0x0000, 0.4f, 5.0f, 0.2f, 40.0f,
        },
        // Bj8
        {
            0x1388, 0x0FA0, (s16)0xF830, (s16)0xF060, 0x0000, 0x1C70, 0x0000, (s16)0xE390, 0x0400, 0x0400,
            120.0f, 0, 300.0f,
            0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
            0, 0, 0, 0, 0.0f, 0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f,
        },
        // Bj9
        {
            0x1388, 0x1388, (s16)0xF254, (s16)0xEC78, 0x0000, 0x1C70, 0x0000, (s16)0xE390, 0x0400, 0x0400,
            130.0f, 0, 300.0f,
            0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
            0, 0, 0, 0, 0.0f, 0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f,
        },
    };

    for (int i = 0; i < ARRAY_SIZE(mChild); i++) {
        mChild[i].mNo = i;
        memcpy(&mChild[i].mPrm, &a_prm_tbl[i], sizeof(daNpc_Bj1_childHIO_c::hio_prm_c));
    }
    mNo = -1;
    mCount = -1;
}

/* 00000268-000002EC       .text searchActor_Jb__FPvPv */
static void* searchActor_Jb(void* i_actor, void*) {
    fopAc_ac_c* actor = (fopAc_ac_c*)i_actor;
    if (l_check_wrk < (int)ARRAY_SIZE(l_check_inf) && fopAc_IsActor(actor) &&
        fopAcM_GetName(actor) == fpcNm_JBO_e && ((jbo_class*)actor)->mType != 0)
    {
        l_check_inf[l_check_wrk] = actor;
        l_check_wrk++;
    }
    return NULL;
}

/* 000002EC-00000338       .text nodeCallBack_Bj1__FP7J3DNodei */
static BOOL nodeCallBack_Bj1(J3DNode* node, int calcTiming) {
    if (calcTiming == J3DNodeCBCalcTiming_In) {
        J3DModel* model = j3dSys.getModel();
        daNpc_Bj1_c* i_this = (daNpc_Bj1_c*)model->getUserArea();
        if (i_this != NULL) {
            i_this->nodeBj1Control(node, model);
        }
    }
    return TRUE;
}

/* 00000338-000004C4       .text nodeBj1Control__11daNpc_Bj1_cFP7J3DNodeP8J3DModel */
void daNpc_Bj1_c::nodeBj1Control(J3DNode* node, J3DModel* model) {
    static cXyz a_eye_pos_off(26.0f, 26.0f, 0.0f);
    (void)a_eye_pos_off;

    J3DJoint* joint = (J3DJoint*)node;
    int jntNo = joint->getJntNo();
    mDoMtx_stack_c::copy(model->getAnmMtx(jntNo));

    if (jntNo == m_hed_jnt_num) {
        mDoMtx_stack_c::XrotM(m_jnt.getHead_y());
        mDoMtx_stack_c::ZrotM(-m_jnt.getHead_x());
        mDoMtx_stack_c::scaleM(mHeadScale.x, mHeadScale.y, mHeadScale.z);
        mDoMtx_stack_c::multVec(&mEyeOffset, &mEyePos);
    }
    if (jntNo == m_bbone_jnt_num) {
        mDoMtx_stack_c::XrotM(m_jnt.getBackbone_y());
        mDoMtx_stack_c::ZrotM(-m_jnt.getBackbone_x());
        mDoMtx_stack_c::scaleM(mBboneScale.x, mBboneScale.y, mBboneScale.z);
    }
    if (jntNo == m_armR2_jnt_num) {
        cMtx_copy(mDoMtx_stack_c::get(), mHandRMtx);
    }

    cMtx_copy(mDoMtx_stack_c::get(), J3DSys::mCurrentMtx);
    model->setAnmMtx(jntNo, mDoMtx_stack_c::get());
}

/* 00000500-0000054C       .text nodeCallBack_Prp__FP7J3DNodei */
static BOOL nodeCallBack_Prp(J3DNode* node, int calcTiming) {
    if (calcTiming == J3DNodeCBCalcTiming_In) {
        J3DModel* model = j3dSys.getModel();
        daNpc_Bj1_c* i_this = (daNpc_Bj1_c*)model->getUserArea();
        if (i_this != NULL) {
            i_this->nodePrpControl(node, model);
        }
    }
    return TRUE;
}

/* 0000054C-00000664       .text nodePrpControl__11daNpc_Bj1_cFP7J3DNodeP8J3DModel */
void daNpc_Bj1_c::nodePrpControl(J3DNode* node, J3DModel* model) {
    J3DJoint* joint = (J3DJoint*)node;
    int jntNo = joint->getJntNo();

    // The propeller leaf's stalk is held in the right hand.
    if (jntNo == m_stalk_jnt_num) {
        mDoMtx_stack_c::copy(mHandRMtx);
        mDoMtx_stack_c::transM(-1.5f, 4.5f, -4.2f);
        mDoMtx_stack_c::XYZrotM(-0x4000, -0x5555, 0);
        cMtx_copy(mDoMtx_stack_c::get(), J3DSys::mCurrentMtx);
        model->setAnmMtx(jntNo, mDoMtx_stack_c::get());
    }
    // The leaf itself spins.
    if (jntNo == m_cen_jnt_num) {
        mDoMtx_stack_c::YrotS(mPrpRotY);
        MTXConcat(model->getAnmMtx(jntNo), mDoMtx_stack_c::get(), mDoMtx_stack_c::get());
        cMtx_copy(mDoMtx_stack_c::get(), J3DSys::mCurrentMtx);
        model->setAnmMtx(jntNo, mDoMtx_stack_c::get());
    }
}

/* 00000664-00000710       .text init_BJ4_0__11daNpc_Bj1_cFv */
bool daNpc_Bj1_c::init_BJ4_0() {
    bool ret = !dComIfGs_isSymbol(2);
    if (ret) {
        ret = dComIfGs_isEventBit(0x1801) != 0;
        if (ret) {
            set_action(&daNpc_Bj1_c::wait_action2, NULL);
        }
    }
    return ret;
}

/* 00000710-000007D4       .text init_BJ6_0__11daNpc_Bj1_cFv */
bool daNpc_Bj1_c::init_BJ6_0() {
    bool ret = !dComIfGs_isSymbol(2);
    if (ret) {
        ret = dComIfGs_isEventBit(0x1801) != 0;
        if (ret) {
            fopAcM_OffStatus(this, fopAcStts_NOCULLEXEC_e);
            fopAcM_OnStatus(this, fopAcStts_UNK4000_e);
            set_action(&daNpc_Bj1_c::wait_action4, NULL);
        }
    }
    return ret;
}

/* 000007D4-00000864       .text init_BJ7_0__11daNpc_Bj1_cFv */
bool daNpc_Bj1_c::init_BJ7_0() {
    bool ret = dComIfGs_isEventBit(0x1801) != 0;
    if (ret) {
        setPrtcl_drugPot_1();
        set_action(&daNpc_Bj1_c::wait_action3, NULL);
    }
    return ret;
}

/* 00000864-00000910       .text init_BJX_0__11daNpc_Bj1_cFv */
bool daNpc_Bj1_c::init_BJX_0() {
    bool ret = !dComIfGs_isSymbol(2);
    if (ret) {
        ret = dComIfGs_isEventBit(0x1801) != 0;
        if (ret) {
            set_action(&daNpc_Bj1_c::wait_action1, NULL);
        }
    }
    return ret;
}

/* 00000910-00000998       .text init_BJX_1__11daNpc_Bj1_cFv */
bool daNpc_Bj1_c::init_BJX_1() {
    bool ret = dComIfGs_isSymbol(2) != 0;
    if (ret) {
        set_action(&daNpc_Bj1_c::wait_action1, NULL);
    }
    return ret;
}

/* 00000998-00000C90       .text createInit__11daNpc_Bj1_cFv */
bool daNpc_Bj1_c::createInit() {
    static f32 l_bj1_prm_tbl[9][9] = {
        {1.0f, 1.0f, 1.0f, 1.1f, 1.0f, 1.0f, 40.0f, 10.0f, 0.0f},
        {0.9f, 1.0f, 1.0f, 0.9f, 1.0f, 1.0f, 30.0f, 10.0f, 0.0f},
        {1.1f, 1.0f, 1.0f, 1.25f, 1.1f, 1.1f, 40.0f, 10.0f, 0.0f},
        {0.8f, 1.0f, 1.0f, 0.9f, 1.0f, 1.0f, 30.0f, 10.0f, 0.0f},
        {0.8f, 1.0f, 1.0f, 0.8f, 1.0f, 1.0f, 30.0f, 10.0f, 0.0f},
        {1.0f, 1.0f, 1.0f, 1.15f, 1.0f, 1.05f, 40.0f, 10.0f, 0.0f},
        {1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 40.0f, 10.0f, 0.0f},
        {1.0f, 1.0f, 1.0f, 1.1f, 1.2f, 1.05f, 40.0f, 10.0f, 0.0f},
        {1.1f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 40.0f, 10.0f, 0.0f},
    };
    static char* a_staff_tbl[] = {
        "Bj1", "Bj1", "Bj2", "Bj2", "Bj3", "Bj3", "Bj4", "Bj4", "Bj5",
        "Bj5", "Bj6", "Bj6", "Bj7", "Bj8", "Bj8", "Bj9", "Bj9",
    };

    for (int i = 0; i < 3; i++) {
        mEventIdx[i] = dComIfGp_evmng_getEventIdx(l_evn_tbl[i]);
    }

    attention_info.flags = fopAc_Attn_LOCKON_TALK_e | fopAc_Attn_ACTION_SPEAK_e;
    switch (mType) {
    case 4:
        attention_info.distances[fopAc_Attn_TYPE_TALK_e] = 0xA7;
        attention_info.distances[fopAc_Attn_TYPE_SPEAK_e] = 0xAB;
        break;
    case 0:
    case 1:
    case 7:
        attention_info.distances[fopAc_Attn_TYPE_TALK_e] = 0xAB;
        attention_info.distances[fopAc_Attn_TYPE_SPEAK_e] = 0xAB;
        break;
    case 2:
    case 3:
    case 5:
    case 8:
        attention_info.distances[fopAc_Attn_TYPE_TALK_e] = 0xAA;
        attention_info.distances[fopAc_Attn_TYPE_SPEAK_e] = 0xAA;
        break;
    case 6:
        attention_info.distances[fopAc_Attn_TYPE_TALK_e] = 0x5A;
        attention_info.distances[fopAc_Attn_TYPE_SPEAK_e] = 0x5A;
        break;
    default:
        return false;
    }

    f32* prm = l_bj1_prm_tbl[mType];
    mHeadScale.set(prm[0], prm[1], prm[2]);
    mBboneScale.set(prm[3], prm[4], prm[5]);
    mEyeOffset.set(prm[6], prm[7], prm[8]);
    gravity = -4.5f;
    mInitPos = current.pos;

    mPathNo = (fopAcM_GetParam(this) >> 16) & 0xFF;
    if (mPathNo != 0xFF) {
        mPathRun.setInf(mPathNo, current.roomNo, TRUE);
        if (mPathRun.getPath() == NULL) {
            return false;
        }
        fopAcM_OffStatus(this, fopAcStts_NOCULLEXEC_e);
    }

    mEventCut.setActorInfo2(a_staff_tbl[mSpecificType], this);
    mAnmNum = 11;

    bool ret;
    switch (mSpecificType) {
    case 6:
        ret = init_BJ4_0();
        break;
    case 10:
        ret = init_BJ6_0();
        break;
    case 0:
    case 2:
    case 4:
    case 8:
    case 13:
    case 15:
        ret = init_BJX_0();
        break;
    case 1:
    case 3:
    case 5:
    case 7:
    case 9:
    case 11:
    case 14:
    case 16:
        ret = init_BJX_1();
        break;
    case 12:
        ret = init_BJ7_0();
        break;
    default:
        ret = false;
        break;
    }
    if (!ret) {
        return false;
    }
    shape_angle = current.angle;

    mStts.Init(0xFF, 0xFF, this);
    mCyl.SetStts(&mStts);
    mCyl.Set(dNpc_cyl_src);
    mpMorf->setMorf(0.0f);
    setMtx(true);
    return true;
}

/* 00000C90-00000E00       .text setMtx_anmProc__11daNpc_Bj1_cFv */
void daNpc_Bj1_c::setMtx_anmProc() {
    switch (mAnmNum) {
    case 4:
        // Flying: keep the propeller flapping pose while going down.
        if (mMoveState != 0) {
            if (speed.y < 0.0f) {
                if (mpMorf->getFrame() < 7.0f) {
                    mpMorf->setFrame((s16)mpMorf->getEndFrame());
                }
            } else if (mpMorf->getFrame() >= 7.0f) {
                mpMorf->setFrame(7.0f);
            }
        }
        break;
    case 7:
        // Dancing over the pot: when the dance ends the potion is done.
        if (mAnmEnd && mpDrugMadeEmitter == NULL && cLib_calcTimer(&mDanceTimer) == 0) {
            mDoAud_seStart(JA_SE_OBJ_CRG_DRUG_MADE, &current.pos, 0, dComIfGp_getReverb(fopAcM_GetRoomNo(this)));
            setAnm_NUM(5);
            setPrtcl_drugPot_2();
        }
        break;
    }
}

/* 00000E00-00001098       .text setMtx__11daNpc_Bj1_cFb */
void daNpc_Bj1_c::setMtx(bool i_force) {
    if (!mbNoAnmPlay) {
        u32 mtrlSndId = 0;
        if (mObjAcch.ChkGroundHit()) {
            mtrlSndId = dComIfG_Bgsp()->GetMtrlSndId(mObjAcch.m_gnd);
        }
        mAnmEnd = mpMorf->play(&eyePos, mtrlSndId, dComIfGp_getReverb(fopAcM_GetRoomNo(this)));
        if (mpMorf->getFrame() < mPrevFrame) {
            mAnmEnd = 1;
        }
        mPrevFrame = mpMorf->getFrame();
        setMtx_anmProc();

        mpPrpMorf->play(&eyePos, 0, 0);
        if (mbPrpOpen) {
            setPrtcl_peraProOpen();
            mbPrpOpen = false;
        }
        mObjAcch.CrrPos(*dComIfG_Bgsp());
    }

    tevStr.mRoomNo = dComIfG_Bgsp()->GetRoomId(mObjAcch.m_gnd);
    tevStr.mEnvrIdxOverride = dComIfG_Bgsp()->GetPolyColor(mObjAcch.m_gnd);

    mDoMtx_stack_c::transS(current.pos);
    mDoMtx_stack_c::YrotM(current.angle.y);
    mpMorf->getModel()->setBaseTRMtx(mDoMtx_stack_c::get());
    mpMorf->calc();
    mpPrpMorf->calc();

    J3DModel* model = mpMorf->getModel();
    if (mpArmLModel != NULL) {
        mDoMtx_stack_c::copy(model->getAnmMtx(m_armL2_jnt_num));
        mpArmLModel->setBaseTRMtx(mDoMtx_stack_c::get());
        mpArmLModel->calc();
    }
    if (mpArmRModel != NULL) {
        mDoMtx_stack_c::copy(model->getAnmMtx(m_armR2_jnt_num));
        mpArmRModel->setBaseTRMtx(mDoMtx_stack_c::get());
        mpArmRModel->calc();
    }
    mDoMtx_stack_c::copy(model->getAnmMtx(m_hed_jnt_num));
    mpFaceModel->setBaseTRMtx(mDoMtx_stack_c::get());
    mpFaceModel->calc();

    flwPrtcl_danceLR();
    setAttention(i_force);
}

/* 00001098-000010AC       .text anmNum_toResID__11daNpc_Bj1_cFi */
int daNpc_Bj1_c::anmNum_toResID(int i_anmNum) {
    static const int a_bck_resID_tbl[] = {
        dRes_ID_BJ_BCK_WAIT01_e,
        dRes_ID_BJ_BCK_FLY01_e,
        dRes_ID_BJ_BCK_TALK01_e,
        dRes_ID_BJ_BCK_TALK02_e,
        dRes_ID_BJ_BCK_HAPPY_e,
        dRes_ID_BJ_BCK_SHOCK_e,
        dRes_ID_BJ_BCK_BOW_e,
        dRes_ID_BJ_BCK_DANCE_e,
        dRes_ID_BJ_BCK_WALK_e,
        dRes_ID_BJ_BCK_THROW_e,
        dRes_ID_BJ_BCK_FLY02_e,
    };
#if TARGET_PC
    // The original reads before the table for anmNum -1 (the word there truncates to resource ID 0).
    if (i_anmNum < 0 || i_anmNum >= (int)ARRAY_SIZE(a_bck_resID_tbl)) {
        return dRes_ID_BJ_BCK_BOW_e;
    }
#endif
    return a_bck_resID_tbl[i_anmNum];
}

/* 000010AC-00001188       .text setAnm_anm__11daNpc_Bj1_cFPQ211daNpc_Bj1_c9anm_prm_c */
bool daNpc_Bj1_c::setAnm_anm(anm_prm_c* i_prm) {
    if (mAnmNum == i_prm->anmNum) {
        return true;
    }
    mAnmNum = i_prm->anmNum;
    dNpc_setAnmIDRes(mpMorf, i_prm->loopMode, i_prm->morf, i_prm->speed, anmNum_toResID(mAnmNum), -1, "Bj");
    if (mAnmNum == 7) {
        setPrtcl_danceLR();
        mpDrugMadeEmitter = NULL;
        mDanceTimer = 30;
    } else {
        delPrtcl_danceLR();
    }
    mPrevFrame = 0.0f;
    mAnmEnd2 = 0;
    mAnmEnd = 0;
    return true;
}

/* 00001188-000011B8       .text setAnm_NUM__11daNpc_Bj1_cFi */
void daNpc_Bj1_c::setAnm_NUM(int i_idx) {
    static anm_prm_c a_anm_prm_tbl[] = {
        {0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {1, 8.0f, 1.0f, J3DFrameCtrl::EMode_NONE},
        {2, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {3, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {4, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {5, 8.0f, 1.0f, J3DFrameCtrl::EMode_NONE},
        {6, 8.0f, 1.0f, J3DFrameCtrl::EMode_NONE},
        {7, 8.0f, 1.0f, J3DFrameCtrl::EMode_NONE},
        {8, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {9, 8.0f, 1.0f, J3DFrameCtrl::EMode_NONE},
        {10, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {0, 0.0f, 0.0f, 0},
    };
    setAnm_anm(&a_anm_prm_tbl[i_idx]);
}

/* 000011B8-000011F4       .text setAnm__11daNpc_Bj1_cFv */
bool daNpc_Bj1_c::setAnm() {
    static anm_prm_c a_anm_prm_tbl[] = {
        {-1, 0.0f, 0.0f, -1},
        {0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {-1, 0.0f, 0.0f, -1},
        {1, 8.0f, 1.0f, J3DFrameCtrl::EMode_NONE},
        {10, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {8, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
    };
    setAnm_anm(&a_anm_prm_tbl[mStatus]);
    return true;
}

/* 000011F4-00001378       .text setAnm_prp__11daNpc_Bj1_cFSc */
void daNpc_Bj1_c::setAnm_prp(s8 i_type) {
    J3DAnmTransform* bck;
    switch (i_type) {
    case 1:
        // Open the propeller leaf.
        bck = (J3DAnmTransform*)dComIfG_getObjectIDRes("Bj", dRes_ID_BJ_BCK_OPEN_e);
        mpPrpMorf->setAnm(bck, J3DFrameCtrl::EMode_NONE, 0.0f, 1.0f, 0.0f, -1.0f, NULL);
        mDoAud_seStart(JA_SE_CM_PRAPELLO_OPEN, &current.pos, 0, dComIfGp_getReverb(fopAcM_GetRoomNo(this)));
        mbPrpOpen = true;
        break;
    case 2:
        // Close it again (reverse playback).
        bck = (J3DAnmTransform*)dComIfG_getObjectIDRes("Bj", dRes_ID_BJ_BCK_OPEN_e);
        mpPrpMorf->setAnm(bck, J3DFrameCtrl::EMode_LOOP, 0.0f, -1.0f, 0.0f, -1.0f, NULL);
        mpPrpMorf->setFrame(7.0f);
        mDoAud_seStart(JA_SE_CM_PRAPELLO_CLOSE, &current.pos, 0, dComIfGp_getReverb(fopAcM_GetRoomNo(this)));
        break;
    }
}

/* 00001378-0000137C       .text chg_anmTag__11daNpc_Bj1_cFv */
void daNpc_Bj1_c::chg_anmTag() {}

/* 0000137C-00001380       .text control_anmTag__11daNpc_Bj1_cFv */
void daNpc_Bj1_c::control_anmTag() {}

/* 00001380-000013C0       .text chg_anmAtr__11daNpc_Bj1_cFUc */
void daNpc_Bj1_c::chg_anmAtr(u8 i_anmAtr) {
    if (i_anmAtr < 11 && i_anmAtr != mAnmAtr) {
        mAnmAtr = i_anmAtr;
        setAnm_ATR();
    }
}

/* 000013C0-0000143C       .text control_anmAtr__11daNpc_Bj1_cFv */
void daNpc_Bj1_c::control_anmAtr() {
    switch (mAnmAtr) {
    case 6:
    case 7:
        if (mAnmEnd) {
            mAnmAtr = 0;
            setAnm_NUM(0);
        }
        break;
    case 10:
        if (mAnmEnd) {
            mAnmAtr = 2;
            setAnm_NUM(3);
        }
        break;
    }
}

/* 0000143C-00001470       .text setAnm_ATR__11daNpc_Bj1_cFv */
void daNpc_Bj1_c::setAnm_ATR() {
    static anm_prm_c a_anm_prm_tbl[] = {
        {0, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {2, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {3, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {4, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {5, 8.0f, 1.0f, J3DFrameCtrl::EMode_NONE},
        {6, 8.0f, 1.0f, J3DFrameCtrl::EMode_NONE},
        {6, 8.0f, 1.0f, J3DFrameCtrl::EMode_NONE},
        {4, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {7, 8.0f, 1.0f, J3DFrameCtrl::EMode_NONE},
        {8, 8.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {5, 8.0f, 1.0f, J3DFrameCtrl::EMode_NONE},
    };
    setAnm_anm(&a_anm_prm_tbl[mAnmAtr]);
}

/* 00001470-00001534       .text anmAtr__11daNpc_Bj1_cFUs */
void daNpc_Bj1_c::anmAtr(u16 i_msgStatus) {
    switch (i_msgStatus) {
    case fopMsgStts_MSG_TYPING_e: {
        if (mbAnmAtrSet == 0) {
            mAnmAtr = 0xFF;
            chg_anmAtr(dComIfGp_getMesgAnimeAttrInfo());
            mbAnmAtrSet++;
        }
        u8 tag = dComIfGp_getMesgAnimeTagInfo();
        dComIfGp_setMesgAnimeTagInfo(0xFF);
        if (tag != 0xFF && tag != mAnmTag) {
            mAnmTag = tag;
            chg_anmTag();
        }
        break;
    }
    case fopMsgStts_MSG_DISPLAYED_e:
        mbAnmAtrSet = 0;
        break;
    }
    control_anmTag();
    control_anmAtr();
}

/* 00001534-000015D8       .text eventOrder__11daNpc_Bj1_cFv */
void daNpc_Bj1_c::eventOrder() {
    if (mOrder == 1 || mOrder == 2) {
        eventInfo.onCondition(dEvtCnd_CANTALK_e);
        if (mSpecificType == 12) {
            eventInfo.onCondition(dEvtCnd_CANTALKITEM_e);
        }
        if (mOrder == 1) {
            fopAcM_orderSpeakEvent(this);
        }
    } else if (mOrder >= 3) {
        mEventNo = mOrder - 3;
        fopAcM_orderOtherEventId(this, mEventIdx[mEventNo], 0xFF, 0xFFFF, 0, 1);
    }
}

/* 000015D8-00001690       .text checkOrder__11daNpc_Bj1_cFv */
void daNpc_Bj1_c::checkOrder() {
    if (eventInfo.checkCommandDemoAccrpt()) {
        if (dComIfGp_evmng_startCheck(mEventIdx[mEventNo])) {
            switch (mEventNo) {
            case 2:
                fopAcM_OffStatus(this, fopAcStts_UNK4000_e);
                break;
            }
            mOrder = 0;
        }
    } else if (eventInfo.checkCommandTalk()) {
        if (mOrder == 1 || mOrder == 2) {
            mOrder = 0;
            mbTalk = true;
        }
    }
}

/* 00001690-0000172C       .text chk_talk__11daNpc_Bj1_cFv */
bool daNpc_Bj1_c::chk_talk() {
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

/* 0000172C-000017C0       .text chk_drct__11daNpc_Bj1_cFf */
bool daNpc_Bj1_c::chk_drct(f32 i_degrees) {
    s16 angle = cLib_targetAngleY(&current.pos, &dComIfGp_getPlayer(0)->current.pos) - current.angle.y;
    return abs(angle) < (s16)(182.04445f * i_degrees);
}

/* 000017C0-000017F0       .text chk_partsNotMove__11daNpc_Bj1_cFv */
bool daNpc_Bj1_c::chk_partsNotMove() {
    bool moved = false;
    if (mPrevBackboneY != m_jnt.getBackbone_y() || mPrevHeadY != m_jnt.getHead_y()) {
        moved = true;
    }
    return moved;
}

/* 000017F0-000019A0       .text lookBack__11daNpc_Bj1_cFv */
void daNpc_Bj1_c::lookBack() {
    mPrevHeadY = m_jnt.getHead_y();
    mPrevBackboneY = m_jnt.getBackbone_y();
    mPrevAngleY = current.angle.y;

    cXyz srcPos = current.pos;
    srcPos.y = eyePos.y;
    cXyz dstPos(0.0f, 0.0f, 0.0f);
    cXyz* pDstPos = NULL;
    s16 desiredYRot = current.angle.y;
    bool headOnly = mbHeadOnlyFollow;

    switch (mLookMode) {
    case 1:
        dstPos = dNpc_playerEyePos(-20.0f);
        pDstPos = &dstPos;
        srcPos = current.pos;
        srcPos.y = eyePos.y;
        break;
    case 2:
        dstPos = mInitPos;
        pDstPos = &dstPos;
        srcPos = current.pos;
        srcPos.y = eyePos.y;
        break;
    case 3:
        desiredYRot = mTargetYRot;
        break;
    }

    cLib_addCalcAngleS2(&mLookAtMaxVel, l_HIO.mChild[mType].mPrm.mCalcAngleTarget, 4, 0x800);
    if (!m_jnt.trnChk()) {
        mLookAtMaxVel = 0;
    }
    m_jnt.lookAtTarget(&current.angle.y, pDstPos, srcPos, desiredYRot, mLookAtMaxVel, headOnly);
}

/* 000019A0-00001A44       .text getMaskInf__11daNpc_Bj1_cFPUc */
bool daNpc_Bj1_c::getMaskInf(u8* o_mask) {
    bool ret = o_mask != NULL;
    if (ret) {
        switch (mSpecificType) {
        case 1:
            *o_mask = 0x01;
            break;
        case 3:
            *o_mask = 0x02;
            break;
        case 5:
            *o_mask = 0x04;
            break;
        case 7:
            *o_mask = 0x08;
            break;
        case 9:
            *o_mask = 0x10;
            break;
        case 11:
            *o_mask = 0x20;
            break;
        case 14:
            *o_mask = 0x40;
            break;
        case 16:
            *o_mask = 0x80;
            break;
        default:
            ret = false;
            break;
        }
    }
    return ret;
}

/* 00001A44-00001AA8       .text chkReg__11daNpc_Bj1_cFUs */
bool daNpc_Bj1_c::chkReg(u16 i_reg) {
    u8 mask;
    bool ret = getMaskInf(&mask);
    if (ret) {
        ret = (dComIfGs_getEventReg(i_reg) & mask) != 0;
    }
    return ret;
}

/* 00001AA8-00001B14       .text setReg__11daNpc_Bj1_cFUs */
void daNpc_Bj1_c::setReg(u16 i_reg) {
    u8 mask;
    if (getMaskInf(&mask)) {
        dComIfGs_setEventReg(i_reg, dComIfGs_getEventReg(i_reg) | mask);
    }
}

/* 00001B14-00001E84       .text next_msgStatus__11daNpc_Bj1_cFPUl */
u16 daNpc_Bj1_c::next_msgStatus(u32* pMsgNo) {
    u16 msgStatus = fopMsgStts_MSG_CONTINUES_e;
    switch (*pMsgNo) {
    case 0x13ED: *pMsgNo = 0x13EE; break;
    case 0x13EE: *pMsgNo = 0x13EF; break;
    case 0x13F0: *pMsgNo = 0x13F1; break;
    case 0x13F2: *pMsgNo = 0x13F3; break;
    case 0x13F5: *pMsgNo = 0x13F6; break;
    case 0x13F8: *pMsgNo = 0x13F9; break;
    case 0x13FB: *pMsgNo = 0x13FC; break;
    case 0x13FD: *pMsgNo = 0x13FE; break;
    case 0x13FF: *pMsgNo = 0x1400; break;
    case 0x1400: *pMsgNo = 0x1401; break;
    case 0x1402: *pMsgNo = 0x1403; break;
    case 0x1403: *pMsgNo = 0x1404; break;
    case 0x1406: *pMsgNo = 0x1407; break;
    case 0x1407: *pMsgNo = 0x1408; break;
    case 0x140B: *pMsgNo = 0x140C; break;
    case 0x140E: *pMsgNo = 0x140F; break;
    case 0x1412: *pMsgNo = 0x1413; break;
    case 0x1414: *pMsgNo = 0x1415; break;
    case 0x1416:
    case 0x1433:
        *pMsgNo = 0x1417;
        break;
    case 0x1417: *pMsgNo = 0x1418; break;
    case 0x1418: *pMsgNo = 0x1419; break;
    case 0x1419: *pMsgNo = 0x141A; break;
    case 0x141A: *pMsgNo = 0x141B; break;
    case 0x141B: *pMsgNo = 0x141C; break;
    case 0x141C: *pMsgNo = 0x141D; break;
    case 0x141F: *pMsgNo = 0x1420; break;
    case 0x1422: *pMsgNo = 0x1423; break;
    case 0x1423:
        dComIfGs_onEventBit(0x1B80);
        // fallthrough
    case 0x1424:
        // Hollo makes potions out of Boko Baba Seeds.
        if (dComIfGs_getBeastNum(dBeastIdx_BOKOBABA_SEED_e) < 4) {
            *pMsgNo = mbHaveEmptyBottle ? 0x1427 : 0x1425;
        } else if (dComIfGs_checkEmptyBottle()) {
            *pMsgNo = 0x1428;
        } else if (mbHaveBottle) {
            *pMsgNo = 0x1430;
        } else {
            *pMsgNo = 0x142E;
        }
        break;
    case 0x1425: *pMsgNo = 0x1426; break;
    case 0x1428: *pMsgNo = 0x1429; break;
    case 0x142C: *pMsgNo = 0x142D; break;
    case 0x142E: *pMsgNo = 0x142F; break;
    case 0x1431: *pMsgNo = 0x1432; break;
    case 0x1482: *pMsgNo = 0x1483; break;
    case 0x1487: *pMsgNo = 0x1488; break;
    case 0x1488: *pMsgNo = 0x1489; break;
    case 0x148A: *pMsgNo = 0x148B; break;
    case 0x148B: *pMsgNo = 0x148C; break;
    case 0x148C: *pMsgNo = 0x148D; break;
    case 0x148D: *pMsgNo = 0x148E; break;
    case 0x148E: *pMsgNo = 0x148F; break;
    case 0x148F: *pMsgNo = 0x1490; break;
    case 0x1490: *pMsgNo = 0x1491; break;
    case 0x1491: *pMsgNo = 0x1492; break;
    case 0x1492: *pMsgNo = 0x1493; break;
    case 0x1494: *pMsgNo = 0x1495; break;
    case 0x1495: *pMsgNo = 0x1496; break;
    case 0x1497: *pMsgNo = 0x1498; break;
    case 0x1498: *pMsgNo = 0x1499; break;
    case 0x1499: *pMsgNo = 0x149A; break;
    case 0x149A: *pMsgNo = 0x149B; break;
    case 0x149B: *pMsgNo = 0x149C; break;
    case 0x149C: *pMsgNo = 0x149D; break;
    default:
        msgStatus = fopMsgStts_MSG_ENDS_e;
        break;
    }
    return msgStatus;
}

/* 00001E84-00001F14       .text getMsg_BJ1_0__11daNpc_Bj1_cFv */
u32 daNpc_Bj1_c::getMsg_BJ1_0() {
    if (!dComIfGs_isEventBit(0x0604)) {
        return 0x140E;
    }
    if (dKyw_get_windsdir() == 1) {
        return dComIfGs_isEventBit(0x0C80) ? 0x1414 : 0x1412;
    }
    return 0x1410 + (dComIfGs_isEventBit(0x0904) != 0);
}

/* 00001F14-00001F54       .text getMsg_BJ2_0__11daNpc_Bj1_cFv */
u32 daNpc_Bj1_c::getMsg_BJ2_0() {
    return dComIfGs_isEventBit(0x0920) ? 0x13F4 : 0x13F2;
}

/* 00001F54-00001FA8       .text getMsg_BJ3_0__11daNpc_Bj1_cFv */
u32 daNpc_Bj1_c::getMsg_BJ3_0() {
    if (mbMakarSaved) {
        return 0x13FB;
    }
    return dComIfGs_isEventBit(0x0C20) ? 0x13FA : 0x13F8;
}

/* 00001FA8-00001FE8       .text getMsg_BJ4_0__11daNpc_Bj1_cFv */
u32 daNpc_Bj1_c::getMsg_BJ4_0() {
    return dComIfGs_isEventBit(0x0C08) ? 0x13FF : 0x13FD;
}

/* 00001FE8-00002028       .text getMsg_BJ5_0__11daNpc_Bj1_cFv */
u32 daNpc_Bj1_c::getMsg_BJ5_0() {
    return dComIfGs_isEventBit(0x0C04) ? 0x13F7 : 0x13F5;
}

/* 00002028-00002068       .text getMsg_BJ6_0__11daNpc_Bj1_cFv */
u32 daNpc_Bj1_c::getMsg_BJ6_0() {
    return dComIfGs_isEventBit(0x0C02) ? 0x1405 : 0x1402;
}

/* 00002068-000021C4       .text getMsg_BJ7_0__11daNpc_Bj1_cFv */
u32 daNpc_Bj1_c::getMsg_BJ7_0() {
    if (mbGaveWater) {
        mbGaveWater = false;
        return 0x142B;
    }
    if (mbGaveWater2) {
        mbGaveWater2 = false;
        return 0x142C;
    }
    if (mItemNo == dItemNo_BOKOBABA_SEED_e) {
        return dComIfGs_isEventBit(0x1B80) ? 0x1424 : 0x1422;
    }
    if (mItemNo != 0xFF) {
        return 0x1421;
    }
    if (dComIfGs_isSymbol(2)) {
        if (!dComIfGs_isEventBit(0x0D08)) {
            return 0x1433;
        }
        if (dComIfGs_isEventBit(0x1C80)) {
            return dComIfGs_isEventBit(0x1B80) ? 0x141E : 0x141F;
        }
        return 0x1431;
    }
    if (dComIfGs_isEventBit(0x0D08)) {
        return dComIfGs_isEventBit(0x1B80) ? 0x141E : 0x141F;
    }
    return 0x1416;
}

/* 000021C4-00002254       .text getMsg_BJ8_0__11daNpc_Bj1_cFv */
u32 daNpc_Bj1_c::getMsg_BJ8_0() {
    if (!dComIfGs_isEventBit(0x0D40)) {
        return 0x1406;
    }
    if (dKyw_get_windsdir() == 7) {
        return dComIfGs_isEventBit(0x0D10) ? 0x140D : 0x140B;
    }
    return 0x1409 + (dComIfGs_isEventBit(0x0D20) != 0);
}

/* 00002254-00002294       .text getMsg_BJ9_0__11daNpc_Bj1_cFv */
u32 daNpc_Bj1_c::getMsg_BJ9_0() {
    return dComIfGs_isEventBit(0x0C10) ? 0x13F0 : 0x13ED;
}

/* 00002294-0000242C       .text getMsg_Corog__11daNpc_Bj1_cFv */
u32 daNpc_Bj1_c::getMsg_Corog() {
    if (chkReg(0x9AFF)) {
        if (dComIfGs_isEventBit(0x0102)) {
            return 0x1485 + (chkReg(0x99FF) != 0);
        }
        if (!chkReg(0x9EFF)) {
            return chkReg(0x98FF) ? 0x149E : 0x1487;
        }
        if (chkReg(0x96FF)) {
            return 0x1484;
        }
        // Count the Koroks that still haven't been given their seed.
        u8 reg = dComIfGs_getEventReg(0x9EFF);
        s16 num = 0;
        for (int i = 0; i < 8; i++) {
            if (reg & 1) {
                num++;
            }
            reg >>= 1;
        }
        dComIfGp_setMessageCountNumber(8 - num);
        return 0x1482;
    }
    if (dComIfGs_isEventBit(0x2E10)) {
        return chkReg(0x97FF) ? 0x1494 : 0x1497;
    }
    return chkReg(0x97FF) ? 0x1494 : 0x148A;
}

/* 0000242C-000024EC       .text getMsg__11daNpc_Bj1_cFv */
u32 daNpc_Bj1_c::getMsg() {
    u32 msgNo = 0;
    switch (mSpecificType) {
    case 0:
        msgNo = getMsg_BJ1_0();
        break;
    case 2:
        msgNo = getMsg_BJ2_0();
        break;
    case 4:
        msgNo = getMsg_BJ3_0();
        break;
    case 6:
        msgNo = getMsg_BJ4_0();
        break;
    case 8:
        msgNo = getMsg_BJ5_0();
        break;
    case 10:
        msgNo = getMsg_BJ6_0();
        break;
    case 12:
        msgNo = getMsg_BJ7_0();
        break;
    case 13:
        msgNo = getMsg_BJ8_0();
        break;
    case 15:
        msgNo = getMsg_BJ9_0();
        break;
    case 1:
    case 3:
    case 5:
    case 7:
    case 9:
    case 11:
    case 14:
    case 16:
        msgNo = getMsg_Corog();
        break;
    }
    return msgNo;
}

/* 000024EC-0000256C       .text chkAttention__11daNpc_Bj1_cFv */
bool daNpc_Bj1_c::chkAttention() {
    dAttention_c& attention = dComIfGp_getAttention();
    if (attention.LockonTruth()) {
        return this == attention.LockonTarget(0);
    }
    return this == attention.ActionTarget(0);
}

/* 0000256C-000025D4       .text setAttention__11daNpc_Bj1_cFb */
void daNpc_Bj1_c::setAttention(bool i_force) {
    attention_info.position.set(current.pos.x, current.pos.y + l_HIO.mChild[mType].mPrm.mAttPosOffsetY,
                                current.pos.z);
    if (mbSetEyePos != 0 || i_force) {
        eyePos.set(mEyePos.x, mEyePos.y, mEyePos.z);
    }
}

/* 000025D4-00002608       .text searchByID__11daNpc_Bj1_cFUi */
fopAc_ac_c* daNpc_Bj1_c::searchByID(fpc_ProcID i_procID) {
    fopAc_ac_c* actor = NULL;
    fopAcM_SearchByID(i_procID, &actor);
    return actor;
}

/* 00002608-000026B8       .text partner_srch_sub__11daNpc_Bj1_cFPFPvPv_Pv */
bool daNpc_Bj1_c::partner_srch_sub(fpcLyIt_JudgeFunc i_searchFunc) {
    bool found = false;
    mPartnerProcID = fpcM_ERROR_PROCESS_ID_e;
    l_check_wrk = 0;
    for (int i = 0; i < (int)ARRAY_SIZE(l_check_inf); i++) {
        l_check_inf[i] = NULL;
    }
    fpcEx_Search(i_searchFunc, this);
    if (l_check_wrk != 0) {
        mPartnerProcID = fopAcM_GetID(l_check_inf[0]);
        found = true;
    }
    return found;
}

/* 000026B8-00002724       .text partner_srch__11daNpc_Bj1_cFv */
void daNpc_Bj1_c::partner_srch() {
    bool found = false;
    if (mActionStatus == 1) {
        switch (mSpecificType) {
        case 4:
            found = partner_srch_sub(searchActor_Jb);
            break;
        }
        if (found) {
            mActionStatus++;
        }
    }
}

/* 00002724-000027B0       .text setCollision_SP___11daNpc_Bj1_cFv */
void daNpc_Bj1_c::setCollision_SP_() {
    static f32 l_chk_tbl[][2] = {
        {130.0f, 40.0f},
        {100.0f, 40.0f},
        {150.0f, 40.0f},
        {100.0f, 40.0f},
        {100.0f, 40.0f},
        {130.0f, 40.0f},
        {130.0f, 40.0f},
        {130.0f, 40.0f},
        {130.0f, 40.0f},
    };
    mCyl.SetC(current.pos);
    mCyl.SetR(l_chk_tbl[mType][1]);
    mCyl.SetH(l_chk_tbl[mType][0]);
    dComIfG_Ccsp()->Set(&mCyl);
}

/* 000027B0-00002840       .text set_pthPoint__11daNpc_Bj1_cFUc */
void daNpc_Bj1_c::set_pthPoint(u8 i_idx) {
    if (mPathRun.getPath() != NULL) {
        u8 maxPoint = mPathRun.maxPoint();
        if (i_idx > maxPoint) {
            i_idx = maxPoint;
        }
        mPathRun.setIdx(i_idx);
        current.pos = mPathRun.getPoint(i_idx);
        mPathRun.nextIdxAuto();
    }
}

/* 00002840-00002988       .text bj_clcFlySpd__11daNpc_Bj1_cFv */
void daNpc_Bj1_c::bj_clcFlySpd() {
    daNpc_Bj1_childHIO_c::hio_prm_c& prm = l_HIO.mChild[mType].mPrm;
    switch (mFlyState) {
    case 0:
        break;
    case 1: {
        s16 targetAngle = cLib_targetAngleY(&current.pos, &mTargetPos);
        cLib_addCalcAngleS(&current.angle.y, targetAngle, prm.mFlyAngleScale, prm.mFlyAngleMaxStep, 0);
        mbFlyUp = (mTargetPos.y - current.pos.y) > prm.mFlyUpThreshold;
        f32 speedY = prm.mFlySpeedY;
        if (!mbFlyUp) {
            speedY *= -1.0f;
        }
        cLib_chaseF(&speed.y, speedY, prm.mFlyAccelY);
        break;
    }
    case 2:
        cLib_chaseF(&speed.y, -prm.mFlySpeedY, -prm.mFlyAccelY);
        break;
    }
    cLib_chaseF(&speedF, mTargetSpeed, mSpeedStep);
}

/* 00002988-00002B80       .text bj_movPass__11daNpc_Bj1_cFb */
int daNpc_Bj1_c::bj_movPass(bool i_setUp) {
    int ret = 0;
    u8 prevIdx = mPathRun.getIdx();
    if (mPathRun.getPath() != NULL && dPath_ChkClose(mPathRun.getPath())) {
        if (!mPathRun.chkPointPass(current.pos, mPathRun.getDir() != 0)) {
            return ret;
        }
        mPathRun.nextIdxAuto();
        ret = 1;
        if (!i_setUp) {
            return ret;
        }
    } else {
        cXyz diff = mTargetPos - current.pos;
        cXyz diffXZ(diff.x, 0.0f, diff.z);
        if (!(diffXZ.abs() <= mGoalR)) {
            return ret;
        }
        ret = 1;
        if (mPathRun.getPath() != NULL && !mPathRun.nextIdxAuto()) {
            ret = 2;
        }
        if (!i_setUp) {
            return ret;
        }
    }

    cXyz nextPoint = mPathRun.getPoint(mPathRun.getIdx());
    cXyz prevPoint = mPathRun.getPoint(prevIdx);
    mbFlyUp = prevPoint.y <= nextPoint.y;
    return ret;
}


/* 00002B80-00002EDC       .text bj_flyMove__11daNpc_Bj1_cFv */
bool daNpc_Bj1_c::bj_flyMove() {
    if (mFlyState == 0) {
        return false;
    }
    if (mbFlyEnd) {
        mbNoPosMove = true;
        return true;
    }

    daNpc_Bj1_childHIO_c::hio_prm_c& prm = l_HIO.mChild[mType].mPrm;
    if (mPathRun.getPath() != NULL) {
        mTargetPos = mPathRun.getPoint(mPathRun.getIdx());
    }
    if (mFlyState == 1 || mFlyState == 2 || mFlyState == 7) {
        s16 spd = mPrpSpeed + prm.mPrpAccel;
        if (spd > prm.mPrpMaxSpeed) {
            spd = prm.mPrpMaxSpeed;
        }
        mPrpSpeed = spd;
    }

    switch (mFlyState) {
    case 1: {
        bj_clcFlySpd();
        int pass = bj_movPass(true);
        if (pass >= 1 && pass < 3) {
            mbFlyEnd = true;
        }
        break;
    }
    case 2:
        // Descend until close to the ground.
        bj_clcFlySpd();
        mbFlyEnd = (current.pos.y - mObjAcch.GetGroundH()) < prm.mLandHeight;
        if (mbFlyEnd) {
            setAnm_NUM(1);
            speed.y = 0.0f;
            mFlyState = 3;
        }
        break;
    case 6: {
        // Wait for the leaf open animation to finish.
        bool stopped = mpPrpMorf->isStop();
        mbFlyEnd = stopped;
        if (mbFlyEnd) {
            mFlyState = 7;
        }
        break;
    }
    case 7:
        // Spin the leaf up before taking off.
        mbFlyEnd = mPrpSpeed > prm.mPrpTakeOffSpeed;
        if (mbFlyEnd) {
            setAnm_NUM(10);
            mFlyTimer = prm.mFlyTime;
            mFlyState = 1;
        }
        break;
    case 3: {
        s16 spd = mPrpSpeed - prm.mPrpAccel;
        if (spd < 0) {
            spd = 0;
        }
        mPrpSpeed = spd;
        mbFlyEnd = mPrpSpeed == 0;
        if (mbFlyEnd) {
            setAnm_prp(2);
            mFlyState = 4;
        }
        break;
    }
    case 4:
        mbFlyEnd = mpPrpMorf->checkFrame(0.0f) != 0;
        if (mbFlyEnd) {
            mbFlying = false;
            gravity = -4.5f;
            mFlyState = 5;
        }
        break;
    case 5:
        mbFlyEnd = mObjAcch.ChkGroundHit() != 0;
        if (mbFlyEnd) {
            mFlyState = 0;
        }
        break;
    }
    return true;
}


/* 00002EDC-00002F5C       .text bj_clcMovSpd__11daNpc_Bj1_cFv */
void daNpc_Bj1_c::bj_clcMovSpd() {
    if (mMoveState == 0) {
        daNpc_Bj1_childHIO_c::hio_prm_c& prm = l_HIO.mChild[mType].mPrm;
        cLib_addCalcAngleS(&current.angle.y, cLib_targetAngleY(&current.pos, &mTargetPos), prm.mWalkAngleScale,
                           prm.mWalkAngleMaxStep, 0);
    }
    cLib_chaseF(&speedF, mTargetSpeed, mSpeedStep);
}

/* 00002F5C-000030A4       .text bj_nMove__11daNpc_Bj1_cFv */
void daNpc_Bj1_c::bj_nMove() {
    if (mbMoveEnd) {
        mbNoPosMove = true;
        return;
    }

    switch (mMoveState) {
    case 1:
        mMoveState = 2;
        return;
    case 2:
        // Jumping: wait for the landing.
        if (mObjAcch.ChkGroundHit()) {
            setAnm_NUM(8);
            speedF = 0.0f;
            gravity = -4.5f;
            mMoveState = 0;
        }
        return;
    }

    if (mbPathMove == 1 && mMoveState == 0) {
        bj_clcMovSpd();
        f32 rate = speedF * l_HIO.mChild[mType].mPrm.mWalkAnmRate;
        if (rate < 0.5f) {
            rate = 0.5f;
        }
        mpMorf->setPlaySpeed(rate);
        switch (bj_movPass(false)) {
        case 1:
            mbMoveEnd = true;
            break;
        case 2:
            mbMoveEnd = true;
            mbPathMove = 0;
            break;
        }
    }
}

/* 000030A4-000031F4       .text setPrtcl_drugPot_1__11daNpc_Bj1_cFv */
void daNpc_Bj1_c::setPrtcl_drugPot_1() {
    f32 x, z;
    s16 angle;
    if (dComIfGp_getMapTrans(fopAcM_GetRoomNo(this), &x, &z, &angle)) {
        mPotAngle.set(0, angle, 0);
        mPotPos.set(x, 0.0f, z);
        mpDrugPotEmitter[0] = dComIfGp_particle_set(dPa_name::ID_AK_SN_DRUGPOT00, &mPotPos, &mPotAngle, NULL, 0xFF,
                                                    NULL, fopAcM_GetRoomNo(this));
        mpDrugPotEmitter[1] = dComIfGp_particle_set(dPa_name::ID_AK_SN_DRUGPOT01, &mPotPos, &mPotAngle, NULL, 0xFF,
                                                    NULL, fopAcM_GetRoomNo(this));
        mpDrugPotEmitter[2] = dComIfGp_particle_set(dPa_name::ID_AK_SN_DRUGPOT02, &mPotPos, &mPotAngle, NULL, 0xFF,
                                                    NULL, fopAcM_GetRoomNo(this));
    }
}

/* 000031F4-000032B4       .text setPrtcl_drugPot_2__11daNpc_Bj1_cFv */
void daNpc_Bj1_c::setPrtcl_drugPot_2() {
    f32 x, z;
    s16 angle;
    if (dComIfGp_getMapTrans(fopAcM_GetRoomNo(this), &x, &z, &angle)) {
        mPotAngle.set(0, angle, 0);
        mPotPos.set(x, 0.0f, z);
        mpDrugMadeEmitter = dComIfGp_particle_set(dPa_name::ID_AK_SN_DRUGPOT03, &mPotPos, &mPotAngle, NULL, 0xFF,
                                                  NULL, fopAcM_GetRoomNo(this));
    }
}

/* 000032B4-00003330       .text delPrtcl_drugPot__11daNpc_Bj1_cFv */
void daNpc_Bj1_c::delPrtcl_drugPot() {
    for (int i = 0; i < 3; i++) {
        if (mpDrugPotEmitter[i] != NULL) {
            mpDrugPotEmitter[i]->becomeInvalidEmitter();
            mpDrugPotEmitter[i] = NULL;
        }
    }
}

/* 00003330-000033F4       .text setPrtcl_danceLR__11daNpc_Bj1_cFv */
void daNpc_Bj1_c::setPrtcl_danceLR() {
    delPrtcl_danceLR();
    mpDanceEmitter[0] = dComIfGp_particle_set(dPa_name::ID_AK_SN_NIYATODANCEL00, &current.pos, NULL, NULL, 0xFF, NULL,
                                              fopAcM_GetRoomNo(this));
    mpDanceEmitter[1] = dComIfGp_particle_set(dPa_name::ID_AK_SN_NIYATODANCER00, &current.pos, NULL, NULL, 0xFF, NULL,
                                              fopAcM_GetRoomNo(this));
}

/* 000033F4-00003484       .text flwPrtcl_danceLR__11daNpc_Bj1_cFv */
void daNpc_Bj1_c::flwPrtcl_danceLR() {
    J3DModel* model = mpMorf->getModel();
    if (mpDanceEmitter[0] != NULL) {
        mpDanceEmitter[0]->setGlobalRTMatrix(model->getAnmMtx(m_armL2_jnt_num));
    }
    if (mpDanceEmitter[1] != NULL) {
        mpDanceEmitter[1]->setGlobalRTMatrix(model->getAnmMtx(m_armR2_jnt_num));
    }
}

/* 00003484-000034D8       .text delPrtcl_danceLR__11daNpc_Bj1_cFv */
void daNpc_Bj1_c::delPrtcl_danceLR() {
    for (int i = 0; i < 2; i++) {
        if (mpDanceEmitter[i] != NULL) {
            mpDanceEmitter[i]->becomeInvalidEmitter();
            mpDanceEmitter[i] = NULL;
        }
    }
}

/* 000034D8-00003594       .text setPrtcl_peraProOpen__11daNpc_Bj1_cFv */
void daNpc_Bj1_c::setPrtcl_peraProOpen() {
    mDoMtx_stack_c::copy(mpPrpMorf->getModel()->getAnmMtx(m_cen_jnt_num));
    MtxP mtx = mDoMtx_stack_c::get();
    mPrpOpenPos.set(mtx[0][3], mtx[1][3], mtx[2][3]);
    mpPrpOpenEmitter = dComIfGp_particle_set(dPa_name::ID_AK_SN_PERAPROOPEN00, &mPrpOpenPos, &current.angle, NULL,
                                             0xFF, NULL, fopAcM_GetRoomNo(this));
}

/* 00003594-00003774       .text createSeed__11daNpc_Bj1_cFv */
bool daNpc_Bj1_c::createSeed() {
    static const s16 a_angle_tbl[] = {-0x1000, -0x0A00, 0x0A00, 0x1000};

    fopAc_ac_c* items[4];
    for (int i = 0; i < 4; i++) {
        mSeedID[i] = fpcM_ERROR_PROCESS_ID_e;
        items[i] = NULL;
    }

    // Throw four Boko Baba Seeds out of the right hand.
    mDoMtx_stack_c::copy(mpMorf->getModel()->getAnmMtx(m_armR2_jnt_num));
    MtxP mtx = mDoMtx_stack_c::get();
    cXyz pos(mtx[0][3], mtx[1][3], mtx[2][3]);

    int i;
    for (i = 0; i < 4; i++) {
        csXyz angle(0, 0, 0);
        cXyz scale(0.2f, 0.2f, 0.2f);
        angle.y = current.angle.y + a_angle_tbl[i];
        f32 speedY = 14.0f + cM_rndFX(4.0f);
        f32 speedFwd = 10.0f + cM_rndFX(1.0f);
        items[i] = fopAcM_createItemForKP2(&pos, dItemNo_BOKOBABA_SEED_e, fopAcM_GetRoomNo(this), &angle, &scale,
                                           speedFwd, speedY, -2.0f, 1);
        if (items[i] == NULL) {
            break;
        }
        fopAcM_OnStatus(items[i], fopAcStts_UNK4000_e);
        mSeedID[i] = fopAcM_GetID(items[i]);
    }
    return i == 4;
}

/* 00003774-000037E4       .text deleteSeed__11daNpc_Bj1_cFv */
bool daNpc_Bj1_c::deleteSeed() {
    for (int i = 0; i < 4; i++) {
        fopAc_ac_c* seed = searchByID(mSeedID[i]);
        if (seed != NULL) {
            mSeedID[i] = fpcM_ERROR_PROCESS_ID_e;
            fopAcM_delete(seed);
        }
    }
    return true;
}

/* 000037E4-00003998       .text charDecide__11daNpc_Bj1_cFi */
bool daNpc_Bj1_c::charDecide(int i_param) {
    mType = -1;
    mSpecificType = -1;
    // Each profile (Bj1..Bj9) is a different Korok; parameter 1 is its "seed hunt" variant
    // (Koroks spread out on the Great Sea islands).
    switch (fopAcM_GetName(this)) {
    case fpcNm_NPC_BJ1_e:
        mType = 0;
        mSpecificType = i_param == 1 ? 1 : 0;
        break;
    case fpcNm_NPC_BJ2_e:
        mType = 1;
        mSpecificType = i_param == 1 ? 3 : 2;
        break;
    case fpcNm_NPC_BJ3_e:
        mType = 2;
        mSpecificType = i_param == 1 ? 5 : 4;
        break;
    case fpcNm_NPC_BJ4_e:
        mType = 3;
        mSpecificType = i_param == 1 ? 7 : 6;
        break;
    case fpcNm_NPC_BJ5_e:
        mType = 4;
        mSpecificType = i_param == 1 ? 9 : 8;
        break;
    case fpcNm_NPC_BJ6_e:
        mType = 5;
        mSpecificType = i_param == 1 ? 11 : 10;
        break;
    case fpcNm_NPC_BJ7_e:
        mType = 6;
        mSpecificType = 12;
        break;
    case fpcNm_NPC_BJ8_e:
        mType = 7;
        mSpecificType = i_param == 1 ? 14 : 13;
        break;
    case fpcNm_NPC_BJ9_e:
        mType = 8;
        mSpecificType = i_param == 1 ? 16 : 15;
        break;
    default:
        return false;
    }
    return true;
}

/* 00003998-000039DC       .text eInit_setLocFlag__11daNpc_Bj1_cFPi */
void daNpc_Bj1_c::eInit_setLocFlag(int* i_prm) {
    mbHeadOnlyFollow = false;
    if (i_prm == NULL) {
        return;
    }
    switch (*i_prm) {
    case 1:
        mbHeadOnlyFollow = true;
        break;
    case 2:
        m_jnt.setTrn();
        break;
    }
}

/* 000039DC-00003A14       .text eInit_setShapeAngleY__11daNpc_Bj1_cFPis */
void daNpc_Bj1_c::eInit_setShapeAngleY(int* i_prm, s16 i_angle) {
    mbSetShapeAngle = false;
    if (i_prm == NULL) {
        return;
    }
    mbSetShapeAngle = *i_prm == 1;
    if (mbSetShapeAngle) {
        shape_angle.y = i_angle;
    }
}

/* 00003A14-00003A30       .text eInit_setEvTimer__11daNpc_Bj1_cFPi */
void daNpc_Bj1_c::eInit_setEvTimer(int* i_prm) {
    mEvTimer = 0;
    if (i_prm != NULL) {
        mEvTimer = *i_prm;
    }
}

/* 00003A30-00003B10       .text eInit_calcRelativPos__11daNpc_Bj1_cFP4cXyzPi */
cXyz daNpc_Bj1_c::eInit_calcRelativPos(cXyz* i_offset, int* i_angle) {
    s16 angle;
    if (i_angle != NULL) {
        angle = shape_angle.y + (s16)*i_angle;
    } else {
        angle = shape_angle.y;
    }
    cXyz offset;
    if (i_offset != NULL) {
        offset = *i_offset;
    } else {
        offset.set(0.0f, 0.0f, 0.0f);
    }
    mDoMtx_stack_c::transS(current.pos);
    mDoMtx_stack_c::YrotM(angle);
    cXyz pos;
    mDoMtx_stack_c::multVec(&offset, &pos);
    return pos;
}

/* 00003B10-00003B20       .text eInit_prmFloat__11daNpc_Bj1_cFPff */
f32 daNpc_Bj1_c::eInit_prmFloat(f32* i_prm, f32 i_default) {
    if (i_prm != NULL) {
        return *i_prm;
    }
    return i_default;
}

/* 00003B20-00003D3C       .text eInit_ATTENTION___11daNpc_Bj1_cFPiPiPiP4cXyzPiPiPi */
void daNpc_Bj1_c::eInit_ATTENTION_(int* i_prm0, int* i_prm1, int* i_prm2, cXyz* i_offset, int* i_angle,
                                   int* i_index, int* i_timer)
{
    if (i_prm0 == NULL) {
        return;
    }

    // The original leaves the angle uninitialized for some cases; keep the current one there.
    s16 angle = shape_angle.y;
    switch (*i_prm0) {
    case 0:
        break;
    case 1:
        mLookMode = 1;
        angle = cLib_targetAngleY(&current.pos, &dComIfGp_getPlayer(0)->current.pos);
        break;
    case 2:
        if (i_offset == NULL) {
            return;
        }
        mLookMode = 2;
        angle = cLib_targetAngleY(&current.pos, i_offset);
        break;
    case 3:
        mLookMode = 2;
        mInitPos = eInit_calcRelativPos(i_offset, i_angle);
        angle = cLib_targetAngleY(&current.pos, &mInitPos);
        break;
    case 4:
        if (i_angle == NULL) {
            return;
        }
        mLookMode = 3;
        angle = *i_angle;
        break;
    case 5: {
        if (mPathRun.getPath() == NULL) {
            return;
        }
        u8 idx = mPathRun.getIdx();
        if (i_index != NULL) {
            idx = *i_index;
        }
        mInitPos = mPathRun.getPoint(idx);
        mLookMode = 2;
        break;
    }
    case 6: {
        fopAc_ac_c* partner = searchByID(mPartnerProcID);
        if (partner == NULL) {
            return;
        }
        mLookMode = 2;
        mInitPos = partner->eyePos;
        angle = cLib_targetAngleY(&current.pos, &mInitPos);
        break;
    }
    case 7:
        mLookMode = 2;
        mInitPos = mPotPos;
        mInitPos.y = eyePos.y;
        angle = cLib_targetAngleY(&current.pos, &mInitPos);
        break;
    default:
        mLookMode = 0;
        break;
    }

    eInit_setLocFlag(i_prm1);
    eInit_setShapeAngleY(i_prm2, angle);
    eInit_setEvTimer(i_timer);
}

/* 00003D3C-00003E24       .text eInit_PLYER_MOV_1___11daNpc_Bj1_cFv */
void daNpc_Bj1_c::eInit_PLYER_MOV_1_() {
    fopAc_ac_c* player = dComIfGp_getPlayer(0);
    s16 angle = cLib_targetAngleY(&mInitialPos, &player->current.pos);
    cXyz goal;
    if (abs((s16)(angle - mInitialAngle.y)) > 0x1000) {
        // Make the player walk in front of the Korok.
        mDoMtx_stack_c::transS(current.pos);
        mDoMtx_stack_c::YrotM(mInitialAngle.y);
        cXyz offset(0.0f, 0.0f, 120.0f);
        mDoMtx_stack_c::multVec(&offset, &goal);
    } else {
        goal = player->current.pos;
    }
    dComIfGp_evmng_setGoal(&goal);
}

/* 00003E24-00003F04       .text eInit_MOV___11daNpc_Bj1_cFPfPfPfPi */
void daNpc_Bj1_c::eInit_MOV_(f32* i_goalR, f32* i_speed, f32* i_accel, int* i_timer) {
    u8 idx = mPathRun.getIdx();
    setAnm_NUM(8);
    mLookMode = 0;
    mGoalR = eInit_prmFloat(i_goalR, 0.0f);
    mTargetSpeed = eInit_prmFloat(i_speed, 0.0f);
    mSpeedStep = eInit_prmFloat(i_accel, 0.0f);
    mTargetPos = mPathRun.getPoint(idx);
    eInit_setEvTimer(i_timer);
    mbMoveEnd = false;
    mbPathMove = 1;
}

/* 00003F04-00003F74       .text eInit_JMP___11daNpc_Bj1_cFPfPf */
void daNpc_Bj1_c::eInit_JMP_(f32* i_speed, f32* i_gravity) {
    mMoveState = 1;
    speed.y = eInit_prmFloat(i_speed, 0.0f);
    gravity = eInit_prmFloat(i_gravity, 0.0f);
    setAnm_NUM(4);
}

/* 00003F74-0000406C       .text eInit_CHG_PTH___11daNpc_Bj1_cFPiPi */
void daNpc_Bj1_c::eInit_CHG_PTH_(int* i_pathNo, int* i_index) {
    mPathRun.setInf(mPathNo, current.roomNo, TRUE);
    if (mPathRun.getPath() != NULL && i_pathNo != NULL) {
        int pathNo = *i_pathNo;
        if (pathNo > 0) {
            dPath* path = mPathRun.nextPath(current.roomNo);
            for (int i = 0; i < pathNo - 1; i++) {
                if (path == NULL) {
                    break;
                }
                path = dPath_GetNextRoomPath(path, current.roomNo);
            }
            if (path != NULL) {
                mPathRun.setInfDrct(path);
            }
        }
    }
    if (i_index != NULL) {
        u8 idx = *i_index;
        if (idx >= mPathRun.maxPoint()) {
            idx = mPathRun.maxPoint() - 1;
        }
        mPathRun.setIdx(idx);
    }
}

/* 0000406C-000040BC       .text eInit_END_MOV___11daNpc_Bj1_cFv */
void daNpc_Bj1_c::eInit_END_MOV_() {
    setAnm_NUM(0);
    mbPathMove = 0;
    mTargetSpeed = 0.0f;
    speedF = mTargetSpeed;
    mSpeedStep = 0.0f;
}

/* 000040BC-000040F4       .text eInit_SET_TNE___11daNpc_Bj1_cFv */
void daNpc_Bj1_c::eInit_SET_TNE_() {
    setAnm_NUM(9);
    mLookMode = 0;
}

/* 000040F4-00004114       .text eInit_DEL_TNE___11daNpc_Bj1_cFv */
void daNpc_Bj1_c::eInit_DEL_TNE_() {
    deleteSeed();
}

/* 00004114-0000417C       .text eInit_SET_ANM___11daNpc_Bj1_cFPiPf */
void daNpc_Bj1_c::eInit_SET_ANM_(int* i_anmNo, f32* i_morf) {
    if (i_anmNo == NULL) {
        return;
    }
    s8 anmNo = *i_anmNo;
    if (anmNo >= 0 && anmNo < 11) {
        setAnm_NUM(anmNo);
        if (i_morf != NULL) {
            mpMorf->setMorf(*i_morf);
        }
    }
}

/* 0000417C-000044E4       .text event_actionInit__11daNpc_Bj1_cFi */
void daNpc_Bj1_c::event_actionInit(int i_staffIdx) {
    int* actNo = dComIfGp_evmng_getMyIntegerP(i_staffIdx, (char*)"ActNo");
    if (actNo == NULL) {
        return;
    }
    mActNo = *actNo;
    mbSetEyePos = 0;

    switch (mActNo) {
    case 0: {
        int* prm0 = dComIfGp_evmng_getMyIntegerP(i_staffIdx, (char*)"prm_0");
        int* prm1 = dComIfGp_evmng_getMyIntegerP(i_staffIdx, (char*)"prm_1");
        int* prm2 = dComIfGp_evmng_getMyIntegerP(i_staffIdx, (char*)"prm_2");
        cXyz* offset = dComIfGp_evmng_getMyXyzP(i_staffIdx, (char*)"Offst");
        int* angle = dComIfGp_evmng_getMyIntegerP(i_staffIdx, (char*)"Angle");
        int* index = dComIfGp_evmng_getMyIntegerP(i_staffIdx, (char*)"Index");
        int* timer = dComIfGp_evmng_getMyIntegerP(i_staffIdx, (char*)"Timer");
        mbSetEyePos = 1;
        eInit_ATTENTION_(prm0, prm1, prm2, offset, angle, index, timer);
        break;
    }
    case 1:
        eInit_PLYER_MOV_1_();
        break;
    case 2:
    case 8: {
        f32* goalR = dComIfGp_evmng_getMyFloatP(i_staffIdx, (char*)"GoalR");
        f32* speed = dComIfGp_evmng_getMyFloatP(i_staffIdx, (char*)"Speed");
        f32* accel = dComIfGp_evmng_getMyFloatP(i_staffIdx, (char*)"Accel");
        int* timer = dComIfGp_evmng_getMyIntegerP(i_staffIdx, (char*)"Timer");
        mbSetEyePos = 1;
        eInit_MOV_(goalR, speed, accel, timer);
        break;
    }
    case 3: {
        f32* speed = dComIfGp_evmng_getMyFloatP(i_staffIdx, (char*)"Speed");
        f32* gravity = dComIfGp_evmng_getMyFloatP(i_staffIdx, (char*)"Grvty");
        mbSetEyePos = 1;
        eInit_JMP_(speed, gravity);
        break;
    }
    case 4: {
        int* pathNo = dComIfGp_evmng_getMyIntegerP(i_staffIdx, (char*)"PthNo");
        int* index = dComIfGp_evmng_getMyIntegerP(i_staffIdx, (char*)"Index");
        eInit_CHG_PTH_(pathNo, index);
        break;
    }
    case 5:
        eInit_END_MOV_();
        break;
    case 6:
        eInit_SET_TNE_();
        break;
    case 7:
        eInit_DEL_TNE_();
        break;
    case 9: {
        int* anmNo = dComIfGp_evmng_getMyIntegerP(i_staffIdx, (char*)"AnmNo");
        f32* morf = dComIfGp_evmng_getMyFloatP(i_staffIdx, (char*)"Morfc");
        eInit_SET_ANM_(anmNo, morf);
        break;
    }
    }
}

/* 000044E4-00004530       .text eMove_ATTENTION___11daNpc_Bj1_cFv */
bool daNpc_Bj1_c::eMove_ATTENTION_() {
    if (mEvTimer >= 0) {
        return cLib_calcTimer(&mEvTimer) == 0;
    }
    return !m_jnt.trnChk();
}

/* 00004530-00004580       .text eMove_MOV___11daNpc_Bj1_cFv */
bool daNpc_Bj1_c::eMove_MOV_() {
    if (mEvTimer >= 0) {
        return cLib_calcTimer(&mEvTimer) == 0;
    }
    return mbMoveEnd == 1;
}

/* 00004580-00004594       .text eMove_JMP___11daNpc_Bj1_cFv */
bool daNpc_Bj1_c::eMove_JMP_() {
    return mMoveState == 0;
}

/* 00004594-000045F0       .text eMove_SET_TNE___11daNpc_Bj1_cFv */
bool daNpc_Bj1_c::eMove_SET_TNE_() {
    if (mpMorf->checkFrame(20.0f)) {
        createSeed();
    }
    return mAnmEnd != 0;
}

/* 000045F0-00004678       .text eMove_PTH_MOV___11daNpc_Bj1_cFv */
bool daNpc_Bj1_c::eMove_PTH_MOV_() {
    bool done = mbPathMove == 0;
    if (!done) {
        if (mbMoveEnd) {
            mTargetPos = mPathRun.getPoint(mPathRun.getIdx());
        }
        mbMoveEnd = false;
    }
    return done;
}

/* 00004678-000046E8       .text event_action__11daNpc_Bj1_cFv */
bool daNpc_Bj1_c::event_action() {
    switch (mActNo) {
    case 0:
        return eMove_ATTENTION_();
    case 2:
        return eMove_MOV_();
    case 3:
        return eMove_JMP_();
    case 6:
        return eMove_SET_TNE_();
    case 8:
        return eMove_PTH_MOV_();
    default:
        return true;
    }
}

/* 000046E8-000047D4       .text privateCut__11daNpc_Bj1_cFi */
void daNpc_Bj1_c::privateCut(int i_staffIdx) {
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
    bool end;
    switch (mActIdx) {
    case 0:
        end = event_action();
        break;
    default:
        end = true;
        break;
    }
    if (end) {
        dComIfGp_evmng_cutEnd(i_staffIdx);
    }
}

/* 000047D4-000047F4       .text endEvent__11daNpc_Bj1_cFv */
void daNpc_Bj1_c::endEvent() {
    dComIfGp_event_reset();
    mAnmAtr = 0xFF;
}

/* 000047F4-0000482C       .text isEventEntry__11daNpc_Bj1_cFv */
int daNpc_Bj1_c::isEventEntry() {
    return dComIfGp_evmng_getMyStaffId(mEventCut.getActorName());
}

/* 0000482C-00004914       .text event_proc__11daNpc_Bj1_cFi */
void daNpc_Bj1_c::event_proc(int i_staffIdx) {
    if (dComIfGp_evmng_endCheck(mEventIdx[mEventNo])) {
        switch (mEventNo) {
        case 0:
            // "Mak_Drg": the potion was made.
            mOrder = 1;
            mbGaveWater = true;
            break;
        case 1:
            // "Get_Blu_Btl": got the potion in a bottle.
            mOrder = 1;
            mbGaveWater2 = true;
            break;
        case 2:
            dComIfGs_onEventBit(0x2902);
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

/* 00004914-000049C0       .text set_action__11daNpc_Bj1_cFM11daNpc_Bj1_cFPCvPvPv_iPv */
BOOL daNpc_Bj1_c::set_action(ActionFunc i_action, void* i_arg) {
    if (mCurrActionFunc != i_action) {
        if (mCurrActionFunc) {
            mActionStatus = ACTION_ENDING;
            (this->*mCurrActionFunc)(i_arg);
        }
        mCurrActionFunc = i_action;
        mActionStatus = ACTION_STARTING;
        (this->*mCurrActionFunc)(i_arg);
    }
    return TRUE;
}

/* 000049C0-00004B60       .text setStt__11daNpc_Bj1_cFSc */
void daNpc_Bj1_c::setStt(s8 i_status) {
    s8 prevStatus = mStatus;
    mTimer = 0;
    mStatus = i_status;
    daNpc_Bj1_childHIO_c::hio_prm_c& prm = l_HIO.mChild[mType].mPrm;

    switch (mStatus) {
    case 2:
        // Talk.
        if (mSpecificType == 4) {
            jbo_class* jbo = (jbo_class*)searchByID(mPartnerProcID);
            if (jbo != NULL) {
                mbMakarSaved = jbo->m2BA != 0;
            }
        }
        mAnmAtr = 0xFF;
        mLookMode = 1;
        mPrevStatus = prevStatus;
        m_jnt.setTrn();
        return;
    case 3:
        // Take off with the propeller leaf.
        mLookMode = 0;
        mTargetSpeed = prm.mFlySpeed;
        mSpeedStep = prm.mFlySpeedStep;
        gravity = 0.0f;
        mbFlyEnd = false;
        mFlyState = 6;
        setAnm_prp(1);
        mbFlying = true;
        break;
    case 4:
        mLookMode = 1;
        mbHeadOnlyFollow = true;
        mTargetSpeed = 0.0f;
        break;
    case 5:
        mTimer2 = 90;
        break;
    case 6:
        mTargetSpeed = prm.mWalkSpeed;
        mSpeedStep = prm.mWalkSpeedStep;
        mGoalR = prm.mWalkGoalR;
        mbPathMove = 1;
        break;
    }
    setAnm();
}

/* 00004B60-00004C30       .text wait_1__11daNpc_Bj1_cFv */
BOOL daNpc_Bj1_c::wait_1() {
    if (mOrder == 1 || mOrder >= 3) {
        return TRUE;
    }
    if (mbTalk) {
        if (chk_talk()) {
            setStt(2);
        }
        return TRUE;
    }

    mOrder = 2;
    if (mbAttention) {
        mTimer = 60;
    }
    if (cLib_calcTimer(&mTimer)) {
        mLookMode = 1;
        mbHeadOnlyFollow = false;
    } else {
        mLookMode = 3;
        mTargetYRot = mInitialAngle.y;
        m_jnt.setTrn();
    }
    return TRUE;
}

/* 00004C30-00004D10       .text wait_2__11daNpc_Bj1_cFv */
BOOL daNpc_Bj1_c::wait_2() {
    if (mOrder == 1 || mOrder >= 3) {
        return TRUE;
    }
    if (mbTalk) {
        if (chk_talk()) {
            setStt(2);
        }
        return TRUE;
    }

    mOrder = 2;
    if (mbAttention) {
        mTimer = 60;
        mTimer2 = 90;
    }
    if (cLib_calcTimer(&mTimer)) {
        mLookMode = 1;
        mbHeadOnlyFollow = false;
        return TRUE;
    }
    // Nobody around for a while: fly back up.
    if (cLib_calcTimer(&mTimer2) == 0) {
        setStt(3);
    }
    return TRUE;
}

/* 00004D10-00004E2C       .text wait_3__11daNpc_Bj1_cFv */
BOOL daNpc_Bj1_c::wait_3() {
    daNpc_Bj1_childHIO_c::hio_prm_c& prm = l_HIO.mChild[mType].mPrm;
    cLib_addCalcAngleS(&current.angle.y, mInitialAngle.y, prm.mWalkAngleScale, prm.mWalkAngleMaxStep, 0);

    if (mOrder == 1 || mOrder >= 3) {
        return TRUE;
    }
    if (mbTalk) {
        if (chk_talk()) {
            setStt(2);
        }
        return TRUE;
    }

    mOrder = 2;
    if (mbAttention) {
        mTimer = 60;
    }
    if (cLib_calcTimer(&mTimer) && chk_drct(46.0f)) {
        mLookMode = 1;
        mbHeadOnlyFollow = false;
    } else {
        mLookMode = 3;
        mTargetYRot = mInitialAngle.y;
        m_jnt.setTrn();
    }
    return TRUE;
}

/* 00004E2C-00004F48       .text wait_4__11daNpc_Bj1_cFv */
BOOL daNpc_Bj1_c::wait_4() {
    if (mOrder == 1 || mOrder >= 3) {
        return TRUE;
    }
    if (mbTalk) {
        if (chk_talk()) {
            setStt(2);
        }
        return TRUE;
    }

    if (!dComIfGs_isEventBit(0x2902) && dComIfGs_isGetItem(6, 0)) {
        mOrder = 5;
        return TRUE;
    }

    mOrder = 2;
    if (mbAttention) {
        mTimer = 60;
    }
    if (cLib_calcTimer(&mTimer)) {
        mLookMode = 1;
        mbHeadOnlyFollow = false;
    } else {
        mLookMode = 3;
        mTargetYRot = mInitialAngle.y;
        m_jnt.setTrn();
    }
    return TRUE;
}

/* 00004F48-000050CC       .text flyMov__11daNpc_Bj1_cFv */
BOOL daNpc_Bj1_c::flyMov() {
    mOrder = 0;
    mbFlyEnd = false;
    if (mFlyState == 1) {
        if (cLib_calcTimer(&mFlyTimer)) {
            return TRUE;
        }
        fopAc_ac_c* player = dComIfGp_getPlayer(0);
        cXyz diff = current.pos - player->current.pos;
        cXyz diffXZ(diff.x, 0.0f, diff.z);
        f32 distXZ = diffXZ.abs();
        s16 angle = abs((s16)(cLib_targetAngleY(&current.pos, &player->current.pos) - current.angle.y));
        daNpc_Bj1_childHIO_c::hio_prm_c& prm = l_HIO.mChild[mType].mPrm;
        // Land next to the player.
        if (distXZ < prm.mFlyMovDist && angle < prm.mFlyMovAngle) {
            setStt(4);
        }
    }
    return TRUE;
}

/* 000050CC-0000514C       .text fall01__11daNpc_Bj1_cFv */
BOOL daNpc_Bj1_c::fall01() {
    mOrder = 0;
    mbFlyEnd = false;
    if (mFlyState == 0) {
        setStt(5);
        return TRUE;
    }
    if (mFlyState == 1 && (int)speedF == 0) {
        speedF = 0.0f;
        mFlyState = 2;
    }
    return TRUE;
}

/* 0000514C-00005510       .text talk_1__11daNpc_Bj1_cFv */
BOOL daNpc_Bj1_c::talk_1() {
    BOOL moved = chk_partsNotMove();
    talk(1);
    if (mpCurrMsg != NULL && mpCurrMsg->mStatus == fopMsgStts_MSG_DESTROYED_e) {
        switch (mCurrMsgNo) {
        case 0x140F:
            dComIfGs_onEventBit(0x0604);
            break;
        case 0x1410:
            dComIfGs_onEventBit(0x0904);
            break;
        case 0x1413:
            dComIfGs_onEventBit(0x0C80);
            break;
        case 0x13F3:
            dComIfGs_onEventBit(0x0920);
            break;
        case 0x13F9:
            dComIfGs_onEventBit(0x0C20);
            break;
        case 0x13FE:
            dComIfGs_onEventBit(0x0C08);
            break;
        case 0x13F6:
            dComIfGs_onEventBit(0x0C04);
            break;
        case 0x1404:
            dComIfGs_onEventBit(0x0C02);
            break;
        case 0x1408:
            dComIfGs_onEventBit(0x0D40);
            break;
        case 0x141D:
            dComIfGs_onEventBit(0x0D08);
            break;
        case 0x1426:
            mbHaveEmptyBottle = true;
            break;
        case 0x1429:
            // Hand over 4 Boko Baba Seeds and start the potion making event.
            dComIfGp_setItemBeastNumCount(dBeastIdx_BOKOBABA_SEED_e, -4);
            mOrder = 3;
            break;
        case 0x142B:
            mOrder = 4;
            break;
        case 0x142F:
            mbHaveBottle = true;
            break;
        case 0x1432:
            dComIfGs_onEventBit(0x1C80);
            break;
        case 0x140C:
            dComIfGs_onEventBit(0x0D10);
            break;
        case 0x1409:
            dComIfGs_onEventBit(0x0D20);
            break;
        case 0x13EF:
            dComIfGs_onEventBit(0x0C10);
            break;
        case 0x1493:
        case 0x149D:
            dComIfGs_onEventBit(0x2E10);
            dComIfGs_onEventBit(0x1D40);
            setReg(0x97FF);
            break;
        case 0x1483:
            setReg(0x96FF);
            break;
        case 0x1485:
            setReg(0x99FF);
            break;
        case 0x1489:
            setReg(0x98FF);
            break;
        }
        mItemNo = 0xFF;
        mbTalk = false;
        setStt(mPrevStatus);
        mTimer = 60;
        endEvent();
    }
    return moved;
}

/* 00005510-000055D8       .text walk_1__11daNpc_Bj1_cFv */
BOOL daNpc_Bj1_c::walk_1() {
    mbMoveEnd = false;
    if (mbPathMove == 0) {
        mInitialPos = current.pos;
        mInitialAngle = current.angle;
        mTargetSpeed = 0.0f;
        mSpeedStep = 0.0f;
        speedF = mTargetSpeed;
        setStt(7);
        return TRUE;
    }
    mTargetPos = mPathRun.getPoint(mPathRun.getIdx());
    mbHeadOnlyFollow = true;
    return TRUE;
}

/* 000055D8-00005694       .text wait_action1__11daNpc_Bj1_cFPv */
BOOL daNpc_Bj1_c::wait_action1(void*) {
    switch (mActionStatus) {
    case ACTION_STARTING:
        setStt(1);
        mActionStatus++;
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
        lookBack();
        break;
    case ACTION_ENDING:
        break;
    }
    return TRUE;
}

/* 00005694-0000577C       .text wait_action2__11daNpc_Bj1_cFPv */
BOOL daNpc_Bj1_c::wait_action2(void*) {
    switch (mActionStatus) {
    case ACTION_STARTING:
        setStt(5);
        mActionStatus++;
        break;
    case 1:
    case 2:
    case 3:
        mbAttention = chkAttention();
        switch (mStatus) {
        case 2:
            mbSetEyePos = talk_1();
            break;
        case 3:
            mbSetEyePos = flyMov();
            break;
        case 4:
            mbSetEyePos = fall01();
            break;
        case 5:
            mbSetEyePos = wait_2();
            break;
        }
        lookBack();
        break;
    case ACTION_ENDING:
        break;
    }
    return TRUE;
}

/* 0000577C-00005860       .text wait_action3__11daNpc_Bj1_cFPv */
BOOL daNpc_Bj1_c::wait_action3(void*) {
    switch (mActionStatus) {
    case ACTION_STARTING:
        set_pthPoint(0);
        setStt(6);
        mActionStatus++;
        break;
    case 1:
    case 2:
    case 3:
        mbAttention = chkAttention();
        switch (mStatus) {
        case 6:
            mbSetEyePos = walk_1();
            break;
        case 7:
            mbSetEyePos = wait_3();
            break;
        case 2:
            mbSetEyePos = talk_1();
            break;
        }
        lookBack();
        break;
    case ACTION_ENDING:
        break;
    }
    return TRUE;
}

/* 00005860-00005928       .text wait_action4__11daNpc_Bj1_cFPv */
BOOL daNpc_Bj1_c::wait_action4(void*) {
    switch (mActionStatus) {
    case ACTION_STARTING:
        set_pthPoint(0);
        setStt(8);
        mActionStatus++;
        break;
    case 1:
    case 2:
    case 3:
        mbAttention = chkAttention();
        switch (mStatus) {
        case 8:
            mbSetEyePos = wait_4();
            break;
        case 2:
            mbSetEyePos = talk_1();
            break;
        }
        lookBack();
        break;
    case ACTION_ENDING:
        break;
    }
    return TRUE;
}

/* 00005928-000059C4       .text demo__11daNpc_Bj1_cFv */
bool daNpc_Bj1_c::demo() {
    if (demoActorID == 0) {
        if (mbNoAnmPlay) {
            mbNoAnmPlay = false;
        }
    } else {
        mbNoAnmPlay = true;
        dComIfGp_demo_getActor(demoActorID);
        dDemo_setDemoData(this, 0x6A, mpMorf, "Bj");
    }
    return mbNoAnmPlay;
}

/* 000059C4-00005AC4       .text shadowDraw__11daNpc_Bj1_cFv */
void daNpc_Bj1_c::shadowDraw() {
    cXyz shadowPos(current.pos.x, current.pos.y + 150.0f, current.pos.z);
    mShadowId = dComIfGd_setShadow(mShadowId, 1, mpMorf->getModel(), &shadowPos, 800.0f, 40.0f, current.pos.y,
                                   mObjAcch.GetGroundH(), mObjAcch.m_gnd, &tevStr);
    if (mShadowId != 0) {
        if (mpArmLModel != NULL) {
            dComIfGd_addRealShadow(mShadowId, mpArmLModel);
        }
        if (mpArmRModel != NULL) {
            dComIfGd_addRealShadow(mShadowId, mpArmRModel);
        }
        if (mbFlying) {
            dComIfGd_addRealShadow(mShadowId, mpPrpMorf->getModel());
        }
    }
}

/* 00005AC4-00005E38       .text _draw__11daNpc_Bj1_cFv */
BOOL daNpc_Bj1_c::_draw() {
    J3DModel* model = mpMorf->getModel();
    if (mbHide || mbHide2) {
        return TRUE;
    }

    g_env_light.settingTevStruct(TEV_TYPE_ACTOR, &current.pos, &tevStr);
    g_env_light.setLightTevColorType(model, &tevStr);

    // Some Koroks reuse the body with another material table (different leaf colors).
    switch (mType) {
    case 1:
    case 3:
    case 8:
        mpMorf->entryDL((J3DMaterialTable*)dComIfG_getObjectIDRes("Bj", dRes_ID_BJ_BMT_BJ2_e));
        break;
    case 2:
    case 6:
    case 7:
        mpMorf->entryDL((J3DMaterialTable*)dComIfG_getObjectIDRes("Bj", dRes_ID_BJ_BMT_BJ3_e));
        break;
    default:
        mpMorf->entryDL();
        break;
    }

    if (mpArmLModel != NULL) {
        g_env_light.setLightTevColorType(mpArmLModel, &tevStr);
        mDoExt_modelEntryDL(mpArmLModel);
    }
    if (mpArmRModel != NULL) {
        g_env_light.setLightTevColorType(mpArmRModel, &tevStr);
        mDoExt_modelEntryDL(mpArmRModel);
    }
    g_env_light.setLightTevColorType(mpFaceModel, &tevStr);
    mDoExt_modelEntryDL(mpFaceModel);
    if (mbFlying) {
        g_env_light.setLightTevColorType(mpPrpMorf->getModel(), &tevStr);
        mpPrpMorf->entryDL();
    }

    shadowDraw();
    dSnap_RegistFig(DSNAP_TYPE_UNK9D + mType, this, 1.0f, 1.0f, 1.0f);
    return TRUE;
}

/* 00005E38-00006128       .text _execute__11daNpc_Bj1_cFv */
BOOL daNpc_Bj1_c::_execute() {
    if (!mbInitialPosSet) {
        mInitialPos = current.pos;
        mInitialAngle = current.angle;
        mbInitialPosSet = true;
    }

    daNpc_Bj1_childHIO_c::hio_prm_c& prm = l_HIO.mChild[mType].mPrm;
    m_jnt.setParam(prm.mMaxBackboneX, prm.mMaxBackboneY, prm.mMinBackboneX, prm.mMinBackboneY, prm.mMaxHeadX,
                   prm.mMaxHeadY, prm.mMinHeadX, prm.mMinHeadY, prm.mMaxTurnStep);

    if (mbHide && demoActorID == 0) {
        return TRUE;
    }
    mbNoPosMove = false;
    mbHide = false;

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
            (this->*mCurrActionFunc)(NULL);
        }
        if (!bj_flyMove()) {
            bj_nMove();
        }
        if (!mbNoPosMove) {
            fopAcM_posMoveF(this, mStts.GetCCMoveP());
        }
        if (!mbSetShapeAngle) {
            shape_angle = current.angle;
        }
    }
    eventOrder();

    if (mbFlying) {
        // Spin the propeller and play its sound with a volume following the speed.
        mPrpRotY += mPrpSpeed;
        f32 volume = 0.0f;
        s16 maxSpeed = prm.mPrpMaxSpeed;
        if (maxSpeed != 0) {
            f32 ratio = 100.0f * ((f32)mPrpSpeed / (f32)maxSpeed);
            if (ratio > 100.0f) {
                ratio = 100.0f;
            }
            if (ratio >= 0.0f) {
                volume = ratio;
            }
        }
        mDoAud_seStart(JA_SE_CM_PRAPELLO_ROLLING, &current.pos, (u32)volume, dComIfGp_getReverb(fopAcM_GetRoomNo(this)));
    }

    setMtx(false);
    if (!mbNoAnmPlay) {
        setCollision_SP_();
    }
    return TRUE;
}

/* 00006128-000061A4       .text _delete__11daNpc_Bj1_cFv */
BOOL daNpc_Bj1_c::_delete() {
    dComIfG_resDelete(&mPhs, "Bj");
    if (heap != NULL) {
        if (mpMorf != NULL) {
            mpMorf->stopZelAnime();
        }
        if (mpPrpMorf != NULL) {
            mpPrpMorf->stopZelAnime();
        }
    }
    delPrtcl_drugPot();
    delPrtcl_danceLR();
    return TRUE;
}

/* 000061A4-000061C4       .text CheckCreateHeap__FP10fopAc_ac_c */
static BOOL CheckCreateHeap(fopAc_ac_c* i_this) {
    return ((daNpc_Bj1_c*)i_this)->CreateHeap();
}

/* 000061C4-000062E4       .text _create__11daNpc_Bj1_cFv */
cPhs_State daNpc_Bj1_c::_create() {
    static u32 a_size_tbl[] = {
        0x272E0, 0x272E0, 0x272E0, 0x272E0, 0x272E0, 0x272E0, 0x272E0, 0x272E0, 0x272E0,
    };

    fopAcM_ct(this, daNpc_Bj1_c);

    cPhs_State state = dComIfG_resLoad(&mPhs, "Bj");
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
    fopAcM_setCullSizeBox(this, -50.0f, -20.0f, -50.0f, 50.0f, 160.0f, 50.0f);
    if (!createInit()) {
        return cPhs_ERROR_e;
    }
    return state;
}

/* 00006734-00006A00       .text create_Anm__11daNpc_Bj1_cFv */
J3DModelData* daNpc_Bj1_c::create_Anm() {
    J3DModelData* modelData = (J3DModelData*)dComIfG_getObjectIDRes("Bj", dRes_ID_BJ_BDL_BJ_e);
    JUT_ASSERT(0x10CA, modelData != NULL);

    mpMorf = JKR_NEW mDoExt_McaMorf(modelData, NULL, NULL,
                                (J3DAnmTransform*)dComIfG_getObjectIDRes("Bj", dRes_ID_BJ_BCK_WAIT01_e),
                                J3DFrameCtrl::EMode_LOOP, 1.0f, 0, -1, 1, NULL, 0x80000, 0x15021222);
    if (mpMorf == NULL) {
        return NULL;
    }
    if (mpMorf->getModel() == NULL) {
        mpMorf = NULL;
        return NULL;
    }

    m_hed_jnt_num = modelData->getJointName()->getIndex("head");
    JUT_ASSERT(0x10DE, m_hed_jnt_num >= 0);
    m_bbone_jnt_num = modelData->getJointName()->getIndex("backbone");
    JUT_ASSERT(0x10E1, m_bbone_jnt_num >= 0);
    m_armL2_jnt_num = modelData->getJointName()->getIndex("armL2");
    JUT_ASSERT(0x10E4, m_armL2_jnt_num >= 0);
    m_armR2_jnt_num = modelData->getJointName()->getIndex("armR2");
    JUT_ASSERT(0x10E7, m_armR2_jnt_num >= 0);
    return modelData;
}

/* 00006A00-00006C14       .text create_prp_Anm__11daNpc_Bj1_cFv */
J3DModelData* daNpc_Bj1_c::create_prp_Anm() {
    J3DModelData* modelData = (J3DModelData*)dComIfG_getObjectIDRes("Bj", dRes_ID_BJ_BDL_PP_e);
    JUT_ASSERT(0x10F6, modelData != NULL);

    mpPrpMorf = JKR_NEW mDoExt_McaMorf(modelData, NULL, NULL,
                                   (J3DAnmTransform*)dComIfG_getObjectIDRes("Bj", dRes_ID_BJ_BCK_OPEN_e),
                                   J3DFrameCtrl::EMode_LOOP, 1.0f, 0, -1, 1, NULL, 0x80000, 0x11000022);
    if (mpPrpMorf == NULL) {
        return NULL;
    }
    if (mpPrpMorf->getModel() == NULL) {
        mpPrpMorf = NULL;
        return NULL;
    }

    m_cen_jnt_num = modelData->getJointName()->getIndex("center");
    JUT_ASSERT(0x110A, m_cen_jnt_num >= 0);
    m_stalk_jnt_num = modelData->getJointName()->getIndex("stalk");
    JUT_ASSERT(0x110D, m_stalk_jnt_num >= 0);
    return modelData;
}

/* 00006C14-00006F54       .text create_itm_Mdl__11daNpc_Bj1_cFv */
bool daNpc_Bj1_c::create_itm_Mdl() {
    static int l_arm_L_bmd_tbl[] = {-1, -1, -1, -1, -1, -1, dRes_ID_BJ_BDL_PL_AL_e, -1, -1};
    static int l_arm_R_bmd_tbl[] = {-1, -1, -1, -1, -1, -1, dRes_ID_BJ_BDL_PL_AR_e, -1, -1};
    static int l_bmd_tbl[] = {
        dRes_ID_BJ_BDL_BJ1_FACE_e, dRes_ID_BJ_BDL_BJ2_FACE_e, dRes_ID_BJ_BDL_BJ3_FACE_e,
        dRes_ID_BJ_BDL_BJ4_FACE_e, dRes_ID_BJ_BDL_BJ5_FACE_e, dRes_ID_BJ_BDL_BJ6_FACE_e,
        dRes_ID_BJ_BDL_BJ7_FACE_e, dRes_ID_BJ_BDL_BJ8_FACE_e, dRes_ID_BJ_BDL_BJ9_FACE_e,
    };

    mpArmLModel = NULL;
    mpArmRModel = NULL;
    mpFaceModel = NULL;

    if (l_arm_L_bmd_tbl[mType] >= 0) {
        J3DModelData* a_mdl_dat = (J3DModelData*)dComIfG_getObjectIDRes("Bj", l_arm_L_bmd_tbl[mType]);
        JUT_ASSERT(0x1145, a_mdl_dat != NULL);
        mpArmLModel = mDoExt_J3DModel__create(a_mdl_dat, 0x80000, 0x11000022);
        if (mpArmLModel == NULL) {
            return false;
        }
        if (l_arm_L_bmd_tbl[mType] == dRes_ID_BJ_BDL_PL_AL_e) {
            m_plant_l_jnt_num = a_mdl_dat->getJointName()->getIndex("plant_al");
            JUT_ASSERT(0x114F, m_plant_l_jnt_num >= 0);
        }
    }

    if (l_arm_R_bmd_tbl[mType] >= 0) {
        J3DModelData* a_mdl_dat = (J3DModelData*)dComIfG_getObjectIDRes("Bj", l_arm_R_bmd_tbl[mType]);
        JUT_ASSERT(0x1156, a_mdl_dat != NULL);
        mpArmRModel = mDoExt_J3DModel__create(a_mdl_dat, 0x80000, 0x11000022);
        if (mpArmRModel == NULL) {
            return false;
        }
        if (l_arm_R_bmd_tbl[mType] == dRes_ID_BJ_BDL_PL_AR_e) {
            m_plant_r_jnt_num = a_mdl_dat->getJointName()->getIndex("plant_ar");
            JUT_ASSERT(0x1160, m_plant_r_jnt_num >= 0);
        }
    }

    J3DModelData* a_mdl_dat = (J3DModelData*)dComIfG_getObjectIDRes("Bj", l_bmd_tbl[mType]);
    JUT_ASSERT(0x1166, a_mdl_dat != NULL);
    mpFaceModel = mDoExt_J3DModel__create(a_mdl_dat, 0x80000, 0x11000022);
    return mpFaceModel != NULL;
}

/* 00006F54-00007114       .text CreateHeap__11daNpc_Bj1_cFv */
BOOL daNpc_Bj1_c::CreateHeap() {
    J3DModelData* modelData = create_Anm();
    if (modelData == NULL) {
        return FALSE;
    }
    J3DModelData* prpModelData = create_prp_Anm();
    if (prpModelData == NULL) {
        mpMorf = NULL;
        return FALSE;
    }
    if (!create_itm_Mdl()) {
        mpMorf = NULL;
        mpPrpMorf = NULL;
        return FALSE;
    }

    for (u16 i = 0; i < prpModelData->getJointNum(); i++) {
        if (i == m_cen_jnt_num || i == m_stalk_jnt_num) {
            mpPrpMorf->getModel()->getModelData()->getJointNodePointer(i)->setCallBack(nodeCallBack_Prp);
        }
    }
    mpPrpMorf->getModel()->setUserArea((uintptr_t)this);

    for (u16 i = 0; i < modelData->getJointNum(); i++) {
        if (i == m_hed_jnt_num || i == m_bbone_jnt_num || i == m_armR2_jnt_num) {
            mpMorf->getModel()->getModelData()->getJointNodePointer(i)->setCallBack(nodeCallBack_Bj1);
        }
    }
    mpMorf->getModel()->setUserArea((uintptr_t)this);

    mAcchCir.SetWall(30.0f, 40.0f);
    mObjAcch.Set(&current.pos, &old.pos, this, 1, &mAcchCir, &speed, NULL, NULL);
    return TRUE;
}

/* 00007114-00007134       .text daNpc_Bj1_Create__FP10fopAc_ac_c */
static cPhs_State daNpc_Bj1_Create(fopAc_ac_c* i_this) {
    return ((daNpc_Bj1_c*)i_this)->_create();
}

/* 00007134-00007154       .text daNpc_Bj1_Delete__FP11daNpc_Bj1_c */
static BOOL daNpc_Bj1_Delete(daNpc_Bj1_c* i_this) {
    return ((daNpc_Bj1_c*)i_this)->_delete();
}

/* 00007154-00007174       .text daNpc_Bj1_Execute__FP11daNpc_Bj1_c */
static BOOL daNpc_Bj1_Execute(daNpc_Bj1_c* i_this) {
    return ((daNpc_Bj1_c*)i_this)->_execute();
}

/* 00007174-00007194       .text daNpc_Bj1_Draw__FP11daNpc_Bj1_c */
static BOOL daNpc_Bj1_Draw(daNpc_Bj1_c* i_this) {
    return ((daNpc_Bj1_c*)i_this)->_draw();
}

/* 00007194-0000719C       .text daNpc_Bj1_IsDelete__FP11daNpc_Bj1_c */
static BOOL daNpc_Bj1_IsDelete(daNpc_Bj1_c*) {
    return TRUE;
}

static actor_method_class l_daNpc_Bj1_Method = {
    (process_method_func)daNpc_Bj1_Create,
    (process_method_func)daNpc_Bj1_Delete,
    (process_method_func)daNpc_Bj1_Execute,
    (process_method_func)daNpc_Bj1_IsDelete,
    (process_method_func)daNpc_Bj1_Draw,
};

actor_process_profile_definition g_profile_NPC_BJ1 = {
    /* Layer ID     */ fpcLy_CURRENT_e,
    /* List ID      */ 0x0007,
    /* List Prio    */ fpcPi_CURRENT_e,
    /* Proc Name    */ fpcNm_NPC_BJ1_e,
    /* Proc SubMtd  */ &g_fpcLf_Method.base,
    /* Size         */ sizeof(daNpc_Bj1_c),
    /* Size Other   */ 0,
    /* Parameters   */ 0,
    /* Leaf SubMtd  */ &g_fopAc_Method.base,
    /* Draw Prio    */ fpcDwPi_NPC_BJ1_e,
    /* Actor SubMtd */ &l_daNpc_Bj1_Method,
    /* Status       */ 0x07 | fopAcStts_SHOWMAP_e | fopAcStts_NOCULLEXEC_e | fopAcStts_CULL_e | fopAcStts_UNK40000_e,
    /* Group        */ fopAc_NPC_e,
    /* Cull Type    */ fopAc_CULLBOX_CUSTOM_e,
};

actor_process_profile_definition g_profile_NPC_BJ2 = {
    /* Layer ID     */ fpcLy_CURRENT_e,
    /* List ID      */ 0x0007,
    /* List Prio    */ fpcPi_CURRENT_e,
    /* Proc Name    */ fpcNm_NPC_BJ2_e,
    /* Proc SubMtd  */ &g_fpcLf_Method.base,
    /* Size         */ sizeof(daNpc_Bj1_c),
    /* Size Other   */ 0,
    /* Parameters   */ 0,
    /* Leaf SubMtd  */ &g_fopAc_Method.base,
    /* Draw Prio    */ fpcDwPi_NPC_BJ2_e,
    /* Actor SubMtd */ &l_daNpc_Bj1_Method,
    /* Status       */ 0x07 | fopAcStts_SHOWMAP_e | fopAcStts_NOCULLEXEC_e | fopAcStts_CULL_e | fopAcStts_UNK40000_e,
    /* Group        */ fopAc_NPC_e,
    /* Cull Type    */ fopAc_CULLBOX_CUSTOM_e,
};

actor_process_profile_definition g_profile_NPC_BJ3 = {
    /* Layer ID     */ fpcLy_CURRENT_e,
    /* List ID      */ 0x0007,
    /* List Prio    */ fpcPi_CURRENT_e,
    /* Proc Name    */ fpcNm_NPC_BJ3_e,
    /* Proc SubMtd  */ &g_fpcLf_Method.base,
    /* Size         */ sizeof(daNpc_Bj1_c),
    /* Size Other   */ 0,
    /* Parameters   */ 0,
    /* Leaf SubMtd  */ &g_fopAc_Method.base,
    /* Draw Prio    */ fpcDwPi_NPC_BJ3_e,
    /* Actor SubMtd */ &l_daNpc_Bj1_Method,
    /* Status       */ 0x07 | fopAcStts_SHOWMAP_e | fopAcStts_NOCULLEXEC_e | fopAcStts_CULL_e | fopAcStts_UNK40000_e,
    /* Group        */ fopAc_NPC_e,
    /* Cull Type    */ fopAc_CULLBOX_CUSTOM_e,
};

actor_process_profile_definition g_profile_NPC_BJ4 = {
    /* Layer ID     */ fpcLy_CURRENT_e,
    /* List ID      */ 0x0007,
    /* List Prio    */ fpcPi_CURRENT_e,
    /* Proc Name    */ fpcNm_NPC_BJ4_e,
    /* Proc SubMtd  */ &g_fpcLf_Method.base,
    /* Size         */ sizeof(daNpc_Bj1_c),
    /* Size Other   */ 0,
    /* Parameters   */ 0,
    /* Leaf SubMtd  */ &g_fopAc_Method.base,
    /* Draw Prio    */ fpcDwPi_NPC_BJ4_e,
    /* Actor SubMtd */ &l_daNpc_Bj1_Method,
    /* Status       */ 0x07 | fopAcStts_SHOWMAP_e | fopAcStts_NOCULLEXEC_e | fopAcStts_CULL_e | fopAcStts_UNK40000_e,
    /* Group        */ fopAc_NPC_e,
    /* Cull Type    */ fopAc_CULLBOX_CUSTOM_e,
};

actor_process_profile_definition g_profile_NPC_BJ5 = {
    /* Layer ID     */ fpcLy_CURRENT_e,
    /* List ID      */ 0x0007,
    /* List Prio    */ fpcPi_CURRENT_e,
    /* Proc Name    */ fpcNm_NPC_BJ5_e,
    /* Proc SubMtd  */ &g_fpcLf_Method.base,
    /* Size         */ sizeof(daNpc_Bj1_c),
    /* Size Other   */ 0,
    /* Parameters   */ 0,
    /* Leaf SubMtd  */ &g_fopAc_Method.base,
    /* Draw Prio    */ fpcDwPi_NPC_BJ5_e,
    /* Actor SubMtd */ &l_daNpc_Bj1_Method,
    /* Status       */ 0x07 | fopAcStts_SHOWMAP_e | fopAcStts_NOCULLEXEC_e | fopAcStts_CULL_e | fopAcStts_UNK40000_e,
    /* Group        */ fopAc_NPC_e,
    /* Cull Type    */ fopAc_CULLBOX_CUSTOM_e,
};

actor_process_profile_definition g_profile_NPC_BJ6 = {
    /* Layer ID     */ fpcLy_CURRENT_e,
    /* List ID      */ 0x0007,
    /* List Prio    */ fpcPi_CURRENT_e,
    /* Proc Name    */ fpcNm_NPC_BJ6_e,
    /* Proc SubMtd  */ &g_fpcLf_Method.base,
    /* Size         */ sizeof(daNpc_Bj1_c),
    /* Size Other   */ 0,
    /* Parameters   */ 0,
    /* Leaf SubMtd  */ &g_fopAc_Method.base,
    /* Draw Prio    */ fpcDwPi_NPC_BJ6_e,
    /* Actor SubMtd */ &l_daNpc_Bj1_Method,
    /* Status       */ 0x07 | fopAcStts_SHOWMAP_e | fopAcStts_NOCULLEXEC_e | fopAcStts_CULL_e | fopAcStts_UNK40000_e,
    /* Group        */ fopAc_NPC_e,
    /* Cull Type    */ fopAc_CULLBOX_CUSTOM_e,
};

actor_process_profile_definition g_profile_NPC_BJ7 = {
    /* Layer ID     */ fpcLy_CURRENT_e,
    /* List ID      */ 0x0007,
    /* List Prio    */ fpcPi_CURRENT_e,
    /* Proc Name    */ fpcNm_NPC_BJ7_e,
    /* Proc SubMtd  */ &g_fpcLf_Method.base,
    /* Size         */ sizeof(daNpc_Bj1_c),
    /* Size Other   */ 0,
    /* Parameters   */ 0,
    /* Leaf SubMtd  */ &g_fopAc_Method.base,
    /* Draw Prio    */ fpcDwPi_NPC_BJ7_e,
    /* Actor SubMtd */ &l_daNpc_Bj1_Method,
    /* Status       */ 0x07 | fopAcStts_SHOWMAP_e | fopAcStts_NOCULLEXEC_e | fopAcStts_CULL_e | fopAcStts_UNK40000_e,
    /* Group        */ fopAc_NPC_e,
    /* Cull Type    */ fopAc_CULLBOX_CUSTOM_e,
};

actor_process_profile_definition g_profile_NPC_BJ8 = {
    /* Layer ID     */ fpcLy_CURRENT_e,
    /* List ID      */ 0x0007,
    /* List Prio    */ fpcPi_CURRENT_e,
    /* Proc Name    */ fpcNm_NPC_BJ8_e,
    /* Proc SubMtd  */ &g_fpcLf_Method.base,
    /* Size         */ sizeof(daNpc_Bj1_c),
    /* Size Other   */ 0,
    /* Parameters   */ 0,
    /* Leaf SubMtd  */ &g_fopAc_Method.base,
    /* Draw Prio    */ fpcDwPi_NPC_BJ8_e,
    /* Actor SubMtd */ &l_daNpc_Bj1_Method,
    /* Status       */ 0x07 | fopAcStts_SHOWMAP_e | fopAcStts_NOCULLEXEC_e | fopAcStts_CULL_e | fopAcStts_UNK40000_e,
    /* Group        */ fopAc_NPC_e,
    /* Cull Type    */ fopAc_CULLBOX_CUSTOM_e,
};

actor_process_profile_definition g_profile_NPC_BJ9 = {
    /* Layer ID     */ fpcLy_CURRENT_e,
    /* List ID      */ 0x0007,
    /* List Prio    */ fpcPi_CURRENT_e,
    /* Proc Name    */ fpcNm_NPC_BJ9_e,
    /* Proc SubMtd  */ &g_fpcLf_Method.base,
    /* Size         */ sizeof(daNpc_Bj1_c),
    /* Size Other   */ 0,
    /* Parameters   */ 0,
    /* Leaf SubMtd  */ &g_fopAc_Method.base,
    /* Draw Prio    */ fpcDwPi_NPC_BJ9_e,
    /* Actor SubMtd */ &l_daNpc_Bj1_Method,
    /* Status       */ 0x07 | fopAcStts_SHOWMAP_e | fopAcStts_NOCULLEXEC_e | fopAcStts_CULL_e | fopAcStts_UNK40000_e,
    /* Group        */ fopAc_NPC_e,
    /* Cull Type    */ fopAc_CULLBOX_CUSTOM_e,
};
