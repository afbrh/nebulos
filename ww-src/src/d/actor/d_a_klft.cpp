/**
 * d_a_klft.cpp
 * Object - Forbidden Woods - Lift (moving wooden platform)
 */

#include "d/dolzel_rel.h" // IWYU pragma: keep
#include "d/actor/d_a_klft.h"
#include "m_Do/m_Do_ext.h"
#include "m_Do/m_Do_mtx.h"
#include "m_Do/m_Do_audio.h"
#include "m_Do/m_Do_controller_pad.h"
#include "d/d_cc_d.h"
#include "d/d_bg_s_movebg_actor.h"
#include "d/d_cc_uty.h"
#include "d/d_com_inf_game.h"
#include "d/d_kankyo_wether.h"
#include "d/d_path.h"
#include "d/d_s_play.h"
#include "JAZelAudio/JAZelAudio_SE.h"
#include "res/Object/Klft.h"

static cXyz* wind_vec;
static s16 wy;
static f32* wp;

/* 00000078-00000374       .text ride_call_back__FP4dBgWP10fopAc_ac_cP10fopAc_ac_c */
static void ride_call_back(dBgW*, fopAc_ac_c* a_this, fopAc_ac_c* rider) {
    klft_class* i_this = (klft_class*)a_this;
    cXyz delta;
    cXyz curPos;
    cXyz oldPos;

    cMtx_YrotS(*calc_mtx, -a_this->current.angle.y);
    delta = rider->current.pos - i_this->mRideCenter;
    MtxPosition(&delta, &curPos);
    delta = rider->old.pos - i_this->mRideCenter;
    MtxPosition(&delta, &oldPos);

    if (fopAcM_GetName(rider) == fpcNm_PLAYER_e) {
        i_this->mPlayerRideTimer = 10;
    }
    i_this->mSinkYTarget = -50.0f;

    f32 dist = curPos.x * curPos.x + curPos.z * curPos.z;
    if (dist > 0.0f) {
        dist = std::sqrtf(dist);
    }
    cLib_addCalcAngleS2(&i_this->mRideAngleX, ((30.0f + REG0_F(0)) / a_this->scale.z) * dist, 10, 0x800);
    cLib_addCalcAngleS2(&i_this->mRideAngleY, cM_atan2s(curPos.x, curPos.z), 2, 0x2000);

    if (std::fabsf(g_mDoCPd_cpadInfo[0].mMainStickPosX) + std::fabsf(g_mDoCPd_cpadInfo[0].mMainStickPosY) > 0.1f ||
        std::fabsf(i_this->mPathSpeed) > 0.0001f)
    {
        f32 v = (100.0f + REG0_F(4)) * std::fabsf(curPos.z - oldPos.z);
        if (v > 200.0f + REG0_F(6)) {
            i_this->mTiltTarget.x = v;
        }
        v = (100.0f + REG0_F(4)) * std::fabsf(curPos.x - oldPos.x);
        if (v > 200.0f + REG0_F(6)) {
            i_this->mTiltTarget.z = v;
        }
        v = (2.0f + REG0_F(8)) * std::fabsf(curPos.x - oldPos.x);
        if (v > 10.0f && i_this->mSwayAmp.x < v) {
            i_this->mSwayAmpTarget.x = v;
        }
        v = (2.0f + REG0_F(8)) * std::fabsf(curPos.z - oldPos.z);
        if (v > 10.0f && i_this->mSwayAmp.z < v) {
            i_this->mSwayAmpTarget.z = v;
        }
    }
}

/* 000003B0-0000046C       .text nodeCallBack_main__FP7J3DNodei */
static BOOL nodeCallBack_main(J3DNode* node, int calcTiming) {
    if (calcTiming == J3DNodeCBCalcTiming_In) {
        J3DJoint* joint = (J3DJoint*)node;
        s32 jntNo = joint->getJntNo();
        J3DModel* model = j3dSys.getModel();
        klft_class* i_this = (klft_class*)model->getUserArea();
        if (i_this != NULL && jntNo == LIFT_00_JNT_POLYSURFACE38_e) {
            MTXCopy(model->getAnmMtx(jntNo), *calc_mtx);
            cMtx_XrotM(*calc_mtx, i_this->mWheelRot);
            model->setAnmMtx(jntNo, *calc_mtx);
            MTXCopy(*calc_mtx, J3DSys::mCurrentMtx);
        }
    }
    return TRUE;
}

