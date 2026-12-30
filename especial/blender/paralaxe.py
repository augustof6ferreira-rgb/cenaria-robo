#!/usr/bin/env python3
"""paralaxe.py: 1 imagem + Z-Depth + máscaras -> clipe com paralaxe 3D, água e nuvens em movimento, em 1080x1920.

uso:  python3 paralaxe.py <pasta com hd.png, prof.npz, ceu.png, cam.json> saida.mp4 [--anda 0.46] [--ver 0 75 149]
  --anda   metros que a câmera avança no clipe (0.46 = teste aprovado, câmera baixa; 0.80 = câmera alta, wide_horizon)
  --ver    só alguns quadros, em <pasta>/ver_NNN.png
A geometria roda na resolução da imagem; o aumento para 1080x1920 vem antes da cor e do grão, para o grão ficar nítido.
Precisa de: pip install numpy opencv-python-headless numba, e do ffmpeg.
"""
import numpy as np, cv2, json, sys, math, subprocess, time, os
from numba import njit, prange
arg = lambda n, p: float(sys.argv[sys.argv.index(n) + 1]) if n in sys.argv else p
if len(sys.argv) < 3: sys.exit(__doc__)
E_, OUT = sys.argv[1], sys.argv[2]; FPS, DUR = 30, 5.0; AV, SOBE, LADO = arg('--anda', .46), .05, .05
C = json.load(open(f'{E_}/cam.json')); D = np.load(f'{E_}/prof.npz'); I = cv2.imread(f'{E_}/hd.png').astype(np.float32); H, W = I.shape[:2]
SAIDA = (1080, 1920); K = W / 1080                               # K: medidas em pixel nasceram em 1080 de largura
f = C['lens'] / C['sensor'] * H; z = D['z'].copy(); agua = D['agua']; ceu = D['ceu']; LAGO = bool(agua.any())
z[ceu] = 1e4; z = cv2.erode(z, np.ones((3, 3)))                  # borda misturada acompanha quem está na frente
ag2 = cv2.erode(agua.astype(np.uint8), np.ones((3, 3))) > 0; tipo = np.where(z > 9e3, 2, np.where(ag2, 1, 0)).astype(np.uint8)
a, b = math.radians(C['rx']), math.radians(C['rz'])
R = np.array([[math.cos(b), -math.sin(b), 0], [math.sin(b), math.cos(b), 0], [0, 0, 1]]) @ np.array([[1, 0, 0], [0, math.cos(a), -math.sin(a)], [0, math.sin(a), math.cos(a)]])
yy, xx = np.mgrid[0:H, 0:W].astype(np.float32); xx += .5; yy += .5; CAM = np.array([C['x'], C['y'], C['z']], np.float32)
Pw = np.stack([(xx - W / 2) / f * z, -(yy - H / 2) / f * z, -z], -1).astype(np.float32) @ R.T.astype(np.float32) + CAM
def ruido(seed, s, w=512):
    r = np.random.default_rng(seed).random((w // s, w // s)).astype(np.float32); r = np.tile(r, (3, 3)); r = cv2.resize(r, (3 * w, 3 * w), interpolation=cv2.INTER_CUBIC)[w:2 * w, w:2 * w]; return (r - r.mean()) / r.std()
if LAGO:                                                         # água sem as ondas congeladas, estendida para fora da máscara
    def cheia(img, m, s):
        k = lambda q: cv2.GaussianBlur(q, (0, 0), sigmaX=s[0] * K, sigmaY=s[1] * K); w = k(m); return k(img * m[..., None]) / np.maximum(w, 1e-4)[..., None], w
    m = ag2.astype(np.float32); g1, w1 = cheia(I, m, (5, 7)); g2, w2 = cheia(I, m, (45, 45)); g3, _ = cheia(I, m, (250, 250)); g0, w0 = cheia(I, m, (2, 2))
    lisa = np.where((w1 > .05)[..., None], g1, np.where((w2 > .02)[..., None], g2, g3)).astype(np.float32); orig = np.where(ag2[..., None], I, np.where((w0 > .02)[..., None], g0, lisa)).astype(np.float32)
    rng = np.random.default_rng(3); n = 30; lam = np.exp(np.linspace(math.log(.10), math.log(2.6), n)); k = 2 * math.pi / lam; ang = rng.normal(math.radians(-74), .95, n)
    OND = np.stack([k * np.cos(ang), k * np.sin(ang), np.sqrt(3.71 * k), rng.uniform(0, 6.28, n), .021 * lam**.10 * rng.uniform(.6, 1.2, n), lam], -1).astype(np.float32)   # 3,71 = gravidade de Marte
    N1, N2 = ruido(1, 64), ruido(2, 32)
ceup = cv2.imread(f'{E_}/ceu.png').astype(np.float32); SH, SW = ceup.shape[:2]; NUVEM = ceup.max() > 4
@njit(fastmath=True)
def raster(X, Y, Zc, Z0, H, W, salto):
    zb = np.full((H, W), 1e9, np.float32); U = np.full((H, W), -1., np.float32); V = U.copy()
    for j in range(H - 1):
        for i in range(W - 1):
            za, zb_, zc, zd = Z0[j, i], Z0[j, i + 1], Z0[j + 1, i], Z0[j + 1, i + 1]; mn = min(za, zb_, zc, zd); mxx = max(za, zb_, zc, zd)
            if mn <= .05 or mxx - mn > salto * mn:
                if not (mn > 60 and mxx < 9e3): continue
            for t in range(2):
                if t == 0: j0, i0, j1, i1, j2, i2 = j, i, j, i + 1, j + 1, i
                else: j0, i0, j1, i1, j2, i2 = j + 1, i + 1, j + 1, i, j, i + 1
                x0, y0, x1, y1, x2, y2 = X[j0, i0], Y[j0, i0], X[j1, i1], Y[j1, i1], X[j2, i2], Y[j2, i2]; ar = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0)
                if ar <= 1e-7: continue
                if max(y0, y1, y2) - min(y0, y1, y2) > 5 or max(x0, x1, x2) - min(x0, x1, x2) > 5: continue   # esticado demais: vira buraco e é preenchido com o fundo
                a0 = max(0, int(math.ceil(min(x0, x1, x2) - .5))); a1 = min(W - 1, int(math.floor(max(x0, x1, x2) - .5))); b0 = max(0, int(math.ceil(min(y0, y1, y2) - .5))); b1 = min(H - 1, int(math.floor(max(y0, y1, y2) - .5)))
                for q in range(b0, b1 + 1):
                    for p in range(a0, a1 + 1):
                        px = p + .5; py = q + .5; w1 = ((px - x0) * (y2 - y0) - (x2 - x0) * (py - y0)) / ar; w2 = ((x1 - x0) * (py - y0) - (px - x0) * (y1 - y0)) / ar; w0 = 1 - w1 - w2
                        if w0 < -1e-4 or w1 < -1e-4 or w2 < -1e-4: continue
                        zz = w0 * Zc[j0, i0] + w1 * Zc[j1, i1] + w2 * Zc[j2, i2]
                        if zz < zb[q, p]: zb[q, p] = zz; U[q, p] = w0 * i0 + w1 * i1 + w2 * i2; V[q, p] = w0 * j0 + w1 * j1 + w2 * j2
    return zb, U, V
@njit(parallel=True, fastmath=True)
def tapa(zb, U, V, H, W):                                        # buraco: continua o lado mais distante, espelhado
    u = U.copy(); v = V.copy(); h = np.zeros((H, W), np.uint8)
    for y in prange(H):
        x = 0
        while x < W:
            if U[y, x] >= 0: x += 1; continue
            e = x
            while e < W and U[y, e] < 0: e += 1
            l, r = x - 1, e; dire = l < 0 or (r < W and zb[y, r] > zb[y, l])
            for c in range(x, e):
                h[y, c] = 1
                if dire and r < W: s = min(W - 1, r + (r - c))
                elif l >= 0: s = max(0, l - (c - l))
                else: continue
                if U[y, s] < 0: s = r if (dire and r < W) else l
                u[y, c] = U[y, s]; v[y, c] = V[y, s]
            x = e
    return u, v, h
@njit(parallel=True, fastmath=True)
def fundo(zb, U, H, W):                                          # distância do fundo em cada buraco: a maior entre os vizinhos de cima, baixo, esquerda e direita
    a = np.zeros((H, W), np.float32)
    for y in prange(H):
        for q in (1, -1):
            m = 0.
            for x_ in range(W):
                x = x_ if q == 1 else W - 1 - x_
                if U[y, x] >= 0: m = zb[y, x]
                else: a[y, x] = max(a[y, x], m)
    for x in prange(W):
        for q in (1, -1):
            m = 0.
            for y_ in range(H):
                y = y_ if q == 1 else H - 1 - y_
                if U[y, x] >= 0: m = zb[y, x]
                else: a[y, x] = max(a[y, x], m)
    return a
@njit(fastmath=True)
def cresce(o, zb, h, H, W, alvo):                                      # o buraco cresce a partir do vizinho mais distante, sem riscos
    z = zb.copy(); ys, xs = np.nonzero(h); n = len(ys); vivo = np.ones(n, np.uint8)
    for y, x in zip(ys, xs): z[y, x] = -1
    for it in range(60):
        falta = 0; nz = np.zeros(n, np.float32); nc = np.zeros((n, 3), np.float32)
        for q in range(n):
            if not vivo[q]: continue
            y, x = ys[q], xs[q]; m = 0.; c = 0
            for a in range(-1, 2):
                for b in range(-1, 2):
                    j, i = y + a, x + b
                    if 0 <= j < H and 0 <= i < W and z[j, i] > 0: c += 1; m = max(m, z[j, i])
            if c < 2 or m < .85 * min(alvo[y, x], 9e3): falta += 1; continue   # a cor da frente não entra no buraco
            w = 0.
            for a in range(-2, 3):
                for b in range(-2, 3):
                    j, i = y + a, x + b
                    if 0 <= j < H and 0 <= i < W and z[j, i] > m * .95:
                        g = 1. / (1 + a * a + b * b); w += g
                        for ch in range(3): nc[q, ch] += g * o[j, i, ch]
            nc[q] /= w; nz[q] = m
        for q in range(n):
            if vivo[q] and nz[q] > 0: vivo[q] = 0; y, x = ys[q], xs[q]; z[y, x] = nz[q]; o[y, x] = nc[q]
        if falta == 0: break
    return o
@njit(parallel=True, fastmath=True)
def onda(u, v, ta, Px, Py, OND, N1, N2, t, camz, f):
    H, W = u.shape; sx = np.zeros((H, W), np.float32); sy = np.zeros((H, W), np.float32); ds = np.zeros((H, W), np.float32)
    for y in prange(H):
        for x in range(W):
            if ta[y, x] != 1: continue
            i0 = min(int(u[y, x]), W - 2); j0 = min(int(v[y, x]), H - 2); fy = v[y, x] - j0; fx = u[y, x] - i0
            X = (Px[j0, i0] * (1 - fx) + Px[j0, i0 + 1] * fx) * (1 - fy) + (Px[j0 + 1, i0] * (1 - fx) + Px[j0 + 1, i0 + 1] * fx) * fy; Y = (Py[j0, i0] * (1 - fx) + Py[j0, i0 + 1] * fx) * (1 - fy) + (Py[j0 + 1, i0] * (1 - fx) + Py[j0 + 1, i0 + 1] * fx) * fy
            d = max(1., Y + .55); a = 0.; b = 0.
            g = N1[int(Y * 9 + t * 7) & 511, int(X * 14 + t * 16) & 511] * .5 + N2[int(Y * 17 - t * 9) & 511, int(X * 23 + t * 13) & 511] * .3; g = min(1.7, max(.25, .85 + .45 * g))
            for q in range(OND.shape[0]):
                kx, ky, w, p, am, lm = OND[q]; pv = lm * f / d * camz / d / max(.15, abs(ky) * lm / 6.283); s = min(1., max(0., (pv - 1.6) / 3.))
                if s <= 0: continue
                c = am * s * math.cos(kx * X + ky * Y - w * t + p); a += c * kx / (6.283 / lm); b += c * ky / (6.283 / lm)
            sx[y, x] = a * g; sy[y, x] = b * g; ds[y, x] = d
    return sx, sy, ds
FX, FY = [cv2.resize(ruido(s, 64), (SW, SH), interpolation=cv2.INTER_CUBIC) for s in (5, 6)]
sm = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(np.clip((x - a) / (b - a), 0, 1))
Y2, X2 = np.mgrid[0:SAIDA[1], 0:SAIDA[0]].astype(np.float32); vg = (1 - .30 * (((X2 + .5 - SAIDA[0] / 2) / (SAIDA[0] / 2))**2 * .45 + ((Y2 + .5 - SAIDA[1] / 2) / (SAIDA[1] / 2))**2 * .55)**1.5)[..., None].astype(np.float32)
lut = np.interp(np.arange(0, 256, .25), [0, 56, 128, 204, 255], [0, 43, 133, 223, 255]).astype(np.float32)
GR = cv2.GaussianBlur(np.random.default_rng(9).normal(0, 1, (H, W, 1)).astype(np.float32), (0, 0), 1.3)[..., None] * 22
perto = lambda zb, h: cv2.erode(np.where(h > 0, 1e9, zb).astype(np.float32), np.ones((41, 41)))
def quadro(n_):
    t = n_ / FPS; e = t / DUR; mv = np.array([LADO * e, AV * e, SOBE * e], np.float32); Q = (Pw - CAM - mv) @ R.astype(np.float32); zc = -Q[..., 2]; X = W / 2 + f * Q[..., 0] / zc; Y = H / 2 - f * Q[..., 1] / zc
    zb, U, V = raster(X, Y, zc, z, H, W, .055 / K); u, v, h = tapa(zb, U, V, H, W); ta = cv2.remap(tipo, u, v, cv2.INTER_NEAREST); o = np.clip(cv2.remap(I, u, v, cv2.INTER_LANCZOS4, borderMode=cv2.BORDER_REPLICATE), 0, 255)
    if LAGO:
        sx, sy, d = onda(u, v, ta, Pw[..., 0], Pw[..., 1], OND, N1, N2, t, C['z'], f); wa = (ta == 1).astype(np.float32); far = sm(5.5, 10., d)[..., None]; A = f * .16 * np.clip(d / 12, .35, 1.)
        r1 = cv2.remap(lisa, (u + sx * A * .6).astype(np.float32), (v + sy * A * 1.7).astype(np.float32), 1, borderMode=cv2.BORDER_REPLICATE); r2 = cv2.remap(orig, (u + sx * 34 * K).astype(np.float32), (v + sy * 34 * K).astype(np.float32), 1, borderMode=cv2.BORDER_REPLICATE)
        wt = (r2 * (1 - far) + r1 * far) * np.clip(1 - sy * (1.5 + .8 * far[..., 0]) + sx * .5, .6, 1.7)[..., None].astype(np.float32); wa = (cv2.GaussianBlur(wa, (0, 0), .7) * (ta != 2))[..., None]; o = o * (1 - wa) + wt * wa
    k_ = (ta == 2).astype(np.float32)[..., None]
    if NUVEM:                                                    # céu: deriva lenta + nuvem que se deforma
        su = xx - .5 + (SW - W) / 2 - 9 * K * t; sv = yy - .5 + (SH - H) / 2 - 1.2 * K * t; q = 1 + .0035 * t; su = (su - SW / 2) / q + SW / 2; sv = (sv - SH * .62) / q + SH * .62
        su = su + 1.3 * K * t * cv2.remap(FX, su, sv, 1); sv = sv + 1.3 * K * t * cv2.remap(FY, su, sv, 1); o = o * (1 - k_) + cv2.remap(ceup, su.astype(np.float32), sv.astype(np.float32), cv2.INTER_CUBIC, borderMode=cv2.BORDER_REFLECT) * k_
    else: o = o * (1 - k_)
    pt = ((h > 0) & (ta != 2) & (perto(zb, h) < 11 * AV / .46)).astype(np.uint8); o = cresce(o.astype(np.float32).copy(), zb, pt, H, W, fundo(zb, U, H, W)); o += GR * pt[..., None]
    hb = cv2.GaussianBlur(h.astype(np.float32), (0, 0), 1.)[..., None]; o = o * (1 - hb) + cv2.GaussianBlur(o, (0, 0), 1.1) * hb
    if (W, H) != SAIDA: o = cv2.resize(o, SAIDA, interpolation=cv2.INTER_LANCZOS4); o = np.clip(o + (o - cv2.GaussianBlur(o, (0, 0), 1.2)) * .45, 0, 255)          # aumento + nitidez leve
    o = lut[np.clip(o * 4, 0, 1023).astype(np.int32)]; l = (o @ np.array([.114, .587, .299], np.float32))[..., None]; o = (l + (o - l) * 1.12) * vg; o += np.random.default_rng(n_).normal(0, 1.6, (SAIDA[1], SAIDA[0], 1)).astype(np.float32)
    return np.clip(o, 0, 255).astype(np.uint8), float(h[ta != 2].mean() * 100)
if '--ver' in sys.argv:
    for n_ in map(int, sys.argv[sys.argv.index('--ver') + 1:]): t = time.time(); q, bu = quadro(n_); cv2.imwrite(f'{E_}/ver_{n_:03d}.png', q); print(f'quadro {n_}: {bu:.2f}% de área nova, {time.time() - t:.1f} s')
else:
    t = time.time(); p = subprocess.Popen(['ffmpeg', '-v', 'error', '-y', '-f', 'rawvideo', '-pix_fmt', 'bgr24', '-s', '%dx%d' % SAIDA, '-r', str(FPS), '-i', '-', '-vf', 'scale=out_color_matrix=bt709:out_range=tv', '-c:v', 'libx264', '-preset', 'slow', '-crf', '16',
                                           '-pix_fmt', 'yuv420p', '-colorspace', 'bt709', '-color_primaries', 'bt709', '-color_trc', 'bt709', '-movflags', '+faststart', OUT], stdin=subprocess.PIPE)
    for n_ in range(int(DUR * FPS)): p.stdin.write(quadro(n_)[0].tobytes())
    p.stdin.close(); assert p.wait() == 0; print(f'CLIPE {OUT}: {int(DUR * FPS)} quadros em {time.time() - t:.0f} s')
