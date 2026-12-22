#!/usr/bin/env python3
"""Turns all the art into Game Boy Color tile data (src: models.py, handpix.py, tiles.py, fxpix.py)."""
import os, sys, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sdf import bake; import handpix as H, tiles as T, fxpix as F
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'build', 'gen'); Y = np.pi/4
def enc(t):
    o = []
    for r in t: o += [sum(((int(v) & 1) << (7-i)) for i, v in enumerate(r)), sum(((int(v) >> 1) << (7-i)) for i, v in enumerate(r))]
    return bytes(o)
def cols816(a):
    """16-high strips of 8 -> 8x16 OBJ tile pairs"""
    return b''.join(enc(a[y+dy:y+dy+8, x:x+8]) for y in range(0, a.shape[0], 16) for x in range(0, a.shape[1], 8) for dy in (0, 8))
def carr(name, b, ty='uint8_t'):
    return 'const %s %s[%d] = {\n%s\n};\n' % (ty, name, len(b), ',\n'.join(','.join(str(int(v)) for v in b[i:i+32]) for i in range(0, len(b), 32)))
def rgb(c): return (c[0] >> 3) | ((c[1] >> 3) << 5) | ((c[2] >> 3) << 10)
def pal(cs): return [rgb(c) for c in cs]
hdr = ['#ifndef GFX_H', '#define GFX_H', '#include <stdint.h>']
class Bank:
    def __init__(s, n, fn): s.n = n; s.fn = fn; s.t = ['#pragma bank %d\n#include <stdint.h>\n' % n]; s.size = 0; hdr.append('#define BANK_%s %d' % (fn.upper(), n))
    def add(s, name, data, ty='uint8_t'):
        s.t.append(carr(name, data, ty)); s.size += len(data)*(2 if '16' in ty else 1); hdr.append('extern const %s %s[%d];' % (ty, name, len(data)))
    def done(s):
        assert s.size < 16384, (s.fn, s.size); open(os.path.join(OUT, s.fn+'.c'), 'w').write('\n'.join(s.t)); print('  bank %2d %-10s %5d bytes' % (s.n, s.fn, s.size))

ENEMY = ['grub', 'skitter', 'spitter', 'warrior', 'wasp', 'bloater', 'trooper', 'stalker', 'turret', 'brute', 'pod']
OPAL = {  # dark, mid, light
 'brandt': ('101420', '409048', 'f8d898'), 'quill': ('181028', '3870d0', 'f8d898'), 'fire': ('401008', 'f87818', 'fff0a0'), 'acid': ('0c2810', '48c040', 'e8ffb0'), 'steel': ('303848', 'a8b8d0', 'ffffff'),
 'flesh': ('300c1c', 'd05870', 'ffd0b0'), 'violet': ('180c28', '9048b8', 'f0b8e8'), 'green': ('18200c', 'a8a820', 'f8ff98'), 'blue': ('0c1024', '4060a0', 'b8e0e8'), 'amber': ('301408', 'd87820', 'ffe888'),
 'sick': ('200c20', '886878', 'd8e890'), 'dusk': ('140c1c', '786088', 'f86060'), 'robot': ('141820', '788898', 'ff6048'), 'red': ('200810', 'b03838', 'f0c8a0'), 'lime': ('281808', 'a88838', 'e0ff70'), 'surv': ('281414', 'd87028', 'f8d8a8'),
 'mech': ('1c1428', '7078a0', 'ff9840'), 'brood': ('240a1c', 'a04868', 'e0f070'), 'queen': ('100c24', '5058a0', 'e8d8b0'), 'rav': ('200810', 'b84830', 'f8d088'), 'worm': ('24140c', 'b06c48', 'f8d090'), 'orb': ('101428', '4890b0', 'fff088'), 'source': ('28081c', 'c03050', 'ffd890')}
