/* Aliens, infected and machines: spawning, AI, hostile shots. */
#pragma bank 2
#include "game.h"

/*                          grub skit spit warr wasp bloa troo stal turr brut pod */
static const u8 e_hp0[]   = {  6,  8, 14, 20,  8, 16, 16, 18, 26, 84, 34 };
static const u8 e_spd0[]  = { 10, 30, 11, 14, 20,  8, 12, 15,  0,  9,  0 };
/* tough aliens drop to their knees at 1/n of their health (0 = they just die) */
static const u8 e_crp[]   = {  0,  0,  3,  3,  0,  0,  3,  3,  0,  4,  0 };
static const u8 e_pts[]   = {  1,  2,  3,  5,  3,  4,  4,  5,  6, 20,  8 };
static const u8 e_gore[]  = { OPAL_E0, OPAL_ACID, OPAL_ACID, OPAL_ACID, OPAL_FIRE, OPAL_ACID, OPAL_FIRE, OPAL_ACID, OPAL_FIRE, OPAL_FIRE, OPAL_ACID };
#define P_(x) OP_##x
/* three palettes per area, and which one each type uses */
static const u8 area_pal[7][3] = { { P_(FLESH), P_(VIOLET), P_(GREEN) }, { P_(FLESH), P_(SICK), P_(ROBOT) }, { P_(SICK), P_(BLUE), P_(RED) }, { P_(VIOLET), P_(DUSK), P_(LIME) }, { P_(ROBOT), P_(BLUE), P_(RED) }, { P_(FLESH), P_(BLUE), P_(GREEN) }, { P_(BLUE), P_(RED), P_(LIME) } };
/*                                      grub sk sp wa ws bl tr st tu br po */
static const u8 pal_map[7][11] = { { 0, 1, 2, 1, 2, 2, 0, 1, 2, 0, 0 }, { 0, 1, 1, 1, 2, 1, 1, 1, 2, 2, 0 }, { 2, 1, 0, 1, 2, 0, 0, 1, 1, 2, 2 }, { 0, 0, 2, 1, 2, 2, 1, 1, 0, 1, 0 }, { 2, 1, 0, 1, 2, 0, 1, 1, 0, 2, 2 }, { 0, 1, 2, 1, 0, 2, 1, 1, 2, 0, 0 }, { 1, 0, 2, 0, 2, 2, 1, 1, 0, 1, 1 } };
static const u8 * const e_gfx[] = { gfx_e_grub, gfx_e_skitter, gfx_e_spitter, gfx_e_warrior, gfx_e_wasp, gfx_e_bloater, gfx_e_trooper, gfx_e_stalker, gfx_e_turret, gfx_e_brute, gfx_e_pod };
static const u8 e_tiles[] = { 40, 40, 40, 40, 40, 40, 40, 40, 40, 72, 12 };

void enemy_load(u8 bossroom) BANKED {
  u8 i, t, b = 0;
  for (i = 0; i < 3; i++) pal_far(BANK_GFXCOMMON, obj_pals+((u16)area_pal[area][i] << 2), OPAL_E0+i, 1, 1);
  for (i = 0; i < N_ETYPES; i++) e_pal[i] = OPAL_E0+pal_map[area][i];
  if (bossroom) {     /* grubs and pods stay available as minions; the boss takes the rest */
    set_bank_tiles(BANK_GFXENEMY, gfx_e_grub, 1, 0x8000, 640); e_base[E_GRUB] = 0; set_bank_tiles(BANK_GFXENEMY, gfx_e_pod, 1, 0x8280, 192); e_base[E_POD] = 40; return;
  }
  for (i = 0; i < 6; i++) { t = area_types[area][i]; e_base[t] = b; set_bank_tiles(BANK_GFXENEMY, e_gfx[t], 1, 0x8000+((u16)b << 4), (u16)e_tiles[t] << 4); b += e_tiles[t]; }
}
void enemies_clear(void) BANKED { memset(e_st, 0, 16); memset(shots, 0, sizeof(shots)); memset(b_type, 0, 16); memset(k_type, 0, MAXP); memset(f_type, 0, MAXF); n_en = 0; n_act = 0; alpha = NONE; }