/* 0000046C-00000520       .text nodeCallBack__FP7J3DNodei */
static BOOL nodeCallBack(J3DNode* node, int calcTiming) {
    if (calcTiming == J3DNodeCBCalcTiming_In) {
        J3DJoint* joint = (J3DJoint*)node;
        s32 jntNo = joint->getJntNo();
        J3DModel* model = j3dSys.getModel();
        klft_class* i_this = (klft_class*)model->getUserArea();
        if (i_this != NULL) {
            MTXCopy(model->getAnmMtx(jntNo), *calc_mtx);
            cMtx_YrotM(*calc_mtx, i_this->mFanRot);
            model->setAnmMtx(jntNo, *calc_mtx);
            MTXCopy(*calc_mtx, J3DSys::mCurrentMtx);
        }
    }
    return TRUE;
}

/* 00000520-000005A0       .text himo_Draw__FP10klft_class */
void himo_Draw(klft_class* i_this) {
    static const GXColor l_color = {0x96, 0x96, 0x96, 0xFF};
    GXColor color = l_color;
    i_this->mLineMat.update(20, color, &i_this->tevStr);
    dComIfGd_set3DlineMat(&i_this->mLineMat);
}

/* 000005A0-00000688       .text daKlft_Draw__FP10klft_class */
static BOOL daKlft_Draw(klft_class* i_this) {
    g_env_light.settingTevStruct(TEV_TYPE_BG0, &i_this->current.pos, &i_this->tevStr);
    g_env_light.setLightTevColorType(i_this->mpModel, &i_this->tevStr);
    dComIfGd_setListBG();
    mDoExt_modelUpdateDL(i_this->mpModel);
    dComIfGd_setList();
    himo_Draw(i_this);
    for (int i = 0; i < 2; i++) {
        g_env_light.setLightTevColorType(i_this->mpFanMorf[i]->getModel(), &i_this->tevStr);
        i_this->mpFanMorf[i]->updateDL();
    }
    return TRUE;
}

