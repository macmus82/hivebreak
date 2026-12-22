/* HUD, title, menus, marine select, shop, tally, game over. */
#pragma bank 5
#include "ui.h"

/* ---------------------------------------------------------------- HUD (window layer) */
static const char w_name[11][7] = { "RIFLE ", "SHOTGN", "FLAMER", "LASER ", "PLASMA", "ROCKET", "CHAIN ", "TRIGUN", "SMART ", "RIPPER", "ARC   " };
static u32 shown; static u8 sd[7];
void hud_init(void) BANKED {
  static u8 b[20]; u8 y; memset(b, 0x87, 20); VBK_REG = 1; for (y = 0; y < 18; y++) set_win_tiles(0, y, 20, 1, b);
  VBK_REG = 0; memset(b, 0, 20); for (y = 0; y < 18; y++) set_win_tiles(0, y, 20, 1, b); memset(hud_buf, 0, 40); shown = p_score[me]; digits(shown, 7, sd); hud_dirty = 128;
}
static const u16 st_v[4] = { 1000, 100, 10, 1 };
static u8 score_roll(void) {           /* the counter chases the real score, one digit bump per frame */
  u32 d = p_score[me]-shown; u8 k, i, b; if (!d) return 0;
  k = d >= 1000 ? 0 : d >= 100 ? 1 : d >= 10 ? 2 : 3; shown += st_v[k]; i = 3+k;
  for (;;) { b = sd[i]+1; if (b < 26) { sd[i] = b; break; } sd[i] = 16; if (!i) break; i--; }
  return 1;
}
static u8 *put3(u8 *d, u16 v) { u8 k = 16, w; while (v >= 100) { v -= 100; k++; } *d++ = k; w = v; k = 16; while (w > 9) { w -= 10; k++; } *d++ = k; *d++ = 16+w; return d; }
void hud_update(void) BANKED {
  u8 *d = hud_buf, i, h, m = me; const char *s; u16 v, q; static u8 ct;
  if (p_score[m] != shown && !msg_t && !boss_on) { if (score_roll()) { d = hud_buf+33; for (i = 0; i < 7; i++) *d++ = sd[i]; hud_dirty |= 2; d = hud_buf; } }
  /* chain timer */
  if (chain_t && !msg_t && !boss_on) { i = chain_t > 90 ? T_BAR2 : chain_t > 40 ? T_BAR1 : (frame & 4) ? T_BAR0 : 0; if (i != ct) { ct = i; hud_buf[31] = i; hud_dirty |= 2; } }
  if (!(hud_dirty & 128)) return;
  *d++ = T_HEART; h = p_hp[m]; q = p_hpmax[m];
  for (i = 0; i < 16; i += 2) { *d++ = i >= (u8)q ? 0 : h >= 2 ? T_BAR2 : h ? T_BAR1 : T_BAR0; h = h > 2 ? h-2 : 0; }
  *d++ = 0; s = w_name[p_wpn[m]]; for (i = 6; i; i--) *d++ = *s++-32; *d++ = 0;
  d = put3(d, p_wpn[m] ? p_wammo[m] : p_ammo[m]);
  if (msg_t) { for (h = 0, i = 0; i < 20; i++) if (msg_b[i] > ' ') h = i+1; h = (20-h) >> 1; for (i = 0; i < h; i++) *d++ = 0; for (i = 0; h < 20; h++) *d++ = msg_b[i++]-32; }
  else if (boss_on) { *d++ = T_SKULL; q = boss_max/38; v = boss_hp; for (i = 0; i < 19; i++) { if (v > q) { *d++ = T_BAR2; v -= q; v = v > q ? v-q : 0; } else if (v) { *d++ = T_BAR1; v = 0; } else *d++ = T_BAR0; } }
  else {     /* TAG 000 _ G0 _ K _ X5# _ 0000000 */
    *d++ = T_TAG; d = put3(d, p_tags[m]); *d++ = 0; *d++ = T_GREN; *d++ = 16+p_gren[m]; *d++ = have_key && gmode == MODE_CAMPAIGN ? T_KEYI : gmode == MODE_INFINITE ? T_INF : 0; *d++ = 0;
    if (chain) { *d++ = 'X'-32; *d++ = 16+mult; *d++ = ct; } else { *d++ = 0; *d++ = 0; *d++ = 0; ct = 1; } *d++ = 0;
    for (i = 0; i < 7; i++) *d++ = sd[i];
  }
  hud_dirty = 3;
}