u8 enemy_spawn(u8 ty, u8 x, u8 y, u8 delay) BANKED {
  u8 i; u16 h;
  for (i = 0; i < MAXE; i++) if (!e_st[i]) break;
  if (i == MAXE) return NONE;
  e_st[i] = ES_SPAWN; e_type[i] = ty; e_t[i] = delay; e_px[i] = x; e_py[i] = y; e_x[i] = (u16)x << 8; e_y[i] = (u16)y << 8; e_vx[i] = e_vy[i] = 0; e_dir[i] = 0; e_ai[i] = 0; e_cd[i] = 40+(rnd() & 63);
  e_flash[i] = e_inv[i] = e_anim[i] = e_hid[i] = e_blk[i] = 0; e_ang[i] = rnd() & 31; e_tp[i] = nearest_player(x, y);
  h = e_hp0[ty]; h += (h*lvl) >> 3; if (diff) h += h >> 2; if (coop) h += h >> 1; e_hp[i] = h > 250 ? 250 : (u8)h;
  e_stun[i] = e_crip[i] = e_go[i] = 0; e_low[i] = e_crp[ty] ? e_hp[i]/e_crp[ty] : 0; if (i == alpha) alpha = NONE;
  n_en++; return i;
}
static void drop(u8 i) {
  u8 r = rnd(), x = e_px[i], y = e_py[i], t = e_type[i];
  if (t == E_BRUTE) { pick_add(PK_TAG, x-8, y, 1); pick_add(PK_TAG, x+8, y, 1); pick_add(PK_TAG, x, y+8, 1); r = rnd(); if (r < 110) pick_add(PK_WPN, x, y, rndn(10)+1); return; }
  if (i == alpha) { alpha = NONE; pick_add(PK_WPN, x, y, rndn(10)+1); pick_add(PK_TAG, x-9, y, 3); pick_add(PK_TAG, x+9, y, 3); say("ALPHA DOWN"); return; }
  if (r < 120) pick_add(PK_TAG, x, y, 1+(mult > 3)+(mult > 6));
  else if (r < (diff ? 147 : 153)) { if (gmode != MODE_INFINITE || stage < 15 || (r & 1)) pick_add(PK_MED, x, y, 0); }
  else if (r < 162) pick_add(PK_GREN, x, y, 0);
  else if (r < (diff ? 173 : 177)) pick_add(PK_WPN, x, y, rndn(10)+1);
}
static void burst(u8 x, u8 y, u8 n, u8 spd, u8 pal) { u8 a, st = 32/n; for (a = 0; a < 32; a += st) shot_add(x, y, a, spd, pal); }

