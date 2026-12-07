/**
 * d_minigame_terminater.cpp
 * Boating Course - Completion text
 */

#include "d/dolzel.h" // IWYU pragma: keep
#include "d/d_minigame_terminater.h"
#include "f_op/f_op_msg.h"
#include "f_op/f_op_msg_mng.h"
#include "JSystem/J2DGraph/J2DOrthoGraph.h"
#include "JSystem/J2DGraph/J2DPicture.h"
#include "JSystem/J2DGraph/J2DScreen.h"
#include "SSystem/SComponent/c_math.h"
#include "d/d_meter.h"
#include "m_Do/m_Do_audio.h"
#include "stdio.h"

// Decompiled from the GZLP01 assembly (NonMatching).

// Same layout as fopMsg_prm_MGameTerm in f_op_msg_mng.cpp (filled by fop_MGameTerm_create).
struct dMgtem_prm_c : public fopMsg_prm_class {
    /* 0x1C */ u32 mTime;
    /* 0x20 */ u32 mRupee;
    /* 0x24 */ u16 field_0x24;
    /* 0x26 */ u16 mFinishType;
}; // Size: 0x28

s16 dMgtem_perfect_tex = 8;
s16 dMgtem_failed_tex = 8;
s16 dMgtem_yougot_tex = 6;
s16 dMgtem_remain_tex = 13;

// Pane tags per PAL language (0: English/default, 1: German, 2: French, 3: Spanish, 4: Italian).
// The perfect tables of every language are prefixes of this one.
static const u32 l_perfect[] = {
    'pep', 'pee', 'per', 'pef', 'pee2', 'pec', 'pet', 'peex', 'pet2', 'pee3',
};
static const u32 l_perfect_nt[] = {
    'ntt0', 'ntt1', 'ntt2', 'ntt3', 'ntt4', 'ntt5', 'ntt6', 'ntt7', 'ntt8', 'ntt9',
};
static const u32 l_perfect_nk[] = {
    'ntk0', 'ntk1', 'ntk2', 'ntk3', 'ntk4', 'ntk5', 'ntk6', 'ntk7', 'ntk8', 'ntk9',
};

static const u32 l_failed0[] = {'fae', 'fal', 'fai', 'faa', 'faf', 'fau', 'fao', 'fay'};
static const u32 l_failed1[] = {
    'faex', 'fam', 'fau2', 'fat', 'fad', 'fae', 'fal', 'fai', 'faa', 'faf', 'fau', 'fao', 'fay',
};
static const u32 l_failed2[] = {
    'faex', 'fae3', 'fal2', 'fau2', 'fao2', 'fac', 'fae2', 'fat', 'fad',
    'fae', 'fal', 'fai', 'faa', 'faf', 'fau', 'fao', 'fay',
};
static const u32 l_failed3[] = {'fai', 'faa', 'faf', 'fau', 'fao', 'fay'};
static const u32 l_failed4[] = {
    'faex', 'fao2', 'fat', 'fau2', 'fad', 'fae', 'fal', 'fai', 'faa', 'faf', 'fau', 'fao', 'fay',
};
static const u32* const l_failed[] = {l_failed0, l_failed1, l_failed2, l_failed3, l_failed4};

// The failure screen hides 'yoy' together with the remaining time panes; the success screen uses
// the tables from index 1 ('yoy' is part of the "you got" text there).
static const u32 l_remain0[] = {
    'yoy', 'ree2', 'rem2', 'rei3', 'ret', 'reg', 'ren2', 'rei2', 'ren1', 'rei1', 'rea', 'rem1', 'ree1', 'rer',
};
static const u32 l_remain1[] = {
    'yoy', 'ret2', 'rei4', 'ree2', 'rem2', 'rei3', 'ret', 'reg', 'ren2', 'rei2', 'ren1', 'rei1', 'rea', 'rem1', 'ree1', 'rer',
};
static const u32 l_remain2[] = {
    'yoy', 'rem2', 'rei3', 'ret', 'reg', 'ren2', 'rei2', 'ren1', 'rei1', 'rea', 'rem1', 'ree1', 'rer',
};
static const u32 l_remain3[] = {
    'yoy', 'ree3', 'ree2', 'rem2', 'rei3', 'ret', 'reg', 'ren2', 'rei2', 'ren1', 'rei1', 'rea', 'rem1', 'ree1', 'rer',
};
static const u32* const l_remain[] = {l_remain0, l_remain1, l_remain2, l_remain3, l_remain3};

static const u32 l_remainK0[] = {
    'rke2', 'rkm2', 'rki3', 'rkt', 'rkg', 'rkn2', 'rki2', 'rkn1', 'rki1', 'rka', 'rkm1', 'rke1', 'rkr',
};
static const u32 l_remainK1[] = {
    'rkt2', 'rki4', 'rke2', 'rkm2', 'rki3', 'rkt', 'rkg', 'rkn2', 'rki2', 'rkn1', 'rki1', 'rka', 'rkm1', 'rke1', 'rkr',
};
static const u32 l_remainK2[] = {
    'rkm2', 'rki3', 'rkt', 'rkg', 'rkn2', 'rki2', 'rkn1', 'rki1', 'rka', 'rkm1', 'rke1', 'rkr',
};
static const u32 l_remainK3[] = {
    'rke3', 'rke2', 'rkm2', 'rki3', 'rkt', 'rkg', 'rkn2', 'rki2', 'rkn1', 'rki1', 'rka', 'rkm1', 'rke1', 'rkr',
};
static const u32* const l_remainK[] = {l_remainK0, l_remainK1, l_remainK2, l_remainK3, l_remainK3};

