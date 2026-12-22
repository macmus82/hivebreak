/* Marines: movement, one-thumb twin-stick aiming, weapons, bullets, damage - and all sprite drawing. */
#pragma bank 1
#include "game.h"

/* ---------------------------------------------------------------- weapon tables (index = W_*) */
/*                                 RIF SHO FLA LAS PLA ROC CHA TRI SMA DIS ARC */
static const u8 w_cool[11]    = {   7, 22,  3, 11, 20, 28,  3,  9,  9, 16, 13 };
static const u8 w_dmg[11]     = {   4,  5,  3, 13, 24, 22,  4,  4,  7, 12,  8 };
static const u8 w_spd[11]     = {  72, 72, 58,112, 40, 48, 80, 72, 60, 56,  0 };
static const u8 w_life[11]    = {  40, 16, 22, 26, 70, 70, 36, 34, 70,100,  1 };
static const u8 w_sfx[11]     = { SFX_RIFLE, SFX_SHOT, SFX_FLAME, SFX_LASER, SFX_PLASMA, SFX_ROCKET, SFX_RIFLE, SFX_RIFLE, SFX_SMART, SFX_DISC, SFX_ARC };
/* a_* : the "right stick" gesture on the A button */
u8 a_steer[2], plas_t; static u8 a_t[2], a_dir[2], a_run[2], p_lt[2]; static u8 cp;
static u8 a_hold[2], a_gap[2], a_last[2], b_lcd[2];      /* B: how long it was held, how long since, and who it was on */
#define AW 11               /* frames A may be held before a plain press becomes a roll */

void recalc(u8 p) BANKED {
  p_hpmax[p] = 6+(diff ? 0 : 2)+(p_up[p][UP_HP] << 1); if (p_hpmax[p] > 16) p_hpmax[p] = 16;
  p_ammomax[p] = 90+(u16)p_up[p][UP_AMMO]*24; p_grenmax[p] = 3+p_up[p][UP_GREN];
}
void players_reset(void) BANKED {
  u8 p; memset(p_up, 0, sizeof(p_up));
  for (p = 0; p < 2; p++) {
    recalc(p); p_hp[p] = p_hpmax[p]; p_ammo[p] = p_ammomax[p]; p_gren[p] = 2; p_wpn[p] = W_RIFLE; p_wammo[p] = 0; p_tags[p] = 0; p_score[p] = 0; p_ang[p] = 0; p_face[p] = 0;
    p_st[p] = PS_WALK; p_on[p] = p == 0 || coop;
  }
  p_on[0] = 1; continues = diff ? 3 : 5; conts_used = 0; saved = 0; saved_total = 0; kills = 0; chain = chain_t = tips = 0; mult = 1; slow = slow_cd = hitstop = 0;
}
void players_room(void) BANKED {        /* fresh legs: used after a continue or at area start */
  u8 p;
  for (p = 0; p < 2; p++) {
    recalc(p); p_st[p] = PS_WALK; p_t[p] = 0; p_inv[p] = 90; p_cd[p] = p_rcd[p] = p_mcd[p] = p_buf[p] = p_flash[p] = p_knt[p] = 0; p_tgt[p] = NONE;
    a_t[p] = a_steer[p] = a_hold[p] = 0; a_gap[p] = 99; a_last[p] = NONE; p_fired[p] = 0; p_ldir[p] = NONE; p_lage[p] = 0;
    p_hp[p] = p_hpmax[p]; if (p_gren[p] < 2) p_gren[p] = 2; if (p_ammo[p] < p_ammomax[p]) p_ammo[p] = p_ammomax[p];
  }
}

/* ---------------------------------------------------------------- movement against the room grid */
static u8 pmove_x(i16 v) {
  u16 nx = p_x[cp]+v; u8 x = (u8)(nx >> 8), y = p_py[cp], e = v > 0 ? x+5 : x-6, a = SOLID(e, y-3), b = SOLID(e, y+6);
  if (!a && !b) { p_x[cp] = nx; p_px[cp] = x; return 1; }
  if (!a) return 2; if (!b) return 3; return 0;      /* 2/3: only one corner is caught -> slide around it */
}
static u8 pmove_y(i16 v) {
  u16 ny = p_y[cp]+v; u8 y = (u8)(ny >> 8), x = p_px[cp], e = v > 0 ? y+6 : y-3, a = SOLID(x-5, e), b = SOLID(x+4, e);
  if (!a && !b) { p_y[cp] = ny; p_py[cp] = y; return 1; }
  if (!a) return 2; if (!b) return 3; return 0;
}
static void pmove(u8 dir, u8 spd) {
  u8 ang = dir << 2, r; i16 vx = velx(ang, spd), vy = vely(ang, spd);
  if (vx) { r = pmove_x(vx); if (r > 1 && !vy) pmove_y(r == 2 ? -192 : 192); }
  if (vy) { r = pmove_y(vy); if (r > 1 && !vx) pmove_x(r == 2 ? -192 : 192); }
}

