"""modes.py infinite|boss <seed>: play an extra mode with the bot"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); from bot import *
import time
m, seed = sys.argv[1], int(sys.argv[2]); g = GB(); g.run(seed*9, ''); g.play(boss=m == 'boss', infinite=m == 'infinite'); b = Bot(g, seed=seed); t0 = time.time(); I = []; log = []; last = None; seq = 0; done = ''
print(m, 'mode var', g.g('gmode'), 'playing', g.g('playing'))
while time.time()-t0 < 50:
    if not g.g('playing') or g.g('black'):
        if g.g('playing'): g.run(4, ''); continue
        g.run(40, ''); im = g.shot()
        if not g.g('black') and (not I or im.tobytes() != I[-1].tobytes()) and len(I) < 20: I.append(im)
        g.run(3, 'ad'[seq & 1]); g.run(6, ''); seq += 1
        if seq > 12 and done or seq > 60: break
        continue
    seq = 0; b.act(); k = (g.g('stage'), g.g('area'))
    if k != last: last = k; log.append('%s hp%d t%d kind%d' % (k, g.g('p_hp'), g.n//60, g.g('room_kind')))
    if g.g('p_st') == 2 and not done: done = 'died at stage %d' % g.g('stage')
    if g.n % 1801 < 4 and len(I) < 20: I.append(g.shot())
print(m, seed, 'reached', last, 'kills', g.g16('kills'), 'min %.1f' % (g.n/3600), done or 'time limit'); print('   '+' | '.join(log[-40:]))
sheet(I, 5, sys.argv[3], 1)