static const char *const ch_say[9] = { "", "", "", "KILL CHAIN X3", "", "RAMPAGE X5", "", "", "HIVEBREAKER X8" };
void enemy_hit(u8 i, u8 dmg, u8 own) BANKED {
  u8 t = e_type[i], c, x, y, how = own & 0x30, m;
  if (e_st[i] != ES_ACT) return;
  if (e_hid[i]) e_hid[i] = 0;
  if (t == E_BRUTE && e_stun[i] && dmg < 120) dmg <<= 1;          /* dazed against a wall: hit it now */
  if (e_hp[i] > dmg) {
    e_hp[i] -= dmg; e_flash[i] = 3; if (!(frame & 1)) sfx(SFX_HIT);
    if (e_low[i] && !e_crip[i] && e_hp[i] <= e_low[i]) { e_crip[i] = 1; e_stun[i] = 170; e_ai[i] = 0; e_blk[i] = 0; e_vx[i] = e_vy[i] = 0; e_go[i] = 0; fx_add(FX_SPARK, e_px[i], e_py[i]-6, 0); sfx(SFX_CRIP); tip(TIP_CRIP, "IT'S DOWN: KNIFE IT!"); }
    return;
  }
  e_st[i] = ES_FREE; n_en--; kills++; x = e_px[i]; y = e_py[i];
  /* the chain: one step per kill, two when the method changes, three for a finishing move */
  c = how == HOW_KNIFE && e_crip[i] ? 3 : how != last_how ? 2 : 1; last_how = how;
  chain += c; if (chain > 39) chain = 39; m = 1+chain/5; if (m > mult) { sfx(SFX_CHAIN); if (*ch_say[m] && !msg_t) say(ch_say[m]); } mult = m; chain_t = diff ? 130 : 170; hud_dirty |= 128;
  add_score(own & 1, (u16)e_pts[t]*10*m);
  if (t == E_TURRET || t == E_BRUTE) { fx_add(FX_EXP, x, y, 0); sfx(SFX_BOOM); shake = 6; } else if (t != E_BLOATER) { fx_add(FX_GORE, x, y, e_gore[t] == OPAL_E0 ? e_pal[t] : e_gore[t]); sfx(SFX_KILL); }
  /* gore stays on the floor */
  c = CELL(x, y+4); if (room[c] <= MT_FLOOR_C && t != E_TURRET) set_cell(c, (rnd() & 1) ? MT_BLOOD_A : MT_BLOOD_B); else if (t == E_TURRET && room[c] <= MT_FLOOR_C) set_cell(c, MT_SCORCH);
  drop(i);
  if (t == E_BLOATER) { boom(x, y, 30, 24, (own & 1) | 2); burst(x, y, diff ? 8 : 4, 16, OPAL_ACID); }      /* takes its friends with it */
}

/* ---------------------------------------------------------------- movement */
static u8 ei;
static u8 et, on, sepk = 1;
static void emove(void) {      /* walkers: slide along whatever they bump into. e_blk = axis bits hit */
  u16 n; u8 x, y, e, v, g; i16 vx = e_vx[ei], vy = e_vy[ei];
  if (!on) {                   /* the last full test looked two steps ahead, so this step is known to be clear */
    g = e_go[ei];
    if (g & 1) { n = e_x[ei]+vx; e_x[ei] = n; e_px[ei] = (u8)(n >> 8); }
    if (g & 2) { n = e_y[ei]+vy; e_y[ei] = n; e_py[ei] = (u8)(n >> 8); }
    return;
  }
  x = e_px[ei]; y = e_py[ei]; g = 0; e_blk[ei] = 0;
  if (vx) {
    n = e_x[ei]+vx; v = (u8)((n+vx) >> 8); e = vx > 0 ? v+6 : v-7;
    if (!SOLID(e, y-3) && !SOLID(e, y+6)) { g = 1; e_x[ei] = n; e_px[ei] = x = (u8)(n >> 8); }
    else { v = (u8)(n >> 8); e = vx > 0 ? v+6 : v-7; if (SOLID(e, y-3) || SOLID(e, y+6)) { e_blk[ei] = 1; if (vy > -64 && vy < 64) vy = (e_ang[ei] & 1) ? 160 : -160; } else { e_x[ei] = n; e_px[ei] = x = v; } }
  }
  if (vy) {
    n = e_y[ei]+vy; v = (u8)((n+vy) >> 8); e = vy > 0 ? v+7 : v-4;
    if (!SOLID(x-6, e) && !SOLID(x+5, e)) { if (vy == e_vy[ei]) g |= 2; e_y[ei] = n; e_py[ei] = (u8)(n >> 8); }
    else {
      v = (u8)(n >> 8); e = vy > 0 ? v+7 : v-4;
      if (SOLID(x-6, e) || SOLID(x+5, e)) { e_blk[ei] |= 2; if (!(e_blk[ei] & 1) && vx > -64 && vx < 64) { n = e_x[ei]+((e_ang[ei] & 1) ? 320 : -320); v = (u8)(n >> 8); if (!SOLID(v+6, y) && !SOLID(v-7, y)) { e_x[ei] = n; e_px[ei] = v; } else e_ang[ei] ^= 1; } }
      else { e_y[ei] = n; e_py[ei] = v; }
    }
  }
  if (e_blk[ei] == 3) e_ang[ei] ^= 1;
  e_go[ei] = g;
}
static void fmove(void) {      /* flyers ignore obstacles but stay inside the room */
  u16 n = e_x[ei]+e_vx[ei]; u8 v = (u8)(n >> 8); if (v > 22 && v < 234) { e_x[ei] = n; e_px[ei] = v; } else e_vx[ei] = -e_vx[ei];
  n = e_y[ei]+e_vy[ei]; v = (u8)(n >> 8); if (v > 36 && v < 202) { e_y[ei] = n; e_py[ei] = v; } else e_vy[ei] = -e_vy[ei];
}
static void go(u8 a, u8 spd) { e_vx[ei] = velx(a, spd); e_vy[ei] = vely(a, spd); e_go[ei] = 0; }
static void face(u8 a) { e_dir[ei] = ((a+2) >> 2) & 7; }

