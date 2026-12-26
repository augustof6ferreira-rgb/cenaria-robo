#!/usr/bin/env bash
# junta as partes do render em /tmp/partes, monta o vídeo $VIDEO e entrega no cofre do site com o id de video.json
set -euo pipefail
[[ "$VIDEO" =~ ^[a-z0-9-]+$ ]]; f="$(cd "$(dirname "$0")" && pwd)"; d="$f/../videos/$VIDEO"; mkdir -p /tmp/final ~/.fonts "$d/voz"
python3 -c "from fontTools.ttLib import TTFont;f=TTFont('$f/exo2-800.woff2');f.flavor=None;f.save('$HOME/.fonts/Exo2-ExtraBold.ttf')"; fc-cache -f
fc-list | grep -q "Exo 2"; fc-list | grep -q "Inter"
for a in "$d"/falas/*.opus; do ffmpeg -v error -y -i "$a" -ac 1 -ar 24000 "$d/voz/$(basename "${a%.opus}").wav"; done
for p in $(ls /tmp/partes/*.mp4 | sort); do echo "file '$p'"; done > /tmp/l.txt
ffmpeg -v error -y -f concat -safe 0 -i /tmp/l.txt -c copy /tmp/bruto.mp4
python3 "$f/som.py" "$d"
python3 "$f/montar.py" "$d" /tmp/bruto.mp4 "/tmp/final/$VIDEO.mp4"
python3 "$f/conferir.py" "$d" "/tmp/final/$VIDEO.mp4"
id=$(python3 -c "import json;print(json.load(open('$d/video.json'))['id'])")
curl -sS --fail-with-body --retry 3 -X PUT -H "x-robo: $ROBO_TOKEN" -H "content-type: video/mp4" --data-binary "@/tmp/final/$VIDEO.mp4" "https://cenariavideos.com/api/robo/especial?id=$id"; echo
