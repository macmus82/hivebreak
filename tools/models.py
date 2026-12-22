"""All creature / character / prop models. Everything faces SOUTH at yaw 0."""
import numpy as np
from sdf import Model, sprite
S = np.sin; C = np.cos; PI = np.pi

def marine(step=0, fem=False, gun=True):
    m = Model()
    hw = 2.1 if not fem else 1.8
    for sgn in (1, -1):
        f = step*sgn*2.6; lift = max(0, step*sgn)*1.3
        m.cap((sgn*hw, 0.2, 5.0), (sgn*(hw+.3), -f, 1.3+lift), 1.7, 1.5, 'cloth')
        m.ell((sgn*(hw+.3), -f-.6, 0.9+lift), (1.6, 2.2, 1.1), 'dark')
    m.ell((0, .2, 7.6), (3.6 if not fem else 3.0, 2.6, 3.1), 'armor')
    for sgn in (1, -1): m.ell((sgn*(4.0 if not fem else 3.3), 0, 9.0), (1.8, 1.8, 1.6), 'armorlt')
    if fem:
        m.ell((0, 0.5, 13.4), (3.7, 3.5, 3.4), 'hair')
        m.ell((0, -1.9, 12.0), (2.6, 2.3, 2.0), 'skin')
        m.tor((0, 0.3, 13.7), 3.35, 0.75, 'mid')
        m.cap((0, 3.4, 13.0), (0, 5.4, 8.6), 1.7, 0.9, 'hair')
    else:
        m.ell((0, 0.4, 13.6), (4.1, 4.1, 3.5), 'armor')
        m.ell((0, -2.2, 11.9), (2.8, 2.5, 1.9), 'skin')
        m.box((0, -3.6, 14.3), (1.2, 0.8, 0.8), 'skin', rnd=.2)   # helmet lamp
    m.box((-1.25, -4.3, 12.1), (0.55, 0.9, 0.7), 'void', rnd=.1); m.box((1.25, -4.3, 12.1), (0.55, 0.9, 0.7), 'void', rnd=.1)
    if gun:
        m.cap((2.4, -2.6, 7.4), (1.6, -8.4, 7.2), 1.3, 1.0, 'gun')
        m.cap((4.0, 0, 8.4), (2.4, -3.6, 7.2), 1.2, 1.1, 'armor')
        m.cap((-3.9, 0, 8.4), (0.8, -5.0, 7.2), 1.2, 1.2, 'armor')
        m.ell((1.3, -5.2, 7.6), (1.2, 1.2, 1.2), 'skin')
    return m

def marine_roll(ph, fem=False):
    m = Model(); a = ph*PI*2/3
    m.ell((0, 0, 4.8), (4.8, 5.0, 4.8), 'armor')
    m.ell((0, -4.2*C(a), 4.8+4.2*S(a)), (2.6, 2.0, 2.0), 'skin')
    m.ell((0, 4.2*C(a), 4.8-4.2*S(a)), (3.6, 2.0, 2.0), 'dark')
    return m

def marine_dead(fem=False):
    m = Model()
    m.ell((0, 0, 1.6), (2.9, 4.0, 1.6), 'armor')
    m.ell((0.6, 5.0, 2.0), (2.7, 2.7, 2.2), 'hair' if fem else 'armorlt'); m.ell((0.6, 3.6, 3.0), (1.7, 1.7, 1.5), 'skin')
    m.cap((1.6, -3, 1.2), (3.0, -7, 1.0), 1.5, 1.3, 'cloth'); m.cap((-1.4, -3, 1.2), (-2.6, -6.6, 1.0), 1.5, 1.3, 'cloth')
    m.cap((2.6, 2, 1.4), (5.4, .6, 1.0), 1.2, 1.0, 'armor'); m.cap((-2.6, 2, 1.4), (-5.6, 3.4, 1.0), 1.2, 1.0, 'armor')
    return m

