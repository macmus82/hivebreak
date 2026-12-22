/* The six bosses. Each one is a set of round "parts" (bp_*) plus a small state machine. */
#pragma bank 3
#include "game.h"
#define BT 52                       /* OBJ bank 1 tile where the boss graphics start */
#define BA (OPAL_E2 | A_BANK1)
static const u8 * const b_gfx[6] = { gfx_b_sentinel, gfx_b_ravager, gfx_b_worm, gfx_b_orb, gfx_b_brood, gfx_b_queen };
static const u16 b_len[6] = { sizeof(gfx_b_sentinel), sizeof(gfx_b_ravager), sizeof(gfx_b_worm), sizeof(gfx_b_orb), sizeof(gfx_b_brood), sizeof(gfx_b_queen) };
static const u8 b_pal[6] = { OP_MECH, OP_RAV, OP_WORM, OP_ORB, OP_BROOD, OP_QUEEN };
static const u16 b_hp[6] = { 1300, 1700, 1800, 1900, 2700, 2300 };
static const char * const b_name[6] = { "SENTINEL MK-IV", "THE RAVAGERS", "ROCKWORM", "REACTOR WARDEN", "BROODMOTHER", "HIVE QUEEN" };
static const u8 d5[8] = { 0, 1, 2, 3, 4, 3, 2, 1 };
static u16 bx, by; static i16 bvx, bvy; static u8 px, py, tp, ang, sub, cnt, rage, anim, phase, frm;
static u16 hp2[2]; static u8 st2[2], t2[2], a2[2]; static u16 x2[2], y2[2]; static i16 vx2[2], vy2[2];
static u8 hx[64], hy[64], hi_;      /* worm trail */
static u8 fpart, pod_hp[4], dz;           /* dz: stunned frames. A stunned boss is open: double damage, and the knife can go in */
static u8 cx_[2], cy_[2], cs_[2], ct_[2], ctx_[2], cty_[2];     /* the queen's claws */

static void setp(u8 i, u8 x, u8 y, u8 r, u8 f) { bp_x[i] = x; bp_y[i] = y; bp_r[i] = r; bp_f[i] = f; }
static void ring(u8 x, u8 y, u8 n, u8 a0, u8 spd, u8 pal) { u8 i, st = 32/n; for (i = 0; i < n; i++) { shot_add(x, y, a0, spd, pal); a0 += st; } sfx(SFX_ESHOT); }
static void fan(u8 x, u8 y, u8 a, u8 n, u8 st, u8 spd, u8 pal) { u8 i; a -= (n >> 1)*st; for (i = 0; i < n; i++) { shot_add(x, y, a, spd, pal); a += st; } sfx(SFX_ESHOT); }
static u8 aim(u8 x, u8 y) { return angle_to(x, y, px, py); }
#define SP(v) ((u8)((v)+(diff ? 6 : 0)+rage*3))

