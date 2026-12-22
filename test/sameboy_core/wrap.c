#include "gb.h"
#include <stdlib.h>
#include <string.h>
typedef struct { GB_gameboy_t gb; uint32_t px[160*144], shown[160*144]; int vbl; uint64_t cyc; bool bit; void *partner; int16_t *aud; int an, amax; unsigned nser; uint8_t snap[0x2000]; uint16_t lo, hi; } M;
static uint32_t rgb(GB_gameboy_t *gb, uint8_t r, uint8_t g, uint8_t b) { return r | g << 8 | b << 16 | 0xFF000000u; }
static void vb(GB_gameboy_t *gb, GB_vblank_type_t t) { M *m = GB_get_user_data(gb); m->vbl++; memcpy(m->shown, m->px, sizeof m->px); if (m->partner && gb->pc >= m->lo && gb->pc < m->hi) { size_t s; uint16_t b; memcpy(m->snap, GB_get_direct_access(gb, GB_DIRECT_ACCESS_RAM, &s, &b), 0x2000); } }
uint8_t *m_snap(M *m);
static void smp(GB_gameboy_t *gb, GB_sample_t *s) { M *m = GB_get_user_data(gb); if (m->aud && m->an < m->amax) { m->aud[m->an*2] = s->left; m->aud[m->an*2+1] = s->right; m->an++; } }
static void bs(GB_gameboy_t *gb, bool b) { ((M *)GB_get_user_data(gb))->bit = b; }
static bool be(GB_gameboy_t *gb) { M *m = GB_get_user_data(gb), *p = m->partner; bool r; if (!p) return true; m->nser++; r = GB_serial_get_data_bit(&p->gb); GB_serial_set_data_bit(&p->gb, m->bit); return r; }
static void quiet(GB_gameboy_t *gb, const char *s, GB_log_attributes a) { }
M *m_new(const char *boot, const char *rom, int rate) {
  M *m = calloc(1, sizeof(M)); GB_init(&m->gb, GB_MODEL_CGB_E); GB_set_user_data(&m->gb, m); GB_set_log_callback(&m->gb, quiet); if (GB_load_boot_rom(&m->gb, boot) || GB_load_rom(&m->gb, rom)) return 0;
  GB_set_pixels_output(&m->gb, m->px); GB_set_rgb_encode_callback(&m->gb, rgb); GB_set_vblank_callback(&m->gb, vb); GB_set_color_correction_mode(&m->gb, GB_COLOR_CORRECTION_DISABLED);
  GB_set_sample_rate(&m->gb, rate); GB_apu_set_sample_callback(&m->gb, smp); if (rate) GB_set_highpass_filter_mode(&m->gb, GB_HIGHPASS_ACCURATE); return m;
}
void m_link(M *a, M *b) { a->partner = b; b->partner = a; GB_set_serial_transfer_bit_start_callback(&a->gb, bs); GB_set_serial_transfer_bit_start_callback(&b->gb, bs); GB_set_serial_transfer_bit_end_callback(&a->gb, be); GB_set_serial_transfer_bit_end_callback(&b->gb, be); }
void m_cut(M *a, M *b) { a->partner = b->partner = 0; }
void m_run(M *m, int n) { int t = m->vbl+n; while (m->vbl < t) GB_run(&m->gb); }
/* both machines side by side in time. skew: the second one's crystal is that many parts per million off */
void m_run2(M *a, M *b, int n, int ppm) { int t = a->vbl+n; while (a->vbl < t) { if (a->cyc*1000000 <= b->cyc*(uint64_t)(1000000+ppm)) a->cyc += GB_run(&a->gb); else b->cyc += GB_run(&b->gb); if (a->cyc > 1000000000 && b->cyc > 1000000000) { a->cyc -= 1000000000; b->cyc = (uint64_t)((b->cyc*(double)(1000000+ppm)-1e15)/(1000000+ppm)); } } }
void m_key(M *m, int k, int d) { GB_set_key_state(&m->gb, k, d); }
uint8_t *m_ram(M *m) { size_t s; uint16_t b; return GB_get_direct_access(&m->gb, GB_DIRECT_ACCESS_RAM, &s, &b); }
uint8_t *m_dir(M *m, int w, int *n) { size_t s; uint16_t b; uint8_t *p = GB_get_direct_access(&m->gb, w, &s, &b); *n = s; return p; }
uint32_t *m_px(M *m) { return m->shown; }
unsigned m_ser(M *m) { return m->nser; }
int m_rd(M *m, int a) { return GB_safe_read_memory(&m->gb, a); }
void m_aud(M *m, int16_t *p, int max) { m->aud = p; m->an = 0; m->amax = max; }
int m_an(M *m) { return m->an; }
uint8_t *m_snap(M *m) { return m->snap; }
void m_idle(M *m, int lo, int hi) { m->lo = lo; m->hi = hi; }
