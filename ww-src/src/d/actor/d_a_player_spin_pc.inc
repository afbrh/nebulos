// PC: light and particles of the spin attacks (display.ini "spin_effects", see pc/hd_effects.h).
// Charging (B held): the sword glows brighter and brighter, with sparks gathering at its tip.
// Release (spin attack, also from the stick turn and the combo finisher): a flash of light around
// Link, sparks flying from the blade all along the turn, a wider trail and more dust. Hurricane
// spin: a pulsing light and sparks the whole time it lasts.

#include "pc/hd_effects.h"
#include <cmath>

namespace {

// Light colors (0..600 like the game's point lights) and particle tints per weapon.
struct PcSpinColor {
    s16 r, g, b;
    GXColor prm;
};

}  // namespace

static const PcSpinColor* pc_spin_color(bool weapon, bool power, bool normal, bool final_sword) {
    static const PcSpinColor normal_c = {380, 600, 380, {0xC8, 0xFF, 0xA0, 0xFF}};
    static const PcSpinColor master_c = {380, 440, 600, {0xB4, 0xC8, 0xFF, 0xFF}};
    static const PcSpinColor final_c = {260, 340, 600, {0x8C, 0xA0, 0xFF, 0xFF}};
    static const PcSpinColor power_c = {520, 600, 260, {0xE6, 0xFF, 0x78, 0xFF}};
    static const PcSpinColor weapon_c = {600, 500, 360, {0xFF, 0xDC, 0xA0, 0xFF}};
    if (weapon) {
        return &weapon_c;
    }
    if (power) {
        return &power_c;
    }
    if (normal) {
        return &normal_c;
    }
    return final_sword ? &final_c : &master_c;
}

// Tints an emitter with the weapon's color (the particle colors are multiplied by it).
static void pc_spin_tint(JPABaseEmitter* emitter, const PcSpinColor* color) {
    if (emitter != NULL) {
        emitter->setGlobalPrmColor(color->prm.r, color->prm.g, color->prm.b);
        emitter->setGlobalEnvColor(color->prm.r, color->prm.g, color->prm.b);
    }
}

// A burst of sparks: the effect is a continuous emitter (the game ends it itself where it uses it),
// stopped after a few frames so that the sparks die out instead of rising forever.
static void pc_spin_sparks(u16 id, const cXyz* pos, int roomNo, const PcSpinColor* color) {
    JPABaseEmitter* emitter = dComIfGp_particle_setP1(id, pos, NULL, NULL, 0xFF, NULL, roomNo);
    if (emitter != NULL) {
        emitter->setMaxFrame(6);
        emitter->setPcRateMul(2.0f);
        pc_spin_tint(emitter, color);
    }
}