/* ---------------------------------------------------------------- aiming */
static u8 tx, ty;
static u8 target_pos(u8 t) {        /* tx,ty = where target t is; 0 when it is gone */
  if (t < MAXE) { if (e_st[t] != ES_ACT || e_hid[t] == 2 || e_crip[t] == 1) return 0; tx = e_px[t]; ty = e_py[t]; return 1; }
  if (t >= 0x40 && t < 0x48) { t -= 0x40; if (!boss_on || !(bp_f[t] & 4)) return 0; tx = bp_x[t]; ty = bp_y[t]; return 1; }
  return 0;
}
static u8 blocked(u8 x0, u8 y0, u8 x1, u8 y1) {    /* cheap line of sight: eight samples */
  i16 dx = ((i16)x1-x0) >> 3, dy = ((i16)y1-y0) >> 3; u8 i;
  for (i = 0; i < 7; i++) { x0 += dx; y0 += dy; if (rflag[CELL(x0, y0)] & RF_SHOT) { if (rflag[CELL(x0, y0)] & (RF_CRATE | RF_BARREL)) return 0; return 1; } }
  return 0;
}
/* closest threat in ANY direction. skip = the target to move off (tap B), pref = angle to favour or NONE */
static u8 acquire(u8 skip, u8 pref) {
  u8 k, t, d, best = NONE, bs = 118, a, n = n_act;
  for (k = 0; k < n+(boss_on ? bp_n : 0); k++) {
    t = k < n ? act[k] : 0x40+k-n;
    if (t == skip || !target_pos(t)) continue;
    d = dist_to(p_px[cp], p_py[cp], tx, ty); if (d >= 118) continue;
    if (t < MAXE && e_type[t] == E_BLOATER) d += 40;       /* walking bombs are for you to aim at, not the computer */
    if (pref != NONE) { a = (angle_to(p_px[cp], p_py[cp], tx, ty)-pref) & 31; if (a > 16) a = 32-a; d += a << 2; }
    if (d < bs) { if (d > 28 && blocked(p_px[cp], p_py[cp], tx, ty)) { if (best == NONE && d < 58) { best = t; bs = d+60; } continue; } bs = d; best = t; }
  }
  return best;
}
static u8 magnet(u8 a) {            /* hand-steered shots still bend a hair onto whoever stands in that direction */
  u8 k, t, b = 3, r = a, q, d;
  if (p_manual[cp]) return a;
  for (k = 0; k < n_act; k++) { t = act[k]; q = angle_to(p_px[cp], p_py[cp], e_px[t], e_py[t]); d = (q-a) & 31; if (d > 16) d = 32-d; if (d < b) { b = d; r = q; } }
  return r;
}

