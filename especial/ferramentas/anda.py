#!/usr/bin/env python3
"""anda.py: faz andar um bicho ou traje PARADO, sem precisar de modelo animado. Cria poses.bin com um passo completo; o pé que apoia fica firme no chão.
uso: python3 anda.py modelo receita      (receitas prontas em PASSO, aqui embaixo; para um bicho novo, copie a mais parecida e troque as juntas)
Cada perna: lado (+1 x positivo, -1 negativo, 0 = os dois, em espelho), fase do passo, juntas (altura y, posição z) de quadril, joelho, tornozelo, base dos dedos e ponta, raio da coxa e opções.
  S = quanto o pé anda no chão por apoio (m) · D = parte do ciclo com o pé no chão · sobe = altura do pé no ar · segue 1 = a canela gira junto com a perna (casco), 0 = pé chapado · solta/dobra = giro do pé ao sair do chão e no ar (rad)
O modelo precisa estar em metros, com a frente em +z (vira.py, malha.py --giro). Grava também os metros por ciclo, que a vv_anda (vivo.h) usa para o pé nunca escorregar."""
import sys, os, gzip, struct, numpy as np
def quatro(fr, tr, rf, rt, **k): return dict(pernas=[(1, .0, tr, rt), (1, .25, fr, rf), (-1, .5, tr, rt), (-1, .75, fr, rf)], **k)
PASSO = {
 'rex': dict(pernas=[(1, 0., [(3.15, -.05), (2.0, .60), (.85, -.70), (.20, -.25), (.08, .55)], .95), (-1, .5, [(3.15, -.05), (2.2, 1.45), (.85, .68), (.20, 1.10), (.08, 2.0)], .95)], S=1.75, D=.62, sobe=.42, segue=.25, solta=.75, dobra=1.05, z0=.45, baixa=.10, bob=.07, ginga=.06, cauda=.16, cabeca=.05, barriga=1.9, topo=3.7, dentro=(.30, .62)),
 'lobo': quatro([(.56, .30), (.40, .18), (.115, .205), (.025, .275), (.02, .345)], [(.60, -.34), (.41, -.235), (.20, -.415), (.03, -.345), (.02, -.285)], .10, .12, S=.42, D=.62, sobe=.075, segue=.55, solta=.7, dobra=1.25, baixa=.02, bob=.008, ginga=.004, cauda=.05, cabeca=.012, barriga=.37, topo=.62, dentro=(.015, .05)),
 'cavalo': quatro([(1.28, .60), (.95, .40), (.52, .45), (.06, .50), (.03, .62)], [(1.28, -.72), (.98, -.62), (.58, -1.08), (.06, -1.02), (.03, -.93)], .24, .30, S=.95, D=.62, sobe=.13, segue=.95, solta=.28, dobra=.62, baixa=.03, bob=.018, ginga=.01, cauda=.07, cabeca=.04, barriga=.88, topo=1.38, dentro=(.03, .10)),
 'cervo': quatro([(.84, .36), (.63, .19), (.33, .215), (.04, .225), (.01, .285)], [(.84, -.40), (.63, -.33), (.39, -.535), (.04, -.465), (.01, -.385)], .13, .17, S=.60, D=.60, sobe=.10, segue=.95, solta=.28, dobra=.66, baixa=.02, bob=.012, ginga=.006, cauda=.02, cabeca=.02, barriga=.64, topo=.92, dentro=(.015, .05)),
 'mamute': dict(pernas=[(1, 0., [(1.75, -1.92), (1.05, -1.72), (.42, -1.98), (.08, -1.92), (.05, -1.72)], .50), (1, .25, [(1.85, -.02), (1.10, -.22), (.45, -.14), (.08, -.12), (.05, .06)], .46), (-1, .5, [(1.75, -1.72), (1.05, -1.48), (.42, -1.70), (.08, -1.64), (.05, -1.44)], .50), (-1, .75, [(1.85, .12), (1.10, -.02), (.45, .06), (.08, .08), (.05, .26)], .46)], S=.95, D=.66, sobe=.14, segue=.75, solta=.25, dobra=.70, baixa=.035, bob=.022, ginga=.03, cauda=.06, cabeca=.05, barriga=.95, topo=1.9, dentro=(.04, .16), rabo=(-2.34, -2.20)),
 'traje': dict(pernas=[(1, 0., [(.97, .10), (.57, .27), (.15, .215), (.05, .36), (.045, .47)], .19), (-1, .5, [(.97, .10), (.57, .27), (.15, .215), (.05, .36), (.045, .47)], .19)], bracos=[(1, .5, (1.52, .06), .24), (-1, 0., (1.52, .06), .24)], gbraco=.20, S=.50, D=.58, sobe=.10, segue=0., solta=.55, dobra=.55, z0=.30, baixa=.035, bob=.030, ginga=.022, cauda=0., cabeca=0., barriga=.84, topo=1.02, dentro=(.0, .035)),
}
PASSO['flutua'] = dict(PASSO['traje'], solto=.16, gbraco=.13, baixa=0., bob=0., ginga=.012, poses=12)
n, receita = sys.argv[1:3]; C = PASSO[receita]; K = int(C.get('poses', 16)); pasta = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'modelos', n)
b = gzip.open(os.path.join(pasta, 'modelo.malha.gz')).read(); nv, nt, nm, _ = struct.unpack('<4i', b[4:20]); q = np.frombuffer(b, np.float32, 10, 20); o = 60 + nm * 24; V = np.frombuffer(b, np.uint16, nv * 8, o).reshape(-1, 8); T = np.frombuffer(b, '<i4', nt * 3, o + nv * 16).reshape(-1, 3)
P = (q[:3] + V[:, :3] / 65535. * (q[3:6] - q[:3])).astype(np.float64); N = (V[:, 5:8] - 127.) / 127
ss = lambda a, b_, x: (lambda t: t * t * (3 - 2 * t))(np.clip((np.asarray(x, float) - a) / (b_ - a), 0, 1))
R = lambda t, v: np.stack([v[..., 0] * np.cos(t) - v[..., 1] * np.sin(t), v[..., 1] * np.cos(t) + v[..., 0] * np.sin(t)], -1); ang = lambda v: np.arctan2(v[1], v[0])
Y = P[:, 1:3]; D, S = C['D'], C['S']; pesos = []                                                                                         # peso de cada ponto em cada osso
def cadeia(J):                                                                                                                              # distância até a perna e posição ao longo dela
    L = np.linalg.norm(np.diff(J, axis=0), axis=1); ac = np.r_[0, np.cumsum(L)]; dm = np.full(len(Y), 1e9); s = np.zeros(len(Y))
    for i in range(len(L)):
        d = (J[i + 1] - J[i]) / L[i]; t = np.clip((Y - J[i]) @ d, 0, L[i]); k = np.linalg.norm(Y - J[i] - t[:, None] * d, axis=1); m = k < dm; dm[m] = k[m]; s[m] = ac[i] + t[m]
    return dm, s, L, ac
