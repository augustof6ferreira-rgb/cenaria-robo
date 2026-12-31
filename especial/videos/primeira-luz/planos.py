import sys;sys.path.insert(0,'../../ferramentas')
from tempo import *
# cada plano: começo e número do modo na cena.c (câmera, luz e assunto ficam em prepara())
S=lambda i:T[i]-.05
G=[(0,1),(w(0,'batendo')-.35,2),(S(1),3),(w(1,'cabem')-.15,4),(S(2),5),(S(3),6),(w(3,'Nao')-.05,7),(S(4),8),(w(4,'como')-.25,9),(S(5),10),(w(5,'380')-.05,11),(S(6),12),(w(6,'metade')-.35,13),(w(6,'Ai')-.05,14),
 (S(7),15),(w(7,'ceu')-.3,16),(S(8),17),(w(8,'gas')-.35,18),(S(9),19),(w(9,'Ela')-.05,20),(S(10),21),(w(10,'espaco')-.35,22),(S(11),23),(w(11,'desconfiam')-.25,24),(w(11,'Eles')-.05,25),
 (S(12),26),(w(12,'Dali')-.05,27),(w(12,'galaxias')-.45,28),(w(12,'uma',1)-.25,29),(S(13),30),(w(13,'quando')-.2,32),(S(14),31)]
grava(G)
