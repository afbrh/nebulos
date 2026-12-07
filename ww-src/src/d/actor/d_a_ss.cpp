/**
 * d_a_ss.cpp
 * Object - Thorny vine core (the eye that grows and controls the vines around it)
 */

#include "d/dolzel_rel.h" // IWYU pragma: keep
#include "d/actor/d_a_ss.h"
#include "m_Do/m_Do_ext.h"
#include "m_Do/m_Do_mtx.h"
#include "d/d_cc_d.h"
#include "d/d_cc_uty.h"
#include "d/d_com_inf_game.h"
#include "d/d_bg_s_lin_chk.h"
#include "d/d_bg_s_gnd_chk.h"
#include "d/d_kankyo.h"
#include "d/d_s_play.h"
#include "f_op/f_op_actor_mng.h"
#include "res/Object/Ss.h"

static GXColor col;
static cXyz non_pos;

/* 000000EC-000001DC       .text nodeCallBack__FP7J3DNodei */
static BOOL nodeCallBack(J3DNode* node, int calcTiming) {
    if (calcTiming == J3DNodeCBCalcTiming_In) {
        J3DJoint* joint = (J3DJoint*)node;
        s32 jntNo = joint->getJntNo();
        J3DModel* model = j3dSys.getModel();
        ss_class* i_this = (ss_class*)model->getUserArea();
        if (i_this != NULL && jntNo == SW_JNT_EYE_e) {
            MTXCopy(model->getAnmMtx(jntNo), *calc_mtx);
            if (i_this->mType != 0) {
                cMtx_XrotM(*calc_mtx, 0x4000);
            }
            cMtx_YrotM(*calc_mtx, i_this->mEyeRotY);
            cMtx_XrotM(*calc_mtx, i_this->mEyeRotX);
            model->setAnmMtx(jntNo, *calc_mtx);
            MTXCopy(*calc_mtx, J3DSys::mCurrentMtx);
        }
    }
    return TRUE;
}

/* 00000218-00000290       .text hand_draw__FP8ss_class */
static void hand_draw(ss_class* i_this) {
    i_this->mLineMat.update(20, col, &i_this->tevStr);
    dComIfGd_set3DlineMat(&i_this->mLineMat);
}

/* 00000290-00000308       .text daSs_Draw__FP8ss_class */
static BOOL daSs_Draw(ss_class* i_this) {
    g_env_light.settingTevStruct(TEV_TYPE_ACTOR, &i_this->eyePos, &i_this->tevStr);
    if (i_this->mMode < 50) {
        g_env_light.setLightTevColorType(i_this->mpMorf->getModel(), &i_this->tevStr);
        i_this->mpMorf->entryDL();
    }
    hand_draw(i_this);
    return TRUE;
}

/* 00000308-00000438       .text anm_init__FP8ss_classifUcfi */
static void anm_init(ss_class* i_this, int bckFileIdx, f32 morf, u8 loopMode, f32 speed, int soundFileIdx) {
    if (soundFileIdx >= 0) {
        // The original code loads the sound data from the "Bb" archive (copy-paste from d_a_bb).
        void* soundAnm = dComIfG_getObjectRes("Bb", soundFileIdx);
        J3DAnmTransform* bckAnm = (J3DAnmTransform*)dComIfG_getObjectRes("Ss", bckFileIdx);
        i_this->mpMorf->setAnm(bckAnm, loopMode, morf, speed, 0.0f, -1.0f, soundAnm);
    } else {
        J3DAnmTransform* bckAnm = (J3DAnmTransform*)dComIfG_getObjectRes("Ss", bckFileIdx);
        i_this->mpMorf->setAnm(bckAnm, loopMode, morf, speed, 0.0f, -1.0f, NULL);
    }
}

// Pushes a segment that landed on a wall/floor slightly away from where the line check started.
// (Inlined into hand_1_set and hand_1_set_2 in the original.)
static void seg_adjust(ss_s_s* seg, const cXyz& from, f32 dist) {
    cXyz delta = from - seg->mPos;
    MtxPush();
    cMtx_YrotS(*calc_mtx, cM_atan2s(delta.x, delta.z));
    cMtx_XrotM(*calc_mtx, -cM_atan2s(delta.y, std::sqrtf(delta.x * delta.x + delta.z * delta.z)));
    cXyz offs(0.0f, 0.0f, dist);
    cXyz out;
    MtxPosition(&offs, &out);
    VECAdd(&seg->mPos, &out, &seg->mPos);
    MtxPull();
}

