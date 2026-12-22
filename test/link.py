"""Two consoles, one cable: connect, play co-op with a bot on each side, compare the whole simulation. link.py <seed> <ppm clock difference> [sheet] [seconds]"""
import sys, os, time; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import gb, sameboy; gb.GB = sameboy.SB
from bot import *; from sameboy import SB, L, sheet
seed, ppm = int(sys.argv[1]), int(sys.argv[2]); GOD = os.environ.get('GOD'); secs = float(sys.argv[4]) if len(sys.argv) > 4 else 45; I = []
a = SB(); b = SB(); L.m_run(b.m, 7+seed % 5); L.m_link(a.m, b.m); a.peer = b; a.ppm = ppm; T = [a, b]
def both(n, ka=None, kb=None):
    if ka is not None: a.hold(ka)
    if kb is not None: b.hold(kb)
    a.run(n); b.n += n
def tap(ka, kb, after=14): both(4, ka, kb); both(after, '', '')
def pair():
    im = Image.new('RGB', (324, 144), (90, 90, 90)); im.paste(a.shot(), (0, 0)); im.paste(b.shot(), (164, 0)); I.append(im)
from PIL import Image
both(260, '', ''); tap('s', 's', 20); tap('d', 'd'); tap('a', 'a', 60); pair()
both(10+seed*3); tap('a', '', 60); print('link_on', a.g('link_on'), b.g('link_on'), 'me', a.g('me'), b.g('me')); pair()
tap('s', 's', 30); pair(); k = 0
while not (a.g('playing') and b.g('playing') and not a.g('black') and not b.g('black')) and k < 120: tap('a', 'a' if k % 2 else '', 12); k += 1
print('playing after', k, 'taps; coop', a.g('coop'), b.g('coop')); pair()
# everything the simulation owns must be identical at the same simulated frame
names = [('joy', 2), ('p_face', 2), ('p_st', 2), ('p_t', 2), ('p_inv', 2), ('slow', 1), ('hitstop', 1), ('p_x', 4), ('p_y', 4), ('p_hp', 2), ('p_ammo', 4), ('p_ang', 2), ('e_st', 12), ('rs', 2), ('kills', 2), ('w_type', 25), ('cur', 1), ('k_type', 8), ('b_type', 14)]
names.append(('aliens', 0))
for g in (a, b): L.m_idle(g.m, g.a('vsync_n'), g.a('vsync_n')+40)      # only when it is idling until the next frame
SN = {a: L.m_snap(a.m), b: L.m_snap(b.m)}
def rd(g, n, k): q = g.a(n)-0xC000; return tuple(SN[g][q:q+k])      # memory as it was at that console's own last vblank, when its frame is finished
def state(g):
    st = rd(g, 'e_st', 12); x, y, h, t = (rd(g, n, 12) for n in ('e_px', 'e_py', 'e_hp', 'e_type')); return tuple(rd(g, n, k) for n, k in names[:-1])+(tuple((x[i], y[i], h[i], t[i]) for i in range(12) if st[i]),)
A = Bot(a, 0, seed=seed); B = Bot(b, 1, seed=seed+50); t0 = time.time(); bad = 0; cmp_ = 0; hist = {}; f0 = a.n; s0 = L.m_ser(a.m)+L.m_ser(b.m); fr0 = a.g16('frames16'); seen = set(); snap = 0; lost = 0; menus = 0; ended = 0; gf = vf = 0
while time.time()-t0 < secs:
    if a.g('link_lost') or b.g('link_lost'): lost = a.g('link_lost') or b.g('link_lost'); break
    if not a.g('link_on') or not b.g('link_on'): ended = 1; break
    seen.add((a.g('area')+1, a.g('boss_on')))
    if not (a.g('playing') and b.g('playing')) or a.g('black') or b.g('black'):
        if not a.g('playing') and not b.g('playing'): menus += 1; both(3, 'ad'[menus & 1], 'da'[menus & 1]); both(7, '', '')
        else: both(3, '', '')
        continue
    fa = a.g16('frames16'); ka = A.think(); kb = B.think(); a.hold(ka); b.hold(kb)
    for _ in range(4):
        both(1)
        for g, o in ((a, 0), (b, 1)): fr = rd(g, 'frames16', 2); hist.setdefault((fr[0] | fr[1] << 8, rd(g, 'area', 1)[0]), {})[o] = state(g)
    if GOD and len({x for g in (a, b) for x in (g.g16('frames16'), rd(g, 'frames16', 2)[0] | rd(g, 'frames16', 2)[1] << 8)}) == 1:      # same change on both at the same simulated frame
        for g in (a, b):
            for n, i, v in (('p_hp', 0, 200), ('p_hp', 1, 200), ('p_ammo', 0, 250), ('p_ammo', 2, 250)): g.pb.memory[g.a(n)+i] = v
    for key in list(hist)[:-6]:
        h = hist.pop(key)
        if len(h) == 2: cmp_ += 1; bad += h[0] != h[1]; 
        if len(h) == 2 and h[0] != h[1] and bad < 4: print('DIFF at', key, [(n[0], x, y) for n, x, y in zip(names, h[0], h[1]) if x != y][:6], 'bad bytes', a.g('lk_bad'), b.g('lk_bad'))
    gf += (a.g16('frames16')-fa) & 0xFFFF; vf += 4
    if a.n-snap > 1500 and len(I) < 16: snap = a.n; pair()
fr = (a.g16('frames16')-fr0) & 0xFFFF
print('seed %d ppm %d: %s  area %d, %d kills, saved %d | compared %d frames, %d differ | in play: %d game frames in %d video frames = %d%% speed, reached %s' % (seed, ppm, 'LINK LOST (%d)' % lost if lost else ('ended, last link error %d/%d' % (a.g('lk_why'), b.g('lk_why'))) if ended else 'ok', a.g('area')+1, a.g16('kills'), a.g('saved'), cmp_, bad, gf, vf, 100*gf/max(1, vf), ' '.join('%d%s' % (x, 'B' if y else '') for x, y in sorted(seen))), 'bad bytes', a.g('lk_bad'), b.g('lk_bad'))
pair()
if len(sys.argv) > 3 and sys.argv[3] != '-': sheet(I, 3, sys.argv[3], 1)
