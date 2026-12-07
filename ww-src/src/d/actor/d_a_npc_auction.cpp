/**
 * d_a_npc_auction.cpp
 * NPC - Auction bidders (Windfall Island auction house)
 */

#include "d/dolzel_rel.h" // IWYU pragma: keep
#include "d/actor/d_a_npc_auction.h"
#include "d/actor/d_a_auction.h"
#include "d/d_com_inf_game.h"
#include "d/d_com_lib_game.h"
#include "d/d_snap.h"
#include "d/d_kankyo.h"
#include "d/d_item_data.h"
#include "f_op/f_op_actor_mng.h"
#include "m_Do/m_Do_ext.h"
#include "m_Do/m_Do_mtx.h"
#include "m_Do/m_Do_audio.h"
#include "JSystem/JParticle/JPAEmitter.h"
#include "JSystem/JParticle/JPAParticle.h"

// Per model parameters. Same layout as dNpc_HIO_c plus three extra offsets.
class daNpc_Auction2_HIO_c : public dNpc_HIO_c {
public:
    daNpc_Auction2_HIO_c(f32 eyeOfs, s16 maxHeadX, s16 maxBackboneX, s16 maxHeadY, s16 maxBackboneY,
                         s16 minHeadX, s16 minBackboneX, s16 minHeadY, s16 minBackboneY, s16 maxTurnStep,
                         s16 maxHeadTurnVel, f32 attnYOfs, s16 maxAttnAngleY, u8 p22, f32 attnDist,
                         f32 eyeYOfs, f32 emitterYOfs, f32 piconOfsY) {
        m04 = eyeOfs;
        mMaxHeadX = maxHeadX;
        mMaxBackboneX = maxBackboneX;
        mMaxHeadY = maxHeadY;
        mMaxBackboneY = maxBackboneY;
        mMinHeadX = minHeadX;
        mMinBackboneX = minBackboneX;
        mMinHeadY = minHeadY;
        mMinBackboneY = minBackboneY;
        mMaxTurnStep = maxTurnStep;
        mMaxHeadTurnVel = maxHeadTurnVel;
        mAttnYOffset = attnYOfs;
        mMaxAttnAngleY = maxAttnAngleY;
        m22 = p22;
        mMaxAttnDistXZ = attnDist;
        mEyeYOfs = eyeYOfs;
        mEmitterYOfs = emitterYOfs;
        mPiconOfsY = piconOfsY;
    }
    virtual ~daNpc_Auction2_HIO_c() {}

public:
    /* 0x28 */ f32 mEyeYOfs;
    /* 0x2C */ f32 mEmitterYOfs;
    /* 0x30 */ f32 mPiconOfsY;
};  // Size: 0x34

const char daNpcAuction_c::m_arcname[4] = "Auc";

static const int l_bmd_ix_tbl[] = {
    0x31, 0x14, 0x13, 0x13, 0x13, 0x12, 0x12, 0x12, 0x12, 0x30, 0x0A, 0x0A,
};

static const int l_head_bmd_ix_tbl[] = {
    0x32, 0x1C, 0x19, 0x1A, 0x1B, 0x15, 0x16, 0x17, 0x18, 0x3E, -1, -1,
};

static const char l_photo_no[12] = {'d', 'g', 'h', 'i', 'j', 'k', 'k', 'l', 'm', 'n', '_', '_'};

static const int l_bck_ix_tbl[12][10] = {
    {0x42, 0x41, 0x3D, 0x3A, 0x3C, 0x3B, 0x42, 0x42, 0x46, 0x42},
    {0x2C, 0x2B, 0x0F, 0x0C, 0x0E, 0x0D, 0x2C, 0x2C, 0x48, 0x47},
    {0x0B, 0x0A, 0x09, 0x06, 0x08, 0x07, 0x0B, 0x0B, 0x0A, 0x0B},
    {0x0B, 0x0A, 0x09, 0x06, 0x08, 0x07, 0x0B, 0x0B, 0x0A, 0x0B},
    {0x0B, 0x0A, 0x09, 0x06, 0x08, 0x07, 0x0B, 0x0B, 0x0A, 0x0B},
    {0x05, 0x04, 0x03, 0x00, 0x02, 0x01, 0x05, 0x05, 0x04, 0x45},
    {0x05, 0x04, 0x03, 0x00, 0x02, 0x01, 0x05, 0x05, 0x04, 0x45},
    {0x05, 0x04, 0x03, 0x00, 0x02, 0x01, 0x05, 0x05, 0x04, 0x45},
    {0x05, 0x04, 0x03, 0x00, 0x02, 0x01, 0x05, 0x05, 0x04, 0x45},
    {0x2E, 0x49, 0x39, 0x36, 0x38, 0x37, 0x2E, 0x2E, 0x49, 0x2E},
    {0x07, 0x03, 0x04, 0x05, 0x02, 0x06, 0x00, 0x07, 0x07, 0x00},
    {0x08, 0x03, 0x04, 0x05, 0x02, 0x06, 0x00, 0x08, 0x08, 0x00},
};

static const int l_btp_ix_tbl[] = {
    0x34, 0x2A, 0x27, 0x28, 0x29, 0x23, 0x24, 0x25, 0x26, 0x40, 0x0B, 0x0B,
};

static const int l_bmt_ix_tbl[] = {
    -1, 0x22, -1, 0x20, 0x21, -1, 0x1D, 0x1E, 0x1F, 0x3F, -1, -1,
};

static const u32 l_diff_flag_tbl[] = {
    0x11000002, 0x15021222, 0x11000002, 0x15021222, 0x15021222, 0x11000002,
    0x15021222, 0x15021222, 0x15021222, 0x15021222, 0x11020022, 0x11020022,
};

// Range of model numbers (min, max) each auction seat can pick from.
static const int l_kind_max[8][2] = {
    {10, 10}, {0, 1}, {2, 4}, {2, 4}, {5, 8}, {5, 8}, {9, 9}, {11, 11},
};

static const char* l_arcname_tbl[] = {
    "Auc", "Auc", "Auc", "Auc", "Auc", "Auc", "Auc", "Auc", "Auc", "Auc", "Rs2", "Rs2",
};

