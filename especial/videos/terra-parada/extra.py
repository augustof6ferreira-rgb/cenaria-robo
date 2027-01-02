import json
A={}
for n,k,x,y in json.load(open('rotulos.json')): A.setdefault(k,{})[n]=(x,y)
M='FREIA,VOCE,TRAVA,PROMESSA,EQUADOR,AVIAO,JUNTO,ONIBUS,OLHA,ARCOS,DESLIZA,VENTANIA,PREDIOS,PRAIA,PACIFICO,ALAGADO,ANO,OESTE,MAPA,BARRIGA,ESCORRE,CINTURAO,PODE,LUA,HORA,POLO,GELO,DOIS'.split(',')
def grande(im,L,tx,y,al,z=64):
    if al<=0:return
    s,c=L['surf'](1080,190);L['fonte'](c,z);w=c.text_extents(tx)[4];c.move_to(540-w/2,95+z*.36);c.text_path(tx);c.set_source_rgba(0,0,0,.72);c.set_line_width(8);c.set_line_join(L['C'].LINE_JOIN_ROUND);c.stroke_preserve();c.set_source_rgb(1,1,1);c.fill();L['bl'](im,L['arr'](s),0,int(y-95),al)
def extra(im,t,L):
    P,ss,S=L['P'],L['ss'],L['planos'];q=max(i for i,p in enumerate(P) if t>=p-1e-4);a,b=S[q][0],S[q][1];m=M[int(S[q][2])];D=b-a;u=t-a;n=int(round(t*30));fim=ss(b,b-.2,t)
    ap=lambda x,f=.3:ss(a+x,a+x+f,t)*fim
    def rot(k,tx,t0,lado,dx=0,dy=0):
        p=A.get(k,{}).get(n)
        if p: L['rotulo'](im,p[0]+dx,p[1]+dy,tx,ap(t0),lado)
    if m=='EQUADOR': grande(im,L,'Equador: 1.670 km/h',430,ap(.9))
    if m=='AVIAO': rot('av','avião: 900 km/h',.2,1,40,-330);rot('eq','chão: 1.670 km/h',.6,1,0,-46)
    if m=='ARCOS': rot('cai','1.670 km/h: volta',.9,-1,-8,-120);rot('foge','40.000 km/h: escapa',2.5,-1,-22,-10)
    if m=='VENTANIA': grande(im,L,'vento: até 1.670 km/h',410,ap(1.2));grande(im,L,'recorde medido: 408 km/h',490,ap(3.4),44)
    if m=='ANO':
        g=((u-3.1)*100+90)/30;k=int(g//1)%12+1;grande(im,L,f'mês {k}: '+('luz' if k<=6 else 'escuridão')+' no Brasil',430,ap(.1),60)
    if m=='OESTE': rot('sol','oeste',1.2,1,46,-70)
    if m=='BARRIGA': rot('mar','8 km a mais',1.9,-1,-20,-210)
    if m=='CINTURAO': rot('no','oceano do norte',.3,1,-40,0);rot('su','oceano do sul',.7,1,-40,0)
    if m=='HORA':
        k=ss(a+1.9,a+3.1,t);grande(im,L,f'daqui a {int(round(k*200))} milhões de anos' if k>.02 else 'hoje: 24 horas',410,ap(.1),56)
        if k>.5: grande(im,L,'dia de 25 horas',490,ss(.5,1,k)*fim,56)
    if m=='POLO': rot('po','quase 0 km/h',.4,1,16,0);rot('eq','1.670 km/h',.8,1,0,0)
    if m=='DOIS': rot('no','polo Norte',.1,1,14,0);rot('su','polo Sul',.5,1,14,0) if u<3.7 else None
    return im