LEG = []
for lado, fase, J, r in C['pernas']:
    J = np.array(J, float); dm, s, L, ac = cadeia(J); x = P[:, 0] * lado; ya, yb = C['barriga'], C['topo']; alto = ss(yb, ya, Y[:, 0]); coxa = ss(1.35 * r, .85 * r, dm) * alto * ss(*C['dentro'], x); baixo = ss(1.9 * r, 1.4 * r, dm) * (x > 0) * (ss(*C['rabo'], Y[:, 1]) if 'rabo' in C else 1); m = np.where(Y[:, 0] < ya, np.maximum(coxa, baixo * ss(ya, ya * .88, Y[:, 0])), coxa)
    g = [1 - ss(ac[i] - .30 * min(L[i - 1], L[i]), ac[i] + .30 * min(L[i - 1], L[i]), s) for i in range(1, 4)]; w = [g[0], (1 - g[0]) * g[1], (1 - g[1]) * g[2], 1 - g[2]]; w = np.stack(w, 1); w /= w.sum(1, keepdims=True) + 1e-9; LEG.append((lado, fase, J, L)); pesos.append(w * m[:, None])
ARM = []
for lado, fase, H, r in C.get('bracos', []): x = P[:, 0] * lado; pesos.append((ss(r, r + .08, x) * ss(.80, .95, Y[:, 0]))[:, None]); ARM.append((fase, np.array(H)))
Wt = np.concatenate(pesos, 1); tot = Wt.sum(1, keepdims=True); Wt = np.where(tot > 1, Wt / np.maximum(tot, 1e-9), Wt)
_, w_ = np.unique(np.round(P * 2e4).astype(np.int64), axis=0, return_inverse=True); w_ = w_.ravel(); nu = w_.max() + 1; U = np.zeros((nu, Wt.shape[1])); U[w_] = Wt; F = w_[T]; A = np.concatenate([F[:, [0, 1]], F[:, [1, 2]], F[:, [2, 0]]]); A = np.concatenate([A, A[:, ::-1]]); gr = np.maximum(np.bincount(A[:, 0], minlength=nu), 1)[:, None]
for _ in range(C.get('alisa', 6)):                                                                                                         # junta sem vinco: cada ponto puxa o peso dos vizinhos
    U = .5 * U + .5 * np.stack([np.bincount(A[:, 0], U[A[:, 1], k], nu) for k in range(U.shape[1])], 1) / gr
