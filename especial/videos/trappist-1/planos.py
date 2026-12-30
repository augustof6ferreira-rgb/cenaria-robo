import sys;sys.path.insert(0,'../../ferramentas')
from tempo import *
# cada plano: começo e número do modo na cena.c (câmera, luz e enquadramento de cada um ficam em prepara())
S=lambda i:T[i]-.05
G=[(0,0),(S(1),1),(w(1,'A',0),2),(S(2),3),(w(2,'E',1),4),(S(3),5),(S(4),6),(w(4,'No',1),7),(S(5),8),(w(5,'Mesmo'),9),
 (S(6),10),(w(6,'Poucos'),11),(S(7),12),(w(7,'O',0),13),(S(8),14),(w(8,'De',1),15),(S(9),16),(w(9,'o',1),17),(w(9,'Ja'),18),
 (S(10),19),(w(10,'com',0),20),(w(10,'Com',1),21),(S(11),22),(w(11,'O',1),23),(S(12),24),(S(13),25),(S(14),26)]
grava(G)
