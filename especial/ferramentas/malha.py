#!/usr/bin/env python3
"""malha.py: converte modelo 3D pronto (.glb ou .blend, ex.: acervo grátis da NASA) para o formato que a malha.h lê.
uso: python3 malha.py modelo.glb nome [--metros 3.0] [--eixo x|y|z|maior] [--tira "parte do nome"]   -> especial/modelos/<nome>/
  --so "nome": usa só essa peça do arquivo · --metal e --brilho: troca o valor do material (0 a 1) · --folha alfa.png: recorte de folha · normal do Poly Haven (_nor_gl_) entra sozinha
  --tufo 90,0.2: junta 90 cópias sorteadas das peças num tufo de 0,2 m de raio (capim, trevo): muito mais leve que espalhar uma a uma
  --metros + --eixo: tamanho real do modelo nesse eixo (y = altura). Precisa de: pip install bpy numpy pillow. Roda uma vez por modelo; o render só lê o resultado."""
import sys, os, gzip, struct
import numpy as np, bpy
from PIL import Image
a = sys.argv; op = lambda n, p: a[a.index(n) + 1] if n in a else p
arq, nome = a[1], a[2]; metros = float(op('--metros', 0)); eixo = op('--eixo', 'maior'); so = op('--so', '').lower(); METAL, BRILHO, ALFA = op('--metal', None), op('--brilho', None), op('--folha', None); tira = [t.lower() for t in op('--tira', '').split(',') if t]
sai = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'modelos', nome); os.makedirs(sai, exist_ok=True)
if arq.endswith('.blend'): bpy.ops.wm.open_mainfile(filepath=arq)
else: bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=arq)
dep = bpy.context.evaluated_depsgraph_get(); mats, imgs, P, Nn, UV, M = [], [], [], [], [], []; chave = {}
def material(m):
    if m is None: return material_id('-', (.6, .6, .6), 0., .5, -1)
    cor, met, rug, im = tuple(m.diffuse_color[:3]), m.metallic, m.roughness, None
    if m.node_tree:
        ns = m.node_tree.nodes; b = next((n for n in ns if n.type == 'BSDF_PRINCIPLED'), None); d = b or next((n for n in ns if n.type == 'BSDF_DIFFUSE'), None)
        if d:
            s = d.inputs.get('Base Color') or d.inputs.get('Color'); cor = tuple(s.default_value[:3])
            if b: met = b.inputs['Metallic'].default_value if not b.inputs['Metallic'].links else .5; rug = b.inputs['Roughness'].default_value if not b.inputs['Roughness'].links else .5
            fila = [l.from_node for l in s.links]
            while fila and im is None:
                n = fila.pop(0)
                if n.type == 'TEX_IMAGE' and n.image: im = n.image
                else: fila += [l.from_node for i in n.inputs for l in i.links]
        if im is None and not b: im = next((n.image for n in ns if n.type == 'TEX_IMAGE' and n.image), None)
    t = -1
    if im is not None and im.size[0] > 0:
        if im not in imgs: imgs.append(im)
        t = imgs.index(im); cor = (1, 1, 1)
    return material_id(m.name, cor, met, rug, t)
def material_id(n, cor, met, rug, t):
    k = (n, t)
    if METAL is not None: met = float(METAL)
    if BRILHO is not None: rug = float(BRILHO)
    if k not in chave: chave[k] = len(mats); mats.append((*cor, met, rug, t)); print('material', chave[k], n, [round(float(c), 2) for c in cor], round(met, 2), round(rug, 2), 'textura', t)
    return chave[k]
for o in bpy.context.scene.objects:
    if any(c.name == 'glTF_not_exported' for c in o.users_collection): continue        # peça de apoio que o Blender cria ao importar
    if o.type != 'MESH' or o.hide_render or o.display_type == 'WIRE' or any(t in o.name.lower() for t in tira) or (so and so not in o.name.lower()): continue
    e = o.evaluated_get(dep); me = e.to_mesh(); me.calc_loop_triangles(); n = len(me.loop_triangles)
    if not n: continue
    W = np.array(e.matrix_world); nv = len(me.vertices); co = np.empty(nv * 3, np.float32); me.vertices.foreach_get('co', co); co = co.reshape(-1, 3) @ W[:3, :3].T + W[:3, 3]
    lo = np.empty(n * 3, np.int32); me.loop_triangles.foreach_get('loops', lo); vi = np.empty(n * 3, np.int32); me.loop_triangles.foreach_get('vertices', vi)
    nr = np.empty(len(me.loops) * 3, np.float32); me.corner_normals.foreach_get('vector', nr); nr = nr.reshape(-1, 3) @ np.linalg.inv(W[:3, :3]); nr /= np.linalg.norm(nr, axis=1, keepdims=True) + 1e-9
    uv = np.zeros((len(me.loops), 2), np.float32)
    if me.uv_layers.active: q = np.empty(len(me.loops) * 2, np.float32); me.uv_layers.active.data.foreach_get('uv', q); uv = q.reshape(-1, 2)
    mi = np.empty(n, np.int32); me.loop_triangles.foreach_get('material_index', mi); ids = [material(s.material) for s in o.material_slots] or [material(None)]
    P.append(co[vi]); Nn.append(nr[lo]); UV.append(uv[lo]); M.append(np.array(ids)[np.clip(mi, 0, len(ids) - 1)]); e.to_mesh_clear()
