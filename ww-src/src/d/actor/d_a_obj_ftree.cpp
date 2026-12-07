/**
 * d_a_obj_ftree.cpp
 * Object - Forest Trees
 */

#include "d/dolzel_rel.h" // IWYU pragma: keep
#include "d/actor/d_a_obj_ftree.h"
#include "d/d_cc_d.h"
#include "d/d_a_obj.h"
#include "d/d_com_inf_game.h"
#include "d/d_kankyo.h"
#include "d/actor/d_a_player.h"
#include "f_op/f_op_actor_mng.h"
#include "f_op/f_op_msg.h"
#include "f_op/f_op_msg_mng.h"
#include "m_Do/m_Do_audio.h"
#include "m_Do/m_Do_mtx.h"
#include "res/Object/Vmr.h"

namespace daObjFtree {

static const dCcD_SrcCyl M_cyl_src = {
    // dCcD_SrcGObjInf
    {
        /* Flags             */ 0,
        /* SrcObjAt  Type    */ 0,
        /* SrcObjAt  Atp     */ 0,
        /* SrcObjAt  SPrm    */ 0,
        /* SrcObjTg  Type    */ AT_TYPE_ALL & ~AT_TYPE_WATER & ~AT_TYPE_UNK20000 & ~AT_TYPE_WIND & ~AT_TYPE_UNK400000 & ~AT_TYPE_LIGHT,
        /* SrcObjTg  SPrm    */ cCcD_TgSPrm_Set_e | cCcD_TgSPrm_IsEnemy_e | cCcD_TgSPrm_IsPlayer_e | cCcD_TgSPrm_IsOther_e,
        /* SrcObjCo  SPrm    */ cCcD_CoSPrm_Set_e | cCcD_CoSPrm_IsOther_e | cCcD_CoSPrm_VsGrpAll_e,
        /* SrcGObjAt Se      */ 0,
        /* SrcGObjAt HitMark */ dCcG_AtHitMark_None_e,
        /* SrcGObjAt Spl     */ dCcG_At_Spl_UNK0,
        /* SrcGObjAt Mtrl    */ 0,
        /* SrcGObjAt SPrm    */ 0,
        /* SrcGObjTg Se      */ 0,
        /* SrcGObjTg HitMark */ 0,
        /* SrcGObjTg Spl     */ dCcG_Tg_Spl_UNK0,
        /* SrcGObjTg Mtrl    */ 0,
        /* SrcGObjTg SPrm    */ dCcG_TgSPrm_Shield_e | dCcG_TgSPrm_NoConHit_e,
        /* SrcGObjCo SPrm    */ 0,
    },
    // cM3dGCylS
    {{
        /* Center */ {0.0f, 0.0f, 0.0f},
        /* Radius */ 100.0f,
        /* Height */ 200.0f,
    }},
};

static const dCcD_SrcCyl M_cyl_srcW = {
    // dCcD_SrcGObjInf
    {
        /* Flags             */ 0,
        /* SrcObjAt  Type    */ 0,
        /* SrcObjAt  Atp     */ 0,
        /* SrcObjAt  SPrm    */ 0,
        /* SrcObjTg  Type    */ AT_TYPE_WATER,
        /* SrcObjTg  SPrm    */ cCcD_TgSPrm_Set_e | cCcD_TgSPrm_IsEnemy_e | cCcD_TgSPrm_IsPlayer_e | cCcD_TgSPrm_IsOther_e,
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
        /* SrcGObjTg SPrm    */ 0,
        /* SrcGObjCo SPrm    */ 0,
    },
    // cM3dGCylS
    {{
        /* Center */ {0.0f, 0.0f, 0.0f},
        /* Radius */ 100.0f,
        /* Height */ 200.0f,
    }},
};

}; // namespace daObjFtree

namespace daObjFtree {

static const u8 ret_tree_no[] = {0x0F, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x0F, 0x06, 0x07};

static const u32 message_table[] = {
    0, 0x149F, 0x14A0, 0x14A1, 0, 0, 0, 0, 0, 0, 0x149F, 0x14A0, 0x14A1,
};

// Fraction of the way from the small (0.2) to the full (1.0) size of the big tree.
static inline f32 get_l_ratio(f32 scale) {
    if (scale <= 0.2f) {
        return 0.0f;
    } else if (scale >= 1.0f) {
        return 1.0f;
    } else {
        return (scale - 0.2f) / 0.8f;
    }
}

}; // namespace daObjFtree

const char daObjFtree::Act_c::M_arcname[] = "Vmr";

/* 00000078-000000DC       .text search_heart_part__Q210daObjFtree5Act_cFv */
BOOL daObjFtree::Act_c::search_heart_part() {
    if (mSpawnedHeartPieceProcessId != fpcM_ERROR_PROCESS_ID_e) {
        fopAc_ac_c* item;
        if (!fopAcM_SearchByID(mSpawnedHeartPieceProcessId, &item)) {
            dComIfGs_onEventBit(dSv_event_flag_c::UNK_2E20);
            mSpawnedHeartPieceProcessId = fpcM_ERROR_PROCESS_ID_e;
        }
    }
    return TRUE;
}

/* 000000DC-000001F0       .text launch_heart_part__Q210daObjFtree5Act_cFv */
BOOL daObjFtree::Act_c::launch_heart_part() {
    csXyz angle = shape_angle;
    cXyz scale(1.0f, 1.0f, 1.0f);
    cXyz pos = current.pos;
    angle.y += 9000;
    pos.y += 860.0f;
    fopAc_ac_c* item = (fopAc_ac_c*)fopAcM_fastCreateItem(&pos, dItemNo_HEART_PIECE_e, current.roomNo, &angle, &scale, 1.75f, 30.0f, -2.1f);
    if (item != NULL) {
        mSpawnedHeartPieceProcessId = fopAcM_GetID(item);
        dComIfGs_setEventReg(dSv_event_flag_c::UNK_9B07, param_get_tree_idx());
        item->actor_status = 0x4040;
        mHeartPlaced = 1;
        return TRUE;
    }
    return FALSE;
}

/* 000001F0-00000394       .text place_heart_part__Q210daObjFtree5Act_cFv */
BOOL daObjFtree::Act_c::place_heart_part() {
    if (mXyEventIdx == -1 && dComIfGs_isEventBit(dSv_event_flag_c::UNK_0102) == TRUE &&
        !dComIfGs_isEventBit(dSv_event_flag_c::UNK_2E20) &&
        param_get_tree_idx() == dComIfGs_getEventReg(dSv_event_flag_c::UNK_9B07))
    {
        cXyz offs(0.0f, 1.0f, 310.0f);
        cXyz pos;
        Mtx mtx;
        s16 angleY = shape_angle.y + 9000;
        mDoMtx_stack_c::transS(current.pos.x, current.pos.y, current.pos.z);
        mDoMtx_stack_c::YrotM(angleY);
        MTXCopy(mDoMtx_stack_c::get(), mtx);
        MTXMultVec(mtx, &offs, &pos);
        cXyz scale(1.0f, 1.0f, 1.0f);
        csXyz angle(0, 0, 0);
        fopAc_ac_c* item = (fopAc_ac_c*)fopAcM_fastCreateItem(&pos, dItemNo_HEART_PIECE_e, current.roomNo, &angle, &scale, 0.0f, 0.0f, -2.1f);
        if (item != NULL) {
            mSpawnedHeartPieceProcessId = fopAcM_GetID(item);
            dComIfGs_setEventReg(dSv_event_flag_c::UNK_9B07, param_get_tree_idx());
            return TRUE;
        }
    }
    return FALSE;
}

