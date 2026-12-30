#!/usr/bin/env python3
"""tpl_rocky_surface.py: Template 1 do Cenaria. Mundos rochosos no Blender (bpy + Cycles), tudo pelo config.json.

uso:  python3 tpl_rocky_surface.py config.json [--so-montar] [--liberado]
  --so-montar   monta a cena, imprime a assinatura e sai sem renderizar (confere semente e config de graça)
  --liberado    destrava imagem maior que 540x960 e output_mode clip_15fps (só com o ok do Augusto)

Saída em saida/<nome do config>/:
  <nome>.png   imagem com a cor final            hd.png     mesma imagem, sem a cor final (entrada da paralaxe)
  z.exr        Z-Depth em metros (0 = céu)       prof.npz   z, agua, ceu, h      cam.json   câmera
  ceu.png      só o céu, com 25% de sobra (hd.png, prof.npz, cam.json e ceu.png têm os nomes que o paralaxe.py lê)

Atmosfera = Mist Pass no compositor. Não há volume 3D em lugar nenhum. Precisa de: pip install bpy numpy
"""
import sys, os, math, time, random, json, glob, hashlib, shutil, subprocess
import urllib.request as web
from concurrent.futures import ThreadPoolExecutor

AQUI = os.path.dirname(os.path.abspath(__file__)); A = os.path.join(AQUI, 'assets')

# ==================== CONFIG ====================
PADRAO = dict(seed=4, output_mode='still_with_depth', samples=32, resolution=[720, 1280], sun_elevation=48., sun_azimuth=274.,
              camera_preset='low_hero', ground_pbr='red_laterite_soil_stones', terrain_relief=.6, crater_count=0, rock_density=.7,
              liquid_level=None, atmosphere_color='#CEAD93', horizon_body='none', clip_seconds=5.)
# alt = altura dos olhos (m); anda = metros para a frente no clipe (a câmera só se aproxima)
CAMERAS = {'low_hero':     dict(alt=1.25, rx=84., rz=1., lente=27., foco=8.,  fstop=5.6, anda=.46),
           'slow_push':    dict(alt=1.60, rx=82., rz=0., lente=30., foco=11., fstop=8.,  anda=1.60),
           'wide_horizon': dict(alt=3.60, rx=79., rz=0., lente=24., foco=18., fstop=11., anda=.80)}
# Ajuste fino por solo. Qualquer outro id de textura da Poly Haven funciona: a cor de pedra e paredão sai da própria foto.
SOLOS = {'red_laterite_soil_stones': dict(par='red_sand', tam=2.2, relevo=.05, sat=.74, val=.92, manchas=((.86, .70, .56), (1.12, 1., .86)),
                                          pedra=(1.32, .93, .66), pedra_val=(.80, 1.), estrato=((.17, .075, .04), (.46, .27, .16)), molhado=(.055, .027, .016)),
         'moon_01': dict(relevo=.065, sat=.30, val=.62), 'moon_02': dict(relevo=.065, sat=.30, val=.62),
         'moon_03': dict(relevo=.065, sat=.30, val=.55), 'moon_04': dict(relevo=.065, sat=.30, val=.55)}
PEDRAS = ['namaqualand_boulder_02', 'namaqualand_boulder_05', 'namaqualand_boulders_01', 'namaqualand_cliff_01', 'namaqualand_rocks_01', 'namaqualand_stones_01']
PAREDAO, CEU = 'cliff_side', 'kloofendal_48d_partly_cloudy_puresky'


def le_config(arq):
    c = json.load(open(arq, encoding='utf-8')); erro = [f'parâmetro desconhecido: {k}' for k in c if k not in PADRAO]; c = {**PADRAO, **c}
    def faixa(k, a, b):
        if not isinstance(c[k], (int, float)) or isinstance(c[k], bool) or not a <= c[k] <= b: erro.append(f'{k} deve ficar entre {a} e {b}')
    def opcao(k, l):
        if c[k] not in l: erro.append(f'{k} deve ser um destes: {", ".join(l)}')
    for k, a, b in (('seed', 0, 2**31), ('samples', 1, 4096), ('sun_elevation', 1, 90), ('sun_azimuth', -360, 360), ('terrain_relief', 0, 1),
                    ('crater_count', 0, 200), ('rock_density', 0, 1), ('clip_seconds', 1, 10)): faixa(k, a, b)
    if c['liquid_level'] is not None: faixa('liquid_level', -1, 1)
    opcao('output_mode', ('still_with_depth', 'clip_15fps')); opcao('camera_preset', tuple(CAMERAS)); opcao('horizon_body', ('none', 'giant_moon', 'ringed_planet'))
    if not (isinstance(c['resolution'], list) and len(c['resolution']) == 2 and all(isinstance(v, int) and 64 <= v <= 2160 for v in c['resolution'])): erro.append('resolution deve ser [largura, altura]')
    h = str(c['atmosphere_color']).lstrip('#')
    try: c['atm'] = tuple((lambda v: v / 12.92 if v <= .04045 else ((v + .055) / 1.055)**2.4)(int(h[i:i + 2], 16) / 255) for i in (0, 2, 4)); assert len(h) == 6
    except Exception: erro.append('atmosphere_color deve ser hexadecimal, como #CEAD93')
    for k in ('seed', 'samples', 'crater_count'):
        if isinstance(c[k], float): erro.append(f'{k} deve ser número inteiro')
    if erro: sys.exit('config inválido:\n- ' + '\n- '.join(erro))
    c['vacuo'] = max(c['atm']) == 0; c['nome'] = os.path.splitext(os.path.basename(arq))[0]
    if c['vacuo'] and c['liquid_level'] is not None: print('AVISO: líquido no vácuo não existe (evapora ou congela)')
    return c


args = [a for a in sys.argv[1:] if not a.startswith('--')]
if len(args) != 1: sys.exit(__doc__)
C = le_config(args[0]); W, H = C['resolution']; CLIPE = C['output_mode'] == 'clip_15fps'; SO_MONTAR = '--so-montar' in sys.argv
if not SO_MONTAR and '--liberado' not in sys.argv and (CLIPE or W * H > 540 * 960):
    sys.exit(f'TRAVA: {"clipe" if CLIPE else f"{W}x{H}"} só com --liberado. Prévia: still_with_depth em [540, 960].')
import numpy as np, bpy
from mathutils import Vector