if '--tufo' in a:
    n, raio = op('--tufo', '').split(','); rg = np.random.default_rng(7); Q = [[], [], [], []]
    for i in range(int(n)):
        k = rg.integers(len(P)); g = rg.uniform(0, 2 * np.pi); r = float(raio) * np.sqrt(rg.uniform()); e = rg.uniform(.65, 1.25) * (1.15 - .45 * r / float(raio)); c, s = np.cos(g), np.sin(g); R = np.array([[c, -s, 0], [s, c, 0], [0, 0, 1]], np.float32)
        p = P[k].reshape(-1, 3); m = np.array([(p[:, 0].min() + p[:, 0].max()) / 2, (p[:, 1].min() + p[:, 1].max()) / 2, p[:, 2].min()]); b = rg.uniform(0, 2 * np.pi); p = ((p - m) * e) @ R.T; p[:, :2] += p[:, 2:3] * rg.uniform(0, .35) * np.array([np.cos(b), np.sin(b)]); p[:, :2] += r * np.array([np.cos(b * 3.7), np.sin(b * 3.7)])
        Q[0].append(p.reshape(P[k].shape)); Q[1].append(Nn[k] @ R.T); Q[2].append(UV[k]); Q[3].append(M[k])
    P, Nn, UV, M = Q
P, Nn, UV, M = (np.concatenate(x) for x in (P, Nn, UV, M)); P = P[:, [0, 2, 1]].astype(np.float64); Nn = Nn[:, [0, 2, 1]]                                   # y = para cima, z = para a frente
mn, mx = P.min(0), P.max(0); d = mx - mn; print('tamanho de origem', d.round(3)); k = metros / (d.max() if eixo == 'maior' else d['xyz'.index(eixo)]) if metros else 1.
P = (P - [(mn[0] + mx[0]) / 2, mn[1], (mn[2] + mx[2]) / 2]) * k; mn, mx = P.min(0), P.max(0); um, uM = UV.min(0), UV.max(0)                                 # apoiado no chão, centrado
q = np.concatenate([np.round((P - mn) / np.maximum(mx - mn, 1e-9) * 65535), np.round((UV - um) / np.maximum(uM - um, 1e-9) * 65535), np.round(Nn * 127) + 127], 1).astype(np.uint16)
v, ix = np.unique(q, axis=0, return_inverse=True); ix = ix.reshape(-1, 3); bom = (ix[:, 0] != ix[:, 1]) & (ix[:, 1] != ix[:, 2]) & (ix[:, 0] != ix[:, 2]); ix, M = ix[bom], M[bom]
for f in os.listdir(sai): os.remove(os.path.join(sai, f))
with gzip.GzipFile(os.path.join(sai, 'modelo.malha.gz'), 'wb', 9, mtime=0) as f:
    f.write(struct.pack('<4s4i', b'MLH1', len(v), len(ix), len(mats), len(imgs))); f.write(np.array([*mn, *mx, *um, *uM], np.float32).tobytes()); f.write(np.array(mats, np.float32).tobytes())
    f.write(v.astype('<u2').tobytes()); f.write(ix.astype('<i4').tobytes()); f.write(M.astype('<i4').tobytes())
for i, im in enumerate(imgs):
    t = f'/tmp/_m{i}.png'; im.file_format = 'PNG'; w, h = im.size; b = np.empty(w * h * 4, np.float32); im.pixels.foreach_get(b); b = (np.clip(b.reshape(h, w, 4)[::-1, :, :3], 0, 1) * 255 + .5).astype(np.uint8); g = Image.fromarray(b)
    if max(g.size) > 1024: g = g.resize((round(w * 1024 / max(w, h)), round(h * 1024 / max(w, h))), Image.LANCZOS)
    g.save(os.path.join(sai, f'cor_{i}.jpg'), quality=88)
    c = bpy.path.abspath(im.filepath); nm = c.replace('_diff_', '_nor_gl_')
    if nm != c and os.path.exists(nm): Image.open(nm).convert('RGB').resize(g.size, Image.LANCZOS).save(os.path.join(sai, f'nor_{i}.jpg'), quality=86, subsampling=0)
    if ALFA: Image.open(ALFA).convert('RGB').resize(g.size, Image.LANCZOS).save(os.path.join(sai, f'alfa_{i}.jpg'), quality=86)
print(f'OK {nome}: {len(ix)} triângulos, {len(mats)} materiais, {len(imgs)} texturas, tamanho {(mx - mn).round(2)} m, {sum(os.path.getsize(os.path.join(sai, f)) for f in os.listdir(sai)) / 1e6:.1f} MB')