/* 00000394-00000454       .text Ftree_get_water_pos__10daObjFtreeFP4cXyzP4cXyz */
void daObjFtree::Ftree_get_water_pos(cXyz* o_pos, cXyz* i_treePos) {
    cXyz offs(0.0f, 0.0f, 50.0f);
    Mtx mtx;
    fopAc_ac_c* player = dComIfGp_getPlayer(0);
    s16 angleY = cM_atan2s(i_treePos->x - player->current.pos.x, i_treePos->z - player->current.pos.z);
    mDoMtx_stack_c::transS(player->current.pos.x, player->current.pos.y, player->current.pos.z);
    mDoMtx_stack_c::YrotM(angleY);
    MTXCopy(mDoMtx_stack_c::get(), mtx);
    MTXMultVec(mtx, &offs, o_pos);
}

/* 00000454-000004B8       .text estimate_water__Q210daObjFtree5Act_cFv */
BOOL daObjFtree::Act_c::estimate_water() {
    cXyz waterPos;
    Ftree_get_water_pos(&waterPos, &current.pos);
    f32 dist = 20.0f + m4C8;
    return PSVECSquareDistance(&waterPos, &current.pos) <= dist * dist;
}

/* 000004B8-000004DC       .text Ftree_checkXyEventCallBack__10daObjFtreeFPvi */
s16 daObjFtree::Ftree_checkXyEventCallBack(void*, int i_itemBtn) {
    return dComIfGp_getSelectItem(i_itemBtn) == dItemNo_FOREST_WATER_e;
}

/* 000004DC-000004FC       .text Ftree_XyEventCallBack__10daObjFtreeFPvi */
s16 daObjFtree::Ftree_XyEventCallBack(void* i_this, int i_itemBtn) {
    return ((Act_c*)i_this)->XyEventCallBack(i_itemBtn);
}

/* 000004FC-000005E4       .text XyEventCallBack__Q210daObjFtree5Act_cFi */
s16 daObjFtree::Act_c::XyEventCallBack(int i_itemBtn) {
    if (dComIfGp_getSelectItem(i_itemBtn) == dItemNo_FOREST_WATER_e && !is_brought() && estimate_water()) {
        if (!iam_last()) {
            if (XyEvent_set(mEventCam1Idx)) {
                mEventTimer = 140;
                return mEventCam1Idx;
            }
        } else {
            if (XyEvent_set(mEventCam2Idx)) {
                dComIfGs_onEventBit(dSv_event_flag_c::UNK_0102);
                mEventTimer = 140;
                return mEventCam2Idx;
            }
        }
    }

    if (XyEvent_set(mEventCam0Idx)) {
        return mEventCam0Idx;
    }
    return -1;
}

/* 000005E4-000005F8       .text XyEvent_init__Q210daObjFtree5Act_cFv */
void daObjFtree::Act_c::XyEvent_init() {
    mXyEventIdx = -1;
    mXyEventState = 0;
}

/* 000005F8-0000062C       .text XyEvent_set__Q210daObjFtree5Act_cFs */
BOOL daObjFtree::Act_c::XyEvent_set(short i_eventIdx) {
    if (mXyEventState == 0 && i_eventIdx != -1) {
        mXyEventIdx = i_eventIdx;
        mXyEventState = 1;
        return TRUE;
    }
    return FALSE;
}

/* 0000062C-00000764       .text XyEvent_exe__Q210daObjFtree5Act_cFv */
void daObjFtree::Act_c::XyEvent_exe() {
    switch (mXyEventState) {
    case 1:
        if (eventInfo.checkCommandTalk()) {
            mXyEventState = 2;
            daPy_py_c* player = (daPy_py_c*)dComIfGp_getPlayer(0);
            cXyz offs(0.0f, 1.0f, 108.0f);
            cXyz pos;
            Mtx mtx;
            s16 angleY = shape_angle.y + 9000;
            mDoMtx_stack_c::transS(current.pos.x, current.pos.y, current.pos.z);
            mDoMtx_stack_c::YrotM(angleY);
            MTXCopy(mDoMtx_stack_c::get(), mtx);
            MTXMultVec(mtx, &offs, &pos);
            player->setPlayerPosAndAngle(&pos, (s16)(angleY - 0x8000));
        }
        break;
    case 2:
        if (dComIfGp_evmng_endCheck(mXyEventIdx)) {
            dComIfGp_event_reset();
            XyEvent_init();
        }
        break;
    }
}

/* 00000764-000007A8       .text param_get_tree_idx__Q210daObjFtree5Act_cCFv */
int daObjFtree::Act_c::param_get_tree_idx() const {
    static const u8 ret_num = ARRAY_SIZE(ret_tree_no);
    int idx = daObj::PrmAbstract<int>(this, 4, 0);
    if (idx < ret_num) {
        return ret_tree_no[idx];
    }
    return 0xF;
}

/* 000007A8-000008D8       .text SetJointAnimation__Q210daObjFtree5Act_cFiffi */
BOOL daObjFtree::Act_c::SetJointAnimation(int i_resIdx, float i_rate, float i_morf, int i_endOffset) {
    J3DAnmTransform* bck = (J3DAnmTransform*)dComIfG_getObjectRes(M_arcname, i_resIdx);
    int endOffset = i_endOffset > 0 ? 0 : i_endOffset;
    if (bck == NULL) {
        return FALSE;
    }
    if (endOffset == 0) {
        mpMorf->setAnm(bck, J3DFrameCtrl::EMode_NONE, i_morf, i_rate, 0.0f, -1.0f, NULL);
    } else {
        mpMorf->setAnm(bck, J3DFrameCtrl::EMode_NONE, i_morf, i_rate, 0.0f, (f32)endOffset + (f32)bck->getFrameMax(), NULL);
    }
    return TRUE;
}

/* 000008D8-00000910       .text PlayStopJointAnimation__Q210daObjFtree5Act_cFv */
BOOL daObjFtree::Act_c::PlayStopJointAnimation() {
    return mpMorf->play(NULL, 0, 0) != 0;
}

/* 00000910-0000093C       .text PlayStopColorAnimation__Q210daObjFtree5Act_cFv */
BOOL daObjFtree::Act_c::PlayStopColorAnimation() {
    return mBrkAnm.play() != 0;
}

/* 0000093C-00000A1C       .text set_first_stat__Q210daObjFtree5Act_cFv */
void daObjFtree::Act_c::set_first_stat() {
    if (dComIfGs_isSymbol(2)) {
        if (dComIfGs_isEventBit(dSv_event_flag_c::UNK_0102)) {
            process_init(3, 0);
            mScaleL = 1.0f;
        } else if (!is_brought()) {
            process_init(1, 0);
            mScaleL = 0.2f;
        } else {
            process_init(2, 0);
            mScaleL = 0.2f;
        }
    } else {
        process_init(0, 0);
    }
}

