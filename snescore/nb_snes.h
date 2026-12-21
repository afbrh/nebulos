// Nebulos: one small C interface over the snesrev ports (A Link to the Past, Super Mario World, Super Metroid).
// Same shape as gbacore/nb_gba.h. No window, no SDL: the caller owns the screen, the sound and the clock.
// Keys use the SNES pad layout: B=0 Y=1 Select=2 Start=3 Up=4 Down=5 Left=6 Right=7 A=8 X=9 L=10 R=11.
#pragma once
#include <stdint.h>

// Each game's library names its functions with its own prefix (-DNBS_PREFIX=nbz3_ ...), so several can live in one app.
#ifndef NBS_PREFIX
#define NBS_PREFIX nbs_
#endif
#define NBS_CAT2(a, b) a##b
#define NBS_CAT(a, b) NBS_CAT2(a, b)
#define NBS(name) NBS_CAT(NBS_PREFIX, name)

#ifdef __cplusplus
extern "C" {
#endif

// dir: the game's folder (settings file, game data, saves/). Returns 0 on success, else a message in NBS(error)().
int NBS(open)(const char *dir);
void NBS(close)(void);
const char *NBS(error)(void);

int NBS(width)(void);    // 256
int NBS(height)(void);   // 224

// Runs one frame and draws it. Returns the picture: width*height pixels, 32-bit, blue first (BGRA bytes).
const uint32_t *NBS(run_frame)(uint32_t keys);
// Sound for the frame just run: stereo, signed 16-bit, 48000 Hz. Returns the number of sample pairs written (<= max_frames).
int NBS(audio)(int16_t *out, int max_frames);

int NBS(save_state)(const char *path);
int NBS(load_state)(const char *path);
void NBS(flush_save)(void);   // writes the cartridge save (SRAM) now

#ifdef __cplusplus
}
#endif
