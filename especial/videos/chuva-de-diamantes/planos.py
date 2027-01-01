import sys;sys.path.insert(0,'../../ferramentas')
from tempo import *
# t0, modo, instante-chave dentro do plano (s)
S=lambda i:T[i]-.05
B=[(0,0,0),(w(0,'uma')-.1,1,0),(S(1),2,0),(w(1,'descobrir')-.1,28,0),(S(2),3,0),
(S(3),4,0),(w(3,'vento')-.15,5,0),(S(4),6,0),(w(4,'Metano',1),7,0),(w(4,'ele',1)-.1,8,0),
(S(5),9,0),(w(5,'Falta',1),10,0),(S(6),11,0),(S(7),12,0),(w(7,'aperto')-.2,13,w(7,'esmagar')),
(S(8),14,w(8,'quebra')),(S(9),15,0),(w(9,'Nunca'),16,0),(S(10),17,w(10,'esmagou')),(w(10,'Eles'),18,0),
(S(11),19,0),(w(11,'afundariam'),20,0),(w(11,'No',1),22,0),(w(11,'em')-.1,21,0),
(S(12),23,0),(w(12,'uma',1),24,0),(w(12,'Se'),25,w(12,'esmagada')),(S(13),26,0),(w(13,'mas'),27,0),(S(14),29,0)]
grava([(a,m,(k-a) if k else 0) for a,m,k in B])