# ------------------------------------------------------------------ enemies
def grub(ph):
    m = Model(k=1.2); w = (0.0, 0.9)[ph]
    for i, (y, r) in enumerate(((3.6, 2.4), (1.2, 3.2), (-1.6, 3.4))):
        m.ell(((-1)**i*w*.7, y, 2.6+(0.7 if (i+ph) % 2 else 0)), (r+.5, r, r-.2), 'flesh')
    m.ell((0, -4.2, 2.9), (2.3, 1.8, 2.0), 'shell', k=0)
    for s in (1, -1):
        m.ell((s*1.1, -5.6, 3.8), .75, 'glow', k=0)
        m.cap((s*1.5, -5.2, 1.8), (s*(2.2-w), -7.4, 1.2), .7, .4, 'bone', k=0)
    return m

def skitter(ph):
    m = Model(k=0.6)
    m.ell((0, 2.2, 4.2), (3.3, 3.9, 2.9), 'shell'); m.ell((0, -2.2, 3.6), (2.3, 2.2, 1.9), 'flesh', k=0)
    for s in (1, -1):
        m.ell((s*.95, -4.1, 4.2), .7, 'glow', k=0)
        for i, y in enumerate((-2.4, -.4, 1.6)):
            sw = (1.3 if (i+ph+(s > 0)) % 2 else -1.3)
            m.limb([(s*1.6, y, 3.6), (s*5.0, y-1.2+sw*.6+i*1.2, 5.8), (s*6.9, y-2.4+sw+i*2.2, 0.4)], .95, .6, 'bone', k=0)
    return m

def spitter(ph):
    m = Model(k=1.0); b = (0, .8)[ph]
    m.ell((0, 1.8, 4.6), (3.6, 4.2, 3.6), 'flesh')
    m.ell((0, -2.4, 7.4+b), (3.0, 3.0, 2.6), 'shell')
    m.ell((0, -4.9, 6.6+b), (1.8, 1.5, 1.4+.3*b), 'glow', k=0)
    m.ell((0, 3.8, 6.6), (2.2, 2.2, 2.0), 'glow', k=0)
    for s in (1, -1):
        m.cap((s*2.6, 0, 3.4), (s*5.2, -2.2-b, 0.8), 1.2, .8, 'flesh', k=0); m.cap((s*2.6, 3, 3.0), (s*5.0, 5.0+b, 0.8), 1.2, .8, 'flesh', k=0)
        m.cap((s*1.6, -2.0, 9.2+b), (s*2.8, 1.0, 11.4+b), .8, .4, 'bone', k=0)
    return m

def warrior(ph):
    """tall biped with a swept crest and blade arms"""
    m = Model(k=0.7); st = (1, -1)[ph]
    for s in (1, -1):
        f = st*s*2.2
        m.limb([(s*1.6, .6, 5.6), (s*2.5, -f*.4-1.2, 3.4), (s*2.4, -f, .8)], 1.4, .9, 'shell', k=0)
    m.ell((0, .4, 7.6), (2.7, 2.3, 3.0), 'shell')
    m.ell((0, -1.9, 7.6), (1.3, .7, 1.9), 'bone', k=0)
    m.ell((0, .9, 12.6), (2.5, 4.6, 2.2), 'shell', tilt=-.45)            # long crest
    m.ell((0, -2.6, 11.2), (1.7, 1.4, 1.2), 'bone', k=0)
    for s in (1, -1):
        m.ell((s*1.5, -2.6, 12.4), .75, 'glow', k=0)
        m.limb([(s*2.6, 0, 9.4), (s*5.2, -1.0+st*s, 8.2), (s*4.6, -5.0+st*s*1.4, 6.0)], 1.1, .8, 'shell', k=0)
        m.cap((s*4.6, -4.6+st*s*1.4, 6.2), (s*3.6, -8.4+st*s*1.4, 5.2), .9, .3, 'bone', k=0)
    m.limb([(0, 2.2, 5.6), (st*1.6, 5.0, 3.4), (-st*1.2, 7.4, 4.6)], 1.1, .4, 'shell', k=0)
    return m

