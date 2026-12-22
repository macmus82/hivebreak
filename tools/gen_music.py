#!/usr/bin/env python3
"""HIVEBREAK original soundtrack. One token = one 16th note: note name, '-' hold, '.' rest. Compiles to build/gen/music.*"""
import os, math
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'build', 'gen')
N = {'c': 0, 'c#': 1, 'db': 1, 'd': 2, 'd#': 3, 'eb': 3, 'e': 4, 'f': 5, 'f#': 6, 'gb': 6, 'g': 7, 'g#': 8, 'ab': 8, 'a': 9, 'a#': 10, 'bb': 10, 'b': 11}
def num(t): return N[t[:-1]]+12*(int(t[-1])-2)
def nm(n): return ['c', 'c#', 'd', 'd#', 'e', 'f', 'f#', 'g', 'g#', 'a', 'a#', 'b'][n % 12]+str(n//12+2)
FREQ = [max(0, min(2047, round(2048-131072/(440*2**((n+36-69)/12))))) for n in range(96)]    # index 0 = C2

# ------------------------------------------------ FM waves: 2-operator FM rendered to 32 x 4 bit, index decays over 4 frames
def fm(ratio, idx, fb=0.0):
    s = []; prev = 0
    for i in range(32):
        p = 2*math.pi*(i+.5)/32; m = math.sin(ratio*p+fb*prev); prev = m; s.append(math.sin(p+idx*m))
    k = max(abs(v) for v in s); v = [max(0, min(15, int(round(7.5+7.5*x/k)))) for x in s]
    return bytes((v[i] << 4) | v[i+1] for i in range(0, 32, 2))
WAVES = b''.join([fm(1, i, .6) for i in (3.6, 2.4, 1.4, .7)]+[fm(2, i, .3) for i in (3.0, 2.0, 1.1, .4)]+[fm(3, i) for i in (2.4, 1.5, .8, .3)]+[fm(1, i, 1.4) for i in (5.0, 4.2, 3.4, 2.6)])
ARPS = [(0, 0, 0), (0, 3, 7), (0, 4, 7), (0, 7, 12), (0, 5, 7), (0, 3, 6), (0, 4, 9), (0, 3, 10), (0, 12, 24), (0, 4, 11)]
# instruments: [duty|wave, envelope|NR32, arp, vib(|0x80 slow arp), slide(0x80=down), gate, duty-switch tick | wave step ticks, second duty | last wave]
I = {}
def ins(name, *v): I[name] = (len(I), v)
ins('lead', 0x80, 0xB4, 0, 3, 0, 0, 5, 0x40); ins('lead2', 0x40, 0xA3, 0, 2, 0, 0, 3, 0x80); ins('soft', 0x80, 0x74, 0, 3, 0, 0, 0, 0); ins('echo', 0x40, 0x43, 0, 2, 0, 0, 0, 0)
ins('amin', 0x40, 0x82, 1, 0, 0, 0, 0, 0); ins('amaj', 0x40, 0x82, 2, 0, 0, 0, 0, 0); ins('afif', 0x00, 0x82, 3, 0, 0, 0, 0, 0); ins('adim', 0x40, 0x82, 5, 0, 0, 0, 0, 0)
ins('pmin', 0x80, 0x57, 1, 0x80, 0, 0, 0, 0); ins('pmaj', 0x80, 0x57, 2, 0x80, 0, 0, 0, 0); ins('pdim', 0x80, 0x57, 5, 0x80, 0, 0, 0, 0)
ins('pluck', 0x00, 0x91, 0, 0, 0, 0, 2, 0x40); ins('tick', 0x00, 0x61, 0, 0, 0, 0, 0, 0)
ins('bass', 0, 0x20, 0, 0, 0, 0, 3, 3); ins('bass2', 4, 0x20, 0, 0, 0, 0, 3, 3); ins('sub', 8, 0x20, 0, 0, 0, 0, 5, 3); ins('growl', 12, 0x20, 0, 0, 0, 0, 5, 3); ins('stab', 0, 0x20, 0, 0, 0, 5, 2, 2)
ins('hero', 0x80, 0xC5, 0, 4, 0, 0, 8, 0x40); ins('siren', 0x40, 0x97, 0, 5, 0, 0, 0, 0)
DR = {'k': (0xC1, 0x55, 2, 0x67), 's': (0xA1, 0x33, 2, 0x42), 'h': (0x51, 0x02, 0, 0), 'o': (0x62, 0x01, 0, 0), 't': (0xA2, 0x54, 4, 0x65), 'c': (0xA5, 0x21, 3, 0x12), 'x': (0x71, 0x23, 0, 0)}
DK = {k: i for i, k in enumerate(DR)}

DATA = bytearray(); SONGS = []; cache = {}
def comp(txt, kind):
    """compile one bar-string into bytes"""
    o = bytearray(); toks = txt.split(); i = 0; dur = None
    while i < len(toks):
        t = toks[i]; i += 1
        if t[0] == '@': o.append(0xC0 | I[t[1:]][0]); continue
        n = 1
        while i < len(toks) and (toks[i] == '-' or (t == '.' and toks[i] == '.')): n += 1; i += 1
        while n > 0:
            d = min(n, 64)
            if d != dur: o.append(0x80 | (d-1)); dur = d
            if t == '.': o.append(0x60)
            elif t == '-': o.append(0x61)
            elif kind == 'd': o.append(DK[t])
            else: o.append(num(t)+(12 if kind == 'w' else 0))
            n -= d
            if n > 0: t = '-'
    return bytes(o)
def block(txt, kind):
    b = comp(txt, kind)+b'\xE1'
    if b not in cache: cache[b] = len(DATA); DATA.extend(b)
    return cache[b]
def song(speed, p1, p2, wv, dr, loop=True):
    """each part: list of phrase strings (or (string, transpose))"""
    ptr = []; lens = []
    for part, kind in ((p1, 'p'), (p2, 'p'), (wv, 'w'), (dr, 'd')):
        seq = []; ln = 0
        for ph in part:
            tr = 0
            if isinstance(ph, tuple): ph, tr = ph
            ln += len([t for t in ph.split() if t[0] != '@']); seq.append((block(ph, kind), tr))
        lens.append(ln); s = len(DATA); cur = 0
        for a, tr in seq:
            if tr != cur: DATA.extend((0xE3, tr & 255)); cur = tr
            DATA.extend((0xE0, a & 255, a >> 8))
        if cur: DATA.extend((0xE3, 0))
        DATA.extend((0xE2, s & 255, s >> 8) if loop else (0xE5,)); ptr.append(s)
    assert len(set(lens)) == 1, ('parts differ in length', lens, len(SONGS)+1)
    SONGS.append([speed]+[v for p in ptr for v in (p & 255, p >> 8)]); return lens[0]

def bl(roots, pat, inst):      # bassline from roots; pattern chars: r root, o octave, f fifth, . rest, - hold, s seventh, u semitone up
    out = ['@'+inst]
    for r in roots:
        b = num(r)
        for c in pat: out.append({'r': nm(b), 'o': nm(b+12), 'f': nm(b+7), 's': nm(b+10), 'u': nm(b+1), 't': nm(b+3), '.': '.', '-': '-'}[c])
    return ' '.join(out)
def st(ch, pat):               # chord stabs: ch = [(root, 'min')...]
    out = []
    for r, q in ch:
        out.append('@a'+q); out += [r if c == 'x' else c for c in pat]
    return ' '.join(out)
def pd(ch, n=16): return ' '.join('@p%s %s %s' % (q, r, ' '.join(['-']*(n-1))) for r, q in ch)
def d(*bars): return ' '.join(' '.join(b.replace(' ', '')) for b in bars)
def rl(ch, order, inst, oc=0): # rolling 16th arpeggio on notes
    out = ['@'+inst]; Q = {'min': (0, 3, 7, 12), 'maj': (0, 4, 7, 12), 'dim': (0, 3, 6, 9), 'phr': (0, 1, 7, 12)}
    for r, q in ch: out += [nm(num(r)+oc+Q[q][int(c)]) if c.isdigit() else c for c in order]
    return ' '.join(out)

def build():
    R4 = '. . . . . . . . . . . . . . . .'
    # ---- 1 TITLE: "Dead Orbit" (D minor, slow burn)
    ch = [('d4', 'min'), ('bb3', 'maj'), ('g3', 'min'), ('a3', 'maj')]
    song(8,
      [pd(ch), pd(ch), rl(ch, '0123210301232103', 'pluck', 12), rl(ch, '0123210301232103', 'pluck', 12), pd(ch)],
      ['@soft '+' '.join([R4]*4), '@hero d4 - - - - - e4 - f4 - - - - - - - d4 - - - - - f4 - bb4 - - - a4 - - - g4 - - - - - a4 - bb4 - - - g4 - - - a4 - - - - - - - c#5 - - - - - - -',
       '@lead d5 - - a4 - - f4 - d5 - - e5 - - f5 - f5 - - d5 - - bb4 - - - c5 - d5 - - - bb4 - - g4 - - d5 - - - c5 - bb4 - g4 - a4 - - - c#5 - - - e5 - - - g5 - f5 -',
       '@lead f5 - - - e5 - d5 - - - a4 - - - - - d5 - - - c5 - bb4 - - - f4 - - - - - g4 - bb4 - d5 - g5 - - - f5 - d5 - - - e5 - - - - - - - c#5 - - - a4 - - -', '@echo '+' '.join([R4]*4)],
      [bl(['d2', 'bb1', 'g1', 'a1'], 'r---------------', 'growl'), bl(['d2', 'bb1', 'g1', 'a1'], 'r-------r---r-f-', 'growl'), bl(['d2', 'bb1', 'g1', 'a1'], 'r.r.o.r.r.r.o.f.', 'bass'), bl(['d2', 'bb1', 'g1', 'a1'], 'r.rro.r.rrr.o.fs', 'bass'), bl(['d2', 'bb1', 'g1', 'a1'], 'r---------------', 'growl')],
      [d('k.......k.......')+' '+d('k.......k.......')+' '+d('k.......k.......')+' '+d('k.......k...tttt'), d(*['k...h...k...h.h.']*3, 'k...h...k.t.t.tt'), d(*['k.h.s.h.k.hks.h.']*3, 'k.h.s.h.k.ssstts'), d(*['k.hhs.hkk.hks.hh']*3, 'k.hhs.hks.sssttc'), d(*['k.......h.......']*4)])
    # ---- 2 A: "Breach" (E minor, driving)
    ch = [('e3', 'min'), ('c3', 'maj'), ('d3', 'maj'), ('b2', 'maj')]; ch2 = [('e3', 'min'), ('g3', 'maj'), ('a3', 'min'), ('b2', 'maj')]
    b1 = bl(['e1', 'c2', 'd2', 'b1'], 'r.rro.r.r.rro.fs', 'bass'); b2 = bl(['e1', 'g1', 'a1', 'b1'], 'r.rro.r.r.rro.fs', 'bass')
    dr = d(*['k.h.s.hk.kh.s.hh']*3, 'k.h.s.hk.kh.s.ss')
    song(6,
      [st(ch, '..x...x...x..x..'), st(ch, '..x...x...x..x..'), st(ch2, 'x..x..x..x..x.x.'), rl([(r, q) for r, q in ch], '0213021302132132', 'pluck', 24)],
      ['@soft '+' '.join([R4]*4), '@lead e4 - - g4 - - b4 - - a4 - g4 - f#4 - g4 e4 - - - - - c4 - - - e4 - g4 - - - f#4 - - a4 - - d5 - - c5 - b4 - a4 - f#4 b4 - - - - - - - . . b4 . a#4 . b4 .',
       '@lead e5 - - d5 - - b4 - - g4 - b4 - d5 - e5 d5 - - - b4 - - - g4 - a4 - b4 - - - c5 - - b4 - - a4 - - e4 - a4 - c5 - b4 d#5 - - - f#5 - - - b4 - - - - - . .',
       '@echo e4 - - - - - - - - - - - . . . . g4 - - - - - - - - - - - . . . . f#4 - - - - - - - - - - - . . . . d#4 - - - - - f#4 - b4 - - - - - - -'],
      [b1, b1, b2, bl(['e1', 'c2', 'd2', 'b1'], 'r-------r-----f-', 'growl')],
      [d(*['k...h...k...h.h.']*3, 'k.k.s.s.s.ssssss'), dr, dr, d(*['k.......s.......']*3, 'k...s...s.s.ssss')])
    # ---- 3 B: "Specimen Nine" (C minor, clinical tension)
    ch = [('c4', 'min'), ('ab3', 'maj'), ('f3', 'min'), ('g3', 'maj')]
    song(7,
      [rl(ch, '0120312012031203', 'tick', 12), rl(ch, '0120312012031203', 'tick', 12), rl(ch, '0321032103210321', 'pluck', 12), rl(ch, '0120312012031203', 'tick', 12)],
      ['@siren '+' '.join([R4]*4), '@siren g4 - - - - - - - ab4 - - - g4 - - - eb4 - - - - - - - - - - - . . . . f4 - - - - - - - g4 - - - ab4 - - - g4 - - - - - - - b4 - - - - - . .',
       '@lead2 c5 - . c5 - . eb5 - . d5 - . c5 - b4 - c5 - - - ab4 - - - eb4 - - - . . . . ab4 - . ab4 - . c5 - . bb4 - . ab4 - g4 - b4 - - - d5 - - - g5 - - - f5 - d5 -', '@siren c5 - - - - - - - - - - - - - - - eb5 - - - - - - - d5 - - - c5 - - - ab4 - - - - - - - - - - - - - - - g4 - - - - - - - - - - - - - - -'],
      [bl(['c2', 'ab1', 'f1', 'g1'], 'r--.....r--.r.o.', 'bass2'), bl(['c2', 'ab1', 'f1', 'g1'], 'r--..r..r--.r.o.', 'bass2'), bl(['c2', 'ab1', 'f1', 'g1'], 'r.r.o.rr.r.ro.f.', 'bass2'), bl(['c2', 'ab1', 'f1', 'g1'], 'r--.....r--.r.o.', 'sub')],
      [d(*['h.h.x.h.h.h.x.hh']*4), d(*['k.h.x.h.k.hkx.h.']*4), d(*['k.hks.h.kkh.s.hh']*3, 'k.hks.h.ks.ss.tt'), d(*['k...h...k...h.h.']*4)])
    # ---- 4 C: "Undertow" (G minor, cavern groove)
    ch = [('g3', 'min'), ('g3', 'min'), ('eb3', 'maj'), ('d3', 'maj')]
    g = '@bass g1 . . g1 . g2 . f2 . g1 . bb1 . c2 . d2 g1 . . g1 . g2 . f2 . d2 . c2 . bb1 . f1 eb1 . . eb1 . eb2 . d2 . eb1 . g1 . bb1 . c2 d1 . . d1 . d2 . c2 . d1 . f#1 . a1 . c2'
    song(7,
      [st(ch, '....x.......x...'), st(ch, '....x..x....x...'), st(ch, '....x..x....x.x.'), pd([('c4', 'min'), ('g3', 'min'), ('eb3', 'maj'), ('d3', 'maj')])],
      ['@soft '+' '.join([R4]*4), '@lead2 d4 - - - g4 - - f4 - - d4 - - - c4 - d4 - - - - - - - . . . . bb3 - c4 - d4 - eb4 - g4 - - bb4 - - a4 - g4 - f4 - f#4 - - - a4 - - - d4 - - - - - . .',
       '@lead g4 . g4 bb4 - . d5 - . c5 - bb4 - c5 - d5 g4 - - - . . f4 - g4 - - - . . d4 - eb4 . eb4 g4 - . bb4 - . a4 - g4 - bb4 - c5 d5 - - - c5 - - - a4 - f#4 - d4 - - -',
       '@siren eb5 - - - - - - - d5 - - - c5 - - - d5 - - - - - - - bb4 - - - g4 - - - g4 - - - - - - - bb4 - - - eb5 - - - d5 - - - - - - - c5 - - - f#4 - - -'],
      [g, g, g, bl(['c2', 'g1', 'eb1', 'd1'], 'r---r---o---r-f-', 'sub')],
      [d(*['k.....h.s...h.k.']*4), d(*['k..h.kh.s..h.kh.']*4), d(*['k.hh.kh.s.hh.khh']*3, 'k.hh.kh.s.s.ttss'), d(*['k...h...s...h...']*4)])
    # ---- 5 D: "Meltdown" (F# minor, fast)
    ch = [('f#3', 'min'), ('d3', 'maj'), ('e3', 'maj'), ('c#3', 'maj')]
    bb = bl(['f#1', 'd2', 'e2', 'c#2'], 'rrorrrorrrorrofs', 'bass')
    song(5,
      [st(ch, 'x..x..x...x..x..'), st(ch, 'x..x..x...x..x..'), rl(ch, '0123012301230123', 'pluck', 24), st(ch, 'x..x..x..x..x.xx')],
      ['@lead2 '+' '.join([R4]*4), '@lead f#4 - f#4 a4 - c#5 - - b4 - a4 - g#4 - a4 - f#4 - - - d4 - - - a4 - - - b4 - - - g#4 - g#4 b4 - e5 - - d5 - c#5 - b4 - g#4 - f4 - - - g#4 - - - c#5 - - - - - - -',
       '@hero c#5 - - - - - a4 - f#4 - - - a4 - c#5 - d5 - - - - - c#5 - a4 - - - f#4 - - - b4 - - - - - g#4 - e4 - - - g#4 - b4 - c#5 - - - - - - - f5 - - - g#5 - - -',
       '@lead a5 - - g#5 - - f#5 - - e5 - c#5 - e5 - f#5 d5 - - f#5 - - a5 - - - f#5 - d5 - - - e5 - - g#5 - - b5 - - - g#5 - e5 - - - f5 - - g#5 - - c#6 - - - b5 - g#5 - f5 -'],
      [bb, bb, bl(['f#1', 'd2', 'e2', 'c#2'], 'r-------r---o-r-', 'growl'), bb],
      [d(*['k.k.s.k.k.k.s.hh']*4), d(*['k.hks.hkk.hks.hh']*4), d(*['k...s...k...s...']*3, 'k.s.k.s.ssssssss'), d(*['kkhks.hkkkhks.ss']*4)])
    # ---- 6 E: "The Brood" (E phrygian, organic dread)
    ch = [('e3', 'min'), ('f3', 'maj'), ('e3', 'min'), ('d3', 'min')]
    song(6,
      [pd([('e3', 'dim'), ('f3', 'maj'), ('e3', 'dim'), ('d3', 'min')]), rl([('e3', 'phr'), ('f3', 'maj'), ('e3', 'phr'), ('d3', 'min')], '01.0.21.013.0.12', 'tick', 24), st([('e3', 'dim'), ('f3', 'maj'), ('g3', 'min'), ('f3', 'maj')], 'x.....x.....x.x.'), pd([('a3', 'min'), ('bb3', 'maj'), ('g3', 'dim'), ('b2', 'dim')])],
      ['@siren e4 - - - - - f4 - e4 - - - - - - - . . . . a4 - - - g4 - - - f4 - - - e4 - - - - - f4 - e4 - - - b4 - - - a4 - - - - - - - f4 - - - d4 - - -', '@siren b4 - - - c5 - b4 - - - - - g4 - - - a4 - - - - - - - c5 - - - f4 - - - b4 - - - c5 - b4 - - - e5 - - - d5 - d5 - - - - - f5 - e5 - d5 - c5 - a4 -',
       '@lead e5 - f5 - e5 - b4 - . . g4 - b4 - e5 - f5 - - - c5 - - - a4 - - - f4 - - - g4 - bb4 - d5 - - - c#5 - d5 - g5 - - - f5 - e5 - f5 - a5 - - - - - f5 - c5 -', '@lead2 e5 . e5 . c5 . a4 . e5 - - - . . . . f5 . f5 . d5 . bb4 . f5 - - - . . . . g5 . g5 . e5 . c#5 . bb4 - - - g4 - - - f4 - - - g#4 - - - b4 - - - d5 - - -'],
      [bl(['e1', 'f1', 'e1', 'd1'], 'r---...rr--.u-r-', 'growl'), bl(['e1', 'f1', 'e1', 'd1'], 'r.r.ru.rr.r.o.u.', 'growl'), bl(['e1', 'f1', 'g1', 'f1'], 'r.rro.u.r.rro.r.', 'bass'), bl(['a1', 'bb1', 'g1', 'b1'], 'rr.rr.r.rr.rr.u.', 'bass')],
      [d(*['k.......t...t...']*4), d(*['k..t..k.s..t..t.']*4), d(*['k.hks.h.k.hks.hh']*3, 'k.hks.ttt.tts.ss'), d(*['kk.ks.kkkk.ks.h.']*4)])
    # ---- 7 BOSS: "Apex"
    r1 = '@bass b1 b1 b2 b1 c2 c2 c3 c2 b1 b1 b2 b1 d2 c2 b1 a1'; r2 = '@bass g1 g1 g2 g1 g#1 g#1 g#2 g#1 a1 a1 a2 a1 a#1 a#1 a#2 a#1'
    song(5,
      [' '.join([st([('b2', 'min')], 'x..x..x.x..x..x.')]*3+[st([('g3', 'maj')], 'x...x...x...x.x.')]), rl([('b3', 'min'), ('b3', 'min'), ('g3', 'maj'), ('f#3', 'maj')], '0123210301232103', 'pluck', 12), ' '.join([st([('e3', 'min')], 'x..x..x.x..x..x.'), st([('e3', 'min')], 'x..x..x.x..x..x.'), st([('c3', 'maj')], 'x..x..x.x..x..x.'), st([('f#3', 'maj')], 'x.x.x.x.xxxxxxxx')])],
      ['@siren b4 - - - - - - - - - - - c5 - - - b4 - - - - - - - - - - - f#4 - - - b4 - - - - - - - d5 - - - c5 - - - b4 - - - g4 - - - a4 - - - a#4 - - -', '@lead b4 - d5 - f#5 - - - e5 - d5 - c#5 - d5 - b4 - - - f#4 - - - b4 - c#5 - d5 - e5 - d5 - - - b4 - - - g4 - b4 - d5 - g5 - f#5 - - - e5 - c#5 - a#4 - - - f#4 - - -',
       '@hero e5 - - - g5 - - - f#5 - e5 - d5 - b4 - e5 - - - b4 - - - g4 - - - b4 - - - c5 - - - e5 - - - g5 - - - e5 - - - f#5 - - - - - - - a#4 . c#5 . e5 . f#5 .'],
      [' '.join([r1, r1, r1, r2]), ' '.join([r1, r1])+' '+bl(['g1', 'f#1'], 'rrorrrorrrorrofs', 'bass'), bl(['e1', 'e1', 'c2', 'f#1'], 'rrorrrorrrorrofs', 'bass')],
      [d(*['k.hks.hkk.hks.hk']*3, 'k.k.s.s.k.k.ssss'), d(*['kkhks.hkk.hks.hk']*4), d(*['k.hks.hkk.hks.hk']*3, 'k.s.k.s.ssssstts')])
    # ---- 8 FINAL: "Source Code"
    ch = [('c3', 'min'), ('ab2', 'maj'), ('bb2', 'maj'), ('g2', 'maj')]
    fb = bl(['c2', 'ab1', 'bb1', 'g1'], 'rrorrorrorrorofs', 'bass')
    song(5,
      [rl([(nm(num(r)+12), q) for r, q in ch], '0123123023013012', 'pluck', 12), st([(nm(num(r)+12), q) for r, q in ch], 'x..x..x..x..x.x.'), rl([(nm(num(r)+12), q) for r, q in ch], '3210321032103210', 'pluck', 12), pd([('f3', 'min'), ('c3', 'min'), ('ab3', 'maj'), ('g3', 'maj')])],
      ['@siren c5 - - - - - - - eb5 - - - d5 - - - c5 - - - - - - - ab4 - - - - - - - d5 - - - - - - - f5 - - - eb5 - - - d5 - - - - - - - b4 - - - g4 - - -', '@lead c5 - g4 - c5 - eb5 - - - d5 - c5 - d5 - eb5 - - - c5 - - - ab4 - - - c5 - - - d5 - bb4 - d5 - f5 - - - eb5 - d5 - eb5 - d5 - - - b4 - - - g4 - b4 - d5 - g5 -',
       '@hero g5 - - - - - eb5 - c5 - - - eb5 - g5 - ab5 - - - - - g5 - eb5 - - - c5 - - - f5 - - - - - d5 - bb4 - - - d5 - f5 - g5 - - - - - - - b5 - - - - - - -', '@hero ab5 - - - g5 - f5 - - - c5 - - - f5 - g5 - - - eb5 - - - c5 - - - - - - - c5 - - - eb5 - - - ab5 - - - g5 - eb5 - g5 - - - f5 - - - d5 - - - b4 - - -'],
      [fb, fb, bl(['c2', 'ab1', 'bb1', 'g1'], 'r.r.o.r.r.r.o.f.', 'growl'), bl(['f1', 'c2', 'ab1', 'g1'], 'rrorrorrorrorofs', 'bass')],
      [d(*['k.hks.hkk.hks.hk']*4), d(*['kkhks.hkk.hks.hh']*4), d(*['k.h.s.h.k.h.s.h.']*3, 'k.h.s.s.ssssttcc'), d(*['kkhks.hkk.hks.ss']*4)])
    # ---- 9 SHOP: "Resupply" (A minor 7, relaxed)
    song(8,
      [pd([('a3', 'min'), ('f3', 'maj'), ('c4', 'maj'), ('g3', 'maj')]), rl([('a3', 'min'), ('f3', 'maj'), ('c4', 'maj'), ('g3', 'maj')], '0.2.1.3.2.1.0.1.', 'pluck', 12)],
      ['@soft e5 - - - - - d5 - c5 - - - a4 - - - . . a4 - c5 - - - f5 - - - e5 - - - e5 - - - - - d5 - e5 - - - g5 - - - d5 - - - - - - - b4 - - - - - . .', '@soft c5 - - b4 - - a4 - - - e4 - a4 - c5 - a4 - - - f4 - - - c5 - - - a4 - - - g4 - - c5 - - e5 - - - d5 - c5 - g4 - b4 - - - d5 - - - g4 - - - - - . .'],
      [bl(['a1', 'f1', 'c2', 'g1'], 'r..r..o...r.f...', 'sub')]*2,
      [d(*['k...h..hs...h...']*4), d(*['k..hh..hs..hh.h.']*4)])
    # ---- 10 END: "Daylight" (G major)
    ch = [('g3', 'maj'), ('d3', 'maj'), ('e3', 'min'), ('c3', 'maj')]
    song(8,
      [rl(ch, '0123210301232103', 'pluck', 12), rl(ch, '0123210301232103', 'pluck', 12)],
      ['@hero g4 - - - b4 - - - d5 - - - - - b4 - a4 - - - f#4 - - - d4 - - - - - - - g4 - - - b4 - - - e5 - - - - - d5 - c5 - - - e5 - - - g5 - - - f#5 - - -', '@hero g5 - - - - - f#5 - g5 - - - d5 - - - f#5 - - - - - e5 - d5 - - - a4 - - - b4 - - - e5 - - - g5 - - - b5 - - - c6 - - - b5 - - - a5 - - - f#5 - - -'],
      [bl(['g1', 'd2', 'e2', 'c2'], 'r-----r-o---f---', 'sub'), bl(['g1', 'd2', 'e2', 'c2'], 'r.r.o.r.r.r.o.f.', 'bass2')],
      [d(*['k...h...s...h...']*4), d(*['k.h.s.h.k.hks.h.']*4)])
    # ---- 11 GAME OVER / 12 CLEAR (one shot)
    song(8, ['@pmin d4 - - - - - - - @pmaj bb3 - - - - - - - @pmin g3 - - - - - - - @pdim c#4 - - - - - - - @pmin d4 - - - - - - - - - - - - - - -'], ['@lead a4 - - - f4 - - - d4 - - - f4 - - - bb4 - - - g4 - - - e4 - - - c#4 - - - d4 - - - - - - - - - - - - - - -'], ['@growl d2 - - - - - - - bb1 - - - - - - - g1 - - - - - - - a1 - - - - - - - d1 - - - - - - - - - - - - - - -'], [d('k.......k.......', 'k.......k...t.t.', 'c...............')], loop=False)
    song(6, ['@pmaj g3 - - - - - @pmaj a3 - - - - - @pmaj b3 - - - - - - - - - - - - - - - - - - -'], ['@hero d5 - b4 - d5 - e5 - c#5 - e5 - f#5 - - - d#5 - - - b5 - - - - - - - - - - -'], ['@bass g1 g1 g2 g1 g2 g1 a1 a1 a2 a1 a2 a1 b1 - - - b1 - - - b1 - - - - - - - - - - -'], [d('k.s.k.k.s.k.k...', 's...c...........')], loop=False)

# ------------------------------------------------ sound effects
def hz(f): return max(0, min(2047, int(2048-131072/f)))
FXD = bytearray(); FXT = []
def fx(pri, p1=None, p4=None):
    a = b = 0xFFFF
    if p1:
        a = len(FXD)
        for (t, sw, du, env, f) in p1: x = hz(f); FXD.extend((t, sw, du, env, x & 255, (x >> 8) | 0x80))
        FXD.append(0); FXD.extend([0]*5)
    if p4:
        b = len(FXD)
        for (t, env, poly) in p4: FXD.extend((t, env, poly))
        FXD.append(0); FXD.extend([0]*2)
    FXT.append([pri, a & 255, a >> 8, b & 255, b >> 8])
def sfxs():
    fx(2, None, [(2, 0xA1, 0x21), (3, 0x71, 0x33)])                                   # rifle
    fx(3, None, [(2, 0xF1, 0x32), (3, 0xD2, 0x43), (8, 0x92, 0x54)])                  # shotgun
    fx(2, None, [(4, 0x59, 0x42), (3, 0x61, 0x51)])                                   # flame
    fx(3, [(8, 0x1B, 0x40, 0xA1, 1900)], None)                                        # laser
    fx(4, [(6, 0x1C, 0x80, 0xC1, 520), (10, 0x1D, 0x80, 0x93, 300)], [(6, 0x62, 0x55)])  # plasma
    fx(4, [(5, 0x15, 0x00, 0x91, 200)], [(3, 0xC1, 0x34), (14, 0xA3, 0x46)])          # rocket
    fx(3, [(3, 0, 0x40, 0x91, 880), (4, 0, 0x40, 0x81, 1320)], None)                  # smart
    fx(3, [(3, 0x14, 0x00, 0x91, 1400), (5, 0x1C, 0x00, 0x71, 1000)], [(3, 0x51, 0x11)])  # disc
    fx(4, [(2, 0, 0x00, 0xA1, 300), (2, 0, 0x00, 0xA1, 1500), (2, 0, 0x00, 0x91, 260), (3, 0, 0x00, 0x81, 1900)], [(8, 0xA1, 0x1A)])  # arc
    fx(7, None, [(3, 0xF7, 0x35), (6, 0xE3, 0x56), (22, 0xC4, 0x67)])                 # boom
    fx(1, [(3, 0x1A, 0x80, 0x71, 420)], None)                                         # hit
    fx(3, [(6, 0x1C, 0x40, 0xA1, 340)], [(3, 0xA1, 0x52), (7, 0x82, 0x63)])           # kill
    fx(8, [(5, 0x1A, 0x80, 0xF1, 640), (10, 0x1B, 0x80, 0xC2, 380)], [(8, 0xA2, 0x54)])  # hurt
    fx(3, None, [(3, 0x39, 0x34), (4, 0x71, 0x23), (6, 0x61, 0x12)])                  # roll
    fx(4, [(4, 0x14, 0x00, 0x81, 1800)], [(3, 0x91, 0x10), (4, 0x61, 0x02)])          # knife
    fx(5, [(4, 0, 0x80, 0xA1, 660), (8, 0, 0x80, 0xA2, 990)], None)                   # pickup
    fx(4, [(3, 0, 0x40, 0x81, 1568), (7, 0, 0x40, 0x81, 2093)], None)                 # tag
    fx(6, [(4, 0, 0x80, 0xB1, 392), (4, 0, 0x80, 0xB1, 523), (4, 0, 0x80, 0xB1, 659), (12, 0, 0x80, 0xB2, 784)], None)  # weapon
    fx(4, [(10, 0x15, 0x80, 0x82, 130)], [(12, 0x92, 0x47), (6, 0xA1, 0x55)])         # door
    fx(6, [(14, 0x25, 0x40, 0xC7, 440), (14, 0x2D, 0x40, 0xC7, 760)], None)           # alarm
    fx(2, [(7, 0x1B, 0x80, 0x71, 500)], None)                                         # enemy shot
    fx(3, [(3, 0, 0x40, 0x81, 1046)], None)                                           # menu move
    fx(5, [(3, 0, 0x80, 0xA1, 784), (9, 0, 0x80, 0xA2, 1175)], None)                  # ok
    fx(5, [(5, 0, 0x80, 0xA1, 196), (9, 0, 0x80, 0xA1, 147)], None)                   # no
    fx(3, [(9, 0x16, 0x80, 0x82, 260)], None)                                         # throw
    fx(7, [(4, 0, 0x80, 0xB1, 523), (4, 0, 0x80, 0xB1, 784), (4, 0, 0x80, 0xB1, 1046), (14, 0, 0x80, 0xB3, 1568)], None)  # save
    fx(7, [(10, 0x1E, 0xC0, 0xF7, 180), (18, 0x2F, 0xC0, 0xD3, 120)], [(28, 0xB4, 0x5C)])  # roar
    fx(3, [(3, 0, 0x00, 0x71, 1200)], [(2, 0x61, 0x20)])                              # dry fire
def sfx_new():
    fx(2, [(3, 0, 0x00, 0x91, 2090), (6, 0, 0x00, 0x71, 1660)], [(2, 0x71, 0x00)])       # tink: armour
    fx(9, [(4, 0x15, 0x00, 0xC1, 1500), (5, 0x1B, 0x40, 0xE1, 420), (10, 0x1D, 0x80, 0xC2, 210)], [(3, 0xF1, 0x11), (4, 0xE1, 0x52), (14, 0xC2, 0x64)])  # finishing move
    fx(9, [(12, 0x3C, 0x80, 0xF7, 900), (26, 0x5D, 0x80, 0xC4, 420)], [(30, 0x0C, 0x46)])  # time slows
    fx(5, [(4, 0, 0x80, 0xB1, 880), (4, 0, 0x80, 0xB1, 622), (9, 0x1C, 0x80, 0xB2, 440)], None)  # on its knees
    fx(6, [(3, 0, 0x40, 0xB1, 784), (3, 0, 0x40, 0xB1, 988), (9, 0, 0x40, 0xB2, 1175)], None)  # chain level up
def carr(n, b, ty='uint8_t'): return 'const %s %s[] = {\n%s\n};\n' % (ty, n, ',\n'.join(','.join(map(str, b[i:i+32])) for i in range(0, len(b), 32)))
def main():
    build(); sfxs(); sfx_new(); os.makedirs(OUT, exist_ok=True)
    ib = [v for _, (k, t) in I.items() for v in t]; arp = [v for a in ARPS for v in (*a, 0)]; dr = [v for t in DR.values() for v in t]
    parts = [('mus_data', list(DATA)), ('mus_songs', [v for s in SONGS for v in s]), ('mus_inst', ib), ('mus_arps', arp), ('mus_drums', dr), ('mus_waves', list(WAVES)), ('sfx_data', list(FXD)), ('sfx_tab', [v for s in FXT for v in s])]
    open(os.path.join(OUT, 'music.c'), 'w').write('#pragma bank 7\n#include <stdint.h>\n'+''.join(carr(n, b) for n, b in parts)+carr('mus_freq', FREQ, 'uint16_t'))
    open(os.path.join(OUT, 'music.h'), 'w').write('#ifndef MUSIC_H\n#define MUSIC_H\n#include <stdint.h>\n'+''.join('extern const uint8_t %s[];\n' % n for n, _ in parts)+'extern const uint16_t mus_freq[];\n#endif\n')
    print('  music: %d songs, %d effects, %d bytes' % (len(SONGS), len(FXT), sum(len(b) for _, b in parts)+192)); assert len(FXT) == 33, len(FXT)
if __name__ == '__main__': main()
