/* HIVEBREAK - core: globals, frame loop, interrupts, helpers and the top level game flow (bank 0). */
#include "game.h"

u8 joy[2], joyp[2], me, coop, link_on, link_lost;
volatile u8 vbl_n; u8 frame, diff, area, gmode, lvl, stage; u16 rs = 0xACE1, frames16; static u16 vrs = 0x1234;
u16 p_x[2], p_y[2], p_ammo[2], p_ammomax[2], p_wammo[2], p_tags[2]; u32 p_score[2];
u8 p_on[2], p_st[2], p_t[2], p_face[2], p_ang[2], p_hp[2], p_hpmax[2], p_inv[2], p_cd[2], p_rcd[2], p_mcd[2], p_wpn[2], p_gren[2], p_grenmax[2];
u8 p_char[2], p_walk[2], p_tgt[2], p_fired[2], p_px[2], p_py[2], p_rdir[2], p_buf[2], p_ldir[2], p_lage[2], p_manual[2], p_up[2][5], p_flash[2], p_knx[2], p_kny[2], p_knt[2];
u8 continues, conts_used, saved, saved_total; u16 kills;
u16 b_x[MAXB], b_y[MAXB]; i16 b_vx[MAXB], b_vy[MAXB]; u8 b_t[MAXB], b_own[MAXB], b_dmg[MAXB], b_ang[MAXB], b_pc[MAXB];
u16 e_x[MAXE], e_y[MAXE]; i16 e_vx[MAXE], e_vy[MAXE];
u8 e_type[MAXE], e_hp[MAXE], e_dir[MAXE], e_ai[MAXE], e_t[MAXE], e_cd[MAXE], e_flash[MAXE], e_tp[MAXE], e_inv[MAXE], e_ang[MAXE], e_anim[MAXE], e_hid[MAXE], e_blk[MAXE];
u8 e_stun[MAXE], e_crip[MAXE], e_low[MAXE], e_go[MAXE], alpha;
u8 ending, slow, slow_cd, hitstop, chain, chain_t, mult = 1, last_how, tips, room_mod, pal_mode, pal_req; u16 pal_alt[3][32];
u8 n_en, act[MAXE], n_act, e_base[N_ETYPES], e_pal[N_ETYPES];
shot_t shots[MAXS]; __at(0xD800) bullet_page_t bv; __at(0xD900) enemy_page_t ev;
u8 k_type[MAXP], k_x[MAXP], k_y[MAXP], k_v[MAXP]; u16 k_t[MAXP];
u8 f_type[MAXF], f_x[MAXF], f_y[MAXF], f_t[MAXF], f_a[MAXF];
u8 sv_st[2], sv_x[2], sv_y[2], sv_d[2], sv_t[2];
u8 boss_on, boss_st, boss_t, bp_n, bp_x[MAXBP], bp_y[MAXBP], bp_r[MAXBP], bp_f[MAXBP], boss_flash, boss_open, boss_id; u16 boss_hp, boss_max;
u8 room[224], rflag[224], rhp[224], camx, camy, shake, room_clear, doors_open, cur, room_kind, room_wave, room_waves, have_key, area_done, msg_t; char msg_b[21];
u8 mt_t[N_MT*4], mt_a[N_MT*4];
u8 w_type[25], w_conn[25], w_flag[25]; u16 w_seed[25];
save_t sv;
u16 pal_bg[32], pal_ob[32]; u8 *oam_p, black, playing, hud_dirty, hud_buf[40], accent_on, win_y;
u8 *oam_page; static u8 n_scx, n_scy, vbl_last;
static u16 vq_a[64]; static u8 vq_t[64], vq_at[64]; static volatile u8 vq_r, vq_w;

const u8 dir_of_pad[16] = {  /* right 1, left 2, up 4, down 8 -> 0 S,1 SE,2 E,3 NE,4 N,5 NW,6 W,7 SW */
  NONE, 2, 6, NONE, 4, 3, 5, 4, 0, 1, 7, 0, NONE, 2, 6, NONE };
