"""Direct checks of the one-thumb twin-stick scheme, through the joypad only."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); from gb import *
S16 = lambda v: (v ^ 0x8000)-0x8000
D8 = {'d': 0, 'dr': 1, 'r': 2, 'ur': 3, 'u': 4, 'ul': 5, 'l': 6, 'dl': 7}
ok = bad = 0; I = []
def check(name, cond, info=''):
    global ok, bad; ok += bool(cond); bad += not cond; print(('ok   ' if cond else 'FAIL ')+name, info)
g = GB(); g.play(); BASE = None
def reset(x=128, y=128, enemy=None, et=8):
    """marine at x,y in the empty start room; optionally one harmless alien (a turret that never gets to shoot)"""
    g.run(30, ''); g.w('slow', 0); g.w('p_inv', 0); g.w('p_hp', 8); g.w('p_gren', 3); g.w16('p_ammo', 90); g.w('p_wpn', 0); g.w('p_rcd', 0)
    for i in range(14): g.w('b_type', 0, i)
    for i in range(12): g.w('e_st', 0, i)
    g.w('n_en', 0)
    for i in range(224): g.w('rflag', 0 if (g.g('rflag', i) and 1 <= i % 16 <= 14 and 3 <= i//16 <= 11) else g.g('rflag', i), i)     # no cover
    for n, v in (('p_x', x), ('p_y', y)): g.w16(n, v << 8)
    g.w('p_px', x); g.w('p_py', y)
    if enemy: place(0, *enemy, et)
    g.run(2, '')
def place(i, x, y, et=8, hp=250):
    g.w('e_type', et, i); g.w16('e_x', x << 8, i); g.w16('e_y', y << 8, i); g.w('e_px', x, i); g.w('e_py', y, i); g.w('e_hp', hp, i)
    for n in ('e_ai', 'e_stun', 'e_crip', 'e_low', 'e_hid', 'e_flash', 'e_inv', 'e_t'): g.w(n, 0, i)
    g.w('e_cd', 255, i); g.w('e_st', 2, i); g.w('n_en', sum(g.g('e_st', k) > 0 for k in range(12)))
def pos(): return g.g16('p_x')/256, g.g16('p_y')/256
def shots(): return [(g.g('b_ang', i), S16(g.g16('b_vx', i)), S16(g.g16('b_vy', i))) for i in range(14) if g.g('b_type', i)]
def newest(): return max(((g.g('b_t', i), g.g('b_ang', i)) for i in range(14) if g.g('b_type', i)), default=(0, 99))[1]
def near(a, b): d = (a-b) & 31; return min(d, 32-d)
def step(n, k, keep=None):
    out = []
    for _ in range(n): g.run(1, k); g.w('e_cd', 255); g.w('e_hp', 250); out += shots()
    return out
# 1. every walking direction x an alien in every direction: legs obey the pad, bullets go to the alien
import math
worst = 0; fail = []
for mk, md in D8.items():
    for ed in range(8):
        a = ed*math.pi/4; ex, ey = 128+int(70*math.sin(a)), 122+int(62*math.cos(a)); reset(128, 122, (ex, ey)); p0 = pos(); s = step(26, mk+'b'); p1 = pos()
        dx, dy = p1[0]-p0[0], p1[1]-p0[1]; mv = (round(math.atan2(dx, dy)/(math.pi/4))) % 8; dist = math.hypot(dx, dy)
        fin = [x[0] for x in shots()]; want = round(math.atan2(ex-p1[0], ey-p1[1])/(math.pi/16)) % 32; e = near(g.g('p_ang'), want); e = e if fin or math.hypot(ex-p1[0], ey-p1[1]) < 44 else 99      # point blank: every round lands at once
        if mv != md or dist < 15 or e > 2: fail.append((mk, ed, mv, round(dist), fin, want))
check('walk 8 ways x alien in 8 directions: legs follow the pad, shots follow the alien (64 cases)', not fail, fail[:3])
# 2. the gun keeps tracking while the marine circles it
reset(100, 120, (150, 120)); errs = []
for k in ('u', 'ur', 'r', 'dr', 'd', 'dl', 'l'):
    step(14, k+'b'); p = pos(); want = round(math.atan2(150-p[0], 120-p[1])/(math.pi/16)) % 32; errs.append(near(g.g('p_ang'), want))
check('tracks one alien while circling', max(errs) <= 2, errs); I.append(g.shot())
# 3. hold A + flick: legs keep running right, gun goes where the pad points
for f, fd in (('u', 4), ('ul', 5), ('l', 6), ('d', 0), ('dl', 7)):
    reset(60, 124); step(8, 'rb'); p0 = pos(); step(3, 'rab'); step(30, f+'ab'); p1 = pos(); s = shots(); an = {x[0] for x in s}
    good = p1[0]-p0[0] > 25 and abs(p1[1]-p0[1]) < 3 and near(newest(), fd*4) <= 1 and g.g('p_face') == fd
    if f in ('u', 'l'): I.append(g.shot())
    # 4. let go of A with B still held: the gun stays there, the pad drives the legs again
    p2 = pos(); step(3, 'b'); step(30, 'lb' if f != 'l' else 'ub'); p3 = pos(); stay = near(g.g('p_ang'), fd*4) == 0 and (p2[0]-p3[0] > 20 if f != 'l' else p2[1]-p3[1] > 20)
    check('run right, hold A + %-2s: gun turns, legs keep going; release A: gun stays, legs free' % f, good and stay, '' if good and stay else (p0, p1, an, g.g('p_face'), p3, g.g('p_ang')))
# 5. and with no B: A + pad alone fires as well
reset(60, 124); step(8, 'r'); step(3, 'ra'); s = step(20, 'ua'); check('hold A + pad fires without B', len(s) > 0 and near(s[-1][0], 16) <= 1); check('  no roll came out of the gesture', g.g('p_st') == 0)
# 6. taps
reset(60, 124); step(6, 'r'); step(3, 'ra'); step(2, 'r'); st = g.g('p_st'); step(16, 'r'); check('tap A while moving = roll', st == 1 or g.g('p_st') == 1, (st, pos()))
reset(); n = g.g('p_gren'); step(3, 'a'); step(3, ''); check('tap A standing still = grenade', g.g('p_gren') == n-1 and 12 in g.arr('b_type', 14))
reset(); n = g.g('p_gren'); step(3, 're'); step(3, 'r'); check('SELECT = grenade while running', g.g('p_gren') == n-1)
reset(60, 124); step(6, 'r'); step(2, 'ra'); step(1, 'r'); g.w('p_hp', 8); check('roll is invulnerable from the first frames', g.g('p_inv') > 8, g.g('p_inv'))
# 7. switching: release after a burst and press again moves on to the second alien
reset(128, 124); place(0, 168, 124); place(1, 84, 124); g.w('p_ang', 8); step(30, 'b'); a = g.g('p_tgt'); step(6, ''); step(10, 'b'); b = g.g('p_tgt'); check('release + press again = next alien', a != b and a < 12 and b < 12, (a, b))
step(3, ''); step(3, 'b'); step(3, ''); step(3, 'b'); c = g.g('p_tgt'); check('mashing B does not switch', c == b or c == a, (b, c))
# 8. no target: it still fires, the way you walk
reset(); s = step(20, 'ub'); check('nobody around: fires where you walk', s and near(s[-1][0], 16) == 0)
# 9. assist off
reset(128, 124, (170, 124)); g.w('p_manual', 1); step(6, 'u'); s = step(24, 'b'); an = {x[0] for x in s}; check('aim assist off: straight ahead only', an and all(near(x, 16) == 0 for x in an), an)
p0 = pos(); s = step(20, 'lb'); check('  and strafing keeps the gun fixed', near(shots()[-1][0], 16) == 0 and p0[0]-pos()[0] > 15); g.w('p_manual', 0)
# 10. finishing move
reset(128, 124); place(0, 156, 124, 3, 5); g.w('e_crip', 1); g.w('e_stun', 150); g.w16('p_ammo', 40); k = g.g16('kills'); st = 0
for _ in range(24):
    g.run(1, 'b'); st |= g.g('p_st') == 3
    if g.n % 3 == 0 and len(I) < 9 and st: I.append(g.shot())
check('crippled alien: lunge, kill, ammo back', st and g.g16('kills') == k+1 and g.g16('p_ammo') > 45, (st, g.g16('kills')-k, g.g16('p_ammo')))
# 11. hand aimed rounds pierce a line, computer aimed ones stop at the first body
reset(60, 124); place(0, 100, 124, 0, 250); place(1, 130, 124, 0, 250); g.w('e_stun', 250, 0); g.w('e_stun', 250, 1); g.run(20, 'b'); r = (250-g.g('e_hp', 0), 250-g.g('e_hp', 1))
reset(60, 124); place(0, 100, 124, 0, 250); place(1, 130, 124, 0, 250); g.w('e_stun', 250, 0); g.w('e_stun', 250, 1); g.run(2, 'ub'); g.run(2, 'uab'); g.run(24, 'rab'); q = (250-g.g('e_hp', 0), 250-g.g('e_hp', 1))
check('hand aim pierces, auto aim does not', r[0] > 0 and r[1] == 0 and q[0] > 0 and q[1] > 0, (r, q))
print('%d ok, %d failed' % (ok, bad))
if len(sys.argv) > 1: sheet(I, 3, sys.argv[1], 2)
