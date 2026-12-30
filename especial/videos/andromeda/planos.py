import sys;sys.path.insert(0,'../../ferramentas')
from tempo import *
# cada plano: começo e número do modo na cena.c (câmera, luz e céu de cada um ficam em prepara())
S=lambda i:T[i]-.05
G=[(0,1),(w(0,'Ela'),2),(S(1),3),(S(2),4),(w(2,'Parece'),5),(S(3),6),(S(4),7),(w(4,'Perto'),8),(S(5),9),(w(5,'estrelas')-.35,10),(S(6),11),(S(7),12),(w(7,'escuridao')-.15,13),
 (S(8),14),(w(8,'gente')-.3,15),(S(9),16),(w(9,'So',2),17),(S(10),18),(S(11),19),(w(11,'2025')-.2,20),(S(12),21),(w(12,'Ela'),22),(S(13),23),(S(14),25)]
grava(G)
