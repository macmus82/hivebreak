/* Screen toolkit (bank 0, so strings in the caller's bank stay readable) */
#ifndef UI_H
#define UI_H
#include "game.h"
enum { PIC_TITLE, PIC_INTRO, PIC_ENDGOOD, PIC_ENDBAD, PIC_BRANDT, PIC_QUILL };
#define P_AMBER 6
#define P_TEXT 7
void u_open(u8 mus) NONBANKED;                                  /* fade out, clear, text palettes */
void u_text(u8 x, u8 y, const char *s, u8 pal) NONBANKED;
void u_mid(u8 y, const char *s, u8 pal) NONBANKED;
void u_attr(u8 x, u8 y, u8 w, u8 pal) NONBANKED;
void u_tile(u8 x, u8 y, u8 t) NONBANKED;
void u_num(u8 x, u8 y, u32 v, u8 n) NONBANKED;
void u_wipe(u8 y, u8 n) NONBANKED;                              /* blank n text rows */
void u_pic(u8 id, u8 x, u8 y, u8 tile0, u8 pal0) NONBANKED;
void u_type(u8 x, u8 y, u8 w, const char *s) NONBANKED;         /* word wrapped typewriter */
u8 u_key(void) NONBANKED;                                       /* one lockstepped UI frame; keys pressed by anyone */
void u_wait(u8 y) NONBANKED;                                    /* blink a prompt until A / START */
void digits(u32 v, u8 n, u8 *d) NONBANKED;
void setpal(u8 slot, u16 a, u16 b, u16 c, u16 d) NONBANKED;
const char *area_name_get(u8 a) NONBANKED;
void howto_screen(void) BANKED; void records_screen(void) BANKED; void options_screen(void) BANKED;
#endif
