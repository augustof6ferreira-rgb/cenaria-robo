#!/usr/bin/env python3
"""busca_modelo.py: acha modelo 3D pronto, grátis e com licença livre (CC BY ou CC0), para nenhum elemento novo destoar do cenário.
1) python3 busca_modelo.py "lighthouse"                  -> /tmp/busca.jpg (miniaturas) e a lista com código, triângulos, autor e licença. Procure em inglês.
2) python3 busca_modelo.py --baixa CODIGO saida.glb       -> baixa e confere a licença de novo
3) python3 malha.py saida.glb nome --metros 12 --eixo y ... e, se a frente não estiver em +z, python3 vira.py nome -x +y
4) acrescente autor, obra, url e licença em modelos/creditos.json
Fonte: busca do Sketchfab + acervo Objaverse (Hugging Face). Antes do Sketchfab, veja a NASA (github.com/nasa/NASA-3D-Resources) e o Poly Haven (api.polyhaven.com).
O --baixa também recusa cópia suspeita: arquivo com a marca de modelo extraído de aplicativo ou jogo, licença diferente gravada dentro dele, ou conta que republica modelo dos outros. Se a mesma peça aparece com dois autores, não use.
Recuse: modelo de jogo, filme ou personagem; quem escreve NoAI; figura ou logotipo que não dê para apagar com --limpa."""
import sys, os, io, re, json, gzip, struct, urllib.request, urllib.parse, concurrent.futures as cf
H = {'User-Agent': 'cenaria-robo'}; pega = lambda u: urllib.request.urlopen(urllib.request.Request(u, headers=H), timeout=280).read(); BASE = 'https://huggingface.co/datasets/allenai/objaverse/resolve/main/'; IDX = '/tmp/objaverse-paths.json.gz'
if not os.path.exists(IDX): open(IDX, 'wb').write(pega(BASE + 'object-paths.json.gz'))
P = json.load(gzip.open(IDX)); FORA = re.compile(r'jurassic|star ?wars|marvel|disney|pokemon|fortnite|minecraft|cartoon|low.?poly|stylized|voxel|\bjwe\b', re.I); NOAI = re.compile(r'no.?ai\b|generative', re.I); REPUBLICA = ('LasquetiSpice', 'Chistodrako', 'AbhinavRaj50', 'GremorySaiyan', 'noyou', 'Asim3d'); COPIA = re.compile(r'^skeletal\.\d|^geo\.\d|NPC|_MOB_|^CH_|^SK_|^SM_Env|\bunreal\b|ripped', re.I)
if sys.argv[1] == '--baixa':
    k = [x for x in P if x.startswith(sys.argv[2])]; assert len(k) == 1, 'código não achado ou repetido'; m = json.loads(pega('https://api.sketchfab.com/v3/models/' + k[0])); l = m['license']['label']; t = (m['description'] or '') + ' ' + ' '.join(x['name'] for x in m['tags'])
    assert l in ('CC Attribution', 'CC0 Public Domain'), 'licença não serve: ' + l; assert not NOAI.search(t), 'o autor não quer uso com IA: escolha outro'
    assert not any(x in m['user']['displayName'] for x in REPUBLICA), 'conta que republica modelo dos outros: escolha outro'
    b = pega(BASE + P[k[0]]); j = json.loads(b[20:20 + struct.unpack('<I', b[12:16])[0]]); li = j.get('asset', {}).get('extras', {}).get('license', 'CC-BY'); nomes = [x.get('name', '') for c in ('nodes', 'materials', 'meshes') for x in j.get(c, [])]
    assert 'NC' not in li and 'ND' not in li and '-SA' not in li, 'dentro do arquivo a licença é outra: ' + li; r = [x for x in nomes if COPIA.search(x)]; assert not r, 'parece copiado de jogo ou aplicativo (%s): escolha outro' % r[0]
    open(sys.argv[3], 'wb').write(b); print(json.dumps({'autor': m['user']['displayName'], 'obra': m['name'], 'url': m['viewerUrl'], 'licenca': 'CC BY 4.0' if 'Attribution' in l else 'CC0'}, ensure_ascii=False)); print((m['description'] or '')[:500]); sys.exit()
V = {}
for lic in ('by', 'cc0'):
    u = 'https://api.sketchfab.com/v3/search?' + urllib.parse.urlencode(dict(type='models', q=sys.argv[1], downloadable='true', license=lic, sort_by='-likeCount', count=24))
    for _ in range(6):
        try: r = json.loads(pega(u))
        except Exception: break
        for m in r['results']:
            if m['uid'] in P and m['faceCount'] > 1500 and not any(x in m['user']['displayName'] for x in REPUBLICA) and not FORA.search(m['name'] + ' ' + ' '.join(x['name'] for x in m.get('tags', []))): V[m['uid']] = (m, lic)
        u = r.get('next')
        if not u: break
L = list(V.items())[:42]
from PIL import Image, ImageDraw
def mini(x):
    try: return Image.open(io.BytesIO(pega(max(x[1][0]['thumbnails']['images'], key=lambda i: i['width'] if i['width'] <= 800 else 0)['url']))).convert('RGB').resize((300, 190))
    except Exception: return Image.new('RGB', (300, 190))
S = Image.new('RGB', (2100, 190 * ((len(L) + 6) // 7 or 1))); d = ImageDraw.Draw(S)
for i, im in enumerate(cf.ThreadPoolExecutor(8).map(mini, L)): x, y = i % 7 * 300, i // 7 * 190; S.paste(im, (x, y)); d.rectangle((x, y, x + 90, y + 12), fill=(0, 0, 0)); d.text((x + 2, y), L[i][0][:10], fill=(255, 255, 0))
S.save('/tmp/busca.jpg', quality=85)
for k, (m, lic) in L: print(k[:10], '|', m['name'][:50], '|', m['faceCount'] // 1000, 'mil triângulos |', 'anima |' if m['animationCount'] else '|', m['user']['displayName'], '|', lic)
print(len(L), 'achados; miniaturas em /tmp/busca.jpg')