const i8 sn32[32] = { 0, 12, 24, 36, 45, 53, 59, 63, 64, 63, 59, 53, 45, 36, 24, 12, 0, -12, -24, -36, -45, -53, -59, -63, -64, -63, -59, -53, -45, -36, -24, -12 };
const u8 area_types[7][8] = {
  { E_GRUB, E_SKITTER, E_SPITTER, E_WASP, E_BRUTE, E_POD, NONE, NONE }, { E_GRUB, E_TROOPER, E_TURRET, E_BLOATER, E_SKITTER, E_POD, NONE, NONE },
  { E_TROOPER, E_WARRIOR, E_WASP, E_TURRET, E_BRUTE, E_POD, NONE, NONE }, { E_SKITTER, E_SPITTER, E_STALKER, E_BLOATER, E_WASP, E_POD, NONE, NONE },
  { E_TURRET, E_WARRIOR, E_TROOPER, E_BRUTE, E_GRUB, E_POD, NONE, NONE }, { E_POD, E_GRUB, E_WARRIOR, E_STALKER, E_SPITTER, E_WASP, NONE, NONE }, { E_POD, E_WARRIOR, E_STALKER, E_BRUTE, E_BLOATER, E_SPITTER, NONE, NONE } };
const u8 e_rad[N_ETYPES] = { 7, 8, 8, 8, 8, 9, 7, 8, 8, 12, 8 };

/* ------------------------------------------------------------------ interrupts */
u16 *pal_src;
static void vbl_isr(void) NONBANKED {
  u8 k, i, o;
  u8 old_vbk = VBK_REG;
  if (playing) {
    SCX_REG = n_scx; SCY_REG = n_scy; WY_REG = win_y;
    if (pal_req) {
      pal_req = 0;
      __asm
        ld hl, #_pal_src
        ld a, (hl+)
        ld h, (hl)
        ld l, a
        ld a, #0x80
        ldh (_BCPS_REG + 0), a
        ld c, #_BCPD_REG
        ld b, #32
      10$:
        ld a, (hl+)
        ldh (c), a
        ld a, (hl+)
        ldh (c), a
        dec b
        jr nz, 10$
      __endasm;
      goto done;
    }
    k = 6;
    while (vq_r != vq_w && k) {
      u8 *d = (u8 *)vq_a[vq_r];
      VBK_REG = 0; *d = vq_t[vq_r]; VBK_REG = 1; *d = vq_at[vq_r];
      vq_r = (vq_r+1) & 63; k--;
    }
    if ((hud_dirty & 3) && k > 2) {
      u8 *s = hud_buf, *d = (u8 *)0x9C00;
      VBK_REG = 0;
      if (hud_dirty & 1) { hud_dirty &= ~1; } else { hud_dirty &= ~2; s += 20; d = (u8 *)0x9C20; }
      for (i = 20; i; i--) *d++ = *s++;
    } else if (accent_on && !pal_mode && !(vbl_n & 7)) {      /* glowing fluids: rotate the accent palette */
      o = (vbl_n >> 3) & 3; if (o == 3) o = 1;
      BCPS_REG = 0x80 | (3*8+2);
      for (i = 0; i < 3; i++) { u16 c = pal_bg[13+((i+o) % 3)]; BCPD_REG = (u8)c; BCPD_REG = c >> 8; }
    }
  }
done:
  VBK_REG = old_vbk;
  vbl_n++;
  if (link_on) enable_interrupts();       /* the cable must not wait for the band */
  snd_isr();
}