def wasp(ph):
    m = Model(k=.6); z = 8
    m.ell((0, -1.8, z), (2.3, 2.2, 2.2), 'shell'); m.ell((0, 2.8, z-1.2), (2.1, 3.4, 2.0), 'flesh', tilt=.4)
    m.cap((0, 5.4, z-2.4), (0, 7.4, z-4.0), .7, .3, 'bone', k=0)
    for s in (1, -1):
        m.ell((s*1.3, -3.5, z+.5), .95, 'glow', k=0)
        if ph: m.ell((s*4.8, .8, z+2.4), (3.4, 1.7, .5), 'bone', k=0, yaw=s*.35)
        else:  m.ell((s*4.2, .8, z+4.6), (1.6, 1.9, 2.6), 'bone', k=0)
        m.cap((s*1.0, -1.8, z-1.6), (s*1.8, -3.6, z-4.2), .5, .3, 'shell', k=0)
    return m

def bloater(ph):
    m = Model(k=1.3); p = (0, .7)[ph]
    m.ell((0, .6, 6.0+p*.4), (5.0+p, 4.6+p, 4.8+p*.4), 'flesh')
    for (x, y, z, r) in ((-2.6, -2.4, 8.0, 1.6), (2.8, -2.8, 6.4, 1.4), (.4, -4.2, 5.0, 1.2), (.8, .6, 10.6, 1.6), (-3.8, .8, 5.0, 1.3), (3.8, 2.0, 9.0, 1.2)):
        m.ell((x*(1+.12*p), y*(1+.12*p), z), r, 'glow', k=0)
    for s in (1, -1): m.cap((s*2.6, -.4, 2.0), (s*3.2, -1.2+s*(ph*2-1), .6), 1.6, 1.4, 'shell', k=0)
    return m

def trooper(ph):
    """infected guard: human silhouette, split head"""
    m = Model(); st = (1, -1)[ph]
    for s in (1, -1):
        f = st*s*2.2; m.cap((s*2, .2, 5), (s*2.2, -f, 1.3), 1.6, 1.4, 'cloth'); m.ell((s*2.2, -f-.6, .8), (1.5, 2, 1), 'dark')
    m.ell((0, .2, 7.8), (3.4, 2.5, 3.2), 'cloth')
    m.ell((0, -2.0, 8.2), (1.6, .9, 1.6), 'glow')
    m.ell((0, 0, 12.8), (3.0, 3.0, 2.8), 'bone')
    m.ell((1.9, .8, 14.6), (2.2, 2.2, 2.2), 'flesh'); m.cap((2, 1, 15), (4.6, 1.6, 16.2), .8, .4, 'flesh')
    m.box((-1.2, -2.9, 12.8), (.6, .8, .6), 'void', rnd=.1); m.ell((1.3, -2.8, 13.2), .8, 'glow')
    m.cap((2.2, -2.0, 8), (1.6, -7.8, 7.6), 1.1, .8, 'gun'); m.cap((3.4, 0, 9), (2.2, -3.4, 7.8), 1.1, 1, 'cloth'); m.cap((-3.4, 0, 9), (1, -4.8, 7.8), 1.1, 1, 'bone')
    return m

