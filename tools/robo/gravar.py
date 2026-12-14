"""Refaz uma partida desde ligar o console, so com os botoes gravados, e filma. uso: gravar.py LOG.json SAIDA.mp4 [quadros a mais no fim] [limite de botoes]"""
import subprocess, wave
from jogador import *
log, sai = sys.argv[1:3]; mais = int(sys.argv[3]) if len(sys.argv) > 3 else 3600
P = json.loads((TR / log).read_text())['teclas']; P = P[:int(sys.argv[4])] if len(sys.argv) > 4 else P
s = Sim(False); e = s.e; tmp = Path(sai).with_suffix('.tmp.mp4'); som = Path(sai).with_suffix('.tmp.wav')
s.passo(''); h, w = 224, 320; n = 0; taxa = '952472/15895'
w_ = wave.open(str(som), 'wb'); w_.setnchannels(2); w_.setsampwidth(2); w_.setframerate(int(round(e.rate)))
f = subprocess.Popen(['ffmpeg', '-v', 'error', '-y', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-s', f'{w}x{h}', '-r', taxa, '-i', '-', '-vf', f'scale={w * 3}:{h * 3}:flags=neighbor', '-c:v', 'libx264', '-preset', 'veryfast', '-crf', '23', '-pix_fmt', 'yuv420p', str(tmp)], stdin=subprocess.PIPE)
def filma():
    global n
    q = e.rgb()
    if q.shape[:2] != (h, w): z = np.zeros((h, w, 3), np.uint8); a, b = min(h, q.shape[0]), min(w, q.shape[1]); z[:a, :b] = q[:a, :b]; q = z
    f.stdin.write(q.tobytes()); n += 1
    for a in e.audio: w_.writeframes(a.astype('<i2').tobytes())
    e.audio.clear()
filma(); vida = 1; mortes = 0
for i, t in enumerate(P[1:] + [''] * mais):
    s.passo(t); filma()
    if i > 600:
        v = s.v('herohp') > 0; mortes += vida and not v; vida = v
    if i == len(P) - 2: print('fim dos botoes: nivel', s.v('level'), 'vida', s.fx('herohp'), 'tempo', s.r32(SIM['playTime']) / 3600, 'min; mortes', mortes, flush=True)
    if n % 36000 == 0: print(n, flush=True)
    if i >= len(P) - 2 and (i - len(P) + 2) % 300 == 0: e.shot(str(TR / f'fim{(i - len(P) + 2) // 300:02d}.png'))
f.stdin.close(); f.wait(); w_.close()
subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', str(tmp), '-i', str(som), '-c:v', 'copy', '-c:a', 'aac', '-b:a', '160k', '-movflags', '+faststart', sai], check=True); tmp.unlink(); som.unlink()
print('pronto', sai, n, 'quadros')