# ==================== MATERIAIS GRÁTIS (Poly Haven, CC0) ====================
UA = {'User-Agent': 'cenaria-template'}
def api(p): return json.load(web.urlopen(web.Request('https://api.polyhaven.com/' + p, headers=UA), timeout=60))
def traz(lista):
    def um(j):
        if os.path.exists(j[1]): return
        os.makedirs(os.path.dirname(j[1]), exist_ok=True); d = web.urlopen(web.Request(j[0], headers=UA), timeout=300).read()
        open(j[1] + '.tmp', 'wb').write(d); os.replace(j[1] + '.tmp', j[1])
    list(ThreadPoolExecutor(8).map(um, lista))
def textura(t, res='2k'):
    p = os.path.join(A, t); meta = p + '/tamanho.json'
    if not (os.path.exists(meta) and os.path.exists(p + '/Diffuse.jpg')):
        try: f = api('files/' + t); dim = api('info/' + t).get('dimensions') or [2000]
        except Exception as e: sys.exit(f'não achei a textura "{t}" na Poly Haven ({e})')
        traz([(f[k][res]['jpg']['url'], f'{p}/{k}.jpg') for k in ('Diffuse', 'Rough', 'Displacement') if k in f]); json.dump(dim[0] / 1000, open(meta, 'w'))
    return p + '/', json.load(open(meta))
def modelo(m):
    p = os.path.join(A, m); g = f'{p}/{m}.gltf'
    if not os.path.exists(g):
        f = api('files/' + m)['gltf']['2k']['gltf']; traz([(v['url'], f'{p}/{k}') for k, v in f['include'].items()]); traz([(f['url'], g)])
    return g

T0 = time.time(); SEED = C['seed']; NOVO = SEED != 4          # semente 4 = composição aprovada no teste de Marte; as outras mudam o desenho
random.seed(SEED); rng = np.random.default_rng(SEED); r2 = random.Random(SEED * 7919 + 13)
vai = lambda a, b: r2.uniform(a, b) if NOVO else 0.
REL = C['terrain_relief'] / .6; LAGO = C['liquid_level'] is not None; NIVEL = C['liquid_level'] or 0.; VAC = C['vacuo']; ATM = C['atm']
bpy.ops.wm.read_factory_settings(use_empty=True); S = bpy.context.scene; D = bpy.data

# ==================== FORMA DO TERRENO ====================
P = rng.random((256, 256)); LADO = -1. if vai(0, 1) > .5 else 1.; FASE = vai(0, 6.28); OX, OY = vai(0, 200), vai(0, 200)
def vn(x, y):
    i = np.floor(x).astype(int); j = np.floor(y).astype(int); f = x - i; g = y - j; f = f * f * (3 - 2 * f); g = g * g * (3 - 2 * g); p = lambda a, b: P[a & 255, b & 255]
    return (p(i, j) * (1 - f) + p(i + 1, j) * f) * (1 - g) + (p(i, j + 1) * (1 - f) + p(i + 1, j + 1) * f) * g
def fbm(x, y, o=5):
    s = 0; a = .5
    for k in range(o): s = s + a * vn(x + 17.3 * k, y + 9.1 * k); x = x * 2.03; y = y * 2.03; a *= .5
    return s
ss = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(np.clip((x - a) / (b - a), 0, 1))

# crateras: a primeira fica à vista da câmera; o resto segue a natureza (muitas pequenas, poucas grandes)
CRAT = []
if C['crater_count']:
    CRAT.append((r2.uniform(-1.5, 1.5), r2.uniform(17, 20), r2.uniform(7.5, 9.5)))
    for _ in range(4000):
        if len(CRAT) >= C['crater_count']: break
        y = 3 + r2.random()**1.6 * 130; R = min(.35 / max(r2.random(), .02)**.62 * (1 + y * .035), 16); x = r2.uniform(-1, 1) * (2 + y * .5)
        if math.hypot(x, y) < R * 1.5 + 1.2 or (LAGO and y < 40) or any(math.hypot(x - a, y - b) < (R + q) * .8 for a, b, q in CRAT[:1]): continue
        CRAT.append((x, y, R))
def crateras(x, y):                                            # altura e "pó claro" jogado para fora
    z = np.zeros_like(x, dtype=float); pó = z.copy()
    for i, (a, b, R) in enumerate(CRAT):
        dx, dy = x - a, y - b; t = np.sqrt(dx * dx + dy * dy) / R; t = t * (1 + .16 * (vn(dx / R * 1.6 + 31 * i, dy / R * 1.6 + 7) - .5)); t_ = np.maximum(t, 1e-3)
        prof, borda = .30 * R * (1 if R > 1 else .75), .07 * R
        z += np.where(t < 1, (prof + borda) * t_**2.6 - prof, borda * t_**-3.2) * (1 - ss(2.2, 3.4, t)); pó += ss(2.6, .9, t) * ss(.75, 1., t) * min(1, R / 5)
    return z, np.clip(pó, 0, 1)
def margem(x, y):                                              # distância da margem: + terra, - lago
    if not LAGO: return np.full_like(x, 14., dtype=float)
    x = x * LADO; c = .6 + np.sin(y * .055 + FASE) * 5 * ss(4, 40, y); w = 2.6 + y * .17 + (fbm(y * .35 + OX, y * 0 + 3) - .5) * 3.2
    d = np.maximum(np.abs(x - c) - w, 4.3 - y + (fbm(x * .6 + 5 + OY, x * 0) - .5) * 2.4); return np.maximum(d, (y - 95) * .8) + (fbm(x * .9, y * .9) - .5) * 1.1
def alt(x, y):
    d = margem(x, y)
    if LAGO:
        z = np.maximum(np.where(d > 0, .42 * (1 - np.exp(-d * .42)) + d * .035, d * .16), -1.4); esq = ss(1, 14, d) * ss(0, -1, x * LADO) * ss(5, 18, y)
        z = z + (esq * (1.5 + 5 * fbm(x * .12, y * .12)) + ss(1, 16, d) * ss(0, 1, x * LADO) * ss(10, 40, y) * 2.6 * fbm(x * .1 + 9, y * .1)) * (1 - ss(70, 100, y)) * REL + ss(75, 140, y) * 3 * fbm(x * .05, y * .05)
    else:
        z = .42 + (fbm(x * .11 + OX, y * .11 + OY) - .5) * 1.5 * REL * ss(1, 14, y) + (fbm(x * .03 + OY, y * .03) - .5) * 9 * REL * ss(18, 90, y)
    if CRAT: z = z + crateras(x, y)[0]
    m = ss(110, 330, y)
    if VAC: r = fbm(x * .0052 + 4.2 + OX, y * .0036 + 1 + OY, 3); z = z + m * (ss(.18, .80, r) * 82 + fbm(x * .022, y * .022, 5) * 9) * REL                       # sem ar: montes arredondados
    else: r = fbm(x * .011 + 4.2 + OX, y * .009 + 1 + OY, 6); z = z + m * (ss(.40, .54, r) * 34 + ss(.55, .64, r) * 30 + r * 16) * REL                                # com ar: mesas e paredões
    return z + (fbm(x * 1.7, y * 1.7) - .5) * .16 * ss(-.3, 1.2, d)
