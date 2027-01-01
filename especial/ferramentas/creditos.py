#!/usr/bin/env python3
"""creditos.py: escreve a linha de crédito dos modelos 3D que um vídeo usa. uso: python3 creditos.py videos/<slug>   -> cole a linha no fim da descrição, na agenda.json
Modelo que não está em modelos/creditos.json e não é do Poly Haven nem do MakeHuman (CC0) aparece como aviso: descubra o autor antes de publicar."""
import sys, os, re, json
aqui = os.path.dirname(os.path.abspath(__file__)); pasta = sys.argv[1] if os.path.isdir(sys.argv[1]) else os.path.join(aqui, '..', sys.argv[1]); C = json.load(open(os.path.join(aqui, '../modelos/creditos.json'))); t = open(os.path.join(pasta, 'cena.c')).read()
if 'vg_recife(' in t: t += next(l for l in open(os.path.join(aqui, 'vivo.h')) if 'VG_R[]=' in l)
if 'cd_abre(' in t: t += open(os.path.join(aqui, 'cidade.h')).read()
LIVRE = set('arbusto arbusto-2 arbusto-3 arvore arvore-baixa arvore-copa arvore-grande calateia dente-de-leao galhos grama grama-2 mato moita pachira pedra pedra-musgo pinheiro poste poste-energia raizes rocha-lunar-1 rocha-lunar-2 rocha-lunar-3 rochedo rochedo-2 samambaia samambaia-2 toco trevo tronco-caido urtiga homem-olhando homem-andando homem-sentado mulher-andando mulher-apontando'.split())
usa = [n for n in sorted(os.listdir(os.path.join(aqui, '../modelos'))) if f'"{n}"' in t]; falta = [n for n in usa if n not in C and n not in LIVRE and '.' not in n]
by = list(dict.fromkeys(C[n]['autor'] for n in usa if n in C and C[n]['autor'] != 'NASA')); nasa = any(C.get(n, {}).get('autor') == 'NASA' for n in usa)
if by: print('Modelos 3D adaptados de: ' + ', '.join(by) + ' (Sketchfab, CC BY 4.0).')
if nasa: print('Modelos 3D: NASA.')
if not by and not nasa: print('(nenhum crédito de modelo)')
if falta: print('AVISO, sem autor registrado:', ', '.join(falta)); sys.exit(1)