static sAnmDat l_npc_anm_0[] = {{0x00, 0x08, 0xFF}};
static sAnmDat l_npc_anm_2[] = {{0x01, 0x08, 0xFF}};
static sAnmDat l_npc_anm_3[] = {{0x02, 0x08, 0xFF}};
static sAnmDat l_npc_anm_4[] = {{0x02, 0x08, 0x02}, {0x00, 0x08, 0xFF}};
static sAnmDat l_npc_anm_5[] = {{0x03, 0x08, 0xFF}};
static sAnmDat l_npc_anm_6[] = {{0x05, 0x08, 0x05}, {0x06, 0x08, 0x01}, {0x00, 0x08, 0xFF}};
static sAnmDat l_npc_anm_7[] = {{0x04, 0x08, 0xFF}};
static sAnmDat l_npc_anm_wait[] = {{0x00, 0x08, 0xFF}};
static sAnmDat l_npc_anm_talk[] = {{0x01, 0x08, 0xFF}};
static sAnmDat l_npc_anm_talk2[] = {{0x09, 0x08, 0x01}, {0x01, 0x08, 0xFF}};
static sAnmDat l_npc_anm_kuyasi[] = {{0x04, 0x08, 0xFF}};
static sAnmDat l_npc_anm_happy[] = {{0x08, 0x08, 0xFF}};
static sAnmDat l_npc_anm_dousho[] = {{0x03, 0x08, 0xFF}};

static const u32 l_npc_msg_id[12][3] = {
    {0x1D26, 0x1D27, 0x1D28},
    {0x1D29, 0x1D2A, 0x1D2B},
    {0x1D2C, 0x1D2D, 0x1D2E},
    {0x1D2F, 0x1D30, 0x1D31},
    {0x1D32, 0x1D33, 0x1D34},
    {0x3391, 0x3392, 0x3393},
    {0x3394, 0x3395, 0x3396},
    {0x3397, 0x3398, 0x3399},
    {0x339A, 0x339B, 0x339C},
    {0x1D38, 0x1D39, 0x1D39},
    {0, 0, 0},
    {0, 0, 0},
};

static char* l_npc_staff_id[] = {
    "Auc7", "Auc1", "Auc2", "Auc3", "Auc4", "Auc5", "Auc6", "Auc0",
};

static u32 l_mdl_status[] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x27, 0x27,
};

static daNpc_Auction2_HIO_c l_npc_dat[12] = {
    daNpc_Auction2_HIO_c(0.0f, 4000, 0, 8000, 8000, -3700, 0, -8000, -8000, 1500, 1700, 195.0f, 0x7FFF, 0, 0.0f, 160.0f, 10.0f, 185.0f),
    daNpc_Auction2_HIO_c(0.0f, 4000, 0, 4000, 7000, -4000, 0, -7000, -8000, 1000, 1500, 180.0f, 0x7FFF, 0, 0.0f, 150.0f, 5.0f, 180.0f),
    daNpc_Auction2_HIO_c(0.0f, 4000, 0, 8000, 8000, -7000, 0, -8000, -8000, 1000, 1300, 175.0f, 0x7FFF, 0, 0.0f, 150.0f, 0.0f, 175.0f),
    daNpc_Auction2_HIO_c(0.0f, 4000, 0, 5000, 8000, -3500, 0, -5000, -8000, 1000, 1500, 170.0f, 0x7FFF, 0, 0.0f, 150.0f, 0.0f, 170.0f),
    daNpc_Auction2_HIO_c(0.0f, 4000, 0, 9000, 5000, -5000, 0, -9000, -5000, 2000, 1500, 175.0f, 0x7FFF, 0, 0.0f, 150.0f, 0.0f, 175.0f),
    daNpc_Auction2_HIO_c(0.0f, 2500, 0, 7000, 7000, -1000, 0, -7000, -7000, 700, 1300, 190.0f, 0x7FFF, 0, 0.0f, 150.0f, 15.0f, 190.0f),
    daNpc_Auction2_HIO_c(0.0f, 2500, 0, 7000, 7000, -1000, 0, -7000, -7000, 700, 1300, 165.0f, 0x7FFF, 0, 0.0f, 150.0f, 0.0f, 165.0f),
    daNpc_Auction2_HIO_c(0.0f, 4000, 0, 9000, 6000, -1000, 0, -9000, -6000, 2000, 1500, 175.0f, 0x7FFF, 0, 0.0f, 150.0f, 0.0f, 175.0f),
    daNpc_Auction2_HIO_c(0.0f, 4000, 0, 8000, 5000, -4000, 0, -8000, -5000, 2000, 2500, 180.0f, 0x7FFF, 0, 0.0f, 150.0f, 10.0f, 180.0f),
    daNpc_Auction2_HIO_c(0.0f, 2500, 2000, 6000, 8000, -500, -2000, -6000, -8000, 1000, 1500, 210.0f, 0x7FFF, 0, 0.0f, 180.0f, 0.0f, 210.0f),
    daNpc_Auction2_HIO_c(-20.0f, 512, 5000, 512, 6000, -512, -5000, -512, -6000, 4096, 2048, 165.0f, 0x7FFF, 0, 400.0f, 80.0f, 0.0f, 120.0f),
    daNpc_Auction2_HIO_c(-20.0f, 512, 5000, 512, 6000, -512, -5000, -512, -6000, 4096, 2048, 140.0f, 0x7FFF, 0, 0.0f, 80.0f, 0.0f, 120.0f),
};

/* 000000EC-00000268       .text __ct__14daNpcAuction_cFv */
daNpcAuction_c::daNpcAuction_c() {
    mMsgResult = 0;
    mpEmitter = NULL;
    m704 = 0;
    mAnmFlags = 0;
    mpAnmDat = NULL;
    mAnmIdx = 0;
    mbCanTalk = 1;
    mSeTimer = 0;
}

/* 00000618-00000730       .text daNpc_Auction_nodeCallBack1__FP7J3DNodei */
static BOOL daNpc_Auction_nodeCallBack1(J3DNode* node, int calcTiming) {
    if (calcTiming == J3DNodeCBCalcTiming_In) {
        J3DModel* model = j3dSys.getModel();
        J3DJoint* joint = (J3DJoint*)node;
        daNpcAuction_c* i_this = (daNpcAuction_c*)model->getUserArea();
        s32 jntNo = joint->getJntNo();
        MTXCopy(model->getAnmMtx(jntNo), *calc_mtx);

        if (jntNo == i_this->m_jnt.getHeadJntNum()) {
            mDoMtx_YrotM(*calc_mtx, -i_this->m_jnt.getHead_y());
            mDoMtx_ZrotM(*calc_mtx, -i_this->m_jnt.getHead_x());
        }

        if (jntNo == i_this->m_jnt.getBackboneJntNum()) {
            mDoMtx_XrotM(*calc_mtx, i_this->m_jnt.getBackbone_y());
            mDoMtx_ZrotM(*calc_mtx, i_this->m_jnt.getBackbone_x());
        }

        model->setAnmMtx(jntNo, *calc_mtx);
        MTXCopy(*calc_mtx, J3DSys::mCurrentMtx);
    }
    return TRUE;
}

