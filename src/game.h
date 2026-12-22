#ifndef GAME_H
#define GAME_H
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gb/isr.h>
#include <gb/hardware.h>
#include <stdint.h>
#include <string.h>
#include "gfx.h"
#include "names.h"
typedef uint8_t u8; typedef int8_t i8; typedef uint16_t u16; typedef int16_t i16; typedef uint32_t u32;

#define MAXE 12
#define MAXB 14
#define MAXS 20
#define MAXP 8
#define MAXF 8
#define MAXBP 8
#define NONE 255

/* VRAM layout: OBJ bank 0 = heroes + effects, OBJ bank 1 = enemies or boss, BG bank 0 = font/HUD, BG bank 1 = room */
#define A_FLIPX 0x20
#define A_FLIPY 0x40
#define A_BANK1 0x08
#define OPAL_P1 0
#define OPAL_P2 1
#define OPAL_E0 2
#define OPAL_E1 3
#define OPAL_E2 4
#define OPAL_FIRE 5
#define OPAL_ACID 6
#define OPAL_STEEL 7

/* ---- input */
extern u8 joy[2], joyp[2], me, coop, link_on;
extern const u8 dir_of_pad[16];
/* ---- timing / rng */
extern volatile u8 vbl_n; extern u8 frame, diff, area, gmode, lvl, stage; extern u16 rs, frames16;
#define MODE_CAMPAIGN 0
#define MODE_INFINITE 1
#define MODE_BOSSRUSH 2
/* ---- players */
#define PS_WALK 0
#define PS_ROLL 1
#define PS_DOWN 2
#define HUD_Y 127       /* the window starts one line early: an empty line above the text, one below */
#define PS_LUNGE 3
/* how a kill was made (or'ed into the owner byte): mixing them builds the chain faster */
#define HOW_GUN 0
#define HOW_KNIFE 0x10
#define HOW_BOOM 0x20
#define HOW_AIM 0x30
extern u16 p_x[2], p_y[2], p_ammo[2], p_ammomax[2], p_wammo[2], p_tags[2]; extern u32 p_score[2];
extern u8 p_on[2], p_st[2], p_t[2], p_face[2], p_ang[2], p_hp[2], p_hpmax[2], p_inv[2], p_cd[2], p_rcd[2], p_mcd[2], p_wpn[2], p_gren[2], p_grenmax[2];
extern u8 p_char[2], p_walk[2], p_tgt[2], p_fired[2], p_px[2], p_py[2], p_rdir[2], p_buf[2], p_ldir[2], p_lage[2], p_manual[2], p_up[2][5], p_flash[2], p_knx[2], p_kny[2], p_knt[2];
#define UP_HP 0
#define UP_SPD 1
#define UP_PWR 2
#define UP_AMMO 3
#define UP_GREN 4
extern u8 continues, conts_used, saved, saved_total, n_kills_lo; extern u16 kills;
/* ---- player bullets */
#define W_RIFLE 0
#define W_SHOT 1
#define W_FLAME 2
#define W_LASER 3
#define W_PLASMA 4
#define W_ROCKET 5
#define W_CHAIN 6
#define W_TRI 7
#define W_SMART 8
#define W_DISC 9
#define W_ARC 10
#define W_GREN 11
extern u16 b_x[MAXB], b_y[MAXB]; extern i16 b_vx[MAXB], b_vy[MAXB];
extern u8 b_t[MAXB], b_own[MAXB], b_dmg[MAXB], b_ang[MAXB], b_pc[MAXB];
/* fields the assembly loops walk sit 16 bytes apart in fixed pages */
typedef struct { u8 type[16], px[16], py[16], z[16], spr[16], att[16]; } bullet_page_t;
extern __at(0xD800) bullet_page_t bv;
#define b_type bv.type
#define b_px bv.px
#define b_py bv.py
#define b_z bv.z
#define b_spr bv.spr
#define b_att bv.att
typedef struct { u8 st[16], px[16], py[16]; } enemy_page_t;
extern __at(0xD900) enemy_page_t ev;
#define e_st ev.st
#define e_px ev.px
#define e_py ev.py
/* ---- enemies */
#define ES_FREE 0
#define ES_SPAWN 1
#define ES_ACT 2
extern u16 e_x[MAXE], e_y[MAXE]; extern i16 e_vx[MAXE], e_vy[MAXE];
extern u8 e_type[MAXE], e_hp[MAXE], e_dir[MAXE], e_ai[MAXE], e_t[MAXE], e_cd[MAXE], e_flash[MAXE], e_tp[MAXE], e_inv[MAXE], e_ang[MAXE], e_anim[MAXE], e_hid[MAXE], e_blk[MAXE];
/* e_stun = helpless frames. e_crip: 1 on its knees (finish it by hand), 2 got up again, enraged. e_low = hp where it drops */
extern u8 e_stun[MAXE], e_crip[MAXE], e_low[MAXE], e_go[MAXE], alpha;
extern u8 n_en, act[MAXE], n_act, e_base[N_ETYPES], e_pal[N_ETYPES];
extern const u8 e_rad[N_ETYPES];
/* ---- enemy shots */
typedef struct { u8 t, xl, x, yl, y; i16 vx, vy; u8 pal; } shot_t;      /* walked by assembly: keep the order and the size of 10 */
extern shot_t shots[MAXS];
/* ---- pickups */
#define PK_TAG 1
#define PK_AMMO 2
#define PK_MED 3
#define PK_GREN 4
#define PK_KEY 5
#define PK_WPN 6
extern u8 k_type[MAXP], k_x[MAXP], k_y[MAXP], k_v[MAXP]; extern u16 k_t[MAXP];
/* ---- effects */
#define FX_EXP 1
#define FX_GORE 2
#define FX_SPARK 3
#define FX_SLASH 4
#define FX_ARC 5
extern u8 f_type[MAXF], f_x[MAXF], f_y[MAXF], f_t[MAXF], f_a[MAXF];
/* ---- survivors */
extern u8 sv_st[2], sv_x[2], sv_y[2], sv_d[2], sv_t[2];
/* ---- boss: up to 8 round parts. bp_f: 1 = solid/hurts, 2 = takes damage, 4 = lock-on target */
extern u8 boss_on, boss_st, boss_t, bp_n, bp_x[MAXBP], bp_y[MAXBP], bp_r[MAXBP], bp_f[MAXBP], boss_flash, boss_open; extern u16 boss_hp, boss_max; extern u8 boss_id;
/* ---- room */
#define RF_SOLID 1
#define RF_SHOT 2
#define RF_HAZ 4
#define RF_CRATE 8
#define RF_BARREL 16
extern u8 room[224], rflag[224], rhp[224], camx, camy, shake, room_clear, doors_open, cur, room_kind, room_wave, room_waves, have_key, area_done, msg_t; extern char msg_b[21];
#define CELL(x, y) ((u8)(((y) & 0xF0) | ((x) >> 4)))
#define SOLID(x, y) (rflag[CELL(x, y)] & RF_SOLID)
extern u8 mt_t[N_MT*4], mt_a[N_MT*4];
#define RT_NONE 0
#define RT_START 1
#define RT_NORMAL 2
#define RT_KEY 3
#define RT_SURV 4
#define RT_SUPPLY 5
#define RT_NEST 6
#define RT_BOSS 7
extern u8 w_type[25], w_conn[25], w_flag[25]; extern u16 w_seed[25];
#define WF_SEEN 1
#define WF_CLEAR 2
#define WF_LOOT 4
/* ---- combat rhythm */
extern u8 ending, slow, slow_cd, hitstop, chain, chain_t, mult, last_how, tips, room_mod;
#define MOD_NONE 0
#define MOD_DARK 1
#define MOD_SWARM 2
#define MOD_ALPHA 3
#define MOD_GAS 4
#define TIP_CRIP 1
#define TIP_ARMOR 2
#define TIP_SLOW 4
#define TIP_BRUTE 8
#define TIP_OPEN 16
#define TIP_PLATE 32
/* background palette sets, swapped by the vblank handler */
#define PM_NORMAL 0
#define PM_SLOW 1
#define PM_DARK 2
#define PM_FLASH 3
extern u8 pal_mode, pal_req; extern u16 pal_alt[3][32];
void pal_set(u8 m) NONBANKED; void pal_prepare(void) NONBANKED;
void tip(u8 bit, const char *s) NONBANKED;
/* ---- saved data */
typedef struct { u8 magic[4]; u8 unlocked, manual, music, shakeoff, hard_done, true_done, best_wave, chr; u32 hi[3]; u16 best_rush; u8 sum; } save_t;
extern save_t sv;

