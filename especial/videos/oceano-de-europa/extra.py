import json,math
A={}
for n,k,x,y in json.load(open('rotulos.json')): A.setdefault(k,{})[n]=(x,y)
NOME={0:'nossa Lua',1:'Júpiter',2:'3 montes Everest',3:'29 km de gelo',4:'Terra: 11 km',5:'100 km',6:'Europa',7:'oceano',8:'água presa no gelo',9:'oceano',10:'gelo',11:'rocha'}
def extra(im,t,L):
    P,ss,W,H,C,pl=L['P'],L['ss'],L['W'],L['H'],L['C'],L['planos']
    k=max(i for i,p in enumerate(P) if t>=p-1e-4);q=pl[k];D=q[1]-q[0];s=t-q[0];m=int(q[2]);n=int(round(t*30))
    ap=lambda a,b=.3:ss(a,a+b,s)*(1-ss(D-.15,D,s))
    def grande(tx,y,z,al,x0=W/2):
        if al<=0:return
        S,c=L['surf'](1000,190);L['fonte'](c,z);w=c.text_extents(tx)[4];c.move_to(500-w/2,95+z*.36);c.text_path(tx);c.set_source_rgba(0,0,0,.72);c.set_line_width(8);c.set_line_join(C.LINE_JOIN_ROUND);c.stroke_preserve();c.set_source_rgb(1,1,1);c.fill();L['bl'](im,L['arr'](S),int(x0-500),int(y-95),al)
    def nome(i,a,lado=None,dx=0,dy=0):
        z=A.get(i,{}).get(n)
        if z and 40<z[0]<W-40 and 220<z[1]<1290: L['rotulo'](im,z[0]+dx,z[1]+dy,NOME[i],ap(a),lado or (1 if z[0]<W*.5 else -1))
    if m==2: nome(10,1.9,1);nome(9,2.3);nome(11,2.7,1)
    elif m==4: grande('-130 °C',330,112,ap(.7))
    elif m==5: nome(0,1.2,-1,-14)
    elif m==8: grande(NOME[2],300,46,ap(1.7),290);grande(NOME[3],300,46,ap(.4),800)
    elif m==14: z=A.get(4,{}).get(n);z and grande('Terra: 11 km',z[1],40,ap(1.6),z[0]);nome(5,D-2.8,1,8)
    elif m==15: grande(f'{44*min(max((s-.2)/(D-.8),0),1)**1.2:.0f} horas',330,104,ap(.1,.2))
    elif m==21: nome(6,.8,None,0)
    elif m==22: nome(8,2.0,1,150);nome(7,.6,1)
    return im