/* ---------------------------------------------------------------- title + main menu */
static const char *const mi[7] = { "CAMPAIGN", "LINK CO-OP", "INFINITE", "BOSS RUSH", "OPTIONS", "RECORDS", "CONTROLS" };
static const char *const mh[7] = { "SAVE " NAME_BASE, "TWO CHROMATICS", "NO END. NO MERCY.", "SIX KILLS, ONE LIFE", "", "", "READ ME FIRST" };
static u8 m_sel;
static u8 locked(u8 i) { return (i == 2 || i == 3) && !sv.unlocked; }
static void menu_draw(void) {
  u8 i, x, y; u_wipe(13, 5);
  for (i = 0; i < 7; i++) { x = i < 4 ? 0 : 11; y = 13+(i < 4 ? i : i-4); if (i == m_sel) { u_attr(x, y, 1, P_TEXT); u_tile(x, y, T_CUR); } u_text(x+1, y, locked(i) ? "?????????" : mi[i], P_TEXT); }
  u_mid(17, locked(m_sel) ? "FINISH THE CAMPAIGN" : mh[m_sel], P_TEXT);
}
static void title_pic(void) { u_open(MUS_TITLE); u_pic(PIC_TITLE, 0, 0, 0, 0); }
static u8 main_menu(u8 skip) {
  u8 k, t = 0;
  title_pic(); if (!skip) { u_mid(14, "PRESS START", P_TEXT); u_mid(17, "TWO THUMBS. ONE HIVE", P_TEXT); } else menu_draw();
  screen_on();
  if (!skip) for (;;) { k = u_key(); rs += 0x9E37 ^ DIV_REG; if (!(++t & 31)) { if (t & 32) u_wipe(14, 1); else u_mid(14, "PRESS START", P_TEXT); } if (k & (J_START | J_A)) { sfx(SFX_OK); menu_draw(); break; } }
  for (;;) {
    k = u_key(); rs += 0x9E37 ^ DIV_REG; t = m_sel;
    if (k & J_DOWN) t = t == 3 ? 0 : t == 6 ? 4 : t+1; if (k & J_UP) t = t == 0 ? 3 : t == 4 ? 6 : t-1;
    if (k & (J_LEFT | J_RIGHT)) t = t < 4 ? (t == 3 ? 6 : t+4) : t-4;
    if (t != m_sel) { m_sel = t; sfx(SFX_MOVE); menu_draw(); }
    if (k & (J_A | J_START)) { if (locked(m_sel)) { sfx(SFX_NO); continue; } sfx(SFX_OK); return m_sel; }
  }
}
/* who, how hard, and (linked) what to play */
static u16 row_src[24];
static u8 setup_screen(void) {
  u8 k, p, i, r = 0, rdy = 0, dirty = 3, rows = coop ? 3 : 2; static const char *const mn[3] = { "CAMPAIGN ", "INFINITE ", "BOSS RUSH" };
  u_open(255); u_mid(0, coop ? "CO-OP DEPLOYMENT" : "CHOOSE YOUR MARINE", P_AMBER);
  u_pic(PIC_BRANDT, 2, 2, 0, 0); u_pic(PIC_QUILL, 11, 2, 64, 3);
  u_text(2, 9, NAME_P1_FIRST, P_TEXT); u_text(2, 10, NAME_P1_LAST, P_TEXT); u_text(11, 9, NAME_P2_FIRST, P_TEXT); u_text(11, 10, NAME_P2_LAST, P_TEXT);
  u_text(1, 12, "MARINE", P_TEXT); u_text(1, 13, "DIFFICULTY", P_TEXT); if (coop) u_text(1, 14, "MODE", P_TEXT); u_text(0, 17, "A DEPLOY      B BACK", P_AMBER);
  memcpy(row_src, pal_bg, 48);
  for (;;) {
    if (dirty) {
      for (i = 0; i < 24; i++) { u16 c = row_src[i]; if (!coop && (i < 12) == p_char[me]) c = (c >> 2) & 0x1CE7; pal_bg[i] = c; }
      if (!black) { vsync_n(1); set_bkg_palette(0, 6, pal_bg); }
      for (i = 0; i < 3; i++) u_tile(0, 12+i, i == r ? T_CUR : 0);
      u_text(12, 12, p_char[me] ? NAME_P2_LAST "  " : NAME_P1_LAST "  ", P_AMBER); u_text(12, 13, diff ? "HARD" : "EASY", P_AMBER); if (coop) u_text(11, 14, mn[gmode], P_AMBER);
      u_text(2, 11, p_char[me] ? (coop ? "PARTNER" : "       ") : "YOU    ", P_AMBER); u_text(11, 11, p_char[me] ? "YOU    " : (coop ? "PARTNER" : "       "), P_AMBER);
      u_wipe(15, 1); u_mid(15, r == 1 ? (diff ? "FASTER, MORE ALIENS" : "MORE HEALTH") : r == 2 ? "" : p_char[me] ? "SHARPSHOOTER, MEDIC" : "SQUAD LEADER, DEMO", P_TEXT);
      if (rdy) { u_wipe(17, 1); u_mid(17, rdy & (1 << me) ? "WAITING FOR PARTNER" : "PARTNER IS READY: A", P_AMBER); }
      if (dirty == 3) screen_on(); dirty = 0;
    }
    k = u_key(); if (link_lost) return 0; rs += 0x9E37;
    if (k & J_DOWN) { r = r+1 == rows ? 0 : r+1; dirty = 1; } if (k & J_UP) { r = r ? r-1 : rows-1; dirty = 1; }
    if (k & (J_LEFT | J_RIGHT)) { dirty = 1; if (r == 0) { p_char[0] ^= 1; p_char[1] ^= 1; } else if (r == 1) diff ^= 1; else { gmode = gmode == 2 ? 0 : gmode+1; if (!sv.unlocked) gmode = 0; } }
    if (dirty) { sfx(SFX_MOVE); rdy = 0; }
    if (!coop && (k & J_B)) { sfx(SFX_NO); return 0; }
    for (p = 0; p < 2; p++) if (joyp[p] & (J_A | J_START)) { rdy |= 1 << p; dirty = 1; sfx(SFX_OK); }
    if (rdy == (coop ? 3 : 1)) return 1;
  }
}
static u8 link_lobby(void) {
  u8 r; u_open(255); u_mid(1, "LINK CO-OP", P_AMBER);
  u_text(1, 4, "1 JOIN TWO CHROMA-", P_TEXT); u_text(3, 5, "TICS WITH A LINK", P_TEXT); u_text(3, 6, "CABLE.", P_TEXT);
  u_text(1, 8, "2 OPEN THIS SCREEN", P_TEXT); u_text(3, 9, "ON BOTH OF THEM.", P_TEXT);
  u_text(1, 11, "3 ONE PLAYER, ONLY", P_TEXT); u_text(3, 12, "ONE, PRESSES A.", P_TEXT);
  u_text(0, 17, "A CONNECT     B BACK", P_AMBER); screen_on();
  while (joypad()) vsync_n(1);
  r = link_connect(); if (!r) { sfx(SFX_NO); return 0; }
  r = link_byte(sv.manual); p_manual[me] = sv.manual; p_manual[me ^ 1] = r;
  r = link_byte(sv.unlocked); if (r) sv.unlocked |= r; link_prime();
  sfx(SFX_SAVE); return !link_lost;
}
static u8 been;
u8 title_screen(void) BANKED {
  u8 i, p;
  for (;;) {
    link_stop(); i = main_menu(been); been = 1; diff = 0; p_char[0] = sv.chr; p_char[1] = sv.chr ^ 1; p_manual[0] = sv.manual; gmode = MODE_CAMPAIGN;
    if (i == 4) { options_screen(); continue; } if (i == 5) { records_screen(); continue; } if (i == 6) { howto_screen(); continue; }
    if (i == 1) { if (!link_lobby()) continue; p_char[0] = 0; p_char[1] = 1; } else gmode = i == 2 ? MODE_INFINITE : i == 3 ? MODE_BOSSRUSH : MODE_CAMPAIGN;
    if (setup_screen()) break;
    if (link_lost) { link_error(); }
  }
  if (!coop) { sv.chr = p_char[0]; save_store(); rs ^= ((u16)DIV_REG << 8) | vbl_n; if (!rs) rs = 0xBEEF; }
  ending = 0; area = gmode == MODE_BOSSRUSH ? 1 : 0; lvl = 0; stage = 0; frames16 = 0; players_reset();
  if (gmode == MODE_BOSSRUSH) { continues = 0; for (p = 0; p < 2; p++) for (i = 0; i < 5; i++) p_up[p][i] = i == UP_HP ? 4 : 2; }
  if (gmode == MODE_INFINITE) continues = 0;
  players_room(); if (gmode == MODE_INFINITE) area = rndn(7);
  return 0;
}
void link_error(void) BANKED { link_stop(); u_open(MUS_NONE); u_mid(7, "LINK LOST", P_AMBER); u_mid(9, "CHECK THE CABLE", P_TEXT); screen_on(); u_wait(15); }

