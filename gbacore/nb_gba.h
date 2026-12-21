// Nebulos: one core for every Game Boy, Game Boy Color and Game Boy Advance game (mGBA, MPL-2.0), behind a small C interface
// that both the Android (JNI) and iOS (Kotlin/Native) apps call.
#ifndef NB_GBA_H
#define NB_GBA_H
#include <stdint.h>

typedef struct NbGba NbGba;

/** Opens the game at [rom]. Battery saves go to [saveDir] (the file name follows the game's). Returns null when the file is not a GB/GBC/GBA game. */
NbGba* nb_open(const char* rom, const char* saveDir);
void nb_close(NbGba* g);

/** The picture size in pixels: 240x160 (GBA) or 160x144 (GB / GBC). */
int nb_width(const NbGba* g);
int nb_height(const NbGba* g);
/** 1 for a Game Boy Advance game, 0 for Game Boy / Game Boy Color. */
int nb_is_gba(const NbGba* g);

/** Sets the pressed buttons (bit 0 A, 1 B, 2 Select, 3 Start, 4 Right, 5 Left, 6 Up, 7 Down, 8 R, 9 L) and runs one frame. */
void nb_run_frame(NbGba* g, uint32_t keys);
/** The last frame: width*height pixels, bytes R, G, B, A (A is always 255). Valid until the next nb_run_frame. */
const uint32_t* nb_video(const NbGba* g);
/** Moves up to [maxFrames] stereo sample pairs (48000 Hz, int16, L R L R ...) into [out]; returns how many pairs. */
int nb_audio(NbGba* g, int16_t* out, int maxFrames);

/** Writes / reads a save state file. Return 1 on success. */
int nb_save_state(NbGba* g, const char* path);
int nb_load_state(NbGba* g, const char* path);
/** Writes the battery save to disk now (it is also written when the game is closed). */
void nb_flush_save(NbGba* g);
#endif