/* 00000438-000008D0       .text hand_1_set__FP8ss_classP4ss_s */
static void hand_1_set(ss_class* i_this, ss_s* hand) {
    dBgS_LinChk linChk;
    ss_s_s* seg = hand->mSegs;
    cMtx_YrotS(*calc_mtx, hand->mAngle.y);
    cXyz step(0.0f, 0.0f, 30.0f + REG0_F(7) - 10.0f);
    cXyz pos = hand->mPos;
    cXyz end = hand->mPos;
    end.y = pos.y - (300.0f + REG0_F(6));
    s16 angle = 0;
    cXyz out;
    for (int i = 0; i < 20; i++, seg++) {
        seg->mSize = 0;
        linChk.Set(&pos, &end, i_this);
        if (dComIfG_Bgsp()->LineCross(&linChk)) {
            seg->mPos = linChk.GetCross();
            seg_adjust(seg, pos, 5.0f + REG8_F(8));
        }
        MtxPush();
        cMtx_YrotM(*calc_mtx, angle);
        angle += (s16)cM_rndFX(6000.0f);
        MtxPosition(&step, &out);
        MtxPull();
        VECAdd(&pos, &out, &pos);
        step.z += 2.0f + REG8_F(9);
    }
}

/* 00000D08-000011BC       .text hand_1_set_2__FP8ss_classP4ss_s */
static void hand_1_set_2(ss_class* i_this, ss_s* hand) {
    dBgS_LinChk linChk;
    ss_s_s* seg = hand->mSegs;
    cMtx_YrotS(*calc_mtx, hand->mAngle.y);
    cXyz step(0.0f, 0.0f, -250.0f + REG12_F(6));
    cXyz pos;
    MtxPosition(&step, &pos);
    VECAdd(&pos, &hand->mPos, &pos);
    cMtx_ZrotM(*calc_mtx, hand->mAngle.z);
    step.set(0.0f, 30.0f + REG12_F(7) - 10.0f, 0.0f);
    s16 angle = 0;
    cXyz out;
    for (int i = 0; i < 20; i++, seg++) {
        seg->mSize = 0;
        linChk.Set(&hand->mPos, &pos, i_this);
        if (dComIfG_Bgsp()->LineCross(&linChk)) {
            seg->mPos = linChk.GetCross();
            seg_adjust(seg, pos, -5.0f + REG12_F(8));
        }
        MtxPush();
        cMtx_ZrotM(*calc_mtx, angle);
        angle += (s16)cM_rndFX(6000.0f);
        MtxPosition(&step, &out);
        MtxPull();
        VECAdd(&pos, &out, &pos);
        step.y += 2.0f + REG12_F(9);
    }
}

