#!/usr/bin/env python3
"""malha.py: converte modelo 3D pronto (.glb ou .blend, ex.: acervo grátis da NASA) para o formato que a malha.h lê.
uso: python3 malha.py modelo.glb nome [--metros 3.0] [--eixo x|y|z|maior] [--tira "parte do nome"]   -> especial/modelos/<nome>/
  --so "nome,nome": usa só essas peças do arquivo · --metal e --brilho: troca o valor do material (0 a 1) · --folha alfa.png: recorte de folha · normal do Poly Haven (_nor_gl_) entra sozinha
  --tufo 90,0.2: junta 90 cópias sorteadas das peças num tufo de 0,2 m de raio (capim, trevo): muito mais leve que espalhar uma a uma
  --giro 180: vira o modelo em volta do eixo vertical (a frente tem de olhar para +z) · --tex 2048: textura maior (padrão 1024) · --reduz 0.25: fica com 25% dos triângulos
  --raleia 0.2: fica com 20% das folhas e aumenta as que ficam, para a copa continuar cheia (árvore com milhões de folhas)
  --alisa: refaz a normal do tronco pela forma
  --poses 0,64,16 [--acao nome]: grava 16 poses dos quadros 0 a 64 para a vivo.h animar (o último quadro é igual ao primeiro, não entra) · --pisa: em cada pose o pé mais baixo toca o chão
  --cor .6,.1,.05: cor dos materiais sem textura · --vidro "glass,window": material com esse nome vira vidro escuro que reflete (carro, avião)
  --limpa "imagem:x0,y0,x1,y1;...": apaga marca ou bandeira da textura (de 0 a 1, do canto de cima) · --peca "imagem:x0,y0,x1,y1:r,g,b:metal:brilho": dá outro material a um pedaço da textura (visor)
  --metros + --eixo: tamanho real do modelo nesse eixo (y = altura). Precisa de: pip install bpy numpy pillow. Roda uma vez por modelo; o render só lê o resultado."""
import sys, os, gzip, struct
import numpy as np, bpy
from PIL import Image
a = sys.argv; op = lambda n, p: a[a.index(n) + 1] if n in a else p
arq, nome = a[1], a[2]; metros = float(op('--metros', 0)); eixo = op('--eixo', 'maior'); so = [t.lower() for t in op('--so', '').split(',') if t]; METAL, BRILHO, ALFA = op('--metal', None), op('--brilho', None), op('--folha', None); tira = [t.lower() for t in op('--tira', '').split(',') if t]
GIRO = float(op('--giro', 0)); TEX = int(op('--tex', 1024)); REDUZ = float(op('--reduz', 1)); RALEIA = float(op('--raleia', 1)); POSES = [int(x) for x in op('--poses', '').split(',') if x]; ACAO = op('--acao', '')
COR = [float(x) for x in op('--cor', '').split(',') if x]; VIDRO = [x.lower() for x in op('--vidro', '').split(',') if x]; LIMPA = [(int(x.split(':')[0]), [float(y) for y in x.split(':')[1].split(',')]) for x in op('--limpa', '').split(';') if x]; PECA = [x.split(':') for x in op('--peca', '').split(';') if x]
sai = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'modelos', nome); os.makedirs(sai, exist_ok=True)
if arq.endswith('.blend'): bpy.ops.wm.open_mainfile(filepath=arq)
else: bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=arq)
if ACAO:
    ac = next(x for x in bpy.data.actions if x.name.lower() == ACAO.lower())
    for o in bpy.data.objects:
        if o.animation_data and (o.animation_data.action or o.animation_data.nla_tracks):
            o.animation_data.use_nla = False; tr = o.animation_data; tr.action = ac
            if hasattr(tr, 'action_suitable_slots') and len(tr.action_suitable_slots): tr.action_slot = tr.action_suitable_slots[0]
if POSES: bpy.context.scene.frame_set(POSES[0])
if REDUZ < 1:
    for o in bpy.data.objects:
        if o.type == 'MESH' and len(o.data.polygons) > 400: m = o.modifiers.new('reduz', 'DECIMATE'); m.ratio = REDUZ; bpy.context.view_layer.objects.active = o; o.modifiers.move(len(o.modifiers) - 1, 0); w = o.modifiers.new('solda', 'WELD'); w.merge_threshold = 1e-5 * max(o.dimensions) / max(max(abs(x) for x in o.scale), 1e-9); o.modifiers.move(len(o.modifiers) - 1, 0)   # solda antes, senão a malha abre buraco