um = lambda f, x, y: float(f(np.array([float(x)]), np.array([float(y)]))[0])

def img(p, cs='sRGB'): i = D.images.load(p, check_existing=True); i.colorspace_settings.name = cs; return i
def pixels(i): w, h = i.size; b = np.empty(w * h * 4, np.float32); i.pixels.foreach_get(b); return b.reshape(h, w, 4)
SOLO, TAM = textura(C['ground_pbr']); K = SOLOS.get(C['ground_pbr'], {}); TAM = K.get('tam', TAM); PAR, TPAR = textura(K['par']) if 'par' in K else (SOLO, TAM * 1.41)
CLIF, TCLIF = textura(PAREDAO, '2k'); tem = lambda n: os.path.exists(SOLO + n)
im = img(SOLO + 'Diffuse.jpg'); lin = lambda a: np.where(a <= .04045, a / 12.92, ((a + .055) / 1.055)**2.4)
MED = lin(pixels(im)[::16, ::16, :3]).mean((0, 1)) * K.get('val', 1.); lum = lambda c: float(np.dot(c, (.2126, .7152, .0722))); LM = lum(MED); MED = LM + (MED - LM) * K.get('sat', .9)
TOM = (MED / LM); q4 = lambda c, k=1.: tuple(float(v) * k for v in c) + (1.,)
PEDRA = K.get('pedra', tuple(TOM**.85)); pv = min(1.15, max(.25, LM * 1.25 / .22)); PEDRA_VAL = K.get('pedra_val', (pv * .75, pv * 1.1))
ESTRATO = K.get('estrato', (tuple(MED * .5), tuple(MED * 1.35))); MOLHADO = K.get('molhado', tuple(MED * .4)); MANCHAS = K.get('manchas', ((.80,) * 3, (1.12,) * 3))

nu, nv = 1000, 1500; v = np.linspace(0, 1, nv); ys = -1.2 + (np.exp(v * math.log(460 / 1.6)) - 1) * 1.6
U, Y = np.meshgrid(np.linspace(-1, 1, nu), ys); X = U * (1.9 + (Y + 1.2) * .62); Z = alt(X, Y)
# anti-repetição: duas leituras da foto (a 2ª girada e 1,31x maior), trocadas por manchas; o relevo usa as MESMAS manchas da cor
MAN = np.clip((vn(X / TAM * .83 + 3, Y / TAM * .83) * .72 + vn(X / TAM * 2.3, Y / TAM * 2.3) * .28 - .40) / .20, 0, 1); GIRO, ESC2 = .646, 1.31
if tem('Displacement.jpg'):
    hx = pixels(img(SOLO + 'Displacement.jpg', 'Non-Color'))[..., 0]; n = hx.shape[0]; le = lambda a, b: hx[(np.mod(b, 1) * (n - 1)).astype(int), (np.mod(a, 1) * (n - 1)).astype(int)]
    cg, sg = math.cos(GIRO), math.sin(GIRO); h1 = le(X / TAM, Y / TAM); h2 = le((X * cg - Y * sg) / (TAM * ESC2), (X * sg + Y * cg) / (TAM * ESC2))
    Z = Z + (h1 * (1 - MAN) + h2 * MAN - .5) * K.get('relevo', .06) * np.exp(-np.maximum(Y, 0) / 30)
me = D.meshes.new('terreno'); co = np.stack([X, Y, Z], -1).reshape(-1, 3).astype(np.float32); q = (np.arange(nv - 1)[:, None] * nu + np.arange(nu - 1)[None]).ravel()
fa = np.stack([q, q + 1, q + nu + 1, q + nu], -1).astype(np.int32); me.vertices.add(len(co)); me.vertices.foreach_set('co', co.ravel()); me.loops.add(fa.size); me.loops.foreach_set('vertex_index', fa.ravel())
me.polygons.add(len(fa)); me.polygons.foreach_set('loop_start', np.arange(0, fa.size, 4, dtype=np.int32)); me.update(calc_edges=True); me.shade_smooth()
for nome, dado in (('mancha', MAN), ('po', crateras(X, Y)[1] if CRAT else MAN * 0)): me.attributes.new(nome, 'FLOAT', 'POINT').data.foreach_set('value', dado.ravel().astype(np.float32))
ter = D.objects.new('terreno', me); ter.pass_index = 1; S.collection.objects.link(ter)

# ==================== NÓS ====================
class N:
    def __init__(s, nt): s.t = nt
    def __call__(s, tp, **k):
        n = s.t.nodes.new('ShaderNode' + tp); inp = k.pop('i', {})
        for a, b in k.items(): setattr(n, a, b)
        for a, b in inp.items():
            if isinstance(b, bpy.types.NodeSocket): s.t.links.new(b, n.inputs[a])
            else: n.inputs[a].default_value = b
        return n
    def m(s, op, a, b=0., c=0.): return s('Math', operation=op, i={0: a, 1: b, 2: c}).outputs[0]
    def vm(s, op, a, b=(0, 0, 0)): n = s('VectorMath', operation=op, i={0: a, 1: b}); return n.outputs['Value' if op in ('DOT_PRODUCT', 'LENGTH') else 'Vector']
    def mr(s, x, a, b, c, d): return s('MapRange', interpolation_type='SMOOTHSTEP', i={0: x, 1: a, 2: b, 3: c, 4: d}).outputs[0]
    def mix(s, f, a, b, bt='MIX'): return s('MixRGB', blend_type=bt, i={0: f, 1: a, 2: b}).outputs[0]
    def ruido(s, p, e, d=6.): return s('TexNoise', i={'Vector': p, 'Scale': e, 'Detail': d}).outputs[0]
