"""Tiny signed-distance-field renderer that turns 3D blobs into Game Boy sprites.

World axes: x = right, y = north (up the screen), z = height. One unit = one pixel.
Models are built facing SOUTH (toward the camera); yaw turns them S -> SE -> E -> NE -> N.
"""
import numpy as np, warnings
warnings.filterwarnings("ignore")

PITCH = np.radians(52)
LIGHT = np.array([-0.50, -0.30, 0.81]); LIGHT /= np.linalg.norm(LIGHT)

# material: (t1, t2, (idx_dark, idx_mid, idx_light), priority)
MATS = {
    'armor': (0.50, 0.945, (1, 2, 3), 1.0),
    'armorlt': (0.40, 0.90, (1, 2, 3), 1.0),
    'cloth': (0.60, 1.10, (1, 2, 3), 1.0),
    'hair':  (0.44, 0.66, (1, 2, 3), 1.0),
    'skin':  (0.10, 0.20, (2, 3, 3), 1.6),
    'glow':  (0.00, 0.00, (3, 3, 3), 2.2),
    'gun':   (0.62, 0.86, (1, 1, 3), 1.5),
    'dark':  (0.75, 0.96, (1, 1, 2), 1.3),
    'void':  (2.00, 2.00, (1, 1, 1), 2.0),
    'flesh': (0.52, 0.93, (1, 2, 3), 1.0),
    'shell': (0.62, 0.955, (1, 2, 3), 1.0),
    'bone':  (0.40, 0.66, (1, 2, 3), 1.25),
    'mid':   (0.00, 2.00, (2, 2, 2), 1.4),
}

class Model:
    def __init__(self, k=0.0):
        self.parts = []; self.k = k
    def _add(self, fn, mat, k): self.parts.append((fn, mat, self.k if k is None else k)); return self
    def ell(self, c, r, mat, k=None, yaw=0, tilt=0):
        c = np.array(c, float); r = np.array(r if hasattr(r, '__len__') else (r, r, r), float)
        cy, sy = np.cos(-yaw), np.sin(-yaw); ct, st = np.cos(-tilt), np.sin(-tilt)
        def f(p):
            q = p - c
            if yaw:
                q = np.stack([q[..., 0]*cy - q[..., 1]*sy, q[..., 0]*sy + q[..., 1]*cy, q[..., 2]], -1)
            if tilt:  # rotate about x axis
                q = np.stack([q[..., 0], q[..., 1]*ct - q[..., 2]*st, q[..., 1]*st + q[..., 2]*ct], -1)
            k0 = np.sqrt(((q/r)**2).sum(-1)); k1 = np.sqrt(((q/(r*r))**2).sum(-1)) + 1e-9
            return k0*(k0-1)/k1
        return self._add(f, mat, k)
    def cap(self, a, b, ra, rb, mat, k=None):
        a = np.array(a, float); b = np.array(b, float); ab = b-a; L = (ab*ab).sum() + 1e-9
        def f(p):
            t = np.clip(((p-a)@ab)/L, 0, 1)
            return np.sqrt(((p-a-t[..., None]*ab)**2).sum(-1)) - (ra + (rb-ra)*t)
        return self._add(f, mat, k)
    def box(self, c, h, mat, rnd=0.4, yaw=0, k=None):
        c = np.array(c, float); h = np.array(h, float) - rnd
        cy, sy = np.cos(-yaw), np.sin(-yaw)
        def f(p):
            q = p - c
            q = np.stack([q[..., 0]*cy - q[..., 1]*sy, q[..., 0]*sy + q[..., 1]*cy, q[..., 2]], -1)
            d = np.abs(q) - h
            return np.sqrt((np.maximum(d, 0)**2).sum(-1)) + np.minimum(d.max(-1), 0) - rnd
        return self._add(f, mat, k)
    def tor(self, c, R, r, mat, axis='z', k=None):
        c = np.array(c, float); i = {'x': 0, 'y': 1, 'z': 2}[axis]; o = [j for j in range(3) if j != i]
        def f(p):
            q = p - c
            return np.hypot(np.hypot(q[..., o[0]], q[..., o[1]]) - R, q[..., i]) - r
        return self._add(f, mat, k)
    def limb(self, pts, r0, r1, mat, k=None):
        n = len(pts)-1
        for i in range(n):
            self.cap(pts[i], pts[i+1], r0+(r1-r0)*i/n, r0+(r1-r0)*(i+1)/n, mat, k)
        return self
    def both(self, fn):
        fn(1); fn(-1); return self
    def dist(self, p):
        d = None; m = np.zeros(p.shape[:-1], int); best = None
        for i, (f, mat, k) in enumerate(self.parts):
            di = f(p)
            if d is None: d = di; best = di.copy(); continue
            m = np.where(di < best, i, m); best = np.minimum(best, di)
            if k > 0:
                h = np.clip(k - np.abs(d-di), 0, None)/k
                d = np.minimum(d, di) - h*h*k*0.25
            else: d = np.minimum(d, di)
        return d, m

