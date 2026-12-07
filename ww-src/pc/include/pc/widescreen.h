#pragma once
// Widescreen (see pc/src/display/display.cpp). The game is drawn for a 4:3 picture; with a wider
// window the 3D field of view and the 2D coordinate space are widened by this factor, so nothing is
// stretched and the HUD keeps its proportions (centered, with room on both sides).

#ifdef __cplusplus
extern "C" {
#endif

// Width of the rendered picture relative to 4:3 (1.0 in 4:3 or with widescreen off, 1.333 in 16:9).
float pc_display_wide_factor(void);

// display.ini skip_logos: go from boot straight to the title screen.
int pc_display_skip_logos(void);

#ifdef __cplusplus
}

// The game's 2D projection is setOrtho(left -9, top -21, width 659, height 524) for the 4:3 picture
// (centered on x = 320.5): the widened left edge and width, same center.
inline float pc_wide_ortho_left(float left, float width) {
    return left + width / 2 - width * pc_display_wide_factor() / 2;
}
inline float pc_wide_ortho_width(float width) {
    return width * pc_display_wide_factor();
}

// How far the HUD elements near the left and right edges move outwards so they stay at the edges
// of a wide picture (the extra width on each side, in the game's 2D units).
inline float pc_hud_side_offset() {
    return (pc_display_wide_factor() - 1.0f) * 659.0f / 2.0f;
}
#endif
