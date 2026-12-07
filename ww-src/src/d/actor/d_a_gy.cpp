/**
 * d_a_gy.cpp
 * Enemy - Gyorg
 */

#include "d/dolzel_rel.h" // IWYU pragma: keep
#include "d/actor/d_a_gy.h"
#include "d/actor/d_a_gy_ctrl.h"
#include "d/actor/d_a_sea.h"
#include "d/actor/d_a_ship.h"
#include "d/d_a_obj.h"
#include "d/d_bg_s_func.h"
#include "d/d_cc_d.h"
#include "d/d_com_inf_game.h"
#include "d/d_item_data.h"
#include "d/d_jnt_hit.h"
#include "d/d_lib.h"
#include "d/d_material.h"
#include "d/d_s_play.h"
#include "d/d_snap.h"
#include "f_op/f_op_actor_mng.h"
#include "m_Do/m_Do_hostIO.h"
#include "m_Do/m_Do_mtx.h"

class daGy_HIO_c : public mDoHIO_entry_c {
public:
    daGy_HIO_c();
    virtual ~daGy_HIO_c() {}

public:
    /* 0x004 */ f32 m004;
    /* 0x008 */ f32 m008;
    /* 0x00C */ s16 m00C;
    /* 0x010 */ f32 m010;
    /* 0x014 */ f32 m014;
    /* 0x018 */ f32 m018;
    /* 0x01C */ f32 m01C;
    /* 0x020 */ f32 m020;
    /* 0x024 */ f32 m024;
    /* 0x028 */ f32 m028;
    /* 0x02C */ f32 m02C;
    /* 0x030 */ f32 m030;
    /* 0x034 */ f32 m034;
    /* 0x038 */ f32 m038;
    /* 0x03C */ f32 m03C;
    /* 0x040 */ f32 m040;
    /* 0x044 */ f32 m044;
    /* 0x048 */ f32 m048;
    /* 0x04C */ f32 m04C;
    /* 0x050 */ f32 m050;
    /* 0x054 */ f32 m054;
    /* 0x058 */ f32 m058;
    /* 0x05C */ f32 m05C;
    /* 0x060 */ f32 m060;
    /* 0x064 */ f32 m064;
    /* 0x068 */ f32 m068;
    /* 0x06C */ f32 m06C;
    /* 0x070 */ f32 m070;
    /* 0x074 */ f32 m074;
    /* 0x078 */ f32 m078;
    /* 0x07C */ f32 m07C;
    /* 0x080 */ f32 m080;
    /* 0x084 */ f32 m084;
    /* 0x088 */ f32 m088;
    /* 0x08C */ f32 m08C;
    /* 0x090 */ f32 m090;
    /* 0x094 */ u8 m094; // Debug draw
    /* 0x095 */ u8 m095; // Force mode m09A
    /* 0x096 */ u8 m096; // Don't draw
    /* 0x097 */ u8 m097; // Stop and float on the water
    /* 0x098 */ u8 m098;
    /* 0x099 */ u8 m099;
    /* 0x09A */ s16 m09A;
    /* 0x09C */ f32 m09C;
    /* 0x0A0 */ f32 m0A0;
    /* 0x0A4 */ f32 m0A4;
    /* 0x0A8 */ f32 m0A8;
    /* 0x0AC */ f32 m0AC;
    /* 0x0B0 */ f32 m0B0;
    /* 0x0B4 */ f32 m0B4;
    /* 0x0B8 */ f32 m0B8;
    /* 0x0BC */ f32 m0BC;
    /* 0x0C0 */ f32 m0C0;
    /* 0x0C4 */ f32 m0C4;
    /* 0x0C8 */ f32 m0C8;
    /* 0x0CC */ f32 m0CC;
    /* 0x0D0 */ f32 m0D0;
    /* 0x0D4 */ f32 m0D4;
    /* 0x0D8 */ f32 m0D8;
    /* 0x0DC */ f32 m0DC;
    /* 0x0E0 */ f32 m0E0;
    /* 0x0E4 */ f32 m0E4;
    /* 0x0E8 */ f32 m0E8;
    /* 0x0EC */ f32 m0EC;
    /* 0x0F0 */ f32 m0F0;
    /* 0x0F4 */ f32 m0F4;
    /* 0x0F8 */ f32 m0F8;
    /* 0x0FC */ f32 m0FC;
    /* 0x100 */ f32 m100;
    /* 0x104 */ f32 m104;
    /* 0x108 */ f32 m108;
    /* 0x10C */ s16 m10C;
    /* 0x10E */ s16 m10E;
    /* 0x110 */ s16 m110;
    /* 0x112 */ s16 m112;
    /* 0x114 */ s16 m114;
    /* 0x116 */ s16 m116;
    /* 0x118 */ s16 m118;
    /* 0x11A */ u8 m11A[0x12C - 0x11A];
    /* 0x12C */ f32 m12C;
    /* 0x130 */ s16 m130;
    /* 0x132 */ s16 m132;
    /* 0x134 */ f32 m134;
    /* 0x138 */ f32 m138;
    /* 0x13C */ f32 m13C;
    /* 0x140 */ s16 m140;
    /* 0x142 */ s16 m142;
    /* 0x144 */ f32 m144;
    /* 0x148 */ f32 m148;
    /* 0x14C */ f32 m14C;
    /* 0x150 */ f32 m150;
    /* 0x154 */ f32 m154;
    /* 0x158 */ f32 m158;
    /* 0x15C */ f32 m15C;
    /* 0x160 */ f32 m160;
    /* 0x164 */ s16 m164;
    /* 0x168 */ f32 m168;
    /* 0x16C */ f32 m16C;
    /* 0x170 */ f32 m170;
    /* 0x174 */ f32 m174;
    /* 0x178 */ f32 m178;
    /* 0x17C */ f32 m17C;
    /* 0x180 */ s16 m180;
    /* 0x184 */ f32 m184;
    /* 0x188 */ f32 m188;
    /* 0x18C */ f32 m18C;
    /* 0x190 */ f32 m190;
    /* 0x194 */ f32 m194;
    /* 0x198 */ s16 m198;
}; // Size: 0x19C


static dCcD_SrcSph l_sph_head_src = {
    // dCcD_SrcGObjInf
    {
        /* Flags             */ 0,
        /* SrcObjAt  Type    */ AT_TYPE_UNK800,
        /* SrcObjAt  Atp     */ 0,
        /* SrcObjAt  SPrm    */ cCcD_AtSPrm_GrpAll_e,
        /* SrcObjTg  Type    */ AT_TYPE_ALL & ~AT_TYPE_WATER & ~AT_TYPE_UNK20000 & ~AT_TYPE_WIND & ~AT_TYPE_UNK400000 & ~AT_TYPE_LIGHT,
        /* SrcObjTg  SPrm    */ cCcD_TgSPrm_Set_e | cCcD_TgSPrm_IsOther_e,
        /* SrcObjCo  SPrm    */ cCcD_CoSPrm_Set_e | cCcD_CoSPrm_IsOther_e | cCcD_CoSPrm_VsGrpAll_e,
        /* SrcGObjAt Se      */ 0,
        /* SrcGObjAt HitMark */ dCcG_AtHitMark_None_e,
        /* SrcGObjAt Spl     */ dCcG_At_Spl_UNK0,
        /* SrcGObjAt Mtrl    */ 0,
        /* SrcGObjAt SPrm    */ 0,
        /* SrcGObjTg Se      */ dCcG_SE_UNK23,
        /* SrcGObjTg HitMark */ 0,
        /* SrcGObjTg Spl     */ dCcG_Tg_Spl_UNK0,
        /* SrcGObjTg Mtrl    */ 0,
        /* SrcGObjTg SPrm    */ dCcG_TgSPrm_NoConHit_e,
        /* SrcGObjCo SPrm    */ 0,
    },
    // cM3dGSphS
    {{
        /* Center */ {0.0f, 0.0f, 0.0f},
        /* Radius */ 180.0f,
    }},
};


static dCcD_SrcSph l_sph_src = {
    // dCcD_SrcGObjInf
    {
        /* Flags             */ 0,
        /* SrcObjAt  Type    */ 0,
        /* SrcObjAt  Atp     */ 0,
        /* SrcObjAt  SPrm    */ cCcD_AtSPrm_GrpAll_e,
        /* SrcObjTg  Type    */ AT_TYPE_ALL & ~AT_TYPE_WATER & ~AT_TYPE_UNK20000 & ~AT_TYPE_WIND & ~AT_TYPE_UNK400000 & ~AT_TYPE_LIGHT,
        /* SrcObjTg  SPrm    */ cCcD_TgSPrm_Set_e | cCcD_TgSPrm_IsOther_e,
        /* SrcObjCo  SPrm    */ cCcD_CoSPrm_Set_e | cCcD_CoSPrm_IsOther_e | cCcD_CoSPrm_VsGrpAll_e,
        /* SrcGObjAt Se      */ 0,
        /* SrcGObjAt HitMark */ dCcG_AtHitMark_None_e,
        /* SrcGObjAt Spl     */ dCcG_At_Spl_UNK0,
        /* SrcGObjAt Mtrl    */ 0,
        /* SrcGObjAt SPrm    */ 0,
        /* SrcGObjTg Se      */ dCcG_SE_UNK23,
        /* SrcGObjTg HitMark */ 0,
        /* SrcGObjTg Spl     */ dCcG_Tg_Spl_UNK0,
        /* SrcGObjTg Mtrl    */ 0,
        /* SrcGObjTg SPrm    */ dCcG_TgSPrm_NoConHit_e,
        /* SrcGObjCo SPrm    */ 0,
    },
    // cM3dGSphS
    {{
        /* Center */ {0.0f, 0.0f, 0.0f},
        /* Radius */ 180.0f,
    }},
};