static const u32 l_yougot0[] = {'yoy', 'yoo1', 'you', 'yog', 'yoo2', 'yot'};
static const u32 l_yougot1[] = {'yoy', 'yoo1', 'you', 'yog', 'yoo2', 'yot', 'yol', 'yot2', 'yos', 'yot3'};
static const u32 l_yougot2[] = {
    'yoy', 'yoo1', 'you', 'yog', 'yoo2', 'yot', 'yoe', 'yoz', 'yog2', 'yoa', 'yog3', 'yon', 'yoe2',
};
static const u32 l_yougot3[] = {'yoy', 'yoo1', 'you', 'yog', 'yoo2', 'yot', 'yoa', 'yod', 'yoo3'};
static const u32 l_yougot4[] = {
    'yoy', 'yoo1', 'you', 'yog', 'yoo2', 'yot', 'yoex', 'yon', 'you2', 'yot2', 'yoo3',
};
static const u32* const l_yougot[] = {l_yougot0, l_yougot1, l_yougot2, l_yougot3, l_yougot4};

// Panes that only exist on the success screen (hidden on the failure screen).
static const u32 l_success_only[] = {
    'dmpe', 'num6', 'num5', 'num4', 'num3', 'num2', 'num1', 'nmd2', 'nmd1',
    'nuk6', 'nuk5', 'nuk4', 'nuk3', 'nuk2', 'nuk1', 'ndk2', 'ndk1',
    'rpx', 'rpxk', 'nt00', 'nk00', 'dmmy',
};

static int dMgtem_getLanguage() {
#if VERSION == VERSION_PAL
    u8 lang = dComIfGs_getPalLanguage();
    if (lang >= 1 && lang <= 4) {
        return lang;
    }
#endif
    return 0;
}

static void dMgtem_hidePane(J2DScreen* scrn, u32 tag) {
    J2DPane* pane = scrn->search(tag);
    if (pane != NULL) {
        pane->hide();
    }
}

static inline f32 dMgtem_ratio(int num, int den) {
    return ((f32)num * (f32)num) / ((f32)den * (f32)den);
}

/* 80206FC0-80207164       .text _create__22dMinigame_Terminater_cFv */
cPhs_State dMinigame_Terminater_c::_create() {
    cPhs_State phase_state = dComIfG_resLoad(&mPhs, "Mgtem");
    if (phase_state != cPhs_COMPLEATE_e) {
        return phase_state;
    }

    dRes_info_c* resInfo = dComIfG_getObjectResInfo("Mgtem");
    JUT_ASSERT(102, resInfo != NULL);

    mHeap = mDoExt_createSolidHeapFromGameToCurrent(0xE230, 0x20);
    if (mHeap == NULL) {
        return cPhs_ERROR_e;
    }

    mTerminaterScrnDraw = JKR_NEW dDlst_TerminaterScrnDraw_c();

#if VERSION == VERSION_PAL
    u8 lang = dComIfGs_getPalLanguage();
    if (lang == 1) {
        dMgtem_perfect_tex = 8;
        dMgtem_failed_tex = 13;
        dMgtem_yougot_tex = 10;
        dMgtem_remain_tex = 15;
    } else if (lang == 2) {
        dMgtem_perfect_tex = 8;
        dMgtem_failed_tex = 17;
        dMgtem_yougot_tex = 13;
        dMgtem_remain_tex = 12;
    } else if (lang == 3) {
        dMgtem_perfect_tex = 10;
        dMgtem_failed_tex = 6;
        dMgtem_yougot_tex = 9;
        dMgtem_remain_tex = 14;
    } else if (lang == 4) {
        dMgtem_perfect_tex = 9;
        dMgtem_failed_tex = 13;
        dMgtem_yougot_tex = 11;
        dMgtem_remain_tex = 14;
    } else {
        dMgtem_perfect_tex = 8;
        dMgtem_failed_tex = 8;
        dMgtem_yougot_tex = 6;
        dMgtem_remain_tex = 13;
    }

    char resname[32];
    sprintf(resname, "ship_race2_%d.blo", lang);
    mTerminaterScrnDraw->setScreen(resname, resInfo->getArchive());
#else
    mTerminaterScrnDraw->setScreen("ship_race2.blo", resInfo->getArchive());
#endif
    mDoExt_restoreCurrentHeap();
    mDoExt_adjustSolidHeap(mHeap);

    dMgtem_prm_c* prm = (dMgtem_prm_c*)fopMsgM_GetAppend(this);
    field_0x11a = prm->field_0x24;
    mFinishType = prm->mFinishType;
    mResultTime = prm->mTime;
    mResultRupee = prm->mRupee;

    if (mFinishType == 2 || mFinishType == 1) {
        mTerminaterScrnDraw->setScrnSuccess(mResultRupee, mResultTime);
    } else {
        mTerminaterScrnDraw->setScrnFailed();
    }

    mTimer = 330;
    mStatus = 1;
    return cPhs_COMPLEATE_e;
}

