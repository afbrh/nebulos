#pragma once
// In-game settings menu (Dear ImGui, through Aurora), see pc/src/ui/settings_menu.cpp.
// F1, or Back + Start held on a controller, opens and closes it. While it is open the game is paused
// (the play scene's hit-stop timer) and no input reaches the game. Every change is written to
// display.ini / controls.ini / gameplay.ini at once (values updated in place, the player's other
// lines kept).

#include <aurora/aurora.h>
#include <aurora/event.h>
#include <dolphin/pad.h>

// AuroraConfig::imGuiInitCallback: fonts (with the accented letters) and the style.
void pc_settings_menu_imgui_init(const AuroraWindowSize* size);

// Call after the ini files are loaded, with AuroraInfo::userPath.
void pc_settings_menu_init(const char* userPath);

// Call for every Aurora event before the other handlers. Returns true when the menu used the event
// (F1, and Escape while the menu is open): don't pass it on.
bool pc_settings_menu_handle_event(const AuroraEvent* event);

// Call once per frame before the game runs. Returns true while the menu is open: the caller pauses
// the game (dScnPly_ply_c::setPauseTimer).
bool pc_settings_menu_update();

// Call once per frame between aurora_begin_frame and aurora_end_frame, after the game drew.
void pc_settings_menu_draw();

// True while the menu is open, and after it closed until every button and key is released.
bool pc_settings_menu_blocks_input();

// Called from pc_apply_input_script after the keyboard/mouse were merged in: neutral pads while the
// menu blocks input; Start is held back while Back is held (the Back + Start shortcut).
void pc_settings_menu_filter_pads(PADStatus* pads);