dep = bpy.context.evaluated_depsgraph_get(); normais = {}; mats, imgs, P, Nn, UV, M = [], [], [], [], [], []; chave = {}
ruim = lambda x: x.colorspace_settings.name == 'Non-Color' or any(t in os.path.basename(x.filepath or x.name).lower() for t in ('_nor', 'normal', 'rough', '_ao', '_mask', 'alpha', '_disp', 'spec', 'bump'))  # nunca usar relevo ou máscara como cor
def material(m):
    if m is None: return material_id('-', (.6, .6, .6), 0., .5, -1)
    cor, met, rug, im = tuple(m.diffuse_color[:3]), m.metallic, m.roughness, None
    if m.node_tree:
        ns = m.node_tree.nodes; b = next((n for n in ns if n.type == 'BSDF_PRINCIPLED'), None); d = b or next((n for n in ns if n.type == 'BSDF_DIFFUSE'), None)
        if d:
            s = d.inputs.get('Base Color') or d.inputs.get('Color'); cor = tuple(s.default_value[:3])
            if b: met = b.inputs['Metallic'].default_value if not b.inputs['Metallic'].links else .5; rug = b.inputs['Roughness'].default_value if not b.inputs['Roughness'].links else .5
            fila, cand, visto = [l.from_node for l in s.links], [], set()
            while fila:
                n = fila.pop(0)
                if n in visto: continue
                visto.add(n)
                if n.type == 'TEX_IMAGE' and n.image: cand.append(n.image)
                fila += [l.from_node for i in n.inputs for l in i.links]
            cand.sort(key=lambda x: (ruim(x), 'diff' not in (x.filepath or x.name).lower())); im = cand[0] if cand else None
        if im is None and not b: im = next(iter(sorted((n.image for n in ns if n.type == 'TEX_IMAGE' and n.image), key=ruim)), None)
    t = -1
    if im is not None and im.size[0] > 0:
        if im not in imgs: imgs.append(im)
        if m.node_tree and im not in normais:
            for n in m.node_tree.nodes:
                if n.type == 'NORMAL_MAP' and n.inputs['Color'].links and n.inputs['Strength'].default_value > 0:
                    f = [n.inputs['Color'].links[0].from_node]
                    while f:
                        q = f.pop(0)
                        if q.type == 'TEX_IMAGE' and q.image: normais[im] = q.image; break
                        f += [l.from_node for i in q.inputs for l in i.links]
        t = imgs.index(im); cor = (1, 1, 1)
    if any(v_ in m.name.lower() for v_ in VIDRO): cor, met, rug, t = (.022, .027, .032), 0., .05, -1                                                  # vidro escuro: o que aparece nele é o reflexo da cena
    return material_id(m.name, cor, met, rug, t)
def material_id(n, cor, met, rug, t):
    k = (n, t)
    if METAL is not None and rug != .05: met = float(METAL)
    if BRILHO is not None and rug != .05: rug = float(BRILHO)
    if COR and t < 0 and rug != .05: cor = COR
    if k not in chave: chave[k] = len(mats); mats.append((*cor, met, rug, t)); print('material', chave[k], n, [round(float(c), 2) for c in cor], round(met, 2), round(rug, 2), 'textura', t)
    return chave[k]