/* 00000688-00000F24       .text klft_move__FP10klft_class */
void klft_move(klft_class* i_this) {
    fopAc_ac_c* a_this = i_this;
    fopAc_ac_c* player = dComIfGp_getPlayer(0);
    s16 windAngle;
    f32 windScale;
    f32 speedStep;
    cXyz local;
    cXyz world;

    i_this->mTimer++;
    if (i_this->mPlayerRideTimer != 0) {
        windAngle = player->shape_angle.y;
        windScale = 1.0f;
    } else {
        windAngle = player->shape_angle.y + 0x8000;
        windScale = 0.5f;
    }
    speedStep = 0.01f;

    if (i_this->mUtiwaSph.ChkTgHit() || i_this->mFanSph[0].ChkTgHit() || i_this->mFanSph[1].ChkTgHit()) {
        if (i_this->mUtiwaSph.ChkTgHit()) {
            cMtx_YrotS(*calc_mtx, windAngle - a_this->current.angle.y);
            local.z = (0.5f + REG0_F(13)) * windScale;
        } else {
            if (i_this->mFanSph[0].ChkTgHit()) {
                cMtx_YrotS(*calc_mtx, -0x8000);
            } else {
                cMtx_YrotS(*calc_mtx, 0);
            }
            local.z = (0.85f + REG0_F(16)) * windScale;
            speedStep = 0.1f;
        }
        local.x = 0.0f;
        local.y = 0.0f;
        MtxPosition(&local, &world);
        i_this->mPathSpeedTarget = world.z;

        local.x = (500.0f + REG0_F(15)) * windScale;
        local.y = 0.0f;
        local.z = 0.0f;
        MtxPosition(&local, &i_this->mTiltTarget);
        i_this->mWindTimer = REG0_S(5) + 60;

        cMtx_YrotS(*calc_mtx, windAngle);
        local.x = 0.0f;
        local.y = 0.0f;
        local.z = (20.0f + REG0_F(16)) * windScale;
        MtxPosition(&local, &i_this->mSwayAmpTarget);
    }

    if (i_this->mWindTimer == 40) {
        mDoAud_seStart(JA_SE_OBJ_KASSHA_LIFT_SWING, &a_this->current.pos, 0, dComIfGp_getReverb(fopAcM_GetRoomNo(a_this)));
    }

    cLib_addCalc2(&i_this->mPathSpeed, i_this->mPathSpeedTarget, 1.0f, speedStep);
    cLib_addCalc0(&i_this->mPathSpeedTarget, 1.0f, 0.001f + REG0_F(14));
    i_this->mPathRatio += i_this->mPathSpeed;
    if (i_this->mPathRatio > 80.0f) {
        i_this->mPathRatio = 80.0f;
        i_this->mPathSpeed = 0.0f;
    } else if (i_this->mPathRatio < 20.0f) {
        i_this->mPathRatio = 20.0f;
        i_this->mPathSpeed = 0.0f;
    }
    i_this->mWheelRot += (s16)(-2500.0f * i_this->mPathSpeed);

    f32 absSpeed = std::fabsf(i_this->mPathSpeed);
    if (absSpeed > 0.01f) {
        u32 vol = (u32)((500.0f + REG0_F(0)) * absSpeed);
        if (vol > 100) {
            vol = 100;
        }
        for (int i = 0; i < 2; i++) {
            mDoAud_seStart(JA_SE_OBJ_KM_WINDMILL, &i_this->mFanPos[i], vol, dComIfGp_getReverb(fopAcM_GetRoomNo(a_this)));
        }
        i_this->mMoveSeCounter += std::fabsf(i_this->mPathSpeed);
        f32 threshold = 3.0f + REG0_F(1);
        if (i_this->mMoveSeCounter > threshold) {
            i_this->mMoveSeCounter -= threshold;
            mDoAud_seStart(JA_SE_OBJ_KASSHA_LIFT_MOVE, &a_this->current.pos, vol, dComIfGp_getReverb(fopAcM_GetRoomNo(a_this)));
        }
    }

    for (int i = 0; i < 2; i++) {
        if (i_this->mFanCyl[i].ChkTgHit()) {
            def_se_set(a_this, i_this->mFanCyl[i].GetTgHitObj(), 0xB);
        }
    }

    cLib_addCalcAngleS2(&i_this->mRideAngleX, 0, 10, 0x200);
    cLib_addCalcAngleS2(&a_this->current.angle.x, 0, 10, 0x200);
    cLib_addCalcAngleS2(&a_this->current.angle.z, 0, 10, 0x200);

    i_this->mTiltAngle.x = i_this->mTilt.x * cM_ssin(i_this->mTimer * 1500);
    i_this->mTiltAngle.z = i_this->mTilt.z * cM_ssin(i_this->mTimer * 1300);

    f32 step;
    if (i_this->mWindTimer != 0) {
        step = 10.0f;
    } else if (std::fabsf(i_this->mTiltTarget.x) > 100.0f + REG0_F(2)) {
        step = 10.0f + REG0_F(4);
    } else {
        step = 2.0f + REG0_F(3);
    }
    cLib_addCalc2(&i_this->mTilt.x, i_this->mTiltTarget.x, 1.0f, step);

    if (i_this->mWindTimer != 0) {
        step = 40.0f;
    } else if (std::fabsf(i_this->mTiltTarget.z) > 100.0f + REG0_F(2)) {
        step = 10.0f + REG0_F(4);
    } else {
        step = 2.0f + REG0_F(3);
    }
    cLib_addCalc2(&i_this->mTilt.z, i_this->mTiltTarget.z, 1.0f, step);

    if (i_this->mWindTimer == 0) {
        i_this->mTiltTarget.z = 0.0f;
        i_this->mTiltTarget.x = 0.0f;
    }

    f32 pathSin = cM_ssin(cM_rad2s(M_PI * (0.01f * i_this->mPathRatio)));
    i_this->mSwayOffset.x = pathSin * (i_this->mSwayAmp.x * cM_ssin(i_this->mTimer * 750));
    i_this->mSwayOffset.z = pathSin * (i_this->mSwayAmp.z * cM_ssin(i_this->mTimer * 900));
    i_this->mSwayOffset.y = pathSin * ((1.0f + REG0_F(1)) * ((i_this->mSwayAmp.x + i_this->mSwayAmp.z) * cM_ssin(i_this->mTimer * 1500)));

    if (i_this->mWindTimer != 0) {
        step = 10.0f;
    } else if (std::fabsf(i_this->mSwayAmpTarget.x) > 10.0f) {
        step = 1.2f;
    } else {
        step = 0.25f;
    }
    cLib_addCalc2(&i_this->mSwayAmp.x, i_this->mSwayAmpTarget.x, 1.0f, step);

    if (i_this->mWindTimer != 0) {
        step = 10.0f;
    } else if (std::fabsf(i_this->mSwayAmpTarget.z) > 10.0f) {
        step = 1.2f;
    } else {
        step = 0.25f;
    }
    cLib_addCalc2(&i_this->mSwayAmp.z, i_this->mSwayAmpTarget.z, 1.0f, step);

    if (i_this->mWindTimer == 0) {
        i_this->mSwayAmpTarget.x = 0.0f;
        i_this->mSwayAmpTarget.z = 0.0f;
    }

    a_this->shape_angle = a_this->current.angle + i_this->mTiltAngle;

    a_this->home.pos = i_this->mPathPos[0] + (i_this->mPathDir * i_this->mPathRatio) * 0.01f;
    a_this->home.pos.y += (-100.0f + REG0_F(2)) + pathSin * ((-100.0f + i_this->mSinkY) + REG0_F(0));
    cLib_addCalc2(&i_this->mSinkY, i_this->mSinkYTarget, 0.1f, 5.0f);
    i_this->mSinkYTarget = 0.0f;

    a_this->current.pos = a_this->home.pos + i_this->mSwayOffset;
}