/* ------------------------------------------------------------------ helpers */
void set_bank_tiles(u8 bank, const u8 *src, u8 vbk, u16 vaddr, u16 n) NONBANKED {
  u8 old = _current_bank; SWITCH_ROM(bank); VBK_REG = vbk;
  vmemcpy((u8 *)vaddr, src, n);
  VBK_REG = 0; SWITCH_ROM(old);
}
void copy_far(u8 bank, const void *src, void *dst, u16 n) NONBANKED { u8 old = _current_bank; SWITCH_ROM(bank); memcpy(dst, src, n); SWITCH_ROM(old); }
u8 peek_far(u8 bank, const u8 *src) NONBANKED { u8 old = _current_bank, v; SWITCH_ROM(bank); v = *src; SWITCH_ROM(old); return v; }
u8 rnd(void) NONBANKED { rs ^= rs << 7; rs ^= rs >> 9; rs ^= rs << 8; return (u8)rs; }
u8 vrnd(void) NONBANKED { vrs ^= vrs << 7; vrs ^= vrs >> 9; vrs ^= vrs << 8; return (u8)vrs; }
u8 rndn(u8 n) NONBANKED { return (u8)(((u16)rnd()*n) >> 8); }
u8 angle_to(u8 x0, u8 y0, u8 x1, u8 y1) NONBANKED {
  u8 ax, ay, sx = 0, sy = 0, m, M, r; u16 q;
  if (x1 >= x0) ax = x1-x0; else { ax = x0-x1; sx = 1; }
  if (y1 >= y0) ay = y1-y0; else { ay = y0-y1; sy = 1; }
  if (ax <= ay) { m = ax; M = ay; } else { m = ay; M = ax; }
  q = (u16)m << 1; q += q << 2;               /* m*10 */
  if (q <= M) r = 0; else if (q <= (u16)M*3) r = 1; else if (((u16)m << 1) <= M+(M >> 4)) r = 2; else if (((u16)m << 2)+m <= ((u16)M << 2)) r = 3; else r = 4;
  if (ax > ay) r = 8-r;
  if (sy) r = 16-r;
  if (sx) r = (32-r) & 31;
  return r;
}
i16 velx(u8 a, u8 spd) NONBANKED { return ((i16)sn32[a]*(i16)spd) >> 2; }
i16 vely(u8 a, u8 spd) NONBANKED { return ((i16)sn32[(a+8) & 31]*(i16)spd) >> 2; }
u8 dist_to(u8 x0, u8 y0, u8 x1, u8 y1) NONBANKED {
  u8 a = x1 > x0 ? x1-x0 : x0-x1, b = y1 > y0 ? y1-y0 : y0-y1; u8 r;
  if (a > b) r = a+(b >> 1); else { r = b+(a >> 1); if (r < b) r = 255; return r; }
  return r < a ? 255 : r;
}
u8 nearest_player(u8 x, u8 y) NONBANKED {
  if (!coop) return 0;
  if (p_st[0] == PS_DOWN) return 1;
  if (p_st[1] == PS_DOWN) return 0;
  return dist_to(x, y, p_px[1], p_py[1]) < dist_to(x, y, p_px[0], p_py[0]);
}
void fx_add(u8 ty, u8 x, u8 y, u8 a) NONBANKED {
  u8 i, b = 0, m = 255;
  for (i = 0; i < MAXF; i++) { if (!f_type[i]) { b = i; break; } if (f_t[i] < m) { m = f_t[i]; b = i; } }
  f_type[b] = ty; f_x[b] = x; f_y[b] = y; f_a[b] = a; f_t[b] = ty == FX_EXP ? 16 : ty == FX_SPARK ? 8 : ty == FX_SLASH ? 8 : ty == FX_ARC ? 7 : 12;
}
void shot_add(u8 x, u8 y, u8 ang, u8 spd, u8 pal) NONBANKED {
  u8 i; shot_t *s = shots; ang &= 31;
  for (i = MAXS; i; i--, s++) if (!s->t) { s->xl = s->yl = 0; s->x = x; s->y = y; s->vx = velx(ang, spd); s->vy = vely(ang, spd); s->t = 220; s->pal = pal; return; }
}
void pick_add(u8 ty, u8 x, u8 y, u8 v) NONBANKED {
  u8 i, b = NONE;
  for (i = 0; i < MAXP; i++) if (!k_type[i]) { b = i; break; }
  if (b == NONE) { if (ty == PK_TAG) return; for (i = 0; i < MAXP; i++) if (k_type[i] == PK_TAG) { b = i; break; } if (b == NONE) b = 0; if (k_type[b] == PK_KEY) b = 1; }
  if (x < 24) x = 24; if (x > 232) x = 232; if (y < 40) y = 40; if (y > 200) y = 200;
  k_type[b] = ty; k_x[b] = x; k_y[b] = y; k_v[b] = v; k_t[b] = ty == PK_KEY ? 0xFFFF : ty == PK_TAG ? 480 : 720;
}
void vq_put(u16 addr, u8 tile, u8 attr) NONBANKED {
  u8 n = (vq_w+1) & 63; while (n == vq_r) ;     /* full: the ISR drains six per frame */
  vq_a[vq_w] = addr; vq_t[vq_w] = tile; vq_at[vq_w] = attr; vq_w = n;
}
void set_cell(u8 c, u8 mt) NONBANKED {          /* change one 16x16 block of the live room */
  u16 a = 0x9800+((u16)(c & 0xF0) << 2)+((c & 15) << 1); u8 *t = mt_t+((u16)mt << 2), *p = mt_a+((u16)mt << 2);
  room[c] = mt;
  vq_put(a, t[0], p[0]); vq_put(a+1, t[1], p[1]); vq_put(a+32, t[2], p[2]); vq_put(a+33, t[3], p[3]);
}
void say(const char *s) NONBANKED { u8 i; for (i = 0; i < 20 && *s; i++) msg_b[i] = *s++; for (; i < 20; i++) msg_b[i] = ' '; msg_t = 130; hud_dirty |= 128; }
void ms_draw(const u8 *ms, u8 sx, u8 sy, u8 tile, u8 attr) NONBANKED {
  u8 old = _current_bank, dy, dx, *o = oam_p; SWITCH_ROM(BANK_GFXBOSS);
  sx += 8; sy += 16;
  while ((dy = *ms++) != 128) {
    dx = *ms++; dx = (attr & A_FLIPX) ? sx-dx-8 : sx+dx; dy += sy;
    if ((u8)(dx-1) < 167 && (u8)(dy-1) < 143 && (u8)(u16)o < 160) { *o++ = dy; *o++ = dx; *o++ = tile+*ms; *o++ = attr; }
    ms++;
  }
  oam_p = o; SWITCH_ROM(old);
}
void add_score(u8 p, u16 v) NONBANKED { p_score[p] += v; }      /* the HUD counter rolls after it on its own */
void tip(u8 bit, const char *s) NONBANKED { if (!(tips & bit)) { tips |= bit; say(s); } }
/* ---- lighting: three alternative background palette sets derived from the room's own */
void pal_prepare(void) NONBANKED {
  u8 i, p; u16 c, h;
  for (i = 0; i < 32; i++) {
    c = pal_bg[i]; h = (c >> 1) & 0x3DEF; p = i >> 2;
    if (p == 7) { pal_alt[0][i] = pal_alt[1][i] = pal_alt[2][i] = c; continue; }
    pal_alt[0][i] = (h & 0x7FE0) | ((h & 31) >> 1) | 0x1400;                       /* adrenaline: cold and dim */
    pal_alt[1][i] = p == 3 || p == 5 ? h : ((c >> 3) & 0x0C63);                     /* power out: only fluids and door lamps glow */
    pal_alt[2][i] = h;                                                             /* lit by a muzzle flash */
  }
}
void pal_set(u8 m) NONBANKED { if (m == pal_mode) return; pal_mode = m; __critical { pal_src = m ? pal_alt[m-1] : pal_bg; pal_req = 1; } }

