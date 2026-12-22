/* Area maps, random rooms, waves, doors, pickups, survivors, tactical map. */
#pragma bank 4
#include "game.h"

static const u8 n_rooms[7] = { 5, 6, 6, 7, 7, 7, 5 }, n_surv[7] = { 2, 3, 3, 3, 3, 3, 2 };
static const i8 dcell[4] = { -5, 1, 5, -1 };
static const u8 col5[25] = { 0,1,2,3,4, 0,1,2,3,4, 0,1,2,3,4, 0,1,2,3,4, 0,1,2,3,4 };
static const u8 *const a_gfx[7] = { gfx_a0, gfx_a1, gfx_a2, gfx_a3, gfx_a4, gfx_a5, gfx_a6 }, *const a_mtt[7] = { mtt_0, mtt_1, mtt_2, mtt_3, mtt_4, mtt_5, mtt_6 }, *const a_mta[7] = { mta_0, mta_1, mta_2, mta_3, mta_4, mta_5, mta_6 };
static const u16 *const a_pal[7] = { bgpal_0, bgpal_1, bgpal_2, bgpal_3, bgpal_4, bgpal_5, bgpal_6 };
static const u8 a_nt[7] = AREA_TILES;
static u8 mod_t, hint_n;
static u8 dist[25], left, live_max, sp_t, ammo_t, boss_wait, pad_on, inf_n, brutes;

/* ---------------------------------------------------------------- area map */
static u8 step_ok(u8 c, u8 d) { if (d == 0) return c >= 5; if (d == 1) return col5[c] != 4; if (d == 2) return c < 20; return col5[c] != 0; }
static void link(u8 c, u8 d) { w_conn[c] |= 1 << d; w_conn[c+dcell[d]] |= 1 << (d ^ 2); }
void area_gen(void) BANKED {
  u8 c, d, q, n, tries, best, i, far, bp;
  hint_n = 0;
  cur = 22; have_key = 0;
  if (gmode != MODE_CAMPAIGN) {
    memset(w_type, 0, 25); memset(w_conn, 0, 25); memset(w_flag, 0, 25);
    if (gmode == MODE_BOSSRUSH) { w_type[22] = RT_BOSS; have_key = 1; } else { stage = 0; w_type[22] = RT_NORMAL; w_conn[22] = 1; }
    w_seed[22] = ((u16)rnd() << 8) | rnd(); return;
  }
retry:
  memset(w_type, 0, 25); memset(w_conn, 0, 25); memset(w_flag, 0, 25);
  cur = 20+rndn(5); w_type[cur] = RT_START; n = 1; tries = 0;
  while (n < n_rooms[area]+1 && ++tries) {
    c = rndn(25); d = rnd() & 3; if (!w_type[c] || !step_ok(c, d)) continue; q = c+dcell[d];
    if (w_type[q]) { if (!(rnd() & 15)) link(c, d); continue; }
    w_type[q] = RT_NORMAL; link(c, d); n++;
  }
  if (n < n_rooms[area]+1) goto retry;
  memset(dist, 99, 25); dist[cur] = 0;
  for (i = 0; i < 12; i++) for (c = 0; c < 25; c++) if (dist[c] == i) for (d = 0; d < 4; d++) if (w_conn[c] & (1 << d)) { q = c+dcell[d]; if (dist[q] == 99) dist[q] = i+1; }
  best = NONE; far = 0; bp = 0;
  for (c = 0; c < 25; c++) if (w_type[c] == RT_NORMAL && dist[c] >= far) for (d = 0; d < 4; d++) if (step_ok(c, d) && !w_type[c+dcell[d]]) { best = c; bp = d; far = dist[c]; }
  if (best == NONE) goto retry;
  w_type[best+dcell[bp]] = RT_BOSS; link(best, bp);
  i = NONE; far = 0; for (c = 0; c < 25; c++) if (w_type[c] == RT_NORMAL && c != best && dist[c] >= far) { far = dist[c]; i = c; }
  if (i == NONE) goto retry; w_type[i] = RT_KEY;
  n = 0; for (c = 0; c < 25; c++) if (w_type[c] == RT_NORMAL) n++;
  for (i = 0; i < 5; i++) {     /* hand out the special rooms: survivors (x2/3 in two rooms), supplies, a nest */
    for (tries = 0; tries < 60; tries++) { c = rndn(25); if (w_type[c] == RT_NORMAL) { w_type[c] = i < 2 ? RT_SURV : i == 2 ? RT_NEST : i == 3 ? RT_SUPPLY : RT_NORMAL; break; } }
  }
  i = 0; for (c = 0; c < 25; c++) { w_seed[c] = (((u16)rnd() << 8) | rnd()) | 1; if (w_type[c] == RT_SURV) { if (i) w_seed[c] &= ~8; else w_seed[c] |= 8; i = 1; } }   /* bit 3: this room holds the odd survivor */
  saved_total += n_surv[area];
}
void area_load(void) BANKED {
  u8 a = area, b = a < 4 ? BANK_GFXAREA0 : BANK_GFXAREA1;
  if (gmode != MODE_INFINITE) lvl = area;
  screen_off();
  set_bank_tiles(b, a_gfx[a], 1, 0x9000, (u16)a_nt[a] << 4);
  copy_far(b, a_mtt[a], mt_t, N_MT*4); copy_far(b, a_mta[a], mt_a, N_MT*4); pal_far(b, a_pal[a], 0, 8, 0);
  set_bank_tiles(BANK_GFXCOMMON, gfx_font, 0, 0x9000, sizeof(gfx_font));
  set_bank_tiles(BANK_GFXCOMMON, gfx_brandt, 0, 0x8000, sizeof(gfx_brandt)); set_bank_tiles(BANK_GFXCOMMON, gfx_quill, 0, 0x8000+PL_TILES*16, sizeof(gfx_quill));
  set_bank_tiles(BANK_GFXCOMMON, gfx_fx, 0, 0x8000+FX_BASE*16, sizeof(gfx_fx));
  pal_far(BANK_GFXCOMMON, obj_pals+(OP_BRANDT << 2), OPAL_P1, 1, 1); pal_far(BANK_GFXCOMMON, obj_pals+(OP_QUILL << 2), OPAL_P2, 1, 1);
  pal_far(BANK_GFXCOMMON, obj_pals+(OP_FIRE << 2), OPAL_FIRE, 1, 1); pal_far(BANK_GFXCOMMON, obj_pals+(OP_ACID << 2), OPAL_ACID, 1, 1); pal_far(BANK_GFXCOMMON, obj_pals+(OP_STEEL << 2), OPAL_STEEL, 1, 1);
  enemy_load(0); hud_init();
}

