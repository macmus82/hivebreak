"""Records music and effects from the accurate core. audio.py songs|sfx|slow <out dir>  -> one WAV each + level and pitch report"""
import sys, os, wave; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import ctypes as C, numpy as np
from sameboy import SB, L
from concurrent.futures import ThreadPoolExecutor
what, out = sys.argv[1], sys.argv[2]; R = 48000; os.makedirs(out, exist_ok=True)
def rec(g, frames):
    n = int(R*frames/59.7)+R; buf = np.zeros((n, 2), np.int16); L.m_aud(g.m, buf.ctypes.data, n); L.m_run(g.m, frames); k = L.m_an(g.m); L.m_aud(g.m, None, 0); return buf[:k]
def save(name, x):
    w = wave.open(os.path.join(out, name+'.wav'), 'wb'); w.setnchannels(2); w.setsampwidth(2); w.setframerate(R); w.writeframes(x.tobytes()); w.close()
def stats(x):
    m = x.astype(float).mean(1)/32768; f = np.abs(np.fft.rfft(m*np.hanning(len(m)))); q = np.fft.rfftfreq(len(m), 1/R); b = [np.sqrt((f[(q >= lo) & (q < hi)]**2).sum()) for lo, hi in ((20, 150), (150, 600), (600, 2500), (2500, 16000))]; t = sum(b) or 1
    w = R//10; e = np.sqrt((m[:len(m)//w*w].reshape(-1, w)**2).mean(1)); return 'rms %5.3f peak %5.3f dc %+.3f quiet %3d%%  bass/low/mid/high %s' % (np.sqrt((m**2).mean()), abs(x).max()/32768, m.mean(), 100*(e < .003).mean(), ' '.join('%2d' % (100*v/t) for v in b))
def boot(): g = SB(rate=R); g.run(260, ''); return g
def song(n): g = boot(); g.w('want_song', n); g.run(30); x = rec(g, 60*40); save('song%02d' % n, x); return n, stats(x)
def sfx(n): g = boot(); g.w('want_song', 0); g.run(30); g.w('sfx_req', n); g.w('sfx_pri', 255); x = rec(g, 50); save('sfx%02d' % n, x); return n, stats(x)
f, r = (song, range(1, 13)) if what == 'songs' else (sfx, range(1, 34))
with ThreadPoolExecutor(6) as ex:
    for n, s in ex.map(f, r): print('%s %2d  %s' % (what, n, s))
