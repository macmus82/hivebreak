/* Screen toolkit: text, pictures, typewriter. Bank 0. */
#include "ui.h"
#include "pics.h"
typedef struct { u8 bank; const u8 *t, *m, *a; const u16 *p; u8 n, w, h, np; } pic_t;
static const pic_t pics[6] = {
  { PIC_TITLE_BANK, pic_title_t, pic_title_m, pic_title_a, pic_title_p, PIC_TITLE_N, 20, 13, 7 },
  { PIC_INTRO_BANK, pic_intro_t, pic_intro_m, pic_intro_a, pic_intro_p, PIC_INTRO_N, 20, 9, 7 },
  { PIC_ENDGOOD_BANK, pic_endgood_t, pic_endgood_m, pic_endgood_a, pic_endgood_p, PIC_ENDGOOD_N, 20, 9, 7 },
  { PIC_ENDBAD_BANK, pic_endbad_t, pic_endbad_m, pic_endbad_a, pic_endbad_p, PIC_ENDBAD_N, 20, 9, 7 },
  { PIC_BRANDT_BANK, pic_brandt_t, pic_brandt_m, pic_brandt_a, pic_brandt_p, PIC_BRANDT_N, 7, 7, 3 },
  { PIC_QUILL_BANK, pic_quill_t, pic_quill_m, pic_quill_a, pic_quill_p, PIC_QUILL_N, 7, 7, 3 } };
static u8 row[32];

void setpal(u8 s, u16 a, u16 b, u16 c, u16 d) NONBANKED { u16 *p = pal_bg+((u16)s << 2); *p++ = a; *p++ = b; *p++ = c; *p = d; }
void u_wipe(u8 y, u8 n) NONBANKED {
  while (n--) { memset(row, P_TEXT, 20); VBK_REG = 1; set_bkg_tiles(0, y, 20, 1, row); memset(row, 0, 20); VBK_REG = 0; set_bkg_tiles(0, y, 20, 1, row); y++; }
}
void u_open(u8 mus) NONBANKED {
  screen_off(); msg_t = 0; camx = camy = 0; u_wipe(0, 19);
  setpal(P_TEXT, RGB8(0, 0, 8), RGB8(0, 0, 8), RGB8(120, 152, 192), RGB8(248, 248, 248)); setpal(P_AMBER, RGB8(0, 0, 8), RGB8(0, 0, 8), RGB8(216, 112, 16), RGB8(255, 216, 96));
  if (mus != 255) music(mus);
}
void u_attr(u8 x, u8 y, u8 w, u8 pal) NONBANKED { memset(row, pal, w); VBK_REG = 1; set_bkg_tiles(x, y, w, 1, row); VBK_REG = 0; }
void u_tile(u8 x, u8 y, u8 t) NONBANKED { set_bkg_tiles(x, y, 1, 1, &t); }
void u_text(u8 x, u8 y, const char *s, u8 pal) NONBANKED {
  static u8 b[20]; u8 n = 0; while (*s && n < 20) b[n++] = *s++-32; if (!n) return; u_attr(x, y, n, pal); set_bkg_tiles(x, y, n, 1, b);
}
void u_mid(u8 y, const char *s, u8 pal) NONBANKED { u8 n = strlen(s); u_text((20-n) >> 1, y, s, pal); }
static const u32 p10[7] = { 1000000, 100000, 10000, 1000, 100, 10, 1 };
void digits(u32 v, u8 n, u8 *d) NONBANKED {
  const u32 *p = p10+7-n; u8 k;
  while (n--) { k = 16; while (v >= *p) { v -= *p; if (++k == 25) break; } *d++ = k; p++; }
}
void u_num(u8 x, u8 y, u32 v, u8 n) NONBANKED { static u8 b[8]; digits(v, n, b); set_bkg_tiles(x, y, n, 1, b); }
void u_pic(u8 id, u8 x, u8 y, u8 tile0, u8 pal0) NONBANKED {
  const pic_t *p = pics+id; u8 j, i; u16 o = 0; const u16 lo = tile0 < 128 ? 0x9000+((u16)tile0 << 4) : 0x8800+((u16)(tile0-128) << 4);
  if (tile0+(u16)p->n <= 128 || tile0 >= 128) set_bank_tiles(p->bank, p->t, 1, lo, (u16)p->n << 4);
  else { i = 128-tile0; set_bank_tiles(p->bank, p->t, 1, lo, (u16)i << 4); set_bank_tiles(p->bank, p->t+((u16)i << 4), 1, 0x8800, (u16)(p->n-i) << 4); }
  for (j = 0; j < p->h; j++) {
    copy_far(p->bank, p->m+o, row, p->w); for (i = 0; i < p->w; i++) row[i] += tile0; set_bkg_tiles(x, y+j, p->w, 1, row);
    copy_far(p->bank, p->a+o, row, p->w); for (i = 0; i < p->w; i++) row[i] += pal0; VBK_REG = 1; set_bkg_tiles(x, y+j, p->w, 1, row); VBK_REG = 0;
    o += p->w;
  }
  pal_far(p->bank, p->p, pal0, p->np, 0);
}
u8 u_key(void) NONBANKED { vsync_n(1); input_sync(); return joyp[0] | joyp[1]; }
void u_type(u8 x, u8 y, u8 w, const char *s) NONBANKED {
  u8 c = 0, n, fast = 0, k; const char *q;
  while (*s) {
    if (*s == '\n') { c = 0; y++; s++; continue; }
    if (*s == ' ') { s++; if (c) c++; continue; }
    for (q = s, n = 0; *q > ' '; q++) n++;
    if (c+n > w) { c = 0; y++; }
    while (n--) {
      u_tile(x+c, y, *s++-32); c++;
      if (!fast) { if (!(c & 1)) sfx(SFX_MOVE); for (k = 2; k; k--) if (u_key() & (J_A | J_B | J_START)) fast = 1; if (link_lost) return; }
    }
  }
}
void u_wait(u8 y) NONBANKED {
  u8 t = 0;
  for (;;) {
    if (!(t & 31)) { if (t & 32) u_wipe(y, 1); else { u_attr(18, y, 1, P_AMBER); u_tile(18, y, T_CUR); } }
    t++;
    if ((u_key() & (J_A | J_START)) || link_lost) break;
  }
  sfx(SFX_OK);
}
