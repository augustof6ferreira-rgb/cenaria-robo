import sys;sys.path.insert(0,'../../ferramentas')
from tempo import *
from tempo import _n
# t0, modo (a câmera e os objetos de cada modo estão em monta(), na cena.c), lente
S=lambda i:T[i]-.05
G=[]
def p(t,m,fov): G.append((t,m)+(0,)*12+(fov,))
p(0,0,46);p(w(0,'deixou')-.1,1,52)
p(S(1),2,46);p(w(1,'Fique'),3,44)
p(S(2),4,44)
p(S(3),5,46);p(w(3,'Eles'),6,62)
p(S(4),7,44);p(w(4,'mar')-.2,8,50)
p(S(5),9,44);p(w(5,'tamanho')-.25,10,40);p(w(5,'Comprido'),12,46)
p(S(6),11,66);p(w(6,'comandante')-.2,13,52)
p(S(7),14,40);p(w(7,'Quando'),27,28)
p(S(8),15,46);p(w(8,'distância')-.35,16,52)
p(S(9),17,42)
p(S(10),18,52);p(w(10,'filmou')-.2,19,44);p(w(10,'Fravor'),20,40)
p(S(11),21,40)
p(S(12),22,46);p(w(12,'não'),23,44);p(w(12,'não',2),24,44)
p(S(13),25,44);p(S(14),26,56)
grava(G)