def le():
    for o in bpy.context.scene.objects:
        if any(c.name == 'glTF_not_exported' for c in o.users_collection): continue        # peça de apoio que o Blender cria ao importar
        if o.type != 'MESH' or o.hide_render or o.display_type == 'WIRE' or any(t in o.name.lower() for t in tira) or (so and not any(t in o.name.lower() for t in so)): continue
        e = o.evaluated_get(bpy.context.evaluated_depsgraph_get()); me = e.to_mesh(); me.calc_loop_triangles(); n = len(me.loop_triangles)
        if not n: continue
        W = np.array(e.matrix_world); nv = len(me.vertices); co = np.empty(nv * 3, np.float32); me.vertices.foreach_get('co', co); co = co.reshape(-1, 3) @ W[:3, :3].T + W[:3, 3]
        lo = np.empty(n * 3, np.int32); me.loop_triangles.foreach_get('loops', lo); vi = np.empty(n * 3, np.int32); me.loop_triangles.foreach_get('vertices', vi)
        nr = np.empty(len(me.loops) * 3, np.float32); me.corner_normals.foreach_get('vector', nr); nr = nr.reshape(-1, 3) @ np.linalg.inv(W[:3, :3]); nr /= np.linalg.norm(nr, axis=1, keepdims=True) + 1e-9
        uv = np.zeros((len(me.loops), 2), np.float32)
        if me.uv_layers.active: q = np.empty(len(me.loops) * 2, np.float32); me.uv_layers.active.data.foreach_get('uv', q); uv = q.reshape(-1, 2)
        elif 'UVMap' in me.attributes and me.attributes['UVMap'].data_type == 'FLOAT_VECTOR' and me.attributes['UVMap'].domain == 'CORNER': q = np.empty(len(me.loops) * 3, np.float32); me.attributes['UVMap'].data.foreach_get('vector', q); uv = q.reshape(-1, 3)[:, :2].copy()   # árvore feita por nós do Blender
        mi = np.empty(n, np.int32); me.loop_triangles.foreach_get('material_index', mi); ids = [material(s.material) for s in o.material_slots] or [material(None)]
        P.append(co[vi]); Nn.append(nr[lo]); UV.append(uv[lo]); M.append(np.array(ids)[np.clip(mi, 0, len(ids) - 1)]); e.to_mesh_clear()
le()
if '--tufo' in a:
    n, raio = op('--tufo', '').split(','); rg = np.random.default_rng(7); Q = [[], [], [], []]
    for i in range(int(n)):
        k = rg.integers(len(P)); g = rg.uniform(0, 2 * np.pi); r = float(raio) * np.sqrt(rg.uniform()); e = rg.uniform(.65, 1.25) * (1.15 - .45 * r / float(raio)); c, s = np.cos(g), np.sin(g); R = np.array([[c, -s, 0], [s, c, 0], [0, 0, 1]], np.float32)
        p = P[k].reshape(-1, 3); m = np.array([(p[:, 0].min() + p[:, 0].max()) / 2, (p[:, 1].min() + p[:, 1].max()) / 2, p[:, 2].min()]); b = rg.uniform(0, 2 * np.pi); p = ((p - m) * e) @ R.T; p[:, :2] += p[:, 2:3] * rg.uniform(0, .35) * np.array([np.cos(b), np.sin(b)]); p[:, :2] += r * np.array([np.cos(b * 3.7), np.sin(b * 3.7)])
        Q[0].append(p.reshape(P[k].shape)); Q[1].append(Nn[k] @ R.T); Q[2].append(UV[k]); Q[3].append(M[k])
    P, Nn, UV, M = Q
P, Nn, UV, M = (np.concatenate(x) for x in (P, Nn, UV, M))
if RALEIA < 1:                                                                                                                                       # folha = pedaço solto de material com recorte
    fol = [i for i, m in enumerate(mats) if m[5] >= 0 and any(k in imgs[int(m[5])].name.lower() for k in ('leaves', 'twigs', 'needle', 'leaf', 'flower'))]; eh = np.isin(M, fol); T = P.reshape(-1, 3, 3); F = np.flatnonzero(eh); print('folhas', len(F), 'de', len(M))
    _, vi = np.unique(np.round(T[F].reshape(-1, 3) * 1e4).astype(np.int64), axis=0, return_inverse=True); vi = vi.reshape(-1, 3); pai = np.arange(vi.max() + 1)
    for _ in range(60):                                                                                                                               # junta triângulos vizinhos pelo menor rótulo
        ant = pai.copy(); mi_ = pai[vi].min(1)
        for k in range(3): np.minimum.at(pai, vi[:, k], mi_)
        pai = pai[pai]
        if (ant == pai).all(): break
    _, rot = np.unique(pai[vi[:, 0]], return_inverse=True); rot = rot.ravel(); nf = rot.max() + 1; rg = np.random.default_rng(5); fica = rg.random(nf) < RALEIA; cn = np.stack([np.bincount(rot, T[F][:, :, k].mean(1), nf) for k in range(3)], 1) / np.bincount(rot, minlength=nf)[:, None]
    T = T.copy(); T[F] = cn[rot][:, None] + (T[F] - cn[rot][:, None]) * min(RALEIA ** -.5, 2.6); keep = np.ones(len(M), bool); keep[F] = fica[rot]; P = T[keep].reshape(-1, 3); Nn = Nn.reshape(-1, 3, 3)[keep].reshape(-1, 3); UV = UV.reshape(-1, 3, 2)[keep].reshape(-1, 2); M = M[keep]; print('pedaços', nf, 'triângulos', len(M))