def stalker(ph):
    m = Model(k=.7); st = (1, -1)[ph]
    m.ell((0, 1.6, 4.8), (2.5, 4.6, 2.2), 'shell'); m.ell((0, -3.6, 5.8), (2.1, 2.6, 1.7), 'shell')
    for s in (1, -1):
        m.ell((s*1.2, -5.4, 6.4), .7, 'glow', k=0)
        m.limb([(s*1.8, -1.8, 4.6), (s*4.6, -2.8+st*s*1.6, 5.4), (s*4.4, -5.6+st*s*1.8, .6)], 1.1, .6, 'shell', k=0)
        m.limb([(s*1.8, 3.6, 4.4), (s*4.8, 3.6-st*s*1.4, 5.6), (s*5.0, 6.4-st*s*1.8, .6)], 1.2, .6, 'shell', k=0)
        m.cap((s*.9, -5.6, 4.8), (s*1.3, -7.6, 3.8), .5, .3, 'bone', k=0)
    for i in range(4): m.cap((0, -1+i*1.9, 6.8), (0, -.2+i*1.9, 8.6), .7, .3, 'bone', k=0)
    m.limb([(0, 5.6, 4.6), (st*2.0, 8.0, 3.8)], 1.0, .4, 'shell', k=0)
    return m

def brute(ph):
    """24x24 heavy"""
    m = Model(k=1.0); st = (1, -1)[ph]
    for s in (1, -1):
        f = st*s*2.6; m.limb([(s*3.4, .8, 7), (s*4.6, -f*.5, 4.4), (s*4.4, -f, 1.2)], 2.6, 2.0, 'shell', k=0)
    m.ell((0, .8, 11.2), (6.0, 4.6, 5.0), 'shell'); m.ell((0, -2.8, 10.4), (3.2, 1.9, 3.6), 'flesh', k=0)
    m.ell((0, -4.0, 14.2), (2.9, 2.7, 2.4), 'bone', k=0)
    m.box((0, -6.6, 13.2), (1.9, .8, .6), 'void', rnd=.2)
    for s in (1, -1):
        m.ell((s*1.4, -6.0, 15.0), .9, 'glow', k=0)
        m.ell((s*6.0, .4, 14.2), (3.0, 3.0, 2.6), 'shell', k=0)
        m.cap((s*6.2, .4, 15.6), (s*8.0, 2.2, 18.6), 1.1, .4, 'bone', k=0)
        m.limb([(s*7.0, 0, 12.4), (s*8.4, -2.4+st*s*1.6, 8.4), (s*6.8, -5.6+st*s*2.2, 5.0)], 2.2, 2.0, 'shell', k=0)
        for j in (-1, 0, 1): m.cap((s*6.8+j*1.3, -6.4+st*s*2.2, 4.8), (s*6.5+j*1.5, -8.8+st*s*2.2, 3.8), .7, .3, 'bone', k=0)
    return m

def pod(ph):
    m = Model(k=.8)
    m.ell((0, 0, 1.2), (6.0, 5.2, 1.8), 'shell')
    m.ell((0, 0, 6.2), (4.0, 3.8, 6.0), 'flesh')
    for a in range(5):
        t = a*2*PI/5+.3; m.limb([(5.4*C(t), 5*S(t), .8), (4.4*C(t), 4.2*S(t), 4.4), (2.6*C(t), 2.6*S(t), 8.4)], .9, .5, 'shell', k=0)
    o = (0, 1.2, 2.6)[ph]
    if ph:
        m.ell((0, -.2, 11.2), (o, o, 1.2), 'glow', k=0)
        for a in range(4):
            t = a*PI/2+PI/4; m.cap((1.8*C(t), 1.8*S(t), 10.4), ((1.6+o)*C(t), (1.6+o)*S(t), 13.2), 1.2, .5, 'flesh', k=0)
    else: m.box((0, -2.0, 11.4), (.4, 2.0, .8), 'void', rnd=.1)
    return m

def turret(ph):
    m = Model()
    m.cap((0, 0, 0.6), (0, 0, 2.6), 5.0, 4.6, 'shell'); m.ell((0, 0, 6.4), (4.0, 4.0, 3.6), 'shell')
    for s in (1, -1): m.cap((s*1.5, -2.4, 6.6), (s*1.5, -7.4+ph*1.4, 6.6), 1.1, 1.0, 'gun')
    m.ell((0, -3.2, 8.2), 1.2, 'glow'); m.ell((0, 0, 9.9), (1.6, 1.6, .8), 'bone')
    return m

