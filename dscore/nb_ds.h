// Nebulos: the recompiled DS games (Phantom Hourglass, Spirit Tracks) behind a small C interface. The game's ARM9 code is recompiled to C from the
// player's own ROM on the Mac and linked in (personal builds only: the library holds game code). The runtime is the port's own (melonDS hardware
// model + the recompiled code on fibers); the caller owns the screen, the sound and the clock.
// Each game's library names its functions with its own prefix (-DNBD_PREFIX=nbph_ / nbst_), so both can sit in one app.
// Keys: A=1 B=2 Select=4 Start=8 Right=16 Left=32 Up=64 Down=128 R=256 L=512 X=1024 Y=2048.
#pragma once
#include <stdint.h>
#ifndef NBD_PREFIX
#define NBD_PREFIX nbd_
#endif
#define NBD_CAT2(a, b) a##b
#define NBD_CAT(a, b) NBD_CAT2(a, b)
#define NBD(name) NBD_CAT(NBD_PREFIX, name)
#ifdef __cplusplus
extern "C" {
#endif
// Returns 0 on success, else a message in error(). save_path: the cartridge save, read now and written when the game saves.
int NBD(open)(const char *rom_path, const char *save_path);
// How many times the DS's resolution the 3D is drawn at (before open; 1: the software renderer). scale() is what is in use.
void NBD(set_scale)(int scale);
int NBD(scale)(void);
void NBD(close)(void);
const char *NBD(error)(void);
int NBD(width)(void);    // 256
int NBD(height)(void);   // 384: the top screen, then the touch screen
double NBD(fps)(void);   // 59.8261
// Runs one frame with these keys held; touch_x/touch_y < 0 = stylus up. Returns the picture (256x384, 32-bit, blue first).
const uint32_t *NBD(run_frame)(uint32_t keys, int touch_x, int touch_y);
// Sound of the frames run since the last call: stereo signed 16-bit, 48000 Hz. Returns sample pairs written (<= max_frames).
int NBD(audio)(int16_t *out, int max_frames);
void NBD(mic)(int on);   // blow into the microphone while on
void NBD(lid)(int closed);   // the DS is folded shut while on (games ask for it, e.g. to stamp a map)
// The analog stick (the 3DS circle pad's job): x, y in -1000..1000 (y down), 0, 0 at rest. Link walks the way it is pushed, slowly near the middle and running at the rim.
void NBD(stick)(int x, int y);
// The game's own save states (asked for here, done within a frame or two; the file appears when it is ready).
int NBD(save_state)(const char *path);
int NBD(load_state)(const char *path);
#ifdef __cplusplus
}
#endif
