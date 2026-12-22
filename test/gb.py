"""Headless test harness: PyBoy + the linker's symbol table."""
import os, re, sys, warnings; warnings.filterwarnings('ignore')
from pyboy import PyBoy
from PIL import Image
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
B = {'a': 'a', 'b': 'b', 's': 'start', 'e': 'select', 'u': 'up', 'd': 'down', 'l': 'left', 'r': 'right'}
class GB:
    def __init__(s, rom=None, sound=False, ram=None):
        s.rom = rom or os.path.join(ROOT, 'build', 'hivebreak.gbc')
        s.pb = PyBoy(s.rom, window='null', sound_emulated=sound, cgb=True, log_level='ERROR', ram_file=ram); s.pb.set_emulation_speed(0); s.sym = {}; s.held = set(); s.n = 0
        for l in open(os.path.join(ROOT, 'build', 'hivebreak.noi')):
            m = re.match(r'DEF (\S+) 0x([0-9A-Fa-f]+)', l)
            if m: s.sym[m.group(1)] = int(m.group(2), 16)
        for i, k in enumerate(('b_type', 'b_px', 'b_py', 'b_z', 'b_spr', 'b_att')): s.sym['_'+k] = 0xD800+16*i      # fixed pages, see game.h
        for i, k in enumerate(('e_st', 'e_px', 'e_py')): s.sym['_'+k] = 0xD900+16*i
    def a(s, n): return s.sym['_'+n] & 0xFFFF
    def g(s, n, i=0): return s.pb.memory[s.a(n)+i]
    def g16(s, n, i=0): a = s.a(n)+2*i; return s.pb.memory[a] | s.pb.memory[a+1] << 8
    def w(s, n, v, i=0): s.pb.memory[s.a(n)+i] = v & 255
    def w16(s, n, v, i=0): a = s.a(n)+2*i; s.pb.memory[a] = v & 255; s.pb.memory[a+1] = v >> 8 & 255
    def has(s, n): return '_'+n in s.sym
    def arr(s, n, k): a = s.a(n); return list(s.pb.memory[a:a+k])
    def hold(s, keys):
        k = set(keys)
        for x in s.held-k: s.pb.button_release(B[x])
        for x in k-s.held: s.pb.button_press(B[x])
        s.held = k
    def run(s, n=1, keys=None, render=False):
        if keys is not None: s.hold(keys)
        if n > 1: s.pb.tick(n-1, False)
        s.pb.tick(1, True); s.n += n
    def tap(s, k, after=12): s.run(4, k); s.run(after, '')
    def shot(s, path=None, z=1):
        im = s.pb.screen.image.convert('RGB').copy()
        if z != 1: im = im.resize((160*z, 144*z), 0)
        if path: im.save(path)
        return im
    def ready(s, lim=600):
        """run until a screen has finished fading in"""
        s.run(6, '')
        for _ in range(lim):
            if not s.g('black'): break
            s.run(1)
        s.run(10)
    def play(s, boss=False, infinite=False, char=0, hard=0, cb=None):
        """boot -> title -> first playable frame"""
        cb = cb or (lambda *_: 0); s.run(60, ''); s.ready(); cb('title'); s.tap('s', 12); cb('menu')
        if boss or infinite:
            s.w('sv', 1, 4)
            for _ in range(3 if boss else 2): s.tap('d', 8)
            cb('menu2')
        s.tap('s', 8); s.ready()
        if s.g('p_char') != char: s.tap('r', 8)
        if hard: s.tap('d', 8); s.tap('r', 8)
        cb('setup'); s.tap('s', 8); s.ready(); k = 0
        while not s.g('playing') and k < 60:
            s.run(20, ''); s.tap('a', 8); s.tap('a', 8)
            if not s.g('black') and k in (1, 6, 7, 8, 9, 10, 11, 12): cb('story%d' % k)
            k += 1
        s.ready()
def sheet(ims, cols, path, z=2):
    w, h = ims[0].size; r = (len(ims)+cols-1)//cols; o = Image.new('RGB', (cols*(w+4), r*(h+4)), (60, 60, 60))
    for i, im in enumerate(ims): o.paste(im, (i % cols*(w+4), i//cols*(h+4)))
    o = o.resize((o.width*z, o.height*z), 0); o.save(path)