/* 000011BC-0000152C       .text hand_1_move__FP8ss_classP4ss_s */
static void hand_1_move(ss_class* i_this, ss_s* hand) {
    ss_s_s* seg = hand->mSegs;
    s8 cnt = hand->mGrowCount;
    if ((i_this->mCounter & 3) == 0 && i_this->mMode < 50 && cnt < 20) {
        hand->mGrowCount++;
    }

    int sphIdx = 0;
    for (int i = 0; i < 20; i++, seg++) {
        if (i >= cnt - 1) {
            seg->mSize = 0;
        } else if (i == cnt - 2) {
            seg->mSize = 1;
        } else if (i == cnt - 3) {
            seg->mSize = 2;
        } else if (i == cnt - 4) {
            seg->mSize = 3;
        } else {
            seg->mSize = 4;
        }

        if (i_this->mMode < 50) {
            int t = i_this->mCounter & 3;
            if (i == t + 2 || i == t + 7 || i == t + 12 || i == t + 17) {
                hand->mSph[sphIdx].SetC(seg->mPos);
                dComIfG_Ccsp()->Set(&hand->mSph[sphIdx]);
                sphIdx++;
            }
        }
    }

    u8 hit = 0;
    CcAtInfo atInfo;
    atInfo.mpObj = NULL;
    for (int j = 0; j < 4; j++) {
        if (hand->mSph[j].ChkTgHit()) {
            atInfo.mpObj = hand->mSph[j].GetTgHitObj();
            if (atInfo.mpObj != NULL) {
                atInfo.mpActor = at_power_check(&atInfo);
                if (atInfo.mResultingAttackType == 5) {
                    hit = 2;
                } else if (atInfo.mpObj != NULL && atInfo.mpObj->ChkAtType(AT_TYPE_GRAPPLING_HOOK)) {
                    hit = 0;
                } else {
                    hit = 1;
                }
            }
            break;
        }
    }

    if (hit != 0 || i_this->mMode >= 50) {
        dComIfGs_onEventBit(0x2B20);
        hand->mMode = 2;
        hand->mPos = seg[-1].mPos;
        hand->mGroundOffset = 0.0f;
        if (hit != 0) {
            def_se_set(i_this, atInfo.mpObj, 0x21);
        }
        hand->mDropSpeed = 20.0f + REG8_F(3);
        hand->mWaveAmp = 0.0f;
        hand->mWavePhase = cM_rndF(65536.0f);
        hand->mWaveStep = 3000.0f + cM_rndF(3000.0f);
        hand->mSpinSpeed = cM_rndFX(2000.0f);
        cXyz vec;
        if (hit == 2) {
            hand->mBurning = 1;
            vec.y = 5.0f;
            vec.z = 5.0f;
            hand->mPullTimer = 2;
        } else {
            vec.y = 25.0f + REG8_F(12) + cM_rndF(7.0f);
            vec.z = 7.0f + REG8_F(13) + cM_rndF(5.0f);
            hand->mPullTimer = REG8_S(7) + 8;
        }
        vec.x = 0.0f;
        cMtx_YrotS(*calc_mtx, hand->mAngle.y);
        MtxPosition(&vec, &hand->mSpeed);
    }
}

/* 0000152C-00001D30       .text hand_1_cut__FP8ss_classP4ss_s */
static void hand_1_cut(ss_class* i_this, ss_s* hand) {
    cXyz segLen(0.0f, 0.0f, 15.0f + REG8_F(11));
    cXyz delta;

    if (hand->mPullTimer != 0) {
        hand->mPullTimer--;
        hand->mSegs[0].mPos = i_this->home.pos;
        for (int i = 1; i < 20; i++) {
            delta = hand->mSegs[i].mPos - hand->mSegs[i - 1].mPos;
            cMtx_YrotS(*calc_mtx, cM_atan2s(delta.x, delta.z));
            cMtx_XrotM(*calc_mtx, -cM_atan2s(delta.y, std::sqrtf(delta.x * delta.x + delta.z * delta.z)));
            MtxPosition(&segLen, &delta);
            hand->mSegs[i].mPos = hand->mSegs[i - 1].mPos + delta;
        }
    } else {
        cLib_addCalc2(&hand->mWaveAmp, 10.0f + REG8_F(15), 1.0f, 1.0f + REG8_F(16));
        hand->mWavePhase += 100;
    }

    hand->mSegs[19].mPos = hand->mPos;
    ss_s_s* seg = &hand->mSegs[18];
    dBgS_GndChk gndChk;
    cLib_addCalc2(&hand->mDropSpeed, -20.0f + REG8_F(2), 1.0f, 1.0f + REG8_F(4));

    cXyz wave;
    wave.y = 0.0f;
    cXyz waveOut;
    cXyz chkPos;
    for (int i = 18; i >= 0; i--, seg--) {
        chkPos.set(seg->mPos.x, seg->mPos.y + 50.0f, seg->mPos.z);
        gndChk.SetPos(&chkPos);
        f32 gndY = 5.0f + dComIfG_Bgsp()->GroundCross(&gndChk);
        f32 y = seg->mPos.y + hand->mDropSpeed;
        if (y < gndY + hand->mGroundOffset) {
            y = gndY + hand->mGroundOffset;
        }

        wave.z = -2.0f + REG8_F(17);
        wave.x = hand->mWaveAmp * JMASSin((s16)(hand->mWavePhase + i * hand->mWaveStep));
        cMtx_YrotS(*calc_mtx, hand->mAngle.y);
        MtxPosition(&wave, &waveOut);

        delta.x = waveOut.x + (seg->mPos.x - seg[1].mPos.x);
        delta.y = y - seg[1].mPos.y;
        delta.z = waveOut.z + (seg->mPos.z - seg[1].mPos.z);
        cMtx_YrotS(*calc_mtx, cM_atan2s(delta.x, delta.z));
        cMtx_XrotM(*calc_mtx, -cM_atan2s(delta.y, std::sqrtf(delta.x * delta.x + delta.z * delta.z)));
        MtxPosition(&segLen, &delta);

        if (hand->mPullTimer != 0 && i == 0) {
            seg->mPos = i_this->home.pos;
        } else {
            seg->mPos = seg[1].mPos + delta;
        }

        if ((i & 3) == 0 && hand->mBurning) {
            dComIfGp_particle_setSimple(1, &seg->mPos, 0xFF, g_whiteColor, g_whiteColor, 0);
        }
    }

    VECAdd(&hand->mPos, &hand->mSpeed, &hand->mPos);
    hand->mSpeed.y -= 3.0f + REG8_F(14);

    chkPos.set(hand->mPos.x, hand->mPos.y + 50.0f, hand->mPos.z);
    gndChk.SetPos(&chkPos);
    f32 gndY = 5.0f + dComIfG_Bgsp()->GroundCross(&gndChk);

    if (hand->mRecoverTimer == 0) {
        if (hand->mSpeed.y < -300.0f) {
            hand->mMode = 0;
            hand->mGrowCount = 0;
        }
        if (hand->mPos.y <= gndY + hand->mGroundOffset) {
            hand->mRecoverTimer = 40.0f + cM_rndF(20.0f);
        }
    } else {
        cLib_addCalc0(&hand->mSpeed.x, 1.0f, 0.4f + REG8_F(1));
        cLib_addCalc0(&hand->mSpeed.z, 1.0f, 0.4f + REG8_F(1));
        hand->mAngle.y += hand->mSpinSpeed;
        cLib_addCalcAngleS2(&hand->mSpinSpeed, 0, 1, 30);
        hand->mRecoverTimer--;
        if (hand->mRecoverTimer == 0) {
            hand->mMode = 0;
            hand->mBurning = 0;
            hand->mGrowCount = 0;
            fopAcM_seStart(i_this, JA_SE_OBJ_VINE_S_RECOVER, 0);
        }
    }

    if (hand->mPos.y < gndY + hand->mGroundOffset) {
        hand->mPos.y = gndY + hand->mGroundOffset;
        hand->mSpeed.y = -5.0f;
        cLib_addCalc2(&hand->mGroundOffset, -10.0f + REG0_F(18), 0.05f, 0.2f + REG0_F(19));
    }
}