/* ---------------------------------------------------------------- options, records */
static void onoff(u8 y, u8 v) { u_text(15, y, v ? "ON " : "OFF", P_AMBER); }
void options_screen(void) BANKED {
  u8 r = 0, k, i, d = 2; static const char *const h1[3] = { "THE GUN TRACKS THE", "THE CHIPTUNE", "THE CAMERA KICKS" }, *const h2[3] = { "CLOSEST ALIEN", "SOUNDTRACK", "ON EXPLOSIONS" };
  u_open(255); u_mid(1, "OPTIONS", P_AMBER); u_text(2, 5, "AIM ASSIST", P_TEXT); u_text(2, 7, "MUSIC", P_TEXT); u_text(2, 9, "SCREEN SHAKE", P_TEXT); u_text(0, 17, "A CHANGE      B BACK", P_AMBER);
  for (;;) {
    if (d) { onoff(5, !sv.manual); onoff(7, sv.music); onoff(9, !sv.shakeoff); for (i = 0; i < 3; i++) u_tile(0, 5+(i << 1), i == r ? T_CUR : 0); u_wipe(12, 2);
      if (!r && sv.manual) { u_mid(12, "THE GUN STAYS WHERE", P_TEXT); u_mid(13, "A + D-PAD PUT IT", P_TEXT); } else { u_mid(12, h1[r], P_TEXT); u_mid(13, h2[r], P_TEXT); } if (d == 2) screen_on(); d = 0; }
    k = u_key();
    if (k & J_DOWN) { r = r == 2 ? 0 : r+1; d = 1; sfx(SFX_MOVE); } if (k & J_UP) { r = r ? r-1 : 2; d = 1; sfx(SFX_MOVE); }
    if (k & (J_A | J_LEFT | J_RIGHT)) { if (!r) sv.manual ^= 1; else if (r == 1) { sv.music ^= 1; music(MUS_NONE); music(MUS_TITLE); } else sv.shakeoff ^= 1; d = 1; sfx(SFX_OK); }
    if (k & (J_B | J_START)) { sfx(SFX_NO); save_store(); return; }
  }
}
static void put_time(u8 x, u8 y, u16 f) { u16 s = f/60; u_num(x, y, s/60, 2); u_tile(x+2, y, ':'-32); u_num(x+3, y, s%60, 2); }
void records_screen(void) BANKED {
  u_open(255); u_mid(1, "RECORDS", P_AMBER);
  u_text(1, 4, "CAMPAIGN EASY", P_TEXT); u_num(12, 5, sv.hi[0], 7); u_text(1, 6, "CAMPAIGN HARD", P_TEXT); u_num(12, 7, sv.hi[1], 7);
  u_text(1, 9, "INFINITE", P_TEXT); u_num(12, 10, sv.hi[2], 7); u_text(1, 10, "STAGE", P_TEXT); u_num(7, 10, sv.best_wave, 2);
  u_text(1, 12, "BOSS RUSH", P_TEXT); if (sv.best_rush) put_time(14, 12, sv.best_rush); else u_text(14, 12, "--:--", P_TEXT);
  if (sv.true_done) { u_tile(1, 14, T_STAR); u_text(3, 14, "TRUE ENDING SEEN", P_AMBER); } if (sv.hard_done) { u_tile(1, 15, T_STAR); u_text(3, 15, "HARD MODE BEATEN", P_AMBER); }
  screen_on(); while (!(u_key() & (J_A | J_B | J_START))) ; sfx(SFX_NO);
}

