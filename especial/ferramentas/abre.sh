#!/usr/bin/env bash
# abre só os arquivos que a cena.c usa (texturas, modelos, relevo, céu e mapas). Rode de dentro da pasta do vídeo: bash ../../ferramentas/abre.sh
# O render.sh chama sozinho; à mão, só antes da prova local.
set -euo pipefail; shopt -s nullglob; B=../../; usa(){ grep -q "ferramentas/$1\.h" cena.c; }
c(){ for f in "$@"; do [ -f "$f" ] || continue; [ "${f%.jpg}.ppm" -nt "$f" ] || ffmpeg -v error -y -i "$f" "${f%.jpg}.ppm"; done; }
g(){ for f in "$@"; do [ "${f%.gz}" -nt "$f" ] || gunzip -kf "$f"; done; }
c *.jpg # mapas da própria pasta
fontes=cena.c; usa relevo && fontes="cena.c ${B}ferramentas/relevo.h"
if usa texturas; then for f in ${B}texturas/*.jpg; do n=$(basename "$f" .jpg); n=${n%_cor}; n=${n%_rel}; if grep -qF "$n" $fontes; then c "$f"; fi; done; fi
fm=$(cat cena.c; usa vivo && grep -q 'vg_mata(' cena.c && grep 'VG_N\[\]=' ${B}ferramentas/vivo.h; usa vivo && grep -q 'vg_recife(' cena.c && grep 'VG_R\[\]=' ${B}ferramentas/vivo.h; usa cidade && cat ${B}ferramentas/cidade.h; true) # mata, recife e cidade prontos escolhem os próprios modelos
if usa malha; then for d in ${B}modelos/*/; do n=$(basename "$d"); if grep -qF "\"$n\"" <<<"$fm"; then c "$d"*.jpg; g "$d"*.gz; fi; done; fi
if usa relevo; then for f in ${B}relevo/*.rl.gz; do n=$(basename "$f" .rl.gz); if grep -qF "\"$n\"" cena.c; then g "$f"; c ${B}relevo/"$n"_cor.jpg; fi; done; fi
if usa ceu; then c ${B}ceu/*.jpg; fi
if usa planeta; then c ${B}mapas/*.jpg; fi