def trace(model, yaw, w, h, ax, ay, ss, pitch=PITCH, scale=1.0):
    """returns tone, part index, depth, mask at subsample resolution"""
    sx = ((np.arange(w*ss)+.5)/ss - ax)/scale; sy = -((np.arange(h*ss)+.5)/ss - ay)/scale
    X, V = np.meshgrid(sx, sy)
    U = np.array([0, np.sin(pitch), np.cos(pitch)]); D = np.array([0, np.cos(pitch), -np.sin(pitch)])
    O = X[..., None]*np.array([1., 0, 0]) + V[..., None]*U - D*60
    c, s = np.cos(-yaw), np.sin(-yaw)
    R = np.array([[c, -s, 0], [s, c, 0], [0, 0, 1]])
    O = O @ R.T; D2 = R @ D; L = R @ LIGHT
    t = np.zeros(X.shape); alive = np.ones(X.shape, bool); hit = np.zeros(X.shape, bool)
    for _ in range(70):
        idx = np.where(alive)
        if not len(idx[0]): break
        d, _m = model.dist(O[idx] + t[idx][:, None]*D2)
        h1 = d < 0.03; far = t[idx] > 130
        hit[idx[0][h1], idx[1][h1]] = True
        t[idx] += np.where(h1, 0, np.maximum(d*0.85, 0.02))
        alive[idx] = ~(h1 | far)
    tone = np.zeros(X.shape); part = np.zeros(X.shape, int)
    idx = np.where(hit)
    if len(idx[0]):
        P = O[idx] + t[idx][:, None]*D2; e = 0.06
        _, part[idx] = model.dist(P)
        N = np.stack([model.dist(P+np.eye(3)[i]*e)[0]-model.dist(P-np.eye(3)[i]*e)[0] for i in range(3)], -1)
        N /= np.linalg.norm(N, axis=-1, keepdims=True)+1e-9
        dif = N@L
        # cheap ambient occlusion
        ao = np.clip(model.dist(P+N*1.6)[0]/1.6, 0, 1)
        tone[idx] = np.clip((0.5+0.5*dif)*(0.62+0.38*ao), 0, 1)
    return tone, part, t, hit

def sprite(model, yaw=0, w=16, h=16, ax=8, ay=13, ss=6, edge=1.9, outline=True, cover=0.42, pitch=PITCH, scale=1.0, dither=0.0):
    tone, part, dep, hit = trace(model, yaw, w, h, ax, ay, ss, pitch, scale)
    out = np.zeros((h, w), np.uint8); D = np.full((h, w), 1e9); names = [p[1] for p in model.parts]
    for y in range(h):
        for x in range(w):
            sl = (slice(y*ss, y*ss+ss), slice(x*ss, x*ss+ss)); hh = hit[sl]
            if hh.mean() < cover: continue
            pp = part[sl][hh]; tt = tone[sl][hh]; score = {}
            for q in np.unique(pp):
                m = names[q]; score.setdefault(m, 0); score[m] += (pp == q).sum()*MATS[m][3]
            m = max(score, key=score.get)
            sel = np.isin(pp, [i for i, n in enumerate(names) if n == m])
            v = tt[sel].mean() + (dither*(((x+y) & 1)-.5) if dither else 0); t1, t2, ix, _ = MATS[m]
            out[y, x] = ix[0] if v < t1 else ix[1] if v < t2 else ix[2]
            D[y, x] = dep[sl][hh].min()
    if edge:
        o2 = out.copy()
        for y in range(h):
            for x in range(w):
                if not out[y, x]: continue
                for dy, dx in ((0, 1), (0, -1), (1, 0)):
                    yy, xx = y+dy, x+dx
                    if 0 <= yy < h and 0 <= xx < w and out[yy, xx] and D[y, x]-D[yy, xx] > edge: o2[y, x] = 1
        out = o2
    if outline:
        o2 = out.copy()
        for y in range(h):
            for x in range(w):
                if out[y, x]: continue
                for dy, dx in ((0, 1), (0, -1), (1, 0), (-1, 0)):
                    yy, xx = y+dy, x+dx
                    if 0 <= yy < h and 0 <= xx < w and out[yy, xx]: o2[y, x] = 1; break
        out = o2
    return out

def bake(jobs):
    """jobs: list of (model_fn_name, args, kwargs). Parallel + cached on disk."""
    import hashlib, os, pickle, multiprocessing as mp
    here = os.path.dirname(os.path.abspath(__file__)); cd = os.path.join(here, '..', 'build', 'cache'); os.makedirs(cd, exist_ok=True)
    src = open(os.path.join(here, 'sdf.py'), 'rb').read().split(b'def bake')[0]
    import models, inspect
    keys = []
    for fn, a, k in jobs:
        body = inspect.getsource(getattr(models, fn)).encode()
        keys.append(os.path.join(cd, hashlib.sha1(src+body+repr((fn, a, sorted(k.items()))).encode()).hexdigest()+'.npy'))
    todo = [(j, p) for j, p in dict(zip(keys, jobs)).items() if not os.path.exists(j)]
    if todo:
        with mp.Pool(max(1, (os.cpu_count() or 4)-2)) as pool: pool.map(_bake1, todo, chunksize=1)
    return [np.load(k) for k in keys]

def _bake1(t):
    import models
    path, (fn, a, k) = t
    np.save(path, sprite(getattr(models, fn)(*a), **k))

def sheet(frames, pal, cols=10, mag=8, bg=(70, 80, 96), pad=2):
    from PIL import Image
    h = max(f.shape[0] for f in frames); w = max(f.shape[1] for f in frames)
    rows = (len(frames)+cols-1)//cols
    im = np.zeros((rows*(h+pad)+pad, cols*(w+pad)+pad, 3), np.uint8); im[:] = bg
    for i, f in enumerate(frames):
        p = pal[i] if isinstance(pal[0][0], tuple) else pal
        y = pad+(i//cols)*(h+pad); x = pad+(i % cols)*(w+pad)
        for c in (1, 2, 3):
            m = f == c; im[y:y+f.shape[0], x:x+f.shape[1]][m] = p[c-1]
    return Image.fromarray(im).resize((im.shape[1]*mag, im.shape[0]*mag), 0)
