"""Room tilesets: every area is painted as 16x16 metatiles (index 0..3 + palette per 8x8)."""
import numpy as np
NAMES = ['FLOOR_A','FLOOR_B','FLOOR_C','FLOOR_D','FLOOR_SH','BLOOD_A','BLOOD_B','HAZARD',
 'CAP_TL','CAP_T','CAP_TR','CAP_L','CAP_R','CAP_BL','CAP_B','CAP_BR','FACE_A','FACE_B','FACE_L','FACE_R',
 'CRATE','BARREL','PILLAR','BLOCK_L','BLOCK_R',
 'DN_L0','DN_R0','DN_L1','DN_R1','ON_L0','ON_R0','ON_L1','ON_R1','DS_L','DS_R','OS_L','OS_R','DW_0','DW_1','OW_0','OW_1','DE_0','DE_1','OE_0','OE_1','PAD','RUBBLE','SCORCH']
MT = {n: i for i, n in enumerate(NAMES)}
P_FLOOR, P_WALL, P_OBJ, P_ACC, P_GORE, P_DOOR, P_ALT, P_HUD = range(8)

def rng(s): return np.random.RandomState(s)
def tnoise(seed, n=16, oct=(4, 8)):
    """tileable value noise 0..1"""
    r = rng(seed); out = np.zeros((n, n)); tot = 0
    for o in oct:
        g = r.rand(o, o); w = 1.0/o*4; tot += w
        for y in range(n):
            for x in range(n):
                fy = y*o/n; fx = x*o/n; y0 = int(fy); x0 = int(fx); ty = fy-y0; tx = fx-x0
                ty = ty*ty*(3-2*ty); tx = tx*tx*(3-2*tx)
                a = g[y0 % o, x0 % o]*(1-tx)+g[y0 % o, (x0+1) % o]*tx; b = g[(y0+1) % o, x0 % o]*(1-tx)+g[(y0+1) % o, (x0+1) % o]*tx
                out[y, x] += w*(a*(1-ty)+b*ty)
    return out/tot
def voro(seed, n=16, k=6):
    r = rng(seed); pts = r.rand(k, 2)*n; d1 = np.full((n, n), 99.); d2 = d1.copy(); idx = np.zeros((n, n), int)
    for i, (py, px) in enumerate(pts):
        for oy in (-n, 0, n):
            for ox in (-n, 0, n):
                yy, xx = np.mgrid[0:n, 0:n]; d = np.hypot(yy-py-oy, xx-px-ox)
                m = d < d1; d2 = np.where(m, d1, np.minimum(d2, d)); idx = np.where(m, i, idx); d1 = np.minimum(d1, d)
    return d1, d2-d1, idx

def A(v=1, n=16): return np.full((n, n), v, np.uint8)
def rect(a, x, y, w, h, v): a[max(0, y):y+h, max(0, x):x+w] = v; return a
def bevel(a, x, y, w, h, base, hi, lo):
    rect(a, x, y, w, h, base); a[y, x:x+w] = hi; a[y:y+h, x] = hi; a[y+h-1, x:x+w] = lo; a[y:y+h, x+w-1] = lo; return a
def G(t): return np.array([[int(c) for c in r] for r in t.split()], np.uint8)