def main():
    os.makedirs(OUT, exist_ok=True)
    # ---- common bank
    b = Bank(10, 'gfxcommon')
    font = b''.join(enc(F.glyph(c)) for c in range(32, 96)); hud = b''.join(enc(v) for v in F.HUDT.values())
    for i, k in enumerate(F.HUDT): hdr.append('#define T_%s %d' % (k, 64+i))
    b.add('gfx_font', font+hud); hdr.append('#define FONT_TILES %d' % (64+len(F.HUDT)))
    jobs = [('marine_roll', (p,), {}) for p in range(3)]+[('marine_dead', (), dict(ay=9)), ('marine_dead', (True,), dict(ay=9))]
    r = bake(jobs)
    for w, who in enumerate(('brandt', 'quill')):
        fr = [H.human(who, d, s) for d in range(5) for s in (0, 1)]+r[:3]+[r[3+w]]
        b.add('gfx_'+who, b''.join(cols816(f) for f in fr))
    hdr.extend(['#define PL_FRAMES 14', '#define PL_TILES 56', '#define FX_BASE 112'])
    t = 112; fx = b''
    for k, v in list(F.FX8.items()): hdr.append('#define S_%s %d' % (k, t)); fx += cols816(v); t += 2
    for k, v in list(F.FX16.items()): hdr.append('#define S_%s %d' % (k, t)); fx += cols816(v); t += 4
    for i in (0, 1): hdr.append('#define S_SURV_%d %d' % (i, t)); fx += cols816(H.survivor(i)); t += 4
    print('  OBJ bank 0: %d / 256 tiles' % t); assert t <= 256
    b.add('gfx_fx', fx); hdr.append('#define FX_TILES %d' % (t-112))
    names = list(OPAL); 
    for i, k in enumerate(names): hdr.append('#define OP_%s %d' % (k.upper(), i))
    b.add('obj_pals', [v for k in names for v in [0]+pal([T.H(c) for c in OPAL[k]])], 'uint16_t')
    b.done()
    # ---- enemies
    b = Bank(11, 'gfxenemy'); jobs = []; meta = []
    for e in ENEMY:
        s = len(jobs)
        if e == 'pod': jobs += [('pod', (p,), {}) for p in range(3)]
        elif e == 'brute': jobs += [('brute', (p,), dict(yaw=d*Y, w=24, h=32, ax=12, ay=26)) for d in (0, 2, 4) for p in (0, 1)]
        elif e != 'trooper': jobs += [(e, (p,), dict(yaw=d*Y)) for d in range(5) for p in (0, 1)]
        meta.append((e, s, len(jobs)))
    f = bake(jobs); cnt = []
    for e, s, z in meta:
        fr = f[s:z] if e != 'trooper' else [H.human('infected', d, st) for d in range(5) for st in (0, 1)]
        d = b''.join(cols816(x) for x in fr); b.add('gfx_e_'+e, d); cnt.append(len(d)//16)
    b.add('enemy_tilecount', cnt); hdr.append('#define N_ETYPES %d' % len(ENEMY))
    for i, e in enumerate(ENEMY): hdr.append('#define E_%s %d' % (e.upper(), i))
    b.done()
    # ---- bosses: tile data with empty 8x16 cells dropped + metasprites (dy,dx,tile) terminated by 128
    b = Bank(12, 'gfxboss')
    B = {'sentinel': [('sentinel', (p,), dict(w=48, h=48, ax=24, ay=40)) for p in range(3)],
         'ravager': [('ravager', (p,), dict(yaw=d*Y, w=32, h=32, ax=16, ay=24)) for d in range(5) for p in (0, 1)],
         'worm': [('wormhead', (0,), dict(yaw=d*Y, w=32, h=32, ax=16, ay=23)) for d in range(5)]+[('wormseg', (p,), dict(ay=11)) for p in (0, 1)],
         'orb': [('coreorb', (p,), dict(w=32, h=32, ax=16, ay=26)) for p in (0, 1)]+[('shieldpod', (p,), dict(ay=12)) for p in (0, 1)],
         'brood': [('broodmother', (p,), dict(w=48, h=48, ax=24, ay=36)) for p in range(3)],
         'queen': [('queenhead', (o,), dict(w=48, h=48, ax=24, ay=40)) for o in (0, 1.2, 2.4)]+[('queenclaw', (p,), dict(w=24, h=32, ax=12, ay=22)) for p in (0, 1)]+[('source', (p,), dict(w=32, h=32, ax=16, ay=27)) for p in (0, 1)]}
    fl = bake([j for v in B.values() for j in v]); k = 0
    for name, v in B.items():
        td = b''; ms = []; off = []; n = 0; seen = {}
        for j in v:
            a = fl[k]; k += 1; off.append(len(ms)); hh, ww = a.shape
            for y in range(0, hh, 16):
                for x in range(0, ww, 8):
                    c = a[y:y+16, x:x+8]
                    if not c.any(): continue
                    d = cols816(c)
                    if d not in seen: seen[d] = n; td += d; n += 2
                    ms += [(y-hh//2) & 255, (x-ww//2) & 255, seen[d]]
            ms.append(128)
        print('    boss %-9s %3d tiles, %d frames' % (name, n, len(v))); assert n <= 200
        b.add('gfx_b_'+name, td); b.add('ms_'+name, ms); b.add('mo_'+name, off, 'uint16_t')
    b.done()
    # ---- area tilesets
    banks = [Bank(13, 'gfxarea0'), Bank(14, 'gfxarea1')]; tab = []
    for n, k in enumerate(T.NAMES): hdr.append('#define MT_%s %d' % (k, n))
    hdr.append('#define N_MT %d' % len(T.NAMES))
    for n in range(7):
        b = banks[n//4]; M = T.area(n); seen = {}; td = []; mt = []; ma = []
        for k in T.NAMES:
            a, p = M[k]
            for ty in (0, 1):
                for tx in (0, 1):
                    t = a[ty*8:ty*8+8, tx*8:tx*8+8]; best = None
                    for fl_ in range(4):
                        q = t[:, ::-1] if fl_ & 1 else t; q = q[::-1] if fl_ & 2 else q
                        if q.tobytes() in seen: best = (seen[q.tobytes()], fl_); break
                    if best is None: seen[t.tobytes()] = len(td); td.append(enc(t)); best = (len(td)-1, 0)
                    i, fb = best
                    # tiles 0-127 live in VRAM bank 1; overflow goes to bank 0 from id 96
                    if i < 128: mt.append(i); at = 8
                    else: mt.append(i-128+96); at = 0
                    ma.append(at | (fb << 5) | int(p[ty, tx]))
        print('    area %d: %d tiles' % (n+1, len(td))); assert len(td) <= 160, len(td)
        b.add('gfx_a%d' % n, b''.join(td)); b.add('mtt_%d' % n, mt); b.add('mta_%d' % n, ma)
        b.add('bgpal_%d' % n, [v for p in T.pals(n) for v in pal(p)], 'uint16_t'); tab.append(len(td))
    for b in banks: b.done()
    hdr.append('#define AREA_TILES {%s}' % ','.join(map(str, tab))); hdr.append('#endif')
    open(os.path.join(OUT, 'gfx.h'), 'w').write('\n'.join(hdr)+'\n')
if __name__ == '__main__': main()