/* 00001EC8-0000236C       .text hand_move__FP8ss_class */
static void hand_move(ss_class* i_this) {
    dBgS_LinChk linChk;
    non_pos.set(0.0f, -10000.0f, 0.0f);
    s16 angle = 0;
    for (int i = 0; i < 10; i++, angle += 0x1999) {
        ss_s* hand = &i_this->mHands[i];
        for (int j = 0; j < 4; j++) {
            hand->mSph[j].SetC(non_pos);
            dComIfG_Ccsp()->Set(&hand->mSph[j]);
        }

        switch (hand->mMode) {
        case 0:
            if (i_this->mType == 1) {
                hand->mAngle.y = i_this->current.angle.y + 0x8000;
                cMtx_YrotS(*calc_mtx, hand->mAngle.y);
                cXyz offs(0.0f, 0.0f, -1000.0f);
                cXyz end;
                MtxPosition(&offs, &end);
                VECAdd(&end, &i_this->current.pos, &end);
                linChk.Set(&i_this->current.pos, &end, i_this);
                if (dComIfG_Bgsp()->LineCross(&linChk)) {
                    hand->mPos = linChk.GetCross();
                    i_this->home.pos = hand->mPos;
                    offs.z = 200.0f + REG12_F(12);
                    MtxPosition(&offs, &end);
                    VECAdd(&hand->mPos, &end, &hand->mPos);
                }
                hand->mAngle.z = angle;
                hand_1_set_2(i_this, hand);
            } else {
                hand->mPos = i_this->current.pos;
                cXyz end = i_this->current.pos;
                end.y -= 1000.0f;
                linChk.Set(&hand->mPos, &end, i_this);
                if (dComIfG_Bgsp()->LineCross(&linChk)) {
                    hand->mPos = linChk.GetCross();
                    i_this->home.pos = hand->mPos;
                    hand->mPos.y += 50.0f;
                }
                hand->mAngle.y = angle;
                hand_1_set(i_this, hand);
            }
            hand->mMode++;
            break;
        case 1:
            hand_1_move(i_this, hand);
            break;
        case 2:
            hand_1_cut(i_this, hand);
            break;
        }
    }
}

