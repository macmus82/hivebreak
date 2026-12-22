/* All sprite drawing (shadow OAM), camera. */
#pragma bank 8
#include "game.h"
static const u8 d5[8] = { 0, 1, 2, 3, 4, 3, 2, 1 };
extern u8 a_steer[2], plas_t;
static u8 seen;
static void s8(u8 sx, u8 sy, u8 t, u8 a) __naked {      /* one 8x16 sprite, OAM coordinates */
  sx; sy; t; a;
  __asm
    pop hl
    pop bc
    push hl
    ld d, a
    ld hl, #_oam_p
    ld a, (hl+)
    ld h, (hl)
    ld l, a
    cp a, #160
    ret nc
    ld a, e
    ld (hl+), a
    ld a, d
    ld (hl+), a
    ld a, c
    ld (hl+), a
    ld (hl), b
    inc l
    ld a, l
    ld (_oam_p), a
    ret
  __endasm;
}
static void s16(u8 sx, u8 sy, u8 t, u8 a) __naked {     /* 16x16 = two of them, swapped when a has FLIPX */
  sx; sy; t; a;
  __asm
    pop hl
    pop bc
    push hl
    ld d, a
    ld hl, #_oam_p
    ld a, (hl+)
    ld h, (hl)
    ld l, a
    cp a, #157
    ret nc
    bit 5, b
    jr z, 1$
    inc c
    inc c
  1$:
    ld a, e
    ld (hl+), a
    ld a, d
    ld (hl+), a
    ld a, c
    ld (hl+), a
    ld a, b
    ld (hl+), a
    ld a, e
    ld (hl+), a
    ld a, d
    add a, #8
    ld (hl+), a
    ld a, c
    bit 5, b
    jr z, 2$
    sub a, #4
  2$:
    add a, #2
    ld (hl+), a
    ld (hl), b
    inc l
    ld a, l
    ld (_oam_p), a
    ret
  __endasm;
}
static void draw_shots(void) __naked {      /* hostile shots: always visible, so they come first */
  __asm
    ld a, (_oam_p)
    ld e, a
    ld a, (_oam_p + 1)
    ld d, a
    ld hl, #_shots
    ld b, #20
  1$:
    ld a, (hl)
    or a, a
    jr z, 7$
    ld c, a
    push hl
    inc hl
    inc hl
    ld a, (_camx)
    cpl
    inc a
    add a, (hl)
    add a, #8
    cp a, #176
    jr nc, 6$
    sub a, #4
    inc e
    ld (de), a
    dec e
    inc hl
    inc hl
    ld a, (_camy)
    cpl
    inc a
    add a, (hl)
    add a, #8
    cp a, #144
    jr nc, 6$
    ld (de), a
    inc e
    inc e
    ld a, #S_ORB_0
    bit 2, c
    jr nz, 3$
    ld a, #S_ORB_1
  3$:
    ld (de), a
    inc e
    ld a, l
    add a, #5
    ld l, a
    jr nc, 4$
    inc h
  4$:
    ld a, (hl)
    ld (de), a
    inc e
    ld a, e
    cp a, #157
    jr c, 6$
    pop hl
    jr 9$
  6$:
    pop hl
  7$:
    ld a, l
    add a, #10
    ld l, a
    jr nc, 8$
    inc h
  8$:
    dec b
    jr nz, 1$
  9$:
    ld a, e
    ld (_oam_p), a
    ret
  __endasm;
}
static void draw_bullets(void) __naked {    /* 8x16 player bullets out of the bullet page */
  __asm
    ld a, (_oam_p)
    ld e, a
    ld a, (_oam_p + 1)
    ld d, a
    ld hl, #0xD800
    ld b, #14
  1$:
    ld a, (hl)
    or a, a
    jr z, 7$
    cp a, #5
    jr z, 7$
    ld c, l
    ld a, l
    add a, #0x10
    ld l, a
    ld a, (_camx)
    cpl
    inc a
    add a, (hl)
    add a, #8
    cp a, #176
    jr nc, 6$
    sub a, #4
    inc e
    ld (de), a
    dec e
    ld a, l
    add a, #0x10
    ld l, a
    ld a, (_camy)
    cpl
    inc a
    add a, (hl)
    add a, #8
    cp a, #144
    jr nc, 6$
    ld (de), a
    ld a, l
    add a, #0x10
    ld l, a
    ld a, (hl)
    cp a, #60
    jr nc, 3$
    ld a, (de)
    sub a, (hl)
    ld (de), a
  3$:
    inc e
    inc e
    ld a, l
    add a, #0x10
    ld l, a
    ld a, (hl)
    ld (de), a
    inc e
    ld a, l
    add a, #0x10
    ld l, a
    ld a, (hl)
    ld (de), a
    inc e
    ld a, e
    cp a, #157
    jr nc, 9$
  6$:
    ld l, c
  7$:
    inc l
    dec b
    jr nz, 1$
  9$:
    ld a, e
    ld (_oam_p), a
    ret
  __endasm;
}
#define VIS(sx, sy) ((u8)((sx)+8) < 176 && (u8)((sy)+8) < 144)
static void draw_player(u8 p) {
  u8 sx = p_px[p]-camx, sy = p_py[p]-camy, b = p_char[p] ? PL_TILES : 0, f, a = p_char[p] ? OPAL_P2 : OPAL_P1, d;
  if (!VIS(sx, sy)) return;
  if (p_flash[p] & 2) a = OPAL_FIRE;
  if (p_st[p] == PS_DOWN) { s16(sx, sy+8, b+13*4, a); return; }
  if (p_st[p] == PS_ROLL) { d = p_rdir[p]; s16(sx, sy+8, b+(10+((p_t[p] >> 2) % 3))*4, a | (d > 4 ? A_FLIPX : 0)); return; }
  if (p_inv[p] && !p_flash[p] && (p_inv[p] & 4) && p_inv[p] > 12) return;
  d = p_face[p]; f = d5[d] << 1;
  if ((joy[p] & 15) || a_steer[p] == 1) { if (p_walk[p] & 8) f++; if ((d == 0 || d == 4) && (p_walk[p] & 16)) a |= A_FLIPX; }
  if (d > 4) a |= A_FLIPX;
  s16(sx, sy+8, b+(f << 2), a);
  if (p_fired[p] > 1 && p_fired[p] < 5) { d = p_ang[p]; s8(sx+4+(sn32[d] >> 2), sy+7+(sn32[(d+8) & 31] >> 2), S_SPARK_0, OPAL_FIRE); }
}
static void draw_enemy(u8 i) {
  u8 sx = e_px[i]-camx, sy = e_py[i]-camy, t = e_type[i], b, a, d;
  if (!VIS(sx, sy)) return;
  seen = 1;
  if (e_st[i] == ES_SPAWN) { s16(sx, sy+8, frame & 8 ? S_BURROW_0 : S_BURROW_1, (t == E_WASP ? OPAL_STEEL : OPAL_P2)); return; }
  if (e_hid[i] && (e_hid[i] == 2 ? (frame & 3) : 0)) return;
  b = e_base[t]; a = e_pal[t] | A_BANK1;
  if (e_flash[i]) a = OPAL_STEEL | A_BANK1;
  else if (e_crip[i] == 1) { if (frame & 8) a = OPAL_FIRE | A_BANK1; sy += (frame >> 2) & 1; if (e_stun[i] < 40 && (frame & 2)) a = OPAL_STEEL | A_BANK1; }
  else if (e_crip[i] == 2) a = OPAL_FIRE | A_BANK1;
  else if (i == alpha) a = ((frame >> 2) & 3)+OPAL_E2 | A_BANK1;
  d = e_dir[i];
  if (t == E_BRUTE) {
    b += ((d == 0 ? 0 : d == 4 ? 2 : 1)*2+e_anim[i])*12;
    if (sx < 4 || OAM_LO > 136) { s16(sx, sy+8, b+2, a); return; }
    if (d > 4) { a |= A_FLIPX; s8(sx-4, sy-4, b+4, a); s8(sx+4, sy-4, b+2, a); s8(sx+12, sy-4, b, a); s8(sx-4, sy+12, b+10, a); s8(sx+4, sy+12, b+8, a); s8(sx+12, sy+12, b+6, a); }
    else { s8(sx-4, sy-4, b, a); s8(sx+4, sy-4, b+2, a); s8(sx+12, sy-4, b+4, a); s8(sx-4, sy+12, b+6, a); s8(sx+4, sy+12, b+8, a); s8(sx+12, sy+12, b+10, a); }
    return;
  }
  if (t == E_POD) { s16(sx, sy+6, b+(e_anim[i] << 2), a); return; }
  if (d > 4) a |= A_FLIPX;
  s16(sx, sy+8-(t == E_STALKER ? e_blk[i] : 0), b+(((d5[d] << 1)+e_anim[i]) << 2), a);
}
static void draw_fx(void) {
  u8 i, sx, sy, t;
  for (i = 0; i < MAXF; i++) {
    if (!f_type[i]) continue;
    t = --f_t[i]; if (!t) { f_type[i] = 0; continue; }
    sx = f_x[i]-camx; sy = f_y[i]-camy; if (!VIS(sx, sy)) continue;
    switch (f_type[i]) {
      case FX_EXP: s16(sx, sy+8, S_EXP_0+((3-(t >> 2)) << 2), OPAL_FIRE); break;
      case FX_GORE: s16(sx, sy+8, t > 6 ? S_GORE_0 : S_GORE_1, f_a[i] ? f_a[i] : OPAL_ACID); break;
      case FX_SPARK: s8(sx+4, sy+8, t > 4 ? S_SPARK_0 : S_SPARK_1, OPAL_FIRE); break;
      case FX_SLASH: s16(sx, sy+8, S_SLASH, OPAL_STEEL | (f_a[i] > 16 ? A_FLIPX : 0) | ((f_a[i] > 8 && f_a[i] < 24) ? A_FLIPY : 0)); break;
      case FX_ARC: s8(sx+4, sy+8, t & 2 ? S_ARC_0 : S_ARC_1, t & 1 ? OPAL_STEEL : OPAL_P2); break;
    }
  }
}
/* nothing in view but something is still out there: an arrow on the edge of the screen leads to it */
static void stray(void) {
  u8 k, t, d, bd = 255, b = act[0]; i16 x, y; i8 h = 0, v = 0;
  for (k = 0; k < n_act; k++) { t = act[k]; d = dist_to(p_px[me], p_py[me], e_px[t], e_py[t]); if (d < bd) { bd = d; b = t; } }
  x = (i16)e_px[b]-camx; y = (i16)e_py[b]-camy;
  if (x < 8) { x = 8; h = -1; } else if (x > 152) { x = 152; h = 1; } if (y < 10) { y = 10; v = -1; } else if (y > 116) { y = 116; v = 1; }
  if (h) s8((u8)x+4, (u8)y+8, S_ARROW_H, OPAL_FIRE | (h < 0 ? A_FLIPX : 0)); else if (v) s8((u8)x+4, (u8)y+8, S_ARROW_V, OPAL_FIRE | (v > 0 ? A_FLIPY : 0));
}
static const u8 pk_spr[7] = { 0, S_TAG_0, S_AMMO, S_MED, S_GRENP, S_KEY, S_W_1 }, pk_pal[7] = { 0, OPAL_STEEL, OPAL_FIRE, OPAL_STEEL, OPAL_ACID, OPAL_FIRE, OPAL_P2 };
void draw_all(void) BANKED {
  u8 i, k, sx, sy, t, tx_, ty_, m = me; i16 v; static u8 rot;
  /* camera leads the aim a little, moves at most 3 px a frame, and follows the survivor if I am down */
  if (coop && p_st[m] == PS_DOWN) m ^= 1;
  t = p_face[m] << 2; v = (i16)p_px[m]-80+(sn32[t] >> 2); if (v < 0) v = 0; if (v > 96) v = 96; tx_ = v;
  v = (i16)p_py[m]-64+(sn32[(t+8) & 31] >> 2); if (v < 0) v = 0; if (v > 96) v = 96; ty_ = v;
  if (camx < tx_) { k = tx_-camx; camx += k > 16 ? 3 : k > 4 ? 2 : 1; } else if (camx > tx_) { k = camx-tx_; camx -= k > 16 ? 3 : k > 4 ? 2 : 1; }
  if (camy < ty_) { k = ty_-camy; camy += k > 16 ? 3 : k > 4 ? 2 : 1; } else if (camy > ty_) { k = camy-ty_; camy -= k > 16 ? 3 : k > 4 ? 2 : 1; }

  /* lock-on reticle first so it never drops out */
  t = p_tgt[me];
  i = 0; if (t < MAXE) { if (e_st[t] == ES_ACT && e_hid[t] != 2) { sx = e_px[t]; sy = e_py[t]; i = 1; } } else if (t < 0x48 && boss_on && (bp_f[t & 7] & 4)) { sx = bp_x[t & 7]; sy = bp_y[t & 7]; i = 1; }
  if (i && p_st[me] != PS_DOWN) { sx -= camx; sy -= camy; if (VIS(sx, sy)) { s8(sx-2, sy+8, S_RETICLE, OPAL_FIRE); s8(sx+10, sy+8, S_RETICLE, OPAL_FIRE | A_FLIPX); } }
  draw_player(me); if (coop) draw_player(me ^ 1);
  /* hostile shots next: they must always be visible */
  draw_shots();
  if (boss_on) boss_draw();
  draw_bullets();
  if (plas_t) { plas_t--; for (i = 0; i < MAXB; i++) if (b_type[i] == W_PLASMA+1) { sx = b_px[i]-camx; sy = b_py[i]-camy; if (VIS(sx, sy)) s16(sx, sy+8, b_spr[i], b_att[i]); } }     /* the only 16x16 round */
  /* rotate the enemy order every frame: past 10 per line they flicker evenly instead of vanishing */
  rot += 5; if (rot >= MAXE) rot -= MAXE; k = rot; seen = 0;
  for (i = 0; i < MAXE; i++) { if (e_st[k]) draw_enemy(k); if (++k == MAXE) k = 0; }
  if (!seen && n_act && !boss_on && (frame & 16)) stray();
  draw_fx();
  for (i = 0; i < 2; i++) if (sv_st[i] == 1) { sx = sv_x[i]-camx; sy = sv_y[i]-camy; if (VIS(sx, sy)) s16(sx, sy+8, frame & 8 ? S_SURV_0 : S_SURV_1, OPAL_FIRE); }
  for (i = 0; i < MAXP; i++) if (k_type[i]) {
    if (k_t[i] < 120 && (frame & 2)) continue;
    sx = k_x[i]-camx; sy = k_y[i]-camy; if (!VIS(sx, sy)) continue;
    t = k_type[i];
    if (t == PK_TAG) s8(sx+4, sy+8, frame & 16 ? S_TAG_0 : S_TAG_1, OPAL_STEEL);
    else if (t == PK_KEY) s8(sx+4, sy+7+((frame >> 3) & 1), S_KEY, OPAL_FIRE);
    else if (t == PK_WPN) s8(sx+4, sy+7+((frame >> 3) & 1), S_W_1+((k_v[i]-1) << 1), frame & 8 ? OPAL_P2 : OPAL_FIRE);
    else s16(sx, sy+8, pk_spr[t], pk_pal[t]);
  }
  /* arrows over open doors once the room is clear */
  if (doors_open && !boss_on && (frame & 16)) {
    t = w_conn[cur];
    if (t & 1) { sx = 128-camx; sy = 44-camy; if (VIS(sx, sy)) s8(sx+4, sy+8, S_ARROW_V, OPAL_STEEL); }
    if (t & 4) { sx = 128-camx; sy = 196-camy; if (VIS(sx, sy)) s8(sx+4, sy+8, S_ARROW_V, OPAL_STEEL | A_FLIPY); }
    if (t & 2) { sx = 228-camx; sy = 128-camy; if (VIS(sx, sy)) s8(sx+4, sy+8, S_ARROW_H, OPAL_STEEL); }
    if (t & 8) { sx = 28-camx; sy = 128-camy; if (VIS(sx, sy)) s8(sx+4, sy+8, S_ARROW_H, OPAL_STEEL | A_FLIPX); }
  }
}