static dCcD_SrcCps l_cps_src = {
    // dCcD_SrcGObjInf
    {
        /* Flags             */ 0,
        /* SrcObjAt  Type    */ 0,
        /* SrcObjAt  Atp     */ 0,
        /* SrcObjAt  SPrm    */ cCcD_AtSPrm_GrpAll_e,
        /* SrcObjTg  Type    */ AT_TYPE_ALL & ~AT_TYPE_WATER & ~AT_TYPE_UNK20000 & ~AT_TYPE_WIND & ~AT_TYPE_UNK400000 & ~AT_TYPE_LIGHT,
        /* SrcObjTg  SPrm    */ cCcD_TgSPrm_Set_e | cCcD_TgSPrm_IsOther_e,
        /* SrcObjCo  SPrm    */ cCcD_CoSPrm_Set_e | cCcD_CoSPrm_IsOther_e | cCcD_CoSPrm_VsGrpAll_e,
        /* SrcGObjAt Se      */ 0,
        /* SrcGObjAt HitMark */ dCcG_AtHitMark_None_e,
        /* SrcGObjAt Spl     */ dCcG_At_Spl_UNK0,
        /* SrcGObjAt Mtrl    */ 0,
        /* SrcGObjAt SPrm    */ 0,
        /* SrcGObjTg Se      */ dCcG_SE_UNK23,
        /* SrcGObjTg HitMark */ 0,
        /* SrcGObjTg Spl     */ dCcG_Tg_Spl_UNK0,
        /* SrcGObjTg Mtrl    */ 0,
        /* SrcGObjTg SPrm    */ dCcG_TgSPrm_NoConHit_e,
        /* SrcGObjCo SPrm    */ 0,
    },
    // cM3dGCpsS
    {{
        /* Start  */ {0.0f, 0.0f, 0.0f},
        /* End    */ {0.0f, 0.0f, 0.0f},
        /* Radius */ 60.0f,
    }},
};


static daGy_HIO_c l_HIO;

const u32 daGy_c::m_heapsize = 0x3FA0;
const char daGy_c::m_arc_name[] = "Gy";

/* 000000EC-000003CC       .text __ct__10daGy_HIO_cFv */
daGy_HIO_c::daGy_HIO_c() {
    m00C = 200;
    m004 = 1.0f;
    m008 = 0.9f;
    m010 = 200.0f;
    m014 = 300.0f;
    m018 = 2.0f;
    m01C = 2.0f;
    m024 = 15.0f;
    m020 = 0.0f;
    m028 = -80.0f;
    m02C = -50.0f;
    m030 = -150.0f;
    m034 = -40.0f;
    m038 = -100.0f;
    m03C = -350.0f;
    m048 = 10.0f;
    m04C = 20.0f;
    m050 = 30.0f;
    m054 = 40.0f;
    m058 = 15.0f;
    m05C = 5.0f;
    m060 = 40.0f;
    m064 = 20.0f;
    m068 = 55.0f;
    m06C = 10.0f;
    m070 = 20.0f;
    m198 = 1;
    m040 = 60.0f;
    m044 = 2500.0f;
    m074 = 70.0f;
    m078 = 70.0f;
    m07C = 80.0f;
    m080 = 70.0f;
    m084 = 70.0f;
    m088 = 110.0f;
    m08C = 100.0f;
    m090 = 1.0f;
    m09C = 5000.0f;
    m0A4 = 180.0f;
    m0A8 = -400.0f;
    m094 = 0;
    m095 = 0;
    m096 = 0;
    m097 = 0;
    m098 = 0;
    m099 = 0;
    m0A0 = -500.0f;
    m0AC = -80.0f;
    m0B4 = -25.0f;
    m0B0 = 20.0f;
    m0B8 = 0.0f;
    m0BC = 0.0f;
    m0C0 = 0.0f;
    m0C4 = 8.0f;
    m178 = 0.5f;
    m0C8 = 30.0f;
    m0D4 = 80.0f;
    m0D8 = 0.0f;
    m0DC = 0.0f;
    m0E0 = 0.0f;
    m0E4 = 0.0f;
    m0E8 = 0.0f;
    m0EC = 0.0f;
    m0F0 = 0.0f;
    m0F4 = 120.0f;
    m0F8 = 0.0f;
    m0FC = 0.0f;
    m100 = 300.0f;
    m0CC = 2.0f;
    m0D0 = 20.0f;
    m104 = -40.0f;
    m108 = 25.0f;
    m10C = 120;
    m10E = 60;
    m110 = 120;
    m112 = 180;
    m114 = 360;
    m116 = 90;
    m118 = 240;
    m188 = 0.2f;
    m12C = 10.0f;
    m144 = 400.0f;
    m148 = 350.0f;
    m150 = 60.0f;
    m154 = 60.0f;
    m158 = 40.0f;
    for (int i = 2; i < 11; i++) {
        m11A[i] = 0;
    }
    m130 = 100;
    m132 = 300;
    m134 = 45.0f;
    m138 = 45.0f;
    m13C = 30.0f;
    m15C = 45.0f;
    m160 = 10.0f;
    m140 = 0x1500;
    m142 = 0x800;
    m164 = 90;
    m168 = -1000.0f;
    m16C = -100.0f;
    m170 = 50.0f;
    m174 = 0.1f;
    m17C = 0.1f;
    m184 = 4000.0f;
    m180 = 0x2000;
    m18C = 3000.0f;
    m190 = 200.0f;
    m194 = 3000.0f;
}

/* 00000450-0000049C       .text nodeControl_CB__FP7J3DNodei */
static BOOL nodeControl_CB(J3DNode* node, int calcTiming) {
    if (calcTiming == J3DNodeCBCalcTiming_In) {
        J3DModel* model = j3dSys.getModel();
        daGy_c* i_this = (daGy_c*)model->getUserArea();
        if (i_this != NULL) {
            i_this->_nodeControl(node, model);
        }
    }
    return TRUE;
}

/* 0000049C-00000888       .text _nodeControl__6daGy_cFP7J3DNodeP8J3DModel */
void daGy_c::_nodeControl(J3DNode* node, J3DModel* model) {
    J3DJoint* joint = (J3DJoint*)node;
    u16 jntNo = joint->getJntNo();

    if (jntNo == 2) {
        mDoMtx_stack_c::copy(model->getAnmMtx(jntNo));
        cXyz offset(0.0f, 0.0f, 0.0f);
        offset.set(l_HIO.m0D4, l_HIO.m0D8, l_HIO.m0DC);
        mDoMtx_stack_c::multVec(&offset, &mD08);
    }

    Mtx mtx;
    cMtx_copy(model->getAnmMtx(jntNo), mtx);
    cXyz trans(mtx[0][3], mtx[1][3], mtx[2][3]);
    mtx[2][3] = 0.0f;
    mtx[1][3] = 0.0f;
    mtx[0][3] = 0.0f;
    mDoMtx_stack_c::transS(trans.x, trans.y, trans.z);

    if (jntNo == 2) {
        fopAc_ac_c* player = dComIfGp_getPlayer(0);
        cXyz diff = current.pos - player->current.pos;
        f32 distXZ = diff.absXZ();
        s16 angleDiff = cLib_distanceAngleS(shape_angle.y, fopAcM_searchActorAngleY(this, player));
        if (angleDiff < l_HIO.m180 && distXZ < l_HIO.m184 &&
            mD15 != 8 && mD15 != 9 && mD15 != 6 && mD15 != 0xB && mD15 != 3)
        {
            mCEC = player->current.pos;
            if (m2B0 == 2) {
                mCEC.y = daSea_calcWave(mCEC.x, mCEC.z) + l_HIO.m0A8;
            }
            if (m2B0 == 3 && m928 == 1) {
                mCEC.y += l_HIO.m0A4;
            }
            cXyz toTarget = mCEC - mD08;
            cXyz from = mD08 - mD08;
            Quaternion quat;
            daObj::quat_rotVec(&quat, from, toTarget);
            C_QUATSlerp(&mCF8, &quat, &mCF8, l_HIO.m188);
        } else {
            C_QUATSlerp(&mCF8, &ZeroQuat, &mCF8, l_HIO.m188);
        }
        mDoMtx_stack_c::quatM(&mCF8);
    }

    cMtx_concat(mDoMtx_stack_c::get(), mtx, mDoMtx_stack_c::get());

    if (jntNo == 2) {
        cXyz offset(0.0f, 0.0f, 0.0f);
        offset.set(l_HIO.m0D4, l_HIO.m0D8, l_HIO.m0DC);
        mDoMtx_stack_c::multVec(&offset, &mD08);
    }
    if (jntNo == 5) {
        cXyz offset(100.0f, -100.0f, 0.0f);
        mDoMtx_stack_c::multVec(&offset, &m89C);
    }

    cMtx_copy(mDoMtx_stack_c::get(), J3DSys::mCurrentMtx);
    model->setAnmMtx(jntNo, mDoMtx_stack_c::get());
}