/* 80207164-8020725C       .text _execute__22dMinigame_Terminater_cFv */
BOOL dMinigame_Terminater_c::_execute() {
    if (mTimer > 240) {
        mTimer--;
        return TRUE;
    }

    if (mFinishType == 2) {
        if (mTimer > 0) {
            mTerminaterScrnDraw->animeSuccess();
            mTerminaterScrnDraw->animePerfect();
            mTimer--;
        } else {
            mStatus = 3;
        }
    } else if (mFinishType == 1) {
        if (mTimer > 0) {
            mTerminaterScrnDraw->animeSuccess();
            mTimer--;
        } else {
            mStatus = 3;
        }
    } else {
        if (mTimer > 0) {
            if (mTimer < 120) {
                mTerminaterScrnDraw->animeFailed2();
            } else {
                mTerminaterScrnDraw->animeFailed1();
            }
            mTimer--;
        } else {
            mStatus = 3;
        }
    }

    return TRUE;
}

/* 8020725C-802072CC       .text _draw__22dMinigame_Terminater_cFv */
BOOL dMinigame_Terminater_c::_draw() {
    if (mFinishType == 2 || mFinishType == 1) {
        mTerminaterScrnDraw->setAlphaSuccess();
    } else {
        mTerminaterScrnDraw->setAlphaFailed();
    }
    dComIfGd_set2DOpa(mTerminaterScrnDraw);
    return TRUE;
}

/* 802072CC-80207318       .text _delete__22dMinigame_Terminater_cFv */
BOOL dMinigame_Terminater_c::_delete() {
    if (mHeap != NULL) {
        mDoExt_destroySolidHeap(mHeap);
    }
    dComIfG_resDelete(&mPhs, "Mgtem");
    return TRUE;
}

/* 80207318-802073C4       .text setScreen__26dDlst_TerminaterScrnDraw_cFPCcP10JKRArchive */
void dDlst_TerminaterScrnDraw_c::setScreen(const char* i_layoutName, JKRArchive* i_archive) {
    mpScrn = JKR_NEW J2DScreen();
    mpScrn->set(i_layoutName, i_archive);
}

/* 802073C4-8020789C       .text setScrnFailed__26dDlst_TerminaterScrnDraw_cFv */
void dDlst_TerminaterScrnDraw_c::setScrnFailed() {
    int lang = dMgtem_getLanguage();
    int i;

    for (i = 0; i < dMgtem_perfect_tex; i++) {
        dMgtem_hidePane(mpScrn, l_perfect[i]);
    }

    const u32* failed = l_failed[lang];
    for (i = 0; i < dMgtem_failed_tex; i++) {
        fopMsgM_setPaneData(&mFailed[i], mpScrn, failed[i]);
        getRotate(&mFailed[i]);
        mRemain[i].mUserArea = 0;
        mRemainK[i].mUserArea = 0;
    }

    const u32* remain = l_remain[lang];
    for (i = 0; i < dMgtem_remain_tex + 1; i++) {
        dMgtem_hidePane(mpScrn, remain[i]);
    }
    const u32* remainK = l_remainK[lang];
    for (i = 0; i < dMgtem_remain_tex; i++) {
        dMgtem_hidePane(mpScrn, remainK[i]);
    }

    for (i = 0; i < 10; i++) {
        dMgtem_hidePane(mpScrn, l_perfect_nt[i]);
        dMgtem_hidePane(mpScrn, l_perfect_nk[i]);
    }

    for (i = 0; i < (int)ARRAY_SIZE(l_success_only); i++) {
        dMgtem_hidePane(mpScrn, l_success_only[i]);
    }
}