void boss_start(u8 id) BANKED {
  u8 i; u16 h;
  boss_id = id; boss_st = 0; boss_t = 90; sub = cnt = rage = anim = phase = frm = dz = boss_open = 0; cx_[0] = cx_[1] = cs_[0] = cs_[1] = 0; boss_flash = 0; bp_n = 1; memset(bp_f, 0, MAXBP);
  set_bank_tiles(BANK_GFXBOSS, b_gfx[id], 1, 0x8000+BT*16, b_len[id]); pal_far(BANK_GFXCOMMON, obj_pals+((u16)b_pal[id] << 2), OPAL_E2, 1, 1);
  h = b_hp[id]; if (gmode == MODE_INFINITE) h = 700+(u16)lvl*130; if (diff) h += h >> 3; if (coop) h += h >> 1; boss_hp = boss_max = h;
  bx = (u16)128 << 8; by = (u16)80 << 8;
  if (id == 1) { bp_n = 2; for (i = 0; i < 2; i++) { hp2[i] = h >> 1; st2[i] = 0; t2[i] = 60+i*50; a2[i] = 0; x2[i] = (u16)(i ? 180 : 76) << 8; y2[i] = (u16)80 << 8; vx2[i] = vy2[i] = 0; setp(i, i ? 180 : 76, 80, 13, 7); } }
  else if (id == 2) { bp_n = 7; for (i = 0; i < 64; i++) { hx[i] = 128; hy[i] = 60; } ang = 0; by = (u16)60 << 8; hi_ = 0; setp(0, 128, 60, 13, 7); for (i = 1; i < 7; i++) setp(i, 128, 60, 7, 3); }
  else if (id == 3) { bp_n = 5; by = (u16)112 << 8; for (i = 0; i < 4; i++) pod_hp[i] = 70+lvl*6; }
  else if (id == 5) { bp_n = 3; by = (u16)70 << 8; }
  boss_on = 1; say(b_name[id]); hud_dirty |= 128;
}
static void die_step(void) {
  if (!(boss_t & 7)) { fx_add(FX_EXP, (u8)(bx >> 8)+(rnd() & 31)-16, (u8)(by >> 8)+(rnd() & 31)-16, 0); sfx(SFX_BOOM); shake = 10; }
  if (!--boss_t) {
    if (boss_id == 5 && !phase) {       /* the queen was only the guard dog */
      phase = 1; boss_st = 0; boss_t = 80; rage = 0; boss_max = boss_hp = 1500+(diff ? 400 : 0)+(coop ? 600 : 0); bp_n = 1; by = (u16)96 << 8; bx = (u16)128 << 8;
      pal_far(BANK_GFXCOMMON, obj_pals+(OP_SOURCE << 2), OPAL_E2, 1, 1); vsync_n(1); set_sprite_palette(OPAL_E2, 1, pal_ob+OPAL_E2*4); say("THE SOURCE"); sfx(SFX_ROAR); hud_dirty |= 128; return;
    }
    boss_on = 0; { u8 i; for (i = 0; i < 7; i++) pick_add(PK_TAG, (u8)(bx >> 8)+(rnd() & 63)-32, (u8)(by >> 8)+(rnd() & 31), 3); }
    add_score(0, 2000); if (coop) add_score(1, 2000);
  }
}
void boss_hit(u8 part, u8 dmg, u8 own) BANKED {
  u16 d = dmg;
  if (boss_st == 99 || !boss_on) return;
  if (boss_open >> part & 1) d <<= 1;
  else if (!(own & 0x30)) { d = (d+1) >> 1; if (!msg_t) tip(TIP_PLATE, "PLATED! AIM BY HAND"); }     /* the computer shoots centre mass, straight at the plates */
  boss_flash = 2; fpart = part; hud_dirty |= 128; add_score(own & 1, 1);
  if (boss_id == 1) { if (hp2[part] <= d) { boss_hp -= hp2[part]; hp2[part] = 0; bp_f[part] = 0; rage = 2; bx = x2[part]; by = y2[part]; boom(bp_x[part], bp_y[part], 24, 0, 0); if (!hp2[part ^ 1]) boss_hp = 0; } else { hp2[part] -= d; boss_hp -= d; } }
  else if (boss_id == 3 && part) { part--; if (pod_hp[part] <= dmg) { pod_hp[part] = 0; bp_f[part+1] = 0; fx_add(FX_EXP, bp_x[part+1], bp_y[part+1], 0); sfx(SFX_BOOM); } else pod_hp[part] -= dmg; return; }
  else { if (boss_id == 2 && part) d = (d+1) >> 1; if (boss_hp <= d) boss_hp = 0; else boss_hp -= d; }
  if (!boss_hp) { u8 i; boss_st = 99; boss_t = 120; dz = boss_open = 0; for (i = 0; i < bp_n; i++) bp_f[i] = 0; memset(shots, 0, sizeof(shots)); for (i = 0; i < MAXE; i++) if (e_st[i] == ES_ACT) enemy_hit(i, 255, own); sfx(SFX_ROAR); return; }
  if (boss_id != 1 && boss_hp < (boss_max >> 1) && !rage) { rage = 1; sfx(SFX_ROAR); shake = 16; }
}
static void touch(void) {
  u8 i, k, d;
  for (i = 0; i < bp_n; i++) if ((bp_f[i] & 1) && !(boss_open >> i & 1)) for (k = 0; k < 2; k++) if (p_on[k] && !p_inv[k]) {
    d = bp_r[i]+3; if ((u8)(bp_x[i]-p_px[k]+d) < (u8)(d << 1) && (u8)(bp_y[i]-p_py[k]+d) < (u8)(d << 1)) hurt(k, boss_id == 1 ? 1 : 2, bp_x[i], bp_y[i]);       /* there are two Ravagers */
  }
}
/* the stun is over: whoever is still on top of it is thrown clear, unhurt, so going in with the knife is never a trap */
static void shrug(void) {
  u8 k;
  sfx(SFX_ROAR); shake = 10;
  for (k = 0; k < 2; k++) if (p_on[k] && p_st[k] != PS_DOWN && dist_to(bp_x[0], bp_y[0], p_px[k], p_py[k]) < 40) { p_knt[k] = 9; p_knx[k] = p_px[k] >= bp_x[0]; p_kny[k] = p_py[k] >= bp_y[0]; if (p_inv[k] < 34) p_inv[k] = 34; }
}
static void clampb(void) {
  u8 x = (u8)(bx >> 8), y = (u8)(by >> 8);
  if (x < 44) { bx = (u16)44 << 8; bvx = 0; } if (x > 212) { bx = (u16)212 << 8; bvx = 0; } if (y < 54) { by = (u16)54 << 8; bvy = 0; } if (y > 184) { by = (u16)184 << 8; bvy = 0; }
}
static void toward(u8 x, u8 y, u8 spd) { u8 cx = (u8)(bx >> 8), cy = (u8)(by >> 8), a; if (dist_to(cx, cy, x, y) < 4) { bvx = bvy = 0; return; } a = angle_to(cx, cy, x, y); bvx = velx(a, spd); bvy = vely(a, spd); }
static void next(u8 s, u8 t) { boss_st = s; boss_t = t; cnt = 0; }

