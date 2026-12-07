#pragma once
// PC display settings (see pc/src/display/display.cpp).

#include <aurora/aurora.h>
#include <aurora/event.h>

// Call before aurora_initialize: reads <user dir>/display.ini (writes a commented default file if
// it doesn't exist) and fills the window/fullscreen/MSAA/anisotropy/vsync fields of `config`.
void pc_display_configure(AuroraConfig* config);

// Call after aurora_initialize with AuroraInfo::windowSize: sets up the widescreen factor
// (display.ini widescreen = 1, see pc/widescreen.h) or locks the picture to 4:3.
void pc_display_set_size(const AuroraWindowSize* size);

// Call for every Aurora event: Escape leaves fullscreen, F11 and Alt+Enter toggle it (the choice is
// saved to display.ini).
void pc_display_handle_event(const AuroraEvent* event);

#include <string>

// display.ini's path (for the settings menu, pc/src/ui/settings_menu.cpp).
const std::string& pc_display_ini_path();

// Reads display.ini again after it was edited, applies what can change while the game runs
// (fullscreen, vsync, widescreen, the HD effects) and rewrites the file with every key.
void pc_display_reload();
