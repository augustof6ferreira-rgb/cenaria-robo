#!/usr/bin/env python3
"""plano_camera.py: confere o jogo de câmera de um vídeo ANTES do render. uso: python3 ferramentas/plano_camera.py videos/<slug>
Lê cena.c (cada "case N:" é um plano) e diz o que falta. FALTA = corrija antes do render. DICA = decida, não é obrigatório.
Movimento feito à mão (cm_faz com números próprios) vale, desde que tenha o nome no comentário do plano: /* CAMERA: voo, porque a fala entra no lugar */"""
import re, sys, os
d = sys.argv[1]; s = open(os.path.join(d, 'cena.c')).read()
NOME = dict(aproxima='aproxima', revela='revela', lateral='lateral', grua='grua', orbita='órbita', vertigem='vertigem', troca_foco='troca de foco', chicote='chicote', inclina='inclina', voo='voo')
ALIAS = {'orbita': 'órbita', 'troca': 'troca de foco', 'foco': 'troca de foco'}; FORTE = {'troca de foco', 'vertigem', 'chicote'}
partes = re.split(r'\bcase\s+([\w]+)\s*:', s); planos = []
for i in range(1, len(partes) - 1, 2):
    b = partes[i + 1]; m = [NOME[x] for x in re.findall(r'\bcm_(\w+?)\(', b) if x in NOME]
    for x in re.findall(r'/\*\s*CAMERA:(.*?)\*/', b, re.S): m += [n for n in set(NOME.values()) if n.split()[0] in x.lower()] + [v for k, v in ALIAS.items() if k in x.lower()]
    if m or 'cm_' in b or 'CAMERA:' in b: planos.append((partes[i], list(dict.fromkeys(m))))
if not planos: planos = [('?', [NOME[x] for x in re.findall(r'\bcm_(\w+?)\(', s) if x in NOME])]
usados = {}; falta = []; dica = []
for _, m in planos:
    for x in m: usados[x] = usados.get(x, 0) + 1
print('planos com câmera:', len(planos), '·', ', '.join(f'{k} {v}' for k, v in sorted(usados.items(), key=lambda x: -x[1])) or 'nenhum movimento com nome')
if len(usados) < 5: falta.append(f'só {len(usados)} movimentos diferentes; use pelo menos 5 dos 10')
if not FORTE & set(usados): falta.append('nenhum momento marcante: ponha 1 troca de foco, vertigem ou chicote na hora mais forte')
if sum(usados.get(x, 0) for x in ('vertigem', 'chicote')) > 2: falta.append('vertigem e chicote demais: cansa; no máximo 1 de cada')
rep = [f'{planos[i][0]} e {planos[i + 1][0]} ({planos[i][1][0]})' for i in range(len(planos) - 1) if planos[i][1] and planos[i + 1][1] and planos[i][1][0] == planos[i + 1][1][0]]
if rep: falta.append('mesmo movimento em planos seguidos: ' + ', '.join(rep))
if usados and max(usados.values()) > .4 * len(planos) and len(planos) > 5: falta.append('um movimento domina: ' + max(usados, key=usados.get))
sem = [n for n, m in planos if not m]
if sem: dica.append('planos sem nome de movimento (escreva /* CAMERA: nome, motivo */): ' + ', '.join(sem))
if 'nt_movimento(' not in s: falta.append('sem borrão de movimento (nt_movimento)')
if 'mt_foco(' not in s: dica.append('sem foco de cinema: só faz sentido se nenhum plano tem objeto ou chão de perto')
if not re.search(r'\ble_peso\(', s): falta.append('câmera sem peso: troque o e dos movimentos por le_peso(e, .25, .40)')
if 'rt_tempo(' not in s: dica.append('sem câmera lenta: cabe no momento mais forte? (rt_tempo)')
fil = set(re.findall(r'\b(LE_(?!H\b)[A-Z]{3,}|MT_COR_[A-Z]+|FG_COR_NOITE)\b', s)) - {'LE_PESO'}
if not any(f.startswith('LE_') for f in fil): dica.append('só filtros antigos; veja os LE_ em lente.h')
if len(fil) > 4: dica.append(f'{len(fil)} filtros: escolha 1 dominante e no máximo 3')
if not re.search(r'\ble_(poeira|clarao|halo|prisma|maquete)\(', s): dica.append('nenhum efeito de lente (lente.h)')
for x in falta: print('FALTA:', x)
for x in dica: print('DICA:', x)
print('CÂMERA OK' if not falta else f'{len(falta)} coisa(s) para corrigir'); sys.exit(1 if falta else 0)