/* 0000236C-00002B84       .text core_move__FP8ss_class */
static void core_move(ss_class* i_this) {
    f32 dist = fopAcM_searchActorDistance(i_this, dComIfGp_getPlayer(0));
    f32 range = 350.0f;
    if (i_this->mBehavior == 3) {
        range = 1500.0f;
    }

    switch (i_this->mMode) {
    case 0:
        anm_init(i_this, dRes_INDEX_SS_BCK_WAIT_OPEN_e, 1.0f, J3DFrameCtrl::EMode_LOOP, 1.0f, -1);
        i_this->mMode++;
        // fallthrough
    case 1:
        i_this->mClosed = 0;
        break;

    case 10:
        anm_init(i_this, dRes_INDEX_SS_BCK_WAIT_CLOSE_e, 1.0f, J3DFrameCtrl::EMode_LOOP, 1.0f, -1);
        i_this->mMode++;
        // fallthrough
    case 11:
        i_this->mClosed = 1;
        break;

    case 19:
        anm_init(i_this, dRes_INDEX_SS_BCK_WAIT_OPEN_e, 5.0f, J3DFrameCtrl::EMode_LOOP, 1.0f, -1);
        i_this->mMode = 22;
        break;
    case 20:
        anm_init(i_this, dRes_INDEX_SS_BCK_OPEN_e, 1.0f, J3DFrameCtrl::EMode_NONE, 1.0f, -1);
        i_this->mMode++;
        break;
    case 21:
        if (i_this->mpMorf->isStop()) {
            anm_init(i_this, dRes_INDEX_SS_BCK_WAIT_OPEN_e, 1.0f, J3DFrameCtrl::EMode_LOOP, 1.0f, -1);
            i_this->mMode++;
        }
        // fallthrough
    case 22:
        i_this->mClosed = 0;
        if (dist < range) {
            i_this->mMode = 30;
            fopAcM_seStart(i_this, JA_SE_OBJ_VINE_CORE_CLOSE, 0);
        }
        break;

    case 29:
        i_this->mMode = 32;
        anm_init(i_this, dRes_INDEX_SS_BCK_WAIT_CLOSE_e, 5.0f, J3DFrameCtrl::EMode_LOOP, 1.0f, -1);
        break;
    case 30:
        anm_init(i_this, dRes_INDEX_SS_BCK_CLOSE_e, 1.0f, J3DFrameCtrl::EMode_NONE, 1.0f, -1);
        i_this->mMode++;
        break;
    case 31:
        if (i_this->mpMorf->isStop()) {
            anm_init(i_this, dRes_INDEX_SS_BCK_WAIT_CLOSE_e, 1.0f, J3DFrameCtrl::EMode_LOOP, 1.0f, -1);
            i_this->mMode++;
        }
        // fallthrough
    case 32:
        i_this->mClosed = 1;
        if (dist > 20.0f + range) {
            i_this->mMode = 20;
            fopAcM_seStart(i_this, JA_SE_OBJ_VINE_CORE_OPEN, 0);
        }
        break;

    case 40:
        if (i_this->mClosed) {
            anm_init(i_this, dRes_INDEX_SS_BCK_NO_DAMAGE_e, 1.0f, J3DFrameCtrl::EMode_NONE, 1.0f, -1);
        } else {
            anm_init(i_this, dRes_INDEX_SS_BCK_DAMAGE_e, 1.0f, J3DFrameCtrl::EMode_NONE, 1.0f, -1);
            i_this->mShakeTimer = 20;
        }
        i_this->mMode++;
        break;
    case 41:
        if (i_this->mpMorf->isStop()) {
            i_this->mMode = i_this->mPrevMode;
            if (i_this->mMode > 30) {
                i_this->mMode = 29;
            } else if (i_this->mMode > 20) {
                i_this->mMode = 20;
            } else if (i_this->mMode > 10) {
                i_this->mMode = 10;
            } else {
                i_this->mMode = 0;
            }
        }
        break;

    case 50:
        if (i_this->mTimers[0] == 69) {
            cXyz scale(0.5f, 0.5f, 0.5f);
            dComIfGp_particle_set(0x13, &i_this->eyePos, NULL, &scale);
            dComIfGp_particle_set(0x16, &i_this->eyePos, NULL, &scale);
            fopAcM_seStart(i_this, JA_SE_OBJ_ENM_VAPORIZE, 0);
        }
        if (i_this->mTimers[1] != 0) {
            dComIfGp_particle_setSimple(1, &i_this->eyePos, 0xFF, g_whiteColor, g_whiteColor, 0);
            for (int i = 0; i < 10; i++) {
                cXyz* pos = i_this->mLineMat.getPos(i);
                for (int j = 0; j < 20; j += REG0_S(7) + 2, pos += REG0_S(7) + 2) {
                    if (cM_rndF(1.0f) < 0.2f + REG0_F(15)) {
                        dComIfGp_particle_setSimple(1, pos, 0xFF, g_whiteColor, g_whiteColor, 0);
                    }
                }
                i_this->mHands[i].mMode = 1;
                if (!(i_this->mCounter & 1) && i_this->mHands[i].mGrowCount != 0) {
                    i_this->mHands[i].mGrowCount--;
                }
            }
        }
        if (i_this->mTimers[0] == 0) {
            if (i_this->mSwitchNo != 0) {
                dComIfGs_onSwitch(i_this->mSwitchNo, fopAcM_GetRoomNo(i_this));
            }
            fopAcM_delete(i_this);
        }
        break;
    }

    if (i_this->mSph.ChkTgHit() && i_this->mHitTimer == 0) {
        i_this->mHitTimer = 10;
        CcAtInfo atInfo;
        atInfo.mpObj = i_this->mSph.GetTgHitObj();
        atInfo.mpActor = at_power_check(&atInfo);
        if (atInfo.mpObj != NULL && atInfo.mpObj->ChkAtType(AT_TYPE_GRAPPLING_HOOK)) {
            return;
        }

        i_this->mPrevMode = i_this->mMode;
        i_this->mMode = 40;
        if (!i_this->mClosed || atInfo.mResultingAttackType == 5) {
            atInfo.mpObj = i_this->mSph.GetTgHitObj();
            atInfo.pParticlePos = i_this->mSph.GetTgHitPosP();
            at_power_check(&atInfo);
            if (atInfo.mResultingAttackType == 10 || atInfo.mResultingAttackType == 3) {
                i_this->health = 0;
            }
            if (atInfo.mResultingAttackType == 5) {
                i_this->health = 0;
                i_this->mTimers[1] = 50;
                fopAcM_seStart(i_this, JA_SE_OBJ_VINE_S_BURN, 0);
            } else {
                cc_at_check(i_this, &atInfo);
            }
            if (i_this->health <= 0) {
                i_this->mHitTimer = 100;
                i_this->mMode = 50;
                i_this->mTimers[0] = 70;
            }
        } else {
            fopAcM_seStart(i_this, JA_SE_OBJ_SVINE_REBOUND, 0);
        }
    }

    if (i_this->mMode >= 50) {
        i_this->eyePos.set(10000.0f, 10000.0f, 10000.0f);
    }
    i_this->mSph.SetC(i_this->eyePos);
    i_this->mSph.SetR(35.0f + REG0_F(0));
    if (!i_this->mClosed) {
        i_this->mSph.OffTgShield();
    } else {
        i_this->mSph.OnTgShield();
    }
    dComIfG_Ccsp()->Set(&i_this->mSph);
}

