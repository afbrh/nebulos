#pragma once
// Gameplay and comfort options for the PC port, in the spirit of Wind Waker HD
// (see pc/src/gameplay/gameplay.cpp). They live in <userPath>/gameplay.ini, next to display.ini
// and controls.ini, and apply again while the game runs when the file is saved.

// Call after aurora_initialize: reads <userPath>/gameplay.ini (writes a commented default file if
// it doesn't exist).
void pc_gameplay_load(const char* userPath);

// Call once per frame: reloads gameplay.ini when it changes, and advances the frame counter the
// swift sail heading is stamped with.
void pc_gameplay_poll();

// gameplay.ini "swift_sail": with the sail up, the wind blows where the boat points and the boat
// goes faster (HD's Swift Sail, without the item).
bool pc_gameplay_swift_sail();
// gameplay.ini "swift_sail_speed": top speed multiplier while the swift sail is active (2 = HD).
float pc_gameplay_swift_sail_speed();
// The boat calls this every frame the swift sail is active, with its heading (shape_angle.y).
void pc_gameplay_swift_sail_set_heading(short angle);
// The wind (dKyw_wind_set) asks for the heading: true if the boat set it in the last few frames.
bool pc_gameplay_swift_sail_heading(short* angle);

// gameplay.ini "fast_text": 0 = original speed, 1 = fast (several letters per frame),
// 2 = instant (each text box appears at once). Text boxes still wait for the button.
int pc_gameplay_fast_text();

// gameplay.ini "rumble": controller vibration on/off, and "rumble_strength" in percent.
bool pc_gameplay_rumble();
int pc_gameplay_rumble_strength();

// gameplay.ini "autosave": the automatic snapshots at doors (pc/src/gameplay/snapshots.cpp), and
// "autosave_interval", the minimum time between two of them in minutes.
bool pc_gameplay_autosave();
int pc_gameplay_autosave_interval();
