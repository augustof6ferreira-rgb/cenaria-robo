# Teste de animação (fal): 3 cenas de 06/12 em Seedance e em Veo 3.1 Fast, vertical 9:16. Custo ~R$ 12.
import base64, json, os, time, urllib.parse, urllib.request
SITE = 'https://cenaria.cenaria-z2.workers.dev'
TOK = os.environ['ROBO_TOKEN']
H = {'x-robo': TOK, 'user-agent': 'curl/8.5.0'}
DREAM = 'dark dreamcore cinematic film still, liminal and eerie atmosphere, muted cold teal and deep blue palette with faint amber light, thin fog and volumetric haze, deep black shadows, soft focus, 35mm film grain look, photorealistic'
RETRO = '1970s and early 1980s fantasy film still shot on Ektachrome slide film, practical effects and handmade miniature sets, rich saturated colors: deep electric cobalt blue night, emerald green, warm magenta and orange sunset glow, polished metal and wet surfaces with bright specular highlights and shine, glossy reflections, high contrast with deep inky shadows, nostalgic and dreamlike, subtle film grain, photographic, vertical composition, no text'
CLIMA = {DREAM: 'Dark dreamcore cinematic look, liminal and eerie, drifting fog, soft blur, film grain.',
         RETRO: 'Nostalgic 1970s fantasy film look, Ektachrome colors, saturated cobalt blue and emerald green, polished metal glinting, gentle film grain.'}
CENAS = [('1000-a-luz-de-sao-jose', 18, DREAM), ('1800-gofast-florida', 5, RETRO), ('1800-gofast-florida', 15, RETRO)]
def post(path, corpo):
    rq = urllib.request.Request(SITE + path, data=json.dumps(corpo).encode(), headers={**H, 'content-type': 'application/json'})
    try: return json.load(urllib.request.urlopen(rq, timeout=120))
    except urllib.error.HTTPError as e: return {'erro': f'{e.code} {e.read()[:300]}'}
os.makedirs('/tmp/ltx', exist_ok=True)
fila = []
for nome, n, est in CENAS:
    c = json.load(open(f'pautas/2026-12-06/{nome}.json'))['roteiro']['cenas'][n - 1]
    tag = f'{nome[:4]}-cena{n}'
    q = urllib.parse.urlencode({'prompt': f"{c['visual']}, {est}", 'w': 1080, 'h': 1920, 'seed': 7})
    img = urllib.request.urlopen(urllib.request.Request(f'{SITE}/api/imagem?{q}', headers=H), timeout=180).read()
    open(f'/tmp/ltx/{tag}.jpg', 'wb').write(img)
    prompt = f"{c['acao'] or c['visual']}. Slow steady camera, constant smooth natural motion from the first to the last frame, no people appearing, nothing morphing. {CLIMA[est]}"
    for modelo in ('seedance', 'veo'):
        r = post('/api/robo/teste-ltx', {'modelo': modelo, 'prompt': prompt, 'imagem': 'data:image/jpeg;base64,' + base64.b64encode(img).decode()})
        print('enviado' if 'status_url' in r else 'ERRO envio', tag, modelo, r.get('erro', ''))
        if 'status_url' in r: fila.append((tag, modelo, r))
fim = time.time() + 1500
while fila and time.time() < fim:
    time.sleep(20)
    for item in list(fila):
        tag, modelo, r = item
        s = post('/api/robo/teste-ltx', {'acao': 'resultado', **r})
        if s.get('status') == 'COMPLETED':
            fila.remove(item)
            if s.get('video'):
                open(f'/tmp/ltx/{tag}-{modelo}.mp4', 'wb').write(urllib.request.urlopen(urllib.request.Request(s['video'], headers={'user-agent': 'curl/8.5.0'}), timeout=180).read())
                print('ok', tag, modelo)
            else: print('ERRO resultado', tag, modelo, s.get('erro'))
        elif s.get('erro'): print('ERRO status', tag, modelo, s['erro']); fila.remove(item)
for tag, modelo, _ in fila: print('TEMPO ESGOTADO', tag, modelo)
