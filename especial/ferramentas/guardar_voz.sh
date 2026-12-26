#!/usr/bin/env bash
# guarda voz/*.wav (fora do git) como falas/*.opus, que é o que a etapa "montar" usa. uso: guardar_voz.sh <pasta do vídeo>
set -euo pipefail; cd "$1"; mkdir -p falas; rm -f falas/*.opus
for a in voz/*.wav; do ffmpeg -v error -y -i "$a" -c:a libopus -b:a 64k "falas/$(basename "${a%.wav}").opus"; done; du -sh falas