Wt = U[w_]; corpo = 1 - Wt.sum(1); zc, mz = (P[:, 2].max() + P[:, 2].min()) / 2, np.ptp(P[:, 2]) / 2; sz = (P[:, 2] - zc) / mz; cau, cab = ss(-.15, -1, sz) ** 2, ss(.35, 1, sz)
def pose(f):
    bob = -C['baixa'] + C['bob'] * np.cos(4 * np.pi * (f - D / 2)); Q = np.zeros_like(P); M = np.zeros_like(N); cb = P.copy(); cb[:, 1] += bob + C['cabeca'] * cab * np.cos(4 * np.pi * f + 1); cb[:, 0] += C['ginga'] * np.sin(2 * np.pi * (f + .25 - D / 2)) * ss(.3, .7, P[:, 1] / P[:, 1].max()) + C['cauda'] * cau * np.sin(2 * np.pi * f + 2 * sz); Q += cb * corpo[:, None]; M += N * corpo[:, None]
    for i, (lado, fase, J, L) in enumerate(LEG):
        if 'solto' in C:                                                                                                                   # no espaço: quadril e joelho balançam devagar, sem chão
            a = 2 * np.pi * (f + fase); gi = [C['solto'] * np.sin(a), C['solto'] * (np.sin(a) - .9 - .7 * np.sin(a + .8)), C['solto'] * (np.sin(a) - .5), C['solto'] * (np.sin(a) - .5)]; pa = [J[0]]
            for k in range(3): pa.append(pa[k] + R(gi[k], J[k + 1] - J[k]))
            for k in range(4): w = Wt[:, i * 4 + k][:, None]; p = P.copy(); p[:, 1:3] = pa[k] + R(gi[k], Y - J[k]); m = N.copy(); m[:, 1:3] = R(gi[k], N[:, 1:3]); Q += p * w; M += m * w
            continue
        u = (f + fase) % 1; H = J[0] + [bob, 0]; c = C.get('z0', J[3][1]); c = c if 'z0' in C else J[3][1]
        if u < D: z, y, sol, g = c + S * (.5 - u / D), 0., C['solta'] * ss(.50 * D, D, u), 0.
        else:
            k = (u - D) / (1 - D); vel = -S / D * (1 - D); h00, h10, h01, h11 = 2 * k ** 3 - 3 * k * k + 1, k ** 3 - 2 * k * k + k, -2 * k ** 3 + 3 * k * k, k ** 3 - k * k; z = c + h00 * -S / 2 + h10 * vel + h01 * S / 2 + h11 * vel; y = C['sobe'] * np.sin(np.pi * k ** .85) ** 1.3
            sol = C['solta'] * (1 - ss(0, .45, k)) + C['dobra'] * np.sin(np.pi * np.clip(k / .85, 0, 1)) ** 1.5; g = .75 * C['dobra'] * np.sin(np.pi * np.clip(k / .8, 0, 1)) ** 2
        B = np.array([J[3][0] + y, z]); l = lambda a, h: np.arctan2(a[1] - h[1], h[0] - a[0]); be = -C['segue'] * (l(B, H) - l(J[3], J[0])) + sol; An = B + R(be, J[2] - J[3]); v = An - H; d = np.linalg.norm(v); dm = .997 * (L[0] + L[1])
        if d > dm: An = H + v * dm / d; v = An - H; d = dm; be = ang(An - B) - ang(J[2] - J[3]) if u < D else be
        la = np.sign(np.cross(np.r_[J[2] - J[0], 0], np.r_[J[1] - J[0], 0])[2]); a1 = np.arccos(np.clip((L[0] ** 2 + d * d - L[1] ** 2) / (2 * L[0] * d), -1, 1)); t1 = ang(v) + la * a1; Kn = H + L[0] * np.array([np.cos(t1), np.sin(t1)]); gi = [t1 - ang(J[1] - J[0]), ang(An - Kn) - ang(J[2] - J[1]), be, g]; de = [J[0], J[1], J[2], J[3]]; pa = [H, Kn, An, An + R(be, J[3] - J[2])]
        for k in range(4): w = Wt[:, i * 4 + k][:, None]; p = P.copy(); p[:, 1:3] = pa[k] + R(gi[k], Y - de[k]); m = N.copy(); m[:, 1:3] = R(gi[k], N[:, 1:3]); Q += p * w; M += m * w
    for j, (fase, H) in enumerate(ARM): w = Wt[:, len(LEG) * 4 + j][:, None]; t = C['gbraco'] * np.sin(2 * np.pi * (f + fase)); p = P.copy(); p[:, 1:3] = H + [bob, 0] + R(t, Y - H); p[:, 0] += C['ginga'] * np.sin(2 * np.pi * (f + .25 - D / 2)); m = N.copy(); m[:, 1:3] = R(t, N[:, 1:3]); Q += p * w; M += m * w
    return Q, M / (np.linalg.norm(M, axis=1, keepdims=True) + 1e-9)
X = [pose(i / K) for i in range(K)]; lo, hi = np.min([p.min(0) for p, _ in X], 0), np.max([p.max(0) for p, _ in X], 0)
with gzip.GzipFile(os.path.join(pasta, 'poses.bin.gz'), 'wb', 9, mtime=0) as f:
    f.write(struct.pack('<4s2i', b'MLP1', K, nv)); f.write(np.array([*lo, *hi], np.float32).tobytes())
    for p, m in X: f.write(np.round((p - lo) / (hi - lo) * 65535).astype('<u2').tobytes()); f.write(np.round(m * 127).astype('i1').tobytes())
    f.write(struct.pack('<f', 0. if 'solto' in C else S / D))
print(n, K, 'poses,', round(S / D, 2), 'm por ciclo, chão em', round(float(lo[1]), 3), ',', round(os.path.getsize(os.path.join(pasta, 'poses.bin.gz')) / 1e6, 1), 'MB')
