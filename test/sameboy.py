"""The same harness on the SameBoy core (cycle accurate, real link port). SAMEBOY_LIB = libsb.dylib, SAMEBOY_BOOT = cgb_boot.bin"""
import ctypes as C, os, re
import numpy as np
from gb import GB as _GB, ROOT, sheet
from PIL import Image
L = C.CDLL(os.environ['SAMEBOY_LIB']); vp = C.c_void_p
for n, r, a in (('m_new', vp, (C.c_char_p, C.c_char_p, C.c_int)), ('m_link', None, (vp, vp)), ('m_cut', None, (vp, vp)), ('m_run', None, (vp, C.c_int)), ('m_run2', None, (vp, vp, C.c_int, C.c_int)), ('m_key', None, (vp, C.c_int, C.c_int)), ('m_ram', C.POINTER(C.c_uint8), (vp,)), ('m_idle', None, (vp, C.c_int, C.c_int)), ('m_snap', C.POINTER(C.c_uint8), (vp,)), ('m_px', C.POINTER(C.c_uint8), (vp,)), ('m_ser', C.c_uint, (vp,)), ('m_rd', C.c_int, (vp, C.c_int)), ('m_aud', None, (vp, vp, C.c_int)), ('m_an', C.c_int, (vp,))):
    f = getattr(L, n); f.restype = r; f.argtypes = a
K = dict(r=0, l=1, u=2, d=3, a=4, b=5, e=6, s=7)
class Mem:
    def __init__(s, m): s.m = m; s.ram = L.m_ram(m)
    def __getitem__(s, k):
        if isinstance(k, slice): return [s[i] for i in range(k.start, k.stop)]
        return s.ram[k-0xC000] if 0xC000 <= k < 0xE000 else L.m_rd(s.m, k)
    def __setitem__(s, k, v): assert 0xC000 <= k < 0xE000; s.ram[k-0xC000] = v
class Shim: pass
class SB(_GB):
    """drop-in for gb.GB"""
    peer = None; ppm = 0
    def __init__(s, rom=None, rate=0):
        s.rom = rom or os.path.join(ROOT, 'build', 'hivebreak.gbc'); s.m = L.m_new(os.environ['SAMEBOY_BOOT'].encode(), s.rom.encode(), rate); assert s.m; s.pb = Shim(); s.pb.memory = Mem(s.m); s.held = set(); s.n = 0; s.sym = {}
        for l in open(os.path.join(ROOT, 'build', 'hivebreak.noi')):
            m = re.match(r'DEF (\S+) 0x([0-9A-Fa-f]+)', l)
            if m: s.sym[m.group(1)] = int(m.group(2), 16)
        for i, k in enumerate(('b_type', 'b_px', 'b_py', 'b_z', 'b_spr', 'b_att')): s.sym['_'+k] = 0xD800+16*i
        for i, k in enumerate(('e_st', 'e_px', 'e_py')): s.sym['_'+k] = 0xD900+16*i
        L.m_run(s.m, 200)       # the console's own start-up animation
    def hold(s, keys):
        k = set(keys)
        for x in s.held-k: L.m_key(s.m, K[x], 0)
        for x in k-s.held: L.m_key(s.m, K[x], 1)
        s.held = k
    def run(s, n=1, keys=None, render=False):
        if keys is not None: s.hold(keys)
        if s.peer: L.m_run2(s.m, s.peer.m, n, s.ppm)
        else: L.m_run(s.m, n)
        s.n += n
    def shot(s, path=None, z=1):
        a = np.ctypeslib.as_array(L.m_px(s.m), (144, 160, 4))[..., :3].copy(); im = Image.fromarray(a, 'RGB')
        if z != 1: im = im.resize((160*z, 144*z), 0)
        if path: im.save(path)
        return im