/* 00002B84-00002F1C       .text daSs_Execute__FP8ss_class */
static BOOL daSs_Execute(ss_class* i_this) {
    fopAc_ac_c* player = dComIfGp_getPlayer(0);
    col.r = REG8_S(3);
    col.g = REG8_S(4) + 180;
    col.b = REG8_S(5) + 50;
    col.a = 255;

    i_this->mCounter++;
    for (int i = 0; i < 4; i++) {
        if (i_this->mTimers[i] != 0) {
            i_this->mTimers[i]--;
        }
    }
    if (i_this->mHitTimer != 0) {
        i_this->mHitTimer--;
    }

    core_move(i_this);
    hand_move(i_this);

    for (int i = 0; i < 10; i++) {
        cXyz* pos = i_this->mLineMat.getPos(i);
        u8* size = i_this->mLineMat.getSize(i);
        ss_s_s* seg = i_this->mHands[i].mSegs;
        for (int j = 0; j < 20; j++, seg++, pos++, size++) {
            *pos = seg->mPos;
            *size = seg->mSize;
        }
    }

    i_this->mpMorf->play(&i_this->eyePos, 0, 0);
    MtxTrans(i_this->home.pos.x, i_this->home.pos.y, i_this->home.pos.z, false);
    cMtx_YrotM(*calc_mtx, i_this->current.angle.y);
    if (i_this->mType != 0) {
        cMtx_XrotM(*calc_mtx, REG8_S(5) - 0x4000);
    }
    i_this->mpMorf->getModel()->setBaseTRMtx(*calc_mtx);

    cXyz offs(0.0f, 45.0f, 0.0f);
    MtxPosition(&offs, &i_this->eyePos);

    cXyz delta = player->eyePos - i_this->eyePos;
    s16 shakeY = (s16)(i_this->mShakeTimer * 200 * JMASSin((s16)(i_this->mCounter * 0x2F00)));
    s16 shakeX = (s16)(i_this->mShakeTimer * 200 * JMASCos((s16)(i_this->mCounter * 0x2C00)));
    i_this->mEyeRotY = shakeY + ((REG0_S(0) + 1) * cM_atan2s(delta.x, delta.z) - i_this->current.angle.y);
    i_this->mEyeRotX = -(shakeX + (REG0_S(2) + 1) * cM_atan2s(delta.y, std::sqrtf(delta.x * delta.x + delta.z * delta.z)));
    if (i_this->mShakeTimer != 0) {
        i_this->mShakeTimer--;
    }

    i_this->mpMorf->calc();
    return TRUE;
}