BRUMA_M = 300.                                                 # metros até a bruma cobrir 63% da cena
def fecha(k, sh, out):
    """liga o material na saída e marca 'solo' (o que é chão, para a bruma não pintar o céu). No reflexo da água o Mist Pass não
    enxerga a distância, então só ali a bruma entra como cor de superfície: continua sem volume."""
    k('OutputAOV', aov_name='solo', i={'Value': 1.})
    if LAGO and not VAC:
        f = k.m('SUBTRACT', 1., k.m('EXPONENT', k.m('DIVIDE', k('CameraData').outputs['View Distance'], -BRUMA_M))); f = k.m('MULTIPLY', f, k('LightPath').outputs['Is Glossy Ray'])
        sh = k('MixShader', i={0: f, 1: sh, 2: k('Emission', i={0: q4(ATM), 1: .85}).outputs[0]}).outputs[0]
    k.t.links.new(sh, out.inputs[0])
def novo(nm): m = D.materials.new(nm); m.use_nodes = True; m.node_tree.nodes.clear(); k = N(m.node_tree); return m, k, k('OutputMaterial')
S.view_layers[0].aovs.add().name = 'solo'; S.view_layers[0].aovs[0].type = 'VALUE'; DESV = (vai(0, 90), vai(0, 90), 0.)
def molha(k, c, z, var, forca, tinta):                         # faixa molhada na margem e escuro embaixo d'água
    if not LAGO: return c, 0.
    z = k.m('SUBTRACT', z, NIVEL); mo = k.mr(k.m('ADD', z, var), .02, .17, 1., 0.); c = k.mix(k.m('MULTIPLY', mo, forca), c, q4(tinta)); return k.mix(k.mr(z, -.02, -.75, 0., .93), c, (.012, .017, .014, 1)), mo

mt, k, out = novo('solo'); geo = k('NewGeometry'); pos = geo.outputs['Position']; z = k('SeparateXYZ', i={0: pos}).outputs[2]; pd = k.vm('ADD', pos, DESV); vd = k('CameraData').outputs['View Distance']
def caixa(p, cs, metros, rot=0.):                              # projeção pelos três lados: não estica em parede; no plano custa uma leitura só
    mp = k('Mapping', i={0: pos, 'Scale': (1 / metros,) * 3, 'Rotation': (0, 0, rot)}).outputs[0]; return k('TexImage', image=img(p, cs), projection='BOX', projection_blend=.25, i={0: mp}).outputs[0]
man = k('Attribute', attribute_name='mancha').outputs['Fac']; duas = lambda f, cs: k.mix(man, caixa(SOLO + f, cs, TAM), caixa(SOLO + f, cs, TAM * ESC2, GIRO))
n1, n2 = k.ruido(pd, .35), k.ruido(pd, .045, 8.)
c = k.mix(k.mr(n1, .42, .6, 0., .75), duas('Diffuse.jpg', 'sRGB'), caixa(PAR + 'Diffuse.jpg', 'sRGB', TPAR if PAR != SOLO else TAM * 1.9, .4))
c = k.mix(k.mr(vd, 15., 70., 0., .8), c, caixa(SOLO + 'Diffuse.jpg', 'sRGB', TAM * 4.4, .8)); c = k.mix(1., c, k.mix(k.mr(n2, .35, .65, 0., 1.), q4(MANCHAS[0]), q4(MANCHAS[1])), 'MULTIPLY')
c, molh = molha(k, c, z, k.m('MULTIPLY', k.m('SUBTRACT', n1, .5), .14), .62, MOLHADO)
c = k('HueSaturation', i={'Saturation': K.get('sat', .9), 'Value': K.get('val', 1.), 'Color': c}).outputs[0]
if CRAT: c = k.mix(k.m('MULTIPLY', k('Attribute', attribute_name='po').outputs['Fac'], .45), c, k.mix(1., c, (1.45, 1.45, 1.45, 1), 'MULTIPLY'))
# encosta: rocha do paredão, só onde é íngreme
ing = k.mr(k('SeparateXYZ', i={0: geo.outputs['Normal']}).outputs[2], .84, .60, 0., 1.); p1, p2 = caixa(CLIF + 'Diffuse.jpg', 'sRGB', TCLIF * 5), caixa(CLIF + 'Diffuse.jpg', 'sRGB', TCLIF * 23, .5)
fio = k('RGBToBW', i={0: k.mix(.5, p1, p2)}).outputs[0]; fx = k.ruido(k('Mapping', i={0: pd, 'Scale': (.02, .02, .55) if not VAC else (.12, .12, .12)}).outputs[0], 1., 7.)
roc = k.mix(1., k.mix(k.mr(fx, .38, .62, 0., 1.), q4(ESTRATO[0]), q4(ESTRATO[1])), k.mix(k.mr(fio, .03, .22, 0., 1.), (.62,) * 3 + (1,), (1.25,) * 3 + (1,)), 'MULTIPLY')
longe = k.mr(vd, 60., 140., 0., .75) if not VAC else 0.; c = k.mix(k.m('MAXIMUM', longe, k.m('MULTIPLY', ing, .9 if not VAC else .35)), c, roc)
ro = k('MixRGB', i={0: molh, 1: duas('Rough.jpg', 'Non-Color') if tem('Rough.jpg') else (.9,) * 3 + (1,), 2: (.22, .22, .22, 1)}).outputs[0]; bp = None
def relevo(h, forca, dist):
    global bp; i = {'Strength': forca, 'Distance': dist, 'Height': h}
    if bp: i['Normal'] = bp
    bp = k('Bump', i=i).outputs[0]
if tem('Displacement.jpg'): relevo(duas('Displacement.jpg', 'Non-Color'), .5, .02)
if VAC: relevo(k.ruido(pd, 30., 9.), k.mr(vd, 4., 16., .35, 0.), .012)                      # grão fino do pó, só de perto
relevo(k.ruido(pd, .16, 12.), k.mr(vd, 40., 140., 0., .9 if not VAC else .55), 3.); relevo(fio, k.m('MULTIPLY', ing, .8 if not VAC else .3), .35)
fecha(k, k('BsdfPrincipled', i={'Base Color': c, 'Roughness': ro, 'Normal': bp, 'Specular IOR Level': .5 if not VAC else .15}).outputs[0], out); me.materials.append(mt)