/* 00000F24-00001140       .text himo_move__FP10klft_class */
void himo_move(klft_class* i_this) {
    cXyz* pos = i_this->mLineMat.getPos(0);
    u8* size = i_this->mLineMat.getSize(0);
    cXyz d0 = i_this->current.pos - i_this->mPathPos[0];
    cXyz d1 = i_this->current.pos - i_this->mPathPos[1];
    d0.y -= 25.0f;
    d1.y -= 25.0f;

    for (int i = 0; i < 20; i++, pos++, size++) {
        f32 t;
        if (i < 10) {
            t = i / 9.0f;
            *pos = i_this->mPathPos[0] + d0 * t;
        } else {
            t = (19 - i) / 9.0f;
            *pos = i_this->mPathPos[1] + d1 * t;
        }
        pos->y += (-20.0f + REG0_F(7)) * cM_ssin(cM_rad2s(M_PI * t));
        *size = 8;
    }
}

/* 00001140-00001444       .text daKlft_Execute__FP10klft_class */
static BOOL daKlft_Execute(klft_class* i_this) {
    fopAc_ac_c* a_this = i_this;

    if (i_this->mWindTimer != 0) {
        i_this->mWindTimer--;
    }
    if (i_this->mPlayerRideTimer != 0) {
        i_this->mPlayerRideTimer--;
    }

    wind_vec = dKyw_get_wind_vec();
    wy = cM_atan2s(wind_vec->x, wind_vec->z);
    wp = dKyw_get_wind_power();

    klft_move(i_this);
    himo_move(i_this);

    MtxTrans(a_this->current.pos.x, a_this->current.pos.y, a_this->current.pos.z, false);
    cMtx_YrotM(*calc_mtx, a_this->shape_angle.y);
    cMtx_YrotM(*calc_mtx, i_this->mRideAngleY);
    cMtx_XrotM(*calc_mtx, i_this->mRideAngleX);
    cMtx_YrotM(*calc_mtx, -i_this->mRideAngleY);
    cMtx_XrotM(*calc_mtx, a_this->shape_angle.x);
    cMtx_ZrotM(*calc_mtx, a_this->shape_angle.z);
    i_this->mpModel->setBaseTRMtx(*calc_mtx);
    MTXCopy(*calc_mtx, i_this->mBgMtx);

    MtxTrans(0.0f, REG0_F(7) - 400.0f, 0.0f, true);
    cXyz zero(0.0f, 0.0f, 0.0f);
    MtxPosition(&zero, &i_this->mRideCenter);

    i_this->mStts.Move();
    i_this->mUtiwaSph.SetC(i_this->mRideCenter);
    dComIfG_Ccsp()->Set(&i_this->mUtiwaSph);

    for (int i = 0; i < 2; i++) {
        cXyz center = i_this->mFanPos[i];
        center.y += 35.0f + REG0_F(11);
        i_this->mFanSph[i].SetC(center);
        dComIfG_Ccsp()->Set(&i_this->mFanSph[i]);
        i_this->mFanCyl[i].SetC(center);
        dComIfG_Ccsp()->Set(&i_this->mFanCyl[i]);
    }

    i_this->pm_bgw->Move();

    i_this->mFanRot += (s16)(i_this->mPathSpeed * (8000.0f + REG0_F(8)));
    for (int i = 0; i < 2; i++) {
        MtxTrans(i_this->mFanPos[i].x, i_this->mFanPos[i].y, i_this->mFanPos[i].z, false);
        i_this->mpFanMorf[i]->getModel()->setBaseTRMtx(*calc_mtx);
    }
    return TRUE;
}

