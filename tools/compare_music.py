#!/usr/bin/env python3
"""Compares the Mega Drive version (.wav) with the original recording (.ogg): notes (chroma), balance and rhythm.

usage: compare_music.py md.wav original.ogg [...pairs]. 'chance' = the same maths with the music shifted (the floor of the measure)."""
import subprocess, sys
import numpy as np
SR = 22050


def le(f):
    r = subprocess.run(['ffmpeg', '-v', 'error', '-i', f, '-ac', '1', '-ar', str(SR), '-f', 'f32le', '-'], capture_output=True, check=True)
    return np.frombuffer(r.stdout, '<f4')


def analisa(x):
    N, H = 8192, 4096
    q = np.lib.stride_tricks.sliding_window_view(x, N)[::H] * np.hanning(N)
    S = np.abs(np.fft.rfft(q, axis=1)); f = np.fft.rfftfreq(N, 1 / SR)
    ok = (f > 60) & (f < 2500); pc = np.round(69 + 12 * np.log2(np.maximum(f, 1) / 440)).astype(int) % 12
    C = np.stack([np.sqrt(S[:, ok & (pc == k)]).sum(1) for k in range(12)], 1)
    C -= C.min(1, keepdims=True); C /= np.linalg.norm(C, axis=1, keepdims=True) + 1e-9
    P = S ** 2
    faixas = [10 * np.log10(P[:, (f >= a) & (f < b)].sum(1).mean() + 1e-9) for a, b in ((30, 150), (150, 600), (600, 2500), (2500, 8000))]
    return C, np.array(faixas)


if __name__ == '__main__':
    for a, b in zip(sys.argv[1::2], sys.argv[2::2]):
        x, y = le(a), le(b); n = min(len(x), len(y)); (C, fa), (D, fb) = analisa(x[:n]), analisa(y[:n])
        fa -= fa.max(); fb -= fb.max(); m = min(len(C), len(D))
        s = (C[:m] * D[:m]).sum(1).mean(); z = (C[:m] * np.roll(D[:m], m // 3, 0)).sum(1).mean()
        print(f"{a.split('/')[-1]:14} notes {s:.2f} (chance {z:.2f})  MD low..high {np.round(fa).astype(int)}  orig {np.round(fb).astype(int)}  peak {np.abs(x).max():.2f} rms {np.sqrt((x**2).mean()):.3f}")
