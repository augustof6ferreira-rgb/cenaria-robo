import json,math
A={}
for n,k,x,y in json.load(open('rotulos.json')): A.setdefault(k,{})[n]=(x,y)
NOME={0:'Sol',1:'Terra',2:'Oumuamua',3:'São Paulo',4:'Rio',5:'muito comprido?',6:'muito achatado?',7:'velocidade real',8:'só com a gravidade',9:'órbita de Plutão'}
def extra(im,t,L):
    P,ss,W,H,C,pl=L['P'],L['ss'],L['W'],L['H'],L['C'],L['planos']
    k=max(i for i,p in enumerate(P) if t>=p-1e-4);q=pl[k];D=q[1]-q[0];s=t-q[0];m=int(q[2]);n=int(round(t*30))
    ap=lambda a,b=.3:ss(a,a+b,s)*(1-ss(D-.15,D,s))
    def grande(tx,y,z,al,x0=W/2):
        if al<=0:return
        S,c=L['surf'](1000,190);L['fonte'](c,z);w=c.text_extents(tx)[4];c.move_to(500-w/2,95+z*.36);c.text_path(tx);c.set_source_rgba(0,0,0,.72);c.set_line_width(8);c.set_line_join(C.LINE_JOIN_ROUND);c.stroke_preserve();c.set_source_rgb(1,1,1);c.fill();L['bl'](im,L['arr'](S),int(x0-500),int(y-95),al)
    def nome(i,a,lado=None,dx=0,dy=0):
        z=A.get(i,{}).get(n)
        if z and 60<z[0]<W-60 and 220<z[1]<1250: L['rotulo'](im,z[0]+dx,z[1]+dy,NOME[i],ap(a),lado or (1 if z[0]<W*.5 else -1))
    if m==2 and q[13]<1.5: nome(0,.3,-1,-34);nome(1,.7);nome(2,1.0)
    elif m==6: grande('87 km/s',1255,110,ap(.2))
    elif m==7:
        nome(3,.2,1,-14,54);nome(4,.4,-1,14,-58);u=min(max((s-q[11])/4,0),1)
        grande(f'{4*u:.1f} s'.replace('.',','),330,112,ap(q[11],.2))
    elif m==11: L['rotulo'](im,150,1290,'brilho do ponto de luz',ap(.4),1)
    elif m==12: grande(NOME[5],285,62,ap(.2));grande(NOME[6],735,62,ap(1.5))
    elif m==14: nome(7,.9,1,60,0);nome(8,1.6,1,60,0)
    elif m==17: # linha do rádio: só chiado
        S,c=L['surf'](900,220);a=ap(.8)
        c.set_line_width(3.5);c.set_source_rgba(.55,.92,1,.95)
        for i in range(181):
            z=t*2.6+i*.31;y=110+(math.sin(z*7.3)*5+math.sin(z*17.1+1)*6+math.sin(z*31.7)*4)*(1 if i<=181*ss(.8,2.2,s) else 0)
            (c.move_to if i==0 else c.line_to)(i*5,y)
        c.stroke();L['fonte'](c,34);c.move_to(0,48);c.set_source_rgba(1,1,1,.92);c.show_text('rádio: só chiado');L['bl'](im,L['arr'](S),90,250,a)
    elif m==23: nome(0,.3);nome(9,.8,-1)
    return im