/* 00000A1C-00000C1C       .text set_collision__Q210daObjFtree5Act_cFv */
void daObjFtree::Act_c::set_collision() {
    if (mDrawS == 1 || mDrawL == 1) {
        if (m508.ChkTgHit()) {
            if (mDrawS == 1) {
                daObj::HitSeStart(&current.pos, current.roomNo, &m508, 8);
            } else {
                daObj::HitSeStart(&current.pos, current.roomNo, &m508, 7);
                daObj::HitEff_kikuzu(this, &m508);
            }
            cXyz pos = current.pos;
            dKy_Sound_set(pos, 4, fopAcM_GetID(this), 100);
            m508.ClrTgHit();
        } else if (mDrawS == 1) {
            cXyz pos = current.pos;
            pos.y -= 50.0f;
            m398.SetR(61.0f);
            m398.SetH(96.0f);
            m398.SetC(pos);
            dComIfG_Ccsp()->Set(&m398);
            m4C8 = 61.0f;
            m508.SetR(61.0f);
            m508.SetH(96.0f);
            m508.SetC(current.pos);
            dComIfG_Ccsp()->Set(&m508);
        } else if (mDrawL == 1) {
            m4C8 = 132.0f * mScaleL;
            m508.SetR(m4C8);
            m508.SetH(950.0f * mScaleL);
            m508.SetC(current.pos);
            dComIfG_Ccsp()->Set(&m508);
        }
    }
}

/* 00000C1C-00000D50       .text talk_ct__Q210daObjFtree5Act_cFv */
void daObjFtree::Act_c::talk_ct() {
    mMsgId = fpcM_ERROR_PROCESS_ID_e;
    mpMsg = NULL;
    cXyz attnPos = current.pos;
    cXyz eye = current.pos;
    if (mMode >= 0 && mMode < (int)ARRAY_SIZE(message_table)) {
        switch (message_table[mMode]) {
        case 0x149F:
            eye.y = current.pos.y + 80.0f;
            attnPos.y = current.pos.y + 105.0f;
            attention_info.flags = 0x0800000A;
            break;
        case 0x14A0:
            eye.y = current.pos.y + 90.0f;
            attnPos.y = current.pos.y + 195.0f;
            attention_info.flags = 0x0800000A;
            break;
        case 0x14A1:
            eye.y = current.pos.y + 250.0f;
            attnPos.y = current.pos.y + 200.0f;
            attention_info.flags = 0x08000008;
            break;
        }
    }
    attention_info.position = attnPos;
    eyePos = eye;
}

/* 00000D50-00000F14       .text talk_main__Q210daObjFtree5Act_cFv */
void daObjFtree::Act_c::talk_main() {
    if (mXyEventIdx == -1 && eventInfo.checkCommandTalk()) {
        if (mMsgId == fpcM_ERROR_PROCESS_ID_e) {
            mMsgId = fopMsgM_messageSet(message_table[mMode], this);
            mpMsg = NULL;
        } else if (mpMsg == NULL) {
            mpMsg = fopMsgM_SearchByID(mMsgId);
        } else {
            switch (mpMsg->mStatus) {
            case fopMsgStts_MSG_DISPLAYED_e:
                mpMsg->mStatus = fopMsgStts_MSG_ENDS_e;
                break;
            case fopMsgStts_BOX_CLOSED_e:
                mpMsg->mStatus = fopMsgStts_MSG_DESTROYED_e;
                dComIfGp_event_reset();
                talk_ct();
                break;
            }
        }
    } else if (mMode >= 0 && mMode < (int)ARRAY_SIZE(message_table) && message_table[mMode] != 0) {
        f32 dist = 130.0f + m4C8;
        if (PSVECSquareDistance(&current.pos, &dComIfGp_getPlayer(0)->current.pos) <= dist * dist) {
            talk_ct();
            fopAc_ac_c* player = dComIfGp_getPlayer(0);
            if (player != NULL) {
                cXyz diff = current.pos - player->current.pos;
                s16 angle = cM_atan2s(diff.x, diff.z) - player->shape_angle.y;
                if (angle <= 0) {
                    angle = -angle;
                }
                if (angle <= 0x4000) {
                    eventInfo.onCondition(dEvtCnd_CANTALK_e);
                }
            }
            eventInfo.onCondition(dEvtCnd_CANTALKITEM_e);
        }
    }
}

/* 00000F14-00000FC4       .text get_tev_material0_color__Q210daObjFtree5Act_cFP12J3DModelDataUlPsPsPs */
void daObjFtree::Act_c::get_tev_material0_color(J3DModelData* i_modelData, unsigned long i_idx, short* o_r, short* o_g, short* o_b) {
    J3DMaterial* mat = i_modelData->getJointNodePointer(0)->getMesh();
    if (mat != NULL) {
        *o_r = mat->getTevBlock()->getTevColor(i_idx)->mColor.r;
        *o_g = mat->getTevBlock()->getTevColor(i_idx)->mColor.g;
        *o_b = mat->getTevBlock()->getTevColor(i_idx)->mColor.b;
    }
}

/* 00000FC4-00001070       .text set_tev_color__Q210daObjFtree5Act_cFP12J3DModelDataUlsss */
void daObjFtree::Act_c::set_tev_color(J3DModelData* i_modelData, unsigned long i_idx, short i_r, short i_g, short i_b) {
    for (J3DMaterial* mat = i_modelData->getJointNodePointer(0)->getMesh(); mat != NULL; mat = mat->getNext()) {
        mat->getTevBlock()->getTevColor(i_idx)->mColor.r = i_r;
        mat->getTevBlock()->getTevColor(i_idx)->mColor.g = i_g;
        mat->getTevBlock()->getTevColor(i_idx)->mColor.b = i_b;
    }
}

/* 00001070-000010F0       .text is_broughtID__10daObjFtreeFi */
bool daObjFtree::is_broughtID(int i_id) {
    BOOL ret = TRUE;
    if (!((dComIfGs_getEventReg(dSv_event_flag_c::UNK_9EFF) >> (i_id & 7)) & 1) &&
        !dComIfGs_isEventBit(dSv_event_flag_c::UNK_0102))
    {
        ret = FALSE;
    }
    return ret;
}

/* 000010F0-00001138       .text is_brought__Q210daObjFtree5Act_cFv */
BOOL daObjFtree::Act_c::is_brought() {
    return is_broughtID(param_get_tree_idx());
}

/* 00001138-000011FC       .text set_broughtID__Q210daObjFtree5Act_cFi */
void daObjFtree::Act_c::set_broughtID(int i_id) {
    u8 bit = 1 << (i_id & 7);
    dComIfGs_setEventReg(dSv_event_flag_c::UNK_9EFF, dComIfGs_getEventReg(dSv_event_flag_c::UNK_9EFF) | bit);
    dComIfGs_setEventReg(dSv_event_flag_c::UNK_9AFF, dComIfGs_getEventReg(dSv_event_flag_c::UNK_9AFF) | bit);
    _ftree_seach_info_ info;
    get_ftree_info(&info);
    if (info.count == info.num) {
        dComIfGs_onEventBit(dSv_event_flag_c::UNK_0102);
    }
}