def survivor(ph):
    m = Model(); st = (1, -1)[ph]
    for s in (1, -1): m.cap((s*1.6, .2, 4.6), (s*1.8, -st*s*1.8, 1.0), 1.5, 1.2, 'dark')
    m.ell((0, .2, 7.0), (3.0, 2.4, 3.2), 'armor'); m.ell((0, 0, 11.8), (3.0, 3.0, 3.0), 'skin'); m.ell((0, 1.0, 13.2), (3.2, 3.0, 2.4), 'dark')
    for s in (1, -1):
        m.cap((s*2.8, 0, 8.6), (s*4.6, -1.0, 12.8+st*s), 1.1, .9, 'skin'); m.box((s*1.1, -2.9, 11.8), (.45, .8, .6), 'void', rnd=.1)
    return m

# ------------------------------------------------------------------ bosses
def sentinel(ph):
    """48x48 security walker"""
    m = Model(); st = (0, 1, -1)[ph]
    for s in (1, -1):
        f = st*s*3.0; lift = max(0, st*s)*2
        m.limb([(s*9, 1, 15), (s*15, 2-f*.5, 13+lift), (s*14, -f, 5+lift)], 3.2, 2.6, 'shell')
        m.box((s*14, -f-1.2, 2.2+lift), (4.6, 6.4, 2.4), 'flesh', rnd=1.0)
        m.ell((s*15, 2-f*.5, 13.5+lift), 3.6, 'bone')
    m.box((0, 0, 19), (12, 8.5, 6.4), 'shell', rnd=2.4)
    m.box((0, -7.4, 20), (7.4, 2.4, 3.4), 'dark', rnd=.8)
    m.ell((0, -9.4, 20.4), (3.0, 1.6, 2.6), 'glow')
    m.box((0, 1, 27), (7, 5.6, 2.6), 'flesh', rnd=1.4)
    for s in (1, -1):
        m.box((s*14.8, -1, 22), (3.4, 6.0, 4.0), 'flesh', rnd=1.0)
        for z in (20.6, 23.6): m.cap((s*14.8, -6, z), (s*14.8, -13.5, z), 1.5, 1.5, 'gun')
        m.cap((s*5, 3, 28), (s*7.4, 4.4, 36), .7, .5, 'bone'); m.ell((s*7.4, 4.4, 36.4), 1.3, 'glow')
    return m

def ravager(ph):
    """32x32 charging beast"""
    m = Model(k=1.6); st = (1, -1)[ph]
    m.ell((0, 5, 9.6), (6.0, 7.6, 6.0), 'shell'); m.ell((0, -2, 11.0), (7.4, 6.6, 6.8), 'shell')
    m.ell((0, -9.6, 9.0), (5.4, 4.2, 4.0), 'bone', k=0)
    m.box((0, -13.0, 7.0), (3.6, 1.4, 1.0), 'void', rnd=.3)
    for s in (1, -1):
        m.ell((s*2.8, -12.6, 10.6), 1.2, 'glow', k=0)
        m.limb([(s*4.4, -9.6, 10.6), (s*9.6, -11.4, 12.0), (s*10.0, -15.4, 12.6)], 2.0, .7, 'bone', k=0)
        m.limb([(s*5.6, -3, 7), (s*8.4, -4+st*s*2.4, 4.4), (s*7.8, -6+st*s*3, 1.4)], 2.7, 2.0, 'flesh', k=0)
        m.limb([(s*4.6, 8, 7), (s*7.6, 8-st*s*2.4, 4.6), (s*7.0, 7-st*s*3, 1.4)], 2.7, 2.0, 'flesh', k=0)
    for i in range(4): m.cap((0, -3+i*4, 16.2-i*1.4), (0, -1+i*4, 20-i*1.6), 1.6, .5, 'bone', k=0)
    m.limb([(0, 11, 8), (st*3, 14.5, 6)], 1.8, .7, 'shell', k=0)
    return m

