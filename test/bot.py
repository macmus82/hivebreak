"""A bot that plays HIVEBREAK through the joypad only (it reads RAM the way a player reads the screen)."""
import math, collections, random
from gb import *
DV = {'': (0, 0), 'd': (0, 1), 'dr': (.7, .7), 'r': (1, 0), 'ur': (.7, -.7), 'u': (0, -1), 'ul': (-.7, -.7), 'l': (-1, 0), 'dl': (-.7, .7)}
RT = dict(START=1, NORMAL=2, KEY=3, SURV=4, SUPPLY=5, NEST=6, BOSS=7)
class Bot:
    def __init__(b, g, p=0, skill=1.0, seed=1):
        b.g = g; b.p = p; b.skill = skill; b.rng = random.Random(seed); b.keys = ''; b.t = 0; b.roll = 0; b.stuck = 0; b.last = (0, 0); b.gren = 0; b.wig = 0
    def state(b):
        g = b.g; M = g.pb.memory; A = g.a; b.x = g.g('p_px', b.p); b.y = g.g('p_py', b.p); b.fl = g.arr('rflag', 224)
        st, hid, ex, ey, ty = (g.arr(n, 12) for n in ('e_st', 'e_hid', 'e_px', 'e_py', 'e_type')); cr = g.arr('e_crip', 12); su = g.arr('e_stun', 12); b.en = [(ex[i], ey[i], ty[i]) for i in range(12) if st[i] == 2 and not su[i]]; b.crip = [(ex[i], ey[i]) for i in range(12) if st[i] == 2 and cr[i] == 1]; b.n = sum(x == 2 for x in st); b.spawn = [(ex[i], ey[i]) for i in range(12) if st[i] == 1]
        raw = g.arr('shots', 200); b.sh = []; sg = lambda lo, hi: ((hi << 8 | lo) ^ 0x8000)-0x8000
        for i in range(0, 200, 10):
            if raw[i]: r = raw[i:i+10]; b.sh.append((r[2]+r[1]/256, r[4]+r[3]/256, sg(r[5], r[6])/256, sg(r[7], r[8])/256))
        b.boss = []; b.open = []
        if g.g('boss_on'): n = g.g('bp_n'); f, bx, by, r = (g.arr(k, 8) for k in ('bp_f', 'bp_x', 'bp_y', 'bp_r')); op = g.g('boss_open'); b.boss = [(bx[i], by[i], r[i], f[i] & ~(op >> i & 1)) for i in range(n) if f[i]]; b.open = [(bx[i], by[i]) for i in range(n) if op >> i & 1]
        if g.g('boss_on') and g.g('boss_id') == 2 and g.g('boss_st') == 2: b.boss.append((g.g('bp_x'), g.g('bp_y'), 18, 1))      # the blinking burrow
        k, kx, ky = (g.arr(n, 8) for n in ('k_type', 'k_x', 'k_y')); b.pk = [(kx[i], ky[i], k[i]) for i in range(8) if k[i]]
        s, sx, sy = (g.arr(n, 2) for n in ('sv_st', 'sv_x', 'sv_y')); b.sv = [(sx[i], sy[i]) for i in range(2) if s[i] == 1]
    def solid(b, x, y):
        for (u, v) in ((-6, -3), (5, -3), (-6, 6), (5, 6)):
            c = (int(y+v) & 0xF0) | (int(x+u) >> 4)
            if c > 223 or c < 0 or b.fl[c] & 1: return True
        return False
    def path(b, tx, ty):
        """direction of the first step on the shortest way to a point"""
        s = (int(b.x) >> 4, int(b.y+2) >> 4); t = (max(0, min(15, int(tx) >> 4)), max(0, min(13, int(ty) >> 4)))
        if s == t: dx, dy = tx-b.x, ty-b.y; return b.dirof(dx, dy, 3)
        q = collections.deque([t]); prev = {t: None}
        while q:
            c = q.popleft()
            if c == s: break
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                n = (c[0]+dx, c[1]+dy)
                if 0 <= n[0] < 16 and 0 <= n[1] < 14 and n not in prev and (n == s or not b.fl[n[1]*16+n[0]] & 5): prev[n] = c; q.append(n)
        if s not in prev: return b.dirof(tx-b.x, ty-b.y, 3)
        n = prev[s]; gx, gy = n[0]*16+8, n[1]*16+6
        # stay centred in the corridor
        return b.dirof(gx-b.x if n[0] != s[0] or abs(gx-b.x) > 3 else 0, gy-b.y if n[1] != s[1] or abs(gy-b.y) > 3 else 0, 2)
    @staticmethod
    def dirof(dx, dy, dead=4): return ('u' if dy < -dead else 'd' if dy > dead else '')+('r' if dx > dead else 'l' if dx < -dead else '')
    def threat(b, x, y, t):
        c = 0
        for (ex, ey, ty) in b.en:
            d = math.hypot(ex-x, ey-y); safe = 34 if ty != 9 else 48
            if d < safe: c += (safe-d)**1.6*.6
            if d < 15: c += 300
        for (ex, ey) in b.spawn:
            d = math.hypot(ex-x, ey-y)
            if d < 30: c += (30-d)*2
        for (bx, by, r, f) in b.boss:
            d = math.hypot(bx-x, by-y)-r
            if f & 1 and d < 34: c += (34-max(d, 0))**1.7
            if f & 1 and d < 8: c += 400
        for (sx, sy, vx, vy) in b.sh:
            px, py = sx+vx*t, sy+vy*t; d = math.hypot(px-x, py-y)
            if d < 16: c += (16-d)*16
            if d < 9: c += 260
        return c
    def fight(b, goal=None, gw=1):
        best = None; spd = 1.25
        for k, (vx, vy) in DV.items():
            c = 0; x, y = b.x, b.y
            for t in (5, 10, 16):
                nx, ny = x+vx*spd*5, y+vy*spd*5
                if b.solid(nx, ny):
                    if not b.solid(nx, y): ny = y
                    elif not b.solid(x, ny): nx = x
                    else: nx, ny = x, y; c += 6
                x, y = nx, ny; c += b.threat(x, y, t)*(1.4 if t < 10 else 1)
                if b.fl[(int(y+5) & 0xF0) | int(x) >> 4] & 4: c += 200
            c += (abs(x-128)/40)**3+(abs(y-120)/34)**3*1.0      # corners are traps
            if goal: c += math.hypot(goal[0]-x, goal[1]-y)*.9*gw
            if k == b.dirkeys: c -= 3
            c += b.rng.random()*4/b.skill
            if best is None or c < best[0]: best = (c, k)
        b.danger = best[0]; return best[1]
    dirkeys = ''; danger = 0
    def door(b):
        """next door: BFS over the area map"""
        g = b.g
        if g.g('gmode') == 1: return 0      # Infinite: the way on is always north
        W = g.arr('w_type', 25); C = g.arr('w_conn', 25); F = g.arr('w_flag', 25); cur = g.g('cur'); key = g.g('have_key'); goal = [c for c in range(25) if W[c] and not F[c] & 2 and W[c] != RT['BOSS']] 
        if b.rush and key: goal = []
        if not goal: goal = [c for c in range(25) if W[c] == RT['BOSS']]
        st = [-5, 1, 5, -1]; q = collections.deque([(cur, None)]); seen = {cur}
        while q:
            c, d0 = q.popleft()
            if c in goal: return d0
            for d in range(4):
                if C[c] >> d & 1:
                    n = c+st[d]
                    if n in seen or (W[n] == RT['BOSS'] and not key): continue
                    seen.add(n); q.append((n, d if d0 is None else d0))
        return None
    rush = False; style = True; lk = None; lt = 0
    def think(b):
        g = b.g; b.state(); b.t += 1; key = ''; fight = bool(b.n or b.boss or b.sh)
        goal = None
        if b.sv: goal = min(b.sv, key=lambda s: math.hypot(s[0]-b.x, s[1]-b.y))
        elif b.pk:
            hp, mx = g.g('p_hp', b.p), g.g('p_hpmax', b.p); v = [p for p in b.pk if not (p[2] == 3 and hp == mx and fight)]
            if v: goal = min(v, key=lambda s: math.hypot(s[0]-b.x, s[1]-b.y)*(.4 if s[2] in (3, 6, 2) else 1))[:2]
        am = [p for p in b.pk if p[2] in (2, 6)]
        if fight and am and not g.g16('p_ammo', b.p) and not b.crip and not b.open: p = min(am, key=lambda s: math.hypot(s[0]-b.x, s[1]-b.y)); return b.path(p[0], p[1])+'b'      # empty: fetch ammo first
        if fight or b.spawn:
            if b.crip and b.style:
                c = min(b.crip, key=lambda s: math.hypot(s[0]-b.x, s[1]-b.y))
                if math.hypot(c[0]-b.x, c[1]-b.y) < 120: goal = c
            if b.open and b.style: goal = min(b.open, key=lambda s: math.hypot(s[0]-b.x, s[1]-b.y))
            elif not goal and not b.boss and b.en and not b.sh and min(math.hypot(e[0]-b.x, e[1]-b.y) for e in b.en) > 90: e = min(b.en, key=lambda s: math.hypot(s[0]-b.x, s[1]-b.y)); return b.path(e[0], e[1])+'b'
            hunt = None
            if not b.boss and not b.spawn and 0 < len(b.en) < 3 and not (goal and b.crip):
                e = min(b.en, key=lambda s: math.hypot(s[0]-b.x, s[1]-b.y))
                if math.hypot(e[0]-b.x, e[1]-b.y) > 70: hunt = goal = e[:2]
                if math.hypot(e[0]-b.x, e[1]-b.y) > 30 and g.g('p_tgt', b.p) == 255 and b.danger < 250: b.fight(); return b.path(*e[:2])
            near = hunt or goal and math.hypot(goal[0]-b.x, goal[1]-b.y) < (150 if b.sv or b.open else 80); k = b.fight(goal if near else None, 2 if hunt else 1); b.dirkeys = k; key = k+'b'
            if b.danger > 330 and b.roll <= 0 and k and b.skill >= .8: b.roll = 26; return k+'ba'
            if (len(b.en) >= 5 or b.boss) and g.g('p_gren', b.p) and b.gren <= 0 and not b.rng.randrange(20): b.gren = 90; key += 'e'
        elif goal: key = b.path(*goal)
        elif g.g('area_done') == 0:
            if g.g('room_kind') == RT['BOSS'] and g.g('room_clear') and g.g('gmode') != 1: key = b.path(128, 112)
            elif g.g('doors_open'):
                d = b.door()
                if d is not None:
                    tx, ty = [(128, 16), (250, 128), (128, 218), (6, 128)][d]; al = (abs(b.x-128) < 8) if d in (0, 2) else (abs(b.y-126) < 8)
                    if al and ((d == 0 and b.y < 60) or (d == 2 and b.y > 180) or (d == 1 and b.x > 210) or (d == 3 and b.x < 46)): key = 'urdl'[d]
                    else: key = b.path(*[(128, 44), (230, 128), (128, 196), (26, 128)][d])
        b.roll -= 1; b.gren -= 1
        if (b.x, b.y) == b.last and not fight: b.stuck += 1
        else: b.stuck = 0
        b.last = (b.x, b.y)
        if b.stuck > 12: b.wig = 6
        if b.wig: b.wig -= 1; key = b.rng.choice(['u', 'd', 'l', 'r', 'ur', 'dl'])
        return key
    def act(b, step=4):
        k = b.think()
        if 'a' in k: b.g.run(3, k); b.g.run(step, k.replace('a', '')); return
        b.g.run(step, k)