# ==================== PEDRAS ====================
bank = {}
for f in sorted(modelo(m) for m in PEDRAS):
    old = set(D.objects); bpy.ops.import_scene.gltf(filepath=f)
    for o in sorted(set(D.objects) - old, key=lambda q: q.name):
        if o.type != 'MESH': D.objects.remove(o); continue
        o.data.transform(o.matrix_world.copy()); vs = np.empty(len(o.data.vertices) * 3, np.float32); o.data.vertices.foreach_get('co', vs); vs = vs.reshape(-1, 3); mn, mx = vs.min(0), vs.max(0); s = 1 / max(mx - mn)
        o.data.vertices.foreach_set('co', ((vs - (mn + mx) / 2) * s).ravel()); o.data.update(); o.data['alt'] = float((mx - mn)[2] * s); bank.setdefault(os.path.basename(os.path.dirname(f)), []).append(o.data); D.objects.remove(o)
for m in list(D.materials):
    if m.name == 'solo' or not m.use_nodes: continue
    k = N(m.node_tree); bs = [x for x in k.t.nodes if x.type == 'BSDF_PRINCIPLED']; ou = [x for x in k.t.nodes if x.type == 'OUTPUT_MATERIAL']
    if not bs: continue
    bs = bs[0]; g = k('NewGeometry'); z = k('SeparateXYZ', i={0: g.outputs['Position']}).outputs[2]; l = bs.inputs['Base Color'].links; src = l[0].from_socket if l else k('RGB').outputs[0]; a, b = PEDRA_VAL
    t1, t2 = ((1., .75, .575), (1., .84, .70)) if 'pedra' in K else (tuple(TOM**.5), (1., 1., 1.))
    c = k.mix(1., src, k.mix(k('ObjectInfo').outputs['Random'], q4(t1, a), q4(t2, b)), 'MULTIPLY'); c = k.mix(.62 if not VAC else .92, c, k.mix(1., k('RGBToBW', i={0: c}).outputs[0], q4(PEDRA), 'MULTIPLY'))
    if not LAGO: c = k.mix(k.mr(k('SeparateXYZ', i={0: g.outputs['Normal']}).outputs[2], .45, .95, 0., .55), c, q4(MED))                                                       # poeira pousada em cima
    c, mo = molha(k, c, z, k.m('MULTIPLY', k.m('SUBTRACT', k('TexNoise', i={'Scale': 6.}).outputs[0], .5), .12), .6, tuple(v * .82 for v in MOLHADO)); k.t.links.new(c, bs.inputs['Base Color'])
    rl = bs.inputs['Roughness'].links; rs = rl[0].from_socket if rl else k('Value').outputs[0]; k.t.links.new(k('MixRGB', i={0: mo, 1: rs, 2: (.2, .2, .2, 1)}).outputs[0], bs.inputs['Roughness']); fecha(k, bs.outputs[0], ou[0])
BL = bank['namaqualand_boulder_02'] + bank['namaqualand_boulder_05'] + bank['namaqualand_boulders_01']; MIU = bank['namaqualand_rocks_01'] + bank['namaqualand_boulders_01'] + bank['namaqualand_stones_01']; PAREDE = bank['namaqualand_cliff_01']; LISTA = []
def poe(ms, x, y, s, af=.25, inc=.25, frente=False):           # af = quanto da pedra fica enterrado
    d = random.choice(ms); o = D.objects.new('p', d); o.location = (x, y, um(alt, x, y) + s * d['alt'] * (.5 - af)); o.scale = (s * random.uniform(.85, 1.15), s * random.uniform(.85, 1.15), s * random.uniform(.85, 1.2))
    o.rotation_euler = (random.gauss(0, inc), random.gauss(0, inc), random.uniform(0, 6.28))
    if frente and NOVO: o.rotation_euler.z = math.atan2(-x, y) + (o.rotation_euler.z / 6.28 - .5) * .8        # o paredão escaneado é aberto atrás: a frente olha para a câmera
    S.collection.objects.link(o); LISTA.append((d.name, *(round(v, 3) for v in o.location), round(s, 3)))
def chance(x, y, k1, k2):                                      # onde a pedra cai: na margem do lago; no seco, em grupos e na borda das crateras
    if LAGO: d = um(margem, x, y); return 0. if d < -k1 else math.exp(-abs(d - k2[0]) * k2[1])
    b = max([math.exp(-abs(math.hypot(x - a, y - b) / R - 1.15) * 3.5) for a, b, R in CRAT if R > 1.2] or [0.]); return .10 + .55 * ss(.42, .62, um(lambda a, b: fbm(a * .5 + 40, b * .5), x, y)) + .5 * b
DENS = C['rock_density'] / .7
for _ in range(int(26000 * DENS * (1 if LAGO else .55))):      # cascalho e pedras pequenas
    y = .6 + random.random()**1.9 * 34; x = random.uniform(-1, 1) * (1.2 + y * .5)
    if (p := chance(x, y, .7, (.2, .55))) == 0 or random.random() > p: continue
    poe(MIU, x, y, .025 + .16 * random.random()**4.5 * (1 + y * .05), .2 if LAGO else .3)
for _ in range(int(900 * DENS * (1 if LAGO else .45))):        # blocos médios
    y = 4 + random.random()**1.3 * 85; x = random.uniform(-1, 1) * (2 + y * .5)
    if (p := chance(x, y, 1., (.5, .35))) == 0 or random.random() > p: continue
    poe(BL, x, y, .25 + 1.5 * random.random()**3.2, .32)
if DENS > 0:                                                   # pedras de composição, perto da câmera e emoldurando
    perto = [(-1.35, 4.6, .95), (-.75, 5.3, .5), (1.75, 5.6, .75), (.55, 4.75, .36), (2.5, 7.4, 1.2), (-2.6, 7.2, 1.5)] if LAGO else [(-1.5, 5.2, .8), (1.9, 6.4, .55), (-3.1, 9., 1.3), (.5, 4.6, .25)]
    for x, y, s in perto: poe(BL, x * LADO + vai(-.35, .35), y + vai(-.4, .4), s * (1 + vai(-.25, .25)), .38, .15)
    if not VAC:
        for x, y, s in [(-9, 19, 9), (-12.5, 28, 13), (-17, 42, 18), (-24, 60, 24), (16, 46, 11), (23, 64, 17), (-6.6, 13, 4.2)]: poe(PAREDE, x * LADO + vai(-1, 1), y + vai(-2, 2), s * (1 + vai(-.2, .2)) * min(1.2, max(.3, REL)), .3, .08, True)

