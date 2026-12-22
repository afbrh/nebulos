// Ship of Harkinian (Ocarina of Time) on iOS: the host API (implemented in libultraship's MobileIos.mm).
// The game runs on its own thread and draws into a UIKit view that the host places in its own view.
#pragma once
#ifdef __cplusplus
extern "C" {
#endif
// Starts the game. home = data folder (holds soh.o2r and assets/; the game writes oot.o2r, Save/ and its config there).
// rom = path of the ROM (only read the first time, to make oot.o2r). Call once per process.
void nbsoh_start(const char* home, const char* rom);
// 0 idle, 1 preparing game files (first launch), 2 running, 3 error (text = the message)
int nbsoh_state(void);
float nbsoh_progress(void);
const char* nbsoh_text(void);
void nbsoh_set_paused(int paused);
// SDL virtual pad: buttons 0 A, 1 B, 6 Start, 9 L, 11-14 D-pad up/down/left/right; negative button = axis held high.
void nbsoh_set_button(int button, int down);
// axes 0/1 main stick, 2/3 C buttons (right stick), 4 Z, 5 R (triggers rest at -32768)
void nbsoh_set_axis(int axis, int value);
void nbsoh_release_all(void);
// Main thread: puts the game's view into container (a UIView*). Returns 1 once the game view exists.
int nbsoh_attach_view(void* container);
#ifdef __cplusplus
}
#endif
