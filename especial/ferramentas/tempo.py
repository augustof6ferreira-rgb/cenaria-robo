"""Ajuda para o planos.py de cada vídeo: T[i] = início da fala i; w(i,'pal',k) = instante em que a palavra é dita; grava(P) escreve planos.txt."""
import json,re,unicodedata
J=json.load(open('tempo.json'));T,fim,PAL=J['T'],J['fim'],J['palavras']
_n=lambda t:re.sub(r'[^a-z0-9]','',unicodedata.normalize('NFD',t.lower()).encode('ascii','ignore').decode())
def w(i,pal,k=0): return [a for a in PAL[i] if _n(a[0]).startswith(_n(pal))][k][1]-.12
def grava(P):
    P[0]=(0,)+tuple(P[0][1:]);
    with open('planos.txt','w') as f:
        f.write('# t0 t1 modo + parametros da cena.c\n')
        for k,p in enumerate(P): f.write(' '.join(f'{x:.4f}' for x in (p[0],P[k+1][0] if k+1<len(P) else fim)+tuple(p[1:]))+'\n')
    J['planos']=[p[0] for p in P];json.dump(J,open('tempo.json','w'),ensure_ascii=False);print(f'{fim:.1f} s,',len(P),'planos:',[round(p[0],1) for p in P])