/* 000011FC-00001260       .text set_brought__Q210daObjFtree5Act_cFv */
void daObjFtree::Act_c::set_brought() {
    set_broughtID(param_get_tree_idx());
    mBrought = 1;
}

/* 00001260-000012D0       .text unset_broughtID__Q210daObjFtree5Act_cFi */
void daObjFtree::Act_c::unset_broughtID(int i_id) {
    u8 bit = 1 << (i_id & 7);
    dComIfGs_setEventReg(dSv_event_flag_c::UNK_9EFF, dComIfGs_getEventReg(dSv_event_flag_c::UNK_9EFF) & ~bit);
}

/* 000012D0-00001334       .text unset_brought__Q210daObjFtree5Act_cFv */
void daObjFtree::Act_c::unset_brought() {
    unset_broughtID(param_get_tree_idx());
    mBrought = 0;
}

/* 00001334-000013A0       .text get_ftree_info__Q210daObjFtree5Act_cFPQ210daObjFtree18_ftree_seach_info_ */
void daObjFtree::Act_c::get_ftree_info(daObjFtree::_ftree_seach_info_* o_info) {
    o_info->num = 8;
    o_info->count = 0;
    for (u32 i = 0; i < 8; i++) {
        if (is_broughtID(i)) {
            o_info->count++;
        }
    }
}

/* 000013A0-00001400       .text iam_last__Q210daObjFtree5Act_cFv */
BOOL daObjFtree::Act_c::iam_last() {
    _ftree_seach_info_ info;
    get_ftree_info(&info);
    if (!is_brought() && info.count >= info.num - 1) {
        return TRUE;
    }
    return FALSE;
}

/* 00001400-00001414       .text action_none_init__Q210daObjFtree5Act_cFs */
BOOL daObjFtree::Act_c::action_none_init(short) {
    mDrawS = 0;
    mDrawL = 0;
    return TRUE;
}

/* 00001414-00001418       .text action_none_main__Q210daObjFtree5Act_cFv */
void daObjFtree::Act_c::action_none_main() {}

/* 00001418-000014E8       .text action_waitS_init__Q210daObjFtree5Act_cFs */
BOOL daObjFtree::Act_c::action_waitS_init(short) {
    mDrawS = 1;
    mDrawL = 0;
    unset_brought();
    J3DAnmTevRegKey* brk = (J3DAnmTevRegKey*)dComIfG_getObjectRes(M_arcname, dRes_INDEX_VMR_BRK_VMRMZ_e);
    if (brk != NULL && mBrkAnm.init(mpMorf->getModel()->getModelData(), brk, TRUE, J3DFrameCtrl::EMode_NONE, 1.0f, 0, -1, true, FALSE)) {
        return SetJointAnimation(dRes_INDEX_VMR_BCK_VMRTY_e, 1.0f, 0.0f, 0);
    }
    return FALSE;
}

/* 000014E8-00001608       .text action_waitS_main__Q210daObjFtree5Act_cFv */
void daObjFtree::Act_c::action_waitS_main() {
    if (mEventTimer == 1) {
        BOOL ret;
        if (mXyEventIdx == mEventCam2Idx) {
            ret = process_init(4, 0);
        } else {
            ret = process_init(8, 0);
        }
        if (ret) {
            mEventTimer = 0;
            return;
        }
    }

    int hit = m508.ChkCoHit();
    if (mPrevCoHit == 0 && hit == 1 && process_init(10, 1)) {
        hit = 0;
    } else if ((int)cM_rndF(100.0f) == 0 && mMode == 1) {
        process_init(10, (int)(1.0f + 4.0f * cM_rndF(1.0f)));
    }
    mPrevCoHit = hit;
}

/* 00001608-0000173C       .text action_waitM_init__Q210daObjFtree5Act_cFs */
BOOL daObjFtree::Act_c::action_waitM_init(short) {
    set_brought();
    mDrawS = 1;
    mDrawL = 0;
    J3DAnmTevRegKey* brk = (J3DAnmTevRegKey*)dComIfG_getObjectRes(M_arcname, dRes_INDEX_VMR_BRK_VMRMZ_e);
    if (brk != NULL && mBrkAnm.init(mpMorf->getModel()->getModelData(), brk, TRUE, J3DFrameCtrl::EMode_NONE, -1.0f, 0, -1, true, FALSE) &&
        SetJointAnimation(dRes_INDEX_VMR_BCK_VMRMZ_e, -1.0f, 0.0f, 0))
    {
        mpMorf->setFrame(mpMorf->getEndFrame() - 1.0f);
        return TRUE;
    }
    return FALSE;
}

/* 0000173C-00001878       .text action_waitM_main__Q210daObjFtree5Act_cFv */
void daObjFtree::Act_c::action_waitM_main() {
    if (dComIfGs_getFwaterTimer() == 0) {
        _ftree_seach_info_ info;
        get_ftree_info(&info);
        if (info.num != info.count) {
            process_init(9, 0);
            return;
        }
    }

    if (mMode == 2) {
        int hit = m508.ChkCoHit();
        if (dKy_rain_check()) {
            process_init(11, -1);
        } else if (mPrevCoHit == 0 && hit == 1 && process_init(11, 120)) {
            hit = 0;
        } else if ((int)cM_rndF(90.0f) == 0) {
            process_init(11, (int)(30.0f + 90.0f * cM_rndF(1.0f)));
        }
        mPrevCoHit = hit;
    }
}

/* 00001878-000018AC       .text action_waitL_init__Q210daObjFtree5Act_cFs */
BOOL daObjFtree::Act_c::action_waitL_init(short) {
    mDrawL = 1;
    mDrawS = 0;
    set_brought();
    return TRUE;
}

/* 000018AC-000019BC       .text action_waitL_main__Q210daObjFtree5Act_cFv */
void daObjFtree::Act_c::action_waitL_main() {
    if (mMode == 3) {
        if (dKy_rain_check()) {
            process_init(12, -1);
        } else if ((int)cM_rndF(30.0f) == 0) {
            process_init(12, (int)(100.0f + 80.0f * cM_rndF(1.0f)));
        } else if (mXyEventIdx != -1) {
            process_init(12, -1);
        }
    } else if (mMode == 12) {
        if (!dKy_rain_check() && m69A == -1 && mXyEventIdx == -1) {
            process_init(3, 0);
        }
    }
}

/* 000019BC-00001A4C       .text action_pikupikuS_init__Q210daObjFtree5Act_cFs */
BOOL daObjFtree::Act_c::action_pikupikuS_init(short i_count) {
    s16 count = i_count > 0 ? i_count : 1;
    mDrawS = 1;
    mDrawL = 0;
    m688 = count;
    m68C = 0;
    return SetJointAnimation(dRes_INDEX_VMR_BCK_VMRTY_e, 0.7f + 0.50000006f * cM_rndF(1.0f), 10.0f, 0);
}

/* 00001A4C-00001AF4       .text action_pikupikuS_main__Q210daObjFtree5Act_cFv */
void daObjFtree::Act_c::action_pikupikuS_main() {
    if (PlayStopJointAnimation()) {
        if (m68C < m688) {
            SetJointAnimation(dRes_INDEX_VMR_BCK_VMRTY_e, 0.7f + 0.3f * cM_rndF(1.0f), 10.0f, 0);
        } else {
            process_init(1, 0);
        }
        m68C++;
    }
    action_waitS_main();
}