/* ---------------------------------------------------------------- shooting */
static u8 bullet(u8 ty_, u8 ang) {
  u8 i, d8, s, at; const u8 x = p_px[cp], y = p_py[cp];
  for (i = 0; i < MAXB; i++) if (!b_type[i]) break;
  if (i == MAXB) return NONE;
  ang &= 31; b_type[i] = ty_+1; b_own[i] = cp; b_ang[i] = ang; b_z[i] = 0;
  if (ty_ < W_ARC) {
    b_vx[i] = velx(ang, w_spd[ty_]); b_vy[i] = vely(ang, w_spd[ty_]); b_t[i] = w_life[ty_];
    d8 = w_dmg[ty_]; b_dmg[i] = (u8)(((u16)d8*(4+p_up[cp][UP_PWR])) >> 2);
  }
  b_pc[i] = 0;
  if (a_steer[cp] && ty_ < W_ARC) { b_pc[i] = 1; b_dmg[i] += b_dmg[i] >> 1; b_own[i] = cp | HOW_AIM; }     /* hand aimed: pierces, hits harder */
  b_x[i] = ((u16)x << 8)+((i16)sn32[ang] << 5); b_y[i] = ((u16)y << 8)+((i16)sn32[(ang+8) & 31] << 5)-256;
  d8 = ((ang+2) >> 2) & 7;
  at = d8 == 4 || d8 == 3 || d8 == 5 ? A_FLIPY : 0; if (d8 >= 5) at |= A_FLIPX;
  switch (ty_) {
    case W_LASER: s = d8 & 1 ? S_LAS_D : (d8 & 2 ? S_LAS_H : S_LAS_V); at |= OPAL_ACID; break;
    case W_ROCKET: s = d8 & 1 ? S_ROC_D : (d8 & 2 ? S_ROC_H : S_ROC_V); at |= OPAL_FIRE; break;
    case W_FLAME: s = S_FLAME_0; at = OPAL_FIRE; break;
    case W_PLASMA: s = S_PLAS_0; at = OPAL_P2; plas_t = 90; break;
    case W_SMART: s = S_ORB_1; at = OPAL_P2; break;
    case W_DISC: s = S_DISC_0; at = OPAL_STEEL; break;
    case W_GREN: s = S_GREN; at = OPAL_ACID; break;
    case W_SHOT: s = S_DOT; at = OPAL_FIRE; break;
    default: s = d8 & 1 ? S_BUL_D : (d8 & 2 ? S_BUL_H : S_BUL_V); at |= a_steer[cp] ? OPAL_STEEL : OPAL_FIRE;
  }
  b_spr[i] = s; b_att[i] = at; b_px[i] = (u8)(b_x[i] >> 8); b_py[i] = (u8)(b_y[i] >> 8);
  return i;
}
static void arc_gun(u8 ang) {
  /* lightning: leaps to the best target in the firing half-plane, then twice more */
  u8 hop, x = p_px[cp], y = p_py[cp], k, t, d, bd, b, a, hit[3], dm = (u8)(((u16)w_dmg[W_ARC]*(4+p_up[cp][UP_PWR])) >> 2);
  for (hop = 0; hop < 3; hop++) {
    b = NONE; bd = hop ? 56 : 84;
    for (k = 0; k < n_act; k++) {
      t = act[k]; if ((hop && t == hit[0]) || (hop > 1 && t == hit[1])) continue;
      d = dist_to(x, y, e_px[t], e_py[t]); if (d >= bd) continue;
      if (!hop) { a = (angle_to(x, y, e_px[t], e_py[t])-ang) & 31; if (a > 16) a = 32-a; if (a > 5) continue; }
      bd = d; b = t;
    }
    if (b == NONE && !hop && boss_on) for (k = 0; k < bp_n; k++) if (bp_f[k] & 2) { d = dist_to(x, y, bp_x[k], bp_y[k]); if (d < 96) { fx_add(FX_ARC, (x+bp_x[k]) >> 1, (y+bp_y[k]) >> 1, 0); fx_add(FX_ARC, bp_x[k], bp_y[k], 0); boss_hit(k, dm, cp | HOW_BOOM); return; } }
    if (b == NONE) { if (!hop) { fx_add(FX_ARC, x+(sn32[ang] >> 1), y+(sn32[(ang+8) & 31] >> 1), 0); } return; }
    fx_add(FX_ARC, (x+e_px[b]) >> 1, (y+e_py[b]) >> 1, 0); fx_add(FX_ARC, e_px[b], e_py[b], 0);
    hit[hop] = b; x = e_px[b]; y = e_py[b]; enemy_hit(b, dm, cp);
  }
}
static void fire(void) {
  u8 w = p_wpn[cp], a = p_ang[cp], i;
  if (w == W_RIFLE) { if (!p_ammo[cp]) { if (joyp[cp] & J_B) sfx(SFX_DRY); return; } p_ammo[cp]--; }
  else if (!--p_wammo[cp]) { p_wpn[cp] = W_RIFLE; }
  p_cd[cp] = w_cool[w]; p_fired[cp] = 4; hud_dirty |= 128; sfx(w_sfx[w]);
  switch (w) {
    case W_SHOT: for (i = 0; i < 5; i++) bullet(w, a+i-2); if (!shake) shake = 2; break;
    case W_TRI: bullet(w, a); bullet(w, a+2); bullet(w, a-2); break;
    case W_CHAIN: i = rnd() & 3; bullet(w, a+(i == 3 ? 0 : i-1)); break;
    case W_ARC: arc_gun(a); break;
    case W_FLAME: i = rnd() & 3; bullet(w, a+(i == 3 ? 0 : i-1)); break;
    default: bullet(w, a);
  }
}
static void knife(u8 ax, u8 ay) {
  u8 k, t, a = angle_to(p_px[cp], p_py[cp], ax, ay), x, y;
  p_ang[cp] = a; p_mcd[cp] = 17; p_cd[cp] = 8; p_fired[cp] = 12;
  x = p_px[cp]+(sn32[a] >> 2); y = p_py[cp]+(sn32[(a+8) & 31] >> 2); fx_add(FX_SLASH, x, y, a); sfx(SFX_KNIFE);
  for (k = 0; k < n_act; k++) { t = act[k]; if (e_st[t] == ES_ACT && dist_to(x, y, e_px[t], e_py[t]) < 19) enemy_hit(t, 12+(p_up[cp][UP_PWR] << 1), cp | HOW_KNIFE); }
  if (boss_on) for (k = 0; k < bp_n; k++) if ((bp_f[k] & 2) && dist_to(x, y, bp_x[k], bp_y[k]) < bp_r[k]+10) { boss_hit(k, 12+(p_up[cp][UP_PWR] << 1), cp | HOW_KNIFE); break; }
}
static void throw_gren(void) {
  u8 t = p_tgt[cp], i; i16 dx, dy;
  if (!p_gren[cp]) { sfx(SFX_DRY); return; }
  if (!target_pos(t)) { t = acquire(NONE, NONE); }
  if (target_pos(t)) { dx = (i16)tx-p_px[cp]; dy = (i16)ty-p_py[cp]; } else { t = p_face[cp] << 2; dx = sn32[t]; dy = sn32[(t+8) & 31]; }
  if (dx > 90) dx = 90; if (dx < -90) dx = -90; if (dy > 90) dy = 90; if (dy < -90) dy = -90;
  i = bullet(W_GREN, 0); if (i == NONE) { b_type[0] = 0; i = bullet(W_GREN, 0); }
  p_gren[cp]--; hud_dirty |= 128; b_x[i] = p_x[cp]; b_y[i] = p_y[cp]; b_vx[i] = dx*9; b_vy[i] = dy*9; b_t[i] = 28; b_dmg[i] = 30+(p_up[cp][UP_PWR] << 2); sfx(SFX_THROW);
}
/* finishing move: a short invulnerable leap that ends in the knife. Pays back ammunition */
static void execute(u8 t) {
  u8 w = p_wpn[cp], a = p_ang[cp];
  fx_add(FX_SLASH, e_px[t], e_py[t], a); enemy_hit(t, 255, cp | HOW_KNIFE);
  p_ammo[cp] += 12; if (p_ammo[cp] > p_ammomax[cp]) p_ammo[cp] = p_ammomax[cp];
  if (w) p_wammo[cp] += (w_cool[w] < 6 ? 10 : 2);
  hitstop = 5; if (shake < 7) shake = 7; p_st[cp] = PS_WALK; p_mcd[cp] = 9; p_cd[cp] = 5; if (p_inv[cp] < 18) p_inv[cp] = 18; sfx(SFX_EXEC); hud_dirty |= 128;
}
static void stab(u8 k) {      /* the same on an opened boss: a deep cut, then you are thrown clear */
  fx_add(FX_SLASH, bp_x[k], bp_y[k], p_ang[cp]); fx_add(FX_GORE, bp_x[k], bp_y[k], 0);
  p_ammo[cp] += 20; if (p_ammo[cp] > p_ammomax[cp]) p_ammo[cp] = p_ammomax[cp];
  p_knt[cp] = 9; p_knx[cp] = p_px[cp] >= bp_x[k]; p_kny[cp] = p_py[cp] >= bp_y[k]; b_lcd[cp] = 52;
  hitstop = 7; if (shake < 10) shake = 10; p_st[cp] = PS_WALK; p_mcd[cp] = 9; p_cd[cp] = 8; if (p_inv[cp] < 30) p_inv[cp] = 30; sfx(SFX_EXEC); hud_dirty |= 128; chain_t = 200;
  boss_hit(k, 40+(p_up[cp][UP_PWR] << 3), cp | HOW_KNIFE);
}
static void lunge(void) {
  u8 t = p_lt[cp], a, d, k = t & 7, x, y;
  if (t & 0x40) {
    if (!(boss_open >> k & 1)) { p_st[cp] = PS_WALK; return; }
    x = bp_x[k]; y = bp_y[k]; a = angle_to(p_px[cp], p_py[cp], x, y); p_ang[cp] = a; p_face[cp] = ((a+2) >> 2) & 7; if (p_inv[cp] < 4) p_inv[cp] = 4;
    pmove_x(velx(a, 64)); pmove_y(vely(a, 64));
    if (dist_to(p_px[cp], p_py[cp], x, y) < bp_r[k]+7) stab(k); else if (!--p_t[cp]) p_st[cp] = PS_WALK;
    return;
  }
  if (e_st[t] != ES_ACT) { p_st[cp] = PS_WALK; return; }
  a = angle_to(p_px[cp], p_py[cp], e_px[t], e_py[t]); p_ang[cp] = a; p_face[cp] = ((a+2) >> 2) & 7; if (p_inv[cp] < 4) p_inv[cp] = 4;
  pmove_x(velx(a, 60)); pmove_y(vely(a, 60)); d = dist_to(p_px[cp], p_py[cp], e_px[t], e_py[t]);
  if (d < 15) execute(t); else if (!--p_t[cp]) { if (d < 24) execute(t); else p_st[cp] = PS_WALK; }
}
/* rolling through aliens shoves them round; rolling through an attack at the last moment slows the world down */
#define NEARBY(ax, ay, r) ((u8)((ax)-x+(r)) < (u8)((r)*2) && (u8)((ay)-y+(r)) < (u8)((r)*2))
static void graze(void) {
  u8 k, t, x = p_px[cp], y = p_py[cp], hit = 0;
  for (k = 0; k < n_act; k++) {
    t = act[k]; if (e_st[t] != ES_ACT || !NEARBY(e_px[t], e_py[t], 14)) continue;
    if (e_ai[t] || e_type[t] == E_WASP) hit = 1;
    if (e_stun[t] || e_type[t] == E_BRUTE || e_type[t] == E_POD || e_type[t] == E_TURRET) continue;
    e_stun[t] = 30; e_ai[t] = 0; e_dir[t] = (p_rdir[cp]) & 7; sfx(SFX_TINK);
  }
  if (slow || slow_cd) return;
  { shot_t *s = shots; for (k = MAXS; k; k--, s++) if (s->t && NEARBY(s->x, s->y, 13)) { hit = 1; break; } }
  if (boss_on) for (k = 0; k < bp_n; k++) if ((bp_f[k] & 1) && NEARBY(bp_x[k], bp_y[k], bp_r[k]+5)) hit = 1;
  if (hit) { slow = 120; snd_slow = 1; pal_set(room_mod == MOD_DARK ? PM_FLASH : PM_SLOW); sfx(SFX_SLOW); tip(TIP_SLOW, "ADRENALINE!"); chain_t = 200; }
}
static void start_roll(u8 d) {
  p_st[cp] = PS_ROLL; p_t[cp] = 19; p_rdir[cp] = d; p_buf[cp] = 0; if (p_inv[cp] < 21) p_inv[cp] = 21; sfx(SFX_ROLL);
}

