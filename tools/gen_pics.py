#!/usr/bin/env python3
"""Full-screen art: ray-marched scenes reduced to 8 palettes x 4 colours per 8x8 tile."""
import os, sys, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sdf import Model; import fxpix as F
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'build', 'gen'); ART = os.path.join(OUT, '..', 'art'); PI = np.pi
def V(*a): v = np.array(a, float); return v/np.linalg.norm(v)
def shoot(m, w, h, ax, ay, pitch, cols, key=(V(-.6, -.5, .7), (1.0, .95, .9)), rim=(V(.8, .5, .3), (.2, .5, 1.0)), amb=.10, ss=2, yaw=0.0, bg=None, glow=(), spec=.5, scale=1.0):
    """light the model in RGB. returns h x w x 3 float"""
    sx = ((np.arange(w*ss)+.5)/ss-ax)/scale; sy = -((np.arange(h*ss)+.5)/ss-ay)/scale; X, Y = np.meshgrid(sx, sy)
    U = np.array([0, np.sin(pitch), np.cos(pitch)]); D = np.array([0, np.cos(pitch), -np.sin(pitch)]); O = X[..., None]*np.array([1., 0, 0])+Y[..., None]*U-D*200
    c, s = np.cos(-yaw), np.sin(-yaw); R = np.array([[c, -s, 0], [s, c, 0], [0, 0, 1]]); O = O@R.T; D2 = R@D; K = R@key[0]; Q = R@rim[0]
    t = np.full(X.shape, 90.0); alive = np.ones(X.shape, bool); hit = np.zeros(X.shape, bool)
    for _ in range(80):
        ix = np.where(alive)
        if not len(ix[0]): break
        d, _p = m.dist(O[ix]+t[ix][:, None]*D2); a = d < .06; hit[ix[0][a], ix[1][a]] = True; t[ix] += np.where(a, 0, np.maximum(d*.85, .05)); alive[ix] = ~(a | (t[ix] > 330))
    img = np.zeros(X.shape+(3,)) if bg is None else np.repeat(np.repeat(bg, ss, 0), ss, 1).copy(); ix = np.where(hit)
    if len(ix[0]):
        P = O[ix]+t[ix][:, None]*D2; _, part = m.dist(P); e = .12
        N = np.stack([m.dist(P+np.eye(3)[i]*e)[0]-m.dist(P-np.eye(3)[i]*e)[0] for i in range(3)], -1); N /= np.linalg.norm(N, axis=-1, keepdims=True)+1e-9
        ao = np.clip(m.dist(P+N*4)[0]/4, 0, 1)*.6+.4; k = np.clip(N@K, 0, 1); q = np.clip(N@Q, 0, 1)**1.4; H = K-D2; H /= np.linalg.norm(H); sp = np.clip(N@H, 0, 1)**18*spec
        base = np.array([cols[p[1]] for p in m.parts])[part]; em = np.array([p[1] in glow for p in m.parts])[part]
        lit = base*(amb+k[:, None]*np.array(key[1])+q[:, None]*np.array(rim[1]))*ao[:, None]+sp[:, None]
        img[ix] = np.where(em[:, None], base, lit)
    return np.clip(img.reshape(h, ss, w, ss, 3).mean((1, 3)), 0, 1), hit.reshape(h, ss, w, ss).mean((1, 3))

def beast():
    """the title creature: a mantis-headed hive guard, faceted eyes, two pairs of jaws, hooked forelegs"""
    m = Model(k=5)
    m.ell((0, 10, 62), (24, 22, 15), 'skin', tilt=-.3); m.ell((0, -6, 40), (12, 14, 20), 'skin', k=7); m.ell((0, -14, 22), (8, 8, 9), 'skin', k=4)
    for s in (1, -1):
        m.ell((s*21, -3, 60), (15.5, 13, 12.5), 'dark', k=0); m.ell((s*21.5, -6, 60.5), (14.5, 12.6, 11.4), 'eye', k=0)
        m.limb([(s*7, 6, 72), (s*15, 8, 92), (s*36, 6, 104), (s*62, 2, 98)], 2.6, .9, 'bone', k=1)
        m.limb([(s*7, -14, 28), (s*20, -20, 20), (s*19, -26, 3), (s*6, -30, -6)], 4.6, 1.2, 'bone', k=1.5)
        m.limb([(s*4, -16, 22), (s*9, -24, 13), (s*5, -28, 5)], 3, 1, 'mouth', k=1)
        m.limb([(s*20, 24, 30), (s*50, 14, 30), (s*66, 0, 66)], 9, 6, 'skin', k=4); m.limb([(s*66, 0, 66), (s*60, -12, 40), (s*46, -20, 14)], 6, 1.6, 'skin', k=3)
        for q in range(5): t = q/4; m.cap((s*(65-6*t), -4-9*t, 60-22*t), (s*(57-7*t), -10-9*t, 56-22*t), 1.6, .3, 'bone', k=0)
    for q in range(4): m.ell((0, -8-q*3.4, 66-q*8), (4.5-q*.5, 4, 3), 'bone', k=2)
    return m
