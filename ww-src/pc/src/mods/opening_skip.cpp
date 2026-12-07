// Opening skip mod (see pc/include/pc/mods.h).
#include "pc/mods.h"

#include "JSystem/JUtility/JUTFont.h"
#include "dolphin/gx.h"
#include "dolphin/mtx.h"
#include "d/d_com_inf_game.h"
#include "d/d_drawlist.h"
#include "m_Do/m_Do_controller_pad.h"
#include "m_Do/m_Do_ext.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {
// Frames before the prompt shows and A is accepted, so the A press that confirmed the name can't
// skip the opening by accident.
constexpr int kDelayFrames = 45;

bool enabled() {
    static int value = -1;
    if (value < 0) {
        const char* env = std::getenv("WWPC_SKIP_OPENING");
        value = env == nullptr || env[0] != '0';
    }
    return value != 0;
}

// The label in the game's language. The message font is Windows-1252 (0xDC is a capital U with
// diaeresis).
const char* promptLabel() {
    static const char* labels[] = {"Skip", "\xDC" "berspringen", "Passer", "Saltar", "Salta"};
    u8 lang = dComIfGs_getPalLanguage();
    return labels[lang < 5 ? lang : 0];
}

// Width of a 1-byte-encoded string as drawString_scale lays it out. (Measuring by drawing with
// visible = false would still emit vertices.)
f32 textWidth(JUTFont* font, const char* str, f32 size) {
    f32 width = 0.0f;
    for (const u8* c = (const u8*)str; *c != 0; c++) {
        width += font->getWidth(*c) * (size / font->getCellWidth());
    }
    return width;
}

// "A  Skip" at the top right, in the letterbox band above the picture; the A in the green of the
// controller's A button.
class Prompt : public dDlst_base_c {
public:
    void draw() override {
        JUTFont* font = mDoExt_getMesgFont();
        if (font == nullptr) {
            return;
        }
        Mtx mtx;
        MTXIdentity(mtx);
        GXLoadPosMtxImm(mtx, GX_PNMTX0);
        GXSetCurrentMtx(GX_PNMTX0);

        const f32 size = 22.0f;
        const char* label = promptLabel();
        f32 buttonWidth = textWidth(font, "A", size);
        f32 labelWidth = textWidth(font, label, size);
        f32 x = 616.0f - (buttonWidth + size * 0.6f + labelWidth);
        const f32 y = 50.0f;

        font->setGX();
        font->setCharColor(JUtility::TColor(0x28, 0xC8, 0x78, mAlpha));
        font->drawString_scale(x, y, size, size, "A", true);
        font->setCharColor(JUtility::TColor(0xFF, 0xFF, 0xFF, mAlpha));
        font->drawString_scale(x + buttonWidth + size * 0.6f, y, size, size, label, true);
    }

    u8 mAlpha = 0;
};

Prompt l_prompt;
int l_frames;
}  // namespace

bool pc_mod_openingSkip(bool ready) {
    if (!enabled() || !ready) {
        l_frames = 0;
        return false;
    }
    if (++l_frames < kDelayFrames) {
        return false;
    }
    if (CPad_CHECK_TRIG_A(0)) {
        return true;
    }
    int alpha = (l_frames - kDelayFrames) * 16;
    l_prompt.mAlpha = alpha > 0xFF ? 0xFF : alpha;
    return false;
}

void pc_mod_openingSkipDraw() {
    if (enabled() && l_frames >= kDelayFrames) {
        dComIfGd_set2DOpa(&l_prompt);
    }
}