/* ---------------------------------------------------------------- room building */
/* one quadrant (4 wide x 3 high), mirrored to all four. C crate B barrel P pillar L/R wide block H hazard F grate D decor */
static const char pats[18][13] = {
  "............", "C.........P.", "P..........C", ".LR.....B...", "LR........C.", "....P.B.....", "C..CB..B....", "..P..C......", "HH..HH......", ".LR..P......", "CB..........", "P...P...P...",
  "..HH....C..C", "LR....LR....", ".C.C.B.C....", "P..P....P..P", "FF..FF...C..", "...PLR......" };
static void put(u8 x, u8 y, char k, u8 flip) {
  u8 m, c = (y << 4) | x;
  switch (k) { case 'C': m = MT_CRATE; break; case 'B': m = MT_BARREL; break; case 'P': m = MT_PILLAR; break; case 'L': m = flip ? MT_BLOCK_R : MT_BLOCK_L; break; case 'R': m = flip ? MT_BLOCK_L : MT_BLOCK_R; break; case 'H': m = MT_HAZARD; break; case 'F': m = MT_FLOOR_C; break; default: return; }
  room[c] = m;
}
static u8 flag_of(u8 m) {
  if (m <= MT_BLOOD_B || m == MT_PAD || m == MT_RUBBLE || m == MT_SCORCH) return 0;
  if (m == MT_HAZARD) return RF_HAZ; if (m == MT_CRATE) return RF_SOLID | RF_SHOT | RF_CRATE; if (m == MT_BARREL) return RF_SOLID | RF_SHOT | RF_BARREL;
  if (m >= MT_ON_L0 && m <= MT_ON_R1) return 0; if (m == MT_OS_L || m == MT_OS_R || m == MT_OW_0 || m == MT_OW_1 || m == MT_OE_0 || m == MT_OE_1) return 0;
  return RF_SOLID | RF_SHOT;
}
static void build(void) {
  u8 x, y, r, p, q, k, f; char ch; u16 old = rs;
  rs = w_seed[cur];
  for (y = 0; y < 14; y++) for (x = 0; x < 16; x++) {
    if (y == 0) k = x == 0 ? MT_CAP_TL : x == 15 ? MT_CAP_TR : MT_CAP_T; else if (y == 13) k = x == 0 ? MT_CAP_BL : x == 15 ? MT_CAP_BR : MT_CAP_B;
    else if (x == 0) k = MT_CAP_L; else if (x == 15) k = MT_CAP_R; else if (y == 1) k = (rnd() & 3) ? MT_FACE_A : MT_FACE_B; else if (y == 2) k = MT_FLOOR_SH;
    else { r = rnd(); k = r < 190 ? MT_FLOOR_A : r < 236 ? MT_FLOOR_B : r < 246 ? MT_FLOOR_C : r < 251 ? MT_RUBBLE : MT_BLOOD_B; }
    room[(y << 4) | x] = k;
  }
  if (w_type[cur] != RT_BOSS) {
    p = rndn(18); q = (rnd() & 1) ? p : rndn(18); if (w_type[cur] == RT_START) p = q = rnd() & 1 ? 7 : 10; f = rnd() & 1;
    for (y = 0; y < 3; y++) for (x = 0; x < 4; x++) {
      ch = pats[p][(y << 2)+x]; put(3+x, 4+y, ch, 0); put(12-x, 4+y, ch, 1);
      ch = pats[q][(y << 2)+x]; put(3+x, 11-y, ch, 0); put(12-x, 11-y, ch, 1);
    }
    if (f) for (x = 6; x < 10; x++) room[(9 << 4) | x] = MT_FLOOR_D;
  } else for (x = 5; x < 11; x++) { room[(5 << 4) | x] = MT_FLOOR_D; room[(10 << 4) | x] = MT_FLOOR_D; }
  if (room_mod == MOD_GAS) for (x = 0; x < 7; x++) { y = ((3+rndn(9)) << 4) | (2+rndn(12)); r = y & 15; if (room[y] <= MT_BLOOD_B && !((y >> 4) > 5 && (y >> 4) < 10 && r > 5 && r < 10) && r > 2 && r < 13 && (y >> 4) > 3 && (y >> 4) < 11) room[y] = MT_BARREL; }
  rs = old;
  if (w_conn[cur] & 1) { room[7] = MT_DN_L0; room[8] = MT_DN_R0; room[23] = MT_DN_L1; room[24] = MT_DN_R1; }
  if (w_conn[cur] & 4) { room[215] = MT_DS_L; room[216] = MT_DS_R; }
  if (w_conn[cur] & 8) { room[112] = MT_DW_0; room[128] = MT_DW_1; }
  if (w_conn[cur] & 2) { room[127] = MT_DE_0; room[143] = MT_DE_1; }
  for (x = 0; x < 224; x++) { rflag[x] = flag_of(room[x]); rhp[x] = room[x] == MT_BARREL ? 4 : 6; }
}
static u8 boss_side(void) { u8 d; for (d = 0; d < 4; d++) if ((w_conn[cur] & (1 << d)) && w_type[cur+dcell[d]] == RT_BOSS) return d; return NONE; }
static void draw_room(void) {
  static u8 row[32]; u8 y, x, h, v, bd = boss_side(), m, a; u8 *s, *d;
  for (y = 0; y < 14; y++) for (h = 0; h < 2; h++) for (v = 0; v < 2; v++) {
    s = room+(y << 4); d = row;
    for (x = 0; x < 16; x++) {
      m = *s++; 
      if (!v) { u8 *t = mt_t+((u16)m << 2)+(h << 1); *d++ = *t++; *d++ = *t; }
      else { u8 *t = mt_a+((u16)m << 2)+(h << 1); a = 0; if (bd != NONE && m >= MT_DN_L0 && m <= MT_DE_1) { a = bd == 0 ? y < 2 : bd == 2 ? y == 13 : bd == 1 ? x == 15 : (x == 0 && y > 2 && y < 13); if (a) a = 3; } *d++ = *t++ ^ a; *d++ = *t ^ a; }     /* 5 ^ 3 = palette 6: the boss door glows orange */
    }
    VBK_REG = v; set_bkg_tiles(0, (y << 1)+h, 32, 1, row);
  }
  VBK_REG = 0;
}
static void cellset(u8 c, u8 m) { set_cell(c, m); rflag[c] = flag_of(m); }
static void open_doors(void) {
  u8 w = w_conn[cur], b = have_key ? NONE : boss_side();
  if ((w & 1) && b != 0) { cellset(7, MT_ON_L0); cellset(8, MT_ON_R0); cellset(23, MT_ON_L1); cellset(24, MT_ON_R1); }
  if ((w & 4) && b != 2) { cellset(215, MT_OS_L); cellset(216, MT_OS_R); }
  if ((w & 8) && b != 3) { cellset(112, MT_OW_0); cellset(128, MT_OW_1); }
  if ((w & 2) && b != 1) { cellset(127, MT_OE_0); cellset(143, MT_OE_1); }
  doors_open = 1; sfx(SFX_DOOR);
}
static u8 free_spot(u8 *ox, u8 *oy, u8 mind) {
  u8 t, x, y, k, ok;
  for (t = 0; t < 24; t++) {
    x = 1+rndn(14); y = 3+rndn(9); if (rflag[(y << 4) | x]) continue;
    x = (x << 4)+8; y = (y << 4)+8; ok = 1;
    for (k = 0; k < 2; k++) if (p_on[k] && dist_to(x, y, p_px[k], p_py[k]) < mind) ok = 0;
    if (ok) { *ox = x; *oy = y; return 1; }
  }
  return 0;
}
static u8 covers(u8 x, u8 y) {      /* does this spot look onto the middle of the room? */
  i16 dx = (128-(i16)x) >> 3, dy = (120-(i16)y) >> 3; u8 i;
  for (i = 0; i < 7; i++) { x += dx; y += dy; if (rflag[CELL(x, y)] & RF_SHOT) return 0; }
  return 1;
}
static u8 pick_type(void) {
  u8 t, tries = 20;
  if (room_mod == MOD_SWARM) return area_types[area][0] == E_GRUB || area_types[area][1] == E_GRUB ? E_GRUB : area_types[area][0] == E_SKITTER ? E_SKITTER : area_types[area][rndn(3)] == E_POD ? area_types[area][1] : area_types[area][1];
  while (tries--) {
    t = area_types[area][rndn(6)];
    if (t == E_POD) continue;
    if (t == E_BRUTE) { if (brutes >= 1+(lvl > 4) || (rnd() & 3)) continue; brutes++; }
    if (t == E_TURRET && (rnd() & 1)) continue;
    if (t == E_BLOATER && (rnd() & 1)) continue;
    return t;
  }
  return area_types[area][1];
}
static u8 roll_mod(void) {         /* a twist for about half of the ordinary rooms */
  u8 r = (w_seed[cur] >> 6) & 7;
  if ((room_kind != RT_NORMAL && room_kind != RT_KEY && room_kind != RT_SURV) || (w_flag[cur] & WF_CLEAR)) return MOD_NONE;
  if (gmode == MODE_CAMPAIGN && !area && kills < 12) return MOD_NONE;                    /* the first fight is a plain one */
  if (r > 4) return MOD_NONE; if (r == 4) r = area & 1 ? 0 : 3;
  if (r == 3 && area == 1) r = 0;
  return r+1;
}
static void start_wave(void) {
  left = 4+(lvl >> 1)+rndn(4)+(room_wave << 1)+(diff ? 2 : 0)+(coop ? 3 : 0); if (area == 0 && lvl == 0 && !diff) left--;
  live_max = 5+(lvl >> 1)+diff+coop; if (live_max > 10) live_max = 10; sp_t = 20; brutes = 0;
  if (room_mod == MOD_SWARM) { left = 13+lvl+(diff << 2)+(coop << 2); live_max = 10; }
}
void room_enter(u8 from) BANKED {
  u8 i, x = 128, y = 128, p, k; 
  fade_out(); playing = 0; accent_on = 0;
  if (gmode == MODE_INFINITE && from != NONE) {
    stage++; lvl = stage < 15 ? stage : stage > 38 ? 20 : 14+((stage-14) >> 2); if (stage % 5 == 0) { shop_screen(); music(MUS_A+(stage/5) % 5); } area = rndn(7); area_load(); w_seed[22] = (((u16)rnd() << 8) | rnd()) | 1; w_flag[22] = 0; w_type[22] = stage % 5 == 4 ? RT_BOSS : (stage % 5 == 2) ? RT_NEST : RT_NORMAL; w_conn[22] = 1; from = 0;
    if (area == 0 && w_type[22] == RT_BOSS) w_type[22] = RT_NORMAL;
  } else if (from != NONE) cur += dcell[from];
  if (from == 0) { y = 194; } else if (from == 2) y = 44; else if (from == 1) { x = 26; } else if (from == 3) x = 230;
  room_kind = w_type[cur]; w_flag[cur] |= WF_SEEN;
  for (p = 0; p < 2; p++) if (p_on[p]) {
    i = x; k = y; if (coop) { if (from == 0 || from == 2 || from == NONE) i += p ? 10 : -10; else k += p ? 10 : -10; }
    p_x[p] = (u16)i << 8; p_y[p] = (u16)k << 8; p_px[p] = i; p_py[p] = k; if (p_inv[p] < 50) p_inv[p] = 50; p_tgt[p] = NONE; p_knt[p] = 0; if (p_st[p] == PS_ROLL) p_st[p] = PS_WALK;
    if (from != NONE) p_face[p] = from == 0 ? 4 : from == 1 ? 2 : from == 2 ? 0 : 6;
  }
  enemies_clear(); boss_on = 0; bp_n = 0; pad_on = 0; boss_wait = 0; sv_st[0] = sv_st[1] = 0; shake = 0;
  slow = 0; snd_slow = 0; hitstop = 0; pal_set(PM_NORMAL); room_mod = roll_mod(); mod_t = 0;
  build();
  if (room_kind == RT_BOSS && area) enemy_load(1); 
  draw_room();
  room_wave = 0; left = 0; ammo_t = 120; doors_open = 0;
  if ((w_flag[cur] & WF_CLEAR) || room_kind == RT_START || room_kind == RT_SUPPLY) {
    room_clear = 1; room_waves = 0; w_flag[cur] |= WF_CLEAR;
    if (room_kind == RT_SUPPLY && !(w_flag[cur] & WF_LOOT)) { w_flag[cur] |= WF_LOOT; pick_add(PK_WPN, 96, 128, rndn(10)+1); pick_add(PK_MED, 128, 112, 0); pick_add(PK_AMMO, 160, 128, 0); pick_add(PK_GREN, 128, 146, 0); say("SUPPLY ROOM"); }
    if (room_kind == RT_KEY && !have_key && gmode == MODE_CAMPAIGN) pick_add(PK_KEY, 128, 128, 0);
  } else {
    room_clear = 0; room_waves = room_kind == RT_BOSS ? (area ? 0 : 4) : (lvl > 3 ? 3 : 2); if (room_mod == MOD_SWARM) room_waves = 1; start_wave();
    if (room_kind == RT_SURV) { k = (n_surv[area]+((w_seed[cur] >> 3) & 1)) >> 1; if (k < 1) k = 1; if (k > 2) k = 2; for (i = 0; i < k; i++) if (free_spot(&x, &y, 30)) { sv_st[i] = 1; sv_x[i] = x; sv_y[i] = y; sv_d[i] = rnd() & 7; sv_t[i] = 30; } say("SURVIVORS HERE!"); sfx(SFX_ALARM); }
    if (room_kind == RT_NEST) { for (i = 0; i < 3+(lvl > 3); i++) if (free_spot(&x, &y, 40)) enemy_spawn(E_POD, x, y, 30); say("DESTROY THE NEST"); }
    if (room_kind == RT_BOSS) { boss_wait = 100; left = 0; say(area ? "WARNING! WARNING!" : "HOLD THE AIRLOCK!"); music(MUS_NONE); sfx(SFX_ALARM); if (!area) { boss_wait = 0; start_wave(); music(MUS_BOSS); } }
    if (gmode == MODE_INFINITE && (stage == 15 || stage == 30)) { say(stage == 15 ? "THEY HIT HARDER NOW!" : "THE HIVE IS FURIOUS!"); sfx(SFX_ROAR); }
    if (room_kind == RT_KEY) say("KEYCARD SIGNAL");
    if (room_mod == MOD_DARK) { mod_t = 70; say("POWER FAILURE"); }
    if (room_mod == MOD_SWARM) { say("MOVEMENT. LOTS OF IT"); sfx(SFX_ALARM); }
    if (room_mod == MOD_GAS) say("VOLATILE STORAGE");
    if (room_mod == MOD_ALPHA) { say("ALPHA SIGNATURE"); sfx(SFX_ROAR); if (free_spot(&x, &y, 70)) { do k = pick_type(); while (k == E_TURRET || k == E_BLOATER || k == E_BRUTE); i = enemy_spawn(k, x, y, 70); if (i != NONE) { e_low[i] = 0; e_hp[i] = e_hp[i] > 50 ? 200 : e_hp[i] << 2; alpha = i; } } }
  }
  x = p_px[me]; y = p_py[me]; camx = x < 80 ? 0 : x > 176 ? 96 : x-80; camy = y < 64 ? 0 : y > 160 ? 96 : y-64;
  frame_begin(); draw_all(); hud_dirty |= 128; hud_update();
  WX_REG = 7; win_y = HUD_Y; WY_REG = HUD_Y; SHOW_WIN; frame_end();
  playing = 1; vsync_n(2); fade_in(); pal_prepare(); accent_on = 1;
  if (room_clear) open_doors();
}
static void barrel_up(u8 c, u8 own) {      /* barrel goes up */
  u8 x = ((c & 15) << 4)+8, y = (c & 0xF0)+8;
  cellset(c, MT_SCORCH); boom(x, y, 30, 28, own | 2);
}
void cell_hit(u8 c, u8 dmg, u8 own) BANKED {
  u8 f, x, y, r; if (c >= 224) return; f = rflag[c];
  if (!(f & (RF_CRATE | RF_BARREL))) return;
  if (rhp[c] > dmg) { rhp[c] -= dmg; return; }
  if (f & RF_BARREL) { rflag[c] = 0; barrel_up(c, own & 1); return; }
  cellset(c, MT_RUBBLE); x = ((c & 15) << 4)+8; y = (c & 0xF0)+8; fx_add(FX_SPARK, x, y, 0); sfx(SFX_HIT); r = rnd();
  if (r < 90) pick_add(PK_TAG, x, y, 1); else if (r < 104) pick_add(PK_AMMO, x, y, 0); else if (r < 112) pick_add(PK_GREN, x, y, 0); else if (r < 118) { if (gmode != MODE_INFINITE || stage < 15 || (r & 1)) pick_add(PK_MED, x, y, 0); } else if (r < 126) pick_add(PK_WPN, x, y, rndn(10)+1);
}