def wormhead(op):
    m = Model(k=1.2)
    m.ell((0, 2, 9), (9.4, 10, 8.6), 'flesh')
    m.ell((0, -7.0, 9.4), (6.6, 3.6, 6.0), 'shell', k=0); m.ell((0, -9.6, 9.4), (4.4+op, 1.8, 3.8+op), 'void', k=0)
    for a in range(6):
        t = a*PI/3+.5; r = 5.6+op*1.4
        m.cap((r*C(t), -9, 9.4+r*S(t)), ((r-2.6+op*2)*C(t), -14, 9.4+(r-2.6+op*2)*S(t)), 1.5, .4, 'bone', k=0)
    for s in (1, -1):
        m.ell((s*6.4, -2.4, 15.0), 1.7, 'glow', k=0); m.ell((s*8.2, 2.0, 13.4), 1.2, 'glow', k=0)
    for i in range(3): m.tor((0, 3+i*3.0, 9), 8.8-i*.5, 1.0, 'shell', axis='y', k=0)
    return m
def wormseg(i):
    m = Model(k=.8); m.ell((0, 0, 6), (6.6, 6.4, 6.0), 'flesh'); m.tor((0, 0, 5.6), 6.3, 1.1, 'shell', k=0)
    for a in range(4): t = a*PI/2+PI/4*i; m.cap((3.6*C(t), 3.6*S(t), 10.4), (4.8*C(t), 4.8*S(t), 13), 1.0, .3, 'bone', k=0)
    return m

def coreorb(ph):
    """32x32 reactor guardian"""
    m = Model()
    m.ell((0, 0, 15), (10.5, 10.5, 10.5), 'shell')
    m.ell((0, -8.4, 17.6), (5.4, 3.6, 5.0), 'bone'); m.ell((0, -10.9, 18.4), (3.0+ph*.7, 1.8, 2.8+ph*.7), 'glow'); m.ell((0, -12.4, 18.8), (.9, .9, 1.5), 'void')
    m.tor((0, 0, 14), 11.4, 1.5, 'flesh')
    for a in range(8): t = a*PI/4+ph*PI/8; m.ell((11.8*C(t), 11.8*S(t), 14), 1.8, 'bone')
    for s in (1, -1): m.limb([(s*4, 2, 24), (s*6, 3, 28.6)], 1.4, .8, 'gun')
    return m
def shieldpod(ph):
    m = Model(); m.ell((0, 0, 7), (5.6, 5.6, 5.0), 'flesh'); m.ell((0, -3.6, 8.6), (2.4, 2.4, 2.0), 'glow' if ph else 'bone')
    for a in range(4): t = a*PI/2+PI/4; m.cap((4.6*C(t), 4.6*S(t), 7), (7.0*C(t), 7.0*S(t), 7), 1.3, .6, 'shell')
    return m

def broodmother(ph):
    """48x48 spider: 0/1 walk, 2 crouched to leap"""
    m = Model(k=2.0); st = (1, -1, 0)[ph]; dz = (0, 0, -4)[ph]
    m.ell((0, 8, 14+dz), (10.4, 11.0, 9.6), 'flesh'); m.ell((0, -5, 12.5+dz), (7.4, 7.0, 6.2), 'shell')
    for (x, y, z, r) in ((-5, 6, 21.6, 2.3), (4.6, 4.4, 22, 2.1), (0, 11, 23.4, 2.6), (-7.4, 12, 18.4, 2.0), (7.6, 11, 18.8, 2.2), (0, 2.4, 21, 1.6)): m.ell((x, y, z+dz), r, 'glow', k=0)
    for s in (1, -1):
        for (x, y, z, r) in ((2.2, -11.2, 14.8, 1.5), (4.8, -9.6, 16.4, 1.1), (1.8, -9.8, 17.4, 1.0)): m.ell((s*x, y, z+dz), r, 'glow', k=0)
        m.limb([(s*3, -10.4, 10+dz), (s*5, -15, 8+dz), (s*2.0, -17.6, 5+dz)], 1.8, .6, 'bone', k=0)
        for i, (y0, y1) in enumerate(((-7, -13), (-3.4, -3.6), (0, 6), (3, 14))):
            sw = (2.2 if (i+(s > 0)) % 2 else -2.2)*st
            m.limb([(s*5.4, y0, 13+dz), (s*13.4, (y0+y1)/2+sw*.5, 21+dz*.4), (s*19.6, y1+sw, 1.0)], 2.1, .9, 'shell', k=0)
            m.ell((s*13.4, (y0+y1)/2+sw*.5, 21+dz*.4), 2.0, 'bone', k=0)
    return m