def vira(P, Nn):
    g = np.radians(GIRO); R = np.array([[np.cos(g), -np.sin(g), 0], [np.sin(g), np.cos(g), 0], [0, 0, 1]]) if GIRO else None
    if R is not None: P, Nn = P @ R.T, Nn @ R.T
    return P[:, [0, 2, 1]].astype(np.float64), Nn[:, [0, 2, 1]]
P, Nn = vira(P, Nn)
if '--alisa' in a:                                                                                                                                   # normal do tronco refeita pela forma (a do arquivo às vezes vem picotada)
    T = P.reshape(-1, 3, 3); ng = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); sinal = np.sign((ng * Nn.reshape(-1, 3, 3).mean(1)).sum(1)); S_ = 1 if np.median(sinal) >= 0 else -1; _, w = np.unique(np.round(P * 1e4).astype(np.int64), axis=0, return_inverse=True); w = w.ravel(); ac_ = np.stack([np.bincount(w, np.repeat(ng[:, k], 3)) for k in range(3)], 1) * S_; ac_ /= np.linalg.norm(ac_, axis=1, keepdims=True) + 1e-12
    c = np.repeat(~np.isin(M, [i for i, m in enumerate(mats) if m[5] >= 0 and any(k in imgs[int(m[5])].name.lower() for k in ('leaves', 'twigs', 'needle', 'leaf'))]), 3); print('normal virada em', round(float((sinal != S_).mean()), 3)); Nn = np.where(c[:, None], ac_[w], Nn)
for im, cx, cor, met, rug in PECA:
    x0, y0, x1, y1 = (float(x) for x in cx.split(',')); c = UV.reshape(-1, 3, 2).mean(1); c[:, 1] = 1 - c[:, 1]; ex, ey = (c[:, 0] - (x0 + x1) / 2) / ((x1 - x0) / 2), (c[:, 1] - (y0 + y1) / 2) / ((y1 - y0) / 2)
    q = (ex * ex + ey * ey < 1) & np.isin(M, [i for i, m in enumerate(mats) if m[5] == int(im)]); mats.append((*[float(x) for x in cor.split(',')], float(met), float(rug), -1)); M = np.where(q, len(mats) - 1, M); print('peça', q.sum(), 'triângulos')                                   # y = para cima, z = para a frente
mn, mx = P.min(0), P.max(0); d = mx - mn; print('tamanho de origem', d.round(3)); k = metros / (d.max() if eixo == 'maior' else d['xyz'.index(eixo)]) if metros else 1.
uq = UV.reshape(-1, 3, 2); UV = (uq - np.floor(uq.min(1, keepdims=True))).reshape(-1, 2) if np.ptp(UV, 0).max() > 4 else UV   # casca que repete muitas vezes: volta para perto de zero, senão falta precisão
ORI = np.array([(mn[0] + mx[0]) / 2, mn[1], (mn[2] + mx[2]) / 2]); P = (P - ORI) * k; mn, mx = P.min(0), P.max(0); um, uM = UV.min(0), UV.max(0)                                 # apoiado no chão, centrado
q = np.concatenate([np.round((P - mn) / np.maximum(mx - mn, 1e-9) * 65535), np.round((UV - um) / np.maximum(uM - um, 1e-9) * 65535), np.round(Nn * 127) + 127], 1).astype(np.uint16)
v, prim, ix = np.unique(q, axis=0, return_index=True, return_inverse=True); ix = ix.reshape(-1, 3); bom = (ix[:, 0] != ix[:, 1]) & (ix[:, 1] != ix[:, 2]) & (ix[:, 0] != ix[:, 2]); ix, M = ix[bom], M[bom]
for f in os.listdir(sai): os.remove(os.path.join(sai, f))
with gzip.GzipFile(os.path.join(sai, 'modelo.malha.gz'), 'wb', 9, mtime=0) as f:
    f.write(struct.pack('<4s4i', b'MLH1', len(v), len(ix), len(mats), len(imgs))); f.write(np.array([*mn, *mx, *um, *uM], np.float32).tobytes()); f.write(np.array(mats, np.float32).tobytes())
    f.write(v.astype('<u2').tobytes()); f.write(ix.astype('<i4').tobytes()); f.write(M.astype('<i4').tobytes())
