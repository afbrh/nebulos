#pragma once
// Controller layout for PC gamepads (see pc/src/input/controls.cpp).

// Call before aurora_initialize: installs the default layout for Xbox/standard gamepads, so
// controllers get it when they are attached.
void pc_controls_set_defaults();

// Call after aurora_initialize: reads <userPath>/controls.ini (writes a commented default file if
// it doesn't exist) and applies it to the default layout and to the connected controllers.
void pc_controls_load(const char* userPath);

// Call once per frame: applies controls.ini again when the file changes (e.g. camera inversion).
void pc_controls_poll();

// controls.ini "invert_aim_y": while aiming, the main stick's vertical direction is flipped
// (the game's own aiming is "pushing up looks down").
bool pc_controls_invert_aim_y();
// controls.ini invert_camera_x / invert_camera_y (applied to the right stick).
bool pc_controls_invert_camera_x();
bool pc_controls_invert_camera_y();

// controls.ini "button_icons": true for Xbox-style button icons on screen (the default).
bool pc_controls_xbox_icons();

// Prints the effective GameCube B/X mapping of each connected controller (diagnostic).
void pc_controls_log();

// ---- Keyboard and mouse, gyro aiming (pc/src/input/keyboard_mouse.cpp) ----
// Settings live in the same controls.ini (key_*, mouse_*, gyro_* lines).

#include <dolphin/pad.h>

#include <string>

// controls.ini parsing: back to the defaults before a (re)load, then one call per "key = value"
// line (key upper-cased, value as written). Returns false for keys it doesn't know.
void pc_kbm_reset();
bool pc_kbm_parse(const std::string& key, const std::string& value, int lineNo);
// The keyboard/mouse part of controls.ini, with key names for the current keyboard layout
// (AZERTY: Z Q S D). onlyMissing: just the lines whose key wasn't in the file (for older files).
std::string pc_kbm_ini_text(bool onlyMissing);
// The default keys of a key_* line ("Space, E"), named for the current keyboard layout.
std::string pc_kbm_default_keys(const std::string& key);
// The controls.ini name of a scancode or PAD_KEY_MOUSE_* code ("Z", "Left Shift", "MOUSE_LEFT").
std::string pc_kbm_input_name(s32 code);
// The controls.ini name of the first key bound to a key_* line now ("" when unbound).
std::string pc_kbm_first_key(const std::string& key);
// Once, after SDL is up: watches SDL events (mouse motion/wheel/buttons, focus, Escape).
void pc_kbm_init();

// Merges the keyboard and mouse into port 1 after PADRead (called from pc_apply_input_script).
void pc_kbm_apply(PADStatus* pads);
// From mDoCPd_Convert, every game frame: whether the player is aiming (first person, telescope,
// bow, hookshot, boomerang, grappling hook, picto box) and whether a menu is open.
void pc_input_set_game_state(bool aiming, bool menuOpen);
// From dCamera_c::CalcSubjectAngle: this frame's mouse + gyro aim movement in degrees
// (yaw > 0 turns left, pitch > 0 looks down). Returns false (and zeros) when there is none.
// Consumes it: a second call in the same frame gets nothing.
bool pc_input_take_aim_delta(float* yaw, float* pitch);
// True when the keyboard/mouse was used more recently than a controller.
bool pc_input_keyboard_last();
// pc_input_keyboard_last() and controls.ini key_prompts: the on-screen buttons show the keys.
bool pc_input_key_prompts();
// A controller was used (scripted test input, which is applied after the keyboard).
void pc_input_controller_used();