# ==================== LÍQUIDO ====================
ANI = []
if LAGO:
    bpy.ops.mesh.primitive_plane_add(size=1, location=(0, 150, NIVEL)); ag = bpy.context.object; ag.scale = (400, 330, 1); ag.pass_index = 5; ma, k, out = novo('liquido'); pos = k('NewGeometry').outputs['Position']; vd = k('CameraData').outputs['View Distance']
    def onda(sc, st):
        n = k('TexNoise', noise_dimensions='4D', i={'Vector': k('Mapping', i={0: pos, 'Scale': (sc, sc * st, sc)}).outputs[0], 'Scale': 1., 'Detail': 2.}); ANI.append(n.inputs['W']); return n.outputs[0]
    hh = k.m('ADD', k.m('MULTIPLY', onda(1.1, 2.2), .7), k.m('MULTIPLY', onda(5., 1.7), .12)); rj = k.mr(k.ruido(pos, .11, 3.), .4, .62, .12, 1.)
    bu = k('Bump', i={'Strength': k.m('MULTIPLY', rj, k.mr(vd, 3., 70., .55, .22)), 'Distance': .05, 'Height': hh}).outputs[0]
    gl = k('BsdfPrincipled', i={'Base Color': (.80, .86, .80, 1), 'Roughness': .015, 'IOR': 1.333, 'Transmission Weight': 1., 'Normal': bu}).outputs[0]
    fecha(k, k('MixShader', i={0: k('LightPath').outputs['Is Shadow Ray'], 1: gl, 2: k('BsdfTransparent', i={0: (.85, .88, .82, 1)}).outputs[0]}).outputs[0], out); ag.data.materials.append(ma)

# ==================== SOL E CÉU ====================
# sun_azimuth: 0 = à frente da câmera, 90 = direita, 180 = atrás, 270 = esquerda
EL, AZ = math.radians(C['sun_elevation']), math.radians(C['sun_azimuth']); SOL = Vector((math.sin(AZ) * math.cos(EL), math.cos(AZ) * math.cos(EL), math.sin(EL))); wo = D.worlds.new('ceu'); S.world = wo; wo.use_nodes = True; wo.node_tree.nodes.clear(); k = N(wo.node_tree); out = k('OutputWorld')
if VAC:                                                        # céu preto para a câmera; um fio de luz (rebote do solo em volta) abre a sombra sem clarear o céu
    k.t.links.new(k('Background', i={0: (1, .97, .93, 1), 1: k.m('MULTIPLY', k('LightPath').outputs['Is Diffuse Ray'], .10)}).outputs[0], out.inputs[0]); cor_sol, FORCA = np.array([1., .985, .95]), 17.
else:
    p = os.path.join(A, 'sky.hdr')
    if not os.path.exists(p): traz([(api('files/' + CEU)['hdri']['4k']['hdr']['url'], p)])
    sk = img(p, 'Linear Rec.709'); b = pixels(sk)[..., :3]; sh_, sw = b.shape[:2]; L = b.sum(-1); j, i = np.unravel_index(L.argmax(), L.shape); TETO = 12.
    dw = (2 * math.pi / sw) * (math.pi / sh_) * np.cos((np.arange(sh_) + .5) / sh_ * math.pi - math.pi / 2)[:, None, None]; e = (np.maximum(b - TETO, 0) * dw).sum((0, 1))      # luz do sol da foto, que vira uma lâmpada na altura pedida
    TINTA = np.array(ATM) / max(lum(ATM), 1e-4); TINTA = TINTA**.7; e = (e * .38 + lum(e) * .62) * TINTA * .95 * math.exp(-.22 * (1 / math.sin(max(EL, .03)) - 1 / math.sin(math.radians(47.8)))); FORCA = float(e.max()); cor_sol = e / FORCA
    giro = (.5 - (i + .5) / sw) * 2 * math.pi - (math.pi / 2 - AZ)
    en = k('TexEnvironment', image=sk, i={0: k('Mapping', i={0: k('TexCoord').outputs['Generated'], 'Rotation': (0, 0, giro)}).outputs[0]}).outputs[0]; en = k.mix(1., en, (TETO,) * 3 + (1,), 'DARKEN')
    c = k.mix(1., k.mix(.62, en, k('RGBToBW', i={0: en}).outputs[0]), q4(TINTA), 'MULTIPLY'); el = k('SeparateXYZ', i={0: k('TexCoord').outputs['Generated']}).outputs[2]
    c = k.mix(k.mr(el, -.02, .26, .92, 0.), c, q4(ATM, .95)); k.t.links.new(k('Background', i={0: c, 1: .95}).outputs[0], out.inputs[0])
sl = D.lights.new('sol', 'SUN'); sl.energy = FORCA; sl.color = tuple(float(v) for v in cor_sol); sl.angle = math.radians(.53 if VAC else 1.); so = D.objects.new('sol', sl); so.rotation_euler = SOL.to_track_quat('Z', 'Y').to_euler(); S.collection.objects.link(so)