def soldier(fem, side):
    """front view, weapon levelled to the side"""
    m = Model(k=1.2); w = 5.4 if fem else 6.8
    for s in (1, -1): m.limb([(s*3, 0, 19), (s*5.4, -2, 10), (s*6.6, 1, 1)], 3.4, 2.6, 'cloth'); m.ell((s*6.8, -1.5, 1.4), (2.9, 4.2, 2), 'dark', k=0); m.ell((s*5.4, -4, 10.5), (2.4, 1.8, 2.4), 'armor', k=0)
    m.ell((0, 0, 25.5), (w, 4.6, 8.4), 'armor'); m.box((0, -4, 20), (w-.6, 1.6, 1.4), 'dark', rnd=.5, k=0); m.ell((0, -4.2, 27.5), (2.6, 1.4, 2.6), 'trim', k=0)
    for s in (1, -1): m.ell((s*(w+1.7), 0, 31), (3.6, 3.6, 3.4), 'armor', k=0)
    m.ell((side*.8, -1.6, 38.4), (3.9, 4.2, 4.8), 'skin', k=0)
    if fem: m.ell((side*-.4, .8, 40.4), (5, 4.9, 4.6), 'hair', k=0); m.limb([(side*-4, 2, 40), (side*-6.6, 3, 34), (side*-6, 3, 28)], 2.6, 1.3, 'hair', k=1)
    else: m.ell((0, .6, 41), (5.3, 5.6, 4.4), 'armor', k=0); m.cap((side*-3.4, -4, 39.8), (side*4.8, -4.6, 39.8), 1.2, 1.2, 'armor', k=0)
    m.limb([(side*8, -1, 30), (side*11, -6, 25), (side*8.5, -9, 27)], 2.4, 1.9, 'cloth'); m.limb([(side*-7.5, -1, 30), (side*-4, -8, 25), (side*4, -9.5, 26)], 2.4, 1.9, 'cloth')
    m.box((side*8, -10, 28), (9, 2, 2.4), 'gun', rnd=.7, k=0); m.cap((side*14, -10, 28.6), (side*25, -10, 29.4), 1.3, 1.1, 'gun', k=0); m.box((side*9, -10, 24.4), (1.7, 1.6, 3), 'gun', rnd=.5, k=0)
    return m
def portrait(fem):
    m = Model(k=2.0)
    m.ell((0, 4, -2), (30, 14, 13), 'armor', k=3); m.cap((0, 2, 4), (0, 1, 18), 8.4 if not fem else 6.8, 8 if not fem else 6.4, 'skin')
    for s in (1, -1): m.ell((s*24, 2, 2), (12, 13, 11), 'armor', k=1); m.box((s*20, -9, 4), (5, 3, 3), 'trim', rnd=1, k=0)
    m.ell((0, -4, 3), (12, 9, 6), 'dark', k=0)
    m.ell((0, 0, 31), (12.6 if not fem else 11.6, 13, 15), 'skin'); m.ell((0, -4, 20.6), (8.4 if not fem else 6.4, 8, 6), 'skin'); m.ell((0, -13.2, 28), (2.2, 3.4, 4.2 if not fem else 3.6), 'skin', k=2.4)
    for s in (1, -1):
        m.ell((s*5.0, -11.2, 32.2), (3.4, 2.4, 1.9), 'white', k=0); m.ell((s*4.6, -13.0, 32.1), (1.5, 1.2, 1.7), 'iris', k=0)
        m.cap((s*1.9, -12.8, 35.2 if not fem else 35.4), (s*8.4, -10.6, 36.2 if not fem else 37.0), 1.35 if not fem else .9, .7, 'hair', k=0); m.ell((s*12.6, 1, 29), (1.8, 3, 4), 'skin')
    m.ell((0, -11.4, 21.6), (4.2 if not fem else 3.8, 1.8, .8 if not fem else 1.5), 'lip', k=0)
    if fem:
        m.ell((0, 4, 37), (14, 14.5, 13), 'hair', k=2); m.tor((0, 0, 40), 12.9, 1.9, 'trim', k=0)
        for s in (1, -1): m.limb([(s*10, -5, 43), (s*14, -3, 34), (s*13.6, 0, 22), (s*12, 1, 12)], 4, 2.2, 'hair', k=2)
        m.limb([(-3, -10, 45), (6, -12, 43), (11, -8, 38)], 3.4, 1.5, 'hair', k=2)
    else:
        m.ell((0, 2, 38), (16.6, 17, 14), 'helmet', k=0); m.tor((0, 1, 36.4), 15.6, 1.8, 'helmet', k=0); m.box((0, -15.5, 41), (4.4, 2.4, 3), 'trim', rnd=1, k=0); m.ell((0, -17.8, 41), (2.4, 1.2, 1.8), 'glow', k=0)
        for s in (1, -1): m.cap((s*13.6, -4, 34), (s*8, -7, 17), 1.1, .9, 'dark', k=0)
        m.ell((0, -10.0, 18.2), (6.4, 3.4, 3.2), 'stub', k=1.5)
    return m
