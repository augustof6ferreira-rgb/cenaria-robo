import sys;sys.path.insert(0,'../../ferramentas')
from tempo import *
# t0, modo: a câmera e os objetos de cada modo estão em camera() e monta(), na cena.c
M='ABRE,DOIS,CASAS,PROMESSA,MAPA,CINCO,FAMILIA,ROTA,MOTOR,TELESCOPIO,OCULAR,ALTO,JATOS,DEZ,FILA,SOMEM,BASE,LONGE,SOLTA,TOCHA,PERTO,SERRA,MESES,ENORME,FIM,ADEUS,PANO,ASAS'.split(',')
S=lambda i:T[i]-.05
G=[]
def p(t,m): G.append((t,M.index(m)))
p(0,'ABRE');p(w(0,'eram')-.1,'DOIS')
p(S(1),'CASAS');p(w(1,'Fique'),'PROMESSA')
p(S(2),'MAPA');p(w(2,'Por'),'CINCO')
p(S(3),'FAMILIA');p(w(3,'ele')-.15,'ROTA')
p(S(4),'MOTOR');p(w(4,'Naquela'),'TELESCOPIO')
p(S(5),'OCULAR');p(w(5,'eram')-.1,'ASAS');p(w(5,'Aviao'),'ALTO')
p(S(6),'JATOS')
p(S(7),'DEZ');p(w(7,'Uma'),'FILA');p(w(7,'Depois'),'SOMEM')
p(S(8),'BASE');p(w(8,'tinha',1)-.3,'LONGE')
p(S(9),'SOLTA');p(w(9,'tochas')-.1,'PANO');p(w(9,'Cada'),'TOCHA')
p(S(10),'PERTO');p(w(10,'Porque'),'SERRA')
p(S(11),'MESES');p(w(11,'Ate'),'ENORME')
p(S(12),'FIM');p(S(13),'ADEUS')
grava(G)