/* 00001AF4-00001B4C       .text action_pikupikuM_init__Q210daObjFtree5Act_cFs */
BOOL daObjFtree::Act_c::action_pikupikuM_init(short i_duration) {
    set_brought();
    m690 = i_duration;
    m692 = 0;
    m694 = 0;
    mDrawS = 1;
    mDrawL = 0;
    return TRUE;
}

/* 00001B4C-00001C44       .text action_pikupikuM_main__Q210daObjFtree5Act_cFv */
void daObjFtree::Act_c::action_pikupikuM_main() {
    if (m692 < m690 || m690 == -1) {
        m696 = 100.0f * cM_ssin(m694);
        m698 = 300.0f * cM_ssin(m694);
        m694 += 4000;
    } else {
        process_init(2, 0);
    }
    m692++;
    action_waitM_main();
}

/* 00001C44-00001C9C       .text action_pikupikuL_init__Q210daObjFtree5Act_cFs */
BOOL daObjFtree::Act_c::action_pikupikuL_init(short i_duration) {
    set_brought();
    m69A = i_duration;
    m69C = 0;
    m69E = 0;
    mDrawS = 0;
    mDrawL = 1;
    return TRUE;
}

/* 00001C9C-00001D94       .text action_pikupikuL_main__Q210daObjFtree5Act_cFv */
void daObjFtree::Act_c::action_pikupikuL_main() {
    if (m69C < m69A || m69A == -1) {
        m6A0 = 30.0f * cM_ssin(m69E);
        m6A2 = 36.0f * cM_ssin(m69E);
        m69E += 3000;
    } else {
        process_init(3, 0);
    }
    m69C++;
    action_waitL_main();
}

/* 00001D94-00001EAC       .text action_changeSL_init__Q210daObjFtree5Act_cFs */
BOOL daObjFtree::Act_c::action_changeSL_init(short) {
    mDrawS = 1;
    mDrawL = 0;
    J3DAnmTevRegKey* brk = (J3DAnmTevRegKey*)dComIfG_getObjectRes(M_arcname, dRes_INDEX_VMR_BRK_VMRMZ_e);
    if (brk != NULL && mBrkAnm.init(mpMorf->getModel()->getModelData(), brk, TRUE, J3DFrameCtrl::EMode_NONE, 1.0f, 0, -1, true, FALSE) &&
        SetJointAnimation(dRes_INDEX_VMR_BCK_VMRMZ_e, 1.0f, 10.0f, 0))
    {
        set_brought();
        mDoAud_seStart(JA_SE_OBJ_DK_TREE_RECOVER, &current.pos, 0, 0);
        return TRUE;
    }
    return FALSE;
}

/* 00001EAC-00001F0C       .text action_changeSL_main__Q210daObjFtree5Act_cFv */
void daObjFtree::Act_c::action_changeSL_main() {
    BOOL jointStop = PlayStopJointAnimation();
    BOOL colorStop = PlayStopColorAnimation();
    if (jointStop == TRUE && colorStop == TRUE) {
        process_init(5, 0);
    }
}

/* 00001F0C-00001FB4       .text action_changeSL2_init__Q210daObjFtree5Act_cFs */
BOOL daObjFtree::Act_c::action_changeSL2_init(short) {
    mDrawS = 1;
    mDrawL = 0;
    mEffectReq = 1;
    mColorRatio = 0.0f;
    m684 = 30;
    mScaleL = 0.2f;
    get_tev_material0_color(mpMorf->getModel()->getModelData(), 2, &mStartColorS.r, &mStartColorS.g, &mStartColorS.b);
    mColorS.r = mStartColorS.r;
    mColorS.g = mStartColorS.g;
    mColorS.b = mStartColorS.b;
    mColorS.a = mStartColorS.a;
    m69E = 0;
    return TRUE;
}

/* 00001FB4-00002300       .text action_changeSL2_main__Q210daObjFtree5Act_cFv */
void daObjFtree::Act_c::action_changeSL2_main() {
    if (mDrawS) {
        cLib_addCalc(&mColorRatio, 1.0f, 0.2f, 1.0f, 0.007f);
        mColorS.r = mStartColorS.r + (255.0f - mStartColorS.r) * mColorRatio;
        mColorS.g = mStartColorS.g + (255.0f - mStartColorS.g) * mColorRatio;
        mColorS.b = mStartColorS.b + (255.0f - mStartColorS.b) * mColorRatio;
        if (1.0f == mColorRatio) {
            if (m684 > 0) {
                m684--;
            }
            if (m684 == 0) {
                mDrawS = 0;
                mDrawL = 1;
            }
        }
    }

    if (mDrawL) {
        f32 ratio = get_l_ratio(mScaleL);
        cLib_addCalc(&mScaleL, 1.0f, 0.02f, 1.0f, 0.005f);
        mColorL.r = 255.0f + (mOrigColorL.r - 255.0f) * ratio;
        mColorL.g = 255.0f + (mOrigColorL.g - 255.0f) * ratio;
        mColorL.b = 255.0f + (mOrigColorL.b - 255.0f) * ratio;
        if (1.0f == mScaleL) {
            if (process_init(3, 0)) {
                mLaunchTimer = 47;
            }
        }
        m6A0 = 30.0f * cM_ssin(m69E);
        m6A2 = 36.0f * cM_ssin(m69E);
        m69E += 3000;
    }
}

/* 00002300-00002344       .text action_changeLS_init__Q210daObjFtree5Act_cFs */
BOOL daObjFtree::Act_c::action_changeLS_init(short) {
    mDrawS = 0;
    mDrawL = 1;
    mColorRatio = 1.0f;
    mScaleL = 1.0f;
    unset_brought();
    return TRUE;
}

/* 00002344-000025DC       .text action_changeLS_main__Q210daObjFtree5Act_cFv */
void daObjFtree::Act_c::action_changeLS_main() {
    if (mDrawL) {
        f32 ratio = get_l_ratio(mScaleL);
        cLib_addCalc(&mScaleL, 0.2f, 0.02f, 1.0f, 0.005f);
        mColorL.r = 255.0f + (mOrigColorL.r - 255.0f) * ratio;
        mColorL.g = 255.0f + (mOrigColorL.g - 255.0f) * ratio;
        mColorL.b = 255.0f + (mOrigColorL.b - 255.0f) * ratio;
        if (0.2f == mScaleL) {
            mDrawS = 1;
            mDrawL = 0;
        }
    }

    if (mDrawS) {
        cLib_addCalc(&mColorRatio, 0.0f, 0.2f, 1.0f, 0.007f);
        mColorS.r = mStartColorS.r + (255.0f - mStartColorS.r) * mColorRatio;
        mColorS.g = mStartColorS.g + (255.0f - mStartColorS.g) * mColorRatio;
        mColorS.b = mStartColorS.b + (255.0f - mStartColorS.b) * mColorRatio;
        if (0.0f == mColorRatio) {
            process_init(7, 0);
        }
    }
}