/* ---------------------------------------------------------------- pickups */
static const u16 w_ammo[11] = { 0, 26, 160, 45, 22, 16, 170, 70, 60, 32, 45 };
static const char *const w_say[11] = { "", "SHOTGUN", "FLAMETHROWER", "LASER RIFLE", "PLASMA CANNON", "ROCKET LAUNCHER", "CHAINGUN", "TRI-GUN", "SMART GUN", "RIPPER DISC", "ARC CASTER" };
void pick_update(void) BANKED {
  u8 i, p, d, t, x, y;
  for (i = 0; i < MAXP; i++) {
    t = k_type[i]; if (!t) continue;
    if (k_t[i] != 0xFFFF && !--k_t[i]) { k_type[i] = 0; continue; }
    x = k_x[i]; y = k_y[i];
    for (p = 0; p < 2; p++) if (p_on[p] && p_st[p] != PS_DOWN) {
      d = dist_to(x, y, p_px[p], p_py[p]);
      if (t == PK_TAG && d < 48 && (frame & 1)) { if (x < p_px[p]) k_x[i] = x+2; else if (x > p_px[p]) k_x[i] = x-2; if (y < p_py[p]) k_y[i] = y+2; else if (y > p_py[p]) k_y[i] = y-2; }
      if (d > 15) continue;
      hud_dirty |= 128;
      switch (t) {
        case PK_TAG: p_tags[p] += k_v[i]; if (p_tags[p] > 999) p_tags[p] = 999; add_score(p, 25); sfx(SFX_TAG); break;
        case PK_AMMO: p_ammo[p] += p_ammomax[p]*2/3; if (p_ammo[p] > p_ammomax[p]) p_ammo[p] = p_ammomax[p]; sfx(SFX_PICK); break;
        case PK_MED: if (p_hp[p] == p_hpmax[p]) { add_score(p, 200); } p_hp[p] += 4; if (p_hp[p] > p_hpmax[p]) p_hp[p] = p_hpmax[p]; sfx(SFX_SAVE); break;
        case PK_GREN: if (p_gren[p] < p_grenmax[p]) p_gren[p]++; else add_score(p, 100); sfx(SFX_PICK); break;
        case PK_KEY: have_key = 1; say("GOT THE KEYCARD!"); sfx(SFX_SAVE); if (doors_open) open_doors(); break;
        case PK_WPN: p_wpn[p] = k_v[i]; p_wammo[p] = w_ammo[k_v[i]]+((w_ammo[k_v[i]]*p_up[p][UP_AMMO]) >> 3); if (p == me) say(w_say[k_v[i]]); sfx(SFX_WPN); break;
      }
      k_type[i] = 0; break;
    }
  }
}
static void survivors(void) {
  u8 i, k, x, y, nx, ny;
  for (i = 0; i < 2; i++) if (sv_st[i] == 1) {
    x = sv_x[i]; y = sv_y[i];
    if (frame & 1) { nx = x+(sn32[sv_d[i] << 2] > 20 ? 1 : sn32[sv_d[i] << 2] < -20 ? -1 : 0); ny = y+(sn32[((sv_d[i] << 2)+8) & 31] > 20 ? 1 : sn32[((sv_d[i] << 2)+8) & 31] < -20 ? -1 : 0); if (!--sv_t[i] || SOLID(nx-5, ny-2) || SOLID(nx+5, ny+7) || SOLID(nx+5, ny-2) || SOLID(nx-5, ny+7)) { sv_d[i] = rnd() & 7; sv_t[i] = 20+(rnd() & 63); } else { sv_x[i] = nx; sv_y[i] = ny; } }
    for (k = 0; k < 2; k++) if (p_on[k] && p_st[k] != PS_DOWN && dist_to(x, y, p_px[k], p_py[k]) < 17) { sv_st[i] = 2; saved++; add_score(k, 1000); fx_add(FX_SPARK, x, y, 0); say("SURVIVOR RESCUED!"); sfx(SFX_SAVE); if (p_hp[k] < p_hpmax[k]) p_hp[k]++; break; }
    if (sv_st[i] == 1 && !(frame & 3)) for (k = 0; k < n_act; k++) if (dist_to(x, y, e_px[act[k]], e_py[act[k]]) < 11 && e_type[act[k]] != E_POD) { if (++sv_t[i] , (rnd() & 7) == 0) { sv_st[i] = 3; fx_add(FX_GORE, x, y, OPAL_FIRE); set_cell(CELL(x, y+4), MT_BLOOD_A); say("SURVIVOR LOST"); sfx(SFX_KILL); } break; }
  }
}
static const char *const hints[5] = { "HOLD B: GUN TRACKS", "HOLD A+PAD: YOU AIM", "YOUR AIM HITS HARDER", "TAP A: ROLL", "STAND + A: GRENADE" };
void room_update(void) BANKED {
  u8 x, y, p, i;
  if (msg_t && !--msg_t) hud_dirty |= 128;
  if (room_mod == MOD_DARK && !room_clear) {        /* the lights stutter, then it is only you and your muzzle flash */
    if (mod_t) { mod_t--; if (mod_t < 40) pal_set((mod_t & 12) && mod_t > 4 ? PM_NORMAL : PM_DARK); if (mod_t == 38) sfx(SFX_BOOM); }
    else if (!slow) pal_set(p_fired[0] > 2 || p_fired[1] > 2 || shake > 4 ? PM_FLASH : PM_DARK);
  }
  if (room_kind == RT_START && !area && gmode == MODE_CAMPAIGN && !msg_t && hint_n < 5 && !conts_used) say(hints[hint_n++]);
  if (!room_clear) {
    if (boss_wait) { if (!(boss_wait & 31)) sfx(SFX_ALARM); if (!--boss_wait) { boss_start(gmode == MODE_INFINITE ? (area ? area-1 : 0) : area-1); music(area == 6 ? MUS_FINAL : MUS_BOSS); } }
    else if (left) {
      if (sp_t) sp_t--;
      else if (n_en < live_max) { if (free_spot(&x, &y, 54)) { i = pick_type(); if (i == E_TURRET && !covers(x, y)) i = area_types[area][1]; if (enemy_spawn(i, x, y, 42) != NONE) left--; } sp_t = 14+(rnd() & 15); if (n_en < 2) sp_t = 4; }
    } else if (!n_en && !boss_on) {
      if (room_wave+1 < room_waves) { room_wave++; start_wave(); if (area == 0 && room_kind == RT_BOSS && room_wave == 3) { enemy_spawn(E_BRUTE, 88, 80, 60); enemy_spawn(E_BRUTE, 168, 80, 60); say("HEAVY CONTACTS!"); sfx(SFX_ALARM); } }
      else {
        room_clear = 1; w_flag[cur] |= WF_CLEAR; if (room_mod == MOD_DARK) { pal_set(PM_NORMAL); sfx(SFX_SAVE); } room_mod = 0; if (slow) slow = 1;
        for (p = 0; p < 2; p++) if (p_on[p]) { add_score(p, 250); if (p_wpn[p] == W_RIFLE && p_ammo[p] < 30) p_ammo[p] = 30; }
        if (room_kind == RT_BOSS && gmode != MODE_INFINITE) { pad_on = 1; for (i = 0; i < 2; i++) { cellset(0x67+i, MT_PAD); cellset(0x77+i, MT_PAD); } say("AREA SECURE - EXIT"); music(MUS_CLEAR); }
        else { say("ROOM CLEAR"); open_doors(); if (room_kind == RT_KEY && !have_key && gmode == MODE_CAMPAIGN) pick_add(PK_KEY, 128, 128, 0); else if (!(rnd() & 3) || room_kind == RT_NEST) pick_add(PK_WPN, 128, 128, rndn(10)+1); if (room_kind == RT_BOSS) music(MUS_A); }
      }
    }
  }
  if (sv_st[0] | sv_st[1]) survivors();
  /* ammunition is limited: a crate drops in when somebody runs low */
  if (ammo_t) ammo_t--;
  else {
    ammo_t = diff ? 420 : 300;
    for (p = 0; p < 2; p++) if (p_on[p] && p_ammo[p] < 26 && !room_clear) { for (i = 0; i < MAXP; i++) if (k_type[i] == PK_AMMO) break; if (i == MAXP && free_spot(&x, &y, 24)) { pick_add(PK_AMMO, x, y, 0); fx_add(FX_SPARK, x, y, 0); } break; }
  }
  if (pad_on) { for (p = 0; p < 2; p++) if (p_on[p] && p_st[p] != PS_DOWN && dist_to(128, 112, p_px[p], p_py[p]) < 18) area_done = 1; return; }
  if (!doors_open) return;
  for (p = 0; p < 2; p++) if (p_on[p] && p_st[p] != PS_DOWN) {
    x = p_px[p]; y = p_py[p];
    if (y < 26 && (w_conn[cur] & 1)) { room_enter(0); return; } if (y > 208 && (w_conn[cur] & 4)) { room_enter(2); return; }
    if (x < 14 && (w_conn[cur] & 8)) { room_enter(3); return; } if (x > 242 && (w_conn[cur] & 2)) { room_enter(1); return; }
    if (!have_key && !msg_t && gmode == MODE_CAMPAIGN && room_clear) { i = boss_side(); if ((i == 0 && y < 44 && x > 108 && x < 148) || (i == 2 && y > 194 && x > 108 && x < 148) || (i == 1 && x > 226 && y > 108 && y < 148) || (i == 3 && x < 30 && y > 108 && y < 148)) say("LOCKED: FIND KEYCARD"); }
  }
}