/* ------------------------------------------------------------------ palettes */
void pal_far(u8 bank, const u16 *src, u8 first, u8 n, u8 obj) NONBANKED { copy_far(bank, src, (obj ? pal_ob : pal_bg)+((u16)first << 2), (u16)n << 3); }
static u16 dim(u16 c, u8 k) { u8 r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31; r = (r*k) >> 3; g = (g*k) >> 3; b = (b*k) >> 3; return r | ((u16)g << 5) | ((u16)b << 10); }
static void pal_apply(u8 k) {
  static u16 tmp[32]; u8 i;
  for (i = 0; i < 32; i++) tmp[i] = k == 8 ? pal_bg[i] : dim(pal_bg[i], k);
  vsync_n(1); set_bkg_palette(0, 8, tmp);
  for (i = 0; i < 32; i++) tmp[i] = k == 8 ? pal_ob[i] : dim(pal_ob[i], k);
  vsync_n(1); set_sprite_palette(0, 8, tmp);
}
void fade_out(void) NONBANKED { u8 k, a = accent_on; accent_on = 0; if (!black) for (k = 7; k != 255; k--) pal_apply(k); black = 1; accent_on = a; }
void fade_in(void) NONBANKED { u8 k, a = accent_on; accent_on = 0; for (k = 1; k <= 8; k++) pal_apply(k); black = 0; accent_on = a; }

