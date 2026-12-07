#pragma once
// Snapshots ("instantanés"): save the game anywhere and come back to that moment later, see
// pc/src/gameplay/snapshots.cpp. The menu that shows them is in pc/src/ui/settings_menu.cpp (Back on a
// controller, F2 on the keyboard).
//
// A snapshot is the game's whole save state (inventory, story and dungeon flags, the stage's opened
// chests and switches, hearts, time of day) plus where Link stands (and the boat). Taking it back
// reloads that place with that state, the way the Song of Passing reloads the sea: the enemies and
// moving objects of the room start over. Snapshots are files in the user directory
// (%APPDATA%\The Wind Waker\Instantanés\), separate from the memory card saves.

#include <cstdint>
#include <ctime>
#include <string>
#include <vector>

// Slots 0 to PC_SNAPSHOT_SLOTS - 1 are the player's; the PC_SNAPSHOT_AUTO_SLOTS after them are the
// automatic ones, taken at doors (pc_snapshots_autosave_update), the oldest replaced each time.
constexpr int PC_SNAPSHOT_SLOTS = 6;
constexpr int PC_SNAPSHOT_AUTO_SLOTS = 3;
constexpr int PC_SNAPSHOT_ALL_SLOTS = PC_SNAPSHOT_SLOTS + PC_SNAPSHOT_AUTO_SLOTS;

struct PcSnapshotSlot {
    bool used = false;
    std::string place;        // UTF-8, e.g. "Île de l'Aube"
    std::time_t savedAt = 0;  // real time
    float gameTime = 0.0f;    // the game's time of day, in degrees (15 per hour)
    int life = 0, maxLife = 0;  // quarter hearts
    int thumbWidth = 0, thumbHeight = 0;
    std::vector<uint8_t> thumb;  // RGBA8
    int revision = 0;            // changes when the slot is written (the menu refreshes its picture)
};

// Call once with AuroraInfo::userPath (WWPC_SNAPSHOT_DIR overrides the directory, for tests).
void pc_snapshots_init(const char* userPath);

const PcSnapshotSlot& pc_snapshots_slot(int slot);

// True when Link is in the play scene and no scene change is under way. *reason (may be null) gets
// a short French explanation otherwise.
bool pc_snapshots_can_load(const char** reason);
// The same, and no cutscene or dialog is running.
bool pc_snapshots_can_save(const char** reason);

// Grabs the picture on screen for the next pc_snapshots_save (call when the menu opens, before it is
// drawn). height is the thumbnail's.
void pc_snapshots_grab_picture(int height = 216);

// Writes the current state to one of the player's slots. Returns false (and logs why) when it can't.
bool pc_snapshots_save(int slot);
// Starts going back to the slot's moment, any slot (a scene change, the state is swapped in while
// the stage is torn down).
bool pc_snapshots_load(int slot);
// Test runs (WWPC_WARP_SAVE): reads the save state of a snapshot file into *save.
class dSv_info_c;
bool pc_snapshots_read_file_save(const char* path, dSv_info_c* save);

bool pc_snapshots_is_auto(int slot);
// The most recent automatic snapshot, or -1 when there is none.
int pc_snapshots_latest_auto();

// Call once per frame, outside the menus. When Link went through a door or arrived somewhere
// (another stage or room, an island) and gameplay.ini's autosave_interval went by since the last
// automatic snapshot, takes one as soon as he stands on the ground with no cutscene running and
// more than one heart. now is in seconds. Returns true on the frame it saved.
bool pc_snapshots_autosave_update(double now);

// The Game Over screen (d_gameover) tells when its Continue/Save menu is up. Meanwhile the player
// can choose to continue from the latest automatic snapshot instead of the stage's start.
void pc_snapshots_set_gameover(bool shown);
bool pc_snapshots_gameover_shown();
void pc_snapshots_set_continue_at_door(bool atDoor);
bool pc_snapshots_continue_at_door();
// Link's death (daPy_lk_c::dProcDead) when Continue was chosen: true when it is going back to the
// latest automatic snapshot (the game's own restart must then not be requested).
bool pc_snapshots_gameover_continue();

// Called by dStage_Delete after the stage's memory went back to the save: puts a pending
// snapshot's state in place.
void pc_snapshots_on_stage_delete();