/* 00002F1C-00002F24       .text daSs_IsDelete__FP8ss_class */
static BOOL daSs_IsDelete(ss_class*) {
    return TRUE;
}

/* 00002F24-00002F58       .text daSs_Delete__FP8ss_class */
static BOOL daSs_Delete(ss_class* i_this) {
    dComIfG_resDelete(&i_this->mPhase, "Ss");
    return TRUE;
}

/* 00002F58-000030D4       .text useHeapInit__FP10fopAc_ac_c */
static BOOL useHeapInit(fopAc_ac_c* a_this) {
    ss_class* i_this = (ss_class*)a_this;
    if (!i_this->mLineMat.init(10, 20, 1)) {
        return FALSE;
    }

    i_this->mpMorf = JKR_NEW mDoExt_McaMorf(
        (J3DModelData*)dComIfG_getObjectRes("Ss", dRes_INDEX_SS_BDL_SW_e),
        NULL, NULL,
        (J3DAnmTransform*)dComIfG_getObjectRes("Ss", dRes_INDEX_SS_BCK_WAIT_CLOSE_e),
        J3DFrameCtrl::EMode_LOOP, 1.0f, 0, -1, 1,
        NULL,
        0x80000,
        0x11000022
    );
    if (i_this->mpMorf == NULL || i_this->mpMorf->getModel() == NULL) {
        return FALSE;
    }

    J3DModel* model = i_this->mpMorf->getModel();
    for (u16 i = 0; i < model->getModelData()->getJointNum(); i++) {
        if (i == SW_JNT_EYE_e) {
            model->getModelData()->getJointNodePointer(i)->setCallBack(nodeCallBack);
        }
    }
    model->setUserArea(reinterpret_cast<uintptr_t>(i_this));
    return TRUE;
}

