# Teste do LTX Video (fal): 6 cenas dos roteiros de amanhã -> clipes para o dono avaliar. Custo ~US$ 0,12.
import base64, json, os, sys, urllib.parse, urllib.request
SITE = 'https://cenaria.cenaria-z2.workers.dev'
TOK = os.environ['ROBO_TOKEN']
DREAM = 'dark dreamcore cinematic film still, liminal and eerie atmosphere, muted cold teal and deep blue palette with faint amber light, thin fog and volumetric haze, deep black shadows, soft focus, 35mm film grain look, photorealistic'
FANT = 'lost 1980s dark fantasy film still, practical effects and handmade miniature sets, matte painting backdrop, epic and ominous, deep purple and midnight blue palette with glowing orange lava and lightning as contrast, volumetric fog, giant scale, VHS look, soft focus, heavy film grain, no text'
CLIMA = {DREAM: 'Dark dreamcore cinematic look, liminal and eerie, drifting fog, soft blur, film grain.',
         FANT: '1980s dark fantasy film look, handmade miniature set, deep purple and midnight blue with glowing lava and lightning, drifting fog, VHS grain.'}
GENTE = 'person, people, human, man, woman, character, figure, silhouette, crowd, face, body, creature'
CENAS = [('1000-a-luz-de-sao-jose', 1, DREAM), ('1000-a-luz-de-sao-jose', 18, DREAM), ('1000-a-luz-de-sao-jose', 24, DREAM),
         ('1800-gofast-florida', 5, FANT), ('1800-gofast-florida', 15, FANT), ('1800-gofast-florida', 23, FANT)]
os.makedirs('/tmp/ltx', exist_ok=True)
for nome, n, est in CENAS:
    c = json.load(open(f'pautas/2026-12-06/{nome}.json'))['roteiro']['cenas'][n - 1]
    tag = f'{nome[:4]}-cena{n}'
    try:
        q = urllib.parse.urlencode({'prompt': f"{c['visual']}, {est}", 'w': 1080, 'h': 1920, 'seed': 7})
        img = urllib.request.urlopen(urllib.request.Request(f'{SITE}/api/imagem?{q}', headers={'x-robo': TOK, 'user-agent': 'curl/8.5.0'}), timeout=180).read()
        open(f'/tmp/ltx/{tag}.jpg', 'wb').write(img)
        prompt = f"{c['acao'] or c['visual']}. slow steady camera, constant smooth motion from the first to the last frame. {CLIMA[est]}"
        corpo = json.dumps({'prompt': prompt, 'imagem': 'data:image/jpeg;base64,' + base64.b64encode(img).decode(), 'seed': 42,
                            'negativo': GENTE if not c.get('personagens') and n != 24 else 'crowd, many people, extra figures'}).encode()
        r = json.load(urllib.request.urlopen(urllib.request.Request(f'{SITE}/api/robo/teste-ltx', data=corpo,
            headers={'x-robo': TOK, 'content-type': 'application/json', 'user-agent': 'curl/8.5.0'}), timeout=200))
        open(f'/tmp/ltx/{tag}.mp4', 'wb').write(urllib.request.urlopen(urllib.request.Request(r['video'], headers={'user-agent': 'curl/8.5.0'}), timeout=120).read())
        print('ok', tag, '|', c['narracao'])
    except urllib.error.HTTPError as e:
        print('ERRO', tag, e.code, e.read()[:300])
    except Exception as e:
        print('ERRO', tag, e)
