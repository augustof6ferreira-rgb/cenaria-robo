#!/usr/bin/env bash
# Estoque HD: pede ao Cenaria os clipes do estoque abaixo de 1080p (com links assinados de 6 h), amplia na GPU
# grátis do Kaggle (kaggle/ampliar.py) e devolve as versões 1080x1920 ao Drive pelo site (a original sai de uso).
# Segredo necessário: só ROBO_TOKEN. A chave do Kaggle fica no Cloudflare (o site faz a ponte).
set -euo pipefail
SITE="${SITE:-https://cenariavideos.com}"
PONTE="$SITE/api/robo/kaggle/kernels"
SLUG=cenaria-hd
N="${N:-40}"
TRAB=/tmp/hd; rm -rf "$TRAB"; mkdir -p "$TRAB/saida"

echo "== 1) clipes do estoque abaixo de 1080p"
curl -sS --fail "$SITE/api/robo/estoque-hd?n=$N" -H "x-robo: $ROBO_TOKEN" -o "$TRAB/lista.json"
total=$(python3 -c 'import json,sys; print(json.load(open(sys.argv[1]))["total"])' "$TRAB/lista.json")
echo "  $total clipe(s) na fila"
[ "$total" -gt 0 ] || { echo "Nada para ampliar."; exit 0; }

echo "== 2) montando o código do Kaggle"
python3 - "$TRAB/lista.json" "$(dirname "$0")/ampliar.py" > "$TRAB/kernel.py" <<'PY'
import json, sys
print('CLIPES_HD = ' + json.dumps(json.load(open(sys.argv[1]))['clipes'], ensure_ascii=False))
print(open(sys.argv[2]).read())
PY

echo "== 3) disparando a GPU do Kaggle (pela ponte do Cenaria)"
python3 -c 'import json,sys; print(json.dumps({"titulo":"cenaria-hd","codigo":open(sys.argv[1]).read()}))' "$TRAB/kernel.py" > "$TRAB/push.json"
resp=$(curl -sS -X POST "$PONTE/push?slug=$SLUG" -H "x-robo: $ROBO_TOKEN" -H 'content-type: application/json' --data-binary @"$TRAB/push.json")
echo "  resposta: ${resp:0:300}"
echo "$resp" | python3 -c 'import json,sys; d=json.load(sys.stdin); sys.exit(1 if (d.get("hasError") or d.get("erro") or d.get("code",200)>=400) else 0)' || { echo "PUSH FALHOU"; exit 1; }

inicio=$(date +%s); st="?"
while true; do
  sleep 60
  st=$(curl -sS "$PONTE/status?slug=$SLUG" -H "x-robo: $ROBO_TOKEN" | python3 -c 'import json,sys; d=json.load(sys.stdin); print(d.get("status") or d)' 2>&1 || echo "?")
  echo "  $(( ($(date +%s)-inicio)/60 )) min: $st"
  case "$st" in *omplete*|*OMPLETE*|*rror*|*RROR*|*ancel*|*ANCEL*) break ;; esac
  [ $(( $(date +%s)-inicio )) -gt 13200 ] && { echo "  passou de 3h40, parando de esperar"; break; }
done

echo "== 4) baixando o resultado"
curl -sS "$PONTE/output?slug=$SLUG" -H "x-robo: $ROBO_TOKEN" > "$TRAB/output.json"
python3 - "$TRAB/output.json" "$TRAB/saida" <<'PY'
import json, sys, urllib.request, os
d = json.load(open(sys.argv[1])); dest = sys.argv[2]
for f in d.get('files', []):
    nome = os.path.basename(f.get('fileName') or f.get('name') or '')
    if nome.endswith('.mp4') or nome == 'relatorio.json':
        urllib.request.urlretrieve(f['url'], os.path.join(dest, nome))
log = d.get('log') or ''
open(os.path.join(dest, 'kaggle.log'), 'w').write(log if isinstance(log, str) else json.dumps(log))
PY
[ -f "$TRAB/saida/relatorio.json" ] || { echo "Kaggle não devolveu relatório (status: $st)"; tail -c 3000 "$TRAB/saida/kaggle.log" || true; exit 1; }
cat "$TRAB/saida/relatorio.json" | head -c 3000; echo

echo "== 5) devolvendo as versões 1080p ao Drive"
ok=0; falha=0
while IFS=$'\t' read -r id tema nome arquivo; do
  f="$TRAB/saida/$arquivo"
  [ -s "$f" ] || { echo "  falta $arquivo"; falha=$((falha+1)); continue; }
  # confere antes de enviar: precisa ser 1080x1920 e ter vídeo
  dim=$(ffprobe -v error -select_streams v:0 -show_entries stream=width,height -of csv=p=0 "$f" || true)
  [ "$dim" = "1080,1920" ] || { echo "  $arquivo com tamanho errado ($dim)"; falha=$((falha+1)); continue; }
  q=$(python3 -c 'import urllib.parse,sys; print(urllib.parse.urlencode({"tema":sys.argv[1],"nome":sys.argv[2],"origem":sys.argv[3]}))' "$tema" "$arquivo" "$id")
  if curl -sS --fail -X POST "$SITE/api/robo/estoque-hd?$q" -H "x-robo: $ROBO_TOKEN" -H 'content-type: video/mp4' --data-binary @"$f" > /dev/null; then
    ok=$((ok+1)); echo "  enviado $arquivo"
  else
    falha=$((falha+1)); echo "  ERRO ao enviar $arquivo"
  fi
done < <(python3 -c 'import json,sys
for c in json.load(open(sys.argv[1]))["clipes"]: print("\t".join([c["id"],c["tema"],c["nome"],c["arquivo"]]))' "$TRAB/saida/relatorio.json")
echo "RESUMO: $ok enviados em 1080p, $falha com problema"
mkdir -p /tmp/hd-resumo; cp "$TRAB/saida/relatorio.json" /tmp/hd-resumo/
echo "{\"enviados\": $ok, \"falhas\": $falha}" > /tmp/hd-resumo/resumo.json