/* ---- 1. SENTINEL: guns, bullet sweep, stomp */
static void up_sentinel(void) {
  u8 x = (u8)(bx >> 8), y = (u8)(by >> 8), a; static u8 seq;
  switch (boss_st) {
    case 0: toward(px, 74, 14+rage*6); if (!(frame & 7)) anim = (frame >> 3) & 1 ? 1 : 2; if (!--boss_t) { bvx = bvy = 0; anim = 0; seq = (seq+1) & 3; next(seq == 3 ? 3 : (seq & 1)+1, seq == 3 ? 60 : 72); } break;
    case 1: bvx = bvy = 0; if (!(boss_t % (rage ? 12 : 18))) { a = aim(x, y); shot_add(x-15, y+12, a, SP(26), OPAL_FIRE); shot_add(x+15, y+12, a, SP(26), OPAL_FIRE); sfx(SFX_ESHOT); } if (!--boss_t) next(0, 60+(rnd() & 31)); break;
    case 2: bvx = bvy = 0; if (!(boss_t % (diff ? 3 : 4))) { a = (cnt < 10 ? cnt : 20-cnt); shot_add(x, y+8, (27+a) & 31, SP(22), OPAL_ACID); if (rage) shot_add(x, y+8, (5-a) & 31, SP(22), OPAL_ACID); cnt++; if (cnt > 20) cnt = 0; sfx(SFX_ESHOT); } if (!--boss_t) next(0, 60); break;
    case 3: if (boss_t > 30) { boss_flash = boss_t & 2; bvx = bvy = 0; ang = aim(x, y); } else { bvx = velx(ang, 44); bvy = vely(ang, 44); if (!(frame & 3)) anim = anim == 1 ? 2 : 1; } if (!--boss_t) { shake = 14; sfx(SFX_BOOM); ring(x, y, diff ? 16 : 8, 0, SP(18), OPAL_FIRE); if (rage) ring(x, y, 8, 2, SP(13), OPAL_FIRE); bvx = bvy = 0; anim = 0; next(0, 80); dz = diff ? 84 : 110; } break;
  }
  bx += bvx; by += bvy; clampb(); setp(0, (u8)(bx >> 8), (u8)(by >> 8)+2, 19, 7);
}
/* ---- 2. RAVAGERS: a pair that charges and stuns itself on walls */
static void up_ravager(void) {
  u8 i, x, y, a, s;
  for (i = 0; i < 2; i++) {
    if (!hp2[i]) continue;
    x = (u8)(x2[i] >> 8); y = (u8)(y2[i] >> 8); s = nearest_player(x, y); px = p_px[s]; py = p_py[s];
    switch (st2[i]) {
      case 0: if (!((frame+i*4) & 7)) { a2[i] = angle_to(x, y, px, py); a = (a2[i]+(i ? 6 : 26)) & 31; vx2[i] = velx(a, 14+rage*4); vy2[i] = vely(a, 14+rage*4); } if (!--t2[i]) { st2[i] = 1; t2[i] = 30-rage*5; sfx(SFX_ROAR); } break;
      case 1: vx2[i] = vy2[i] = 0; a2[i] = angle_to(x, y, px, py); if (!--t2[i]) { st2[i] = 2; t2[i] = 90; vx2[i] = velx(a2[i], SP(50)); vy2[i] = vely(a2[i], SP(50)); } break;
      case 2: t2[i]--; if (x < 42 || x > 214 || y < 50 || y > 190 || !t2[i]) { if (t2[i]) { shake = 12; sfx(SFX_BOOM); if (rage || diff) ring(x, y, 8, rnd() & 3, SP(16), OPAL_FIRE); } vx2[i] = -(vx2[i] >> 3); vy2[i] = -(vy2[i] >> 3); st2[i] = 3; t2[i] = rage ? 48 : 70; } break;
      case 3: if (t2[i] < 24) vx2[i] = vy2[i] = 0; if (!--t2[i]) { st2[i] = 0; t2[i] = 40+(rnd() & 63); if (rage) t2[i] >>= 1; if (!t2[i]) t2[i] = 1; fan(x, y, angle_to(x, y, px, py), 3, 3, SP(22), OPAL_ACID); } break;
    }
    x2[i] += vx2[i]; y2[i] += vy2[i]; x = (u8)(x2[i] >> 8); y = (u8)(y2[i] >> 8);
    if (x < 40) x2[i] = (u16)40 << 8; if (x > 216) x2[i] = (u16)216 << 8; if (y < 48) y2[i] = (u16)48 << 8; if (y > 192) y2[i] = (u16)192 << 8;
    setp(i, (u8)(x2[i] >> 8), (u8)(y2[i] >> 8), 13, 7); if (st2[i] == 3) boss_open |= 1 << i;
  }
  if (hp2[0] && hp2[1]) { i = 14; if ((u8)(bp_x[0]-bp_x[1]+i) < 28 && (u8)(bp_y[0]-bp_y[1]+i) < 28) { if (bp_x[0] < bp_x[1]) { x2[0] -= 256; x2[1] += 256; } else { x2[0] += 256; x2[1] -= 256; } } }
}
/* ---- 3. ROCKWORM: steering head, trailing body, burrow and erupt */
static void up_worm(void) {
  u8 x = (u8)(bx >> 8), y = (u8)(by >> 8), i, a, d;
  if (boss_st == 0) {
    if (!(frame % (rage ? 2 : 3))) { a = aim(x, y)+((frame & 64) ? 5 : 27); d = (a-ang) & 31; if (d) ang = (ang+(d < 16 ? 1 : 31)) & 31; }
    if (x < 46 && ang > 16) ang = (ang+(y > 120 ? 31 : 1)) & 31;
    bvx = velx(ang, SP(27)); bvy = vely(ang, SP(27)); bx += bvx; by += bvy; clampb();
    d = (aim(x, y)-ang) & 31; anim = 0;
    if (cnt) cnt--; else if (d < 4 || d > 28) { fan(x, y, ang, rage ? 5 : 3, 3, SP(22), OPAL_ACID); cnt = diff ? 60 : 85; }
    hi_ = (hi_+1) & 63; hx[hi_] = (u8)(bx >> 8); hy[hi_] = (u8)(by >> 8);
    if (!(frame & 1)) boss_t--; if (!boss_t) { next(1, 60); sfx(SFX_ROAR); }
    for (i = 0; i < 7; i++) { a = (hi_-i*(rage ? 7 : 8)) & 63; setp(i, hx[a], hy[a], i ? 7 : 13, i ? 3 : 7); }
  } else if (boss_st == 1) {              /* dive: the body disappears front to back */
    i = 7-boss_t/9; for (a = 0; a < i && a < 7; a++) bp_f[a] = 0;
    if (!(boss_t % 9)) { fx_add(FX_EXP, bp_x[0], bp_y[0], 0); shake = 4; }
    if (!--boss_t) { next(2, 70); }
  } else if (boss_st == 2) {              /* rumbling under the nearest marine */
    if (boss_t > (diff ? 24 : 38)) { bx = (u16)px << 8; by = (u16)py << 8; clampb(); } shake = 2; bp_x[0] = (u8)(bx >> 8); bp_y[0] = (u8)(by >> 8);
    if (!--boss_t) {
      x = (u8)(bx >> 8); y = (u8)(by >> 8); boom(x, y, 22, 0, 0); ring(x, y, diff || rage ? 16 : 8, 0, SP(20), OPAL_FIRE); ang = rnd() & 31;
      for (i = 0; i < 64; i++) { hx[i] = x; hy[i] = y; } next(0, 220); cnt = 60; dz = diff ? 74 : 96; setp(0, x, y, 13, 7);      /* stuck half way out */
      if (n_en < 4) { enemy_spawn(E_GRUB, 60, 60, 40); enemy_spawn(E_GRUB, 196, 60, 40); }
    }
  }
}
/* ---- 4. REACTOR WARDEN: destroy the shield pods, then the core opens */
static const u8 orbx[4] = { 0, 8, 16, 24 };
static void up_orb(void) {
  u8 x = (u8)(bx >> 8), y = (u8)(by >> 8), i, a, alive = 0;
  toward(128+(sn32[(frames16 >> 4) & 31] >> 1), 112+(sn32[(frames16 >> 5) & 31] >> 1), 10+rage*4); bx += bvx; by += bvy; x = (u8)(bx >> 8); y = (u8)(by >> 8);
  ang = (u8)(frames16 >> (rage ? 1 : 2));
  for (i = 0; i < 4; i++) { if (!pod_hp[i]) { bp_f[i+1] = 0; continue; } alive++; a = (ang+orbx[i]) & 31; setp(i+1, x+(sn32[a] >> 1)+(sn32[a] >> 3), y+(sn32[(a+8) & 31] >> 1)+(sn32[(a+8) & 31] >> 3), 7, 7); }
  setp(0, x, y, 14, alive ? 1 : 7); if (!alive) boss_open = 1; anim = alive ? 0 : 1;
  if (alive) {
    if (!boss_st) boss_t = 0; boss_st = 1; boss_t++;
    if (!(boss_t % (diff ? 26 : 36))) { i = rnd() & 3; if (pod_hp[i]) { shot_add(bp_x[i+1], bp_y[i+1], angle_to(bp_x[i+1], bp_y[i+1], px, py), SP(24), OPAL_FIRE); sfx(SFX_ESHOT); } }
    if (!(boss_t & 15)) { sub = (sub+3) & 31; shot_add(x, y, sub, SP(16), OPAL_ACID); shot_add(x, y, sub+16, SP(16), OPAL_ACID); }
  } else {
    if (boss_st == 1) { boss_st = 2; cnt = 0; sfx(SFX_ROAR); shake = 12; boss_t = 255; say("CORE EXPOSED!"); }
    if (!(boss_t % (rage ? 6 : 8))) { sub = (sub+(rage ? 5 : 3)) & 31; shot_add(x, y, sub, SP(20), OPAL_ACID); shot_add(x, y, sub+16, SP(20), OPAL_ACID); if (rage) shot_add(x, y, sub+8, SP(20), OPAL_FIRE); }
    if (!--boss_t) { if (!cnt) { cnt = 1; boss_t = 90; } else { for (i = 0; i < 4; i++) pod_hp[i] = 70+lvl*6; boss_st = 1; boss_t = 1; sfx(SFX_ALARM); } }
  }
}
/* ---- 5. BROODMOTHER: stalks, leaps, lays */
static u8 air;
static void up_brood(void) {
  u8 x = (u8)(bx >> 8), y = (u8)(by >> 8), i;
  switch (boss_st) {
    case 0: if (!(frame & 7)) toward(px, py, SP(13)); bx += bvx; by += bvy; if (!(frame & 7)) anim ^= 1; air = 0;
      if (!((boss_t+20) % 45)) fan(x, y+12, aim(x, y+12), rage ? 5 : 3, 2, SP(22), OPAL_ACID);
      if (!--boss_t) { bvx = bvy = 0; sub = (sub+1) % 3; if (sub == 2) next(3, 50); else next(1, 26); } break;
    case 1: anim = 2; boss_flash = boss_t & 2; if (!--boss_t) { next(2, 44); i = angle_to(x, y, px, py); bvx = ((i16)px-x)*6; bvy = ((i16)py-y)*6; sfx(SFX_ROLL); } break;
    case 2: anim = 0; bx += bvx; by += bvy; air = (u8)(((u16)boss_t*(44-boss_t)) >> 3); if (!--boss_t) { air = 0; clampb(); x = (u8)(bx >> 8); y = (u8)(by >> 8); shake = 18; sfx(SFX_BOOM); ring(x, y, diff || rage ? 16 : 8, rnd() & 1, SP(18), OPAL_ACID); if (rage && cnt < 1 && (rnd() & 1)) { next(1, 18); cnt = 1; } else { next(0, 90+(rnd() & 63)); dz = diff ? 64 : 84; } } break;
    case 3: anim = 2; if (boss_t == 25) { if (n_en < 5) { enemy_spawn(E_POD, x < 100 ? x+40 : x-40, y > 160 ? y-20 : y+20, 20); if (rage) enemy_spawn(E_POD, x < 128 ? x+60 : x-60, y, 20); } else fan(x, y, aim(x, y), 7, 2, SP(20), OPAL_ACID); sfx(SFX_ROAR); } if (!--boss_t) next(0, 100); break;
  }
  clampb(); setp(0, (u8)(bx >> 8), (u8)(by >> 8), 18, air > 6 ? 0 : 7);
}
/* ---- 6. HIVE QUEEN, then THE SOURCE */
static void up_queen(void) {
  u8 x = (u8)(bx >> 8), y = (u8)(by >> 8), i, a, hx_, hy_;
  switch (boss_st) {
    case 0: toward(128+(sn32[(frames16 >> 3) & 31]), 66+(sn32[(frames16 >> 4) & 31] >> 3), 16+rage*4); anim = 0; if (!--boss_t) { sub = (sub+1) & 3; next(sub == 3 ? 3 : (sub & 1)+1, sub == 3 ? 64 : 80); } break;
    case 1: bvx = bvy = 0; anim = boss_t < 60 ? 2 : 1; if (boss_t < 60 && !(boss_t % (rage ? 9 : 14))) fan(x, y+18, aim(x, y+18)+(cnt++ & 1), rage ? 5 : 4, 3, SP(23), OPAL_ACID); if (!--boss_t) next(0, 80); break;
    case 2: bvx = bvy = 0; anim = 2; shake = 2; if (boss_t == 50) { sfx(SFX_ROAR); for (i = 0; i < 3 && n_en < 6; i++) enemy_spawn(E_GRUB, 56+i*72, 180, 30); if (rage && n_en < 7) enemy_spawn(E_POD, px < 128 ? 200 : 56, 150, 30); } if (boss_t < 40 && !(boss_t & 7)) { ring(x, y+10, 8, cnt, SP(16), OPAL_FIRE); cnt += 2; } if (!--boss_t) next(0, 90); break;
    case 3: anim = 2; if (boss_t > 40) { bvx = bvy = 0; boss_flash = boss_t & 2; } else if (boss_t == 40) { ang = aim(x, y); bvx = velx(ang, SP(60)); bvy = vely(ang, SP(60)); sfx(SFX_ROAR); } else if (boss_t < 12) { bvx = bvx >> 1; bvy = bvy >> 1; } if (!--boss_t) { next(0, 70); dz = diff ? 70 : 90; } break;
  }
  bx += bvx; by += bvy; clampb(); x = (u8)(bx >> 8); y = (u8)(by >> 8); setp(0, x, y, 17, 7);
  for (i = 0; i < 2; i++) {               /* claws hang beside the head and take turns slamming */
    hx_ = i ? (x > 200 ? 236 : x+36) : (x < 60 ? 24 : x-36); hy_ = y+6;
    switch (cs_[i]) {
      case 0: a = 4; if (cx_[i] < hx_) cx_[i] += (u8)(hx_-cx_[i]) > a ? 3 : 1; else if (cx_[i] > hx_) cx_[i] -= (u8)(cx_[i]-hx_) > a ? 3 : 1; if (cy_[i] < hy_) cy_[i] += (u8)(hy_-cy_[i]) > a ? 3 : 1; else if (cy_[i] > hy_) cy_[i] -= (u8)(cy_[i]-hy_) > a ? 3 : 1;
        if (ct_[i]) ct_[i]--; else if (boss_st < 3) { cs_[i] = 1; ct_[i] = 30; } break;
      case 1: ctx_[i] = px; cty_[i] = py; cx_[i] += (ct_[i] & 2) ? 1 : -1; if (!--ct_[i]) { cs_[i] = 2; ct_[i] = 18; } break;
      case 2: a = 6; if (cx_[i] < ctx_[i]) cx_[i] += (u8)(ctx_[i]-cx_[i]) > a ? a : 1; else if (cx_[i] > ctx_[i]) cx_[i] -= (u8)(cx_[i]-ctx_[i]) > a ? a : 1; if (cy_[i] < cty_[i]) cy_[i] += (u8)(cty_[i]-cy_[i]) > a ? a : 1; else if (cy_[i] > cty_[i]) cy_[i] -= (u8)(cy_[i]-cty_[i]) > a ? a : 1;
        if (!--ct_[i]) { cs_[i] = 3; ct_[i] = 34; shake = 12; sfx(SFX_BOOM); if (rage || diff) ring(cx_[i], cy_[i], 8, 2, SP(17), OPAL_FIRE); } break;
      case 3: if (!--ct_[i]) { cs_[i] = 0; ct_[i] = (rage ? 60 : 110)+(rnd() & 63); } break;
    }
    setp(i+1, cx_[i], cy_[i], 9, 3); if (cs_[i] == 3) boss_open |= 2 << i;       /* a claw stuck in the floor */
  }
}
static void up_source(void) {
  u8 x = (u8)(bx >> 8), y = (u8)(by >> 8);
  toward(128+sn32[(frames16 >> 3) & 31], 112+(sn32[(frames16 >> 2) & 31] >> 1)+(sn32[(frames16 >> 3) & 31] >> 2), SP(20)); bx += bvx; by += bvy; clampb(); anim = (frame >> 4) & 1;
  boss_t--;
  switch (boss_st) {
    case 0: if (!(boss_t % (rage ? 6 : 8))) { sub = (sub+3) & 31; shot_add(x, y, sub, SP(20), OPAL_ACID); shot_add(x, y, sub+16, SP(20), OPAL_ACID); if (diff) shot_add(x, y, sub+8, SP(14), OPAL_FIRE); } if (!boss_t) next(1, 90); break;
    case 1: if (!(boss_t % 22)) { fan(x, y, aim(x, y), rage ? 7 : 5, 2, SP(26), OPAL_FIRE); } if (!boss_t) next(2, 70); break;
    case 2: if (boss_t == 40) { ring(x, y, 16, 0, SP(18), OPAL_ACID); if (n_en < 4) { enemy_spawn(E_GRUB, 48, 180, 30); enemy_spawn(E_GRUB, 208, 180, 30); } } if (boss_t == 15 && rage) ring(x, y, 16, 1, SP(22), OPAL_FIRE); if (!boss_t) { next(0, 150); dz = diff ? 70 : 90; } break;
  }
  setp(0, x, y, 14, 7);
}
void boss_update(void) BANKED {
  if (boss_flash) boss_flash--;
  tp = nearest_player((u8)(bx >> 8), (u8)(by >> 8)); px = p_px[tp]; py = p_py[tp];
  boss_open = 0;
  if (boss_st == 99) { die_step(); return; }
  if (dz) { if (--dz) { boss_open = 1; if (!(dz & 15)) fx_add(FX_SPARK, bp_x[0]-8+(dz & 16), bp_y[0]-12, 0); return; } shrug(); }
  switch (boss_id) {
    case 0: up_sentinel(); break; case 1: up_ravager(); break; case 2: up_worm(); break; case 3: up_orb(); break; case 4: up_brood(); break;
    case 5: if (phase) up_source(); else { if (!cx_[0]) { cx_[0] = 90; cx_[1] = 166; cy_[0] = cy_[1] = 80; ct_[0] = 80; ct_[1] = 140; cs_[0] = cs_[1] = 0; } up_queen(); } break;
  }
  if (boss_open) tip(TIP_OPEN, "IT'S STUCK! GO IN!");
  touch();
}
#define MS(set, f) (ms_##set+mof(mo_##set, f))
static u16 mof(const u16 *t, u8 f) { u16 v; copy_far(BANK_GFXBOSS, t+f, &v, 2); return v; }
void boss_draw(void) BANKED {
  u8 i, x = (u8)(bx >> 8)-camx, y = (u8)(by >> 8)-camy, a = boss_flash & 1 || boss_flash == 2 ? (OPAL_STEEL | A_BANK1) : BA, d, f;
  if (boss_st == 99 && (boss_t & 2)) return;
#define OPENED (frame & (dz && dz < 28 ? 2 : 8) ? (OPAL_FIRE | A_BANK1) : BA)
  if ((boss_open & 1) && !boss_flash && boss_id != 1) a = OPENED;
  switch (boss_id) {
    case 0: ms_draw(MS(sentinel, anim), x, y-2, BT, a); break;
    case 1: for (i = 0; i < 2; i++) if (hp2[i]) { d = ((a2[i]+2) >> 2) & 7; f = (d5[d] << 1)+((st2[i] < 3 && (frame & (st2[i] == 2 ? 4 : 8))) ? 1 : 0); a = boss_flash && fpart == i ? OPAL_STEEL | A_BANK1 : BA; if (st2[i] == 1 && (t2[i] & 2)) a = OPAL_STEEL | A_BANK1; if (st2[i] == 3 && !(boss_flash && fpart == i)) a = OPENED; ms_draw(MS(ravager, f), bp_x[i]-camx, bp_y[i]-camy-2, BT, a | (d > 4 ? A_FLIPX : 0)); } break;
    case 2: if (boss_st == 2) { if (frame & 4) { u8 *o = oam_p; if (OAM_LO < 152) { *o++ = y+8; *o++ = x; *o++ = S_BURROW_0; *o++ = OPAL_FIRE; *o++ = y+8; *o++ = x+8; *o++ = S_BURROW_0+2; *o = OPAL_FIRE; oam_p += 8; } } break; }
      d = ((ang+2) >> 2) & 7; if (bp_f[0]) ms_draw(MS(worm, d5[d]), bp_x[0]-camx, bp_y[0]-camy, BT, a | (d > 4 ? A_FLIPX : 0)); for (i = 1; i < 7; i++) if (bp_f[i]) ms_draw(MS(worm, 5+(i & 1)), bp_x[i]-camx, bp_y[i]-camy, BT, a); break;
    case 3: ms_draw(MS(orb, anim ? 1 : 0), x, y-2, BT, a); for (i = 0; i < 4; i++) if (bp_f[i+1]) ms_draw(MS(orb, 2+((frame >> 3) & 1)), bp_x[i+1]-camx, bp_y[i+1]-camy, BT, BA); break;
    case 4: if (air) { u8 *o = oam_p; *o++ = y+24; *o++ = x; *o++ = S_SHADOW; *o++ = OPAL_STEEL; *o++ = y+24; *o++ = x+8; *o++ = S_SHADOW+2; *o = OPAL_STEEL; oam_p += 8; } if ((u8)(y-air) > 200 && y < 128) break; ms_draw(MS(brood, anim), x, y-air, BT, a); break;
    case 5: if (phase) { ms_draw(MS(queen, 5+anim), x, y-2, BT, a); break; }
      ms_draw(MS(queen, anim), x, y-2, BT, a); for (i = 0; i < 2; i++) { ms_draw(MS(queen, cs_[i] == 3 ? 4 : 3), cx_[i]-camx, cy_[i]-camy-4, BT, (cs_[i] == 3 ? OPENED : BA) | (i ? A_FLIPX : 0)); if (cs_[i] == 1 && (frame & 4) && OAM_LO < 152) { u8 *o = oam_p; *o++ = ctx_[i] ? cty_[i]-camy+8 : 0; *o++ = ctx_[i]-camx; *o++ = S_SHADOW; *o++ = OPAL_FIRE; *o++ = cty_[i]-camy+8; *o++ = ctx_[i]-camx+8; *o++ = S_SHADOW+2; *o = OPAL_FIRE; oam_p += 8; } } break;
  }
}
