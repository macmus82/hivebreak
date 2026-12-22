"""Co-op special cases on two linked consoles: cable.py pause|down|over|cut|cutmenu [sheet]"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import gb, sameboy; gb.GB = sameboy.SB
from PIL import Image; from sameboy import SB, L, sheet; from bot import *
what = sys.argv[1]; I = []; bad = 0
a = SB(); b = SB(); L.m_run(b.m, 9); L.m_link(a.m, b.m); a.peer = b; a.ppm = 30
def both(n, ka=None, kb=None):
    if ka is not None: a.hold(ka)
    if kb is not None: b.hold(kb)
    a.run(n); b.n += n
def tap(ka, kb, after=14): both(4, ka, kb); both(after, '', '')
def pair(): im = Image.new('RGB', (324, 144), (90, 90, 90)); im.paste(a.shot(), (0, 0)); im.paste(b.shot(), (164, 0)); I.append(im)
def ok(c, t): global bad; print('ok  ' if c else 'FAIL', t); bad += not c
def poke(n, v, i=0):
    for g in (a, b): g.pb.memory[g.a(n)+i] = v
def same(): return a.g('p_hp') == b.g('p_hp') and a.g('p_hp', 1) == b.g('p_hp', 1) and a.g16('kills') == b.g16('kills')
both(260, '', ''); tap('s', 's', 20); tap('d', 'd'); tap('a', 'a', 60); both(13); tap('a', '', 60); tap('s', 's', 30); k = 0
if what == 'cutmenu': L.m_cut(a.m, b.m); a.peer = None
while what != 'cutmenu' and not (a.g('playing') and b.g('playing') and not a.g('black') and not b.g('black')) and k < 120: tap('a', 'a' if k % 2 else '', 12); k += 1
def alone(n):
    if a.peer: both(n)
    else: a.run(n); b.run(n)
if what == 'pause':
    A = Bot(a, 0, seed=1); B = Bot(b, 1, seed=2)
    for r in range(6):
        for _ in range(60):
            if a.g('playing') and b.g('playing'): a.hold(A.think()); b.hold(B.think())
            both(4)
        calm = 0
        while calm < 90:      # not in the middle of a room change: START is ignored there
            c = a.g('cur'); both(3, '', ''); calm = calm+3 if a.g('playing') and b.g('playing') and not a.g('black') and a.g('cur') == c else 0
        f = a.g16('frames16'); e = [a.g('e_px', i) for i in range(12)]; tap('s' if r % 2 else '', '' if r % 2 else 's', 60); e1 = [a.g('e_px', i) for i in range(12)]; both(60); pair()
        ok(e1 == [a.g('e_px', i) for i in range(12)], 'round %d: aliens stand still while the map is open' % r)
        tap('' if r % 2 else 's', 's' if r % 2 else '', 60); ok(a.g('win_y') == 127 and b.g('win_y') == 127 and a.g('link_on') and b.g('link_on') and same(), 'round %d: the other player closed it, both consoles agree' % r)
if what in ('down', 'over'):
    both(60, '', '')
    while a.g16('frames16') != b.g16('frames16'): both(1)
    down = [0, 0]; n = 0
    A = Bot(a, 0, seed=3); B = Bot(b, 1, seed=4); up = 0
    while n < 9000 and not (what == 'over' and all(down) and not a.g('playing') and not b.g('playing')):
        if a.g('playing') and b.g('playing') and not a.g('black'):
            still = n > 600 and a.g('n_en')      # stand there and take it
            a.hold('' if still else A.think()); b.hold('' if still and what == 'over' else B.think())
            if n > 600 and a.g16('frames16') == b.g16('frames16') and not down[0]: poke('p_hp', 1); poke('p_hp', 1 if what == 'over' else 200, 1)
            if what == 'down' and down[0]:      # walk to the fallen partner
                dx, dy = a.g('p_px')-b.g('p_px', 1), a.g('p_py')-b.g('p_py', 1); b.hold(('r' if dx > 3 else 'l' if dx < -3 else '')+('d' if dy > 3 else 'u' if dy < -3 else '')+'b')
        both(3); n += 3
        if what == 'over' and down[0] and not down[1] and a.g16('frames16') == b.g16('frames16'): poke('p_hp', 1, 1)
        for i in (0, 1):
            if a.g('p_st', i) == 2 and not down[i]: down[i] = n; both(20); n += 20; pair()
        if what == 'down' and down[0] and a.g('p_st') != 2: up = n; both(20); pair(); break
    print('down at', down, 'up at', up, 'frames', n, 'playing', a.g('playing'), b.g('playing'), 'kills', a.g16('kills'), 'p_st', a.arr('p_st', 2), 'hp', a.arr('p_hp', 2), 'room', a.g('cur'))
    if what == 'down': ok(up and same() and a.g('link_on') and b.g('link_on'), 'fallen marine was revived by the partner on both consoles')
    else:
        both(120, '', ''); pair(); ok(down[0] and down[1], 'both went down'); c = a.g('continues'); tap('', 'a', 200); pair()
        ok(a.g('playing') and b.g('playing') and a.g('continues') == c-1 == b.g('continues') and same() and a.g('link_on'), 'guest pressed A: both continue, one credit used')
        for _ in range(3): tap('b', 'b')
        ok(same() and a.g('link_on') and b.g('link_on'), 'still linked')
if what == 'cut':
    both(200, '', ''); L.m_cut(a.m, b.m); a.peer = None
if what[:3] == 'cut':
    for t in range(12):
        a.run(30, ''); b.run(30, '')
        if t in (0, 5, 8, 11): pair()
    print('last error', a.g('lk_why'), b.g('lk_why'), 'lost', a.g('link_lost'), b.g('link_lost'), 'on', a.g('link_on'), b.g('link_on'))
    ok(all(g.g('lk_why') or g.g('link_lost') for g in (a, b)), 'both consoles noticed the missing cable')
    for _ in range(4): a.run(4, 'a'); a.run(60, ''); b.run(4, 'a'); b.run(60, '')
    pair(); ok(not a.g('link_on') and not b.g('link_on'), 'both are back at the title, unlinked')
print('%s: %d failed' % (what, bad))
if len(sys.argv) > 2: sheet(I, 3, sys.argv[2], 1)