/* 000025DC-000026AC       .text action_changeLS2_init__Q210daObjFtree5Act_cFs */
BOOL daObjFtree::Act_c::action_changeLS2_init(short) {
    mDrawS = 1;
    mDrawL = 0;
    J3DAnmTevRegKey* brk = (J3DAnmTevRegKey*)dComIfG_getObjectRes(M_arcname, dRes_INDEX_VMR_BRK_VMRMZ_e);
    if (brk != NULL && mBrkAnm.init(mpMorf->getModel()->getModelData(), brk, TRUE, J3DFrameCtrl::EMode_NONE, -1.0f, 0, -1, true, FALSE)) {
        return SetJointAnimation(dRes_INDEX_VMR_BCK_VMRMZ_e, -0.7f, 10.0f, -20);
    }
    return FALSE;
}

/* 000026AC-0000270C       .text action_changeLS2_main__Q210daObjFtree5Act_cFv */
void daObjFtree::Act_c::action_changeLS2_main() {
    BOOL jointStop = PlayStopJointAnimation();
    BOOL colorStop = PlayStopColorAnimation();
    if (jointStop == TRUE && colorStop == TRUE) {
        process_init(1, 0);
    }
}

/* 0000270C-00002794       .text action_changeSM_init__Q210daObjFtree5Act_cFs */
BOOL daObjFtree::Act_c::action_changeSM_init(short) {
    set_brought();
    if (action_changeSL_init(0) == TRUE) {
        mDoAud_seStart(JA_SE_OBJ_DK_TREE_RECOVER, &current.pos, 0, 0);
        return TRUE;
    }
    return FALSE;
}

/* 00002794-000027F4       .text action_changeSM_main__Q210daObjFtree5Act_cFv */
void daObjFtree::Act_c::action_changeSM_main() {
    BOOL jointStop = PlayStopJointAnimation();
    BOOL colorStop = PlayStopColorAnimation();
    if (jointStop == TRUE && colorStop == TRUE) {
        process_init(2, 0);
    }
}

/* 000027F4-00002840       .text action_changeMS_init__Q210daObjFtree5Act_cFs */
BOOL daObjFtree::Act_c::action_changeMS_init(short) {
    if (action_changeLS2_init(0)) {
        unset_brought();
        return TRUE;
    }
    return FALSE;
}

/* 00002840-00002860       .text action_changeMS_main__Q210daObjFtree5Act_cFv */
void daObjFtree::Act_c::action_changeMS_main() {
    action_changeLS2_main();
}

/* 00002860-00002A4C       .text process_init__Q210daObjFtree5Act_cFis */
BOOL daObjFtree::Act_c::process_init(int i_mode, short i_param) {
    typedef BOOL (Act_c::*InitFunc)(short);
    static const InitFunc init_table[] = {
        &Act_c::action_none_init,
        &Act_c::action_waitS_init,
        &Act_c::action_waitM_init,
        &Act_c::action_waitL_init,
        &Act_c::action_changeSL_init,
        &Act_c::action_changeSL2_init,
        &Act_c::action_changeLS_init,
        &Act_c::action_changeLS2_init,
        &Act_c::action_changeSM_init,
        &Act_c::action_changeMS_init,
        &Act_c::action_pikupikuS_init,
        &Act_c::action_pikupikuM_init,
        &Act_c::action_pikupikuL_init,
    };

    if (i_mode >= 0 && i_mode < (int)ARRAY_SIZE(init_table) && (this->*init_table[i_mode])(i_param)) {
        m696 = 0;
        m698 = 0;
        m6A0 = 0;
        m6A2 = 0;
        mMode = i_mode;
        return TRUE;
    }
    return FALSE;
}

/* 00002A4C-00002BF0       .text process_main__Q210daObjFtree5Act_cFv */
void daObjFtree::Act_c::process_main() {
    typedef void (Act_c::*MainFunc)();
    static const MainFunc main_table[] = {
        &Act_c::action_none_main,
        &Act_c::action_waitS_main,
        &Act_c::action_waitM_main,
        &Act_c::action_waitL_main,
        &Act_c::action_changeSL_main,
        &Act_c::action_changeSL2_main,
        &Act_c::action_changeLS_main,
        &Act_c::action_changeLS2_main,
        &Act_c::action_changeSM_main,
        &Act_c::action_changeMS_main,
        &Act_c::action_pikupikuS_main,
        &Act_c::action_pikupikuM_main,
        &Act_c::action_pikupikuL_main,
    };

    if (mMode >= 0 && mMode < (int)ARRAY_SIZE(main_table)) {
        (this->*main_table[mMode])();
    }
}

/* 00002BF0-00002C14       .text solidHeapCB__Q210daObjFtree5Act_cFP10fopAc_ac_c */
BOOL daObjFtree::Act_c::solidHeapCB(fopAc_ac_c* i_this) {
    return ((Act_c*)i_this)->create_heap();
}

/* 00002C14-00002D94       .text NodeCallBack_Effect__Q210daObjFtree5Act_cFP7J3DNodei */
BOOL daObjFtree::Act_c::NodeCallBack_Effect(J3DNode* i_node, int i_timing) {
    if (mEffectReq == 1 && i_timing == J3DNodeCBCalcTiming_In) {
        cXyz offs(0.0f, 0.0f, 0.0f);
        cXyz pos;
        Mtx mtx;
        J3DJoint* joint = (J3DJoint*)i_node;
        MTXCopy(j3dSys.getModel()->getAnmMtx(joint->getJntNo()), mDoMtx_stack_c::get());
        MTXCopy(mDoMtx_stack_c::get(), mtx);
        MTXMultVec(mtx, &offs, &pos);
        mDoAud_seStart(JA_SE_OBJ_DK_TREE_GROW_UP, &current.pos, 0, 0);
        JPABaseEmitter* emitter0 = dComIfGp_particle_set(dPa_name::ID_AK_SN_HANASAKAFLASH00, &pos);
        JPABaseEmitter* emitter1 = dComIfGp_particle_set(dPa_name::ID_AK_SN_HANASAKAFLASH01, &pos);
        if (emitter0 != NULL && emitter1 != NULL) {
            mEffectReq = 0;
        }
    }
    return TRUE;
}

/* 00002D94-00002DDC       .text Ftree_NodeCallBack_Effect__10daObjFtreeFP7J3DNodei */
BOOL daObjFtree::Ftree_NodeCallBack_Effect(J3DNode* i_node, int i_timing) {
    if (i_timing == J3DNodeCBCalcTiming_In) {
        Act_c* i_this = (Act_c*)j3dSys.getModel()->getUserArea();
        return i_this->NodeCallBack_Effect(i_node, i_timing);
    }
    return TRUE;
}

/* 00002DDC-00002E9C       .text Ftree_NodeCallBack_M__10daObjFtreeFP7J3DNodei */
BOOL daObjFtree::Ftree_NodeCallBack_M(J3DNode* i_node, int i_timing) {
    if (i_timing == J3DNodeCBCalcTiming_In) {
        u16 jntNo = ((J3DJoint*)i_node)->getJntNo();
        J3DModel* model = j3dSys.getModel();
        Act_c* i_this = (Act_c*)model->getUserArea();
        if (i_this != NULL) {
            csXyz rot(i_this->m294, i_this->m296, 0);
            MTXCopy(model->getAnmMtx(jntNo), mDoMtx_stack_c::get());
            mDoMtx_stack_c::ZXYrotM(rot.x, rot.y, rot.z);
            model->setAnmMtx(jntNo, mDoMtx_stack_c::get());
            MTXCopy(mDoMtx_stack_c::get(), J3DSys::mCurrentMtx);
        }
    }
    return TRUE;
}

