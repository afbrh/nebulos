#pragma once
// Xbox-style button icons for the HUD (see pc/src/hud/button_icons.cpp).

class JKRArchive;

// For a resource of `arc` (e.g. "ba_r.bti"): the replacement texture (a ResTIMG) when the Xbox
// icons are on (controls.ini: button_icons = xbox, the default), else NULL.
void* pc_button_icon_override(JKRArchive* arc, const char* path);

// A generated texture by name ("xbox_disc_x", "xbox_disc_y", made from `arc`'s textures), NULL
// when the Xbox icons are off.
void* pc_button_icon_texture(JKRArchive* arc, const char* name);

// ---- Keyboard and mouse prompts ----
// While the keyboard/mouse was used more recently than a controller, the message glyphs (looked
// up through pc_button_icon_override) are keycaps with the keys of controls.ini, and d_meter
// shows the keys on the HUD buttons with the textures below.
enum PcKeyIcon { PC_KEY_ICON_A, PC_KEY_ICON_B, PC_KEY_ICON_X, PC_KEY_ICON_Y, PC_KEY_ICON_Z, PC_KEY_ICON_R };

// 0 while a controller was used last (or without the label font), else a value that changes
// with the keys shown on the HUD buttons.
unsigned pc_button_icon_keys_state();
// A keycap with the key of `button` (PcKeyIcon) for the HUD, or NULL; *aspect gets its
// width / height.
void* pc_button_icon_key_badge(int button, float* aspect);
// The Z pill without its letter (the keycap shows the key), or NULL.
void* pc_button_icon_key_pill(JKRArchive* arc);
// A message glyph ("font_04.bti"...) as a keycap with its key, or NULL.
void* pc_button_icon_key_glyph(JKRArchive* arc, const char* name);
// An empty texture (a hidden letter).
void* pc_button_icon_blank();