/* 00000888-000008A8       .text createHeap_CB__FP10fopAc_ac_c */
static BOOL createHeap_CB(fopAc_ac_c* i_this) {
    return ((daGy_c*)i_this)->_createHeap();
}

/* 000008A8-00000AAC       .text _createHeap__6daGy_cFv */
BOOL daGy_c::_createHeap() {
    J3DModelData* modelData = (J3DModelData*)dComIfG_getObjectRes(m_arc_name, 0xF);
    JUT_ASSERT(0x377, modelData != NULL);

    mpMorf = JKR_NEW mDoExt_McaMorf(
        modelData,
        NULL, NULL,
        (J3DAnmTransform*)dComIfG_getObjectRes(m_arc_name, 0xB),
        J3DFrameCtrl::EMode_LOOP, 1.0f, 0, -1, 1,
        NULL,
        0x00000000,
        0x11020203
    );
    if (mpMorf == NULL || mpMorf->getModel() == NULL) {
        return FALSE;
    }
    mpMorf->getModel()->setUserArea((uintptr_t)this);

    if (!mInvisModel.create(mpMorf->getModel())) {
        return FALSE;
    }

    for (u16 i = 0; i < modelData->getJointNum(); i++) {
        switch (i) {
        case 2:
        case 5:
        case 6:
        case 7:
        case 9:
        case 10:
            mpMorf->getModel()->getModelData()->getJointNodePointer(i)->setCallBack(nodeControl_CB);
            break;
        }
    }

    static Vec atama_cyl_offset[] = {
        {0.0f, 0.0f, 0.0f},
        {150.0f, 0.0f, 0.0f},
    };
    static Vec ago_cyl_offset[] = {
        {0.0f, 0.0f, 0.0f},
        {90.0f, 0.0f, 0.0f},
    };
    static Vec body1_cyl_offset[] = {
        {-40.0f, -20.0f, 0.0f},
        {40.0f, -20.0f, 0.0f},
    };
    static Vec body2_cyl_offset[] = {
        {-40.0f, -10.0f, 0.0f},
        {40.0f, -10.0f, 0.0f},
    };
    static Vec sebire1_cyl_offset[] = {
        {-40.0f, 60.0f, 0.0f},
        {150.0f, -100.0f, 0.0f},
    };
    static __jnt_hit_data_c search_data[] = {
        {
            /* mShapeType  */ JntHitType_CYL_e,
            /* mJointIndex */ 2,
            /* mRadius     */ 30.0f,
            /* mpOffsets   */ atama_cyl_offset,
        },
        {
            /* mShapeType  */ JntHitType_CYL_e,
            /* mJointIndex */ 3,
            /* mRadius     */ 30.0f,
            /* mpOffsets   */ ago_cyl_offset,
        },
        {
            /* mShapeType  */ JntHitType_CYL_e,
            /* mJointIndex */ 4,
            /* mRadius     */ 60.0f,
            /* mpOffsets   */ body1_cyl_offset,
        },
        {
            /* mShapeType  */ JntHitType_CYL_e,
            /* mJointIndex */ 5,
            /* mRadius     */ 20.0f,
            /* mpOffsets   */ sebire1_cyl_offset,
        },
        {
            /* mShapeType  */ JntHitType_CYL_e,
            /* mJointIndex */ 6,
            /* mRadius     */ 60.0f,
            /* mpOffsets   */ body1_cyl_offset,
        },
        {
            /* mShapeType  */ JntHitType_CYL_e,
            /* mJointIndex */ 7,
            /* mRadius     */ 50.0f,
            /* mpOffsets   */ body1_cyl_offset,
        },
        {
            /* mShapeType  */ JntHitType_CYL_e,
            /* mJointIndex */ 9,
            /* mRadius     */ 30.0f,
            /* mpOffsets   */ body1_cyl_offset,
        },
        {
            /* mShapeType  */ JntHitType_CYL_e,
            /* mJointIndex */ 10,
            /* mRadius     */ 30.0f,
            /* mpOffsets   */ body2_cyl_offset,
        },
    };
    mpJntHit = JntHit_create(mpMorf->getModel(), search_data, ARRAY_SIZE(search_data));
    if (mpJntHit != NULL) {
        jntHit = mpJntHit;
    } else {
        return FALSE;
    }

    return TRUE;
}

/* 00000AAC-00000C30       .text setMtx__6daGy_cFv */
void daGy_c::setMtx() {
    J3DModel* model = mpMorf->getModel();
    model->setBaseScale(scale);
    mDoMtx_stack_c::transS(current.pos.x, current.pos.y, current.pos.z);
    mDoMtx_stack_c::ZXYrotM(shape_angle.x, shape_angle.y, shape_angle.z);

    cXyz lineEnd(0.0f, 0.0f, 500.0f); // (the original uses the constant 500.0f, not l_HIO.m0C8)
    mDoMtx_stack_c::multVec(&lineEnd, &mE84);

    if (l_HIO.m094) {
        mDoMtx_stack_c::transM(l_HIO.m0B8, l_HIO.m0BC, l_HIO.m0C0);
    }
    mDoMtx_stack_c::transM(0.0f, m4E4, 0.0f);
    model->setBaseTRMtx(mDoMtx_stack_c::get());

    cXyz waveOffset;
    // (the original compares with 10.0f + l_HIO.m0AC, not -350.0f + l_HIO.m0AC)
    if (m4E4 <= 10.0f + l_HIO.m0AC) {
        waveOffset.set(l_HIO.m0EC, l_HIO.m0F0, l_HIO.m0F4);
    } else if (m4E4 > 10.0f + l_HIO.m0AC) {
        waveOffset.set(l_HIO.m0F8, l_HIO.m0FC, l_HIO.m100);
    }
    mDoMtx_stack_c::transM(waveOffset.x, waveOffset.y, waveOffset.z);
    mDoMtx_stack_c::multVecZero(&mDFC);
}

/* 00000C30-00000C7C       .text setAnm__6daGy_cFv */
void daGy_c::setAnm() {
    static const dLib_anm_idx_c a_anm_idx_tbl[] = {
        {0x0B, -1},
        {0x0C, -1},
        {0x06, -1},
        {0x0A, -1},
        {0x07, -1},
        {0x08, -1},
        {0x09, -1},
        {0x04, -1},
        {0x05, -1},
    };
    static const dLib_anm_prm_c a_anm_prm_tbl[] = {
        {0, -1, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_NONE},
        {0, -1, 0, 8.0f, 2.0f, J3DFrameCtrl::EMode_LOOP},
        {1, -1, 0, 8.0f, 2.0f, J3DFrameCtrl::EMode_LOOP},
        {0, -1, 0, 8.0f, 2.5f, J3DFrameCtrl::EMode_LOOP},
        {2, 1, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_NONE},
        {3, -1, 0, 8.0f, 1.0f, J3DFrameCtrl::EMode_NONE},
        {4, -1, 0, 2.0f, 1.0f, J3DFrameCtrl::EMode_NONE},
        {4, -1, 0, 2.0f, 1.0f, J3DFrameCtrl::EMode_LOOP},
        {5, -1, 0, 2.0f, 1.0f, J3DFrameCtrl::EMode_NONE},
        {6, -1, 0, 2.0f, 1.0f, J3DFrameCtrl::EMode_NONE},
        {7, -1, 0, 2.0f, 1.0f, J3DFrameCtrl::EMode_NONE},
        {8, -1, 0, 2.0f, 1.0f, J3DFrameCtrl::EMode_NONE},
    };
    dLib_setAnm(m_arc_name, mpMorf, &mD14, &mD15, &mD16, a_anm_idx_tbl, a_anm_prm_tbl, false);
}