void daPy_lk_c::pcSpinEffects() {
    const int proc = mCurProc;
    const int prev = mPcSpinPrevProc;
    mPcSpinPrevProc = proc;
    if (proc != prev) {
        mPcSpinTimer = 0;
    } else if (mPcSpinTimer < 0x7FFF) {
        mPcSpinTimer++;
    }

    if (!pc_display_spin_effects()) {
        mPcSpinTipCb.remove();
        mPcSpinFlash = -1;
        mPcSpinLight.mPower = 0.0f;
        return;
    }

    const bool sword = mEquipItem == daPyItem_SWORD_e;
    const bool charging = proc == daPyProc_CUT_TURN_MOVE_e;
    const bool turn = proc == daPyProc_CUT_TURN_e;
    const bool roll = proc == daPyProc_CUT_ROLL_e;
    const PcSpinColor* color = pc_spin_color(!sword, roll || checkNoResetFlg1(daPyFlg1_SOUP_POWER_UP),
                                             checkNormalSwordEquip(), checkFinalMasterSwordEquip());
    f32 power = 0.0f;

    // Charging: the blade lights up over a second, then pulses; a stream of sparks at its tip.
    if (charging) {
        f32 t = mPcSpinTimer / 30.0f;
        if (t > 1.0f) {
            t = 1.0f;
        }
        power = 40.0f + 200.0f * t + 40.0f * t * cM_ssin(mPcSpinTimer * 0x1400);
        mPcSpinLightPos = mSwordTopPos;
        if (mPcSpinTipCb.getEmitter() == NULL && sword) {
            dComIfGp_particle_setP1(dPa_name::ID_IT_JN_ARWG_TSUBU00, &mSwordTopPos, NULL, NULL, 0xFF, &mPcSpinTipCb,
                                    fopAcM_GetRoomNo(this), &color->prm, &color->prm);
        }
        if (mPcSpinTimer == 30) {
            // Fully charged: a burst of sparks and a pulse of light.
            pc_spin_sparks(dPa_name::ID_AK_JN_ELEMENTHIBANA00, &mSwordTopPos, fopAcM_GetRoomNo(this), color);
            mPcSpinFlash = 0;
            mPcSpinFlashPower = 350.0f;
        }
    } else {
        mPcSpinTipCb.remove();
    }

    // Release: a flash of light, stronger after a full charge.
    if ((turn || roll) && mPcSpinTimer == 0) {
        mPcSpinFlash = 0;
        if (roll) {
            mPcSpinFlashPower = 800.0f;
        } else if (prev == daPyProc_CUT_TURN_MOVE_e) {
            mPcSpinFlashPower = 900.0f;
        } else {
            mPcSpinFlashPower = 650.0f;
        }
        if (!sword) {
            mPcSpinFlashPower *= 0.6f;
        }
        // A flash of light from the blade.
        {
            cXyz center(current.pos.x, current.pos.y + 50.0f, current.pos.z);
            pc_spin_tint(dComIfGp_particle_setP1(dPa_name::ID_AK_JN_CRITICALHITFLASH, &center, NULL, NULL, 0xFF, NULL,
                                                 fopAcM_GetRoomNo(this)),
                         color);
        }
        // More dust and grass around the feet (the ring of the spin).
        JPABaseEmitter* dust[] = {m32E4.getEmitter(), m32F0.getEmitter(), mSmokeEcallBack.getEmitter()};
        for (JPABaseEmitter* emitter : dust) {
            if (emitter != NULL) {
                emitter->setPcRateMul(3.0f);
            }
        }
    }

    // Sparks flying off the blade all along the turn.
    if ((turn && mPcSpinTimer < 16) || roll) {
        {
            pc_spin_sparks(dPa_name::ID_AK_JN_ELEMENTHIBANA00, &mSwordTopPos, fopAcM_GetRoomNo(this), color);
        }
    }

    // The flash keeps the color of the attack that made it (the hurricane spin ends on the sword's).
    static const PcSpinColor* s_flashColor = NULL;
    if (mPcSpinFlash == 0) {
        s_flashColor = color;
    }
    if (mPcSpinFlash >= 0 && s_flashColor != NULL && !roll && !charging) {
        color = s_flashColor;
    }
    if (mPcSpinFlash >= 0) {
        f32 flash = mPcSpinFlashPower * std::exp(-mPcSpinFlash / 4.5f);
        if (flash > power) {
            power = flash;
            mPcSpinLightPos.set(current.pos.x, current.pos.y + 70.0f, current.pos.z);
        }
        if (++mPcSpinFlash > 20) {
            mPcSpinFlash = -1;
        }
    }
    // Hurricane spin: a strong light that pulses while Link whirls.
    if (roll) {
        f32 whirl = 380.0f + 100.0f * cM_ssin(mPcSpinTimer * 0x1800);
        if (whirl > power) {
            power = whirl;
            mPcSpinLightPos.set(current.pos.x, current.pos.y + 70.0f, current.pos.z);
        }
    }

    mPcSpinLight.mPos = mPcSpinLightPos;
    mPcSpinLight.mColor.r = color->r;
    mPcSpinLight.mColor.g = color->g;
    mPcSpinLight.mColor.b = color->b;
    mPcSpinLight.mPower = power;
}

void daPy_lk_c::pcSpinEffectsEnd() {
    mPcSpinTipCb.remove();
    dKy_plight_cut(&mPcSpinLight);
}