/* ---- bank 0 helpers */
void set_bank_tiles(u8 bank, const u8 *src, u8 vbk, u16 vaddr, u16 n) NONBANKED;
void copy_far(u8 bank, const void *src, void *dst, u16 n) NONBANKED;
u8 peek_far(u8 bank, const u8 *src) NONBANKED;
u8 rnd(void) NONBANKED;
u8 rndn(u8 n) NONBANKED;     /* 0..n-1 */
u8 vrnd(void) NONBANKED;     /* visual-only randomness, never used by the simulation */
u8 angle_to(u8 x0, u8 y0, u8 x1, u8 y1) NONBANKED;
i16 velx(u8 a, u8 spd) NONBANKED;
i16 vely(u8 a, u8 spd) NONBANKED;
u8 dist_to(u8 x0, u8 y0, u8 x1, u8 y1) NONBANKED;
void fx_add(u8 ty, u8 x, u8 y, u8 a) NONBANKED;
void shot_add(u8 x, u8 y, u8 ang, u8 spd, u8 pal) NONBANKED;
void pick_add(u8 ty, u8 x, u8 y, u8 v) NONBANKED;
void frame_begin(void) NONBANKED;
void frame_end(void) NONBANKED;
void vsync_n(u8 n) NONBANKED;
void input_sync(void) NONBANKED;
void vq_put(u16 addr, u8 tile, u8 attr) NONBANKED;
void set_cell(u8 c, u8 mt) NONBANKED;
void say(const char *s) NONBANKED;
void ms_draw(const u8 *ms, u8 sx, u8 sy, u8 tile, u8 attr) NONBANKED;   /* boss metasprite from BANK_GFXBOSS */
void add_score(u8 p, u16 v) NONBANKED;
void fade_out(void) NONBANKED;
void fade_in(void) NONBANKED;
void pal_far(u8 bank, const u16 *src, u8 first, u8 n, u8 obj) NONBANKED;
void screen_off(void) NONBANKED; void screen_on(void) NONBANKED;
void save_store(void) NONBANKED; void save_load(void) NONBANKED;
u8 nearest_player(u8 x, u8 y) NONBANKED;
extern u16 pal_bg[32], pal_ob[32]; extern u8 *oam_p, black, playing, hud_dirty, hud_buf[40], accent_on, win_y;
extern u8 *oam_page;
#define OAM_LO ((u8)(u16)oam_p)
extern const i8 sn32[32];
extern const u8 area_types[7][8];