/* 00000C7C-00000E74       .text setAtCollision__6daGy_cFv */
void daGy_c::setAtCollision() {
    mHeadSph.SetR(l_HIO.m088 * l_HIO.m090);
    mHeadSph.SetC(mD08);

    if (m2B0 == 3) {
        int frame = mpMorf->getFrame();
        if (mD15 == 0xB && frame < 0x12) {
            mHeadSph.OnAtSetBit();
            mHeadSph.OnAtHitBit();
            mHeadSph.SetAtAtp(2);
            mHeadSph.SetAtSpl(dCcG_At_Spl_UNK1);
            mHeadSph.SetAtSe(dCcG_SE_UNK6);
            mHeadSph.ClrCoSet();
        } else {
            mHeadSph.ClrAtSet();
            mHeadSph.OffAtHitBit();
            mHeadSph.SetAtAtp(0);
            mHeadSph.OnCoSetBit();
        }
    } else if (m2B0 == 2 || m2B0 == 5) {
        if (mpCtrl->m320 == 1) {
            if (mHeadSph.ChkCoHit()) {
                if (fpcM_GetName(mHeadSph.GetCoHitAc()) == fpcNm_SHIP_e) {
                    mHeadSph.OnAtSetBit();
                    mHeadSph.OnAtHitBit();
                    mHeadSph.SetAtAtp(2);
                    mHeadSph.SetAtSpl(dCcG_At_Spl_UNK1);
                    mHeadSph.SetAtSe(dCcG_SE_UNK6);
                }
            } else {
                mHeadSph.ClrAtSet();
                mHeadSph.OffAtHitBit();
                mHeadSph.SetAtAtp(0);
            }
            mHeadSph.OnCoSetBit();
        }
    } else {
        mHeadSph.ClrAtSet();
        mHeadSph.OffAtHitBit();
        mHeadSph.SetAtAtp(0);
        mHeadSph.OnCoSetBit();
        if (mHeadSph.ChkCoHit() && m2B0 != 9 && m2B0 != 8) {
            modeDiveInit();
        }
    }

    dComIfG_Ccsp()->Set(&mHeadSph);
}

/* 00000E74-00000F3C       .text setCollision__6daGy_cFv */
void daGy_c::setCollision() {
    mBodySph.SetR(140.0f * l_HIO.m090);
    mBodySph.SetC(current.pos);
    dComIfG_Ccsp()->Set(&mBodySph);

    mCps.SetStartEnd(m89C, m89C);
    mCps.SetR(l_HIO.m08C * l_HIO.m090);
    dComIfG_Ccsp()->Set(&mCps);
}

/* 00000F3C-00000FC4       .text setAimSpeedF__6daGy_cFv */
void daGy_c::setAimSpeedF() {
    if (mpCtrl->m320 == 0) {
        m4F0 = l_HIO.m048;
        f32 frame = mpMorf->getFrame();
        if (frame > l_HIO.m0CC && frame < l_HIO.m0D0) {
            m4F0 = l_HIO.m04C;
        }
    } else {
        m4F0 = l_HIO.m050;
        f32 frame = mpMorf->getFrame();
        if (frame > l_HIO.m0CC && frame < l_HIO.m0D0) {
            m4F0 = l_HIO.m054;
        }
    }
}

/* 00000FC4-00000FDC       .text modeDiveInit__6daGy_cFv */
void daGy_c::modeDiveInit() {
    m2B0 = 0;
    m508 = 0.0f;
}

/* 00000FDC-000012DC       .text modeDive__6daGy_cFv */
void daGy_c::modeDive() {
    if (mD15 == 5) {
        return;
    }
    mD15 = 1;

    daGy_Ctrl_c* ctrl = mpCtrl;
    if (ctrl->m324 == 3 || mE80 != 0) {
        cLib_addCalcAngleS2(&current.angle.y, cLib_targetAngleY(&current.pos, &mTargetPos), 8, 0x400);
        m4F0 = 0.0f;
        m4E8 = 2.0f * l_HIO.m0A0;
        m4EC = l_HIO.m0C8;
        fopAcM_OffStatus(this, fopAcStts_SHOWMAP_e);
        attention_info.flags &= ~fopAc_Attn_LOCKON_BATTLE_e;
        return;
    }

    fopAcM_OnStatus(this, fopAcStts_SHOWMAP_e);
    attention_info.flags |= fopAc_Attn_LOCKON_BATTLE_e;
    m4E8 = l_HIO.m0A0;
    m4EC = l_HIO.m0C8;

    f32 playerDist = fopAcM_searchActorDistance(this, dComIfGp_getPlayer(0));
    if (ctrl->m312[m2AC] == 1 && m4E4 < 10.0f + l_HIO.m0A0 && playerDist > l_HIO.m148) {
        modeCircleInit();
        return;
    }

    daShip_c* ship = dComIfGp_getShipActor();
    f32 distXZ = (current.pos - mTargetPos).absXZ();
    if (ship == NULL) {
        return;
    }

    if (distXZ > l_HIO.m144 || ship->speedF > l_HIO.m06C) {
        setAimSpeedF();
        cLib_addCalcAngleS2(&current.angle.y, cLib_targetAngleY(&current.pos, &mTargetPos), 8, 0x400);
        m508 = 0.0f;
    } else {
        m4F0 = 0.0f;
        cXyz diff = mTargetPos - current.pos;
        cLib_addCalc2(&m508, 1.0f, 0.01f, 0.05f);
        current.pos = current.pos + diff * m508;
        cLib_addCalcAngleS2(&current.angle.y, ctrl->m308[m2AC] + 0x8000, 4, 0x400);
    }
}

/* 000012DC-0000141C       .text modeCircleInit__6daGy_cFv */
void daGy_c::modeCircleInit() {
    m2B0 = 1;
    if (mpCtrl->m320 == 0) {
        m914 = l_HIO.m116 + cM_rndF(l_HIO.m118 - l_HIO.m116);
    } else if (mpCtrl->m320 == 1) {
        m914 = l_HIO.m112 + cM_rndF(l_HIO.m114 - l_HIO.m112);
    }
    m508 = 0.0f;
}

/* 0000141C-000016E4       .text modeCircle__6daGy_cFv */
void daGy_c::modeCircle() {
    if (mD15 == 5) {
        return;
    }
    mD15 = 1;
    m4E8 = l_HIO.m0AC;
    m4EC = l_HIO.m0C4;

    daGy_Ctrl_c* ctrl = mpCtrl;
    if (ctrl->m312[m2AC] == 0) {
        modeDiveInit();
        return;
    }

    daShip_c* ship = dComIfGp_getShipActor();
    f32 distXZ = (current.pos - mTargetPos).absXZ();
    if (ship == NULL) {
        return;
    }

    if (distXZ > l_HIO.m144 || ship->speedF > l_HIO.m06C) {
        setAimSpeedF();
        if (fopAcM_searchActorDistance(this, dComIfGp_getPlayer(0)) < l_HIO.m148) {
            modeDiveInit();
        } else if (ship->speedF > l_HIO.m070) {
            modeWithCircleInit();
        } else {
            cLib_addCalcAngleS2(&current.angle.y, cLib_targetAngleY(&current.pos, &mTargetPos), 8, 0x400);
            m508 = 0.0f;
        }
    } else {
        m4F0 = 0.0f;
        cXyz diff = mTargetPos - current.pos;
        cLib_addCalc2(&m508, 1.0f, 0.01f, 0.05f);
        current.pos = current.pos + diff * m508;
        cLib_addCalcAngleS2(&current.angle.y, ctrl->m308[m2AC] + 0x8000, 4, 0x400);

        if (cLib_calcTimer(&m914) == 0 && !dComIfGp_checkPlayerStatus0(0, daPyStts0_UNK1000000_e)) {
            if (ctrl->m320 == 0) {
                modeAttackPlayerInit();
            } else if (ctrl->m320 == 1) {
                modeAttackInit();
            }
        }
    }
}

/* 000016E4-00001788       .text modeWithCircleInit__6daGy_cFv */
void daGy_c::modeWithCircleInit() {
    m2B0 = 6;
    m4F8 = cM_rndF(l_HIO.m132);
    if (m4F8 <= l_HIO.m130) {
        m4F8 = l_HIO.m130;
    }
    m914 = l_HIO.m110 + m4F8;
}

/* 00001788-000019AC       .text modeWithCircle__6daGy_cFv */
void daGy_c::modeWithCircle() {
    if (mD15 == 5) {
        return;
    }
    m4E8 = l_HIO.m0AC;
    m4EC = l_HIO.m0C4;

    if (mpCtrl->m312[m2AC] == 0) {
        modeDiveInit();
        return;
    }

    daShip_c* ship = dComIfGp_getShipActor();
    if (ship == NULL) {
        return;
    }

    if (ship->speedF < l_HIO.m050) {
        modeCircleInit();
    }
    cLib_addCalcAngleS2(&current.angle.y, ship->shape_angle.y, 8, 0x400);
    s16 angleDiff = cLib_distanceAngleS(ship->shape_angle.y, fopAcM_searchActorAngleY(ship, this));
    f32 playerDist = fopAcM_searchActorDistance(this, dComIfGp_getPlayer(0));

    if (angleDiff < l_HIO.m142 && playerDist > l_HIO.m09C) {
        m4F0 = ship->speedF - 5.0f;
    } else {
        m4F0 = ship->speedF + l_HIO.m040;
    }

    if (angleDiff < l_HIO.m140 && angleDiff > l_HIO.m142 && playerDist > l_HIO.m09C) {
        speed.y = l_HIO.m138;
        fopAcM_seStart(this, JA_SE_CM_GY_JUMP_L, 0);
        mD15 = 5;
        cXyz particleScale;
        particleScale.x = 2.0f + REG10_F(0);
        particleScale.y = particleScale.x + REG10_F(1);
        particleScale.z = particleScale.x;
        dComIfGp_particle_set(dPa_name::ID_IT_JN_MIZUSHIBUKI_A, &current.pos, NULL, &particleScale);
        modeWithAttackInit();
    }
}