/* 00001444-0000144C       .text daKlft_IsDelete__FP10klft_class */
static BOOL daKlft_IsDelete(klft_class*) {
    return TRUE;
}

/* 0000144C-00001520       .text daKlft_Delete__FP10klft_class */
static BOOL daKlft_Delete(klft_class* i_this) {
    fopAc_ac_c* a_this = i_this;
    dComIfG_resDelete(&i_this->mPhase, "Klft");
    if (a_this->heap != NULL) {
        dComIfG_Bgsp()->Release(i_this->pm_bgw);
    }
    if (i_this->mSwitchNo != 0) {
        if (i_this->mPathRatio >= 50.0f) {
            dComIfGs_onSwitch(i_this->mSwitchNo, fopAcM_GetRoomNo(a_this));
        } else {
            dComIfGs_offSwitch(i_this->mSwitchNo, fopAcM_GetRoomNo(a_this));
        }
    }
    mDoAud_seDeleteObject(&i_this->mFanPos[0]);
    mDoAud_seDeleteObject(&i_this->mFanPos[1]);
    return TRUE;
}

/* 00001520-000017C4       .text CallbackCreateHeap__FP10fopAc_ac_c */
static BOOL CallbackCreateHeap(fopAc_ac_c* a_this) {
    klft_class* actor = (klft_class*)a_this;

    J3DModelData* modelData = (J3DModelData*)dComIfG_getObjectRes("Klft", dRes_INDEX_KLFT_BDL_LIFT_00_e);
    actor->mpModel = mDoExt_J3DModel__create(modelData, 0, 0x11020203);
    if (actor->mpModel == NULL) {
        return FALSE;
    }
    actor->mpModel->setUserArea((uintptr_t)actor);
    for (u16 i = 0; i < modelData->getJointNum(); i++) {
        if (i == LIFT_00_JNT_POLYSURFACE38_e) {
            modelData->getJointNodePointer(i)->setCallBack(nodeCallBack_main);
        }
    }

    actor->pm_bgw = JKR_NEW dBgW();
    JUT_ASSERT(835, actor->pm_bgw != 0);
    actor->pm_bgw->Set((cBgD_t*)dComIfG_getObjectRes("Klft", dRes_INDEX_KLFT_DZB_LIFT_00_e), cBgW::MOVE_BG_e, &actor->mBgMtx);
    actor->pm_bgw->SetCrrFunc(dBgS_MoveBGProc_Typical);
    actor->pm_bgw->SetRideCallback(ride_call_back);

    if (!actor->mLineMat.init(1, 20, (ResTIMG*)dComIfG_getObjectRes("Klft", dRes_INDEX_KLFT_BTI_K_ROPE_01_e), TRUE)) {
        return FALSE;
    }

    for (int i = 0; i < 2; i++) {
        actor->mpFanMorf[i] = JKR_NEW mDoExt_McaMorf(
            (J3DModelData*)dComIfG_getObjectRes("Klft", dRes_INDEX_KLFT_BDL_VPBOT_00_e),
            NULL, NULL, NULL,
            J3DFrameCtrl::EMode_LOOP, 1.0f, 0, -1, 0,
            NULL,
            0,
            0x11020203
        );
#if TARGET_PC
        if (actor->mpFanMorf[i] == NULL || actor->mpFanMorf[i]->getModel() == NULL) {
            return FALSE;
        }
#endif
        J3DModel* model = actor->mpFanMorf[i]->getModel();
        model->setUserArea((uintptr_t)actor);
        for (u16 j = 0; j < model->getModelData()->getJointNum(); j++) {
            if (j == VPBOT_00_JNT_KAITEN_e) {
                model->getModelData()->getJointNodePointer(j)->setCallBack(nodeCallBack);
            }
        }
    }
    return TRUE;
}