def goto(g, A, tries=80):
    """finish the current area and walk through the menus to area A"""
    g.w('area', A-1); g.w('area_done', 1)
    for k in range(tries):
        g.tap('a', 10); g.run(20, '')
        if g.g('playing') and g.g('area') == A and not g.g('black'): return True
        if k == 8 or k == 14: g.tap('s', 4)
    return False

def campaign(g, b, god=False, limit=90000, log=print, snap=None, secs=55):
    """play on until the title screen comes back. returns a list of per-area stats"""
    import time
    t0 = time.time(); area = -1; rows = []; bf = 0; st = None; seq = 0; hp = 0; deaths = 0; pdown = 0
    for i in range(limit):
        if time.time()-t0 > secs: log('time limit in area', g.g('area')); break
        if not g.g('playing') or g.g('black'):
            if g.g('playing'): g.run(4, ''); continue
            if snap: snap(g, 'ui')
            g.run(2, 'ad'[seq & 1]); g.run(6, ''); seq += 1
            if st and g.g('ending') : break
            continue
        if g.g('area') != area:
            area = g.g('area'); st = dict(area=area, f=g.n, hits=0, dmg=0, deaths=0, boss=0, tags0=g.g16('p_tags'), k0=g.g16('kills'), ammo=0, exec=0, slow=0); rows.append(st); hp = g.g('p_hp'); log('area', area+1, 'up', g.arr('p_up', 5), 'tags', g.g16('p_tags'), 'saved', g.g('saved'))
        if god: g.w('p_hp', g.g('p_hpmax'))
        b.act(); q = g.g('p_hp')
        if q < hp: st['hits'] += 1; st['dmg'] += hp-q
        hp = q; d = g.g('p_st') == 2
        if d and not pdown: st['deaths'] += 1; log('   died in area', area+1, 'kind', g.g('room_kind'), 'mod', g.g('room_mod'), 'boss hp', g.g16('boss_hp') if g.g('boss_on') else '-')
        pdown = d; st['boss'] += 4 if g.g('boss_on') else 0; st['ammo'] += g.g16('p_ammo') == 0; st['exec'] += g.g('p_st') == 3; st['slow'] += g.g('slow') > 116
        st['t'] = (g.n-st['f'])/60; st['kills'] = g.g16('kills')-st['k0']; st['tags'] = g.g16('p_tags')-st['tags0']
        k = (g.g16('kills'), g.g('cur'), g.g16('boss_hp'), area)
        if k != b.lk: b.lk = k; b.lt = g.n
        elif g.n-b.lt > 60*70:
            log('STALL area', area+1, 'cur', g.g('cur'), 'kind', g.g('room_kind'), 'clear', g.g('room_clear'), 'doors', g.g('doors_open'), 'conn', g.g('w_conn', g.g('cur')), 'key', g.g('have_key'), 'n_en', g.g('n_en'), 'boss', g.g('boss_on'), 'pos', b.x, b.y, 'keys', ''.join(g.held), 'mod', g.g('room_mod'), 'ammo', g.g16('p_ammo'), 'en', b.en, 'crip', b.crip, 'pk', b.pk, 'sv', b.sv, 'types', g.arr('w_type', 25), 'flags', g.arr('w_flag', 25)); g.stalled = True; break
        if snap: snap(g, 'play')
    return rows
