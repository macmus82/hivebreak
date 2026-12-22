/* Four channel music driver + sound effects. Data comes from tools/gen_music.py (bank 7). */
#pragma bank 7
#include "game.h"
#include "music.h"
u8 snd_slow;
typedef struct { u16 pos, ret; u8 dur, wait, inst, note, t, vol, on; i8 tr; } chan_t;
static chan_t ch[4]; static u8 speed, row_t, playing_song, wave_now = 255; u8 want_song = 255, sfx_req, sfx_pri;
static const u8 *fx1, *fx4; static u8 fx1_t, fx4_t;
static chan_t *c; static u8 ci; static const u8 *in;

static void note_off(void) { if (ci == 0) { if (!fx1_t) { NR12_REG = 0; NR14_REG = 0x80; } } else if (ci == 1) { NR22_REG = 0; NR24_REG = 0x80; } else if (ci == 2) NR32_REG = 0; else if (!fx4_t) { NR42_REG = 0; NR44_REG = 0x80; } c->on = 0; }
static void set_wave(u8 w) { u8 i; const u8 *s = mus_waves+((u16)w << 4); volatile u8 *d = (volatile u8 *)0xFF30; NR30_REG = 0; for (i = 16; i; i--) *d++ = *s++; NR30_REG = 0x80; wave_now = w; }
static void freq(u8 trig) {
  u8 n = c->note, k, a; u16 f; const u8 *tb;
  if (in[2]) { tb = mus_arps+((u16)in[2] << 2); k = c->t % 3; if (in[3] & 0x80) k = (c->t >> 1) % 3; n += tb[k]; }
  f = mus_freq[n];
  a = in[3] & 0x0F;                       /* vibrato depth after 12 ticks */
  if (a && c->t > 12) { k = (c->t >> 1) & 7; k = k > 4 ? 8-k : k; f += (i16)(k*a)-(a << 1); }
  if (in[4]) { if (in[4] & 0x80) f -= (u16)(in[4] & 0x7F)*c->t; else f += (u16)in[4]*c->t; if (f > 2040) f = in[4] & 0x80 ? 32 : 2040; }
  if (ci == 0) { NR13_REG = (u8)f; NR14_REG = (f >> 8) | trig; } else if (ci == 1) { NR23_REG = (u8)f; NR24_REG = (f >> 8) | trig; } else { NR33_REG = (u8)f; NR34_REG = (f >> 8) | trig; }
}
static void note_on(void) {
  u8 v; c->t = 0; c->on = 1;
  if (ci == 3) { if (fx4_t) return; in = mus_drums+((u16)c->note << 2); NR41_REG = 0; NR42_REG = in[0]; NR43_REG = in[1]; NR44_REG = 0x80; return; }
  if (ci == 2) { set_wave(in[0]); NR32_REG = in[1]; freq(0x80); return; }
  v = in[1];
  if (ci == 0) { if (fx1_t) return; NR10_REG = 0; NR11_REG = in[0] & 0xC0; NR12_REG = v; } else { NR21_REG = in[0] & 0xC0; NR22_REG = v; }
  freq(0x80);
}
static void step(void) {
  u8 b; const u8 *p;
  if (c->wait && --c->wait) return;
  for (;;) {
    p = mus_data+c->pos; b = *p++; c->pos++;
    if (b < 0x60) { c->note = b+c->tr; if (ci == 3) c->note = b; c->wait = c->dur; in = mus_inst+((u16)c->inst << 3); note_on(); return; }
    if (b == 0x60) { c->wait = c->dur; note_off(); return; }
    if (b == 0x61) { c->wait = c->dur; return; }
    if (b < 0xC0) { c->dur = (b & 0x3F)+1; continue; }
    if (b < 0xE0) { c->inst = b & 31; continue; }
    switch (b) {
      case 0xE0: c->ret = c->pos+2; c->pos = p[0] | ((u16)p[1] << 8); break;
      case 0xE1: c->pos = c->ret; break;
      case 0xE2: c->pos = p[0] | ((u16)p[1] << 8); break;
      case 0xE3: c->tr = (i8)p[0]; c->pos++; break;
      default: c->pos--; c->wait = 255; note_off(); return;
    }
  }
}
static void fx_step(void) {
  if (fx1_t && !--fx1_t) { fx1 += 6; fx1_t = fx1[0]; if (!fx1_t) { NR10_REG = 0; NR12_REG = 0; NR14_REG = 0x80; fx1 = 0; } else goto w1; }
  goto n1;
w1: NR10_REG = fx1[1]; NR11_REG = fx1[2]; NR12_REG = fx1[3]; NR13_REG = fx1[4]; NR14_REG = fx1[5];
n1:
  if (fx4_t && !--fx4_t) { fx4 += 3; fx4_t = fx4[0]; if (!fx4_t) { NR42_REG = 0; NR44_REG = 0x80; fx4 = 0; } else { NR42_REG = fx4[1]; NR43_REG = fx4[2]; NR44_REG = 0x80; } }
  if (!fx1_t && !fx4_t) sfx_pri = 0;
}
void snd_tick(void) NONBANKED;
static void tick(void) {
  u8 i; const u8 *s;
  if (want_song != 255) {
    i = want_song; want_song = 255; playing_song = i; for (ci = 0; ci < 4; ci++) { c = &ch[ci]; c->on = 0; note_off(); }
    if (i) { s = mus_songs+((u16)(i-1)*9); speed = s[0]; row_t = 1; for (i = 0; i < 4; i++) { c = &ch[i]; c->pos = s[1+(i << 1)] | ((u16)s[2+(i << 1)] << 8); c->wait = 0; c->dur = 1; c->tr = 0; c->inst = 0; } }
  }
  if (sfx_req) {
    i = sfx_req; sfx_req = 0; s = sfx_tab+((u16)(i-1)*5);
    sfx_pri = s[0];
    { u16 o = s[1] | ((u16)s[2] << 8); if (o != 0xFFFF) { fx1 = sfx_data+o; fx1_t = fx1[0]; NR10_REG = fx1[1]; NR11_REG = fx1[2]; NR12_REG = fx1[3]; NR13_REG = fx1[4]; NR14_REG = fx1[5]; } }
    { u16 o = s[3] | ((u16)s[4] << 8); if (o != 0xFFFF) { fx4 = sfx_data+o; fx4_t = fx4[0]; NR41_REG = 0; NR42_REG = fx4[1]; NR43_REG = fx4[2]; NR44_REG = 0x80; } }
  } else if (fx1_t | fx4_t) fx_step();
  if (!playing_song) return;
  if (!--row_t) { row_t = snd_slow ? speed+(speed >> 1)+1 : speed; for (ci = 0; ci < 4; ci++) { c = &ch[ci]; step(); } }
  for (ci = 0; ci < 4; ci++) {
    c = &ch[ci]; if (!c->on) continue; if (c->t < 250) c->t++;
    if (ci == 3) { in = mus_drums+((u16)c->note << 2); if (c->t == in[2] && !fx4_t) NR43_REG = in[3]; continue; }
    in = mus_inst+((u16)c->inst << 3);
    if (in[5] && c->t == in[5]) { note_off(); continue; }        /* gate */
    if (ci == 2) { if (in[6] && !(c->t % in[6]) && in[7] && c->t/in[6] <= in[7]) { set_wave(in[0]+c->t/in[6]); freq(0x80); continue; } if (in[4] || in[3]) freq(0); continue; }
    if (ci == 0 && fx1_t) continue;
    if (in[6] && c->t == in[6]) { if (ci) NR21_REG = in[7] & 0xC0; else NR11_REG = in[7] & 0xC0; }
    if (in[2] || in[3] || in[4]) freq(0);
  }
}
void snd_isr(void) NONBANKED { u8 old = _current_bank; SWITCH_ROM(7); tick(); SWITCH_ROM(old); }
void snd_init(void) NONBANKED { NR52_REG = 0x80; NR51_REG = 0xFF; NR50_REG = 0x77; NR10_REG = 0; want_song = 0; }
static u8 last_song;
void music(u8 n) NONBANKED { if (n == last_song && n) return; last_song = n; want_song = sv.music || !n ? n : 0; }
void sfx(u8 n) NONBANKED { u8 old, p; if (!n) return; old = _current_bank; SWITCH_ROM(7); p = sfx_tab[(u16)(n-1)*5]; SWITCH_ROM(old); if (p >= sfx_pri) { sfx_pri = p; sfx_req = n; } }