/* 000019AC-00001A14       .text modeAttackInit__6daGy_cFv */
void daGy_c::modeAttackInit() {
    m2B0 = 2;
    mD15 = 3;
    m8F8 = dComIfGp_getPlayer(0)->current.pos;
    m914 = l_HIO.m10C;
    m904 = mTargetPos;
    m928 = 0;
}

/* 00001A14-00001A74       .text modeWithAttackInit__6daGy_cFv */
void daGy_c::modeWithAttackInit() {
    m2B0 = 5;
    m8F8 = dComIfGp_getPlayer(0)->current.pos;
    m914 = l_HIO.m10C;
    m904 = mTargetPos;
    m928 = 0;
}

/* 00001A74-00001D60       .text modeWithAttack__6daGy_cFv */
void daGy_c::modeWithAttack() {
    if (mD15 != 5) {
        mD15 = 3;
    }

    if (mpCtrl->m320 == 0) {
        modeCircleInit();
        return;
    }

    s16 targetAngle = cLib_targetAngleY(&current.pos, &dComIfGp_getPlayer(0)->current.pos);
    f32 playerDist = fopAcM_searchActorDistance(this, dComIfGp_getPlayer(0));

    switch (m928) {
    case 0:
        m4E8 = l_HIO.m0AC;
        m4EC = l_HIO.m0C4;
        cLib_addCalcAngleS2(&current.angle.y, targetAngle, 8, 0x400);
        m4F0 = l_HIO.m068;
        if (playerDist < l_HIO.m044) {
            m928++;
            m914 = l_HIO.m10E;
        }
        if (cLib_calcTimer(&m914) == 0) {
            if (l_HIO.m099 == 0) {
                modeWithCircleInit();
            } else {
                m928++;
            }
        }
        break;
    case 1:
        m4E8 = l_HIO.m0B0;
        m4EC = l_HIO.m0C4;
        m4F0 = l_HIO.m068;
        if (mHeadSph.ChkCoHit() && fpcM_GetName(mHeadSph.GetCoHitAc()) == fpcNm_SHIP_e) {
            dComIfGp_getVibration().StartShock(7, -0x21, cXyz(0.0f, 1.0f, 0.0f));
            fopAcM_seStart(this, JA_SE_CM_GY_SHIP_CRASH, 0);
            fopAcM_monsSeStart(this, JA_SE_CV_GY_ATTACK, 0);
            modeAttackBackInit();
            break;
        }
        if (cLib_calcTimer(&m914) == 0) {
            if (l_HIO.m099 == 0) {
                modeWithCircleInit();
            } else {
                m928++;
            }
        }
        break;
    case 2:
        m4E8 = l_HIO.m0A0;
        m4EC = l_HIO.m0C4;
        if (std::fabsf(m4E4 - m4E8) < 10.0f) {
            fopAcM_delete(this);
        }
        break;
    }
}

/* 00001D60-00001F20       .text modeAttack__6daGy_cFv */
void daGy_c::modeAttack() {
    if (mpCtrl->m320 == 0) {
        modeCircleInit();
        return;
    }

    m4E8 = l_HIO.m0B0;
    m4EC = l_HIO.m0C4;
    if (cLib_calcTimer(&m914) == 0) {
        modeCircleInit();
    }

    fopAc_ac_c* player = dComIfGp_getPlayer(0);
    if (fopAcM_searchActorDistance(this, player) < l_HIO.m148) {
        m4F0 = 0.0f;
    } else {
        m4F0 = l_HIO.m064;
        cLib_addCalcAngleS2(&current.angle.y, cLib_targetAngleY(&current.pos, &player->current.pos), 8, 0x400);
    }

    if (mHeadSph.ChkCoHit() && fpcM_GetName(mHeadSph.GetCoHitAc()) == fpcNm_SHIP_e) {
        dComIfGp_getVibration().StartShock(7, -0x21, cXyz(0.0f, 1.0f, 0.0f));
        fopAcM_seStart(this, JA_SE_CM_GY_SHIP_CRASH, 0);
        fopAcM_monsSeStart(this, JA_SE_CV_GY_ATTACK, 0);
        modeAttackBackInit();
    }
}

/* 00001F20-00001F40       .text modeAttackPlayerInit__6daGy_cFv */
void daGy_c::modeAttackPlayerInit() {
    m2B0 = 3;
    mD15 = 2;
    m928 = 0;
    m924 = 0;
}

/* 00001F40-000022F8       .text modeAttackPlayer__6daGy_cFv */
void daGy_c::modeAttackPlayer() {
    if (mpCtrl->m320 == 1) {
        modeCircleInit();
        return;
    }

    fopAc_ac_c* player = dComIfGp_getPlayer(0);
    switch (m928) {
    case 0: {
        m4E8 = l_HIO.m0B4;
        m4EC = l_HIO.m0C4;
        m4F0 = l_HIO.m058;
        cLib_addCalcAngleS2(&current.angle.y, cLib_targetAngleY(&current.pos, &player->current.pos), 8, 0x400);
        f32 distXZ = (mD08 - player->current.pos).absXZ();
        if (distXZ < l_HIO.m148) {
            mD15 = 0xA;
            m928++;
        }
        break;
    }
    case 1:
        m4E8 = l_HIO.m0B4;
        m4EC = l_HIO.m0C4;
        m4F0 = l_HIO.m05C;
        if (mD15 == 0xA && mpMorf->isStop()) {
            // Restart the bite animation
            mD15 = 2;
            setAnm();
            mD15 = 0xA;
            m924++;
        }
        if (m924 > l_HIO.m198) {
            mD15 = 0xB;
            m928++;
        }
        cLib_addCalcAngleS2(&current.angle.y, cLib_targetAngleY(&current.pos, &player->current.pos), 8, 0x400);
        break;
    case 2:
        if (mHeadSph.ChkCoHit() && fpcM_GetName(mHeadSph.GetCoHitAc()) == fpcNm_PLAYER_e && m504 == 0) {
            fopAcM_monsSeStart(this, JA_SE_CV_GY_ATTACK, 0);
            dComIfGp_getVibration().StartShock(4, -0x21, cXyz(0.0f, 1.0f, 0.0f));
            m504 = 1;
        }
        if (mpMorf->getFrame() > 10.0f + REG12_F(10)) {
            m4E8 = l_HIO.m0A0;
            m4EC = l_HIO.m0C4;
        } else {
            m4E8 = l_HIO.m0B4;
            m4EC = l_HIO.m0C4;
        }
        m4F0 = l_HIO.m060;
        if (mD15 == 0xB && mpMorf->isStop()) {
            mD15 = 1;
            m504 = 0;
            modeDiveInit();
        }
        break;
    }
}

/* 000022F8-00002400       .text modeAttackBackInit__6daGy_cFv */
void daGy_c::modeAttackBackInit() {
    m2B0 = 4;
    mD15 = 4;
    speedF = l_HIO.m104;
    speed.y = l_HIO.m108;
    fopAcM_seStart(this, JA_SE_CM_GY_JUMP_S, 0);
    cXyz particleScale;
    particleScale.x = 2.0f + REG10_F(0);
    particleScale.y = particleScale.x + REG10_F(1);
    particleScale.z = particleScale.x;
    dComIfGp_particle_set(dPa_name::ID_IT_JN_MIZUSHIBUKI_A, &current.pos, NULL, &particleScale);
}

/* 00002400-00002560       .text modeAttackBack__6daGy_cFv */
void daGy_c::modeAttackBack() {
    m4E8 = l_HIO.m0A0;
    m4F0 = 0.0f;
    cLib_addCalcAngleS2(&m8F4, 0, 4, 0x800);

    f32 distXZ = (current.pos - m904).absXZ();
    if (distXZ > l_HIO.m144) {
        setAimSpeedF();
        if (mD15 == 1) {
            modeWithCircleInit();
        }
        cLib_addCalcAngleS2(&current.angle.y, cLib_targetAngleY(&current.pos, &m904), 8, 0x400);
    } else if (mD15 == 1) {
        modeCircleInit();
    }
}

/* 00002560-000025F0       .text modeDamageInit__6daGy_cFv */
void daGy_c::modeDamageInit() {
    m2B0 = 7;
    mD15 = 6;
    speed.y = 30.0f;
    fopAcM_seStart(this, JA_SE_CM_GY_JUMP_S, 0);
}

/* 000025F0-00002754       .text modeDamage__6daGy_cFv */
void daGy_c::modeDamage() {
    m4F0 = 0.0f;
    if (m920 > 0.01f) {
        cXyz offset(0.0f, 0.0f, -m920);
        cXyz move(0.0f, 0.0f, 0.0f);
        mDoMtx_YrotS(mDoMtx_stack_c::get(), fopAcM_searchActorAngleY(this, dComIfGp_getPlayer(0)));
        mDoMtx_stack_c::multVec(&offset, &move);
        current.pos.x += move.x;
        current.pos.y += move.y;
        current.pos.z += move.z;
        cLib_addCalc0(&m920, 1.0f, 2.0f);
    }

    if (mD15 == 6 && mpMorf->isStop()) {
        mD15 = 1;
        switch (mD16) {
        case 6:
            modeWithCircleInit();
            break;
        case 0:
            modeDiveInit();
            break;
        default:
            modeCircleInit();
            break;
        }
    }
}

