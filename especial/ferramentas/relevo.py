#!/usr/bin/env python3
"""Converte um relevo medido (matriz de alturas em metros, norte em cima) para especial/relevo/<nome>.rl.gz, lido por relevo.h.
Uso em código: from relevo import grava, reduz. Fontes usadas: planetarymaps.usgs.gov (HRSC/MOLA 200 m, LOLA 118 m) e hirise-pds.lpl.arizona.edu (HiRISE 1 m)."""
import numpy as np, gzip, struct, os
PASTA = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'relevo')

def reduz(a, w, h):
    """muda o tamanho com média (diminuir) ou interpolação (aumentar)"""
    from PIL import Image
    return np.array(Image.fromarray(a.astype(np.float32)).resize((w, h), Image.BOX if w < a.shape[1] else Image.BICUBIC))

def ceu_visivel(a, res, n=16):
    """fração do céu que cada ponto enxerga (255 = aberto): é a sombra suave de dentro do cânion"""
    a = a.astype(np.float32); s = np.zeros_like(a); H, W = a.shape
    for k in range(n):
        g = 2 * np.pi * (k + .5) / n; m = np.zeros_like(a)
        for d in (1, 2, 3, 4, 6, 8, 11, 16, 23, 32, 45, 64, 90, 128):
            dx, dy = int(round(np.cos(g) * d)), int(round(np.sin(g) * d)); r = res * np.hypot(dx, dy)
            y = np.clip(np.arange(H) + dy, 0, H - 1); x = np.clip(np.arange(W) + dx, 0, W - 1)
            np.maximum(m, (a[y][:, x] - a) / r, out=m)
        s += 1 / (1 + m * m)  # cosseno ao quadrado do horizonte
    return np.clip(s / n * 255, 0, 255).astype(np.uint8)

def grava(nome, a, res, lon, lat, raio, passo=1.0, peso=None, dx=0, dz=0):
    """res = metros por ponto (já quadrado); passo = metros por unidade de altura; peso = 0..255 (só recorte fino); dx, dz = centro do recorte em relação ao mapa grande, leste e norte"""
    b = np.clip(np.round((a - a.min()) / passo), 0, 65535).astype(np.uint16); H, W = b.shape
    d = b.copy(); d[:, 1:] = b[:, 1:] - b[:, :-1]
    c = ceu_visivel(a, res); p = np.full((H, W), 255, np.uint8) if peso is None else peso.astype(np.uint8)
    hd = b'RLV1' + struct.pack('<2i8f', W, H, res, lon, lat, raio, float(a.min()), passo, dx, dz)
    lo, hi = (d & 255).astype(np.uint8), (d >> 8).astype(np.uint8)
    with open(os.path.join(PASTA, nome + '.rl.gz'), 'wb') as f: f.write(gzip.compress(hd + lo.tobytes() + hi.tobytes() + c.tobytes() + p.tobytes(), 9, mtime=0))
    print(nome, W, H, 'res', round(res, 2), 'altura', round(float(a.min())), round(float(a.max())), os.path.getsize(os.path.join(PASTA, nome + '.rl.gz')) // 1024, 'KB', flush=True)