# ---------------------------------------------------------------- floors
def floor_metal(seed):
    a = bevel(A(), 0, 0, 16, 16, 1, 2, 0); [a.__setitem__((y, x), 0) for y in (2, 13) for x in (2, 13)]
    b = bevel(A(), 0, 0, 16, 16, 1, 2, 0)
    for y in range(3, 13, 3):
        for x in range(3, 13, 4):
            xx = x+(y//3 % 2)*2
            if xx < 13: b[y, xx] = 2; b[y+1, min(xx+1, 13)] = 2
    c = bevel(A(), 0, 0, 16, 16, 1, 2, 0); bevel(c, 2, 2, 12, 12, 0, 0, 2)
    for y in range(4, 13, 3): rect(c, 3, y, 10, 1, 2); 
    d = bevel(A(), 0, 0, 16, 16, 1, 2, 0)
    for i in range(16): 
        for j in range(6, 10): d[j, i] = 3 if ((i+j) % 6) < 3 else 0
    return a, b, c, d
def floor_lab(seed):
    def t(v1, v2):
        a = A(); 
        for oy in (0, 8):
            for ox in (0, 8): bevel(a, ox, oy, 8, 8, v1 if (ox+oy) % 16 == 0 else v2, 2, 0 if True else 1)
        return a
    a = t(1, 1); b = t(1, 1); 
    for (y, x) in ((2, 9), (3, 10), (4, 10), (5, 11), (6, 11), (9, 12), (10, 12), (11, 13), (5, 10)): b[y, x] = 0
    c = t(1, 1); bevel(c, 4, 4, 8, 8, 0, 0, 2); 
    for y in (6, 8, 10): rect(c, 5, y, 6, 1, 1)
    d = t(1, 1); rect(d, 0, 7, 16, 2, 3); d[6, :] = 0; d[9, :] = 0
    return a, b, c, d
def floor_rock(seed):
    out = []
    for i in range(4):
        n = tnoise(seed+i*7+1); a = A(1); a[n > .60] = 2; a[n < .36] = 0
        r = rng(seed+i)
        for _ in range((1, 2, 5, 3)[i]):
            y, x = r.randint(2, 12, 2); s = r.randint(2, 4)
            rect(a, x, y, s+1, s, 1); a[y, x:x+s] = 3 if i > 1 else 2; a[y+s, x:x+s+1] = 0; a[y:y+s, x+s] = 0
        if i == 1:
            x = 3
            for y in range(16): a[y, x % 16] = 0; a[y, (x+1) % 16] = 2 if a[y, (x+1) % 16] == 1 else a[y, (x+1) % 16]; x += r.randint(-1, 3)
        # keep edges tile-friendly
        e = np.ones((16, 16), bool); e[1:15, 1:15] = False; a[e & (a == 3)] = 2
        out.append(a)
    return out
def floor_flesh(seed):
    out = []
    for i in range(4):
        d1, dd, idx = voro(seed+i*5, k=(5, 6, 7, 4)[i]); a = A(1)
        a[dd < 1.3] = 0; a[(dd > 3.4)] = 2
        a[(d1 < 1.1)] = 3 if i in (2, 3) else 2
        out.append(a)
    # seamless-ish: borders share a vein
    for a in out: a[0, :] = np.where(np.arange(16) % 5 == 0, 1, 0)
    for a in out: a[:, 0] = np.where(np.arange(16) % 5 == 0, 1, 0)
    return out
def shade(a):  # contact shadow under a north wall
    b = a.copy(); b[0:3] = 0; b[3:6][b[3:6] > 0] -= 1; b[4, 1::2] = np.minimum(b[4, 1::2], 0); return b

# ---------------------------------------------------------------- walls
def wall_metal(kind):
    cap = A(1); cap[0::8, :] = 0; cap[1::8, :] = 2; cap[:, 0] = 0; cap[:, 1] = 2
    face = A(1); face[0] = 3; face[1] = 2; face[14:] = 0; face[13] = 2
    for x in (0, 8): face[2:13, x] = 0; face[2:13, x+1] = 2
    for x in (4, 12): face[4, x] = 3; face[11, x] = 3; face[5, x] = 0; face[12, x] = 0
    fb = face.copy()
    if kind == 0:   # monitor
        bevel(fb, 2, 3, 12, 8, 0, 0, 2)
        for i, y in enumerate((5, 7, 9)): rect(fb, 4, y, (7, 4, 6)[i], 1, 3)
    elif kind == 1:  # locker vents
        for x in (2, 9):
            bevel(fb, x, 2, 6, 11, 2, 3, 0)
            for y in (4, 6): rect(fb, x+1, y, 4, 1, 0)
            fb[9, x+4] = 0
    else:            # pipes
        for y in (3, 8): fb[y] = 3; fb[y+1] = 2; fb[y+2] = 1; fb[y+3] = 0
        for x in (3, 11): rect(fb, x, 2, 2, 11, 2); fb[2:13, x+2] = 0; fb[2:13, x] = 3
    return cap, face, fb
def wall_lab():
    cap = A(2); cap[7] = 1; cap[15] = 1; cap[:, 15] = 1; cap[:, 7] = 1
    face = A(2); face[0] = 3; face[1] = 3; face[8] = 1; face[9] = 0; face[13] = 1; face[14:] = 0; face[2:14, 0] = 1; face[2:8, 1] = 3
    fb = face.copy(); bevel(fb, 3, 2, 10, 6, 0, 1, 3); rect(fb, 4, 3, 8, 1, 1); 
    for i in range(4): fb[6-i, 4+i] = 3; fb[6-i, 9+i if 9+i < 12 else 11] = 2
    return cap, face, fb
def wall_rock(seed):
    n = tnoise(seed); cap = A(1); cap[n > .58] = 2; cap[n < .38] = 0
    d1, dd, idx = voro(seed+2, k=5); face = A(1)
    yy = np.arange(16)[:, None]*np.ones((1, 16))
    face[dd < 1.5] = 0; face[(dd > 2.6) & (yy < 9)] = 2; face[(d1 < 1.8) & (yy < 7)] = 3; face[0] = 3; face[1][face[1] == 1] = 2; face[14:] = 0; face[12:14][face[12:14] > 1] = 1
    fb = face.copy()
    for (x, h) in ((3, 7), (8, 10), (12, 6)):
        rect(fb, x, 2, 3, h, 2); fb[2:2+h, x] = 3; fb[2:2+h, x+2] = 0; fb[2+h, x+1] = 2; fb[3+h, x+1] = 0
    return cap, face, fb
def wall_flesh(seed):
    d1, dd, idx = voro(seed, k=6); cap = A(1); cap[dd < 1.2] = 0; cap[dd > 3.2] = 2
    face = A(1)
    for x in range(16):
        c = (x % 5); v = (0, 2, 3, 2, 1)[c]; face[:, x] = v
    for x in range(16):
        s = int(2+1.5*np.sin(x*1.3)); face[14-s:, x] = 0; face[13-s, x] = 1
    face[0] = 3; face[1] = 2; face[6][face[6] > 1] -= 1; face[7] = np.maximum(face[7], 1)-1
    fb = face.copy(); 
    yy, xx = np.mgrid[0:16, 0:16]; r = np.hypot((yy-7)*1.0, xx-7.5)
    fb[r < 5.6] = 0; fb[(r < 4.6)] = 1; fb[(r < 3.4)] = 2; fb[r < 1.8] = 3; fb[(np.abs(xx-7.5) < 1) & (np.abs(yy-7) < 3)] = 0
    return cap, face, fb

def edge_cap(cap, sides):
    """draw the lip where the wall top meets open floor"""
    a = cap.copy()
    if 'b' in sides: a[13] = 3; a[14] = 2; a[15] = 0
    if 't' in sides: a[0] = 3; a[1] = 2; a[2][a[2] == 2] = 1
    if 'r' in sides: a[:, 13] = 2; a[:, 14] = 3; a[:, 15] = 0
    if 'l' in sides: a[:, 0] = 0; a[:, 1] = 3; a[:, 2] = 2
    return a

# ---------------------------------------------------------------- props (colour 0 of the prop palette = floor tone)
CRATE = G("""
0111111111111110 1333333333333321 1322222222222231 1323111111113231 1321311111131231 1321131111311231 1321113113111231 1321111331111231
1321113113111231 1321131111311231 1323333333333231 1122222222222211 1211111111111121 1212221221222121 1211111111111121 0111111111111110""")
BARREL = G("""
0000111111110000 0011333333221100 0113322222222110 0132211111122210 0132111111112210 0133211111122210 0113332222221110 0121133332211210
0122211111122210 0133222222222210 0133131313132210 0131313131311210 0133222222222210 0122222222222110 0011222222211100 0000111111110000""")
TANK = G("""
0001111111111000 0013333333332100 0132222222222210 0111111111111110 0132222222222210 0121113311112210 0121133331112210 0121132231112210
0121133331112210 0121113311112210 0121111331112210 0121113111112210 0132222222222210 0111111111111110 0133333333332210 0011111111111100""")
CRYSTAL = G("""
0000001100000000 0000013210000000 0000113211000000 0001332221000000 0001332221011000 0011332221132100 0132133221132210 0132213321132210
0132213321332210 0132213321322210 0132221332322110 0113221332322100 0133222332221100 0113322222221110 0011111111111100 0000000000000000""")
COLUMN = G("""
0011111111111100 0133333333322210 0132222222222110 0113333333322110 0011111111111100 0012331221321000 0012331331321000 0012331331321000
0012331221321000 0012331331321000 0012331331321000 0011111111111100 0133333333322210 0132222222222110 0111111111111110 0001111111111000""")
SPIRE = G("""
0000001111000000 0000013322100000 0000133322210000 0000133222210000 0001332211221000 0001322133121000 0001322131121000 0013322211222100
0013322222222100 0013222322222100 0132223322232210 0132233222332210 1322332223322221 1332222223222221 0111221122112110 0001100110011000""")
def block(kind):
    a = np.zeros((16, 32), np.uint8)
    if kind == 'console':
        bevel(a, 0, 0, 32, 16, 2, 3, 1); rect(a, 0, 11, 32, 5, 1); a[11] = 0+1; a[10] = 1
        for x in (2, 12, 22): bevel(a, x, 2, 8, 6, 0, 1, 3); rect(a, x+2, 4, 4, 1, 3); rect(a, x+2, 6, 3, 1, 2)
        for x in range(2, 30, 3): a[13, x] = 3
    elif kind == 'bunk':
        bevel(a, 0, 0, 32, 16, 2, 3, 1); bevel(a, 2, 2, 7, 7, 3, 3, 2); rect(a, 10, 2, 20, 7, 2); a[2, 10:30] = 3; a[5, 10:30] = 1; a[8, 10:30] = 1; rect(a, 0, 11, 32, 5, 1); a[12, 1:31] = 2
    elif kind == 'pads':
        bevel(a, 0, 0, 32, 16, 2, 3, 1); rect(a, 0, 11, 32, 5, 1)
        for x in range(0, 32, 8):
            bevel(a, x, 1, 8, 9, 2, 3, 1); a[4:7, x+3:x+5] = 1
        for x in range(32): a[12:15, x] = 3 if (x % 8) < 4 else 1
    else:
        n = 32; yy, xx = np.mgrid[0:16, 0:32]; r = np.hypot((yy-7.5)/7.6, (xx-15.5)/15.6)
        nz = np.hstack([tnoise(kind*3+5), tnoise(kind*3+6)]); v = r+(nz-.5)*.35
        a[v < 1.02] = 1; a[v < .9] = 2; a[(v < .62) & (yy < 9)] = 3; a[(v < .9) & (yy > 10)] = 1
        a[(nz < .33) & (v < .9)] = 1
    return a[:, :16], a[:, 16:]
SPLAT_A = G("""
0000000000000000 0000000100000000 0001000110001000 0000011111100000 0000111111110000 0100111111110100 0001111111111000 0011111111111100
0001111111111000 0000111111111010 0100111111110000 0000011111100000 0001001111000100 0000000110000000 0000100000010000 0000000000000000""")
SPLAT_B = G("""
0000000000000000 0000001000000000 0010000000001000 0000000110000000 0000011111000010 0000111011100000 0000111111110000 0100011111110000
0000001111011000 0001000110111000 0000000000010000 0000010000000000 0000000001000100 0010000000000000 0000000000000000 0000000000000000""")

def doors():
    """shutter doors. palette P_DOOR: 0 black, 1 dark, 2 steel, 3 lamp"""
    D = {}
    # north, 32x32 closed / open
    c = np.zeros((32, 32), np.uint8); rect(c, 0, 0, 32, 16, 1); c[15] = 2; bevel(c, 0, 12, 32, 20, 1, 2, 0)
    for x in range(4, 28): 
        for y in range(16, 30): c[y, x] = (2, 1, 1, 0)[(y-16) % 4]
    c[16:30, 15] = 0; c[16:30, 16] = 0; rect(c, 6, 13, 20, 2, 3); rect(c, 0, 14, 4, 18, 2); rect(c, 28, 14, 4, 18, 2); c[14:32, 3] = 0; c[14:32, 28] = 0; c[30:] = 0
    o = c.copy(); rect(o, 4, 15, 24, 17, 0)
    for y in range(20, 32, 3): rect(o, 5, y, 22, 1, 1)
    D['DN'] = c; D['ON'] = o
    # south 32x16
    c = np.zeros((16, 32), np.uint8); rect(c, 0, 0, 32, 16, 1); c[0] = 2; rect(c, 4, 2, 24, 8, 1)
    for x in range(4, 28): 
        for y in range(1, 11): c[y, x] = (2, 1, 0)[(y-1) % 3]
    c[1:11, 15:17] = 0; rect(c, 6, 12, 20, 2, 3); rect(c, 0, 0, 4, 16, 2); rect(c, 28, 0, 4, 16, 2); c[:, 3] = 0; c[:, 28] = 0
    o = c.copy(); rect(o, 4, 0, 24, 12, 0)
    for y in range(1, 12, 3): rect(o, 5, y, 22, 1, 1)
    D['DS'] = c; D['OS'] = o
    # west 16x32
    c = np.zeros((32, 16), np.uint8); rect(c, 0, 0, 16, 32, 1); c[:, 15] = 2
    for y in range(4, 28):
        for x in range(5, 15): c[y, x] = (0, 1, 2)[(x-5) % 3]
    c[15:17, 5:15] = 0; rect(c, 2, 6, 2, 20, 3); rect(c, 0, 0, 16, 4, 2); rect(c, 0, 28, 16, 4, 2); c[3] = 0; c[28] = 0
    o = c.copy(); rect(o, 4, 4, 12, 24, 0)
    for x in range(5, 16, 3): rect(o, x, 5, 1, 22, 1)
    D['DW'] = c; D['OW'] = o; D['DE'] = c[:, ::-1]; D['OE'] = o[:, ::-1]
    return D

def area(n):
    """-> dict name -> (16x16 idx, 2x2 pal)"""
    fl = [floor_metal, floor_lab, floor_metal, floor_rock, floor_metal, floor_flesh, floor_flesh][n](11*n+3)
    wl = [lambda: wall_metal(0), wall_lab, lambda: wall_metal(1), lambda: wall_rock(9), lambda: wall_metal(2), lambda: wall_flesh(21), lambda: wall_flesh(33)][n]()
    cap, fa, fb = wl; M = {}
    def put(name, a, p): M[name] = (np.asarray(a, np.uint8), np.full((2, 2), p) if np.isscalar(p) else np.array(p))
    for i, k in enumerate('ABCD'): put('FLOOR_'+k, fl[i], P_FLOOR)
    put('FLOOR_SH', shade(fl[0]), P_FLOOR)
    for k, sp, f in (('A', SPLAT_A, fl[0]), ('B', SPLAT_B, fl[1])):
        g = np.minimum(f, 2).copy(); g[sp == 1] = 3; e = (sp == 1) & (np.roll(sp, 1, 0) == 0); put('BLOOD_'+k, g, P_GORE)
    h = tnoise(77+n, oct=(4, 8)); hz = np.digitize(h, [.36, .52, .66]).astype(np.uint8); put('HAZARD', hz, P_ACC)
    put('CAP_TL', cap, P_WALL); put('CAP_T', edge_cap(cap, ''), P_WALL); put('CAP_TR', cap[:, ::-1], P_WALL)
    put('CAP_L', edge_cap(cap, 'r'), P_WALL); put('CAP_R', edge_cap(cap, 'r')[:, ::-1], P_WALL)
    bl = edge_cap(cap, 'r'); bl[3:, 13:] = cap[3:, 13:]; bl[0:2, 13:] = edge_cap(cap, 't')[0:2, 13:]; put('CAP_BL', cap, P_WALL)
    put('CAP_B', edge_cap(cap, 't'), P_WALL); put('CAP_BR', cap[:, ::-1], P_WALL)
    put('FACE_A', fa, P_WALL); put('FACE_B', fb, P_WALL)
    l = edge_cap(cap, 'r'); put('FACE_L', l, P_WALL); put('FACE_R', l[:, ::-1], P_WALL)
    put('CRATE', CRATE, P_OBJ); put('BARREL', BARREL, P_ALT)
    put('PILLAR', [COLUMN, TANK, COLUMN, CRYSTAL, COLUMN, SPIRE, SPIRE][n], P_ACC if n in (1, 3, 4) else P_OBJ)
    L, R = block(['pads', 'console', 'bunk', 3, 'console', 4, 5][n]); put('BLOCK_L', L, P_OBJ); put('BLOCK_R', R, P_OBJ)
    D = doors()
    for k, (a, b) in (('DN', ('L', 'R')), ('ON', ('L', 'R'))):
        d = D[k]; put(k+'_L0', d[:16, :16], P_DOOR); put(k+'_R0', d[:16, 16:], P_DOOR); put(k+'_L1', d[16:, :16], P_DOOR); put(k+'_R1', d[16:, 16:], P_DOOR)
    for k in ('DS', 'OS'): put(k+'_L', D[k][:, :16], P_DOOR); put(k+'_R', D[k][:, 16:], P_DOOR)
    for k in ('DW', 'OW', 'DE', 'OE'): put(k+'_0', D[k][:16], P_DOOR); put(k+'_1', D[k][16:], P_DOOR)
    pad = A(1); yy, xx = np.mgrid[0:16, 0:16]; r = np.maximum(np.abs(yy-7.5), np.abs(xx-7.5)); pad[r > 7] = 3; pad[(r > 5) & (r < 6.6)] = 2; pad[(np.abs(xx-7.5) < np.minimum(yy-3, 5)) & (yy > 3) & (yy < 8)] = 3; pad[(np.abs(xx-7.5) < np.minimum(yy-7, 5)) & (yy > 7) & (yy < 12)] = 3
    put('PAD', pad, P_ACC)
    rub = fl[1].copy(); r = rng(5)
    for _ in range(6): y, x = r.randint(1, 12, 2); rect(rub, x, y, 3, 2, 2); rub[y, x:x+2] = 3; rub[y+2, x:x+3] = 0
    put('RUBBLE', rub, P_FLOOR)
    sc = fl[0].copy(); q = np.hypot(yy-7.5, xx-7.5)+(tnoise(3)-.5)*5; sc[q < 6.6] = np.minimum(sc[q < 6.6], 1)*((yy+xx)[q < 6.6] & 1); sc[q < 4] = 0; put('SCORCH', sc, P_FLOOR)
    return M

def H(s): return tuple(int(s[i:i+2], 16) for i in (0, 2, 4))
def P(*c): return [H(x) for x in c]
#            floor                                   wall                                    props                                   accent
PALS = [
 [P('182438','30445c','405874','c8b040'), P('101828','384c70','6480a8','b0d0e8'), P('30445c','402810','b87830','f0c068'), P('08203c','1060a0','30a8e0','b0f0ff')],
 [P('304850','587880','70949c','e0c850'), P('183038','487078','90b8b8','e8f8f0'), P('587880','182838','6088a0','d0f0f8'), P('587880','0c3828','28b058','c0ff80')],
 [P('28241c','4c4634','605840','d89830'), P('1c1810','5c5438','908458','d8c890'), P('4c4634','28200c','7c8048','c8c878'), P('301008','a02810','e86020','ffd070')],
 [P('201828','443448','5c4860','887088'), P('140c1c','4c3450','80587c','c098a8'), P('443448','281818','805040','c89070'), P('443448','102860','3890e0','b8f8ff')],
 [P('241414','483030','604040','e08028'), P('180c0c','583830','a06848','f0b070'), P('483030','201418','78606c','d0b8b8'), P('501008','c83808','ff9018','fff090')],
 [P('201428','482848','603460','8c4c80'), P('10081c','482058','804890','d090d0'), P('482848','200c20','904868','f0a090'), P('0c2810','288030','70d038','e8ff80')],
 [P('280c14','541c28','702c34','a84848'), P('18040c','641828','a83840','f09078'), P('541c28','200810','8c3c50','f0b098'), P('300438','8018a0','e048d0','ffc0f0')],
]
BLOOD = ['3c8030', '3c8848', '8c1c1c', '5c8420', '587c20', '7c8c20', '9c7820']
def pals(n):
    f, w, o, a = PALS[n]
    gore = f[:3]+[H(BLOOD[n])]
    door = P('080810', '30343c', '808894', 'ff3030'); alt = [f[1]]+P('401008', 'd83820', 'ffb060')
    hud = P('080810', '384868', '88a0c0', 'f8f8f8')
    return [f, w, o, a, gore, door, alt, hud]

def preview(n, seed=1):
    from PIL import Image
    M = area(n); pl = pals(n); r = rng(seed+n); W, Ht = 16, 14; g = [['FLOOR_A']*W for _ in range(Ht)]
    for y in range(2, 13):
        for x in range(1, 15): g[y][x] = r.choice(['FLOOR_A', 'FLOOR_A', 'FLOOR_A', 'FLOOR_B', 'FLOOR_C' if (x in (3, 12) and y in (3, 11)) else 'FLOOR_A', 'FLOOR_B'])
    for x in range(1, 15): g[0][x] = 'CAP_T'; g[1][x] = 'FACE_B' if x in (3, 5, 10, 12) else 'FACE_A'; g[2][x] = 'FLOOR_SH'; g[13][x] = 'CAP_B'
    for y in range(1, 13): g[y][0] = 'CAP_L'; g[y][15] = 'CAP_R'
    g[0][0] = 'CAP_TL'; g[0][15] = 'CAP_TR'; g[13][0] = 'CAP_BL'; g[13][15] = 'CAP_BR'
    g[0][7], g[0][8], g[1][7], g[1][8] = 'DN_L0', 'DN_R0', 'DN_L1', 'DN_R1'; g[13][7], g[13][8] = 'OS_L', 'OS_R'; g[7][0], g[8][0] = 'OW_0', 'OW_1'; g[7][15], g[8][15] = 'DE_0', 'DE_1'
    for (x, y, k) in ((4, 5, 'CRATE'), (11, 5, 'CRATE'), (5, 5, 'BARREL'), (10, 9, 'BARREL'), (4, 9, 'PILLAR'), (11, 9, 'PILLAR'), (4, 4, 'BLOCK_L'), (5, 4, 'BLOCK_R'), (10, 4, 'BLOCK_L'), (11, 4, 'BLOCK_R'), (7, 6, 'BLOOD_A'), (9, 7, 'BLOOD_B'), (6, 11, 'SCORCH'), (3, 7, 'RUBBLE'), (12, 7, 'HAZARD'), (13, 7, 'HAZARD'), (12, 8, 'HAZARD'), (13, 8, 'HAZARD'), (8, 3, 'PAD'), (6, 7, 'FLOOR_C'), (8, 9, 'FLOOR_D'), (7, 9, 'FLOOR_D')): g[y][x] = k
    im = np.zeros((Ht*16, W*16, 3), np.uint8)
    for y in range(Ht):
        for x in range(W):
            a, p = M[g[y][x]]
            for j in range(16):
                for i in range(16): im[y*16+j, x*16+i] = pl[p[j//8][i//8]][a[j, i]]
    return Image.fromarray(im)