/* 00002E9C-00002F5C       .text Ftree_NodeCallBack_L__10daObjFtreeFP7J3DNodei */
BOOL daObjFtree::Ftree_NodeCallBack_L(J3DNode* i_node, int i_timing) {
    if (i_timing == J3DNodeCBCalcTiming_In) {
        u16 jntNo = ((J3DJoint*)i_node)->getJntNo();
        J3DModel* model = j3dSys.getModel();
        Act_c* i_this = (Act_c*)model->getUserArea();
        if (i_this != NULL) {
            csXyz rot(0, i_this->m298, i_this->m29A);
            MTXCopy(model->getAnmMtx(jntNo), mDoMtx_stack_c::get());
            mDoMtx_stack_c::ZXYrotM(rot.x, rot.y, rot.z);
            model->setAnmMtx(jntNo, mDoMtx_stack_c::get());
            MTXCopy(mDoMtx_stack_c::get(), J3DSys::mCurrentMtx);
        }
    }
    return TRUE;
}

/* 00002F5C-00003354       .text create_heap__Q210daObjFtree5Act_cFv */
bool daObjFtree::Act_c::create_heap() {
    J3DAnmTransform* tmp_bck_data = (J3DAnmTransform*)dComIfG_getObjectRes(M_arcname, dRes_INDEX_VMR_BCK_VMRTY_e);
    JUT_ASSERT(0x836, tmp_bck_data != NULL);

    J3DModelData* mdl_dataS = (J3DModelData*)dComIfG_getObjectRes(M_arcname, dRes_INDEX_VMR_BDL_VMRTY_e);
    JUT_ASSERT(0x83C, mdl_dataS != NULL);
    if (mdl_dataS == NULL) {
        return false;
    }

    mpMorf = JKR_NEW mDoExt_McaMorf(mdl_dataS, NULL, NULL, tmp_bck_data, J3DFrameCtrl::EMode_NONE, 1.0f, 0, -1, 1, NULL, 0, 0x11020203);
    if (mpMorf == NULL) {
        return false;
    }
    if (mpMorf->getModel() == NULL) {
        return false;
    }
    mpMorf->getModel()->setUserArea((uintptr_t)this);
    mdl_dataS->getJointNodePointer(VMRTY_JNT_SPIN_e)->setCallBack(Ftree_NodeCallBack_Effect);
    mdl_dataS->getJointNodePointer(VMRTY_JNT_ARML_e)->setCallBack(Ftree_NodeCallBack_M);
    mdl_dataS->getJointNodePointer(VMRTY_JNT_ARMR_e)->setCallBack(Ftree_NodeCallBack_M);
    mdl_dataS->getJointNodePointer(VMRTY_JNT_NECK_e)->setCallBack(Ftree_NodeCallBack_M);

    J3DModelData* mdl_dataL = (J3DModelData*)dComIfG_getObjectRes(M_arcname, dRes_INDEX_VMR_BDL_VMRTO_e);
    JUT_ASSERT(0x85B, mdl_dataL != NULL);
    if (mdl_dataL == NULL) {
        return false;
    }

    mpModel = mDoExt_J3DModel__create(mdl_dataL, 0, 0x11020203);
    if (mpModel == NULL) {
        return false;
    }
    mpModel->setUserArea((uintptr_t)this);
    mdl_dataL->getJointNodePointer(VMRTO_JNT_HEAD_e)->setCallBack(Ftree_NodeCallBack_L);

    J3DAnmTevRegKey* brk_data = (J3DAnmTevRegKey*)dComIfG_getObjectRes(M_arcname, dRes_INDEX_VMR_BRK_VMRMZ_e);
    JUT_ASSERT(0x86B, brk_data != NULL);
    if (brk_data == NULL) {
        return false;
    }

    int brkRet = mBrkAnm.init(mdl_dataS, brk_data, TRUE, J3DFrameCtrl::EMode_NONE, 1.0f, 0, -1, false, FALSE);

    get_tev_material0_color(mpMorf->getModel()->getModelData(), 2, &mOrigColorS.r, &mOrigColorS.g, &mOrigColorS.b);
    mColorS.r = mOrigColorS.r;
    mColorS.g = mOrigColorS.g;
    mColorS.b = mOrigColorS.b;
    mColorS.a = mOrigColorS.a;
    get_tev_material0_color(mpModel->getModelData(), 2, &mOrigColorL.r, &mOrigColorL.g, &mOrigColorL.b);
    mColorL.r = mOrigColorL.r;
    mColorL.g = mOrigColorL.g;
    mColorL.b = mOrigColorL.b;
    mColorL.a = mOrigColorL.a;

    return mdl_dataS != NULL && mpMorf != NULL && mpMorf->getModel() != NULL && mdl_dataL != NULL && brk_data != NULL && brkRet;
}

/* 00003354-000035F4       .text _create__Q210daObjFtree5Act_cFv */
cPhs_State daObjFtree::Act_c::_create() {
    fopAcM_ct(this, Act_c);

    cPhs_State phase_state = dComIfG_resLoad(&mPhs, M_arcname);
    if (phase_state == cPhs_COMPLEATE_e) {
        if (!fopAcM_entrySolidHeap(this, solidHeapCB, 0)) {
            return cPhs_ERROR_e;
        }

        mTreeIdx = param_get_tree_idx();
        mHeartPlaced = 0;
        mSpawnedHeartPieceProcessId = fpcM_ERROR_PROCESS_ID_e;
        set_first_stat();
        talk_ct();

        cXyz gndPos(current.pos.x, current.pos.y + 100.0f, current.pos.z);
        mGndChk.SetPos(&gndPos);
        mGndChk.SetActorPid(fopAcM_GetID(this));
        mGroundY = dComIfG_Bgsp()->GroundCross(&mGndChk);

        set_mtx();
        fopAcM_SetMtx(this, mpMorf->getModel()->getBaseTRMtx());
        fopAcM_setCullSizeBox(this, -300.0f, 0.0f, -300.0f, 300.0f, 1000.0f, 300.0f);

        m35C.Init(0xFF, 0xFF, this);
        m398.Set(M_cyl_srcW);
        m398.SetStts(&m35C);
        m398.SetTgVec((cXyz&)cXyz::Zero);
        m398.OnTgNoHitMark();

        m4CC.Init(0xFF, 0xFF, this);
        m508.Set(M_cyl_src);
        m508.SetStts(&m4CC);
        m508.SetTgVec((cXyz&)cXyz::Zero);
        m508.OnTgNoHitMark();

        XyEvent_init();
        eventInfo.setXyCheckCB(Ftree_checkXyEventCallBack);
        eventInfo.setXyEventCB(Ftree_XyEventCallBack);
        mEventCam0Idx = dComIfGp_evmng_getEventIdx("morinoki_camera0");
        mEventCam1Idx = dComIfGp_evmng_getEventIdx("morinoki_camera1");
        mEventCam2Idx = dComIfGp_evmng_getEventIdx("morinoki_camera2");
    }

    return phase_state;
}