def queenhead(op):
    """48x40 queen's head that lunges on a neck"""
    m = Model(k=1.6)
    m.ell((0, 5, 18), (9.0, 13.0, 6.4), 'shell', tilt=-.3)
    for s in (1, -1):
        m.limb([(s*4, 5, 21), (s*11, 11, 25), (s*18, 13, 24)], 4.0, 1.4, 'shell', k=1.2)
        m.limb([(s*3, 9, 22), (s*6, 17, 29), (s*8, 20, 33)], 3.2, 1.0, 'shell', k=1.2)
        m.ell((s*4.6, -5.0, 17.6), (1.9, 1.4, 1.2), 'glow', k=0); m.ell((s*6.6, -1.4, 19.2), (1.3, 1.1, 1.0), 'glow', k=0)
        m.limb([(s*4.4, -6, 11.6), (s*8.6, -9.4, 8.2-op), (s*4.4, -14, 4.6-op)], 2.0, .7, 'bone', k=0)
    m.ell((0, -7.4, 14.0), (5.6, 4.6, 3.4), 'bone', k=0)
    m.ell((0, -9.6, 10.2-op*1.6), (4.4, 3.2, 2.0), 'bone', k=0)
    if op: m.ell((0, -10.2, 12.2-op*.6), (3.8, 2.6, 1.2+op*.6), 'void', k=0)
    for s in (-1, 0, 1): m.cap((s*2.2, -11.0, 12.2), (s*2.2, -12.0, 10.0), .7, .3, 'glow', k=0)
    return m
def queenclaw(ph):
    m = Model(k=1.0); m.limb([(0, 11, 14), (0, 4, 15), (0, -1, 9)], 3.0, 3.0, 'shell')
    for i in (-1, 0, 1): m.limb([(i*2.6, -1.6, 9), (i*(5.4-ph*2.4), -6, 8-ph*2), (i*(4.4-ph*2), -10.6, 3-ph)], 1.8, .5, 'bone', k=0)
    return m
def source(ph):
    """32x32 the thing the queen was protecting"""
    m = Model(k=1.8); p = ph*.9
    m.ell((0, 1, 16), (9.4+p, 8.6+p, 8.8), 'flesh')
    m.ell((0, -7.6, 16.4), (4.8, 3.0, 4.4), 'bone', k=0); m.ell((0, -10.0, 16.8), (2.6, 1.7, 3.0), 'glow', k=0); m.ell((0, -11.4, 17), (.8, .8, 2.4), 'void', k=0)
    for a in range(7):
        t = a*2*PI/7+.4; w = S(a*2+ph*PI)*2.0
        m.limb([(7*C(t), 6*S(t), 11), (11*C(t)+w, 10*S(t), 6), (12.6*C(t)-w, 11*S(t), 1.6)], 2.2, .7, 'shell', k=.8)
    for a in range(5): t = a*2*PI/5+1; m.ell((5.4*C(t), 5*S(t), 23.6), 1.5, 'glow', k=0)
    return m
