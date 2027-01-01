#!/usr/bin/env python3
"""vira.py: endireita um modelo já convertido, sem refazer. A frente tem de ficar em +z e o alto em +y.
uso: python3 vira.py nome frente alto      frente e alto = para onde eles apontam hoje: +x -x +y -y +z -z (ex.: vira.py aviao -x +y)"""
import sys, os, gzip, struct, numpy as np
n, fr, al = sys.argv[1:4]; e = lambda s: np.eye(3)['xyz'.index(s[1])] * (1 if s[0] == '+' else -1)
z, y = e(fr), e(al); x = np.cross(y, z); R = np.stack([x, y, z]); assert abs(np.linalg.det(R) - 1) < 1e-6
p = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'modelos', n, 'modelo.malha.gz'); assert not os.path.exists(p.replace('modelo.malha', 'poses.bin')), 'modelo com poses: use malha.py --giro'
b = gzip.open(p).read(); nv = struct.unpack('<i', b[4:8])[0]; nm = struct.unpack('<i', b[12:16])[0]; q = np.frombuffer(b, np.float32, 10, 20).copy(); o = 60 + nm * 24; V = np.frombuffer(b, np.uint16, nv * 8, o).reshape(-1, 8).copy()
P = (q[:3] + V[:, :3] / 65535. * (q[3:6] - q[:3])) @ R.T; N = (V[:, 5:8] - 127.) @ R.T; lo, hi = P.min(0), P.max(0); d = np.array([(lo[0] + hi[0]) / 2, lo[1], (lo[2] + hi[2]) / 2]); P -= d; lo -= d; hi -= d
V[:, :3] = np.round((P - lo) / np.maximum(hi - lo, 1e-9) * 65535); V[:, 5:8] = np.round(N + 127); q[:3], q[3:6] = lo, hi
with gzip.GzipFile(p, 'wb', 9, mtime=0) as f: f.write(b[:20] + q.tobytes() + b[60:o] + V.tobytes() + b[o + nv * 16:])
print(n, 'agora', (hi - lo).round(2), 'm (largura, altura, comprimento)')