def egg(op=1):
    m = Model(k=3); m.ell((0, 0, 26), (21, 20, 30), 'skin')
    for a in range(7): t = a*2*PI/7+.2; m.limb([(27*np.cos(t), 25*np.sin(t), -2), (23*np.cos(t), 21*np.sin(t), 16), (15*np.cos(t), 14*np.sin(t), 40)], 4, 1.6, 'vein', k=3)
    for a in range(4): t = a*PI/2+PI/4; m.limb([(9*np.cos(t), 9*np.sin(t), 48), (15*np.cos(t), 15*np.sin(t), 60), (24*np.cos(t), 24*np.sin(t), 62)], 7, 2, 'skin', k=2)
    m.ell((0, 0, 53), (9, 9, 6), 'glow', k=0); return m
def ship():
    m = Model(k=2); m.ell((0, 0, 0), (9, 26, 6), 'hull'); m.box((0, 10, 1), (12, 11, 5), 'hull', rnd=2); m.ell((0, -15, 3), (5, 8, 4), 'glass', k=0)
    for s in (1, -1): m.box((s*20, 9, 0), (13, 7, 1.4), 'hull', rnd=1); m.cap((s*28, 2, -1), (s*28, 20, -1), 4, 4.4, 'dark', k=0); m.ell((s*28, 22, -1), (3.6, 5, 3.6), 'fire', k=0); m.box((s*7, 21, 8), (1.4, 6, 6), 'hull', rnd=.6)
    m.ell((0, 23, 0), (6, 5, 4), 'fire', k=0); return m

def over(dst, src, cov, x, y):
    h, w = cov.shape; X0 = max(0, x); Y0 = max(0, y); X1 = min(dst.shape[1], x+w); Y1 = min(dst.shape[0], y+h)
    a = cov[Y0-y:Y1-y, X0-x:X1-x][..., None]; a = (a > .5)*1.0; dst[Y0:Y1, X0:X1] = dst[Y0:Y1, X0:X1]*(1-a)+src[Y0-y:Y1-y, X0-x:X1-x]*a