/* ------------------------------------------------------------------ frame pacing */
void vsync_n(u8 n) NONBANKED {
  while (n--) {
    __asm
    1$: di
        ld a, (_vbl_n)
        ld hl, #_vbl_last
        cp a, (hl)
        jr nz, 2$
        ei
        halt
        nop
        jr 1$
    2$: ei
        ld (hl), a
    __endasm;
  }
}
void frame_begin(void) NONBANKED { oam_p = oam_page; }
void frame_end(void) NONBANKED {
  u8 *p = oam_p; i8 dx = 0, dy = 0;
  while ((u8)(u16)p < 160) { *p = 0; p += 4; }
  if (shake) { shake--; if (!sv.shakeoff) { dx = (vrnd() & 3)-1; dy = (vrnd() & 3)-1; } }
  p = oam_page;
  __critical { _shadow_OAM_base = (u8)((u16)p >> 8); n_scx = camx+dx; n_scy = camy+dy; }
  oam_page = (u8 *)((u16)p ^ 0x0100);
  vsync_n(1);
}
void screen_off(void) NONBANKED { fade_out(); playing = 0; accent_on = 0; HIDE_WIN; memset((void *)0xC000, 0, 160); memset((void *)0xC100, 0, 160); vsync_n(2); SCX_REG = 0; SCY_REG = 0; }
void screen_on(void) NONBANKED { fade_in(); }

static u8 link_pads(u8 *mine);
void input_sync(void) NONBANKED {
  u8 j = joypad(), o = 0, i;
  if (link_on) o = link_pads(&j);
  i = me; joyp[i] = j & ~joy[i]; joy[i] = j; i ^= 1; joyp[i] = o & ~joy[i]; joy[i] = o;
  frame++; frames16++;
}

/* ------------------------------------------------------------------ battery save */
static u8 save_sum(void) { u8 *p = (u8 *)&sv, s = 0x5A, i; for (i = 0; i < sizeof(save_t)-1; i++) s = (s << 1 | s >> 7) ^ p[i]; return s; }
void save_store(void) NONBANKED { sv.sum = save_sum(); ENABLE_RAM; SWITCH_RAM(0); memcpy((void *)0xA000, &sv, sizeof(save_t)); DISABLE_RAM; }
void save_load(void) NONBANKED {
  ENABLE_RAM; SWITCH_RAM(0); memcpy(&sv, (void *)0xA000, sizeof(save_t)); DISABLE_RAM;
  if (sv.magic[0] != 'H' || sv.magic[1] != 'B' || sv.magic[2] != 'K' || sv.magic[3] != '1' || sv.sum != save_sum()) {
    memset(&sv, 0, sizeof(save_t)); sv.magic[0] = 'H'; sv.magic[1] = 'B'; sv.magic[2] = 'K'; sv.magic[3] = '1'; sv.music = 1; save_store();
  }
}

/* ------------------------------------------------------------------ link cable
   Two streams of 2-bit pieces run in the background, one each way, driven by interrupts. A byte is LLNNCCCC: L = running
   label mod 4, N = the piece, C = check bits (any two valid bytes differ in at least 4 bits). A transfer is simultaneous, so
   when both sides offer the same label both have each other's piece and move on. The host waits 1.3 ms after each byte, which
   is longer than the guest is ever busy with interrupts off, so the guest is always armed in time. */