/* 8020789C-8020805C       .text setScrnSuccess__26dDlst_TerminaterScrnDraw_cFii */
void dDlst_TerminaterScrnDraw_c::setScrnSuccess(int i_rupee, int i_time) {
    int lang = dMgtem_getLanguage();
    int i;

    for (i = 0; i < dMgtem_perfect_tex; i++) {
        fopMsgM_setPaneData(&mPerfect[i], mpScrn->search(l_perfect[i]));
    }

    const u32* failed = l_failed[lang];
    for (i = 0; i < dMgtem_failed_tex; i++) {
        dMgtem_hidePane(mpScrn, failed[i]);
    }

    const u32* yougot = l_yougot[lang];
    for (i = 0; i < dMgtem_yougot_tex; i++) {
        fopMsgM_setPaneData(&mYouGot[i], mpScrn, yougot[i]);
    }

    const u32* remain = l_remain[lang] + 1;
    const u32* remainK = l_remainK[lang];
    for (i = 0; i < dMgtem_remain_tex; i++) {
        fopMsgM_setPaneData(&mRemain[i], mpScrn, remain[i]);
        fopMsgM_setPaneData(&mRemainK[i], mpScrn, remainK[i]);
    }

    for (i = 0; i < 10; i++) {
        fopMsgM_setPaneData(&mPerfectNt[i], mpScrn->search(l_perfect_nt[i]));
        fopMsgM_setPaneData(&mPerfectNk[i], mpScrn->search(l_perfect_nk[i]));
    }

    fopMsgM_setPaneData(&mPerfectBase, mpScrn->search('dmpe'));
    fopMsgM_setPaneData(&mNum[0], mpScrn->search('num6'));
    fopMsgM_setPaneData(&mNum[1], mpScrn->search('num5'));
    fopMsgM_setPaneData(&mNum[2], mpScrn->search('nmd2'));
    fopMsgM_setPaneData(&mNum[3], mpScrn->search('num4'));
    fopMsgM_setPaneData(&mNum[4], mpScrn->search('num3'));
    fopMsgM_setPaneData(&mNum[5], mpScrn->search('nmd1'));
    fopMsgM_setPaneData(&mNum[6], mpScrn->search('num2'));
    fopMsgM_setPaneData(&mNum[7], mpScrn->search('num1'));
    fopMsgM_setPaneData(&mNumK[0], mpScrn->search('nuk6'));
    fopMsgM_setPaneData(&mNumK[1], mpScrn->search('nuk5'));
    fopMsgM_setPaneData(&mNumK[2], mpScrn->search('ndk2'));
    fopMsgM_setPaneData(&mNumK[3], mpScrn->search('nuk4'));
    fopMsgM_setPaneData(&mNumK[4], mpScrn->search('nuk3'));
    fopMsgM_setPaneData(&mNumK[5], mpScrn->search('ndk1'));
    fopMsgM_setPaneData(&mNumK[6], mpScrn->search('nuk2'));
    fopMsgM_setPaneData(&mNumK[7], mpScrn->search('nuk1'));
    fopMsgM_setPaneData(&mRpx, mpScrn->search('rpx'));
    fopMsgM_setPaneData(&mRpxk, mpScrn->search('rpxk'));
    fopMsgM_setPaneData(&mNt00, mpScrn->search('nt00'));
    fopMsgM_setPaneData(&mNk00, mpScrn->search('nk00'));
    fopMsgM_setPaneData(&mDmmy, mpScrn->search('dmmy'));
    mRupeeNum[0] = mpScrn->search('rp3');
    mRupeeNum[1] = mpScrn->search('rp2');
    mRupeeNum[2] = mpScrn->search('rp1');
    mRupeeNumK[0] = mpScrn->search('rpk3');
    mRupeeNumK[1] = mpScrn->search('rpk2');
    mRupeeNumK[2] = mpScrn->search('rpk1');

    // Remaining time, in 1/100 s.
    int centi = i_time % 100;
    int sec = i_time / 100;
    int min = sec / 60;
    sec = sec % 60;

    int min10 = min / 10;
    changeNumberTexture(mNum[7].pane, min10);
    int min1 = min % 10;
    changeNumberTexture(mNum[6].pane, min1);
    int sec10 = sec / 10;
    changeNumberTexture(mNum[4].pane, sec10);
    int sec1 = sec % 10;
    changeNumberTexture(mNum[3].pane, sec1);
    int centi10 = centi / 10;
    changeNumberTexture(mNum[1].pane, centi10);
    int centi1 = centi % 10;
    changeNumberTexture(mNum[0].pane, centi1);
    changeNumberTexture(mNumK[7].pane, min10);
    changeNumberTexture(mNumK[6].pane, min1);
    changeNumberTexture(mNumK[4].pane, sec10);
    changeNumberTexture(mNumK[3].pane, sec1);
    changeNumberTexture(mNumK[1].pane, centi10);
    changeNumberTexture(mNumK[0].pane, centi1);

    int rupee1 = i_rupee % 10;
    int rupee10 = (i_rupee % 100) / 10;
    int rupee100 = i_rupee / 100;
    changeNumberTexture(mRupeeNum[0], rupee1);
    changeNumberTexture(mRupeeNum[1], rupee10);
    changeNumberTexture(mRupeeNum[2], rupee100);
    changeNumberTexture(mRupeeNumK[0], rupee1);
    changeNumberTexture(mRupeeNumK[1], rupee10);
    changeNumberTexture(mRupeeNumK[2], rupee100);
}

/* 8020805C-802080B0       .text changeNumberTexture__26dDlst_TerminaterScrnDraw_cFP7J2DPanei */
void dDlst_TerminaterScrnDraw_c::changeNumberTexture(J2DPane* i_pane, int i_num) {
    if (i_num < 0 || i_num >= 10) {
        i_num = 0;
    }
#if TARGET_PC
    if (i_pane == NULL) {
        return;
    }
#endif
    ((J2DPicture*)i_pane)->changeTexture(getNumber(i_num), 0);
}

/* 802080B0-802080C4       .text getNumber__26dDlst_TerminaterScrnDraw_cFi */
const char* dDlst_TerminaterScrnDraw_c::getNumber(int i_num) {
    static const char* number[] = {
        "rupy_num_00.bti",
        "rupy_num_01.bti",
        "rupy_num_02.bti",
        "rupy_num_03.bti",
        "rupy_num_04.bti",
        "rupy_num_05.bti",
        "rupy_num_06.bti",
        "rupy_num_07.bti",
        "rupy_num_08.bti",
        "rupy_num_09.bti",
    };
    return number[i_num];
}

/* 802080C4-80208120       .text setAlphaFailed__26dDlst_TerminaterScrnDraw_cFv */
void dDlst_TerminaterScrnDraw_c::setAlphaFailed() {
    for (int i = 0; i < dMgtem_failed_tex; i++) {
        fopMsgM_setAlpha(&mFailed[i]);
    }
}

