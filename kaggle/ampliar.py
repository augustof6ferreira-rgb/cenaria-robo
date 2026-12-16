# Cenaria — Estoque HD: amplia os clipes do estoque (Wan 2.2 em 480p/720p) para 1080x1920 na GPU grátis do Kaggle.
# Roda como kernel (script, GPU T4 + internet). A lista de clipes chega embutida no código (CLIPES_HD), com links
# assinados de 6 h do cenariavideos.com. Ampliação por IA (Real-ESRGAN): x2 para 720p, x4 para 480p; depois
# reduz/corta para exatamente 1080x1920 e grava em /kaggle/working/<nome>-1080.mp4.
# Quem dispara, baixa e devolve ao Drive é o GitHub Actions (.github/workflows/estoque-hd.yml).
import json
import os
import re
import subprocess
import sys
import time
import urllib.request

INICIO = time.time()
LIMITE_S = 2 * 3600 + 40 * 60  # para antes das 3 h da sessão, deixando o que já ficou pronto
SAIDA = '/kaggle/working'
TMP = '/kaggle/tmp'
os.makedirs(TMP, exist_ok=True)
relatorio = {'gpu': None, 'clipes': [], 'erros': []}


def salvar():
    relatorio['tempo_total_s'] = round(time.time() - INICIO, 1)
    with open(os.path.join(SAIDA, 'relatorio.json'), 'w') as f:
        json.dump(relatorio, f, ensure_ascii=False, indent=2)


subprocess.run([sys.executable, '-m', 'pip', 'install', '-q', 'spandrel', 'imageio-ffmpeg'], check=True)
import imageio_ffmpeg  # noqa: E402
import numpy as np  # noqa: E402
import torch  # noqa: E402
import torch.nn.functional as F  # noqa: E402
from spandrel import ModelLoader  # noqa: E402

FFMPEG = imageio_ffmpeg.get_ffmpeg_exe()
DEV = 'cuda'
relatorio['gpu'] = torch.cuda.get_device_name(0) if torch.cuda.is_available() else 'SEM GPU'
print('GPU:', relatorio['gpu'], flush=True)
if not torch.cuda.is_available():
    relatorio['erros'].append('sem GPU'); salvar(); sys.exit(1)

PESOS = {
    2: 'https://github.com/xinntao/Real-ESRGAN/releases/download/v0.2.1/RealESRGAN_x2plus.pth',
    4: 'https://github.com/xinntao/Real-ESRGAN/releases/download/v0.1.0/RealESRGAN_x4plus.pth',
}
_modelos = {}


def modelo(escala):
    if escala not in _modelos:
        caminho = os.path.join(TMP, f'esrgan_x{escala}.pth')
        if not os.path.exists(caminho):
            urllib.request.urlretrieve(PESOS[escala], caminho)
        m = ModelLoader().load_from_file(caminho).model.eval().half().to(DEV)
        _modelos[escala] = m
    return _modelos[escala]


def info(arquivo):
    p = subprocess.run([FFMPEG, '-hide_banner', '-i', arquivo], capture_output=True, text=True)
    m = re.search(r'Video:.*?(\d{2,5})x(\d{2,5}).*?([\d.]+) fps', p.stderr)
    if not m:
        raise RuntimeError('não consegui ler o vídeo: ' + p.stderr[-400:])
    return int(m.group(1)), int(m.group(2)), float(m.group(3))


@torch.inference_mode()
def ampliar(entrada, saida):
    w, h, fps = info(entrada)
    escala = 2 if h >= 1000 else 4
    net = modelo(escala)
    # tamanho final: cobre 1080x1920 mantendo a proporção e corta o excesso no centro
    k = max(1080 / (w * escala), 1920 / (h * escala))
    rw, rh = max(1080, round(w * escala * k)), max(1920, round(h * escala * k))
    x0, y0 = (rw - 1080) // 2, (rh - 1920) // 2
    dec = subprocess.Popen([FFMPEG, '-loglevel', 'error', '-i', entrada, '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-'],
                           stdout=subprocess.PIPE)
    enc = subprocess.Popen([FFMPEG, '-loglevel', 'error', '-y', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-s', '1080x1920',
                            '-r', f'{fps:g}', '-i', '-', '-c:v', 'libx264', '-preset', 'slow', '-crf', '16',
                            '-pix_fmt', 'yuv420p', '-movflags', '+faststart', '-an', saida], stdin=subprocess.PIPE)
    tam = w * h * 3
    quadros = 0
    lote = 2 if escala == 2 else 1
    while True:
        buf = dec.stdout.read(tam * lote)
        if not buf:
            break
        n = len(buf) // tam
        x = torch.frombuffer(bytearray(buf[:n * tam]), dtype=torch.uint8).view(n, h, w, 3).to(DEV)
        x = x.permute(0, 3, 1, 2).half() / 255.0
        y = net(x).clamp_(0, 1)
        y = F.interpolate(y.float(), size=(rh, rw), mode='bicubic', antialias=True, align_corners=False).clamp_(0, 1)
        y = y[:, :, y0:y0 + 1920, x0:x0 + 1080]
        out = (y * 255).round().byte().permute(0, 2, 3, 1).contiguous().cpu().numpy()
        enc.stdin.write(out.tobytes())
        quadros += n
    dec.wait()
    enc.stdin.close()
    enc.wait()
    if enc.returncode or quadros == 0:
        raise RuntimeError(f'codificação falhou (quadros={quadros})')
    return {'origem': f'{w}x{h}', 'escala': escala, 'quadros': quadros, 'fps': fps}


for c in CLIPES_HD:  # noqa: F821  (definido no topo pelo hd.sh)
    if time.time() - INICIO > LIMITE_S:
        relatorio['erros'].append('tempo da sessão quase no fim: parei antes de terminar a lista')
        break
    t = time.time()
    entrada = os.path.join(TMP, 'entrada.mp4')
    nome_saida = re.sub(r'\.mp4$', '', c['nome'], flags=re.I) + '-1080.mp4'
    try:
        # o Cloudflare do site bloqueia o 'navegador' padrão do Python: baixa como curl
        req = urllib.request.Request(c['url'], headers={'user-agent': 'curl/8.5.0'})
        with urllib.request.urlopen(req, timeout=300) as r, open(entrada, 'wb') as f:
            f.write(r.read())
        dados = ampliar(entrada, os.path.join(SAIDA, nome_saida))
        relatorio['clipes'].append({'id': c['id'], 'tema': c['tema'], 'nome': c['nome'], 'arquivo': nome_saida,
                                    'segundos': round(time.time() - t, 1), **dados})
        print('OK', nome_saida, round(time.time() - t, 1), 's', flush=True)
    except Exception as e:  # um clipe com erro não derruba a fila
        relatorio['erros'].append(f"{c['nome']}: {e}"[:400])
        print('ERRO', c['nome'], e, flush=True)
    salvar()
salvar()
print('FIM', len(relatorio['clipes']), 'clipes', flush=True)