/* 000030D4-0000339C       .text daSs_Create__FP10fopAc_ac_c */
static cPhs_State daSs_Create(fopAc_ac_c* a_this) {
    static dCcD_SrcSph tg_sph_src = {
        // dCcD_SrcGObjInf
        {
            /* Flags             */ 0,
            /* SrcObjAt  Type    */ 0,
            /* SrcObjAt  Atp     */ 0,
            /* SrcObjAt  SPrm    */ 0,
            /* SrcObjTg  Type    */ AT_TYPE_ALL & ~AT_TYPE_WATER & ~AT_TYPE_WIND & ~AT_TYPE_UNK400000 & ~AT_TYPE_LIGHT,
            /* SrcObjTg  SPrm    */ cCcD_TgSPrm_Set_e | cCcD_TgSPrm_IsEnemy_e,
            /* SrcObjCo  SPrm    */ 0,
            /* SrcGObjAt Se      */ 0,
            /* SrcGObjAt HitMark */ dCcG_AtHitMark_None_e,
            /* SrcGObjAt Spl     */ dCcG_At_Spl_UNK0,
            /* SrcGObjAt Mtrl    */ 0,
            /* SrcGObjAt SPrm    */ 0,
            /* SrcGObjTg Se      */ dCcG_SE_METAL,
            /* SrcGObjTg HitMark */ dCcg_TgHitMark_Purple_e,
            /* SrcGObjTg Spl     */ dCcG_Tg_Spl_UNK0,
            /* SrcGObjTg Mtrl    */ 0,
            /* SrcGObjTg SPrm    */ dCcG_TgSPrm_Shield_e | dCcG_TgSPrm_NoConHit_e,
            /* SrcGObjCo SPrm    */ 0,
        },
        // cM3dGSphS
        {{
            /* Center */ {0.0f, 0.0f, 0.0f},
            /* Radius */ 15.0f,
        }},
    };

    ss_class* i_this = (ss_class*)a_this;
    fopAcM_ct(a_this, ss_class);

    cPhs_State phase_state = dComIfG_resLoad(&i_this->mPhase, "Ss");
    if (phase_state == cPhs_ERROR_e) {
        return cPhs_ERROR_e;
    }
    if (phase_state != cPhs_COMPLEATE_e) {
        return phase_state;
    }

    u32 params = fopAcM_GetParam(a_this);
    i_this->mType = params & 0xFF;
    i_this->mBehavior = (params >> 8) & 0xFF;
    i_this->mSwitchNo = params >> 24;
    if (i_this->mSwitchNo == 0xFF) {
        i_this->mSwitchNo = 0;
    }
    if (i_this->mSwitchNo != 0 && dComIfGs_isSwitch(i_this->mSwitchNo, fopAcM_GetRoomNo(a_this))) {
        return cPhs_ERROR_e;
    }

    if (i_this->mBehavior == 1) {
        i_this->mMode = 10;
    } else if (i_this->mBehavior == 2 || i_this->mBehavior == 3) {
        i_this->mMode = 20;
    } else {
        i_this->mMode = 0;
    }

    if (!fopAcM_entrySolidHeap(a_this, useHeapInit, 0x7240)) {
        return cPhs_ERROR_e;
    }

    a_this->health = 2;
    i_this->mCounter = cM_rndF(10000.0f);
    a_this->health = 2;
    a_this->max_health = 2;

    i_this->mStts.Init(50, 0, a_this);
    i_this->mSph.Set(tg_sph_src);
    i_this->mSph.SetStts(&i_this->mStts);
    for (int i = 0; i < 10; i++) {
        for (int j = 0; j < 4; j++) {
            i_this->mHands[i].mSph[j].Set(tg_sph_src);
            i_this->mHands[i].mSph[j].SetStts(&i_this->mStts);
            i_this->mHands[i].mSph[j].OffTgShield();
        }
    }

    return cPhs_COMPLEATE_e;
}

static actor_method_class l_daSs_Method = {
    (process_method_func)daSs_Create,
    (process_method_func)daSs_Delete,
    (process_method_func)daSs_Execute,
    (process_method_func)daSs_IsDelete,
    (process_method_func)daSs_Draw,
};

actor_process_profile_definition g_profile_SS = {
    /* Layer ID     */ fpcLy_CURRENT_e,
    /* List ID      */ 0x0007,
    /* List Prio    */ fpcPi_CURRENT_e,
    /* Proc Name    */ fpcNm_SS_e,
    /* Proc SubMtd  */ &g_fpcLf_Method.base,
    /* Size         */ sizeof(ss_class),
    /* Size Other   */ 0,
    /* Parameters   */ 0,
    /* Leaf SubMtd  */ &g_fopAc_Method.base,
    /* Draw Prio    */ fpcDwPi_SS_e,
    /* Actor SubMtd */ &l_daSs_Method,
    /* Status       */ fopAcStts_UNK4000_e | fopAcStts_UNK40000_e,
    /* Group        */ fopAc_ENEMY_e,
    /* Cull Type    */ fopAc_CULLBOX_CUSTOM_e,
};