/* ---- link (bank 0) */
u8 link_connect(void) NONBANKED;   /* 1 = host, 2 = guest, 0 = cancelled */
u8 link_byte(u8 v) NONBANKED;      /* lockstep exchange of one byte, returns partner's */
void link_prime(void) NONBANKED;   /* start of the one-frame-late pad stream */
void link_stop(void) NONBANKED;
extern u8 link_lost;

/* ---- banked modules */
void players_reset(void) BANKED; void players_room(void) BANKED; void players_update(void) BANKED; void bullets_update(void) BANKED;
void boom(u8 x, u8 y, u8 r, u8 dmg, u8 own) BANKED; void hurt(u8 p, u8 dmg, u8 fx, u8 fy) BANKED; void draw_all(void) BANKED; void recalc(u8 p) BANKED;
void enemies_update(void) BANKED; void shots_update(void) BANKED; u8 enemy_spawn(u8 ty, u8 x, u8 y, u8 delay) BANKED; void enemy_hit(u8 i, u8 dmg, u8 own) BANKED; void enemies_clear(void) BANKED; void enemy_load(u8 bossroom) BANKED;
void boss_start(u8 id) BANKED; void boss_update(void) BANKED; void boss_draw(void) BANKED; void boss_hit(u8 part, u8 dmg, u8 own) BANKED;
void area_gen(void) BANKED; void room_enter(u8 from) BANKED; void room_update(void) BANKED; void cell_hit(u8 c, u8 dmg, u8 own) BANKED; void area_load(void) BANKED; void map_screen(void) BANKED; void pick_update(void) BANKED;
void hud_update(void) BANKED; void hud_init(void) BANKED;
u8 title_screen(void) BANKED; void shop_screen(void) BANKED; void brief_screen(void) BANKED; void ending_screen(u8 good) BANKED; u8 gameover_screen(void) BANKED; void tally_screen(void) BANKED; void intro_screen(void) BANKED; void link_error(void) BANKED;

/* ---- sound */
void snd_init(void) NONBANKED; void snd_isr(void) NONBANKED; void music(u8 n) NONBANKED; void sfx(u8 n) NONBANKED;
enum { MUS_NONE, MUS_TITLE, MUS_A, MUS_B, MUS_C, MUS_D, MUS_E, MUS_BOSS, MUS_FINAL, MUS_SHOP, MUS_END, MUS_OVER, MUS_CLEAR };
enum { SFX_NONE, SFX_RIFLE, SFX_SHOT, SFX_FLAME, SFX_LASER, SFX_PLASMA, SFX_ROCKET, SFX_SMART, SFX_DISC, SFX_ARC, SFX_BOOM, SFX_HIT, SFX_KILL, SFX_HURT, SFX_ROLL, SFX_KNIFE, SFX_PICK, SFX_TAG, SFX_WPN, SFX_DOOR, SFX_ALARM, SFX_ESHOT, SFX_MOVE, SFX_OK, SFX_NO, SFX_THROW, SFX_SAVE, SFX_ROAR, SFX_DRY, SFX_TINK, SFX_EXEC, SFX_SLOW, SFX_CRIP, SFX_CHAIN };
extern u8 snd_slow;
#endif