/* 00002754-000028B8       .text modeDeleteInit__6daGy_cFv */
void daGy_c::modeDeleteInit() {
    fopAcM_OffStatus(this, fopAcStts_SHOWMAP_e);
    attention_info.flags &= ~fopAc_Attn_LOCKON_BATTLE_e;

    // Count the number of Gyorgs killed
    int killCount = dComIfGs_getEventReg(0x7EFF) + 1;
    dComIfGs_setEventReg(0x7EFF, killCount > 0xFF ? 0xFF : killCount);

    m2B0 = 8;
    mD15 = 8;
    m4F0 = 0.0f;
    speedF = 0.0f;
    speed.y = l_HIO.m15C;
    fopAcM_seStart(this, JA_SE_CM_GY_JUMP_L, 0);
    cXyz particleScale;
    particleScale.x = 2.0f + REG10_F(0);
    particleScale.y = particleScale.x + REG10_F(1);
    particleScale.z = particleScale.x;
    dComIfGp_particle_set(dPa_name::ID_IT_JN_MIZUSHIBUKI_A, &current.pos, NULL, &particleScale);
}

/* 000028B8-00002998       .text modeDelete__6daGy_cFv */
void daGy_c::modeDelete() {
    if (m500 != -1) {
        if (cLib_calcTimer(&m500) == 0) {
            mEnemyIce.mLightShrinkTimer = 1;
        }
    } else if (m4FC != -1) {
        if (cLib_calcTimer(&m4FC) == 0) {
            mEnemyIce.mFreezeDuration = l_HIO.m00C;
        }
    } else if (mD15 == 8 && mpMorf->isStop()) {
        fopAcM_createDisappear(this, &current.pos, 10, 0, 0xFF);
        fopAcM_delete(this);
    }
}

/* 00002998-00002A70       .text modeDeleteBombInit__6daGy_cFv */
void daGy_c::modeDeleteBombInit() {
    fopAcM_OffStatus(this, fopAcStts_SHOWMAP_e);
    attention_info.flags &= ~fopAc_Attn_LOCKON_BATTLE_e;
    m2B0 = 9;
    mD15 = 7;
    m4F0 = 0.0f;
    speedF = 0.0f;
    m4E4 = 0.0f;
    speed.y = l_HIO.m15C;
    fopAcM_seStart(this, JA_SE_CM_GY_JUMP_L, 0);
    m4EC = 10.0f * l_HIO.m0C8;
}

/* 00002A70-00002CBC       .text modeDeleteBomb__6daGy_cFv */
void daGy_c::modeDeleteBomb() {
    if (m920 > 0.01f) {
        cXyz offset(0.0f, 0.0f, -m920);
        cXyz move(0.0f, 0.0f, 0.0f);
        mDoMtx_YrotS(mDoMtx_stack_c::get(), fopAcM_searchActorAngleY(this, dComIfGp_getPlayer(0)));
        mDoMtx_stack_c::multVec(&offset, &move);
        current.pos.x += move.x;
        current.pos.y += move.y;
        current.pos.z += move.z;
        cLib_addCalc0(&m920, 1.0f, 2.0f);
    }

    if (mD15 == 7) {
        m4E8 = l_HIO.m168;
        if (m4E4 <= 10.0f + l_HIO.m168) {
            mD15 = 9;
            m4EC = l_HIO.m0C4;
        }
    }

    if (mD15 == 9) {
        if (m4E4 >= l_HIO.m16C - 10.0f) {
            if (-1.0f == m8EC) {
                m8EC = l_HIO.m164;
            }
            m4EC = l_HIO.m178;
            m918 = l_HIO.m17C;
        }

        f32 low = l_HIO.m16C - l_HIO.m170;
        if (m4E4 <= 10.0f + low) {
            m4E8 = l_HIO.m16C + l_HIO.m170;
        } else if (m4E4 >= (l_HIO.m16C + l_HIO.m170) - 10.0f) {
            m4E8 = low;
        }

        if (-1.0f != m8EC && cLib_calcTimer(&m8EC) == 0) {
            fopAcM_createDisappear(this, &current.pos, 10, 0, 0xFF);
            fopAcM_delete(this);
        }
    }
}

/* 00002CBC-00002E24       .text modeProcCall__6daGy_cFv */
void daGy_c::modeProcCall() {
    typedef void (daGy_c::*ModeFunc)();
    static ModeFunc mode_proc[] = {
        &daGy_c::modeDive,
        &daGy_c::modeCircle,
        &daGy_c::modeAttack,
        &daGy_c::modeAttackPlayer,
        &daGy_c::modeAttackBack,
        &daGy_c::modeWithAttack,
        &daGy_c::modeWithCircle,
        &daGy_c::modeDamage,
        &daGy_c::modeDelete,
        &daGy_c::modeDeleteBomb,
    };

    if (l_HIO.m095) {
        m2B0 = l_HIO.m09A;
    }
    (this->*mode_proc[m2B0])();
}

/* 00002E24-00003004       .text createWave__6daGy_cFv */
void daGy_c::createWave() {
    static cXyz wave_l_direction(0.5f, 1.0f, -0.3f);
    static cXyz wave_r_direction(-0.5f, 1.0f, -0.3f);

    if (mD18.getEmitter() == NULL) {
        dComIfGp_particle_set(dPa_name::ID_AK_JN_SHIPWAVE00, &mDFC, &mE08, NULL, 0xFF, &mD18);
        JPABaseEmitter* emitter = mD18.getEmitter();
        if (emitter != NULL) {
            emitter->setDirection(wave_l_direction);
        }
    }
    if (mD7C.getEmitter() == NULL) {
        dComIfGp_particle_set(dPa_name::ID_AK_JN_SHIPWAVE00, &mDFC, &mE08, NULL, 0xFF, &mD7C);
        JPABaseEmitter* emitter = mD7C.getEmitter();
        if (emitter != NULL) {
            emitter->setDirection(wave_r_direction);
        }
    }
    if (mDE0.getEmitter() == NULL) {
        dComIfGp_particle_set(dPa_name::ID_AK_JN_SHIPSPLASH00, &mDFC, &mE08, NULL, 0xFF, &mDE0);
    }
}

/* 00003004-00003268       .text setWave__6daGy_cFv */
void daGy_c::setWave() {
    f32 maxSpeed = l_HIO.m024;
    f32 speed;
    f32 splashSpeed;
    if (mD15 == 5 || mD15 == 8 || mD15 == 9 || mD15 == 6) {
        speed = 0.0f;
        splashSpeed = speed;
    } else {
        speed = l_HIO.m018 * 1.0f;
        splashSpeed = l_HIO.m010;
    }

    switch (m2B0) {
    case 1:
        maxSpeed = l_HIO.m024 * (0.6f + REG12_F(13));
        speed *= 0.7f + REG12_F(13);
        break;
    case 0:
        speed = 0.0f;
        splashSpeed = speed;
        break;
    case 8:
        speed = 0.0f;
        splashSpeed = speed;
        break;
    }
    if (mD15 == 0xA) {
        speed = 0.0f;
        splashSpeed = speed;
    }

    mDFC.y = daSea_calcWave(mDFC.x, mDFC.z);
    mE08.y = current.angle.y;

    mD7C.setSpeed(speed);
    mD18.setSpeed(speed);
    mD7C.setMaxSpeed(maxSpeed);
    mD18.setMaxSpeed(maxSpeed);
    mD7C.setPitch(1.0f + l_HIO.m020);
    mD18.setPitch(1.0f - l_HIO.m020);

    cXyz anchorR1(l_HIO.m028, l_HIO.m02C, l_HIO.m030);
    cXyz anchorR2(l_HIO.m034, l_HIO.m038, l_HIO.m03C);
    cXyz anchorL1 = anchorR1;
    cXyz anchorL2 = anchorR2;
    mD7C.setAnchor(&anchorR1, &anchorR2);
    anchorL1.x *= -1.0f;
    anchorL2.x *= -1.0f;
    mD18.setAnchor(&anchorL1, &anchorL2);

    mD7C.setMaxDisSpeed(l_HIO.m01C);
    mD18.setMaxDisSpeed(l_HIO.m01C);

    cLib_addCalc2(&mE10, splashSpeed, 0.1f, 10.0f);
    mDE0.setSpeed(mE10);
    mDE0.setMaxSpeed(l_HIO.m014);
}

/* 00003268-000032E4       .text lineCheck__6daGy_cFP4cXyzP4cXyz */
void daGy_c::lineCheck(cXyz* start, cXyz* end) {
    mLinChk.Set(start, end, this);
    if (dComIfG_Bgsp()->LineCross(&mLinChk)) {
        *end = mLinChk.GetCross();
        mE80 = 1;
    }
}

