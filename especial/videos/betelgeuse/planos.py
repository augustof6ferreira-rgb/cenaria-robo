import sys;sys.path.insert(0,'../../ferramentas')
from tempo import *
# t0, modo, instante-chave dentro do plano (s)
S=lambda i:T[i]-.05
B=[(0,0,0),(w(0,'explosão')-.15,1,0),(w(0,'Ela'),2,0),(S(1),3,0),
(S(2),4,w(2,'engoliria')),(w(2,'Uma'),5,0),(S(3),6,w(3,'desabar')),(w(3,'Essa'),7,w(3,'volta')),
(S(4),8,0),(w(4,'onda')-.15,9,0),(S(5),10,0),(w(5,'Os'),11,0),(w(5,'chegam'),12,0),
(S(6),13,0),(w(6,'Só'),14,w(6,'alarme')),(S(7),15,w(7,'acende')),(w(7,'Em'),16,0),(w(7,'aquele'),17,0),
(S(8),18,0),(w(8,'De',1),19,0),(S(9),20,0),(w(9,'Não'),21,0),(S(10),22,0),(S(11),23,0),
(S(12),24,w(12,'sumir')),(w(12,'No'),25,0),(S(13),26,0),(S(14),27,0)]
grava([(a,m,(k-a) if k else 0) for a,m,k in B])
