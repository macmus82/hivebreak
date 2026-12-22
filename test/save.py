"""Finish the campaign, switch off, switch on: are the extra modes still unlocked and the options remembered?"""
import sys, os, io; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); from gb import *
def off(g): f = io.BytesIO(); g.pb.stop(save=True, ram_file=f) ; f.seek(0); return f
g = GB(); g.play(); g.w('area', 6); g.w('saved', 19); g.w('conts_used', 0); g.w('area_done', 1); g.run(100, ''); g.ready()
for k in range(14):
    if g.g('sv', 4) and k > 6: break
    g.run(200, ''); g.tap('a', 20)
print('after the ending: unlocked', g.g('sv', 4), 'true ending', g.g('sv', 9))
f = off(g); h = GB(ram=f); h.run(100, ''); h.ready(); print('after a power cycle: unlocked', h.g('sv', 4), 'true ending', h.g('sv', 9)); a = h.g('sv', 4)
f = off(h); d = bytearray(f.getvalue()); d[4] ^= 0x55; q = GB(ram=io.BytesIO(bytes(d))); q.run(100, ''); q.ready(); print('damaged save: starts clean, unlocked', q.g('sv', 4)); print('ok' if a == 1 and q.g('sv', 4) == 0 else 'FAIL')