/* 000032E4-000038EC       .text checkTgHit__6daGy_cFv */
void daGy_c::checkTgHit() {
    mStts.Move();

    cCcD_Obj* hitObj = mCps.GetTgHitObj();
    cXyz hitPos = *mCps.GetTgHitPosP();
    if (hitObj == NULL) {
        hitObj = mHeadSph.GetTgHitObj();
        hitPos = *mHeadSph.GetTgHitPosP();
    }
    if (hitObj == NULL) {
        hitObj = mBodySph.GetTgHitObj();
        hitPos = *mBodySph.GetTgHitPosP();
    }
    if (hitObj == NULL) {
        return;
    }

    bool damaged = false;
    if (hitObj->ChkAtType(AT_TYPE_BOMB)) {
        health = 0;
        m920 = l_HIO.m14C;
        damaged = true;
    } else if (hitObj->ChkAtType(AT_TYPE_NORMAL_ARROW)) {
        fopAcM_seStart(this, JA_SE_LK_MS_WEP_HIT, 0x20);
        health -= 2;
        m920 = l_HIO.m150;
        damaged = true;
    } else if (hitObj->ChkAtType(AT_TYPE_ICE_ARROW)) {
        mCE8 = 9;
        fopAcM_seStart(this, JA_SE_LK_MS_WEP_HIT, 0x20);
        m4FC = 10;
        mDE0.remove();
        mD18.remove();
        mD7C.remove();
        damaged = false;
    } else if (hitObj->ChkAtType(AT_TYPE_FIRE_ARROW)) {
        fopAcM_seStart(this, JA_SE_LK_MS_WEP_HIT, 0x20);
        health -= 2;
        m920 = l_HIO.m150;
        damaged = true;
    } else if (hitObj->ChkAtType(AT_TYPE_LIGHT_ARROW)) {
        mCE8 = 0xB;
        fopAcM_seStart(this, JA_SE_LK_MS_WEP_HIT, 0x20);
        m500 = 10;
        mDE0.remove();
        mD18.remove();
        mD7C.remove();
        damaged = false;
    } else if (hitObj->ChkAtType(AT_TYPE_HOOKSHOT)) {
        fopAcM_seStart(this, JA_SE_LK_MS_WEP_HIT, 0x20);
        health -= 2;
        m920 = l_HIO.m154;
        damaged = true;
    } else if (hitObj->ChkAtType(AT_TYPE_BOOMERANG)) {
        fopAcM_seStart(this, JA_SE_LK_W_WEP_HIT, 0x20);
        health -= 2;
        m920 = l_HIO.m158;
        damaged = true;
    }

    if (damaged == true) {
        mDoAud_onEnemyDamage();
        fopAc_ac_c* player = dComIfGp_getPlayer(0);
        dComIfGp_particle_set(dPa_name::ID_AK_JN_CRITICALHITFLASH, &hitPos);
        if (mCE8 == 0xB) {
            cXyz particleScale(2.0f, 2.0f, 2.0f);
            dComIfGp_particle_set(dPa_name::ID_AK_JN_CRITICALHIT, &hitPos, &player->shape_angle, &particleScale);
            fopAcM_seStart(this, JA_SE_LK_LAST_HIT, 0);
        } else if (health <= 0) {
            cXyz particleScale(2.0f, 2.0f, 2.0f);
            dComIfGp_particle_set(dPa_name::ID_AK_JN_CRITICALHIT, &hitPos, &player->shape_angle, &particleScale);
            fopAcM_seStart(this, JA_SE_LK_LAST_HIT, 0);
            health = 0;
            fopAcM_monsSeStart(this, JA_SE_CV_GY_DIE, 0);
            if (m920 == l_HIO.m14C) {
                modeDeleteBombInit();
            } else {
                modeDeleteInit();
            }
        } else {
            m2B4 = m2B0;
            fopAcM_monsSeStart(this, JA_SE_CV_GY_DAMAGE, 0);
            modeDamageInit();
        }
    } else if (mCE8 == 9 || mCE8 == 0xB) {
        modeDeleteInit();
    }
}

/* 000038EC-000039AC       .text getWaterY__6daGy_cFv */
f32 daGy_c::getWaterY() {
    if (mAcch.ChkWaterHit()) {
        f32 waterY = mAcch.m_wtr.GetHeight();
        if (current.pos.y > waterY) {
            gravity = -2.5f;
            return current.pos.y;
        }
        gravity = 0.0f;
        return waterY;
    }

    cXyz checkPos = current.pos;
    checkPos.y += 1000.0f;
    f32 waterY = dBgS_GetWaterHeight(checkPos);
    if (current.pos.y > waterY) {
        gravity = -2.5f;
        return current.pos.y;
    }
    gravity = 0.0f;
    return waterY;
}

/* 000039AC-00004264       .text _execute__6daGy_cFv */
bool daGy_c::_execute() {
    mpCtrl = NULL;
    if (parentActorID == fpcM_ERROR_PROCESS_ID_e) {
        fopAcM_delete(this);
        return TRUE;
    }

    fopAc_ac_c* parent;
    if (!fopAcM_SearchByID(parentActorID, &parent)) {
        fopAcM_delete(this);
        return TRUE;
    }
    if (parent == NULL) {
        fopAcM_delete(this);
        return TRUE;
    }
    if (fopAc_IsActor(parent) && (fpcM_GetName(parent) == fpcNm_GY_CTRL_e || fpcM_GetName(parent) == fpcNm_GY_CTRLB_e)) {
        mpCtrl = (daGy_Ctrl_c*)parent;
    } else {
        if (cLib_calcTimer(&m8F0) == 0) {
            fopAcM_delete(this);
        }
        return TRUE;
    }

    daGy_Ctrl_c* ctrl = mpCtrl;
    shape_angle = current.angle;

    if (enemy_ice(&mEnemyIce)) {
        mpMorf->getModel()->setBaseTRMtx(mDoMtx_stack_c::get());
        mpMorf->calc();
        return TRUE;
    }

    lineCheck(&current.pos, &mE84);
    if (m2B0 != 0 && mE80 != 0) {
        modeDiveInit();
    }
    if (m2B0 != 0 && ctrl->m324 == 3) {
        modeDiveInit();
    }

    mTargetPos = ctrl->m290[m2AC];

    mpMorf->play(NULL, 0, 0);
    mpMorf->calc();

    if (m2B0 != 0) {
        setAtCollision();
        setCollision();
        checkTgHit();
    }

    if (0.0f == gravity) {
        cLib_addCalc2(&m4E4, m4E8, m918, m4EC);
    }
    cLib_addCalc2(&speedF, m4F0, 0.3f, 4.0f);
    setAnm();

    if (l_HIO.m097) {
        cXyz checkPos = current.pos;
        checkPos.y += 1000.0f;
        current.pos.y = dBgS_GetWaterHeight(checkPos);
        setMtx();
        setWave();
        return TRUE;
    }

    modeProcCall();
    fopAcM_posMoveF(this, mStts.GetCCMoveP());
    current.pos.y = getWaterY();

    if (mD15 == 5) {
        if (speed.y < -5.0f) {
            cLib_addCalcAngleS2(&current.angle.x, REG12_S(1) + 0x2000, 8, 0x400);
        } else if (speed.y > 5.0f) {
            cLib_addCalcAngleS2(&current.angle.x, REG12_S(2) - 0x1000, 8, 0x400);
        } else {
            cLib_addCalcAngleS2(&current.angle.x, 0, 8, 0x800);
        }
        if (0.0f == gravity && m91C < 0.0f) {
            // Landed back in the water
            mD15 = 1;
            cXyz particleScale;
            particleScale.x = 2.0f + REG10_F(0);
            particleScale.y = particleScale.x + REG10_F(1);
            particleScale.z = particleScale.x;
            dComIfGp_particle_set(dPa_name::ID_IT_JT_MIZUBASHIRA, &current.pos, NULL, &particleScale);
            dComIfGp_particle_set(dPa_name::ID_IT_JN_MIZUSHIBUKI_A, &current.pos, NULL, &particleScale);
            fopAcM_seStart(this, JA_SE_CM_GY_LANDING_L, 0);
        }
    } else if (mD15 == 6 || mD15 == 4) {
        if (m2B0 == 4) {
            cLib_addCalcAngleS2(&current.angle.x, 0, 8, 0x800);
        }
        daSea_calcWave(current.pos.x, current.pos.z);
        if (0.0f == gravity && m91C < 0.0f) {
            cXyz particleScale;
            particleScale.x = 1.0f + REG10_F(0);
            particleScale.y = particleScale.x + REG10_F(1);
            particleScale.z = particleScale.x;
            dComIfGp_particle_set(dPa_name::ID_IT_JN_MIZUSHIBUKI_A, &current.pos, NULL, &particleScale);
            fopAcM_seStart(this, JA_SE_CM_GY_LANDING_S, 0);
        }
    } else if (mD15 == 7 || mD15 == 9) {
        daSea_calcWave(current.pos.x, current.pos.z);
        if (0.0f == gravity && m91C < 0.0f) {
            cXyz particleScale;
            particleScale.x = 2.0f + REG10_F(0);
            particleScale.y = particleScale.x + REG10_F(1);
            particleScale.z = particleScale.x;
            dComIfGp_particle_set(dPa_name::ID_IT_JT_MIZUBASHIRA, &current.pos, NULL, &particleScale);
            dComIfGp_particle_set(dPa_name::ID_IT_JN_MIZUSHIBUKI_A, &current.pos, NULL, &particleScale);
            fopAcM_seStart(this, JA_SE_CM_GY_LANDING_L, 0);
        }
    } else {
        cLib_addCalcAngleS2(&current.angle.x, 0, 8, 0x800);
    }

    if (m2B0 != 0) {
        mAcch.CrrPos(*dComIfG_Bgsp());
    }

    tevStr.mRoomNo = current.roomNo;
    tevStr.mEnvrIdxOverride = dComIfG_Bgsp()->GetPolyColor(mAcch.m_gnd);

    setMtx();
    setWave();

    attention_info.position = current.pos;
    attention_info.position.y += 160.0f;
    eyePos = current.pos;
    eyePos.y += 60.0f;

    m91C = gravity;

    if (mD15 != 5 && m2B0 != 0) {
        f32 moveRatio = (current.pos - old.pos).abs() / 30.0f;
        if (moveRatio <= 0.0f) {
            moveRatio = 0.0f;
        } else if (moveRatio >= 1.0f) {
            moveRatio = 1.0f;
        }
        fopAcM_seStart(this, JA_SE_CM_GY_CRUISING, (s8)(100.0f * moveRatio));
        if (mD15 == 1) {
            f32 playSpeed = moveRatio * l_HIO.m004;
            mpMorf->setPlaySpeed(playSpeed >= l_HIO.m008 ? playSpeed : l_HIO.m008);
        }
    }

    g_env_light.settingTevStruct(TEV_TYPE_ACTOR, &current.pos, &tevStr);
    return TRUE;
}

