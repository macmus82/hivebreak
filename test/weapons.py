"""Every special weapon against a wall of dummies: damage per second, reach, ammunition, and that it really hurts a boss."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); from gb import *
N = ['RIFLE', 'SHOTGUN', 'FLAME', 'LASER', 'PLASMA', 'ROCKET', 'CHAINGUN', 'TRI-GUN', 'SMART', 'DISC', 'ARC']; I = []; bad = 0
g = GB(); g.play()
for i in range(224):
    if g.g('rflag', i) and 1 <= i % 16 <= 14 and 3 <= i//16 <= 11: g.w('rflag', 0, i)
def put(i, x, y, hp=250):
    g.w('e_type', 0, i); g.w16('e_x', x << 8, i); g.w16('e_y', y << 8, i); g.w('e_px', x, i); g.w('e_py', y, i); g.w('e_hp', hp, i); g.w('e_low', 0, i); g.w('e_crip', 0, i); g.w('e_ai', 0, i); g.w('e_hid', 0, i); g.w('e_stun', 200, i); g.w('e_st', 2, i)
for w in range(11):
    out = []
    for dist in (30, 55, 85):
        g.run(60, '')
        for i in range(14): g.w('b_type', 0, i)
        for n, v in (('p_x', 70), ('p_y', 124)): g.w16(n, v << 8)
        g.w('p_px', 70); g.w('p_py', 124); g.w('p_inv', 200); g.w('p_wpn', w); g.w16('p_wammo', 200); g.w16('p_ammo', 90); g.w('p_cd', 0); g.w('p_ang', 8); g.w('p_face', 2)
        put(0, 70+dist, 124); put(1, 70+dist+14, 110); put(2, 70+dist+14, 138); g.w('n_en', 3); d = 0; a0 = g.g16('p_wammo') if w else g.g16('p_ammo')
        for t in range(60):
            g.run(1, 'b'); g.w('p_mcd', 5)
            for i in range(3): d += 250-g.g('e_hp', i); put(i, *(((70+dist, 124), (70+dist+14, 110), (70+dist+14, 138))[i]))
            if dist == 55 and t == 24: I.append(g.shot())
        out.append((d, a0-(g.g16('p_wammo') if w else g.g16('p_ammo'))))
        for i in range(3): g.w('e_st', 0, i)
        g.w('n_en', 0)
    ok = out[0][0] > 20 and out[1][0] > 20; bad += not ok
    print('%-9s %s  dps at 30/55/85 px: %3d %3d %3d   rounds per second: %d' % (N[w], 'ok  ' if ok else 'FAIL', out[0][0], out[1][0], out[2][0], out[1][1]))
print('failed:', bad)
if len(sys.argv) > 1: sheet(I, 4, sys.argv[1], 1)
