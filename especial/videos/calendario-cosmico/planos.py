import sys;sys.path.insert(0,'../../ferramentas')
from tempo import *
# cada plano: começo e número do modo na cena.c (câmera, luz e assunto de cada um ficam em prepara())
S=lambda i:T[i]-.05
G=[(0,1),(w(0,'Nesse'),2),(S(1),3),(S(2),4),(w(2,'Depois'),5),(S(3),6),(S(4),7),(w(4,'Passa'),8),(S(5),9),(w(5,'So',1),10),(S(6),11),(S(7),12),(w(7,'microbios')-.1,13),(w(7,'assim')-.3,14),
 (S(8),15),(S(9),16),(w(9,'Eles'),17),(S(10),18),(S(11),19),(w(11,'So')-.1,20),(S(12),21),(w(12,'Faltando',1),22),(S(13),23),(w(13,'sua')-.35,24),(S(14),25),(w(14,'Em'),26)]
grava(G)
t0=[g[0] for g in G if g[1]==8][0]
with open('planos.txt','a') as f: f.write('# meses %.3f %.3f %.3f\n'%(w(4,'fevereiro')-.35-t0,w(4,'maio')-.35-t0,w(4,'agosto')-.35-t0)) # a câmera chega no mês junto com a palavra
