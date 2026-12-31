import sys;sys.path.insert(0,'../../ferramentas')
from tempo import *
# cada plano: começo e número do modo na cena.c (câmera, luz e assunto de cada um ficam em prepara())
S=lambda i:T[i]-.05
grava([(0,1),(w(0,'quanto')-.25,2),(S(1),3),(w(1,'descobrir'),4),(S(2),5),(S(3),6),(w(3,'Uma'),7),(S(4),8),(w(4,'La'),9),(S(5),10),(w(5,'Na'),11),(S(6),12),(w(6,'Ali'),13),
 (S(7),14),(w(7,'O'),15),(w(7,'como'),16),(S(8),17),(S(9),18),(w(9,'A',0),19),(S(10),20),(w(10,'Uma'),21),(w(10,'sinais'),22),(w(10,'Ainda'),23),(S(11),24),(w(11,'Nenhum'),25),(S(12),26),(S(13),27),(w(13,'foi',1),28),(S(14),29)])