/* 80208120-802081F8       .text setAlphaSuccess__26dDlst_TerminaterScrnDraw_cFv */
void dDlst_TerminaterScrnDraw_c::setAlphaSuccess() {
    fopMsgM_setAlpha(&mPerfect[0]);
    fopMsgM_setAlpha(&mPerfectNt[0]);
    fopMsgM_setAlpha(&mPerfectNk[0]);
    fopMsgM_setAlpha(&mPerfectBase);
    fopMsgM_setAlpha(&mYouGot[0]);

    int i;
    for (i = 0; i < dMgtem_remain_tex; i++) {
        fopMsgM_setAlpha(&mRemain[i]);
        fopMsgM_setAlpha(&mRemainK[i]);
    }

    for (i = 0; i < 8; i++) {
        fopMsgM_setAlpha(&mNum[i]);
        fopMsgM_setAlpha(&mNumK[i]);
    }

    fopMsgM_setAlpha(&mRpx);
    fopMsgM_setAlpha(&mRpxk);
    fopMsgM_setAlpha(&mNt00);
    fopMsgM_setAlpha(&mNk00);
}

/* 80208120-802081F8       .text getRotate__26dDlst_TerminaterScrnDraw_cFP18fopMsgM_pane_class */
void dDlst_TerminaterScrnDraw_c::getRotate(fopMsgM_pane_class* i_pane) {
    f32 rot = i_pane->pane->getRotate();
    if (rot > 180.0f) {
        rot -= 360.0f;
    }
    i_pane->mUserArea = (int)rot;
}

/* 80208230-802082D0       .text setRotate__26dDlst_TerminaterScrnDraw_cFP18fopMsgM_pane_classf */
void dDlst_TerminaterScrnDraw_c::setRotate(fopMsgM_pane_class* i_pane, f32 i_angle) {
    i_pane->pane->rotate((int)(i_pane->mSize.x * 0.5f), (int)(i_pane->mSize.y * 0.5f), ROTATE_Z, i_angle);
}

/* 802082D0-80208324       .text setScale__26dDlst_TerminaterScrnDraw_cFP18fopMsgM_pane_classf */
void dDlst_TerminaterScrnDraw_c::setScale(fopMsgM_pane_class* i_pane, f32 i_scale) {
    i_pane->mPosCenter.x = i_pane->mPosCenterOrig.x * i_scale;
    i_pane->mPosCenter.y = i_pane->mPosCenterOrig.y * i_scale;
    i_pane->mSize.x = i_pane->mSizeOrig.x * i_scale;
    i_pane->mSize.y = i_pane->mSizeOrig.y * i_scale;
    fopMsgM_cposMove(i_pane);
}

/* 80208324-80208440       .text animeF1__26dDlst_TerminaterScrnDraw_cFi */
// Failure letters spin in from the left.
BOOL dDlst_TerminaterScrnDraw_c::animeF1(int i_no) {
    BOOL rt = FALSE;
    if (mRemain[i_no].mUserArea < 26) {
        mRemain[i_no].mUserArea++;
        s16 frame = mRemain[i_no].mUserArea;
        f32 ratio = ((f32)frame * (f32)frame) / 676.0f;
        f32 inv = 1.0f - ratio;
        f32 angle = 720.0f * inv + (f32)mFailed[i_no].mUserArea;
        fopMsgM_paneTrans(&mFailed[i_no], -150.0f * inv, 0.0f);
        setRotate(&mFailed[i_no], angle);
        fopMsgM_setNowAlpha(&mFailed[i_no], ratio);
    } else {
        rt = TRUE;
    }
    return rt;
}

/* 80208440-80208E38       .text animeF2__26dDlst_TerminaterScrnDraw_cFi */
// The last failure letter spins in and bounces.
BOOL dDlst_TerminaterScrnDraw_c::animeF2(int i_no) {
    static const s16 animeFrame[] = {26, 29, 31, 34, 37, 40, 43};
    static const s16 transX[] = {-150, 10, -12, -28, -28, -15, 2, 0};
    static const s16 transY[] = {0, 0, -60, 0, 5, 5, 14, 0};
    static const s16 rot[] = {0, 10, 0, 0, -20, -10, 0, 10};

    if (mRemain[i_no].mUserArea >= animeFrame[6]) {
        return TRUE;
    }

    mRemain[i_no].mUserArea++;
    s16 frame = mRemain[i_no].mUserArea;
    fopMsgM_pane_class* pane = &mFailed[i_no];

    if (frame <= animeFrame[0]) {
        f32 ratio = dMgtem_ratio(frame, animeFrame[0]);
        f32 inv = 1.0f - ratio;
        f32 x = transX[1] + inv * (f32)(transX[0] - transX[1]);
        f32 y = transY[1] + inv * (f32)(transY[0] - transY[1]);
        f32 angle = 710.0f * inv + (f32)rot[1];
        fopMsgM_paneTrans(pane, x, y);
        setRotate(pane, angle);
        fopMsgM_setNowAlpha(pane, ratio);
        return FALSE;
    }

    for (int k = 1; k < 7; k++) {
        if (frame <= animeFrame[k]) {
            f32 ratio = dMgtem_ratio(frame - animeFrame[k - 1], animeFrame[k] - animeFrame[k - 1]);
            f32 inv = 1.0f - ratio;
            f32 x = transX[k + 1] + inv * (f32)(transX[k] - transX[k + 1]);
            f32 y = transY[k + 1] + inv * (f32)(transY[k] - transY[k + 1]);
            f32 angle = rot[k + 1] + inv * (f32)(rot[k] - rot[k + 1]);
            fopMsgM_paneTrans(pane, x, y);
            setRotate(pane, angle);
            break;
        }
    }
    return FALSE;
}