/* 00000730-00000848       .text daNpc_Auction_nodeCallBack2__FP7J3DNodei */
static BOOL daNpc_Auction_nodeCallBack2(J3DNode* node, int calcTiming) {
    if (calcTiming == J3DNodeCBCalcTiming_In) {
        J3DModel* model = j3dSys.getModel();
        J3DJoint* joint = (J3DJoint*)node;
        daNpcAuction_c* i_this = (daNpcAuction_c*)model->getUserArea();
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

typedef BOOL (*NodeCallBack_t)(J3DNode*, int);
static NodeCallBack_t l_node_call_back_tbl[] = {
    daNpc_Auction_nodeCallBack1,
    daNpc_Auction_nodeCallBack2,
    daNpc_Auction_nodeCallBack2,
    daNpc_Auction_nodeCallBack2,
    daNpc_Auction_nodeCallBack2,
    daNpc_Auction_nodeCallBack2,
    daNpc_Auction_nodeCallBack2,
    daNpc_Auction_nodeCallBack1,
};

/* 00000848-00000868       .text CheckCreateHeap__FP10fopAc_ac_c */
static BOOL CheckCreateHeap(fopAc_ac_c* i_this) {
    return static_cast<daNpcAuction_c*>(i_this)->createHeap();
}

/* 00000868-00000ACC       .text phase_1__FP14daNpcAuction_c */
static cPhs_State phase_1(daNpcAuction_c* i_this) {
    fopAcM_ct(i_this, daNpcAuction_c);

    daAuction_c* pAuction;
    if (!fopAcM_SearchByName(fpcNm_AUCTION_e, (fopAc_ac_c**)&pAuction)) {
        return cPhs_INIT_e;
    }
    if (pAuction == NULL) {
        return cPhs_INIT_e;
    }

    u8 npcNo = pAuction->m80C[i_this->getPrmNpcNo()];
    i_this->setNpcNo(npcNo);

    // Register this bidder with the auction manager (each seat only once).
    fpc_ProcID id = fopAcM_GetID(i_this);
    if (pAuction->m738[npcNo] != fpcM_ERROR_PROCESS_ID_e) {
        return cPhs_INIT_e;
    }
    pAuction->m738[npcNo] = id;

    int kindMin = l_kind_max[npcNo][0];
    int kindMax = l_kind_max[npcNo][1];
    u8 mdlNo;
    if (npcNo == 2 || npcNo == 3) {
        if (pAuction->m81C == 0xFF) {
            mdlNo = kindMin + i_this->getRand(kindMax - kindMin + 1);
            pAuction->m81C = mdlNo;
        } else {
            mdlNo = kindMin + i_this->getRand(kindMax - kindMin + 1);
            if (mdlNo == pAuction->m81C) {
                if (mdlNo == (u8)kindMax) {
                    mdlNo--;
                } else {
                    mdlNo++;
                }
            }
        }
    } else if (npcNo == 4 || npcNo == 5) {
        if (pAuction->m81D == 0xFF) {
            mdlNo = kindMin + i_this->getRand(kindMax - kindMin + 1);
            pAuction->m81D = mdlNo;
        } else {
            mdlNo = kindMin + i_this->getRand(kindMax - kindMin + 1);
            if (mdlNo == pAuction->m81D) {
                if (mdlNo == (u8)kindMax) {
                    mdlNo--;
                } else {
                    mdlNo++;
                }
            }
        }
    } else {
        mdlNo = kindMin + i_this->getRand(kindMax - kindMin + 1);
    }

    i_this->setMdlNo(mdlNo);
    pAuction->setAucMdlNo(npcNo, mdlNo);
    i_this->setBtpNo(l_btp_ix_tbl[mdlNo]);
    i_this->setBmtNo(l_bmt_ix_tbl[mdlNo]);
    return cPhs_NEXT_e;
}

/* 00000ACC-00000B4C       .text phase_2__FP14daNpcAuction_c */
static cPhs_State phase_2(daNpcAuction_c* i_this) {
    cPhs_State phase_state = dComIfG_resLoad(i_this->getPhaseP(), l_arcname_tbl[i_this->getMdlNo()]);
    if (phase_state == cPhs_COMPLEATE_e) {
        if (fopAcM_entrySolidHeap(i_this, CheckCreateHeap, 0x10000)) {
            return i_this->createInit();
        } else {
            i_this->mpMorf = NULL;
            return cPhs_ERROR_e;
        }
    }
    return phase_state;
}

cPhs_State daNpcAuction_c::_create() {
    static cPhs__Handler l_method[] = {
        (cPhs__Handler)phase_1,
        (cPhs__Handler)phase_2,
        NULL,
    };
    return dComLbG_PhaseHandler(&mCreatePhs, l_method, this);
}

/* 00000B4C-00000E74       .text createHeap__14daNpcAuction_cFv */
BOOL daNpcAuction_c::createHeap() {
    J3DModelData* modelData = (J3DModelData*)dComIfG_getObjectIDRes(l_arcname_tbl[mMdlNo], l_bmd_ix_tbl[mMdlNo]);
    mpMorf = JKR_NEW mDoExt_McaMorf(
        modelData,
        NULL, NULL,
        (J3DAnmTransform*)dComIfG_getObjectIDRes(l_arcname_tbl[mMdlNo], l_bck_ix_tbl[mMdlNo][mAnmIdx]),
        J3DFrameCtrl::EMode_LOOP, 1.0f, 0, -1, 1, NULL,
        0x80000, l_diff_flag_tbl[mMdlNo]
    );

    if (mpMorf == NULL || mpMorf->getModel() == NULL) {
        return FALSE;
    }

    if (l_head_bmd_ix_tbl[mMdlNo] >= 0) {
        J3DModelData* headData = (J3DModelData*)dComIfG_getObjectIDRes(l_arcname_tbl[mMdlNo], l_head_bmd_ix_tbl[mMdlNo]);
        mpHeadModel = mDoExt_J3DModel__create(headData, 0x80000, 0x15020022);
        if (mpHeadModel == NULL) {
            return FALSE;
        }
    }

    m_jnt.setHeadJntNum(modelData->getJointName()->getIndex("head"));
    JUT_ASSERT(0x45C, m_jnt.getHeadJntNum() >= 0);
    m_jnt.setBackboneJntNum(modelData->getJointName()->getIndex("backbone"));
    JUT_ASSERT(0x460, m_jnt.getBackboneJntNum() >= 0);

    if (!initTexPatternAnm(false)) {
        return FALSE;
    }

    for (u16 i = 0; i < modelData->getJointNum(); i++) {
        if (i == m_jnt.getHeadJntNum() || i == m_jnt.getBackboneJntNum()) {
            modelData->getJointNodePointer(i)->setCallBack(l_node_call_back_tbl[mNpcNo]);
        }
    }

    mpMorf->getModel()->setUserArea((uintptr_t)this);
    mAcchCir.SetWall(30.0f, 30.0f);
    mObjAcch.Set(fopAcM_GetPosition_p(this), fopAcM_GetOldPosition_p(this), this, 1, &mAcchCir,
                 fopAcM_GetSpeed_p(this), fopAcM_GetAngle_p(this), fopAcM_GetShapeAngle_p(this));
    return TRUE;
}

/* 00000E74-00000E94       .text daNpcAuction_XyCheckCB__FPvi */
static s16 daNpcAuction_XyCheckCB(void* i_this, int i_itemBtn) {
    return ((daNpcAuction_c*)i_this)->XyCheckCB(i_itemBtn);
}

/* 00000E94-00000EB4       .text daNpcAuction_XyEventCB__FPvi */
static s16 daNpcAuction_XyEventCB(void* i_this, int i_itemBtn) {
    return ((daNpcAuction_c*)i_this)->XyEventCB(i_itemBtn);
}

/* 00000EB4-00001038       .text createInit__14daNpcAuction_cFv */
cPhs_State daNpcAuction_c::createInit() {
    gravity = -9.0f;
    mEventCut.setActorInfo2(l_npc_staff_id[mNpcNo], this);
    mTurnSpeed = 0;
    mTalkState = 0;
    mbAttention = 0;
    fopAcM_SetMtx(this, mpMorf->getModel()->getBaseTRMtx());
    wait_action_init();

    if (mNpcNo == 0) {
        attention_info.distances[fopAc_Attn_TYPE_TALK_e] = 0xAD;
        attention_info.distances[fopAc_Attn_TYPE_SPEAK_e] = 0xAD;
    } else {
        attention_info.distances[fopAc_Attn_TYPE_TALK_e] = 0xA9;
        attention_info.distances[fopAc_Attn_TYPE_SPEAK_e] = 0xA9;
    }
    attention_info.flags = fopAc_Attn_LOCKON_TALK_e | fopAc_Attn_ACTION_SPEAK_e;

    mXyEventIdx = dComIfGp_evmng_getEventIdx("AUCTION_TALK_XY", 0xFF);
    eventInfo.setEventName("AUCTION_TALK");
    eventInfo.setXyCheckCB(daNpcAuction_XyCheckCB);
    eventInfo.setXyEventCB(daNpcAuction_XyEventCB);

    mAttnDist = l_npc_dat[mMdlNo].mMaxAttnDistXZ;
    setMtx();
    mpMorf->getModel()->calc();

    mStts.Init(0xFF, 0xFF, this);
    mCyl.Set(dNpc_cyl_src);
    mCyl.SetStts(&mStts);
    setCollision(60.0f, 150.0f);
    return cPhs_COMPLEATE_e;
}

/* 00001038-0000105C       .text wait_action_init__14daNpcAuction_cFv */
void daNpcAuction_c::wait_action_init() {
    setAction(&daNpcAuction_c::wait_action);
}

/* 0000105C-00001194       .text wait_action__14daNpcAuction_cFv */
void daNpcAuction_c::wait_action() {
    if (mbAttention) {
        mOrderType = 1;
    } else {
        mOrderType = 0;
    }

    if (mTalkState == 1) {
        if (talk(1) == fopMsgStts_BOX_CLOSED_e) {
            mTalkState = 0;
            setAnm2(7, 2, 8.0f);
            if (mMsgResult == 0) {
                dComIfGp_event_reset();
            } else if (mNpcNo == 0) {
                daAuction_c* pAuction = (daAuction_c*)fopAcM_SearchByName(fpcNm_AUCTION_e);
                if (pAuction != NULL) {
                    if (mMsgResult == 1) {
                        pAuction->m821 = 1;
                    } else if (mMsgResult == 2) {
                        pAuction->m821 = 2;
                        pAuction->mCurrAuctionItemIndex = mXyItemType;
                    }
                }
            }
        }
        setAnmFromMsgTag();
    }

    if (mAnmIdx == 0) {
        setAnm2(7, 2, 8.0f);
    }
}

/* 00001194-000011EC       .text checkOrder__14daNpcAuction_cFv */
void daNpcAuction_c::checkOrder() {
    if (eventInfo.checkCommandDemoAccrpt()) {
        mOrderType = 0;
    } else if (eventInfo.checkCommandTalk()) {
        if ((mOrderType == 2 || mOrderType == 1) && mTalkState == 0 && mMsgResult == 0) {
            mTalkState = 1;
        }
    }
}

/* 000011EC-00001270       .text eventOrder__14daNpcAuction_cFv */
void daNpcAuction_c::eventOrder() {
    if (mOrderType == 2 || mOrderType == 1) {
        eventInfo.onCondition(dEvtCnd_CANTALK_e);
        if (dComIfGs_isEventBit(dSv_event_flag_c::UNK_1404)) {
            eventInfo.onCondition(dEvtCnd_CANTALKITEM_e);
        }
        if (mOrderType == 2) {
            fopAcM_orderSpeakEvent(this);
        }
    }
}

/* 00001270-000013FC       .text eventMove__14daNpcAuction_cFv */
void daNpcAuction_c::eventMove() {
    if (dComIfGp_evmng_endCheck("AUCTION_GET_ITEM") || dComIfGp_evmng_endCheck("AUCTION_NO_ITEM") ||
        dComIfGp_evmng_endCheck("AUCTION_END2"))
    {
        mAttnDist = 200.0f;
    } else if (dComIfGp_evmng_endCheck("AUCTION_TALK_XY")) {
        if (mMsgResult == 0) {
            dComIfGp_event_reset();
        } else if (mNpcNo == 0) {
            daAuction_c* pAuction = (daAuction_c*)fopAcM_SearchByName(fpcNm_AUCTION_e);
            if (pAuction != NULL) {
                if (mMsgResult == 1) {
                    pAuction->m821 = 1;
                } else if (mMsgResult == 2) {
                    pAuction->m821 = 2;
                    pAuction->mCurrAuctionItemIndex = mXyItemType;
                }
            }
        }
        mbCanTalk = 1;
        mTalkState = 0;
    } else {
        bool attnFlag = mEventCut.getAttnFlag();
        if (mEventCut.cutProc()) {
            if (!mEventCut.getAttnFlag()) {
                mEventCut.setAttnFlag(attnFlag);
            }
        } else {
            privateCut();
            if (mNpcNo == 7) {
                setAnmFromMsgTag();
            }
        }
    }
}

/* 000013FC-00001548       .text privateCut__14daNpcAuction_cFv */
void daNpcAuction_c::privateCut() {
    static char* cut_name_tbl[] = {
        "MAIN",
        "MES_SET",
    };
    enum {
        ACT_MAIN,
        ACT_MES_SET,
    };

    int staffIdx = dComIfGp_evmng_getMyStaffId(l_npc_staff_id[mNpcNo]);
    if (staffIdx == -1) {
        return;
    }

    mActIdx = dComIfGp_evmng_getMyActIdx(staffIdx, cut_name_tbl, ARRAY_SIZE(cut_name_tbl), TRUE, 0);
    if (mActIdx == -1) {
        dComIfGp_evmng_cutEnd(staffIdx);
        return;
    }

    if (dComIfGp_evmng_getIsAddvance(staffIdx)) {
        switch (mActIdx) {
        case ACT_MAIN:
            eventMainInit();
            break;
        case ACT_MES_SET:
            eventMesSetInit(staffIdx);
            break;
        }
    }

    BOOL evtRes;
    switch (mActIdx) {
    case ACT_MAIN:
        evtRes = eventMain();
        break;
    case ACT_MES_SET:
        evtRes = eventMesSet();
        break;
    default:
        evtRes = TRUE;
        break;
    }

    if (evtRes) {
        dComIfGp_evmng_cutEnd(staffIdx);
    }
}

/* 00001548-00001554       .text eventMainInit__14daNpcAuction_cFv */
void daNpcAuction_c::eventMainInit() {
    mbEventMain = 1;
}

/* 00001554-00001888       .text eventMain__14daNpcAuction_cFv */
BOOL daNpcAuction_c::eventMain() {
    daAuction_c* pAuction = (daAuction_c*)fopAcM_SearchByName(fpcNm_AUCTION_e);
    u8 aucFlags = pAuction->m834;

    if (aucFlags & 4) {
        if (!(mAnmFlags & 8)) {
            setAnm2(3, 2, 8.0f);
            mAnmFlags |= 8;
        }
    } else if (mNpcNo == pAuction->m829) {
        if (aucFlags & 1) {
            if (!(mAnmFlags & 4)) {
                setAnm2(2, 2, 8.0f);
                mAnmFlags |= 4;
            }
        } else if (aucFlags & 8) {
            if (!(mAnmFlags & 0x10)) {
                setAnm2(4, 2, 8.0f);
                mAnmFlags |= 0x10;
            }
        } else if (aucFlags & 0x20) {
            if (!(mAnmFlags & 0x40)) {
                setAnm2(6, 2, 8.0f);
                mAnmFlags |= 0x40;
            }
        } else if (aucFlags & 0x10) {
            if (!(mAnmFlags & 0x20)) {
                setAnm2(5, 2, 8.0f);
                mAnmFlags |= 0x20;
            }
            mbEventMain = 0;
        } else {
            mAnmFlags = 0;
            if (mAnmIdx != 0) {
                setAnm2(0, 2, 8.0f);
            }
        }
    } else {
        mAnmFlags = 0;
        if (mAnmIdx != 0) {
            setAnm2(0, 2, 8.0f);
        }
    }

    if (pAuction->m834 & 4) {
        if (mpEmitter == NULL) {
            mpEmitter = dComIfGp_particle_set(0x819D, &current.pos, NULL, NULL, 0xFF, NULL,
                                              fopAcM_GetRoomNo(this), &tevStr.mColorK0, &tevStr.mColorK0);
            if (mpEmitter != NULL) {
                mpEmitter->becomeImmortalEmitter();
            }
        }

        if (mpEmitter != NULL) {
            MTXCopy(mpMorf->getModel()->getAnmMtx(m_jnt.getHeadJntNum()), *calc_mtx);
            mDoMtx_ZrotM(*calc_mtx, -0x4000);
            mDoMtx_stack_c::transS(0.0f, l_npc_dat[mMdlNo].mEmitterYOfs, 0.0f);
            mDoMtx_concat(*calc_mtx, mDoMtx_stack_c::get(), *calc_mtx);
            mpEmitter->setGlobalRTMatrix(*calc_mtx);
        }
    } else {
        clrEmitter();
    }

    return FALSE;
}

/* 00001888-000018FC       .text eventMesSetInit__14daNpcAuction_cFi */
void daNpcAuction_c::eventMesSetInit(int i_staffIdx) {
    int* pMsgNo = dComIfGp_evmng_getMyIntegerP(i_staffIdx, "MsgNo");
    if (pMsgNo != NULL) {
        mCurrMsgNo = *pMsgNo;
    } else {
        mCurrMsgNo = getMsg();
    }
}

/* 000018FC-00001930       .text eventMesSet__14daNpcAuction_cFv */
bool daNpcAuction_c::eventMesSet() {
    return talk(0) == fopMsgStts_BOX_CLOSED_e;
}

/* 00001930-00001938       .text XyCheckCB__14daNpcAuction_cFi */
s16 daNpcAuction_c::XyCheckCB(int) {
    return 0;
}

/* 00001938-000019F8       .text XyEventCB__14daNpcAuction_cFi */
s16 daNpcAuction_c::XyEventCB(int i_itemBtn) {
    s16 eventIdx = dComIfGp_evmng_getEventIdx("DEFAULT_TALK_XY", 0xFF);
    u8 itemNo = dComIfGp_getSelectItem(i_itemBtn);

    if (itemNo == dItemNo_POSTMAN_STATUE_e) {
        if (!dComIfGs_isEventBit(dSv_event_flag_c::UNK_1008)) {
            eventIdx = mXyEventIdx;
            mbCanTalk = 0;
        }
    } else if (itemNo == dItemNo_SHOP_GURU_STATUE_e) {
        if (!dComIfGs_isEventBit(dSv_event_flag_c::UNK_1004)) {
            eventIdx = mXyEventIdx;
            mbCanTalk = 0;
        }
    }
    return eventIdx;
}

/* 000019F8-00001CD4       .text next_msgStatus__14daNpcAuction_cFPUl */
u16 daNpcAuction_c::next_msgStatus(u32* pMsgNo) {
    daAuction_c* pAuction = (daAuction_c*)fopAcM_SearchByName(fpcNm_AUCTION_e);
    u16 status = fopMsgStts_MSG_CONTINUES_e;

    switch (*pMsgNo) {
    case 0x27DA:
        *pMsgNo = 0x27DC;
        break;
    case 0x27DB:
        *pMsgNo = 0x27DF;
        break;
    case 0x27DC:
        *pMsgNo = 0x27DD;
        break;
    case 0x27DD:
        *pMsgNo = 0x27DE;
        break;
    case 0x27DE:
        *pMsgNo = 0x27DF;
        break;
    case 0x27DF:
        if (mpCurrMsg->mSelectNum == 0) {
            *pMsgNo = 0x27E1;
            dComIfGs_onEventBit(dSv_event_flag_c::UNK_1408);
        } else {
            *pMsgNo = 0x27E0;
        }
        break;
    case 0x27E1:
        *pMsgNo = 0x27E2;
        break;
    case 0x27E2:
        if (mpCurrMsg->mSelectNum == 0) {
            *pMsgNo = 0x27E3;
        } else {
            *pMsgNo = 0x27E4;
        }
        break;
    case 0x27E3:
        *pMsgNo = 0x27E9;
        break;
    case 0x27E4:
        *pMsgNo = 0x27E5;
        break;
    case 0x27E5:
        *pMsgNo = 0x27E6;
        break;
    case 0x27E6:
        *pMsgNo = 0x27E7;
        break;
    case 0x27E7:
        if (mpCurrMsg->mSelectNum == 0) {
            *pMsgNo = 0x27E9;
        } else {
            *pMsgNo = 0x27E8;
        }
        break;
    case 0x27E8:
        *pMsgNo = 0x27E5;
        break;
    case 0x27E9:
        mMsgResult = 1;
        status = fopMsgStts_MSG_ENDS_e;
        break;
    case 0x27EB:
        status = fopMsgStts_MSG_ENDS_e;
        break;
    case 0x27EC:
        if (mpCurrMsg->mSelectNum == 0) {
            *pMsgNo = 0x27EE;
            dComIfGs_setReserveItemEmpty();
        } else {
            *pMsgNo = 0x27ED;
        }
        break;
    case 0x27EE:
        *pMsgNo = 0x27EF;
        break;
    case 0x27EF:
        mMsgResult = 2;
        status = fopMsgStts_MSG_ENDS_e;
        break;
    case 0x1D35:
        *pMsgNo = 0x1D36;
        break;
    case 0x1D36:
        *pMsgNo = 0x1D37;
        break;
    case 0x1D37:
        if (pAuction->m827 == 0) {
            *pMsgNo = 0x1D38;
        } else {
            *pMsgNo = 0x1D39;
        }
        break;
    default:
        status = fopMsgStts_MSG_ENDS_e;
        break;
    }

    return status;
}

/* 00001CD4-00001F04       .text getMsg__14daNpcAuction_cFv */
u32 daNpcAuction_c::getMsg() {
    if (mNpcNo == 0) {
        if (dComIfGp_event_chkTalkXY()) {
            u8 itemNo = dComIfGp_event_getPreItemNo();
            if (itemNo == dItemNo_POSTMAN_STATUE_e) {
                if (!dComIfGs_isEventBit(dSv_event_flag_c::UNK_1008)) {
                    mXyItemType = 0;
                    return 0x27EB;
                }
                return 0x27F7;
            } else if (itemNo == dItemNo_SHOP_GURU_STATUE_e) {
                if (!dComIfGs_isEventBit(dSv_event_flag_c::UNK_1004)) {
                    mXyItemType = 1;
                    return 0x27EB;
                }
                return 0x27F7;
            }
            return 0x27EA;
        }

        if (dComIfGs_isEventBit(dSv_event_flag_c::ENDLESS_NIGHT) && !dComIfGs_checkGetItem(dItemNo_PEARL_NAYRU_e)) {
            return 0x27F8;
        }

        if (dComIfGs_isEventBit(dSv_event_flag_c::UNK_1002)) {
            if (dComIfGs_isEventBit(dSv_event_flag_c::UNK_0F01) && dComIfGs_isEventBit(dSv_event_flag_c::UNK_1080) &&
                dComIfGs_isEventBit(dSv_event_flag_c::UNK_1040) && dComIfGs_isEventBit(dSv_event_flag_c::UNK_1020))
            {
                return 0x27F0;
            }
            return 0x27DB;
        }

        dComIfGs_onEventBit(dSv_event_flag_c::UNK_1002);
        return 0x27DA;
    }

    if (mNpcNo == 6) {
        return 0x1D35;
    }

    daAuction_c* pAuction = (daAuction_c*)fopAcM_SearchByName(fpcNm_AUCTION_e);
    u8 winner = pAuction->m824;
    if (winner == 0) {
        return l_npc_msg_id[mMdlNo][0];
    } else if (winner == mNpcNo) {
        return l_npc_msg_id[mMdlNo][1];
    } else {
        return l_npc_msg_id[mMdlNo][2];
    }
}

/* 00001F04-00002070       .text setAnmFromMsgTag__14daNpcAuction_cFv */
void daNpcAuction_c::setAnmFromMsgTag() {
    u8 attr = dComIfGp_getMesgAnimeAttrInfo();

    if (mNpcNo == 0 || mNpcNo == 7) {
        switch (attr) {
        case 0:
        case 1:
            setAnmTbl(l_npc_anm_0);
            break;
        case 2:
            setAnmTbl(l_npc_anm_2);
            break;
        case 3:
            setAnmTbl(l_npc_anm_3);
            break;
        case 4:
            setAnmTbl(l_npc_anm_4);
            break;
        case 5:
            setAnmTbl(l_npc_anm_5);
            break;
        case 6:
            setAnmTbl(l_npc_anm_6);
            mSeId = 0x8DD;
            mSeTimer = 100;
            break;
        case 7:
            setAnmTbl(l_npc_anm_7);
            break;
        }
    } else {
        switch (attr) {
        case 0:
            setAnmTbl(l_npc_anm_0);
            break;
        case 1:
            setAnmTbl(l_npc_anm_talk);
            break;
        case 2:
            setAnmTbl(l_npc_anm_kuyasi);
            break;
        case 3:
        case 5:
            setAnmTbl(l_npc_anm_happy);
            break;
        case 4:
        case 6:
        case 7:
            setAnmTbl(l_npc_anm_talk2);
            break;
        }
    }

    dComIfGp_setMesgAnimeAttrInfo(0xFF);
}

/* 00002070-00002090       .text getPrmNpcNo__14daNpcAuction_cFv */
u8 daNpcAuction_c::getPrmNpcNo() {
    s8 no = argument;
    if (no < 0 || no >= 8) {
        return 0;
    }
    return no;
}

/* 00002090-00002118       .text setMtx__14daNpcAuction_cFv */
void daNpcAuction_c::setMtx() {
    mpMorf->getModel()->setBaseScale(scale);
    mDoMtx_stack_c::transS(current.pos);
    mDoMtx_stack_c::YrotM(current.angle.y);
    mpMorf->getModel()->setBaseTRMtx(mDoMtx_stack_c::get());
}

/* 00002118-00002488       .text lookBack__14daNpcAuction_cFv */
void daNpcAuction_c::lookBack() {
    daNpc_Auction2_HIO_c& dat = l_npc_dat[mMdlNo];
    f32 eyeOfs = dat.m04;
    s16 target = dat.mMaxHeadTurnVel;
    s16 desiredYRot = current.angle.y;
    cXyz* dstPos = NULL;
    bool headOnly = true;
    cXyz lookPos;

    if (mbEventMain) {
        fopAc_ac_c* pAuction = fopAcM_SearchByName(fpcNm_AUCTION_e);
        if (pAuction != NULL && eyePos != pAuction->eyePos) {
            lookPos = pAuction->eyePos;
            dstPos = &lookPos;
        }
    } else if (mEventCut.getAttnFlag()) {
        m_jnt.setTrn();
        lookPos = mEventCut.getAttnPos();
        dstPos = &lookPos;
        headOnly = false;
        if (!mbAttention) {
            mbAttention = 1;
        }
    } else {
        fopAc_ac_c* player = dComIfGp_getLinkPlayer();
        f32 attnDist = mAttnDist;
        s16 attnAngle = dat.mMaxAttnAngleY;
        int headAngle = 0x4000;
        f32 distXZ;
        s16 angY;
        dNpc_calc_DisXZ_AngY(current.pos, player->current.pos, &distXZ, &angY);
        if (mbAttention) {
            attnDist += 40.0f;
            headAngle = 0x471C;
            attnAngle += 0x71C;
        }
        angY -= current.angle.y;

        if (attnDist > distXZ && headAngle > abs(angY)) {
            lookPos = dNpc_playerEyePos(eyeOfs);
            dstPos = &lookPos;
            headOnly = true;
            if (!mbAttention) {
                mbAttention = 1;
            }
        } else if (attnDist > distXZ && attnAngle > abs(angY)) {
            if (mTalkState) {
                lookPos = dNpc_playerEyePos(eyeOfs);
                dstPos = &lookPos;
                headOnly = false;
                m_jnt.setTrn();
            }
            if (!mbAttention) {
                mbAttention = 1;
            }
        } else {
            mbAttention = 0;
            if (mNpcNo == 0) {
                desiredYRot = home.angle.y;
                headOnly = false;
                m_jnt.setTrn();
            }
        }
    }

    if (mTalkState) {
        headOnly = false;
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

    cXyz srcPos = eyePos;
    m_jnt.lookAtTarget(&current.angle.y, dstPos, srcPos, desiredYRot, mTurnSpeed, headOnly);
    shape_angle = current.angle;
}

/* 00002488-000025AC       .text initTexPatternAnm__14daNpcAuction_cFb */
BOOL daNpcAuction_c::initTexPatternAnm(bool i_modify) {
    J3DModelData* modelData;
    if (mpHeadModel != NULL) {
        modelData = mpHeadModel->getModelData();
    } else {
        modelData = mpMorf->getModel()->getModelData();
    }

    m_head_tex_pattern = (J3DAnmTexPattern*)dComIfG_getObjectIDRes(l_arcname_tbl[mMdlNo], mBtpNo);
    JUT_ASSERT(0x89B, m_head_tex_pattern != NULL);

    if (!mBtpAnm.init(modelData, m_head_tex_pattern, TRUE, J3DFrameCtrl::EMode_LOOP, 1.0f, 0, -1, i_modify, FALSE)) {
        return FALSE;
    }

    mBtpFrame = 0;
    mBlinkTimer = 0;
    return TRUE;
}

/* 000025AC-00002624       .text playTexPatternAnm__14daNpcAuction_cFv */
void daNpcAuction_c::playTexPatternAnm() {
    if (cLib_calcTimer(&mBlinkTimer) == 0) {
        if (mBtpFrame >= m_head_tex_pattern->getFrameMax()) {
            mBtpFrame -= m_head_tex_pattern->getFrameMax();
            mBlinkTimer = getRand(60) + 60;
        } else {
            mBtpFrame++;
        }
    }
}

/* 00002624-000026CC       .text playAnm__14daNpcAuction_cFv */
void daNpcAuction_c::playAnm() {
    if (mpMorf->play(NULL, 0, 0)) {
        if (mpAnmDat != NULL && mAnmLoopNum > 0) {
            mAnmLoopNum--;
            if (mAnmLoopNum == 0) {
                mpAnmDat++;
                setAnmTbl(mpAnmDat);
            } else {
                setAnm(mpAnmDat->mAnmIdx, 0, 0.0f);
            }
        }
    }
}

/* 000026CC-0000278C       .text setAnm__14daNpcAuction_cFUcif */
void daNpcAuction_c::setAnm(u8 i_anmIdx, int i_loopMode, f32 i_morf) {
    J3DAnmTransform* pAnmRes = (J3DAnmTransform*)dComIfG_getObjectIDRes(l_arcname_tbl[mMdlNo], l_bck_ix_tbl[mMdlNo][i_anmIdx]);
    mpMorf->setAnm(pAnmRes, i_loopMode, i_morf, 1.0f, 0.0f, -1.0f, NULL);
    mAnmIdx = i_anmIdx;
}

/* 0000278C-000027DC       .text setAnm2__14daNpcAuction_cFUcif */
void daNpcAuction_c::setAnm2(u8 i_anmIdx, int i_loopMode, f32 i_morf) {
    if (mAnmIdx != i_anmIdx || i_loopMode == 0) {
        setAnm(i_anmIdx, i_loopMode, i_morf);
        mpAnmDat = NULL;
    }
}

/* 000027DC-00002874       .text setAnmTbl__14daNpcAuction_cFP7sAnmDat */
void daNpcAuction_c::setAnmTbl(sAnmDat* i_anmDat) {
    if (i_anmDat->mAnmIdx == 0xFF) {
        mpAnmDat = NULL;
        return;
    }

    mpAnmDat = i_anmDat;
    mAnmLoopNum = mpAnmDat->mLoopNum;

    int loopMode = J3DFrameCtrl::EMode_LOOP;
    if (mAnmLoopNum > 0) {
        loopMode = J3DFrameCtrl::EMode_NONE;
    }

    if (mAnmIdx != mpAnmDat->mAnmIdx || loopMode == J3DFrameCtrl::EMode_NONE) {
        setAnm(mpAnmDat->mAnmIdx, loopMode, mpAnmDat->mMorf);
    }
}

/* 00002874-00002928       .text isExecute__14daNpcAuction_cFv */
BOOL daNpcAuction_c::isExecute() {
    fopAcM_OffStatus(this, l_mdl_status[mMdlNo]);

    daAuction_c* pAuction = (daAuction_c*)fopAcM_SearchByName(fpcNm_AUCTION_e);
    if (pAuction == NULL) {
        return FALSE;
    }

    if (!(pAuction->m820 & (1 << mNpcNo))) {
        return FALSE;
    }

    fopAcM_OnStatus(this, l_mdl_status[mMdlNo]);
    return TRUE;
}

/* 00002928-0000298C       .text getRand__14daNpcAuction_cFi */
int daNpcAuction_c::getRand(int max) {
    int rnd = (int)cM_rndF(max);
    if (rnd == max) {
        rnd = 0;
    }
    return rnd;
}

/* 0000298C-000029DC       .text clrEmitter__14daNpcAuction_cFv */
void daNpcAuction_c::clrEmitter() {
    if (mpEmitter == NULL) {
        return;
    }

    mpEmitter->becomeInvalidEmitter();
    JSUList<JPABaseParticle>* list = mpEmitter->getParticleList();
    for (JSULink<JPABaseParticle>* link = list->getFirst(); link != NULL; link = link->getNext()) {
        link->getObject()->setDeleteParticleFlag();
    }
    mpEmitter = NULL;
}

bool daNpcAuction_c::_delete() {
    dComIfG_resDelete(&mPhs, l_arcname_tbl[mMdlNo]);
    if (heap != NULL && mpMorf != NULL) {
        mpMorf->stopZelAnime();
    }
    return true;
}

bool daNpcAuction_c::_execute() {
    if (!isExecute()) {
        return false;
    }

    daNpc_Auction2_HIO_c& dat = l_npc_dat[mMdlNo];
    m_jnt.setParam(dat.mMaxBackboneX, dat.mMaxBackboneY, dat.mMinBackboneX, dat.mMinBackboneY,
                   dat.mMaxHeadX, dat.mMaxHeadY, dat.mMinHeadX, dat.mMinHeadY, dat.mMaxTurnStep);

    checkOrder();
    if (!dComIfGp_event_runCheck() || (eventInfo.checkCommandTalk() && mbCanTalk)) {
        mbEventMain = 0;
        (this->*mAction)();
    } else {
        eventMove();
    }

    eventOrder();
    playTexPatternAnm();
    playAnm();
    mObjAcch.CrrPos(*dComIfG_Bgsp());
    setCollision(60.0f, 150.0f);

    attention_info.position.set(current.pos.x, current.pos.y + l_npc_dat[mMdlNo].mAttnYOffset, current.pos.z);
    eyePos.set(current.pos.x, current.pos.y + l_npc_dat[mMdlNo].mEyeYOfs, current.pos.z);
    lookBack();
    setMtx();

    if (mSeTimer != 0) {
        mSeTimer--;
        if (mSeTimer == 0) {
            mDoAud_seStart(mSeId);
        }
    }

    mPiconOfsY = l_npc_dat[mMdlNo].mPiconOfsY;
    return false;
}

bool daNpcAuction_c::_draw() {
    if (!isExecute()) {
        return true;
    }

    J3DModel* model = mpMorf->getModel();
    J3DModelData* modelData = model->getModelData();

    if (mpHeadModel != NULL) {
        J3DModelData* headData = mpHeadModel->getModelData();
        g_env_light.settingTevStruct(TEV_TYPE_ACTOR, &current.pos, &tevStr);
        g_env_light.setLightTevColorType(mpMorf->getModel(), &tevStr);
        g_env_light.setLightTevColorType(mpHeadModel, &tevStr);
        mBtpAnm.entry(headData, mBtpFrame);

        if (mBmtNo >= 0) {
            mpMorf->updateDL((J3DMaterialTable*)dComIfG_getObjectIDRes(l_arcname_tbl[mMdlNo], mBmtNo));
        } else {
            mpMorf->updateDL();
        }

        MTXCopy(model->getAnmMtx(m_jnt.getHeadJntNum()), mpHeadModel->getBaseTRMtx());
        mDoExt_modelUpdateDL(mpHeadModel);
        mBtpAnm.remove(headData);
    } else {
        g_env_light.settingTevStruct(TEV_TYPE_ACTOR, &current.pos, &tevStr);
        g_env_light.setLightTevColorType(mpMorf->getModel(), &tevStr);
        mBtpAnm.entry(modelData, mBtpFrame);
        mpMorf->updateDL();
        mBtpAnm.remove(modelData);
    }

    cXyz shadowPos(current.pos.x, current.pos.y + 150.0f, current.pos.z);
    mShadowId = dComIfGd_setShadow(mShadowId, 1, mpMorf->getModel(), &shadowPos, 800.0f, 20.0f,
                                   current.pos.y, mObjAcch.GetGroundH(), mObjAcch.m_gnd, &tevStr);
    if (mShadowId != 0 && mpHeadModel != NULL) {
        dComIfGd_addRealShadow(mShadowId, mpHeadModel);
    }

    dSnap_RegistFig(l_photo_no[mMdlNo], this, 1.0f, 1.0f, 1.0f);
    return true;
}

/* 000029DC-00002A0C       .text daNpc_AuctionCreate__FPv */
static cPhs_State daNpc_AuctionCreate(void* i_this) {
    return ((daNpcAuction_c*)i_this)->_create();
}

/* 00002A0C-00002A70       .text daNpc_AuctionDelete__FPv */
static BOOL daNpc_AuctionDelete(void* i_this) {
    return ((daNpcAuction_c*)i_this)->_delete();
}

/* 00002A70-00002C70       .text daNpc_AuctionExecute__FPv */
static BOOL daNpc_AuctionExecute(void* i_this) {
    return ((daNpcAuction_c*)i_this)->_execute();
}

/* 00002C70-00002EB8       .text daNpc_AuctionDraw__FPv */
static BOOL daNpc_AuctionDraw(void* i_this) {
    return ((daNpcAuction_c*)i_this)->_draw();
}

/* 00002EB8-00002EC0       .text daNpc_AuctionIsDelete__FPv */
static BOOL daNpc_AuctionIsDelete(void*) {
    return TRUE;
}

static actor_method_class daNpc_AuctionMethodTable = {
    (process_method_func)daNpc_AuctionCreate,
    (process_method_func)daNpc_AuctionDelete,
    (process_method_func)daNpc_AuctionExecute,
    (process_method_func)daNpc_AuctionIsDelete,
    (process_method_func)daNpc_AuctionDraw,
};

actor_process_profile_definition g_profile_NPC_AUCTION = {
    /* Layer ID     */ fpcLy_CURRENT_e,
    /* List ID      */ 0x0007,
    /* List Prio    */ fpcPi_CURRENT_e,
    /* Proc Name    */ fpcNm_NPC_AUCTION_e,
    /* Proc SubMtd  */ &g_fpcLf_Method.base,
    /* Size         */ sizeof(daNpcAuction_c),
    /* Size Other   */ 0,
    /* Parameters   */ 0,
    /* Leaf SubMtd  */ &g_fopAc_Method.base,
    /* Draw Prio    */ fpcDwPi_NPC_AUCTION_e,
    /* Actor SubMtd */ &daNpc_AuctionMethodTable,
    /* Status       */ fopAcStts_NOCULLEXEC_e | fopAcStts_CULL_e | fopAcStts_UNK40000_e,
    /* Group        */ fopAc_ACTOR_e,
    /* Cull Type    */ fopAc_CULLBOX_0_e,
};