def vnoise(h, w, cell, seed):
    r = np.random.RandomState(seed); g = r.rand(h//cell+3, w//cell+3); yy, xx = np.mgrid[0:h, 0:w]; fy = yy/cell; fx = xx/cell; y0 = fy.astype(int); x0 = fx.astype(int); ty = fy-y0; tx = fx-x0; ty = ty*ty*(3-2*ty); tx = tx*tx*(3-2*tx)
    return (g[y0, x0]*(1-tx)+g[y0, x0+1]*tx)*(1-ty)+(g[y0+1, x0]*(1-tx)+g[y0+1, x0+1]*tx)*ty
LOGO = {'H': "11011 11011 11011 11111 11111 11011 11011", 'I': "111 111 111 111 111 111 111", 'V': "11011 11011 11011 11011 11011 01110 00100", 'E': "11111 11111 11000 11110 11000 11111 11111", 'B': "11110 11011 11011 11110 11011 11011 11110", 'R': "11110 11011 11011 11110 11100 11011 11011", 'A': "00100 01110 11011 11011 11111 11011 11011", 'K': "11011 11011 11110 11100 11110 11011 11011"}
def logo(img, text, ox, oy, sc=3, sy=4):
    H = 7*sy; W = sum((len(LOGO[c].split()[0])*sc+2) for c in text); m = np.zeros((H+4, W+4), bool); x = 2
    for c in text:
        g = LOGO[c].split()
        for j, r in enumerate(g):
            for i, b in enumerate(r):
                if b == '1': m[2+j*sy:2+j*sy+sy, x+i*sc:x+i*sc+sc] = True
        x += len(g[0])*sc+2
    sh = np.zeros_like(m); 
    for dy in (-1, 0, 1, 2):
        for dx in (-1, 0, 1): sh |= np.roll(np.roll(m, dy, 0), dx, 1)
    ramp = [(.75, .95, 1), (.9, 1, 1), (1, 1, 1), (.62, .86, .96), (.35, .6, .8), (.12, .2, .36), (.95, .55, .1), (1, .75, .2), (1, .9, .5), (1, .6, .1), (.8, .25, .05)]
    for y in range(H+4):
        for x in range(W+4):
            if 0 <= oy+y < img.shape[0] and 0 <= ox+x < img.shape[1]:
                if m[y, x]:
                    c = np.array(ramp[min(10, max(0, (y-2)*11//H))]); 
                    if not m[y-1, x] or not m[y, x-1]: c = np.minimum(c*1.25+.1, 1)
                    img[oy+y, ox+x] = c
                elif sh[y, x]: img[oy+y, ox+x] = (.02, .02, .05)
def flash(im, x, y, side):
    """muzzle flash and a tracer line"""
    h, w, _ = im.shape; yy, xx = np.mgrid[0:h, 0:w]; dx = (xx-x)*side; dy = np.abs(yy-y)
    hot = (dx >= 0) & (dx < 15) & (dy < 4.6*(1-dx/15)**.8); star = (dx > -2) & (dx < 5) & (dy+np.abs(dx-1)*1.6 < 8.5); core = (dx >= 0) & (dx < 9) & (dy < 2.2*(1-dx/9)); im[hot | star] = (1, .62, .12); im[core] = (1, .97, .75)
    for q in (22, 33, 45): t = (dx >= q) & (dx < q+6) & (dy < 1.0); im[t] = (1, .86, .4)
def facets(im, cx, cy, rx, ry):
    """compound eyes: a hexagonal net and a hot highlight"""
    h, w, _ = im.shape; yy, xx = np.mgrid[0:h, 0:w]; u = (xx-cx)/rx; v = (yy-cy)/ry; r = np.hypot(u, v); e = (im[..., 0] > .7) & (im[..., 2] < .3) & (r < 1.4)
    row = (yy//3) % 2; net = ((yy % 3 == 0) & ((xx+row*2) % 4 < 2)) | ((xx+row*2) % 4 == 0); hi = np.hypot(u+.30, v+.38)
    c = np.clip(1.15-r*.75, .25, 1)[..., None]*np.array([1.0, .42, .06]); c = np.where((net & (hi > .34))[..., None], c*.45, c); c = np.where((hi < .24)[..., None], (1, .95, .7), np.where((hi < .42)[..., None], (1, .74, .2), c)); im[e] = c[e]
def title():
    h, w = 104, 160; yy, xx = np.mgrid[0:h, 0:w]; r = np.hypot((xx-80)/96, (yy-56)/60); n = vnoise(h, w, 9, 3)*.6+vnoise(h, w, 4, 4)*.4; g = np.clip(1.1-r, 0, 1)
    q = 13; rw = (yy//11) % 2; hx = (xx+rw*(q//2)) % q; hexes = (yy % 11 < 1) | (hx < 1); bg = np.where((hexes & (g+n*.5 > .55))[..., None], (.05, .14, .20), (.015, .02, .05))
    im, cov = shoot(beast(), w, h, 80, 104, np.radians(10), {'skin': (.14, .36, .38), 'bone': (.50, .62, .56), 'dark': (.02, .02, .055), 'eye': (1, .4, .05), 'mouth': (.30, .42, .40), 'tooth': (.95, .92, .8)}, bg=bg, glow=('eye',), key=(V(-.5, -.5, .8), (.85, .95, 1.0)), rim=(V(.9, .3, .2), (.15, .45, .5)), amb=.08, spec=.45, scale=.92)
    facets(im, 60, 48, 14, 12); facets(im, 100, 48, 14, 12)
    im[72:] *= np.linspace(1, .55, 32)[:, None, None]
    logo(im, 'HIVEBREAK', 7, 1)
    for fem, x, side in ((0, 14, -1), (1, 94, 1)):
        s, c = shoot(soldier(fem, side), 52, 56, 26, 53, np.radians(8), {'armor': (.30, .55, .30) if not fem else (.24, .42, .80), 'cloth': (.16, .34, .20) if not fem else (.14, .26, .52), 'dark': (.07, .07, .10), 'hair': (.95, .72, .30), 'skin': (.92, .66, .48), 'gun': (.62, .56, .40) if not fem else (.50, .58, .72), 'trim': (.85, .72, .3)}, key=(V(side*.55, -.7, .5), (1.25, 1.1, .85)), rim=(V(-side*.8, .2, .3), (.2, .4, .3) if not fem else (.2, .35, .7)), amb=.16, ss=3, scale=1.0)
        a = c > .5; o = a.copy()
        for dy, dx in ((0, 1), (0, -1), (1, 0), (-1, 0), (1, 1), (1, -1), (-1, 1), (-1, -1)): o |= np.roll(np.roll(a, dy, 0), dx, 1)
        over(im, np.full(s.shape, .015), o.astype(float), x, 50); over(im, s, c, x, 50); flash(im, x+26+side*26, 71, side)
    return im
def stars(h, w, seed): 
    r = np.random.RandomState(seed); im = np.zeros((h, w, 3)); im[:] = (.012, .015, .05)
    for _ in range(70): y, x = r.randint(h), r.randint(w); im[y, x] = r.choice([.35, .6, 1.0])
    return im
def planet(im, cx, cy, R, col, night=.5, seed=1):
    h, w, _ = im.shape; yy, xx = np.mgrid[0:h, 0:w]; d = np.hypot(xx-cx, yy-cy); n = vnoise(h, w, 16, seed)*.55+vnoise(h, w, 7, seed+1)*.45; z = np.sqrt(np.clip(R*R-d*d, 0, None))/R
    l = np.clip(((xx-cx)*-.6+(yy-cy)*-.55)/R+z*.55, 0, 1); m = d < R; c = np.array(col)*(l*(.55+.9*n))[..., None]; im[m] = c[m]+.01; a = (d >= R) & (d < R+3); im[a] = np.maximum(im[a], (np.array(col)*.8)*np.clip(((xx-cx)*-.6+(yy-cy)*-.55)/R, 0, 1)[a][:, None])
def intro():
    im = stars(72, 160, 7); planet(im, 118, 92, 74, (.95, .48, .28), seed=5)
    s, c = shoot(ship(), 72, 60, 36, 30, np.radians(38), {'hull': (.46, .52, .60), 'glass': (.2, .7, .95), 'dark': (.12, .13, .17), 'fire': (1, .8, .35)}, glow=('fire', 'glass'), key=(V(-.6, -.4, .7), (1.1, 1.05, 1)), rim=(V(.7, .4, -.2), (1.0, .4, .15)), yaw=-.75, scale=.9); over(im, s, c, 12, 6); return im
def endgood():
    im = stars(72, 160, 9); planet(im, 52, 108, 84, (.5, .55, .95), seed=8); yy, xx = np.mgrid[0:72, 0:160]; d = np.hypot((xx-50), (yy-36)*1.1); n = vnoise(72, 160, 6, 3)
    f = np.clip(1.25-d/24-(n-.5)*1.1, 0, 1)[..., None]; im = im*(1-f)+np.clip(np.stack([f[..., 0]*1.7, f[..., 0]**1.6*1.3, f[..., 0]**3], -1), 0, 1)*f; ring = np.exp(-((d-42)/1.8)**2)[..., None]; im = np.clip(im+ring*np.array([1, .6, .25])*.8, 0, 1)
    s, c = shoot(ship(), 72, 60, 36, 30, np.radians(40), {'hull': (.50, .55, .62), 'glass': (.2, .7, .95), 'dark': (.12, .13, .17), 'fire': (1, .85, .4)}, glow=('fire', 'glass'), key=(V(-.8, .5, .3), (1.5, .9, .5)), rim=(V(.5, -.5, .6), (.3, .5, .9)), yaw=1.0, scale=.85); over(im, s, c, 86, 4); return im
def endbad():
    h, w = 72, 160; yy, xx = np.mgrid[0:h, 0:w]; r = np.hypot((xx-80)/90, (yy-30)/52); g = np.clip(1-r, 0, 1); n = vnoise(h, w, 8, 2); bg = np.stack([g*.18*n+.02, g*.30*(.5+n)+.01, g*.12+.03], -1)
    im = bg
    for x, sc in ((28, .52), (132, .50), (80, .86)):
        s, c = shoot(egg(), 80, 72, 40, 66, np.radians(24), {'skin': (.40, .26, .28), 'vein': (.24, .13, .20), 'glow': (.75, 1.0, .35)}, glow=('glow',), key=(V(.1, -.3, 1), (.8, 1.1, .5)), rim=(V(-.8, -.2, .3), (.2, .4, .8)), amb=.12, scale=sc); over(im, s, c, x-40, 2 if sc > .6 else -4)
    return im
def face(fem):
    yy, xx = np.mgrid[0:56, 0:56]; bg = np.zeros((56, 56, 3)); g = np.clip(1-np.hypot((xx-28)/36, (yy-26)/36), 0, 1); bg[..., 0] = .03+g*(.05 if not fem else .06); bg[..., 1] = .05+g*(.17 if not fem else .10); bg[..., 2] = .09+g*(.16 if not fem else .30)
    im, _ = shoot(portrait(fem), 56, 56, 28, 52, np.radians(4), {'skin': (.86, .60, .44), 'armor': (.22, .42, .26) if not fem else (.20, .34, .66), 'helmet': (.24, .46, .28), 'trim': (.5, .5, .44) if not fem else (.85, .2, .16), 'dark': (.06, .07, .10), 'white': (.95, .95, .95), 'iris': (.08, .10, .16), 'hair': (.30, .18, .10) if not fem else (.92, .70, .30), 'lip': (.58, .30, .24) if not fem else (.80, .28, .28), 'glow': (1, .95, .7), 'stub': (.52, .38, .30)}, bg=bg, glow=('glow',), key=(V(-.65, -.7, .5), (.98, .94, .88)), rim=(V(.9, .1, .3), (.35, .55, .9)), amb=.16, ss=3, spec=.12, yaw=-.22 if not fem else .22)
    im[0] = im[-1] = im[:, 0] = im[:, -1] = (.35, .45, .6); return im

def chroma(u, v): return np.array([[.30, .59, .11], [-.30*u, -.59*u, .89*u], [.70*v, -.59*v, -.11*v]]).T       # luma + stretched chroma: hue survives the reduction
def quant(im, npal=8, seed=0, dither=.03, focus=None, dark=None, ch=(.7, .8)):
    """-> tile pixels, palette per tile, palettes. k-means++ starts, then Lloyd over tile->palette and pixel->colour. focus: how much each tile matters"""
    CH = chroma(*ch); h, w, _ = im.shape; b = np.array([[0, 2], [3, 1]])/4-.375; im = np.clip(im+np.tile(b, (h//2, w//2))[..., None]*dither*2, 0, 1); g = np.round(np.clip(im, 0, 1)*31)/31
    T = g.reshape(h//8, 8, w//8, 8, 3).transpose(0, 2, 1, 3, 4).reshape(-1, 64, 3); n = len(T); W = np.ones(n) if focus is None else focus.reshape(-1); L = T@CH; best = None
    feat = np.concatenate([L.mean(1), np.sort(L, 1)[:, [2, 32, 61]].reshape(n, -1)*.6], 1)
    err = lambda P: ((L[:, :, None, None]-(P@CH)[None, None])**2).sum(-1).min(-1).sum(1)
    for rs in range(10):
        r = np.random.RandomState(seed+rs); c = [r.choice(n, p=W/W.sum())]
        while len(c) < npal: d = ((feat[:, None]-feat[c][None])**2).sum(-1).min(1)*W; c.append(r.choice(n, p=d/d.sum()))
        a = ((feat[:, None]-feat[c][None])**2).sum(-1).argmin(1); P = np.zeros((npal, 4, 3))
        for it in range(14):
            for i in range(npal):
                m = a == i
                if not m.any(): m = np.zeros(n, bool); m[(err(P)*W).argmax()] = True; it0 = True
                else: it0 = it == 0
                px = T[m].reshape(-1, 3); pw = np.repeat(W[m], 64); pl = px@CH
                if it0: o = np.argsort(pl[:, 0]); P[i] = px[o[[int(len(o)*q) for q in (.04, .36, .68, .97)]]]
                for _ in range(3):
                    q = ((pl[:, None]-(P[i]@CH)[None])**2).sum(-1).argmin(1)
                    for k in range(4):
                        z = q == k
                        if z.any(): P[i, k] = np.average(px[z], axis=0, weights=pw[z])
                if dark is not None: P[i, np.argmin(P[i]@CH[:, 0])] = dark
            D = err(P); a = D.argmin(1)
        e = (D.min(1)*W).sum()
        if best is None or e < best[0]: best = (e, a.copy(), P.copy())
    _, a, P = best; P = np.round(P*31); o = np.argsort(P@CH[:, 0], axis=1); P = np.take_along_axis(P, o[..., None], 1)
    idx = np.array([((L[i][:, None]*31-(P[a[i]]@CH)[None])**2).sum(-1).argmin(1).reshape(8, 8) for i in range(n)]); return idx.astype(np.uint8), a, P.astype(int)
def title_focus():      # the logo and the two marines get the good palettes, the wall takes what is left
    f = np.ones((13, 20)); f[0:4, 1:19] = 3; f[6:13, 3:9] = 7; f[6:13, 12:18] = 9; f[4:8, 5:15] = 5; return f
def TITLE_Q(): return dict(focus=title_focus(), dark=(.02, .02, .055), dither=.02, ch=(1.5, 1.7))
def _one(j):
    n, fn, arg, npal = j; im = globals()[fn](*arg); idx, a, P = quant(im, npal, **(TITLE_Q() if n == 'title' else {})); h, w, _ = im.shape
    from PIL import Image
    o = np.zeros((h, w, 3), np.uint8)
    for t in range(len(idx)): y, x = t//(w//8)*8, t % (w//8)*8; o[y:y+8, x:x+8] = (P[a[t]][idx[t]]*255/31)
    os.makedirs(ART, exist_ok=True); Image.fromarray(o).save(os.path.join(ART, n+'.png')); return n, w//8, h//8, idx, a, P
JOBS = [('title', 'title', (), 7), ('intro', 'intro', (), 7), ('endgood', 'endgood', (), 7), ('endbad', 'endbad', (), 7), ('brandt', 'face', (0,), 3), ('quill', 'face', (1,), 3)]
def main():
    import multiprocessing as mp; from gen_gfx import enc, carr, rgb
    with mp.Pool(6) as p: res = p.map(_one, JOBS)
    hdr = ['#ifndef PICS_H', '#define PICS_H', '#include <stdint.h>']; files = {15: ['title', 'intro', 'brandt'], 16: ['endgood', 'endbad', 'quill']}
    for bk, names in files.items():
        t = '#pragma bank %d\n#include <stdint.h>\n' % bk; size = 0
        for n, w, h, idx, a, P in res:
            if n not in names: continue
            seen = {}; td = b''; mp_ = []
            for q in idx:
                k = q.tobytes()
                if k not in seen: seen[k] = len(seen); td += enc(q)
                mp_.append(seen[k])
            cnt = len(seen); assert cnt <= 384
            pal = [int(c[0]) | int(c[1]) << 5 | int(c[2]) << 10 for p in P for c in p]
            t += carr('pic_%s_t' % n, td)+carr('pic_%s_m' % n, [v & 255 for v in mp_])+carr('pic_%s_a' % n, [(int(x) | (8 if v < 256 else 0)) for v, x in zip(mp_, a)])+carr('pic_%s_p' % n, pal, 'uint16_t'); size += len(td)+2*len(mp_)+len(pal)*2
            hdr += ['#define PIC_%s_BANK %d' % (n.upper(), bk), '#define PIC_%s_N %d' % (n.upper(), cnt), 'extern const uint8_t pic_%s_t[], pic_%s_m[], pic_%s_a[]; extern const uint16_t pic_%s_p[];' % (n, n, n, n)]
        assert size < 16384, (bk, size); open(os.path.join(OUT, 'pics%d.c' % bk), 'w').write(t); print('  pics bank %d: %d bytes' % (bk, size))
    open(os.path.join(OUT, 'pics.h'), 'w').write('\n'.join(hdr+['#endif'])+'\n')
if __name__ == '__main__': main()