/* ---------------------------------------------------------------- damage */
void hurt(u8 p, u8 dmg, u8 fx, u8 fy) BANKED {
  if (p_inv[p] || p_st[p] == PS_DOWN) return;
  if (chain) { chain = 0; mult = 1; chain_t = 0; }
  if (gmode == MODE_INFINITE && stage > 14) dmg += stage > 29 ? 2 : 1;        /* nobody lives forever */
  p_flash[p] = 10; p_inv[p] = diff ? 54 : 72; shake = 8; sfx(SFX_HURT); hud_dirty |= 128;
  p_knt[p] = 6; p_knx[p] = p_px[p] >= fx; p_kny[p] = p_py[p] >= fy;
  if (p_hp[p] <= dmg) {
    p_hp[p] = 0; p_st[p] = PS_DOWN; p_t[p] = 110; p_rcd[p] = 0; fx_add(FX_GORE, p_px[p], p_py[p], 0); fx_add(FX_EXP, p_px[p], p_py[p], 0); sfx(SFX_BOOM);
    if (coop) { say("REVIVE YOUR PARTNER!"); }
  } else p_hp[p] -= dmg;
}
void boom(u8 x, u8 y, u8 r, u8 dmg, u8 own) BANKED {
  u8 k, t, c;
  fx_add(FX_EXP, x, y, 0); if (r > 20) { fx_add(FX_EXP, x-10, y+6, 1); fx_add(FX_EXP, x+10, y-5, 2); }
  if (shake < 10) shake = 10; sfx(SFX_BOOM);
  for (k = 0; k < n_act; k++) { t = act[k]; if (e_st[t] == ES_ACT && dist_to(x, y, e_px[t], e_py[t]) < r+6) enemy_hit(t, dmg, (own & 1) | HOW_BOOM); }
  if (boss_on) for (k = 0; k < bp_n; k++) if ((bp_f[k] & 2) && dist_to(x, y, bp_x[k], bp_y[k]) < r+bp_r[k]) { boss_hit(k, dmg, (own & 1) | HOW_BOOM); break; }
  if (own & 2) for (k = 0; k < 2; k++) if (p_on[k] && dist_to(x, y, p_px[k], p_py[k]) < r-6) hurt(k, 1, x, y);
  c = CELL(x, y); cell_hit(c, 8, own); if (r > 16) { cell_hit(c-1, 8, own); cell_hit(c+1, 8, own); cell_hit(c-16, 8, own); cell_hit(c+16, 8, own); }
}