def pixels(im):
    w, h = im.size; b = np.empty(w * h * 4, np.float32); im.pixels.foreach_get(b); im.buffers_free(); return b.reshape(h, w, 4)[::-1]
def guarda(b, arq, **k):
    g = Image.fromarray((np.clip(b, 0, 1) * 255 + .5).astype(np.uint8))
    if max(g.size) > TEX: g = g.resize((round(g.size[0] * TEX / max(g.size)), round(g.size[1] * TEX / max(g.size))), Image.LANCZOS)
    g.save(os.path.join(sai, arq), **k); return g.size
for i, im in enumerate(imgs):
    b = pixels(im); alfa = b[..., 3]; b = b[..., :3].copy()
    if im.is_float and im.colorspace_settings.name != 'Non-Color': b = np.clip(b, 0, 1); b = np.where(b <= .0031308, b * 12.92, 1.055 * b ** (1 / 2.4) - .055)   # PNG de 16 bits abre em luz linear: sem isto a folha sai escura
    for j, (x0, y0, x1, y1) in LIMPA:
        if j == i: h, w = b.shape[:2]; X0, X1, Y0, Y1 = int(x0 * w), int(x1 * w), int(y0 * h), int(y1 * h); an = np.concatenate([b[Y0:Y1, max(X0 - 6, 0)], b[Y0:Y1, min(X1 + 5, w - 1)], b[max(Y0 - 6, 0), X0:X1], b[min(Y1 + 5, h - 1), X0:X1]]); b[Y0:Y1, X0:X1] = np.median(an, 0) * (1 + .03 * np.random.default_rng(3).standard_normal((Y1 - Y0, X1 - X0, 1)))
    tam = guarda(b, f'cor_{i}.jpg', quality=88)
    c = bpy.path.abspath(im.filepath); achou = lambda de, para: next((x for x in ([c.replace(de, para).rsplit('.', 1)[0] + e for e in ('.png', '.jpg', '.exr')] if de in c else []) if os.path.exists(x)), None); nm, al = achou('_diff_', '_nor_gl_'), ALFA or achou('_diff_', '_alpha_')
    n = bpy.data.images.load(nm) if nm else normais.get(im)
    if n is not None:
        if nm and nm.endswith('.exr'): n.colorspace_settings.name = 'Non-Color'
        guarda(pixels(n)[..., :3], f'nor_{i}.jpg', quality=86, subsampling=0)
    if al: Image.open(al).convert('RGB').resize(tam, Image.LANCZOS).save(os.path.join(sai, f'alfa_{i}.jpg'), quality=86)
    elif (alfa < .5).mean() > .01: guarda(np.repeat(alfa[..., None], 3, 2), f'alfa_{i}.jpg', quality=86)
if POSES:                                                                                                                                             # mesmas pontas da pose 0, em outras posições
    K = []
    for i in range(POSES[2]):
        bpy.context.scene.frame_set(0); f = POSES[0] + (POSES[1] - POSES[0]) * i / POSES[2]; bpy.context.scene.frame_set(int(f), subframe=f - int(f)); P, Nn, UV, M = [], [], [], []; le(); p, n = vira(np.concatenate(P), np.concatenate(Nn)); K.append(((p[prim] - ORI) * k, n[prim]))
    ch = min(p[:, 1].min() for p, _ in K); K = [(p - [0, p[:, 1].min() if '--pisa' in a else ch, 0], n) for p, n in K]; lo, hi = np.min([p.min(0) for p, _ in K], 0), np.max([p.max(0) for p, _ in K], 0)
    with gzip.GzipFile(os.path.join(sai, 'poses.bin.gz'), 'wb', 9, mtime=0) as f:
        f.write(struct.pack('<4s2i', b'MLP1', len(K), len(v))); f.write(np.array([*lo, *hi], np.float32).tobytes())
        for p, n in K: f.write(np.round((p - lo) / (hi - lo) * 65535).astype('<u2').tobytes()); f.write(np.round(n * 127).astype('i1').tobytes())
    print('poses', len(K), 'caixa', lo.round(2), hi.round(2))
print(f'OK {nome}: {len(ix)} triângulos, {len(mats)} materiais, {len(imgs)} texturas, tamanho {(mx - mn).round(2)} m, {sum(os.path.getsize(os.path.join(sai, f)) for f in os.listdir(sai)) / 1e6:.1f} MB')