/* 80208E38-802091D8       .text animeF3__26dDlst_TerminaterScrnDraw_cFi */
// Failure letters fall off the screen.
BOOL dDlst_TerminaterScrnDraw_c::animeF3(int i_no) {
    static const s16 animeFrame[] = {5, 10};
    static const s16 transY[] = {0, -25, 150};
    static const s16 rot[] = {40, 30, 20, -20, -30, -40};

    if (mRemainK[i_no].mUserArea == 0) {
        int idx = (int)cM_rndF(6.0f);
        if (idx > 5) {
            idx = 5;
        }
        mRemain[i_no].mUserArea = rot[idx];
    }

    if (mRemainK[i_no].mUserArea >= animeFrame[1]) {
        return TRUE;
    }

    mRemainK[i_no].mUserArea++;
    s16 frame = mRemainK[i_no].mUserArea;
    fopMsgM_pane_class* pane = &mFailed[i_no];
    f32 rotRatio = dMgtem_ratio(frame, animeFrame[1]);
    f32 angle = (f32)mFailed[i_no].mUserArea + (f32)mRemain[i_no].mUserArea * rotRatio;

    if (frame <= animeFrame[0]) {
        f32 ratio = dMgtem_ratio(frame, animeFrame[0]);
        f32 y = transY[1] + (1.0f - ratio) * (f32)(transY[0] - transY[1]);
        fopMsgM_paneTrans(pane, 0.0f, y);
        setRotate(pane, angle);
    } else {
        f32 ratio = dMgtem_ratio(frame - animeFrame[0], animeFrame[1] - animeFrame[0]);
        f32 inv = 1.0f - ratio;
        f32 y = transY[2] + inv * (f32)(transY[1] - transY[2]);
        fopMsgM_paneTrans(pane, 0.0f, y);
        fopMsgM_setNowAlpha(pane, inv);
        setRotate(pane, angle);
    }
    return FALSE;
}

/* 802091D8-80209420       .text animeS1__26dDlst_TerminaterScrnDraw_cFv */
// "You got" text pops in.
BOOL dDlst_TerminaterScrnDraw_c::animeS1() {
    static const s16 animeFrame[] = {8, 10};

    BOOL rt = FALSE;
    f32 x0 = mYouGot[0].mPosTopLeftOrig.x;
    f32 centerX = (x0 + (mYouGot[5].mSizeOrig.x + (x0 + mYouGot[5].mPosTopLeftOrig.x))) * 0.5f;

    if (mYouGot[0].mUserArea < animeFrame[1]) {
        mYouGot[0].mUserArea++;
    } else {
        rt = TRUE;
    }

    s16 frame = mYouGot[0].mUserArea;
    f32 alpha;
    f32 scale;
    if (frame <= animeFrame[0]) {
        alpha = 0.0f;
        f32 ratio = dMgtem_ratio(frame, animeFrame[0]);
        scale = 0.3f + 0.90000004f * ratio;
    } else {
        f32 ratio = dMgtem_ratio(frame - animeFrame[0], animeFrame[1] - animeFrame[0]);
        alpha = ratio;
        scale = 1.2f + -0.20000005f * ratio;
    }

    for (int i = 0; i < dMgtem_yougot_tex; i++) {
        fopMsgM_pane_class* pane = &mYouGot[i];
        if (i != 0) {
            pane->mPosCenter.x = pane->mPosCenterOrig.x * scale;
            pane->mPosCenter.y = pane->mPosCenterOrig.y * scale;
        } else {
            // (the original computes centerX but never uses it: pane 0 only scales x)
            pane->mPosCenter.x = scale * pane->mPosCenterOrig.x;
            pane->mPosCenter.y = pane->mPosCenterOrig.y;
        }
        pane->mSize.x = pane->mSizeOrig.x * scale;
        pane->mSize.y = pane->mSizeOrig.y * scale;
        fopMsgM_cposMove(pane);
        fopMsgM_setNowAlpha(pane, alpha);
    }

    return rt;
}

/* 80209420-802094AC       .text animeS2__26dDlst_TerminaterScrnDraw_cFP18fopMsgM_pane_class */
// Fade a pane in over 7 frames.
BOOL dDlst_TerminaterScrnDraw_c::animeS2(fopMsgM_pane_class* i_pane) {
    BOOL rt = FALSE;
    i_pane->mUserArea++;
    if (i_pane->mUserArea <= 7) {
        fopMsgM_setNowAlpha(i_pane, ((f32)i_pane->mUserArea * (f32)i_pane->mUserArea) / 49.0f);
    } else {
        rt = TRUE;
    }
    return rt;
}