/* ---------------------------------------------------------------- one marine, one frame */
static void player_one(void) {
  u8 j = joy[cp], jp = joyp[cp], d = dir_of_pad[j & 15], spd, k, t, mv = d, dd, near = NONE, nd = 24;
  if (p_flash[cp]) p_flash[cp]--; if (p_inv[cp]) p_inv[cp]--; if (p_cd[cp]) p_cd[cp]--; if (p_rcd[cp]) p_rcd[cp]--; if (p_mcd[cp]) p_mcd[cp]--; if (p_fired[cp]) p_fired[cp]--; if (p_buf[cp]) p_buf[cp]--; if (b_lcd[cp]) b_lcd[cp]--;
  if (p_st[cp] == PS_DOWN) {
    if (p_t[cp]) p_t[cp]--;
    if (coop) {       /* a partner who stays beside the body for a second gets it back on its feet; a cleared room does it too */
      t = cp ^ 1;
      if (p_st[t] != PS_DOWN && dist_to(p_px[cp], p_py[cp], p_px[t], p_py[t]) < 18) { p_rcd[cp] += 2; if (!(p_rcd[cp] & 15)) sfx(SFX_TAG); } else p_rcd[cp] = 0;
    }
    if (coop && ((room_clear && !p_t[cp]) || p_rcd[cp] > 64)) { p_t[cp] = 0; p_rcd[cp] = 0; p_st[cp] = PS_WALK; p_hp[cp] = p_hpmax[cp] >> 1; p_inv[cp] = 120; hud_dirty |= 128; sfx(SFX_SAVE); }
    return;
  }
  if (p_knt[cp]) { p_knt[cp]--; pmove_x(p_knx[cp] ? 480 : -480); pmove_y(p_kny[cp] ? 480 : -480); }
  /* remember the walking direction for a few frames, and never let a released diagonal collapse into a cardinal */
  if (d != NONE) {
    if (d != p_ldir[cp]) { dd = (d-p_ldir[cp]) & 7; if (p_ldir[cp] != NONE && (p_ldir[cp] & 1) && !(d & 1) && (dd == 1 || dd == 7) && p_lage[cp] < 4) p_lage[cp]++; else { p_ldir[cp] = d; p_lage[cp] = 0; } } else p_lage[cp] = 0;
  }
  spd = 20+(p_up[cp][UP_SPD] << 1);

  /* ---- A: tap = roll (moving) or grenade (standing); hold + D-pad = steer the gun while the legs keep going */
  if (p_st[cp] == PS_LUNGE) { lunge(); return; }
  if (p_st[cp] == PS_ROLL) {
    if (p_t[cp] > 5) graze();
    pmove(p_rdir[cp], p_t[cp] > 5 ? 46 : 26);
    if (jp & J_A) p_buf[cp] = 12;
    if (!--p_t[cp]) { p_st[cp] = PS_WALK; p_rcd[cp] = 5; }
    a_t[cp] = 0; if (a_steer[cp] == 1 || !(j & J_B)) a_steer[cp] = 0;
    if (p_inv[cp] < 2) p_inv[cp] = 2;
    return;
  }
  if ((jp & J_A) || (p_buf[cp] && !p_rcd[cp] && !(j & J_A) && !a_t[cp])) {
    a_dir[cp] = d; a_run[cp] = d; a_t[cp] = 1; if (p_buf[cp] && !(jp & J_A)) a_t[cp] = AW; p_buf[cp] = 0;
    if (!p_rcd[cp] && p_inv[cp] < AW+1) p_inv[cp] = AW+1;      /* the dodge protects from the instant of the press */
  }
  if (a_t[cp]) {
    if (a_t[cp] < 200) a_t[cp]++;
    if (a_steer[cp] != 1) {
      dd = d == NONE || a_dir[cp] == NONE ? 0 : (d-a_dir[cp]) & 7;
      if (d != NONE && (a_dir[cp] == NONE || (dd > 1 && dd < 7) || (dd && a_t[cp] > AW))) { a_steer[cp] = 1; }
      else if (!(j & J_A) || a_t[cp] > AW) {
        if (d != NONE) a_dir[cp] = d;
        if (a_dir[cp] == NONE) { throw_gren(); a_t[cp] = 0; }
        else if (p_rcd[cp]) { p_buf[cp] = 10; a_t[cp] = 0; }
        else { t = a_dir[cp]; a_t[cp] = 0; a_steer[cp] = a_steer[cp] == 2 ? 2 : 0; start_roll(t); return; }
      }
    }
    if (a_steer[cp] == 1) {
      if (!(j & J_A)) { a_t[cp] = 0; a_steer[cp] = (j & J_B) ? 2 : 0; p_tgt[cp] = NONE; }   /* let go: the gun stays put */
      else { mv = a_run[cp]; if (d != NONE) { p_ang[cp] = d << 2; } }
    } else if (a_t[cp]) mv = a_dir[cp];
  }
  if (jp & J_SELECT) throw_gren();

  /* ---- walk */
  if (mv != NONE) {
    pmove(mv, (mv & 1) ? spd-1 : spd); p_walk[cp]++;
    if (!p_fired[cp] && !(j & J_B)) p_face[cp] = p_ldir[cp] == NONE ? mv : p_ldir[cp];
  }

  /* ---- B: fire. Aim is independent of the D-pad */
  if (!(j & J_B) && a_steer[cp] == 2) a_steer[cp] = 0;
  if ((j & J_B) || (a_steer[cp] == 1 && d != NONE)) {
    if ((frame ^ cp) & 1) {
      const u8 x = p_px[cp], y = p_py[cp];
      if (boss_open && !b_lcd[cp]) for (k = 0; k < bp_n; k++) if ((boss_open >> k & 1) && dist_to(x, y, bp_x[k], bp_y[k]) < bp_r[k]+34) { p_lt[cp] = 0x40 | k; p_st[cp] = PS_LUNGE; p_t[cp] = 12; sfx(SFX_KNIFE); return; }
      for (k = 0; k < n_act; k++) {
        t = act[k]; if (!NEARBY(e_px[t], e_py[t], 38) || e_st[t] != ES_ACT) continue;
        dd = dist_to(x, y, e_px[t], e_py[t]);
        if (e_crip[t] == 1) { if (dd < 40 && !p_mcd[cp] && !blocked(x, y, e_px[t], e_py[t])) { p_lt[cp] = t; p_st[cp] = PS_LUNGE; p_t[cp] = 11; sfx(SFX_KNIFE); return; } continue; }
        if (dd < nd && e_hid[t] != 2) { nd = dd; near = t; }
      }
    }
    if (!a_steer[cp]) {
      if (p_manual[cp]) { if (jp & J_B) p_ang[cp] = p_face[cp] << 2; }
      else {
        t = p_tgt[cp];
        if (jp & J_B) {
          /* let go after a sustained burst and press again = switch target. Mashing B never switches. */
          t = acquire(a_hold[cp] > 16 && a_gap[cp] < 22 ? a_last[cp] : NONE, NONE); if (t == NONE) t = acquire(NONE, NONE);
          if (t == NONE) p_ang[cp] = p_face[cp] << 2;
          a_hold[cp] = 0;
        }
        else if (!target_pos(t)) { t = NONE; if (!(frame & 3)) t = acquire(NONE, p_ang[cp]); if (t == NONE && d != NONE) p_ang[cp] = d << 2; }     /* nobody to track: it shoots where you walk */
        else if (!((frame+cp) & 15)) { k = acquire(NONE, NONE); if (k != NONE && k != t && target_pos(k)) { dd = dist_to(p_px[cp], p_py[cp], tx, ty); target_pos(t); if (dd < 30 || (dist_to(p_px[cp], p_py[cp], tx, ty) > dd+40)) t = k; } }
        p_tgt[cp] = t; if (t != NONE) a_last[cp] = t;
        if (target_pos(t)) {
          k = angle_to(p_px[cp], p_py[cp], tx, ty); dd = (k-p_ang[cp]) & 31;
          if (dd > 3 && dd < 29 && !(jp & J_B) && !p_cd[cp]) p_ang[cp] = (p_ang[cp]+(dd < 16 ? 4 : 28)) & 31; else p_ang[cp] = k;
        }
      }
    } else p_tgt[cp] = NONE;
    if (near != NONE && !p_mcd[cp]) knife(e_px[near], e_py[near]);
    else if (!p_cd[cp]) {
      if (!p_mcd[cp] && p_wpn[cp] == W_RIFLE && !p_ammo[cp] && (jp & J_B)) { t = p_ang[cp]; knife(p_px[cp]+(sn32[t] >> 2), p_py[cp]+(sn32[(t+8) & 31] >> 2)); }
      else if (a_steer[cp]) { t = p_ang[cp]; p_ang[cp] = magnet(t); fire(); p_ang[cp] = t; }
      else fire();
    }
    p_face[cp] = ((p_ang[cp]+2) >> 2) & 7;
  } else { p_tgt[cp] = NONE; }
  if (j & J_B) { a_gap[cp] = 0; if (a_hold[cp] < 200) a_hold[cp]++; } else if (a_gap[cp] < 200) a_gap[cp]++;

  /* ---- hazards underfoot */
  if ((rflag[CELL(p_px[cp], p_py[cp]+5)] & RF_HAZ) && !p_inv[cp]) hurt(cp, 1, p_px[cp], p_py[cp]+8);
}
void players_update(void) BANKED { for (cp = 0; cp < 2; cp++) if (p_on[cp]) player_one(); }