/* 00004264-00004560       .text drawDebug__6daGy_cFv */
void daGy_c::drawDebug() {
    // Debug-only visualization (only enabled through the HIO debug flag l_HIO.m094).
    // TODO(pc): not decompiled; draws collision/target debug spheres on GameCube.
}

/* 00004560-000046C8       .text _draw__6daGy_cFv */
bool daGy_c::_draw() {
    if (l_HIO.m094) {
        drawDebug();
    }

    if (m4E4 <= l_HIO.m0A0 && mD15 != 5) {
        return TRUE;
    }
    if (l_HIO.m096) {
        return TRUE;
    }

    J3DModel* model = mpMorf->getModel();
    g_env_light.setLightTevColorType(model, &tevStr);

    if (mEnemyIce.mFreezeTimer > 20) {
        dMat_control_c::iceEntryDL(mpMorf, -1, &mInvisModel);
        return TRUE;
    }

    mpMorf->entryDL();
    dSnap_RegistFig(DSNAP_TYPE_UNKBC, this, 1.0f, 1.0f, 1.0f);

    cXyz shadowPos(current.pos.x, 150.0f + current.pos.y, current.pos.z);
    mShadowId = dComIfGd_setShadow(
        mShadowId, 0, model, &shadowPos, 800.0f, 40.0f,
        current.pos.y, mAcch.GetGroundH(), mAcch.m_gnd, &tevStr,
        0, 1.0f, dDlst_shadowControl_c::getSimpleTex()
    );
    return TRUE;
}

/* 000046C8-00004920       .text createInit__6daGy_cFv */
void daGy_c::createInit() {
    mCF8 = ZeroQuat;
    gbaName = 0x1D;
    scale.setall(l_HIO.m090);
    m4FC = -1;
    m500 = -1;
    mEnemyIce.mpActor = this;
    mEnemyIce.m00C = 1;
    mEnemyIce.mWallRadius = 0.0f;
    mEnemyIce.mCylHeight = 0.0f;

    itemTableIdx = dComIfGp_CharTbl()->GetNameIndex("GyCtrl", 0);
    attention_info.flags = fopAc_Attn_LOCKON_BATTLE_e;
    attention_info.distances[fopAc_Attn_TYPE_BATTLE_e] = 0x22;

    mD15 = 1;
    m918 = l_HIO.m174;
    m8EC = -1;
    m8F0 = 120;
    m4E4 = l_HIO.m0A0;
    modeDiveInit();
    mTargetPos = current.pos;

    for (int i = 0; i < mpMorf->getModel()->getModelData()->getJointNum(); i++) {}

    setMtx();
    mpMorf->calc();
    g_env_light.settingTevStruct(TEV_TYPE_ACTOR, &current.pos, &tevStr);

    mAcchCir.SetWall(30.0f, 30.0f);
    mAcch.Set(&current.pos, &old.pos, this, 1, &mAcchCir, &speed);
    mAcch.SetWallNone();
    mAcch.SetRoofNone();
    gravity = -2.5f;
    fopAcM_posMoveF(this, NULL);

    fopAcM_SetMtx(this, mpMorf->getModel()->getBaseTRMtx());

    mStts.Init(100, 100, this);
    mBodySph.Set(l_sph_src);
    mBodySph.SetStts(&mStts);
    mCps.Set(l_cps_src);
    mCps.SetStts(&mStts);
    mHeadSph.Set(l_sph_head_src);
    mHeadSph.SetStts(&mStts);

    max_health = 4;
    health = max_health;

    createWave();
}

/* 00004920-00004A80       .text _create__6daGy_cFv */
cPhs_State daGy_c::_create() {
    fopAcM_ct(this, daGy_c);

    cPhs_State phase_state = dComIfG_resLoad(&mPhs, m_arc_name);
    if (phase_state != cPhs_COMPLEATE_e) {
        return phase_state;
    }

    // Gyorgs only start appearing once the player has the Boomerang.
    if (!dComIfGs_checkGetItem(dItemNo_BOOMERANG_e)) {
        return cPhs_ERROR_e;
    }

    if (parentActorID == fpcM_ERROR_PROCESS_ID_e) {
        return cPhs_ERROR_e;
    }
    fopAc_ac_c* parent;
    if (!fopAcM_SearchByID(parentActorID, &parent)) {
        return cPhs_ERROR_e;
    }
    if (parent == NULL) {
        return cPhs_ERROR_e;
    }
    if (!fopAc_IsActor(parent) || (fpcM_GetName(parent) != fpcNm_GY_CTRL_e && fpcM_GetName(parent) != fpcNm_GY_CTRLB_e)) {
        return cPhs_ERROR_e;
    }

    mpCtrl = (daGy_Ctrl_c*)parent;
    m2AC = mpCtrl->m31C;
    mpCtrl->m31C++;
    if (fpcM_GetName(parent) == fpcNm_GY_CTRL_e) {
        fopAcM_setStageLayer(this);
    }

    if (!fopAcM_entrySolidHeap(this, createHeap_CB, m_heapsize)) {
        return cPhs_ERROR_e;
    }
    createInit();

    return phase_state;
}

/* 00005A80-00005AD4       .text _delete__6daGy_cFv */
bool daGy_c::_delete() {
    dComIfG_resDelete(&mPhs, m_arc_name);
    mD7C.remove();
    mD18.remove();
    mDE0.remove();
    return TRUE;
}

/* 00005AD4-00005AF4       .text daGyCreate__FPv */
static cPhs_State daGyCreate(void* i_this) {
    return ((daGy_c*)i_this)->_create();
}

/* 00005AF4-00005B18       .text daGyDelete__FPv */
static BOOL daGyDelete(void* i_this) {
    return ((daGy_c*)i_this)->_delete();
}

/* 00005B18-00005B3C       .text daGyExecute__FPv */
static BOOL daGyExecute(void* i_this) {
    return ((daGy_c*)i_this)->_execute();
}

/* 00005B3C-00005B60       .text daGyDraw__FPv */
static BOOL daGyDraw(void* i_this) {
    return ((daGy_c*)i_this)->_draw();
}

/* 00005B60-00005B68       .text daGyIsDelete__FPv */
static BOOL daGyIsDelete(void*) {
    return TRUE;
}

static actor_method_class daGyMethodTable = {
    (process_method_func)daGyCreate,
    (process_method_func)daGyDelete,
    (process_method_func)daGyExecute,
    (process_method_func)daGyIsDelete,
    (process_method_func)daGyDraw,
};

actor_process_profile_definition g_profile_GY = {
    /* Layer ID     */ fpcLy_CURRENT_e,
    /* List ID      */ 0x0007,
    /* List Prio    */ fpcPi_CURRENT_e,
    /* Proc Name    */ fpcNm_GY_e,
    /* Proc SubMtd  */ &g_fpcLf_Method.base,
    /* Size         */ sizeof(daGy_c),
    /* Size Other   */ 0,
    /* Parameters   */ 0,
    /* Leaf SubMtd  */ &g_fopAc_Method.base,
    /* Draw Prio    */ fpcDwPi_GY_e,
    /* Actor SubMtd */ &daGyMethodTable,
    /* Status       */ fopAcStts_UNK40000_e,
    /* Group        */ fopAc_ENEMY_e,
    /* Cull Type    */ fopAc_CULLBOX_4_e,
};