/* 802094AC-80209AAC       .text animeS3__26dDlst_TerminaterScrnDraw_cFv */
// Rupee count drops in.
BOOL dDlst_TerminaterScrnDraw_c::animeS3() {
    static const s16 animeFrame[] = {5, 7, 9, 11, 13};
    static const s16 transY[] = {-110, 0, -30, 10, 15, 0};
    static const s16 rot[] = {0, 0, 5, -5, 0, 0};

    if (mDmmy.mUserArea >= animeFrame[4]) {
        return TRUE;
    }

    mDmmy.mUserArea++;
    s16 frame = mDmmy.mUserArea;

    if (frame <= animeFrame[0]) {
        f32 ratio = dMgtem_ratio(frame, animeFrame[0]);
        f32 y = transY[1] + (1.0f - ratio) * (f32)(transY[0] - transY[1]);
        fopMsgM_paneTrans(&mDmmy, 0.0f, y);
        fopMsgM_setNowAlpha(&mRpx, ratio);
        fopMsgM_setNowAlpha(&mRpxk, ratio);
        fopMsgM_setNowAlpha(&mNt00, ratio);
        fopMsgM_setNowAlpha(&mNk00, ratio);
        if (mDmmy.mUserArea == animeFrame[0]) {
            mDoAud_seStart(JA_SE_SGAME_DISP_LUPY, NULL);
        }
        return FALSE;
    }

    for (int k = 1; k < 5; k++) {
        if (frame <= animeFrame[k]) {
            f32 ratio = dMgtem_ratio(frame - animeFrame[k - 1], animeFrame[k] - animeFrame[k - 1]);
            f32 inv = 1.0f - ratio;
            f32 y = transY[k + 1] + inv * (f32)(transY[k] - transY[k + 1]);
            fopMsgM_paneTrans(&mDmmy, 0.0f, y);
            if (k < 4) {
                f32 angle = rot[k + 1] + inv * (f32)(rot[k] - rot[k + 1]);
                mDmmy.pane->rotate(0.0f, 0.0f, ROTATE_Z, angle);
            }
            break;
        }
    }
    return FALSE;
}

/* 80209AAC-80209B64       .text animeFailed1__26dDlst_TerminaterScrnDraw_cFv */
BOOL dDlst_TerminaterScrnDraw_c::animeFailed1() {
    for (int i = 0, start = 0; i < dMgtem_failed_tex; i++, start += 3) {
        if (i < dMgtem_failed_tex - 1) {
            if (mFailedFrame >= start && mFailedFrame < start + 26) {
                animeF1(i);
            }
        } else {
            if (mFailedFrame >= start && mFailedFrame < start + 44) {
                animeF2(i);
            }
        }
    }
    mFailedFrame++;
    return FALSE;
}

/* 80209B64-80209BEC       .text animeFailed2__26dDlst_TerminaterScrnDraw_cFv */
BOOL dDlst_TerminaterScrnDraw_c::animeFailed2() {
    for (int i = 0, start = 0; i < dMgtem_failed_tex; i++, start += 3) {
        if (mFrame >= start && mFrame < start + 10) {
            animeF3(dMgtem_failed_tex - 1 - i);
        }
    }
    mFrame++;
    return FALSE;
}

/* 80209BEC-80209D6C       .text animeSuccess__26dDlst_TerminaterScrnDraw_cFv */
BOOL dDlst_TerminaterScrnDraw_c::animeSuccess() {
    int i;

    if (mFrame <= 10) {
        if (mFrame == 0) {
            mDoAud_seStart(JA_SE_SGAME_YOU_GOT, NULL);
        }
        animeS1();
    }

    if (mFrame <= 19) {
        for (i = 0; i < dMgtem_remain_tex; i++) {
            if (mFrame >= i && mFrame < i + 7) {
                animeS2(&mRemain[dMgtem_remain_tex - 1 - i]);
                animeS2(&mRemainK[dMgtem_remain_tex - 1 - i]);
            }
        }
    }

    if (mFrame >= 2 && mFrame <= 19) {
        for (i = 0; i < 8; i++) {
            if (mFrame >= i + 2 && mFrame < i + 9) {
                animeS2(&mNum[7 - i]);
                animeS2(&mNumK[7 - i]);
            }
        }
    }

    if (mFrame >= 19 && mFrame <= 32) {
        animeS3();
    }

    mFrame++;
    return FALSE;
}