/* ---------------------------------------------------------------- tally + quartermaster */
/* the number of steps must not depend on a value only one console has: every step reads the pads of both */
static void count_up(u8 x, u8 y, u16 v, u8 n, u8 steps) { u8 k; for (k = 0; ; k++) { u_num(x, y, k == steps ? v : (v/steps)*k+(v % steps)*k/steps, n); if (k == steps) break; if (v) sfx(SFX_TAG); u_key(); u_key(); } }
void tally_screen(void) BANKED {
  u_open(255); u_mid(1, area_name_get(area-1), P_AMBER); u_mid(2, "SECURED", P_AMBER);
  u_text(2, 5, "SURVIVORS", P_TEXT); u_text(2, 7, "KILLS", P_TEXT); u_text(2, 9, "DOG TAGS", P_TEXT); u_text(2, 11, "SCORE", P_TEXT);
  u_tile(0, 5, T_SURVI); u_tile(0, 7, T_SKULL); u_tile(0, 9, T_TAG); u_tile(0, 11, T_STAR); screen_on();
  count_up(13, 5, saved, 2, 8); u_tile(15, 5, '/'-32); u_num(16, 5, saved_total, 2); count_up(15, 7, kills > 999 ? 999 : kills, 3, 18); count_up(15, 9, p_tags[me], 3, 18); u_num(11, 11, p_score[me], 7);
  if (!conts_used && saved+(u8)(19-saved_total) >= 13)       /* 19 = sum of n_surv: can 13 still be reached? */
    u_mid(14, "TRUTH WITHIN REACH", P_AMBER); else u_mid(14, conts_used ? "CONTINUES USED" : "TOO MANY LEFT BEHIND", P_TEXT);
  u_wait(17);
}
static const u8 cost[5] = { 15, 25, 40, 60, 80 };
static const char *const u_nm[6] = { "ARMOUR", "BOOTS", "FIREPWR", "AMMO", "GRENADE", "DEPLOY" };
static const char *const u_ds[6] = { "+2 MAX HEALTH", "RUN FASTER", "+25% DAMAGE", "+24 ROUNDS" , "CARRY ONE MORE", "BACK TO THE HIVE" };
static u8 sh_cur[2], sh_rdy;
static void shop_draw(void) {
  u8 i, k, l, m = me; u_num(16, 1, p_tags[m], 3);
  for (i = 0; i < 6; i++) {
    u_tile(0, 10+i, i == sh_cur[m] ? T_CUR : 0); u_attr(1, 10+i, 7, i == sh_cur[m] ? P_AMBER : P_TEXT); if (i == 5) break; l = p_up[m][i];
    for (k = 0; k < 5; k++) u_tile(9+k, 10+i, k < l ? T_PIP1 : T_PIP0);
    if (l == 5) u_text(15, 10+i, " MAX", P_TEXT); else { u_tile(15, 10+i, T_TAG); u_num(16, 10+i, cost[l], 3); u_attr(15, 10+i, 4, p_tags[m] >= cost[l] ? P_AMBER : P_TEXT); }
  }
  u_wipe(17, 1); if (sh_rdy & (1 << m)) u_mid(17, "WAITING FOR PARTNER", P_AMBER); else u_mid(17, u_ds[sh_cur[m]], P_TEXT);
}
void shop_screen(void) BANKED {
  u8 p, k, c, l, i, d = 0;
  u_open(MUS_SHOP); u_pic(p_char[me] ? PIC_QUILL : PIC_BRANDT, 1, 1, 0, 0);
  u_text(9, 1, "TAGS", P_TEXT); u_tile(15, 1, T_TAG); u_text(9, 3, "QUARTER-", P_AMBER); u_text(9, 4, "MASTER", P_AMBER); u_text(9, 6, "THEY DON'T", P_TEXT); u_text(9, 7, "NEED THESE", P_TEXT); u_text(9, 8, "ANY MORE.", P_TEXT);
  for (i = 0; i < 6; i++) u_text(1, 10+i, u_nm[i], P_TEXT);
  sh_cur[0] = sh_cur[1] = 0; sh_rdy = 0; shop_draw(); screen_on();
  while (sh_rdy != (coop ? 3 : 1)) {
    u_key(); if (link_lost) return;
    for (p = 0; p < 2; p++) {
      k = joyp[p]; if (!k || (sh_rdy & (1 << p))) continue; c = sh_cur[p];
      if (k & J_DOWN) c = c == 5 ? 0 : c+1; if (k & J_UP) c = c ? c-1 : 5; if (k & J_START) { if (c == 5) k |= J_A; c = 5; }
      if (c != sh_cur[p]) { sh_cur[p] = c; if (p == me) sfx(SFX_MOVE); }
      if (k & J_A) {
        if (c == 5) { sh_rdy |= 1 << p; sfx(SFX_OK); }
        else { l = p_up[p][c]; if (l < 5 && p_tags[p] >= cost[l]) { p_tags[p] -= cost[l]; p_up[p][c]++; if (c == UP_GREN) p_gren[p]++; if (p == me) sfx(SFX_WPN); } else if (p == me) sfx(SFX_NO); }
      }
      d = 1;
    }
    if (d) { shop_draw(); d = 0; }
  }
  players_room();
}