static volatile u8 tq[32], tq_w, tq_r, rq[32], rq_w, rq_r;
static volatile u8 lk_label, lk_has, lk_cur, lk_prev, lk_sent, lk_busy, lk_behind; volatile u8 lk_bad, lk_why; static u8 lk_host, lk_mine, lk_hash, lk_hn;
static const u8 lk_code[16] = { 0x0F, 0x11, 0x28, 0x36, 0x44, 0x5A, 0x63, 0x7D, 0x82, 0x9C, 0xA5, 0xBB, 0xC9, 0xD7, 0xEE, 0xF0 };
#define LK_GAP 86
#define lk_enc(l, n) lk_code[(u8)((l) << 2) | (n)]
static void sio_isr(void) NONBANKED {
  u8 v = SB_REG, l = v >> 4, n = l & 3;
  if (lk_host) TIMA_REG = LK_GAP;
  if (lk_code[l] == v) {
    l >>= 2;
    if (l == lk_label) {
      if (lk_has && lk_sent == l) { rq[rq_w] = n; rq_w = (rq_w+1) & 31; lk_label = (l+1) & 3; lk_has = 0; lk_prev = lk_cur; lk_behind = 0; }
    } else if (((l+1) & 3) == lk_label) lk_behind++;          /* it has nothing new yet - or it missed my last piece */
  } else { lk_bad++; if (!lk_host) { SC_REG = 0; for (n = 200; n; n--) ; } }      /* joined in the middle of a byte: let it pass, then line up again */
  if (!lk_has && tq_r != tq_w) { lk_cur = lk_enc(lk_label, tq[tq_r]); tq_r = (tq_r+1) & 31; lk_has = 1; }
  if ((lk_behind & 3) == 3) { SB_REG = lk_prev; lk_sent = lk_prev >> 6; lk_behind++; } else { SB_REG = lk_cur; lk_sent = lk_cur >> 6; }
  if (lk_host) lk_busy = 0; else SC_REG = 0x80;
}
static void tim_isr(void) NONBANKED { if (!lk_busy && (lk_has || tq_r != tq_w)) { lk_busy = 1; SC_REG = 0x81; } }
static void lk_push(u8 v) { u8 i; for (i = 4; i; i--) { tq[tq_w] = v & 3; tq_w = (tq_w+1) & 31; v >>= 2; } }
static u8 lk_pop(void) {
  u8 t0 = vbl_n, v = 0, i;
  while (((rq_w-rq_r) & 31) < 4) if (link_lost || (u8)(vbl_n-t0) > 200) { link_lost = 1; return 0; }
  for (i = 4; i; i--) { v = (v >> 2) | (rq[rq_r] << 6); rq_r = (rq_r+1) & 31; }
  return v;
}
u8 link_byte(u8 v) NONBANKED { if (link_lost) return 0; lk_push(v); return lk_pop(); }      /* both sides at once, only before link_prime() */
void link_prime(void) NONBANKED { lk_mine = 0; lk_hn = 0; lk_push(0); }     /* from here on the pads arrive one frame late on both consoles, so nobody waits */
void link_stop(void) NONBANKED { set_interrupts(VBL_IFLAG); TAC_REG = 0; SC_REG = 0; link_on = 0; coop = 0; me = 0; if (link_lost) lk_why = link_lost; link_lost = 0; }
u8 link_connect(void) NONBANKED {
  /* both wait as guests; whoever presses A first becomes the host and starts clocking */
  u8 v, ok = 0, j; u16 seed;
  link_lost = 0; lk_host = 0; SB_REG = 0x9C; SC_REG = 0x80; set_interrupts(VBL_IFLAG);
  for (;;) {
    vsync_n(1); j = joypad();
    if (j & J_B) { SC_REG = 0; return 0; }
    if (!(SC_REG & 0x80)) { v = SB_REG; if (v == 0x9D) { me = 1; break; } SB_REG = 0x9C; SC_REG = 0x80; }
    if (j & J_A) {
      SB_REG = 0x9D; SC_REG = 0x81; vsync_n(1);
      if (SB_REG == 0x9C) { me = 0; lk_host = 1; break; }
      SB_REG = 0x9C; SC_REG = 0x80;
    }
  }
  tq_w = tq_r = rq_w = rq_r = 0; lk_label = 0; lk_has = lk_busy = lk_behind = 0; lk_cur = lk_prev = lk_enc(3, 0); lk_sent = 3; SB_REG = lk_cur; IF_REG &= ~(SIO_IFLAG | TIM_IFLAG);
  if (lk_host) { SC_REG = 0; vsync_n(12); TMA_REG = LK_GAP; TIMA_REG = LK_GAP; TAC_REG = 0x06; set_interrupts(VBL_IFLAG | SIO_IFLAG | TIM_IFLAG); }
  else { SC_REG = 0x80; set_interrupts(VBL_IFLAG | SIO_IFLAG); }
  seed = rs ^ ((u16)DIV_REG << 8) ^ vrs; if (!seed) seed = 1;
  link_on = 1; coop = 1;
  ok = link_byte(0xB9);                       /* version check */
  v = link_byte((u8)seed); if (!lk_host) seed = v; v = link_byte(seed >> 8); if (!lk_host) seed = (seed & 255) | ((u16)v << 8);
  if (link_lost || ok != 0xB9) { link_stop(); return 0; }
  rs = seed; frame = 0; frames16 = 0; joy[0] = joy[1] = 0;
  return lk_host ? 1 : 2;
}