/* 80209D6C-8020A4D8       .text animePerfect__26dDlst_TerminaterScrnDraw_cFv */
BOOL dDlst_TerminaterScrnDraw_c::animePerfect() {
    static const s16 rot[] = {0, 7, 0, 5, 2, 7};

    s16 colorFrame = g_menuHIO.field_0xae;
    s16 frame0 = g_menuHIO.field_0xa4;
    s16 frame1 = frame0 + g_menuHIO.field_0xa6;
    s16 frame2 = frame1 + g_menuHIO.field_0xa8;
    s16 frame3 = frame2 + g_menuHIO.field_0xaa;
    s16 frame4 = frame3 + g_menuHIO.field_0xac;
    s16 frameEnd = frame4 + colorFrame * 2;

    if (mFrame <= g_menuHIO.field_0xb0 + 32) {
        return FALSE;
    }

    if (mPerfectFrame == 0) {
        mDoAud_seStart(JA_SE_SGAME_PERFECT, NULL);
    }
    mPerfectFrame++;
    s16 frame = mPerfectFrame;

    if (frame <= frame0) {
        f32 ratio = dMgtem_ratio(frame, frame0);
        f32 angle = rot[0] + ratio * (f32)(rot[1] - rot[0]);
        s16 rest = frame0 - frame;
        f32 restRatio = dMgtem_ratio(rest, frame0);
        f32 scale = 1.0f + ((f32)g_menuHIO.field_0x8e / 100.0f - 1.0f) * restRatio;

        fopMsgM_setNowAlpha(&mPerfect[0], ratio);
        fopMsgM_setNowAlpha(&mPerfectNt[0], ratio);
        fopMsgM_setNowAlpha(&mPerfectNk[0], ratio);
        setRotate(&mPerfectBase, angle);

        int i;
        for (i = 0; i < dMgtem_perfect_tex; i++) {
            setScale(&mPerfect[i], scale);
        }
        for (i = 0; i < 10; i++) {
            setScale(&mPerfectNt[i], scale);
            setScale(&mPerfectNk[i], scale);
        }
    } else if (frame <= frame1) {
        f32 ratio = dMgtem_ratio(frame - frame0, frame1 - frame0);
        setRotate(&mPerfectBase, rot[1] + ratio * (f32)(rot[2] - rot[1]));
    } else if (frame <= frame2) {
        f32 ratio = dMgtem_ratio(frame - frame1, frame2 - frame1);
        setRotate(&mPerfectBase, rot[2] + ratio * (f32)(rot[3] - rot[2]));
    } else if (frame <= frame3) {
        f32 ratio = dMgtem_ratio(frame - frame2, frame3 - frame2);
        setRotate(&mPerfectBase, rot[3] + ratio * (f32)(rot[4] - rot[3]));
    } else if (frame <= frame4) {
        f32 ratio = dMgtem_ratio(frame - frame3, frame4 - frame3);
        setRotate(&mPerfectBase, rot[4] + ratio * (f32)(rot[5] - rot[4]));
    } else {
        // Color cycle of the letters (green channel bounces between 100 and 240).
        if (frame >= frameEnd) {
            mPerfectFrame = frame4;
        }

        bool reverse = false;
        f32 base = 240.0f + -140.0f * ((f32)(mPerfectFrame - frame4) / (f32)colorFrame);
        if (base > 240.0f) {
            base = 480.0f - base;
            reverse = true;
        }

        for (int i = 0; i < dMgtem_perfect_tex; i++) {
            f32 value;
            if (reverse) {
                value = base - 20.0f * (f32)i;
            } else {
                value = base + 20.0f * (f32)i;
            }
            if (value > 240.0f) {
                value = 480.0f - value;
            }
            if (value < 100.0f) {
                value = 200.0f - value;
            }

            JUtility::TColor color(0xFF, (u8)(int)value, 0, 0xFF);
            ((J2DPicture*)mPerfect[i].pane)->setWhite(color);
        }
    }

    return FALSE;
}

/* 8020A4D8-8020A53C       .text draw__26dDlst_TerminaterScrnDraw_cFv */
void dDlst_TerminaterScrnDraw_c::draw() {
    J2DOrthoGraph* graf = dComIfGp_getCurrentGrafPort();
    graf->setPort();
    mpScrn->draw(0.0f, 0.0f, graf);
}

/* 8020A53C-8020A55C       .text dMinigame_Terminater_Draw__FP22dMinigame_Terminater_c */
static BOOL dMinigame_Terminater_Draw(dMinigame_Terminater_c* i_this) {
    return i_this->_draw();
}

/* 8020A55C-8020A57C       .text dMinigame_Terminater_Execute__FP22dMinigame_Terminater_c */
static BOOL dMinigame_Terminater_Execute(dMinigame_Terminater_c* i_this) {
    return i_this->_execute();
}

/* 8020A57C-8020A584       .text dMinigame_Terminater_IsDelete__FP22dMinigame_Terminater_c */
static BOOL dMinigame_Terminater_IsDelete(dMinigame_Terminater_c* i_this) {
    UNUSED(i_this);
    return TRUE;
}

/* 8020A584-8020A5A4       .text dMinigame_Terminater_Delete__FP22dMinigame_Terminater_c */
static BOOL dMinigame_Terminater_Delete(dMinigame_Terminater_c* i_this) {
    return i_this->_delete();
}

/* 8020A5A4-8020A5C4       .text dMinigame_Terminater_Create__FP9msg_class */
static cPhs_State dMinigame_Terminater_Create(msg_class* msg) {
    dMinigame_Terminater_c* i_this = (dMinigame_Terminater_c*)msg;
    return i_this->_create();
}

static msg_method_class l_dMinigame_Terminater_Method = {
    (process_method_func)dMinigame_Terminater_Create,
    (process_method_func)dMinigame_Terminater_Delete,
    (process_method_func)dMinigame_Terminater_Execute,
    (process_method_func)dMinigame_Terminater_IsDelete,
    (process_method_func)dMinigame_Terminater_Draw,
};

msg_process_profile_definition g_profile_MINIGAME_TERMINATER = {
    /* Layer ID     */ fpcLy_CURRENT_e,
    /* List ID      */ 12,
    /* List Prio    */ fpcPi_CURRENT_e,
    /* Proc Name    */ fpcNm_MINIGAME_TERMINATER_e,
    /* Proc SubMtd  */ &g_fpcLf_Method.base,
    /* Size         */ sizeof(dMinigame_Terminater_c),
    /* Size Other   */ 0,
    /* Parameters   */ 0,
    /* Leaf SubMtd  */ &g_fopMsg_Method,
    /* Draw Prio    */ fpcDwPi_MINIGAME_TERMINATER_e,
    /* Msg SubMtd   */ &l_dMinigame_Terminater_Method,
};