/* 000017C4-00001C78       .text daKlft_Create__FP10fopAc_ac_c */
static cPhs_State daKlft_Create(fopAc_ac_c* a_this) {
    static dCcD_SrcSph utiwa_sph_src = {
        // dCcD_SrcGObjInf
        {
            /* Flags             */ 0,
            /* SrcObjAt  Type    */ 0,
            /* SrcObjAt  Atp     */ 0,
            /* SrcObjAt  SPrm    */ cCcD_AtSPrm_Set_e | cCcD_AtSPrm_VsPlayer_e,
            /* SrcObjTg  Type    */ AT_TYPE_WIND,
            /* SrcObjTg  SPrm    */ cCcD_TgSPrm_Set_e | cCcD_TgSPrm_IsEnemy_e,
            /* SrcObjCo  SPrm    */ 0,
            /* SrcGObjAt Se      */ 0,
            /* SrcGObjAt HitMark */ dCcG_AtHitMark_None_e,
            /* SrcGObjAt Spl     */ dCcG_At_Spl_UNK0,
            /* SrcGObjAt Mtrl    */ 0,
            /* SrcGObjAt SPrm    */ 0,
            /* SrcGObjTg Se      */ 0,
            /* SrcGObjTg HitMark */ 0,
            /* SrcGObjTg Spl     */ dCcG_Tg_Spl_UNK0,
            /* SrcGObjTg Mtrl    */ 0,
            /* SrcGObjTg SPrm    */ dCcG_TgSPrm_NoConHit_e,
            /* SrcGObjCo SPrm    */ 0,
        },
        // cM3dGSphS
        {{
            /* Center */ {0.0f, 0.0f, 0.0f},
            /* Radius */ 250.0f,
        }},
    };
    static dCcD_SrcCyl p_co_cyl_src = {
        // dCcD_SrcGObjInf
        {
            /* Flags             */ 0,
            /* SrcObjAt  Type    */ 0,
            /* SrcObjAt  Atp     */ 0,
            /* SrcObjAt  SPrm    */ 0,
            /* SrcObjTg  Type    */ AT_TYPE_ALL & ~AT_TYPE_WATER & ~AT_TYPE_UNK20000 & ~AT_TYPE_WIND & ~AT_TYPE_UNK400000 & ~AT_TYPE_LIGHT,
            /* SrcObjTg  SPrm    */ cCcD_TgSPrm_Set_e | cCcD_TgSPrm_GrpAll_e,
            /* SrcObjCo  SPrm    */ cCcD_CoSPrm_Set_e | cCcD_CoSPrm_IsOther_e | cCcD_CoSPrm_VsGrpAll_e,
            /* SrcGObjAt Se      */ 0,
            /* SrcGObjAt HitMark */ dCcG_AtHitMark_None_e,
            /* SrcGObjAt Spl     */ dCcG_At_Spl_UNK0,
            /* SrcGObjAt Mtrl    */ 0,
            /* SrcGObjAt SPrm    */ 0,
            /* SrcGObjTg Se      */ dCcG_SE_UNK6,
            /* SrcGObjTg HitMark */ 0,
            /* SrcGObjTg Spl     */ dCcG_Tg_Spl_UNK0,
            /* SrcGObjTg Mtrl    */ 0,
            /* SrcGObjTg SPrm    */ dCcG_TgSPrm_Shield_e,
            /* SrcGObjCo SPrm    */ 0,
        },
        // cM3dGCylS
        {{
            /* Center */ {0.0f, 0.0f, 0.0f},
            /* Radius */ 40.0f,
            /* Height */ 60.0f,
        }},
    };

    klft_class* i_this = (klft_class*)a_this;
    fopAcM_ct(a_this, klft_class);

    cPhs_State rt = dComIfG_resLoad(&i_this->mPhase, "Klft");
    if (rt == cPhs_COMPLEATE_e) {
        i_this->mType = fopAcM_GetParam(a_this) & 0xFF;
        u8 pathNo = (fopAcM_GetParam(a_this) >> 16) & 0xFF;
        i_this->mSwitchNo = a_this->current.angle.z;
        a_this->current.angle.z = 0;
        if (i_this->mSwitchNo == 0xFF) {
            i_this->mSwitchNo = 0;
        }
        if (i_this->mSwitchNo != 0) {
            if (dComIfGs_isSwitch(i_this->mSwitchNo, fopAcM_GetRoomNo(a_this))) {
                i_this->mPathRatio = 80.0f;
            } else {
                i_this->mPathRatio = 20.0f;
            }
        }
        if (i_this->mType == 0xFF) {
            i_this->mType = 0;
        }

        if (!fopAcM_entrySolidHeap(a_this, CallbackCreateHeap, 0x10000)) {
            return cPhs_ERROR_e;
        }
        if (i_this->pm_bgw != NULL && dComIfG_Bgsp()->Regist(i_this->pm_bgw, a_this)) {
            return cPhs_ERROR_e;
        }
        if (pathNo == 0xFF) {
            return cPhs_ERROR_e;
        }

        dPath* path = dPath_GetRoomPath(pathNo, fopAcM_GetRoomNo(a_this));
        if (path == NULL) {
            return cPhs_ERROR_e;
        }
        dPnt* pnt = &path->m_points[0];
        i_this->mPathPos[0].set(pnt[0].m_position.x, pnt[0].m_position.y, pnt[0].m_position.z);
        i_this->mPathPos[1].set(pnt[1].m_position.x, pnt[1].m_position.y, pnt[1].m_position.z);
        cXyz dir = i_this->mPathPos[1] - i_this->mPathPos[0];
        a_this->home.angle.y = cM_atan2s(dir.x, dir.z) + 0x8000;
        a_this->current.angle.y = cM_atan2s(dir.x, dir.z) + 0x8000;
        i_this->mPathDir = dir;
        i_this->mFanPos[0].set(pnt[2].m_position.x, pnt[2].m_position.y, pnt[2].m_position.z);
        i_this->mFanPos[1].set(pnt[3].m_position.x, pnt[3].m_position.y, pnt[3].m_position.z);

        switch (i_this->mType) {
        case 1:
            a_this->scale.x = a_this->scale.z = 0.9f;
            break;
        case 2:
            a_this->scale.x = a_this->scale.z = 0.8f;
            break;
        case 3:
            a_this->scale.x = a_this->scale.z = 0.7f;
            break;
        default:
            a_this->scale.z = a_this->scale.x = 1.0f;
            break;
        }
        a_this->scale.y = 1.0f;
        i_this->mpModel->setBaseScale(a_this->scale);

        i_this->mStts.Init(0xFF, 0xFF, a_this);
        i_this->mUtiwaSph.Set(utiwa_sph_src);
        i_this->mUtiwaSph.SetStts(&i_this->mStts);
        for (int i = 0; i < 2; i++) {
            i_this->mFanSph[i].Set(utiwa_sph_src);
            i_this->mFanSph[i].SetStts(&i_this->mStts);
            i_this->mFanSph[i].SetR(130.0f + REG0_F(11));
            i_this->mFanCyl[i].Set(p_co_cyl_src);
            i_this->mFanCyl[i].SetStts(&i_this->mStts);
        }

        daKlft_Execute(i_this);
    }
    return rt;
}

static actor_method_class l_daKlft_Method = {
    (process_method_func)daKlft_Create,
    (process_method_func)daKlft_Delete,
    (process_method_func)daKlft_Execute,
    (process_method_func)daKlft_IsDelete,
    (process_method_func)daKlft_Draw,
};

actor_process_profile_definition g_profile_KLFT = {
    /* Layer ID     */ fpcLy_CURRENT_e,
    /* List ID      */ 0x0003,
    /* List Prio    */ fpcPi_CURRENT_e,
    /* Proc Name    */ fpcNm_KLFT_e,
    /* Proc SubMtd  */ &g_fpcLf_Method.base,
    /* Size         */ sizeof(klft_class),
    /* Size Other   */ 0,
    /* Parameters   */ 0,
    /* Leaf SubMtd  */ &g_fopAc_Method.base,
    /* Draw Prio    */ fpcDwPi_KLFT_e,
    /* Actor SubMtd */ &l_daKlft_Method,
    /* Status       */ fopAcStts_UNK40000_e,
    /* Group        */ fopAc_ACTOR_e,
    /* Cull Type    */ fopAc_CULLBOX_CUSTOM_e,
};