static u8 link_pads(u8 *mine) {      /* send my pad for the next frame, return the partner's for this one */
  u8 o, j = *mine;
  if (link_lost) { *mine = 0; return 0; }
  lk_push(j); o = lk_pop(); *mine = lk_mine; lk_mine = j;
  lk_hn = (lk_hn+1) & 31;          /* are we still playing the same game? The answer to my hash comes right behind the next pad */
  if (lk_hn == 1) { lk_hash = (u8)rs ^ p_px[0] ^ p_py[1]; lk_push(lk_hash); } else if (lk_hn == 2 && lk_pop() != lk_hash) link_lost = 2;
  if (link_lost) { *mine = 0; return 0; }
  return o;
}

/* ------------------------------------------------------------------ playing one area / room stream */
static u8 play_area(void) {       /* 1 = cleared, 0 = everyone down, 2 = quit */
  area_done = 0;
  room_enter(NONE);
  for (;;) {
    frame_begin();
    input_sync();
    if (link_lost) return 2;
    if ((joyp[0] | joyp[1]) & J_START) { map_screen(); if (area_done == 9) return 2; continue; }
    if (hitstop) hitstop--;
    else {
      players_update(); bullets_update();
      if (slow) { if (--slow) { if (slow % 3) goto world_done; } else { slow_cd = diff ? 250 : 180; snd_slow = 0; pal_set(room_mod == MOD_DARK ? PM_DARK : PM_NORMAL); } } else if (slow_cd) slow_cd--;
      enemies_update(); shots_update(); if (boss_on) boss_update();
world_done:
      if (chain_t && n_en && !slow && !--chain_t) { if (chain > 5) { chain -= 5; chain_t = 70; } else chain = 0; mult = 1+chain/5; hud_dirty |= 128; }
      pick_update(); room_update();
    }
    if (area_done == 1) return 1;
    draw_all(); hud_update();
    frame_end();
    if (p_st[0] == PS_DOWN && (!coop || p_st[1] == PS_DOWN) && p_t[0] == 0 && (!coop || p_t[1] == 0)) return 0;
  }
}
static const u8 area_music[7] = { MUS_A, MUS_B, MUS_A, MUS_C, MUS_D, MUS_E, MUS_E };
static void run_campaign(void) {
  u8 r;
  if (gmode == MODE_CAMPAIGN) intro_screen();
  for (;;) {
    if (gmode == MODE_CAMPAIGN) brief_screen();
    if (link_lost) return;
    area_load(); area_gen(); music(area_music[area]);
again:
    r = play_area();
    if (r == 2) return;
    if (r == 0) {
      if (gmode == MODE_INFINITE) { gameover_screen(); return; }
      if (!gameover_screen()) return;
      players_room(); area_load(); music(area_music[area]); goto again;
    }
    if (gmode == MODE_INFINITE) { gameover_screen(); return; }
    area++;
    if (area == 7) { ending_screen(gmode == MODE_CAMPAIGN && !conts_used && saved >= 13); return; }
    if (gmode == MODE_CAMPAIGN) { tally_screen(); shop_screen(); if (link_lost) return; } else players_room();
  }
}

void main(void) {
  u8 r;
  if (_cpu != CGB_TYPE) { disable_interrupts(); while (1) ; }
  cpu_fast(); DISPLAY_OFF;
  oam_page = (u8 *)0xC100; oam_p = oam_page; memset((void *)0xC000, 0, 160); memset((void *)0xC100, 0, 160);
  black = 1; vbl_last = 0; win_y = HUD_Y;
  __critical { add_VBL(vbl_isr); add_SIO(sio_isr); add_TIM(tim_isr); }
  { u8 i; BCPS_REG = 0x80; OCPS_REG = 0x80; for (i = 0; i < 64; i++) { BCPD_REG = 0; OCPD_REG = 0; } }     /* boot to black */
  snd_init(); save_load();
  LCDC_REG = LCDCF_ON | LCDCF_BGON | LCDCF_OBJON | LCDCF_OBJ16 | LCDCF_WIN9C00 | LCDCF_BG9800 | LCDCF_BG8800;
  WX_REG = 7; WY_REG = 144;
  set_interrupts(VBL_IFLAG); enable_interrupts();
  set_bank_tiles(BANK_GFXCOMMON, gfx_font, 0, 0x9000, sizeof(gfx_font));
  for (;;) {
    link_stop();
    r = title_screen();         /* sets gmode, diff, area, characters */
    run_campaign();
    if (link_lost) { link_error(); }
    music(MUS_NONE); screen_off();
  }
}
