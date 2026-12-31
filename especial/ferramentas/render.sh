#!/usr/bin/env bash
# calcula a fatia $1 de $2 dos quadros do vídeo $VIDEO (cena.c recebe: largura altura quadro_inicial quadro_final passo planos.txt)
set -euo pipefail
[[ "$VIDEO" =~ ^[a-z0-9-]+$ ]]; cd "$(dirname "$0")/../videos/$VIDEO"; p=$1; n=$2
shopt -s nullglob; for f in *.jpg; do [ -f "$f" ] && ffmpeg -v error -y -i "$f" "${f%.jpg}.ppm"; done # mapas para a cena.c
if grep -q 'ferramentas/texturas\.h' cena.c; then for f in ../../texturas/*.jpg; do ffmpeg -v error -y -i "$f" "${f%.jpg}.ppm"; done; fi # só nas cenas que usam texturas.h
if grep -q 'ferramentas/malha\.h' cena.c; then for f in ../../modelos/*/*.jpg; do ffmpeg -v error -y -i "$f" "${f%.jpg}.ppm"; done; gunzip -kf ../../modelos/*/modelo.malha.gz; fi # sondas da NASA
gcc -O3 -march=native -ffast-math -fopenmp cena.c -o /tmp/esp -lm
total=$(awk '!/^#/{t=$2}END{print int(t*30)}' planos.txt)
a=$((total*p/n)); b=$((total*(p+1)/n)); mkdir -p /tmp/render; echo "quadros $a a $b de $total"
/tmp/esp 1080 1920 $a $b 1 planos.txt 2>/dev/null | ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s 1080x1920 -r 30 -i - -vf scale=out_color_matrix=bt709:out_range=tv -c:v libx264 -preset medium -crf 15 -pix_fmt yuv420p -color_primaries bt709 -color_trc bt709 -colorspace bt709 "/tmp/render/$(printf %02d $p).mp4"
[ "$(ffprobe -v error -count_packets -select_streams v -show_entries stream=nb_read_packets -of csv=p=0 /tmp/render/*.mp4 | tr -d ,)" = $((b-a)) ]
