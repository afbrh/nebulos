#include "nb_nes.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cyc_core.h"
#include "cyc_run.h"
#include "cyc_state.h"
#include "nes_cart.h"

static char g_err[256];
static char g_save[1024];
static int g_open;
static uint8_t *g_image;
static uint8_t *g_nv;
static size_t g_nvn;
static uint8_t *g_last_nv;

const char *nbn_error(void) { return g_err; }
int nbn_width(void) { return 256; }
int nbn_height(void) { return 240; }
double nbn_fps(void) { double s = cyc_frame_seconds(); return s > 0 ? 1.0 / s : 60.0988; }

static uint8_t *slurp(const char *path, size_t *n) {
  FILE *f = fopen(path, "rb");
  if (!f) return NULL;
  fseek(f, 0, SEEK_END); long len = ftell(f); fseek(f, 0, SEEK_SET);
  uint8_t *b = malloc(len > 0 ? len : 1);
  if (!b || fread(b, 1, len, f) != (size_t)len) { fclose(f); free(b); return NULL; }
  fclose(f); *n = (size_t)len; return b;
}

int nbn_open(const char *rom_path, const char *save_path) {
  g_err[0] = 0;
  size_t size = 0;
  g_image = slurp(rom_path, &size);
  if (!g_image) { snprintf(g_err, sizeof g_err, "cannot read the ROM"); return -1; }
  NesCartInfo info;
  if (!nes_cart_image(g_image, size, &info) || !cyc_load_ines(g_image, size)) {
    snprintf(g_err, sizeof g_err, "this cartridge is not supported");
    return -1;
  }
  cyc_run_native = false;          // no compiled game code: the interpreter runs everything
  cyc_set_console(CYC_CONSOLE_DEFAULT);
  if (!cyc_set_region(cyc_cart_region())) cyc_set_region(CYC_REGION_NTSC);
  cyc_power_on(0);
  cyc_run_power_on();
  cyc_audio_enable(48000);
  snprintf(g_save, sizeof g_save, "%s", save_path ? save_path : "");
  g_nvn = cyc_nvram_size(0);
  if (g_nvn && g_save[0]) {
    size_t n = 0; uint8_t *sv = slurp(g_save, &n);
    if (sv && n == g_nvn) cyc_nvram_import(0, sv, n);
    free(sv);
  }
  g_nv = g_nvn ? malloc(g_nvn) : NULL;
  g_last_nv = g_nvn ? calloc(1, g_nvn) : NULL;
  g_open = 1;
  return 0;
}

void nbn_flush_save(void) {
  if (!g_open || !g_nvn || !g_save[0] || !g_nv) return;
  if (!cyc_nvram_export(0, g_nv, g_nvn)) return;
  if (memcmp(g_nv, g_last_nv, g_nvn) == 0) return;
  char tmp[1100]; snprintf(tmp, sizeof tmp, "%s.tmp", g_save);
  FILE *f = fopen(tmp, "wb");
  if (!f) return;
  fwrite(g_nv, 1, g_nvn, f); fclose(f);
  rename(tmp, g_save);
  memcpy(g_last_nv, g_nv, g_nvn);
}

void nbn_close(void) {
  if (!g_open) return;
  nbn_flush_save();
  g_open = 0;
  free(g_nv); free(g_last_nv); g_nv = g_last_nv = NULL;
  cyc_audio_enable(0);
}

const uint32_t *nbn_run_frame(uint32_t keys) {
  cyc_set_controller(0, (uint8_t)keys);
  cyc_run_frame();
  static unsigned n;
  if ((++n % 300) == 0) nbn_flush_save();      // a few seconds: the battery save reaches the disk without waiting for close
  return cyc_frame_argb();
}

int nbn_audio(int16_t *out, int max_frames) {
  static int16_t mono[4096];
  size_t total = 0, n;
  while (total < (size_t)max_frames && (n = cyc_audio_read(mono, 4096 < (size_t)max_frames - total ? 4096 : (size_t)max_frames - total)) > 0) {
    for (size_t i = 0; i < n; i++) { out[(total + i) * 2] = mono[i]; out[(total + i) * 2 + 1] = mono[i]; }
    total += n;
  }
  return (int)total;
}

int nbn_save_state(const char *path) { char e[128]; return cyc_state_save_file(path, e, sizeof e) ? 0 : -1; }
int nbn_load_state(const char *path) { char e[128]; return cyc_state_load_file(path, e, sizeof e) ? 0 : -1; }
