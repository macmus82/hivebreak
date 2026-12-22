"""One boss fight: boss.py <area 1-6> <seed> <hard> <style: 0 = only holds fire, 1 = uses openings> [sheet.png]"""
import sys, os, time; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); from bot import *
A, seed, hard, style = map(int, sys.argv[1:5]); g = GB(); g.run(seed*5, ''); g.play(hard=hard); g.w('gmode', 2); assert goto(g, A)
pw = (A-1)//2+1; g.w('p_up', pw, 2); g.w('p_up', 1+A//3, 0); g.w('p_hpmax', 10+A//3*2-2*hard); g.w('p_hp', g.g('p_hpmax'))
b = Bot(g, seed=seed); b.style = bool(style); t0 = time.time(); hits = dmg = stab = slow = 0; hp = g.g('p_hp'); ps = 0; f0 = None; I = []; op = 0; res = 'time'
while time.time()-t0 < 45:
    b.act(); q = g.g('p_hp')
    if g.g('boss_on') and f0 is None: f0 = g.n
    if q < hp: hits += 1; dmg += hp-q
    hp = q
    if q == 0: res = 'DIED boss hp %d/%d' % (g.g16('boss_hp'), g.g16('boss_max')); break
    s = g.g('p_st'); stab += s == 3 and ps != 3; ps = s; slow += g.g('slow') > 116; op += g.g('boss_open') > 0
    if len(sys.argv) > 5 and len(I) < 15 and (s == 3 or g.n % 97 < 5): I.append(g.shot())
    if g.g('area_done') or g.g('area') != A or g.g('room_clear'): res = 'won'; break
print('area %d hard %d style %d seed %d: %-24s %5.1fs hits %d dmg %d/%d stabs %d open %4.1fs close dodges %d gren left %d' % (A+1, hard, style, seed, res, (g.n-(f0 or 0))/60, hits, dmg, g.g('p_hpmax'), stab, op*4/60, slow, g.g('p_gren')))
if I: sheet(I, 5, sys.argv[5], 1)