void enemies_update(void) BANKED {
  u8 t, tp, x, y, d, a, spd = 0, think, k, px, py, hard = diff, spd1 = hard*2+(lvl >> 1), v0 = p_on[0] && !p_inv[0], v1 = p_on[1] && !p_inv[1];
  n_act = 0; et++; if (++sepk > 11) sepk = 1;
  for (ei = 0; ei < MAXE; ei++) {
    if (!e_st[ei]) continue;
    if (e_st[ei] == ES_SPAWN) { if (!--e_t[ei]) { e_st[ei] = ES_ACT; e_t[ei] = 0; } continue; }
    if (e_flash[ei]) e_flash[ei]--; if (e_inv[ei]) e_inv[ei]--;
    if (e_stun[ei]) {          /* helpless: on its knees, shoved or dazed */
      act[n_act++] = ei;
      if (!--e_stun[ei]) { if (e_crip[ei] == 1) { e_crip[ei] = 2; e_hp[ei] += e_low[ei]; e_low[ei] = 0; e_cd[ei] = 10; sfx(SFX_ROAR); } else if (e_crip[ei] == 0) e_ai[ei] = 0; }
      continue;
    }
    if (e_cd[ei]) e_cd[ei]--;
    t = e_type[ei]; x = e_px[ei]; y = e_py[ei]; k = et+(ei << 1)+ei; think = !(k & 7); on = !(k & 1);
    if (think && coop) e_tp[ei] = nearest_player(x, y);
    tp = e_tp[ei]; px = p_px[tp]; py = p_py[tp];
    if (think) { spd = e_spd0[t]+spd1; if (hard && spd > 12) spd += spd >> 3; if (e_crip[ei] == 2 || ei == alpha) spd += spd >> 1; e_anim[ei] = (et >> 3) & 1; }
    switch (t) {
    case E_GRUB:
      if (think) { a = angle_to(x, y, px, py)+(rnd() & 7)-3; face(a); go(a & 31, spd); }
      emove(); break;
    case E_SKITTER:
      if (e_t[ei]) { e_t[ei]--; e_anim[ei] = (frame >> 2) & 1; emove(); if (e_blk[ei] == 3) e_t[ei] = 0; if (!e_t[ei]) e_cd[ei] = 10+(rnd() & (hard ? 7 : 15)); }
      else if (!e_cd[ei]) { a = (angle_to(x, y, px, py)+(rnd() & 7)-3) & 31; face(a); go(a, e_spd0[E_SKITTER]+spd1+(ei == alpha ? 10 : 0)); e_t[ei] = 14+(rnd() & 15); }
      break;
    case E_SPITTER:
      if (e_ai[ei]) { if (!--e_ai[ei]) { a = angle_to(x, y, px, py); shot_add(x, y-3, a, hard ? 26 : 19, OPAL_ACID); if (lvl > 3 || hard) { shot_add(x, y-3, a+3, hard ? 24 : 17, OPAL_ACID); shot_add(x, y-3, a-3, hard ? 24 : 17, OPAL_ACID); } sfx(SFX_ESHOT); e_cd[ei] = hard ? 70 : 100; } else if (e_ai[ei] & 4) e_flash[ei] = 1; break; }
      if (think) { a = angle_to(x, y, px, py); d = dist_to(x, y, px, py); face(a); if (d < 48) go((a+16) & 31, spd); else if (d > 84) go(a, spd); else go((a+(ei & 1 ? 8 : 24)) & 31, spd-4); if (!e_cd[ei] && d < 110) e_ai[ei] = 22; }
      emove(); break;
    case E_WARRIOR:
      if (e_ai[ei] == 1) { if (!--e_t[ei]) { e_ai[ei] = 2; e_t[ei] = 15; go(e_ang[ei], hard ? 54 : 46); } break; }
      if (e_ai[ei] == 2) { emove(); if (!--e_t[ei] || e_blk[ei]) { e_ai[ei] = 0; e_cd[ei] = 50+(rnd() & 31); e_vx[ei] = e_vy[ei] = 0; } break; }
      if (think && (e_cd[ei] < 30 || hard)) {      /* armoured in front, slow to turn: get around it */
        a = angle_to(x, y, px, py); d = ((((a+2) >> 2) & 7)-e_dir[ei]) & 7;
        if (d && (hard || !(et & 8))) e_dir[ei] = (e_dir[ei]+(d < 5 ? 1 : 7)) & 7;
        go(e_dir[ei] << 2, spd);
        if (!e_cd[ei] && (d < 2 || d == 7) && dist_to(x, y, px, py) < 60) { e_ai[ei] = 1; e_t[ei] = 16; e_ang[ei] = a; e_flash[ei] = 3; } }
      emove(); break;
    case E_WASP:
      e_anim[ei] = (et >> 1) & 1;
      if (think) { a = angle_to(x, y, px, py); face(a); e_vx[ei] += velx(a, 7); e_vy[ei] += vely(a, 7); a = (a+(e_ang[ei] & 1 ? 8 : 24)) & 31; e_vx[ei] += velx(a, 4); e_vy[ei] += vely(a, 4); if (!(rnd() & 15)) e_ang[ei] ^= 1;
        if (e_vx[ei] > 420) e_vx[ei] = 420; if (e_vx[ei] < -420) e_vx[ei] = -420; if (e_vy[ei] > 420) e_vy[ei] = 420; if (e_vy[ei] < -420) e_vy[ei] = -420; }
      fmove(); break;
    case E_BLOATER:
      if (e_ai[ei]) { e_flash[ei] = (e_ai[ei] & 4) ? 1 : 0; if (!--e_ai[ei]) { e_hp[ei] = 1; e_flash[ei] = 0; k = e_st[ei]; boom(x, y, 24, 20, 2); if (e_st[ei]) enemy_hit(ei, 255, 0); continue; } break; }
      if (think) { a = angle_to(x, y, px, py); face(a); go(a, spd); if (dist_to(x, y, px, py) < 26) e_ai[ei] = 28; }
      emove(); break;
    case E_TROOPER:
      if (e_ai[ei]) { if (!(--e_ai[ei] & 7)) { a = angle_to(x, y, px, py)+(rnd() & 3)-1; face(a & 31); shot_add(x, y-2, a, hard ? 32 : 24, OPAL_FIRE); sfx(SFX_ESHOT); } if (!e_ai[ei]) e_cd[ei] = hard ? 60 : 90; break; }
      if (think) { a = angle_to(x, y, px, py); face(a); d = dist_to(x, y, px, py); if (!e_t[ei] || e_blk[ei]) { e_t[ei] = 4+(rnd() & 7); e_ang[ei] = (a+(d > 90 ? 0 : d < 44 ? 16 : (rnd() & 1) ? 7 : 25)) & 31; go(e_ang[ei], spd); } e_t[ei]--; if (!e_cd[ei] && d < 105) e_ai[ei] = 25; }
      emove(); break;
    case E_STALKER:
      if (e_ai[ei] == 1) { e_blk[ei] = 0; fmove(); d = --e_t[ei]; e_blk[ei] = d > 10 ? 20-d : d; if (!d) { e_ai[ei] = 0; e_cd[ei] = 60+(rnd() & 31); e_blk[ei] = 0; if (SOLID(e_px[ei], e_py[ei])) e_ai[ei] = 3; } break; }
      if (e_ai[ei] == 3) { go(angle_to(x, y, 128, 128), 24); fmove(); if (!SOLID(e_px[ei]-6, e_py[ei]-3) && !SOLID(e_px[ei]+5, e_py[ei]+6)) e_ai[ei] = 0; break; }
      if (e_ai[ei] == 2) { if (!--e_t[ei]) { a = angle_to(x, y, px, py); face(a); go(a, hard ? 54 : 46); e_ai[ei] = 1; e_t[ei] = 20; } break; }
      if (think) { a = angle_to(x, y, px, py); face(a); d = dist_to(x, y, px, py); e_hid[ei] = e_cd[ei] > 40 || d < 40 ? 1 : 2; go((a+(e_ang[ei] & 1 ? 4 : 28)) & 31, spd); if (!e_cd[ei] && d < 64) { e_ai[ei] = 2; e_t[ei] = 14; e_hid[ei] = 0; e_flash[ei] = 4; } }
      emove(); e_blk[ei] = 0; break;
    case E_TURRET:
      if (think) { a = angle_to(x, y, px, py); face(a); }
      e_anim[ei] = 0;
      if (e_ai[ei]) { d = --e_ai[ei]; if (!(d & 7)) { e_anim[ei] = 1; a = angle_to(x, y, px, py); shot_add(x, y-3, a, hard ? 34 : 26, OPAL_FIRE); sfx(SFX_ESHOT); } if (!d) e_cd[ei] = hard ? 70 : 105; }
      else if (!e_cd[ei] && think && dist_to(x, y, px, py) < 112) e_ai[ei] = 25;
      break;
    case E_BRUTE:
      if (e_ai[ei] == 1) { if (e_t[ei] & 2) e_flash[ei] = 1; if (!--e_t[ei]) { e_ai[ei] = 2; e_t[ei] = 60; go(e_ang[ei], hard ? 50 : 42); } break; }
      if (e_ai[ei] == 2) { e_anim[ei] = (frame >> 2) & 1; emove(); if (e_blk[ei] || !--e_t[ei]) { if (e_blk[ei]) { shake = 12; sfx(SFX_BOOM); if (hard || lvl > 3) burst(x, y, 8, 18, OPAL_FIRE); e_ai[ei] = 3; e_t[ei] = 1; e_stun[ei] = 90; tip(TIP_BRUTE, "IT'S DAZED! HIT IT!"); } else { e_ai[ei] = 3; e_t[ei] = 30; } } break; }
      if (e_ai[ei] == 3) { if (!--e_t[ei]) { e_ai[ei] = 0; e_cd[ei] = 50; } break; }
      if (think) { a = angle_to(x, y, px, py); face(a); go(a, spd); if (!e_cd[ei] && dist_to(x, y, px, py) < 110) { e_ai[ei] = 1; e_t[ei] = 26; e_ang[ei] = a; sfx(SFX_ROAR); } }
      emove(); break;
    case E_POD:
      e_anim[ei] = 0;
      if (e_ai[ei]) { d = --e_ai[ei]; e_anim[ei] = d > 20 || d < 8 ? 1 : 2; if (d == 14 && n_en < 9) enemy_spawn(E_GRUB, x, y+10, 6); if (!d) e_cd[ei] = hard ? 110 : 160; }
      else if (!e_cd[ei] || dist_to(x, y, px, py) < 30) e_ai[ei] = 28;
      break;
    }
    if (!on) {
      /* push apart so packs surround instead of stacking */
      k = ei+sepk; if (k >= MAXE) k -= MAXE;
      x = e_px[ei]; y = e_py[ei];
      if (e_st[k] == ES_ACT && t != E_POD && t != E_TURRET) {
        a = x-e_px[k]+9; d = y-e_py[k]+9;
        if (a < 19 && d < 19) { a = a >= 9 ? x+2 : x-2; d = d >= 9 ? y+2 : y-2; if (!SOLID(a+6, y) && !SOLID(a-7, y) && a > 23 && a < 233) { e_px[ei] = x = a; e_x[ei] = (u16)a << 8; } if (!SOLID(x, d+7) && !SOLID(x, d-4) && d > 37 && d < 203) { e_py[ei] = y = d; e_y[ei] = (u16)d << 8; } e_go[ei] = 0; }
      }
      /* touching a marine */
      d = e_rad[t]+3; k = d << 1;
      if (v0 && (u8)(x-p_px[0]+d) < k && (u8)(y-p_py[0]+d) < k) { hurt(0, t == E_BRUTE ? 2 : 1, x, y); v0 = 0; }
      if (v1 && (u8)(x-p_px[1]+d) < k && (u8)(y-p_py[1]+d) < k) { hurt(1, t == E_BRUTE ? 2 : 1, x, y); v1 = 0; }
    }
    act[n_act++] = ei;
  }
}

