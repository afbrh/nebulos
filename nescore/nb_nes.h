// Nebulos: a generic NES core. NESRecomp's cycle-accurate machine (cpu6502, hw_*) running any cartridge on its interpreter alone: no per-game
// generated code, the ROM is read at run time. Same shape as gbacore/nb_gba.h. Caller owns the screen, the sound and the clock.
// Keys, as the console shifts the pad out (cyc_set_controller): A=0x80 B=0x40 Select=0x20 Start=0x10 Up=0x08 Down=0x04 Left=0x02 Right=0x01.
#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
// Returns 0 on success, else a message in nbn_error(). save_path: the cartridge save (battery RAM), read now and written by nbn_flush_save / nbn_close.
int nbn_open(const char *rom_path, const char *save_path);
void nbn_close(void);
const char *nbn_error(void);
int nbn_width(void);       // 256
int nbn_height(void);      // 240
double nbn_fps(void);      // 60.0988 (NTSC) or 50.007 (PAL)
// Runs one frame. Returns the picture (256x240, 32-bit, blue first).
const uint32_t *nbn_run_frame(uint32_t keys);
// Sound of the frame just run: stereo signed 16-bit at 48000 Hz. Returns sample pairs written (<= max_frames).
int nbn_audio(int16_t *out, int max_frames);
int nbn_save_state(const char *path);
int nbn_load_state(const char *path);
void nbn_flush_save(void);
#ifdef __cplusplus
}
#endif
