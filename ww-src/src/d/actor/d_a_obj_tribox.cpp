/**
 * d_a_obj_tribox.cpp
 * Object - Hyrule Castle - Pushable triangle blocks
 */

#include "d/dolzel_rel.h" // IWYU pragma: keep
#include "d/actor/d_a_obj_tribox.h"
#include "d/actor/d_a_player.h"
#include "d/d_a_obj.h"
#include "d/d_bg_s_gnd_chk.h"
#include "d/d_bg_s_lin_chk.h"
#include "d/d_bg_s_movebg_actor.h"
#include "d/d_com_inf_game.h"
#include "d/d_kankyo.h"
#include "f_op/f_op_actor_iter.h"
#include "f_op/f_op_actor_mng.h"
#include "JSystem/JUtility/JUTAssert.h"
#include "m_Do/m_Do_audio.h"
#include "m_Do/m_Do_mtx.h"

namespace daObjTribox {
namespace {
struct Attr_c {
    /* 0x00 */ f32 mSinkAccel;
    /* 0x04 */ f32 mSinkDecay;
    /* 0x08 */ f32 mSinkDecay1;
    /* 0x0C */ s16 mSinkDecay1Start;
    /* 0x0E */ s16 mSinkDecay1End;
    /* 0x10 */ f32 mSinkDecay2;
    /* 0x14 */ s16 mSinkDecay2Start;
    /* 0x16 */ s16 mSinkDecay2End;
    /* 0x18 */ s16 mFlashDelay;
};  // Size: 0x1C

static const Attr_c L_attr = {
    -0.8f, 0.82f, 0.5f, 5, 12, 0.4f, 65, 74, 50,
};

inline const Attr_c& attr() { return L_attr; }

// Radius of the inscribed/circumscribed circle of the equilateral triangle (side 250).
static f32 L_r_in = 41.666668f * std::sqrtf(3.0f);
static f32 L_r_out = 2.0f * L_r_in;
}; // namespace

const char Act_c::M_arcname[6] = "MtryB";

cXyz Act_c::M_post[3] = {
    cXyz(0.0f, 0.0f, -L_r_out),
    cXyz(-125.0f, 0.0f, L_r_in),
    cXyz(125.0f, 0.0f, L_r_in),
};

dBgS_ObjLinChk Act_c::M_lin;

bool Act_c::is_switch() const {
    return fopAcM_isSwitch(const_cast<Act_c*>(this), prm_get_swSave());
}

void Act_c::on_switch() const {
    fopAcM_onSwitch(const_cast<Act_c*>(this), prm_get_swSave());
}

int Act_c::prm_get_swSave() const {
    return daObj::PrmAbstract(this, PRM_SWSAVE_W, PRM_SWSAVE_S);
}

int Act_c::prm_get_type() const {
    return daObj::PrmAbstract(this, PRM_TYPE_W, PRM_TYPE_S);
}

/* 000000EC-000001A4       .text set_state__Q211daObjTribox5Act_cFv */
void Act_c::set_state() {
    int type = prm_get_type();
    bool sw = dComIfGs_isSwitch(prm_get_swSave(), home.roomNo);
    if (type == 0) {
        mState = sw ? STATE_BLOCK_DONE_e : STATE_BLOCK_e;
    } else {
        mState = sw ? STATE_CORRECT_DONE_e : STATE_CORRECT_e;
    }
}

/* 000001A4-000001C8       .text solidHeapCB__Q211daObjTribox5Act_cFP10fopAc_ac_c */
BOOL Act_c::solidHeapCB(fopAc_ac_c* i_this) {
    return ((Act_c*)i_this)->create_heap();
}

/* 000001C8-000004B0       .text create_heap__Q211daObjTribox5Act_cFv */
bool Act_c::create_heap() {
    J3DModelData* model_data = (J3DModelData*)dComIfG_getObjectRes(M_arcname, 6);
    JUT_ASSERT(0x140, model_data != NULL);
    mpModel = mDoExt_J3DModel__create(model_data, 0x80000, 0x11000022);

    cBgD_t* bgw_data = (cBgD_t*)dComIfG_getObjectRes(M_arcname, 0x10);
    JUT_ASSERT(0x149, bgw_data != NULL);
    if (mpModel != NULL) {
        mpBgW = dBgW_NewSet(bgw_data, cBgW::MOVE_BG_e, &mpModel->getBaseTRMtx());
    } else {
        mpBgW = NULL;
    }

    J3DModelData* model_ytfbl_data = (J3DModelData*)dComIfG_getObjectRes(M_arcname, 9);
    JUT_ASSERT(0x159, model_ytfbl_data != NULL);
    mpModelLight = mDoExt_J3DModel__create(model_ytfbl_data, 0x80000, 0x11000022);

    J3DAnmTevRegKey* brk_app_data = (J3DAnmTevRegKey*)dComIfG_getObjectRes(M_arcname, 0xC);
    JUT_ASSERT(0x163, brk_app_data != NULL);
    int brkAppOk = mBrkApp.init(model_ytfbl_data, brk_app_data, TRUE, J3DFrameCtrl::EMode_NONE, 1.0f, 0, -1, false, 0);

    J3DAnmTevRegKey* brk_cmn_data = (J3DAnmTevRegKey*)dComIfG_getObjectRes(M_arcname, 0xD);
    JUT_ASSERT(0x16D, brk_cmn_data != NULL);
    int brkCmnOk = mBrkCmn.init(model_ytfbl_data, brk_cmn_data, TRUE, J3DFrameCtrl::EMode_LOOP, 1.0f, 0, -1, false, 0);

    bool ret = false;
    if (mpModel != NULL && mpBgW != NULL && mpModelLight != NULL && brkAppOk && brkCmnOk) {
        ret = true;
    }
    if (!ret) {
        mpBgW = NULL;
    }
    return ret;
}

/* 000004B0-000005C0       .text block_init__Q211daObjTribox5Act_cFv */
void Act_c::block_init() {
    fopAcM_SetMtx(this, mpModel->getBaseTRMtx());
    init_mtx();
    fopAcM_setCullSizeSphere(this, 0.0f, 125.0f, 0.0f, 200.0f);
    dComIfG_Bgsp()->Regist(mpBgW, this);
    mpBgW->SetCrrFunc(dBgS_MoveBGProc_TypicalRotY);
    mpBgW->Move();
    mpBgW->SetPushPullCallback(push_pullCB);

    M_correct_flag = false;
    mPP.mValid = false;
    mPP.mFace = 0;
    mPP.mSide = 0;
    mPP.mPull = 0;
    mPPOld.mValid = false;
    mPPOld.mFace = 0;
    mPPOld.mSide = 0;
    mPPOld.mPull = 0;
    mPPWalk.mValid = false;
    mPPWalk.mFace = 0;
    mPPWalk.mSide = 0;
    mPPWalk.mPull = 0;
    mWalkBasePos = current.pos;
    mRotStep = 0;
    mPivot = 0;
    mRotDir = 1;
    mLight = 0;
    mode_block_wait_init();
}

/* 000005C0-00000604       .text chk_light__Q211daObjTribox5Act_cCFv */
u8 Act_c::chk_light() const {
    return dComIfGs_isEventBit(0x3820) ? 2 : 0;
}

/* 00000604-0000068C       .text correct_before_init__Q211daObjTribox5Act_cFv */
void Act_c::correct_before_init() {
    fopAcM_setCullSizeSphere(this, 0.0f, 125.0f, 0.0f, 200.0f);
    if (mIsLeader) {
        mEventIdx = dComIfGp_evmng_getEventIdx("MtryB_sink", 0xFF);
    } else {
        mEventIdx = -1;
    }
    mode_correct_off_init();
}

/* 0000068C-00000748       .text correct_after_init__Q211daObjTribox5Act_cFv */
void Act_c::correct_after_init() {
    current.pos.y = -245.0f + home.pos.y;
    fopAcM_SetMtx(this, mpModel->getBaseTRMtx());
    init_mtx();
    fopAcM_setCullSizeSphere(this, 0.0f, 125.0f, 0.0f, 200.0f);
    dComIfG_Bgsp()->Regist(mpBgW, this);
    mpBgW->SetCrrFunc(NULL);
    mpBgW->Move();
    mpBgW->SetPushPullCallback(NULL);
    mLight = chk_light();
    mode_correct_dummy_init();
}

/* 00000748-00000840       .text controll_set__Q211daObjTribox5Act_cFv */
void Act_c::controll_set() {
    if (!fopAcM_IsFirstCreating(this)) {
        return;
    }
    if (prm_get_type() == 1) {
        fopAcM_SetPriority(this, 2);
        if (M_c_cont_cnt == 0) {
            mIsLeader = true;
            M_sink_start = 0;
            M_correct_flag = false;
            M_correct_cnt = 0;
        } else {
            mIsLeader = false;
        }
        M_c_cont_cnt++;
        sound_pos_init();
    } else {
        if (M_b_cont_cnt == 0) {
            mIsLeader = true;
        } else {
            mIsLeader = false;
        }
        M_b_cont_cnt++;
    }
}

/* 00000840-00000904       .text controll_clear__Q211daObjTribox5Act_cFv */
void Act_c::controll_clear() {
    if (prm_get_type() == 1) {
        M_c_cont_cnt--;
        JUT_ASSERT(0x214, M_c_cont_cnt >= 0);
    } else {
        M_b_cont_cnt--;
        JUT_ASSERT(0x217, M_b_cont_cnt >= 0);
    }
}

/* 00000904-00000980       .text create_block_before__Q211daObjTribox5Act_cFv */
cPhs_State Act_c::create_block_before() {
    cPhs_State ret = dComIfG_resLoad(&mPhs, M_arcname);
    if (ret == cPhs_COMPLEATE_e) {
        if (fopAcM_entrySolidHeap(this, solidHeapCB, 0x11C0)) {
            block_init();
        } else {
            ret = cPhs_ERROR_e;
        }
    }
    return ret;
}

/* 00000980-00000988       .text create_block_after__Q211daObjTribox5Act_cFv */
cPhs_State Act_c::create_block_after() {
    return cPhs_ERROR_e;
}

/* 00000988-000009AC       .text create_correct_before__Q211daObjTribox5Act_cFv */
cPhs_State Act_c::create_correct_before() {
    correct_before_init();
    return cPhs_COMPLEATE_e;
}

/* 000009AC-00000A28       .text create_correct_after__Q211daObjTribox5Act_cFv */
cPhs_State Act_c::create_correct_after() {
    cPhs_State ret = dComIfG_resLoad(&mPhs, M_arcname);
    if (ret == cPhs_COMPLEATE_e) {
        if (fopAcM_entrySolidHeap(this, solidHeapCB, 0x4000)) {
            correct_after_init();
        } else {
            ret = cPhs_ERROR_e;
        }
    }
    return ret;
}

Act_c::Act_c()
    : mSmokeCb(1)
    , mSinkSmokeCb0(1, 1, 0, 0)
    , mSinkSmokeCb1(1, 1, 0, 0)
    , mSinkSmokeCb2(1, 1, 0, 0) {}

/* 00000A28-00000BC4       .text _create__Q211daObjTribox5Act_cFv */
cPhs_State Act_c::_create() {
    fopAcM_ct(this, Act_c);
    set_state();
    controll_set();

    static CreateFunc proc[] = {
        &Act_c::create_block_before,
        &Act_c::create_block_after,
        &Act_c::create_correct_before,
        &Act_c::create_correct_after,
    };
    return (this->*proc[mState])();
}

/* 00000CA4-00000D68       .text _delete__Q211daObjTribox5Act_cFv */
bool Act_c::_delete() {
    sound_pos_delete();
    controll_clear();
    eff_smoke_remove();
    eff_sink_smoke_remove();
    if (mState == STATE_BLOCK_e || mState == STATE_CORRECT_DONE_e) {
        if (mpBgW != NULL) {
            mpBgW->SetPushPullCallback(NULL);
        }
        if (mpBgW != NULL && mpBgW->ChkUsed()) {
            dComIfG_Bgsp()->Release(mpBgW);
        }
        dComIfG_resDelete(&mPhs, M_arcname);
    }
    return true;
}

/* 00000D68-00000DFC       .text set_mtx__Q211daObjTribox5Act_cFv */
void Act_c::set_mtx() {
    mDoMtx_stack_c::transS(current.pos);
    mDoMtx_stack_c::ZXYrotM(shape_angle);
    mpModel->setBaseTRMtx(mDoMtx_stack_c::get());
    mDoMtx_stack_c::get()[1][3] += 251.0f;
    mpModelLight->setBaseTRMtx(mDoMtx_stack_c::get());
}

/* 00000DFC-00000E54       .text init_mtx__Q211daObjTribox5Act_cFv */
void Act_c::init_mtx() {
    mpModel->setBaseScale(scale);
    mpModelLight->setBaseScale(scale);
    set_mtx();
}

/* 00000E54-00000F8C       .text push_pullCB__Q211daObjTribox5Act_cFP10fopAc_ac_cP10fopAc_ac_csQ24dBgW13PushPullLabel */
fopAc_ac_c* Act_c::push_pullCB(fopAc_ac_c* actor, fopAc_ac_c* player, s16 angle, dBgW::PushPullLabel i_pp_label) {
    static const s16 face_ang_offset[] = {0x0000, 0x5555, (s16)0xAAAB};
    Act_c* i_this = (Act_c*)actor;

    int pp_label = i_pp_label & (dBgW::PPLABEL_PUSH | dBgW::PPLABEL_PULL);
    if (pp_label) {
        const int pp_field = dBgW::PPLABEL_PUSH | dBgW::PPLABEL_PULL;
        JUT_ASSERT(0x2B0, pp_label != pp_field);

        if (pp_label & dBgW::PPLABEL_PUSH) {
            i_this->mPP.mPull = 0;
        } else {
            i_this->mPP.mPull = 1;
        }

        s16 angleDiff = (s16)(angle - 0x8000) - i_this->shape_angle.y;
        if (angleDiff >= -0x2AAA && angleDiff < 0x2AAA) {
            i_this->mPP.mFace = 0;
        } else if (angleDiff >= 0x2AAA) {
            i_this->mPP.mFace = 1;
        } else {
            i_this->mPP.mFace = 2;
        }

        s16 playerAngle = fopAcM_searchActorAngleY(actor, player);
        s16 sideDiff = (s16)(i_this->shape_angle.y + face_ang_offset[i_this->mPP.mFace]) - playerAngle;
        if (sideDiff >= 0) {
            i_this->mPP.mSide = 0;
        } else {
            i_this->mPP.mSide = 1;
        }
        i_this->mPP.mValid = true;
    }
    return actor;
}

/* 00000F8C-00000FF4       .text line_cross__Q211daObjTribox5Act_cCFPC4cXyzPC4cXyz */
bool Act_c::line_cross(const cXyz* start, const cXyz* end) const {
    M_lin.Set(const_cast<cXyz*>(start), const_cast<cXyz*>(end), const_cast<Act_c*>(this));
    M_lin.SetActorPid(fopAcM_GetID(const_cast<Act_c*>(this)));
    return dComIfG_Bgsp()->LineCross(&M_lin);
}

/* 00000FF4-000012A0       .text chk_wall__Q211daObjTribox5Act_cCFi */
bool Act_c::chk_wall(int num) const {
    JUT_ASSERT(0x30C, (num == 1) || (num == 2));

    int idx;
    if (mRotDir >= 0) {
        idx = (mPivot + 1) % 3;
    } else {
        idx = (mPivot + 2) % 3;
    }

    cXyz corner;
    mDoMtx_stack_c::YrotS(shape_angle.y);
    mDoMtx_stack_c::multVecSR(&M_post[idx], &corner);

    cXyz start(current.pos.x, current.pos.y + 5.0f, current.pos.z);
    cXyz end = start - corner * 0.99f;
    if (line_cross(&start, &end)) {
        return true;
    }

    if (num == 2) {
        start = start - corner;
        mDoMtx_stack_c::YrotM(mRotDir >= 0 ? 0x2AAA : -0x2AAA);
        mDoMtx_stack_c::multVecSR(&M_post[idx], &corner);
        end = start - corner * 0.49f;
        if (line_cross(&start, &end)) {
            return true;
        }

        start.y += 30.0f;
        end = start - corner * 0.99f;
        if (line_cross(&start, &end)) {
            return true;
        }
    }
    return false;
}

/* 000012A0-000012E8       .text chk_space__Q211daObjTribox5Act_cCFv */
bool Act_c::chk_space() const {
    return chk_wall(mPPWalk.mPull == 1 ? 2 : 1) ? false : true;
}

/* 000012E8-00001378       .text eff_flash__Q211daObjTribox5Act_cFv */
void Act_c::eff_flash() {
    cXyz pos = current.pos;
    pos.y += 251.0f;
    dComIfGp_particle_setP1(dPa_name::ID_AK_SN_TRIFORCEBLOCKFLASH00, &pos, &shape_angle);
}

/* 00001378-00001464       .text eff_smoke_start__Q211daObjTribox5Act_cFv */
void Act_c::eff_smoke_start() {
    static cXyz scl(0.6f, 0.6f, 0.6f);

    eff_smoke_pos();
    JPABaseEmitter* emitter = dComIfGp_particle_setToon(
        dPa_name::ID_AK_JT_ELEMENTSMOKE00, &mSmokePos, &mSmokeAngle, &scl, 0xB9, &mSmokeCb, fopAcM_GetRoomNo(this)
    );
    if (emitter != NULL) {
        emitter->setRate(1.0f);
        emitter->setDirectionalSpeed(15.0f);
        emitter->setSpread(0.15f);
        emitter->setLifeTime(30);
    }
}

/* 00001464-000015C8       .text eff_smoke_pos__Q211daObjTribox5Act_cFv */
void Act_c::eff_smoke_pos() {
    int idx0, idx1;
    if (mRotDir >= 0) {
        idx0 = mPivot + 1;
        idx1 = mPivot + 2;
    } else {
        idx0 = mPivot + 2;
        idx1 = mPivot + 1;
    }
    idx0 %= 3;
    idx1 %= 3;

    cXyz p0, p1;
    mDoMtx_stack_c::YrotS(shape_angle.y);
    mDoMtx_stack_c::multVecSR(&M_post[idx0], &p0);
    mDoMtx_stack_c::multVecSR(&M_post[idx1], &p1);

    cXyz dir = p1 - p0;
    dir = dir.normalizeZP();
    VECScale(&dir, &dir, 10.0f);
    mSmokePos = p0 + dir + current.pos;
    mSmokeAngle.x = 0;
    mSmokeAngle.y = cLib_targetAngleY(&p0, &p1);
    mSmokeAngle.z = 0;
}

/* 000015C8-000015F4       .text eff_smoke_end__Q211daObjTribox5Act_cFv */
void Act_c::eff_smoke_end() {
    mSmokeCb.remove();
}

/* 000015F4-00001620       .text eff_smoke_remove__Q211daObjTribox5Act_cFv */
void Act_c::eff_smoke_remove() {
    mSmokeCb.remove();
}

/* 00001620-0000162C       .text eff_sink_smoke_init__Q211daObjTribox5Act_cFv */
void Act_c::eff_sink_smoke_init() {
    mSinkSmokeOn = false;
}

/* 0000162C-00001740       .text eff_sink_smoke_start__Q211daObjTribox5Act_cFv */
void Act_c::eff_sink_smoke_start() {
    if (mSinkSmokeOn) {
        return;
    }
    mSinkSmokeOn = true;

    dPa_smokeEcallBack* cb[] = {&mSinkSmokeCb0, &mSinkSmokeCb1, &mSinkSmokeCb2};
    csXyz angle = shape_angle;
    s16 angleOffset = 0;
    for (int i = 0; i < 3; i++, angleOffset += 0x5555) {
        angle = shape_angle;
        angle.y += angleOffset;
        dComIfGp_particle_setToon(dPa_name::ID_AK_ST_TRIFORCEBLOCKSMOKE00, &current.pos, &angle, NULL, 0xA0, cb[i]);
    }
}

/* 00001740-000017B8       .text eff_sink_smoke_end__Q211daObjTribox5Act_cFv */
void Act_c::eff_sink_smoke_end() {
    if (mSinkSmokeOn) {
        mSinkSmokeOn = false;
        mSinkSmokeCb0.remove();
        mSinkSmokeCb1.remove();
        mSinkSmokeCb2.remove();
    }
}

/* 000017B8-0000181C       .text eff_sink_smoke_remove__Q211daObjTribox5Act_cFv */
void Act_c::eff_sink_smoke_remove() {
    mSinkSmokeCb0.remove();
    mSinkSmokeCb1.remove();
    mSinkSmokeCb2.remove();
}

/* 0000181C-00001828       .text vib_sink_init__Q211daObjTribox5Act_cFv */
void Act_c::vib_sink_init() {
    mVibOn = false;
}

/* 00001828-000018FC       .text vib_sink_start__Q211daObjTribox5Act_cFv */
void Act_c::vib_sink_start() {
    if (mVibOn) {
        return;
    }
    mVibOn = true;
    dComIfGp_getVibration().StartShock(2, 1, cXyz(0.0f, 1.0f, 0.0f));
    dComIfGp_getVibration().StartShock(1, 6, cXyz(0.0f, 1.0f, 0.0f));
    dComIfGp_getVibration().StartQuake(3, 0xF, cXyz(0.0f, 1.0f, 0.0f));
}

/* 000018FC-0000197C       .text vib_sink_end__Q211daObjTribox5Act_cFv */
void Act_c::vib_sink_end() {
    if (mVibOn) {
        mVibOn = false;
        dComIfGp_getVibration().StopQuake(-1);
        dComIfGp_getVibration().StartShock(3, 0xF, cXyz(0.0f, 1.0f, 0.0f));
    }
}

/* 0000197C-00001A08       .text search_block__Q211daObjTribox5Act_cFPvPv */
void* Act_c::search_block(void* i_actor, void* i_this) {
    if (fopAc_IsActor(i_actor) && fopAcM_GetName(i_actor) == fpcNm_Obj_Tribox_e &&
        ((Act_c*)i_actor)->prm_get_type() == 0 &&
        fopAcM_searchActorDistance2((fopAc_ac_c*)i_this, (fopAc_ac_c*)i_actor) < 225.0f)
    {
        return i_actor;
    }
    return NULL;
}

/* 00001A08-00001A90       .text sound_pos_init__Q211daObjTribox5Act_cFv */
void Act_c::sound_pos_init() {
    if (mIsLeader) {
        M_sound_pos = home.pos * 0.33333334f;
    } else {
        cXyz add = home.pos * 0.33333334f;
        VECAdd(&M_sound_pos, &add, &M_sound_pos);
    }
}

/* 00001A90-00001AC4       .text sound_pos_delete__Q211daObjTribox5Act_cFv */
void Act_c::sound_pos_delete() {
    mDoAud_seDeleteObject(&M_sound_pos);
}

/* 00001AC4-00001D0C       .text sound_get_mapinfo__Q211daObjTribox5Act_cFRC4cXyz */
u32 Act_c::sound_get_mapinfo(const cXyz& pos) {
    dBgS_ObjGndChk gndChk;
    cXyz chkPos = pos;
    chkPos.y += 50.0f;
    gndChk.SetPos(&chkPos);
    dComIfG_Bgsp()->GroundCross(&gndChk);
    u32 mtrlSndId = 0xD;
    int bgIndex = gndChk.GetBgIndex();
    if (bgIndex >= 0 && bgIndex < 0x100) {
        mtrlSndId = dComIfG_Bgsp()->GetMtrlSndId(gndChk);
    }
    return mtrlSndId;
}

/* 000021CC-00002268       .text sound_sink_down_block__Q211daObjTribox5Act_cFv */
void Act_c::sound_sink_down_block() {
    if (mIsLeader) {
        s8 reverb = dComIfGp_getReverb(fopAcM_GetRoomNo(this));
        mDoAud_seStart(0x6222, &M_sound_pos, sound_get_mapinfo(M_sound_pos), reverb);
    }
}

/* 00002268-00002304       .text sound_sink_stop_block__Q211daObjTribox5Act_cFv */
void Act_c::sound_sink_stop_block() {
    if (mIsLeader) {
        s8 reverb = dComIfGp_getReverb(fopAcM_GetRoomNo(this));
        mDoAud_seStart(0x6A2C, &M_sound_pos, sound_get_mapinfo(M_sound_pos), reverb);
    }
}

/* 00002304-000023A0       .text sound_flash_shine__Q211daObjTribox5Act_cFv */
void Act_c::sound_flash_shine() {
    if (mIsLeader) {
        s8 reverb = dComIfGp_getReverb(fopAcM_GetRoomNo(this));
        mDoAud_seStart(0x6A24, &M_sound_pos, sound_get_mapinfo(M_sound_pos), reverb);
    }
}

/* 000023A0-0000243C       .text sound_flash_light__Q211daObjTribox5Act_cFv */
void Act_c::sound_flash_light() {
    if (mIsLeader) {
        s8 reverb = dComIfGp_getReverb(fopAcM_GetRoomNo(this));
        mDoAud_seStart(0x6223, &M_sound_pos, sound_get_mapinfo(M_sound_pos), reverb);
    }
}

/* 0000243C-00002458       .text mode_block_wait_init__Q211daObjTribox5Act_cFv */
void Act_c::mode_block_wait_init() {
    fopAcM_OnStatus(this, fopAcStts_NOCULLEXEC_e);
    mPPCnt = 0;
    mMode = 0;
}

/* 00002458-000025C0       .text mode_block_wait__Q211daObjTribox5Act_cFv */
void Act_c::mode_block_wait() {
    if (M_correct_flag) {
        mPPCnt = 0;
        mode_block_sink_init();
        return;
    }

    if (mPP.mValid && mPP.mFace == mPPOld.mFace && mPP.mSide == mPPOld.mSide && mPP.mPull == mPPOld.mPull) {
        mPPCnt++;
    } else {
        mPPCnt = 0;
    }

    if (mPPCnt >= 4) {
        if ((mPP.mSide == 0 && mPP.mPull == 1) || (mPP.mSide == 1 && mPP.mPull == 0)) {
            mRotDir = 1;
        } else {
            mRotDir = -1;
        }
        if (mPP.mSide == 0) {
            mPivot = (mPP.mFace + 2) % 3;
        } else {
            mPivot = (mPP.mFace + 1) % 3;
        }
        mPPWalk = mPP;
        if (chk_space()) {
            mode_block_walk_init();
        }
    }
}

/* 000025C0-0000262C       .text mode_block_walk_init__Q211daObjTribox5Act_cFv */
void Act_c::mode_block_walk_init() {
    fopAcM_OffStatus(this, fopAcStts_NOCULLEXEC_e);
    mMode = 1;
    mTimer = 20;
    mWalkBasePos = current.pos;
    eff_smoke_start();
    ((daPy_py_c*)dComIfGp_getPlayer(0))->onPushPullKeep();
}

/* 0000262C-00002B34       .text mode_block_walk__Q211daObjTribox5Act_cFv */
void Act_c::mode_block_walk() {
    mTimer--;
    bool end = mTimer == 0;

    f32 t = cos(0.15707964f * mTimer);
    f32 baseRad = 1.0471976f * mRotStep + 9.58738e-05f * home.angle.y;
    f32 addRad = 1.0471976f * (mRotDir * (0.5f * (1.0f + t)));

    cXyz before, after;
    MTXRotRad(mDoMtx_stack_c::get(), 'Y', baseRad);
    mDoMtx_stack_c::multVecSR(&M_post[mPivot], &before);
    mDoMtx_stack_c::rYrotM(addRad);
    mDoMtx_stack_c::multVecSR(&M_post[mPivot], &after);
    current.pos = mWalkBasePos + before - after;
    shape_angle.y = (s16)(0.5f + 10430.378f * (baseRad + addRad));

    if (end) {
        eff_smoke_end();
    } else {
        eff_smoke_pos();
    }

    if (end) {
        ((daPy_py_c*)dComIfGp_getPlayer(0))->offPushPullKeep();
        mRotStep = (mRotStep + mRotDir) % 6;
        if (chk_wall(1)) {
            u32 mtrlSndId = dComIfG_Bgsp()->GetMtrlSndId(M_lin);
            mDoAud_seStart(0x2823, &eyePos, mtrlSndId, dComIfGp_getReverb(fopAcM_GetRoomNo(this)));
        }
        mode_block_wait_init();
    } else {
        dBgS_ObjGndChk gndChk;
        cXyz chkPos(current.pos.x, current.pos.y + 50.0f, current.pos.z);
        gndChk.SetPos(&chkPos);
        dComIfG_Bgsp()->GroundCross(&gndChk);
        u32 mtrlSndId = 0;
        int bgIndex = gndChk.GetBgIndex();
        if (bgIndex >= 0 && bgIndex < 0x100) {
            mtrlSndId = dComIfG_Bgsp()->GetMtrlSndId(gndChk);
        }
        mDoAud_seStart(0x2022, &eyePos, mtrlSndId, dComIfGp_getReverb(fopAcM_GetRoomNo(this)));
    }
}

/* 00002B34-00002B90       .text mode_block_sink_init__Q211daObjTribox5Act_cFv */
void Act_c::mode_block_sink_init() {
    fopAcM_OffStatus(this, fopAcStts_NOCULLEXEC_e);
    mMode = 2;
    mSinkSpeed = 0.0f;
    mTimer = 0;
    eff_sink_smoke_init();
    vib_sink_init();
}

/* 00002B90-00002CE4       .text mode_block_sink__Q211daObjTribox5Act_cFv */
void Act_c::mode_block_sink() {
    if (M_sink_start) {
        eff_sink_smoke_start();
        vib_sink_start();
        f32 bottom = -245.0f + home.pos.y;
        mSinkSpeed += attr().mSinkAccel;
        if (mTimer >= attr().mSinkDecay1Start && mTimer < attr().mSinkDecay1End) {
            mSinkSpeed *= attr().mSinkDecay1;
        } else if (mTimer >= attr().mSinkDecay2Start && mTimer < attr().mSinkDecay2End) {
            mSinkSpeed *= attr().mSinkDecay2;
        } else {
            mSinkSpeed *= attr().mSinkDecay;
        }
        current.pos.y += mSinkSpeed;
        if (current.pos.y < bottom) {
            current.pos.y = bottom;
            eff_sink_smoke_end();
            vib_sink_end();
            sound_sink_stop_block();
            mode_block_lower_init();
        } else {
            sound_sink_down_block();
            mTimer++;
        }
    } else {
        mSinkSpeed = 0.0f;
        mTimer = 0;
    }
}

/* 00002CE4-00002D14       .text mode_block_lower_init__Q211daObjTribox5Act_cFv */
void Act_c::mode_block_lower_init() {
    fopAcM_OffStatus(this, fopAcStts_NOCULLEXEC_e);
    mMode = 3;
    mTimer = attr().mFlashDelay;
    mShineTimer = 94;
}

/* 00002D14-00002DA8       .text mode_block_lower__Q211daObjTribox5Act_cFv */
void Act_c::mode_block_lower() {
    if (mTimer > 0) {
        mTimer--;
        if (mTimer == 0) {
            eff_flash();
            mLight = 1;
        }
    }
    if (mTimer == 0) {
        if (mShineTimer > 0) {
            mShineTimer--;
            if (mShineTimer == 0) {
                sound_flash_shine();
            }
        }
    } else {
        mShineTimer = 94;
    }
}

/* 00002DA8-00002DC0       .text mode_correct_off_init__Q211daObjTribox5Act_cFv */
void Act_c::mode_correct_off_init() {
    fopAcM_OffStatus(this, fopAcStts_NOCULLEXEC_e);
    mMode = 4;
}

/* 00002DC0-00002E1C       .text mode_correct_off__Q211daObjTribox5Act_cFv */
void Act_c::mode_correct_off() {
    if (fopAcIt_Judge(search_block, this) != NULL) {
        M_correct_cnt++;
        mode_correct_on_init();
    }
}

/* 00002E1C-00002E34       .text mode_correct_on_init__Q211daObjTribox5Act_cFv */
void Act_c::mode_correct_on_init() {
    fopAcM_OffStatus(this, fopAcStts_NOCULLEXEC_e);
    mMode = 5;
}

/* 00002E34-00002EEC       .text mode_correct_on__Q211daObjTribox5Act_cFv */
void Act_c::mode_correct_on() {
    if (fopAcIt_Judge(search_block, this) != NULL) {
        if (mIsLeader && M_correct_cnt >= 3) {
            M_correct_flag = true;
        }
        if (M_correct_flag) {
            if (mIsLeader) {
                mode_correct_demoreq_init();
            } else {
                mode_correct_end_init();
            }
        }
    } else {
        M_correct_cnt--;
        mode_correct_off_init();
    }
}

/* 00002EEC-00002F0C       .text mode_correct_demoreq_init__Q211daObjTribox5Act_cFv */
void Act_c::mode_correct_demoreq_init() {
    fopAcM_OffStatus(this, fopAcStts_NOCULLEXEC_e);
    mMode = 6;
    mTimer = 10;
}

/* 00002F0C-00002FB4       .text mode_correct_demoreq__Q211daObjTribox5Act_cFv */
void Act_c::mode_correct_demoreq() {
    bool next = true;
    if (g_dComIfG_gameInfo.play.getEvtManager().getEventData(mEventIdx) != NULL) {
        if (eventInfo.checkCommandDemoAccrpt()) {
            mInDemo = true;
        } else {
            fopAcM_orderOtherEventId(this, mEventIdx, 0xFF, 0xFFFF, 0, 1);
            eventInfo.onCondition(dEvtCnd_UNK2_e);
            next = false;
        }
    }
    if (next) {
        mode_correct_demorun_init();
    }
}

/* 00002FB4-00003028       .text mode_correct_demorun_init__Q211daObjTribox5Act_cFv */
void Act_c::mode_correct_demorun_init() {
    fopAcM_OffStatus(this, fopAcStts_NOCULLEXEC_e);
    mMode = 7;
    mTimer = 50;
    mDoAud_seStart(0x806, NULL);
}

/* 00003028-00003104       .text mode_correct_demorun__Q211daObjTribox5Act_cFv */
void Act_c::mode_correct_demorun() {
    if (mTimer > 0) {
        mTimer--;
        if (mTimer == 0) {
            dComIfGs_onSwitch(prm_get_swSave(), home.roomNo);
            M_sink_start = 1;
        }
    } else {
        bool next = true;
        if (mInDemo) {
            if (dComIfGp_evmng_endCheck(mEventIdx)) {
                dComIfGp_event_reset();
                mInDemo = false;
            } else {
                next = false;
            }
        }
        if (next) {
            mode_correct_end_init();
        }
    }
}

/* 00003104-0000311C       .text mode_correct_end_init__Q211daObjTribox5Act_cFv */
void Act_c::mode_correct_end_init() {
    fopAcM_OnStatus(this, fopAcStts_NOCULLEXEC_e);
    mMode = 8;
}

/* 0000311C-00003120       .text mode_correct_end__Q211daObjTribox5Act_cFv */
void Act_c::mode_correct_end() {
}

/* 00003120-00003138       .text mode_correct_dummy_init__Q211daObjTribox5Act_cFv */
void Act_c::mode_correct_dummy_init() {
    fopAcM_OffStatus(this, fopAcStts_NOCULLEXEC_e);
    mMode = 9;
}

/* 00003138-0000313C       .text mode_correct_dummy__Q211daObjTribox5Act_cFv */
void Act_c::mode_correct_dummy() {
}

/* 0000313C-00003288       .text mode_proc_call__Q211daObjTribox5Act_cFv */
void Act_c::mode_proc_call() {
    static ModeFunc mode_proc[] = {
        &Act_c::mode_block_wait,
        &Act_c::mode_block_walk,
        &Act_c::mode_block_sink,
        &Act_c::mode_block_lower,
        &Act_c::mode_correct_off,
        &Act_c::mode_correct_on,
        &Act_c::mode_correct_demoreq,
        &Act_c::mode_correct_demorun,
        &Act_c::mode_correct_end,
        &Act_c::mode_correct_dummy,
    };
    (this->*mode_proc[mMode])();
}

/* 00003288-00003304       .text execute_block__Q211daObjTribox5Act_cFv */
void Act_c::execute_block() {
    mode_proc_call();
    mPPOld = mPP;
    mPP.mValid = false;
    eyePos = current.pos;
    set_mtx();
    mpBgW->Move();
}

/* 00003304-00003324       .text execute_correct__Q211daObjTribox5Act_cFv */
void Act_c::execute_correct() {
    mode_proc_call();
}

/* 00003324-000033D8       .text _execute__Q211daObjTribox5Act_cFv */
bool Act_c::_execute() {
    if (prm_get_type() == 0) {
        execute_block();
    } else {
        execute_correct();
    }

    if (mpModelLight != NULL) {
        if (mLight == 1) {
            if (mBrkApp.play()) {
                mLight = 2;
            }
        } else if (mLight == 2) {
            mBrkCmn.play();
        }
        if (mLight == 1 || mLight == 2) {
            sound_flash_light();
        }
    }
    return true;
}

/* 000033D8-00003538       .text _draw__Q211daObjTribox5Act_cFv */
bool Act_c::_draw() {
    if (mState == STATE_BLOCK_e || mState == STATE_CORRECT_DONE_e) {
        g_env_light.settingTevStruct(TEV_TYPE_ACTOR, &current.pos, &tevStr);
        g_env_light.setLightTevColorType(mpModel, &tevStr);
        if (mLight != 0) {
            g_env_light.setLightTevColorType(mpModelLight, &tevStr);
            if (mLight == 1) {
                mBrkApp.entry(mpModelLight->getModelData(), mBrkApp.getFrame());
            } else {
                mBrkCmn.entry(mpModelLight->getModelData(), mBrkCmn.getFrame());
            }
        }
        if (mLight != 0) {
            dComIfGd_setListP1();
            mDoExt_modelUpdateDL(mpModelLight);
            dComIfGd_setList();
        }
        dComIfGd_setListBG();
        mDoExt_modelUpdateDL(mpModel);
        dComIfGd_setList();
    }
    return true;
}

namespace {
/* 00003538-00003558       .text Mthd_Create__Q211daObjTribox28@unnamed@d_a_obj_tribox_cpp@FPv */
cPhs_State Mthd_Create(void* i_this) {
    return ((daObjTribox::Act_c*)i_this)->_create();
}

/* 00003558-0000357C       .text Mthd_Delete__Q211daObjTribox28@unnamed@d_a_obj_tribox_cpp@FPv */
BOOL Mthd_Delete(void* i_this) {
    return ((daObjTribox::Act_c*)i_this)->_delete();
}

/* 0000357C-000035A0       .text Mthd_Execute__Q211daObjTribox28@unnamed@d_a_obj_tribox_cpp@FPv */
BOOL Mthd_Execute(void* i_this) {
    return ((daObjTribox::Act_c*)i_this)->_execute();
}

/* 000035A0-000035C4       .text Mthd_Draw__Q211daObjTribox28@unnamed@d_a_obj_tribox_cpp@FPv */
BOOL Mthd_Draw(void* i_this) {
    return ((daObjTribox::Act_c*)i_this)->_draw();
}

/* 000035C4-000035CC       .text Mthd_IsDelete__Q211daObjTribox28@unnamed@d_a_obj_tribox_cpp@FPv */
BOOL Mthd_IsDelete(void*) {
    return TRUE;
}

static actor_method_class Mthd_Table = {
    (process_method_func)Mthd_Create,
    (process_method_func)Mthd_Delete,
    (process_method_func)Mthd_Execute,
    (process_method_func)Mthd_IsDelete,
    (process_method_func)Mthd_Draw,
};
}; // namespace
}; // namespace daObjTribox

actor_process_profile_definition g_profile_Obj_Tribox = {
    /* Layer ID     */ fpcLy_CURRENT_e,
    /* List ID      */ 0x0003,
    /* List Prio    */ fpcPi_CURRENT_e,
    /* Proc Name    */ fpcNm_Obj_Tribox_e,
    /* Proc SubMtd  */ &g_fpcLf_Method.base,
    /* Size         */ sizeof(daObjTribox::Act_c),
    /* Size Other   */ 0,
    /* Parameters   */ 0,
    /* Leaf SubMtd  */ &g_fopAc_Method.base,
    /* Draw Prio    */ fpcDwPi_Obj_Tribox_e,
    /* Actor SubMtd */ &daObjTribox::Mthd_Table,
    /* Status       */ fopAcStts_CULL_e | fopAcStts_UNK40000_e,
    /* Group        */ fopAc_ACTOR_e,
    /* Cull Type    */ fopAc_CULLSPHERE_CUSTOM_e,
};