/* ---------------------------------------------------------------- down and out */
static void record(void) {
  u8 k = gmode == MODE_INFINITE ? 2 : diff; u32 s = p_score[me];
  if (gmode == MODE_BOSSRUSH) return;
  if (gmode == MODE_INFINITE && stage+1 > sv.best_wave) sv.best_wave = stage+1;
  if (s > sv.hi[k]) { sv.hi[k] = s; u_mid(9, "NEW RECORD!", P_AMBER); }
  save_store();
}
u8 gameover_screen(void) BANKED {
  u8 n = 9, t = 0, k;
  u_open(MUS_OVER);
  if (continues && gmode == MODE_CAMPAIGN) {
    u_mid(4, "MARINE DOWN", P_AMBER); u_text(5, 8, "CONTINUE?", P_TEXT); u_text(4, 12, "CREDITS", P_TEXT); u_num(13, 12, continues, 1); u_mid(15, "A YES       B NO", P_AMBER); screen_on();
    for (;;) {
      u_num(15, 8, n, 1); k = u_key(); if (link_lost) return 0;
      if (k & (J_A | J_START)) { sfx(SFX_SAVE); continues--; conts_used++; return 1; }
      if (k & J_B) t = 59;
      if (++t == 60) { t = 0; if (!n--) break; sfx(SFX_MOVE); }
    }
    u_open(255);
  }
  u_mid(3, gmode == MODE_INFINITE ? "OVERRUN" : "MISSION FAILED", P_AMBER); u_text(3, 6, "SCORE", P_TEXT); u_num(10, 6, p_score[me], 7);
  if (gmode == MODE_INFINITE) { u_text(3, 7, "STAGE", P_TEXT); u_num(15, 7, stage+1, 2); } else if (gmode == MODE_CAMPAIGN) { u_text(3, 7, "SAVED", P_TEXT); u_num(15, 7, saved, 2); }
  record(); u_mid(13, "THE HIVE REMEMBERS", P_TEXT); screen_on(); u_wait(16); return 0;
}
void record_win(void) BANKED { record(); }