# corpo no horizonte: iluminado pelo mesmo sol, então a fase sai certa. É luz somada ao céu: de dia, o lado escuro some no azul do ar
CORPO = []
if C['horizon_body'] != 'none':
    anel = C['horizon_body'] == 'ringed_planet'; dist = 1500.; R = 210. if anel else 300.; cen = Vector((dist * (.16 if not NOVO else vai(-.2, .2)), dist, dist * (.40 if anel else .36))); brilho = .055 * FORCA if VAC else .30
    def astro(o, nm):
        m, k, out = novo(nm); o.data.materials.append(m); CORPO.append(o)
        for a in ('shadow', 'diffuse', 'transmission'): setattr(o, 'visible_' + a, False)
        g = k('NewGeometry'); alto = k.mr(k('SeparateXYZ', i={0: k.vm('NORMALIZE', g.outputs['Position'])}).outputs[2], .06, .30, 0. if not VAC else 1., 1.); return k, out, g, alto
    bpy.ops.mesh.primitive_uv_sphere_add(segments=256, ring_count=128, radius=R, location=cen); o = bpy.context.object; o.rotation_euler = (math.radians(18), math.radians(-14), 0); bpy.ops.object.shade_smooth(); k, out, g, alto = astro(o, 'astro'); ob = k('TexCoord').outputs['Object']; p = k.vm('MULTIPLY', ob, (1 / R,) * 3)
    if anel: c = k.mix(k.mr(k.ruido(k('Mapping', i={0: p, 'Scale': (.25, .25, 7.)}).outputs[0], 1., 5.), .32, .68, 0., 1.), (.62, .47, .30, 1), (.98, .88, .70, 1)); nn = g.outputs['Normal']
    else:
        cr = k('TexVoronoi', feature='F1', i={'Vector': p, 'Scale': 5.}).outputs[0]; c = k.mix(k.mr(k.ruido(p, 1.7, 8.), .42, .60, 0., 1.), (.34, .33, .31, 1), (.86, .84, .80, 1)); c = k.mix(k.mr(cr, .22, .05, 0., .5), c, (1, 1, .97, 1))
        nn = k('Bump', i={'Strength': .7, 'Distance': 9., 'Height': k.m('ADD', k.mr(cr, .05, .20, 0., 1.), k.ruido(p, 9., 9.))}).outputs[0]
    luz = k.m('MULTIPLY', k.m('MAXIMUM', k.vm('DOT_PRODUCT', nn, tuple(SOL)), 0.), k.m('MULTIPLY', alto, brilho)); k.t.links.new(k('AddShader', i={0: k('BsdfTransparent').outputs[0], 1: k('Emission', i={0: c, 1: luz}).outputs[0]}).outputs[0], out.inputs[0])
    if anel:
        nr = 512; an = np.linspace(0, 2 * math.pi, nr, endpoint=False); vs = [(f * R * math.cos(a), f * R * math.sin(a), 0.) for a in an for f in (1.25, 2.25)]; ma_ = D.meshes.new('anel'); ma_.from_pydata(vs, [], [(2 * i, 2 * i + 1, (2 * i + 3) % (2 * nr), (2 * i + 2) % (2 * nr)) for i in range(nr)])
        o2 = D.objects.new('anel', ma_); o2.location = cen; o2.rotation_euler = o.rotation_euler; S.collection.objects.link(o2); k, out, g, alto = astro(o2, 'anel'); ra = k.m('DIVIDE', k.vm('LENGTH', k('TexCoord').outputs['Object']), R)
        op = k.m('MULTIPLY', k.mr(k('TexNoise', noise_dimensions='1D', i={'W': ra, 'Scale': 14., 'Detail': 6.}).outputs[0], .30, .62, .05, .85), k.m('MULTIPLY', k.mr(ra, 1.25, 1.33, 0., 1.), k.mr(ra, 2.12, 2.25, 1., 0.))); op = k.m('MULTIPLY', op, k.m('SUBTRACT', 1., k.m('MULTIPLY', k.mr(ra, 1.90, 1.92, 0., .9), k.mr(ra, 1.96, 1.98, 1., 0.))))
        dv = k.vm('SUBTRACT', g.outputs['Position'], tuple(cen)); al = k.vm('DOT_PRODUCT', dv, g.outputs['Incoming']); pe = k.m('SUBTRACT', k.vm('DOT_PRODUCT', dv, dv), k.m('MULTIPLY', al, al)); op = k.m('MULTIPLY', op, k.m('SUBTRACT', 1., k.m('MULTIPLY', k.m('LESS_THAN', al, 0.), k.m('LESS_THAN', pe, R * R))))   # some atrás do planeta
        asl = k.vm('DOT_PRODUCT', dv, tuple(SOL)); ps = k.m('SUBTRACT', k.vm('DOT_PRODUCT', dv, dv), k.m('MULTIPLY', asl, asl)); lit = k.m('SUBTRACT', 1., k.m('MULTIPLY', k.m('LESS_THAN', asl, 0.), k.m('LESS_THAN', ps, R * R)))                                                        # sombra do planeta no anel
        tr = k('BsdfTransparent', i={0: k('CombineColor', i={n: k.m('SUBTRACT', 1., k.m('MULTIPLY', op, .5)) for n in range(3)}).outputs[0]}).outputs[0]; k.t.links.new(k('AddShader', i={0: tr, 1: k('Emission', i={0: (.92, .82, .66, 1), 1: k.m('MULTIPLY', k.m('MULTIPLY', op, lit), k.m('MULTIPLY', alto, brilho * .75))}).outputs[0]}).outputs[0], out.inputs[0])

# ==================== CÂMERA ====================
Q = CAMERAS[C['camera_preset']]; cam = D.cameras.new('c'); co = D.objects.new('c', cam); S.collection.objects.link(co); S.camera = co
cam.lens = Q['lente']; cam.sensor_fit = 'VERTICAL'; cam.sensor_height = 36; cam.clip_end = 4000; cam.dof.use_dof = True; cam.dof.focus_distance = Q['foco']; cam.dof.aperture_fstop = Q['fstop']
def chao(x, y): return max(um(alt, x + a, y + b) for a in (-.4, 0, .4) for b in (0, .4)) if NOVO or not LAGO else um(alt, 0, 0)
Z0, Z1 = chao(.15, -.55), chao(.15, -.55 + Q['anda'])
def camera(e): co.location = (.15, -.55 + Q['anda'] * e, Z0 + (max(Z1, Z0) - Z0) * e + Q['alt'] + .05 * e); co.rotation_euler = (math.radians(Q['rx']), 0, math.radians(Q['rz']))
camera(0.)

# ==================== RENDER ====================
r = S.render; r.engine = 'CYCLES'; r.resolution_x, r.resolution_y = W, H; r.resolution_percentage = 100; cy = S.cycles; cy.device = 'CPU'; cy.samples = C['samples']; cy.seed = SEED; cy.use_adaptive_sampling = True; cy.adaptive_threshold = .02
cy.use_denoising = True; cy.denoiser = 'OPENIMAGEDENOISE'; cy.max_bounces = 6; cy.diffuse_bounces = 2; cy.glossy_bounces = 3; cy.transmission_bounces = 4; cy.transparent_max_bounces = 6; cy.caustics_reflective = False; cy.caustics_refractive = False; cy.sample_clamp_indirect = 6; r.use_persistent_data = True; r.compositor_device = 'CPU'
S.view_settings.view_transform = 'AgX'; S.view_settings.look = 'AgX - Medium High Contrast'; S.view_settings.exposure = .1
vl = S.view_layers[0]; vl.use_pass_mist = True; ms = wo.mist_settings; ms.start = 0; ms.depth = 1200; ms.falloff = 'LINEAR'
g = D.node_groups.new('bruma', 'CompositorNodeTree'); S.compositing_node_group = g; g.interface.new_socket('Image', in_out='OUTPUT', socket_type='NodeSocketColor'); k = N(g); rl = g.nodes.new('CompositorNodeRLayers'); fim = g.nodes.new('NodeGroupOutput'); im_ = rl.outputs['Image']
if not VAC:                                                    # bruma = 1 - exp(-distância/300), só no chão: mist - (1 - solo) tira o céu da conta sem serrilhar o horizonte
    d = k.m('MAXIMUM', k.m('SUBTRACT', rl.outputs['Mist'], k.m('SUBTRACT', 1., rl.outputs['solo'])), 0.); f = k.m('SUBTRACT', 1., k.m('EXPONENT', k.m('MULTIPLY', d, -1200 / BRUMA_M)))
    mx = g.nodes.new('ShaderNodeMix'); mx.data_type = 'RGBA'; g.links.new(f, mx.inputs[0]); g.links.new(im_, mx.inputs[6]); mx.inputs[7].default_value = q4(ATM, .85); im_ = mx.outputs[2]