/* ---------------------------------------------------------------- bullets */
static u8 sc_k, sc_r;
static u8 scan(u8 x, u8 y) __naked {      /* next index k >= sc_k with |act[k] - (x,y)| inside a box of sc_r; 255 = none */
  x; y;
  __asm
    ld b, a
    ld c, e
    ld a, (_sc_k)
    ld d, a
  1$:
    ld a, (_n_act)
    cp a, d
    jr z, 9$
    ld a, d
    ld hl, #_act
    add a, l
    ld l, a
    jr nc, 2$
    inc h
  2$:
    ld a, (hl)
    inc d
    add a, #0x10
    ld l, a
    ld h, #0xD9
    ld a, (_sc_r)
    ld e, a
    ld a, b
    sub a, (hl)
    add a, e
    sla e
    cp a, e
    jr nc, 1$
    ld a, l
    add a, #0x10
    ld l, a
    srl e
    ld a, c
    sub a, (hl)
    add a, e
    sla e
    cp a, e
    jr nc, 1$
    ld a, d
    ld (_sc_k), a
    dec a
    ret
  9$:
    ld a, #255
    ret
  __endasm;
}
void bullets_update(void) BANKED {
  u8 i, k, t, x, y, w, c, r, d; i16 v;
  for (i = 0; i < MAXB; i++) {
    if (!b_type[i]) continue;
    w = b_type[i]-1;
    b_x[i] += b_vx[i]; b_y[i] += b_vy[i]; b_px[i] = x = (u8)(b_x[i] >> 8); b_py[i] = y = (u8)(b_y[i] >> 8);
    if (w == W_GREN) { t = b_t[i]; b_z[i] = (u8)(((u16)t*(28-t)) >> 3); if (!--b_t[i]) { b_type[i] = 0; boom(x, y, 32, b_dmg[i], b_own[i]); } continue; }
    if (!--b_t[i]) { b_type[i] = 0; continue; }
    if (w == W_FLAME) { t = b_t[i]; b_spr[i] = t > 11 ? S_FLAME_0 : t > 6 ? S_FLAME_1 : S_FLAME_2; b_vx[i] -= b_vx[i] >> 4; b_vy[i] -= b_vy[i] >> 4; }
    else if (w == W_DISC) b_spr[i] = b_t[i] & 4 ? S_DISC_0 : S_DISC_1;
    else if (w == W_PLASMA) b_spr[i] = b_t[i] & 4 ? S_PLAS_0 : S_PLAS_1;
    else if (w == W_SMART && !(b_t[i] & 3)) {                       /* homing */
      d = 80; t = NONE; for (k = 0; k < n_act; k++) { c = dist_to(x, y, e_px[act[k]], e_py[act[k]]); if (c < d) { d = c; t = act[k]; } }
      c = NONE;
      if (t != NONE) c = angle_to(x, y, e_px[t], e_py[t]);
      else if (boss_on) for (k = 0; k < bp_n; k++) if (bp_f[k] & 4) { c = angle_to(x, y, bp_x[k], bp_y[k]); break; }
      if (c != NONE) { d = (c-b_ang[i]) & 31; if (d) b_ang[i] = (b_ang[i]+(d < 16 ? (d > 2 ? 3 : 1) : (d < 30 ? 29 : 31))) & 31; b_vx[i] = velx(b_ang[i], 60); b_vy[i] = vely(b_ang[i], 60); }
    }
    c = CELL(x, y); r = rflag[c];
    if (r & RF_SHOT) {
      if (r & (RF_CRATE | RF_BARREL)) cell_hit(c, b_dmg[i], b_own[i]);
      if (w == W_DISC) {
        v = b_vx[i]; t = (u8)((b_x[i]-v) >> 8);
        if (!(rflag[CELL(t, y)] & RF_SHOT)) b_vx[i] = -v; else b_vy[i] = -b_vy[i];
        b_x[i] += b_vx[i]; b_y[i] += b_vy[i]; if (rflag[CELL((u8)(b_x[i] >> 8), (u8)(b_y[i] >> 8))] & RF_SHOT) b_type[i] = 0; continue;
      }
      b_type[i] = 0;
      if (w == W_ROCKET) boom(x, y, 26, b_dmg[i], b_own[i]); else if (w != W_FLAME) fx_add(FX_SPARK, x, y, 0);
      continue;
    }
    if ((i ^ frame) & 1) continue;                    /* targets are tested on alternate frames: no bullet can cross one in two */
    r = w == W_PLASMA ? 6 : w == W_FLAME ? 4 : 2;
    sc_k = 0; sc_r = 12+r;
    while ((k = scan(x, y)) != NONE) {
      t = act[k]; d = e_rad[e_type[t]]+r;
      if ((u8)(x-e_px[t]+d) >= (u8)(d << 1) || (u8)(y-e_py[t]+d) >= (u8)(d << 1) || e_st[t] != ES_ACT) continue;
      if (e_type[t] == E_WARRIOR && !e_stun[t] && !e_crip[t] && !(b_pc[i] & 1) && (w <= W_SHOT || (w >= W_CHAIN && w <= W_SMART))) {   /* chest plate: glances off from the front */
        d = ((((b_ang[i]+2) >> 2) & 7)-e_dir[t]) & 7;
        if (d > 2 && d < 6) { b_type[i] = 0; fx_add(FX_SPARK, x, y, 0); sfx(SFX_TINK); tip(TIP_ARMOR, "ARMOUR! GET BEHIND"); break; }
      }
      if ((b_pc[i] & 1) || w == W_FLAME || w == W_LASER || w == W_PLASMA || w == W_DISC) { if (e_inv[t]) continue; e_inv[t] = w == W_FLAME ? 5 : 9; enemy_hit(t, b_dmg[i], b_own[i]); if (w != W_FLAME) fx_add(FX_SPARK, x, y, 0); continue; }
      b_type[i] = 0;
      if (w == W_ROCKET) boom(x, y, 26, b_dmg[i], b_own[i]); else enemy_hit(t, b_dmg[i], b_own[i]);
      break;
    }
    if (boss_on && b_type[i]) for (k = 0; k < bp_n; k++) {
      if (!(bp_f[k] & 3)) continue;
      d = bp_r[k]+r;
      if ((u8)(x-bp_x[k]+d) >= (u8)(d << 1) || (u8)(y-bp_y[k]+d) >= (u8)(d << 1)) continue;
      if ((b_pc[i] & 1) || w == W_FLAME || w == W_LASER || w == W_PLASMA || w == W_DISC) { if (b_pc[i] > 1) { b_pc[i] -= 2; continue; } b_pc[i] += 10; }
      else b_type[i] = 0;
      if (w == W_ROCKET) boom(x, y, 22, b_dmg[i], b_own[i]); else { if (bp_f[k] & 2) boss_hit(k, b_dmg[i], w ? b_own[i] | HOW_BOOM : b_own[i]); fx_add(FX_SPARK, x, y, 0); }
      break;
    }
  }
}