/* ---------------------------------------------------------------- tactical map (pause) */
static void wt(u8 x, u8 y, const char *s) { u8 b[20], n = 0; while (*s) b[n++] = *s++-32; set_win_tiles(x, y, n, 1, b); }
static void wn(u8 x, u8 y, u16 v) { u8 b[4]; b[0] = 16+v/100; b[1] = 16+(v/10)%10; b[2] = 16+v%10; set_win_tiles(x, y, 3, 1, b); }
void map_screen(void) BANKED {
  u8 c, x, y, t, i, w, n = 0;
  sfx(SFX_OK);
  for (y = 2; y < 18; y++) for (x = 0; x < 20; x++) { t = 0; set_win_tiles(x, y, 1, 1, &t); }
  wt(1, 3, "TACTICAL MAP"); 
  if (gmode == MODE_CAMPAIGN) for (c = 0; c < 25; c++) {
    if (!w_type[c]) continue; x = 1+(col5[c] << 1); y = 5+((c/5) << 1); w = 0;
    for (i = 0; i < 4; i++) if ((w_conn[c] & (1 << i)) && (w_flag[c+dcell[i]] & WF_SEEN)) w = 1;
    if (!(w_flag[c] & WF_SEEN) && !w && w_type[c] != RT_BOSS) continue;
    t = c == cur ? T_M_HERE : w_type[c] == RT_BOSS ? T_M_BOSS : (w_type[c] == RT_KEY && !have_key) ? T_M_KEY : (w_flag[c] & WF_CLEAR) ? T_M_ROOM : T_M_SEEN; set_win_tiles(x, y, 1, 1, &t);
    if (w_flag[c] & WF_SEEN) { if (w_conn[c] & 2) { t = T_M_CH; set_win_tiles(x+1, y, 1, 1, &t); } if (w_conn[c] & 4) { t = T_M_CV; set_win_tiles(x, y+1, 1, 1, &t); } if (w_conn[c] & 8) { t = T_M_CH; set_win_tiles(x-1, y, 1, 1, &t); } if (w_conn[c] & 1) { t = T_M_CV; set_win_tiles(x, y-1, 1, 1, &t); } }
  } else { wt(1, 6, "STAGE"); wn(1, 7, stage+1); }
  wt(12, 5, "SAVED"); wn(12, 6, saved); wt(12, 8, "KILLS"); wn(12, 9, kills > 999 ? 999 : kills); wt(12, 11, "KEYCARD"); wt(12, 12, have_key ? "YES" : "NO");
  wt(1, 15, "START  RESUME"); wt(1, 16, "SEL+B  QUIT");
  while (win_y) { win_y = win_y < 8 ? 0 : win_y-8; vsync_n(1); }
  for (;;) {
    vsync_n(1); input_sync(); if (link_lost) break;
    if ((joyp[0] | joyp[1]) & J_START) break;
    for (i = 0; i < 2; i++) if ((joy[i] & (J_SELECT | J_B)) == (J_SELECT | J_B)) { area_done = 9; n = 1; }
    if (n) break;
  }
  while (win_y != HUD_Y) { win_y = win_y > HUD_Y-8 ? HUD_Y : win_y+8; vsync_n(1); }
}