/* 00003FB8-00004004       .text _delete__Q210daObjFtree5Act_cFv */
bool daObjFtree::Act_c::_delete() {
    if (mBrought) {
        set_brought();
    }
    dComIfG_resDelete(&mPhs, M_arcname);
    return true;
}

/* 00004004-00004144       .text set_mtx__Q210daObjFtree5Act_cFv */
void daObjFtree::Act_c::set_mtx() {
    mpMorf->getModel()->setBaseScale(scale);
    mDoMtx_stack_c::transS(current.pos.x, current.pos.y, current.pos.z);
    mDoMtx_stack_c::ZXYrotM(shape_angle.x, shape_angle.y, shape_angle.z);
    mpMorf->getModel()->setBaseTRMtx(mDoMtx_stack_c::get());
    MTXCopy(mDoMtx_stack_c::get(), m2A8);

    cXyz scaleL(scale.x * mScaleL, scale.y * mScaleL, scale.z * mScaleL);
    mpModel->setBaseScale(scaleL);
    mDoMtx_stack_c::transS(current.pos.x, current.pos.y, current.pos.z);
    mDoMtx_stack_c::ZXYrotM(shape_angle.x, shape_angle.y, shape_angle.z);
    mpModel->setBaseTRMtx(mDoMtx_stack_c::get());
    MTXCopy(mDoMtx_stack_c::get(), m2A8);
    mpModel->calc();
}

/* 00004144-000042C4       .text _execute__Q210daObjFtree5Act_cFv */
bool daObjFtree::Act_c::_execute() {
    if (mMode == 0) {
        return true;
    }

    search_heart_part();
    talk_main();
    set_mtx();
    process_main();
    set_collision();
    fopAcM_rollPlayerCrash(this, m4C8, 7);

    s16 stepM = mMode == 11 ? 1 : 30;
    cLib_addCalcAngleS2(&m294, m696, stepM, 0x1000);
    cLib_addCalcAngleS2(&m296, m698, stepM, 0x1000);
    s16 stepL = (mMode == 12 || mMode == 5) ? 1 : 10;
    cLib_addCalcAngleS2(&m298, m6A0, stepL, 0x1000);
    cLib_addCalcAngleS2(&m29A, m6A2, stepL, 0x1000);

    XyEvent_exe();

    if (mHeartPlaced == 0) {
        mHeartPlaced = place_heart_part();
    }
    if (mLaunchTimer == 1 && launch_heart_part()) {
        mLaunchTimer = 0;
    }
    if (mEventTimer > 1) {
        mEventTimer--;
    }
    if (mLaunchTimer > 1) {
        mLaunchTimer--;
    }
    return true;
}

/* 000042C4-0000455C       .text _draw__Q210daObjFtree5Act_cFv */
bool daObjFtree::Act_c::_draw() {
    if (mMode == 0) {
        return true;
    }

    if (mDrawS == 1) {
        g_env_light.settingTevStruct(TEV_TYPE_ACTOR, &current.pos, &tevStr);
        g_env_light.setLightTevColorType(mpMorf->getModel(), &tevStr);
        dComIfGd_setListBG();
        if (mMode == 5 || mMode == 6) {
            mpMorf->getModel()->getModelData()->getMaterialTable().removeTevRegAnimator(mBrkAnm.getBrkAnm());
            set_tev_color(mpMorf->getModel()->getModelData(), 2, mColorS.r, mColorS.g, mColorS.b);
        } else {
            mBrkAnm.entry(mpMorf->getModel()->getModelData());
        }
        mpMorf->updateDL();
        dComIfGd_setList();

        cXyz shadowPos = current.pos;
        dComIfGd_setSimpleShadow2(&shadowPos, mGroundY, 75.0f, mGndChk, shape_angle.y, 1.0f, dDlst_shadowControl_c::getSimpleTex());
    }

    if (mDrawL == 1) {
        g_env_light.settingTevStruct(TEV_TYPE_BG0, &current.pos, &tevStr);
        g_env_light.setLightTevColorType(mpModel, &tevStr);
        dComIfGd_setListBG();
        set_tev_color(mpModel->getModelData(), 2, mColorL.r, mColorL.g, mColorL.b);
        mDoExt_modelUpdateDL(mpModel);
        dComIfGd_setList();

        f32 ratio = get_l_ratio(mScaleL);
        cXyz shadowPos = current.pos;
        dComIfGd_setSimpleShadow2(&shadowPos, mGroundY, 75.0f * (1.0f + 2.5f * ratio), mGndChk, shape_angle.y, 1.0f, dDlst_shadowControl_c::getSimpleTex());
    }

    return true;
}

namespace daObjFtree {
namespace {
/* 0000455C-0000457C       .text Mthd_Create__Q210daObjFtree27@unnamed@d_a_obj_ftree_cpp@FPv */
cPhs_State Mthd_Create(void* i_this) {
    return ((daObjFtree::Act_c*)i_this)->_create();
}

/* 0000457C-000045A0       .text Mthd_Delete__Q210daObjFtree27@unnamed@d_a_obj_ftree_cpp@FPv */
BOOL Mthd_Delete(void* i_this) {
    return ((daObjFtree::Act_c*)i_this)->_delete();
}

/* 000045A0-000045C4       .text Mthd_Execute__Q210daObjFtree27@unnamed@d_a_obj_ftree_cpp@FPv */
BOOL Mthd_Execute(void* i_this) {
    return ((daObjFtree::Act_c*)i_this)->_execute();
}

/* 000045C4-000045E8       .text Mthd_Draw__Q210daObjFtree27@unnamed@d_a_obj_ftree_cpp@FPv */
BOOL Mthd_Draw(void* i_this) {
    return ((daObjFtree::Act_c*)i_this)->_draw();
}

/* 000045E8-000045F0       .text Mthd_IsDelete__Q210daObjFtree27@unnamed@d_a_obj_ftree_cpp@FPv */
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
}; // namespace daObjFtree

actor_process_profile_definition g_profile_Obj_Ftree = {
    /* Layer ID     */ fpcLy_CURRENT_e,
    /* List ID      */ 0x0003,
    /* List Prio    */ fpcPi_CURRENT_e,
    /* Proc Name    */ fpcNm_Obj_Ftree_e,
    /* Proc SubMtd  */ &g_fpcLf_Method.base,
    /* Size         */ sizeof(daObjFtree::Act_c),
    /* Size Other   */ 0,
    /* Parameters   */ 0,
    /* Leaf SubMtd  */ &g_fopAc_Method.base,
    /* Draw Prio    */ fpcDwPi_Obj_Ftree_e,
    /* Actor SubMtd */ &daObjFtree::Mthd_Table,
    /* Status       */ fopAcStts_CULL_e | fopAcStts_UNK40000_e,
    /* Group        */ fopAc_ACTOR_e,
    /* Cull Type    */ fopAc_CULLBOX_CUSTOM_e,
};