g.links.new(im_, fim.inputs[0])
assert not [n for m in list(D.materials) + [wo] if m.node_tree for n in m.node_tree.nodes if 'Volume' in n.bl_idname], 'volume 3D é proibido neste template'

ASS = hashlib.md5(str((LISTA, CRAT)).encode() + Z.astype(np.float32).tobytes()).hexdigest()[:10]
print(f'CENA {C["nome"]} | assinatura {ASS} | {len(LISTA)} pedras | {len(CRAT)} crateras | montada em {time.time() - T0:.0f} s', flush=True)
if SO_MONTAR: sys.exit()
SAI = os.path.join(AQUI, 'saida', C['nome']); os.makedirs(SAI, exist_ok=True); S.render.use_file_extension = False
def grava(nome, fmt='PNG', bits='8'): r.image_settings.file_format = fmt; r.image_settings.color_depth = bits; r.filepath = os.path.join(SAI, nome); t = time.time(); bpy.ops.render.render(write_still=True); return time.time() - t
def cor_final(ent, sai):                                       # curva, saturação e vinheta do teste aprovado
    i = D.images.load(os.path.join(SAI, ent)); a = pixels(i).copy(); h, w = a.shape[:2]; c = np.interp(a[..., :3], [0, .22, .5, .8, 1], [0, .16, .52, .88, 1]); l = (c * (.299, .587, .114)).sum(-1, keepdims=True); c = l + (c - l) * 1.12
    y, x = np.mgrid[-1:1:h * 1j, -1:1:w * 1j]; c = np.clip(c * (1 - .30 * (x * x * .45 + y * y * .55)**1.5)[..., None], 0, 1); a[..., :3] = c; o = D.images.new('f', w, h); o.pixels.foreach_set(a.astype(np.float32).ravel()); o.filepath_raw = os.path.join(SAI, sai); o.file_format = 'PNG'; o.save(); D.images.remove(i); D.images.remove(o)

if CLIPE:
    n = int(round(C['clip_seconds'] * 15)); pasta = os.path.join(SAI, 'quadros'); shutil.rmtree(pasta, ignore_errors=True); os.makedirs(pasta); t = time.time()
    for q in range(n):
        camera(q / max(1, n - 1)); cy.seed = SEED + q
        for s, vel in zip(ANI, (.35, .8)): s.default_value = q / 15 * vel
        grava(f'quadros/{q:04d}.png'); cor_final(f'quadros/{q:04d}.png', f'quadros/{q:04d}.png'); print(f'quadro {q + 1}/{n}', flush=True)
    print(f'TEMPO {time.time() - t:.0f} s em {n} quadros')
    if shutil.which('ffmpeg'): subprocess.run(['ffmpeg', '-v', 'error', '-y', '-framerate', '15', '-i', pasta + '/%04d.png', '-c:v', 'libx264', '-crf', '14', '-pix_fmt', 'yuv420p', os.path.join(SAI, C['nome'] + '_15fps.mp4')], check=True)
    sys.exit()

t_img = grava('hd.png'); cor_final('hd.png', C['nome'] + '.png')
# céu limpo com sobra nas bordas
t = time.time(); esc = [o for o in S.objects if o.type == 'MESH' and o not in CORPO]; S.compositing_node_group = None; r.use_compositing = False
if VAC and not CORPO:                                          # vácuo sem astro: o céu é preto, não precisa de render
    o = D.images.new('preto', int(W * 1.25), int(H * 1.25)); o.filepath_raw = os.path.join(SAI, 'ceu.png'); o.file_format = 'PNG'; o.save(); cam.dof.use_dof = False
else:
    for o in esc: o.hide_render = True
    r.resolution_x, r.resolution_y = int(W * 1.25), int(H * 1.25); cam.sensor_height = 45; cam.dof.use_dof = False; cy.samples = 4; grava('ceu.png'); cam.sensor_height = 36; r.resolution_x, r.resolution_y = W, H
    for o in esc: o.hide_render = False
# Z-Depth: a mesma cena montada, sem desfoque nem mistura de borda (1 amostra no centro do pixel)
for o in CORPO: o.hide_render = True
cy.use_denoising = False; cy.use_adaptive_sampling = False; cy.samples = 1; cy.max_bounces = 0; cy.pixel_filter_type = 'BOX'; cy.filter_width = .01; cy.sample_clamp_indirect = 0; mo, k, out = novo('z')
k.t.links.new(k('Emission', i={0: k('CombineXYZ', i={0: k('CameraData').outputs['View Z Depth'], 1: k('ObjectInfo').outputs['Object Index'], 2: k('SeparateXYZ', i={0: k('NewGeometry').outputs['Position']}).outputs[2]}).outputs[0]}).outputs[0], out.inputs[0])
vl.material_override = mo; wo.node_tree.nodes.clear(); grava('z.exr', 'OPEN_EXR', '32'); a = pixels(img(os.path.join(SAI, 'z.exr'), 'Non-Color'))[::-1]; z = a[..., 0].copy()
np.savez_compressed(os.path.join(SAI, 'prof.npz'), z=z, agua=np.abs(a[..., 1] - 5) < .5, ceu=z <= 0, h=a[..., 2].copy())
json.dump(dict(z=co.location.z, x=co.location.x, y=co.location.y, rx=Q['rx'], rz=Q['rz'], lens=cam.lens, sensor=36), open(os.path.join(SAI, 'cam.json'), 'w'))
print(f'TEMPO {C["nome"]} {W}x{H} {C["samples"]} amostras | imagem {t_img:.0f} s | céu + Z-Depth {time.time() - t:.0f} s | total {time.time() - T0:.0f} s | Z de {z[z > 0].min():.1f} a {z.max():.0f} m')
