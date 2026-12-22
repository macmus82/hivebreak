"""Films real play (picture + sound) on the accurate core. film.py <out.mp4> <clip> [<clip> ...]   clip = title | area:<n>:<seed>:<skip s>:<length s> | boss:<n>:<seed>:<skip s>:<length s>"""
import sys, os, subprocess, tempfile; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import gb, sameboy; gb.GB = sameboy.SB
import numpy as np, wave; from sameboy import SB, L; from bot import *
R = 48000; FPS = 4194304/70224; out = sys.argv[1]; parts = []
def film(g, secs, step, path):
    n = int(secs*FPS); buf = np.zeros((int(R*(secs+2)), 2), np.int16)
    p = subprocess.Popen(['ffmpeg', '-y', '-v', 'error', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-s', '160x144', '-r', '%f' % FPS, '-i', '-', '-vf', 'scale=960:864:flags=neighbor', '-c:v', 'libx264', '-crf', '14', '-pix_fmt', 'yuv420p', path+'.v.mp4'], stdin=subprocess.PIPE)
    L.m_aud(g.m, buf.ctypes.data, len(buf)); i = 0
    while i < n:
        if step: step()
        for _ in range(4 if step else 1): g.run(1); p.stdin.write(np.ctypeslib.as_array(L.m_px(g.m), (144, 160, 4))[..., :3].tobytes()); i += 1
    k = L.m_an(g.m); L.m_aud(g.m, None, 0); p.stdin.close(); p.wait(); x = buf[:k]; f = np.minimum(1, np.minimum(np.arange(k), np.arange(k)[::-1])/2400)[:, None]
    w = wave.open(path+'.wav', 'wb'); w.setnchannels(2); w.setsampwidth(2); w.setframerate(R); w.writeframes((x*f).astype(np.int16).tobytes()); w.close()
    subprocess.check_call(['ffmpeg', '-y', '-v', 'error', '-i', path+'.v.mp4', '-i', path+'.wav', '-c:v', 'copy', '-c:a', 'aac', '-b:a', '192k', '-shortest', path+'.mp4']); return path+'.mp4'
with tempfile.TemporaryDirectory() as T:
    for q, c in enumerate(sys.argv[2:]):
        t = c.split(':'); g = SB(rate=R); path = os.path.join(T, 'c%d' % q)
        if t[0] == 'title': g.run(40); parts.append(film(g, float(t[1]) if len(t) > 1 else 5, None, path)); continue
        a, seed, skip, ln = int(t[1]), int(t[2]), float(t[3]), float(t[4]); g.play(boss=t[0] == 'boss')
        if a > 1: assert goto(g, a-1)
        b = Bot(g, seed=seed); e = g.n+skip*60
        def act(): g.w('p_hp', max(3, g.g('p_hp'))); g.hold(b.think())
        while g.n < e: act(); g.run(4)
        while not g.g('playing') or g.g('black'): g.run(4, 'a'); g.run(8, '')
        parts.append(film(g, ln, act, path)); print(c, 'kills', g.g16('kills'), 'area', g.g('area')+1, 'hp', g.g('p_hp'))
    open(os.path.join(T, 'l.txt'), 'w').write(''.join("file '%s'\n" % p for p in parts)); subprocess.check_call(['ffmpeg', '-y', '-v', 'error', '-f', 'concat', '-safe', '0', '-i', os.path.join(T, 'l.txt'), '-c', 'copy', '-movflags', '+faststart', out])
print(out, os.path.getsize(out)//1024, 'KB')