static u8 sh_n, sh_ev[MAXS];
static void shots_move(void) __naked {     /* advance every hostile shot; list the ones that met a wall or a marine */
  __asm
    xor a, a
    ld (_sh_n), a
    ld hl, #_shots
    ld c, a
  1$:
    ld a, (hl)
    or a, a
    jr z, 7$
    dec (hl)
    push hl
    inc hl
    ld e, l
    ld d, h
    ld a, l
    add a, #4
    ld l, a
    jr nc, 2$
    inc h
  2$:
    ld a, (de)
    add a, (hl)
    ld (de), a
    inc de
    inc hl
    ld a, (de)
    adc a, (hl)
    ld (de), a
    ld b, a
    inc de
    inc hl
    ld a, (de)
    add a, (hl)
    ld (de), a
    inc de
    inc hl
    ld a, (de)
    adc a, (hl)
    ld (de), a
    ld e, a
    ld a, b
    swap a
    and a, #15
    ld d, a
    ld a, e
    and a, #0xF0
    or a, d
    ld hl, #_rflag
    add a, l
    ld l, a
    jr nc, 3$
    inc h
  3$:
    bit 1, (hl)
    jr nz, 9$
    ld hl, #_p_px
    ld a, b
    sub a, (hl)
    add a, #6
    cp a, #12
    jr nc, 5$
    ld hl, #_p_py
    ld a, e
    sub a, (hl)
    add a, #7
    cp a, #14
    jr c, 9$
  5$:
    ld a, (_coop)
    or a, a
    jr z, 6$
    ld hl, #_p_px + 1
    ld a, b
    sub a, (hl)
    add a, #6
    cp a, #12
    jr nc, 6$
    ld hl, #_p_py + 1
    ld a, e
    sub a, (hl)
    add a, #7
    cp a, #14
    jr c, 9$
  6$:
    pop hl
  7$:
    ld a, l
    add a, #10
    ld l, a
    jr nc, 8$
    inc h
  8$:
    inc c
    ld a, c
    cp a, #20
    jr nz, 1$
    ret
  9$:
    ld a, (_sh_n)
    ld l, a
    inc a
    ld (_sh_n), a
    ld h, #0
    ld de, #_sh_ev
    add hl, de
    ld (hl), c
    jr 6$
  __endasm;
}
void shots_update(void) BANKED {
  u8 i, k, c; shot_t *s;
  shots_move();
  for (i = 0; i < sh_n; i++) {
    s = shots+sh_ev[i]; c = rflag[CELL(s->x, s->y)];
    if (c & RF_SHOT) { if (!(c & 128)) fx_add(FX_SPARK, s->x, s->y, 0); s->t = 0; continue; }
    for (k = 0; k < 2; k++) if (p_on[k] && (u8)(s->x-p_px[k]+6) < 12 && (u8)(s->y-p_py[k]+7) < 14 && p_st[k] == PS_WALK && !p_inv[k]) { s->t = 0; hurt(k, 1, s->x, s->y); }
  }
}
