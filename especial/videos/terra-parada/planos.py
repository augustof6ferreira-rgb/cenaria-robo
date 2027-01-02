import sys;sys.path.insert(0,'../../ferramentas')
from tempo import *
# t0, modo: a câmera e a cena de cada modo estão em camera() e monta(), na cena.c
M='FREIA,VOCE,TRAVA,PROMESSA,EQUADOR,AVIAO,JUNTO,ONIBUS,OLHA,ARCOS,DESLIZA,VENTANIA,PREDIOS,PRAIA,PACIFICO,ALAGADO,ANO,OESTE,MAPA,BARRIGA,ESCORRE,CINTURAO,PODE,LUA,HORA,POLO,GELO,DOIS'.split(',')
S=lambda i:T[i]-.05
G=[]
def p(t,m): G.append((t,M.index(m)))
p(0,'FREIA');p(w(0,'voce')-.05,'VOCE')
p(S(1),'TRAVA');p(w(1,'Fique'),'PROMESSA')
p(S(2),'EQUADOR');p(w(2,'E',1)-.05,'AVIAO')
p(S(3),'JUNTO');p(w(3,'E',2)-.05,'ONIBUS')
p(S(4),'OLHA');p(w(4,'Nao'),'ARCOS')
p(S(5),'DESLIZA')
p(S(6),'VENTANIA');p(w(6,'poeira')-.15,'PREDIOS')
p(S(7),'PRAIA');p(w(7,'Do')-.05,'PACIFICO')
p(S(8),'ALAGADO');p(w(8,'Sem'),'ANO');p(w(8,'Sol',1)-.35,'OESTE')
p(S(9),'MAPA');p(w(9,'Hoje'),'BARRIGA')
p(S(10),'ESCORRE');p(w(10,'Sobrariam'),'CINTURAO')
p(S(11),'PODE');p(w(11,'De'),'LUA');p(w(11,'O',1)-.05,'HORA')
p(S(12),'POLO');p(w(12,'la')-.05,'GELO')
p(S(13),'DOIS')
grava(G)
