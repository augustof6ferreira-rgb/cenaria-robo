import json
A={}
for n,k,x,y in json.load(open('rotulos.json')): A.setdefault(k,{})[n]=(x,y)
NOME={0:'Andrômeda',1:'Lua cheia',2:'Andrômeda',3:'São Paulo: o Sol',4:'Fortaleza: a outra estrela',5:'Via Láctea',6:'Grande Nuvem de Magalhães',7:'Andrômeda',8:'Via Láctea'}
def extra(im,t,L):
    P,ss,W,H,C,pl=L['P'],L['ss'],L['W'],L['H'],L['C'],L['planos']
    k=max(i for i,p in enumerate(P) if t>=p-1e-4);q=pl[k];D=q[1]-q[0];s=t-q[0];m=int(q[2]);n=int(round(t*30))
    ap=lambda a,b=.3:ss(a,a+b,s)*(1-ss(D-.15,D,s))
    def grande(tx,y,z,al):
        if al<=0:return
        S,c=L['surf'](1000,190);L['fonte'](c,z);w=c.text_extents(tx)[4];c.move_to(500-w/2,95+z*.36);c.text_path(tx);c.set_source_rgba(0,0,0,.72);c.set_line_width(8);c.set_line_join(C.LINE_JOIN_ROUND);c.stroke_preserve();c.set_source_rgb(1,1,1);c.fill();L['bl'](im,L['arr'](S),int(W/2-500),int(y-95),al)
    def centro(i,a,dy): # nome centrado em cima ou embaixo do objeto
        z=A.get(i,{}).get(n)
        if not z or not -40<z[0]<W+40: return
        S,c=L['surf'](900,90);L['fonte'](c,38);w=c.text_extents(NOME[i])[4];c.move_to(450-w/2,58);c.text_path(NOME[i]);c.set_source_rgba(0,0,0,.8);c.set_line_width(7);c.set_line_join(C.LINE_JOIN_ROUND);c.stroke_preserve();c.set_source_rgb(1,1,1);c.fill()
        x=min(max(z[0],w/2+30),W-w/2-30);L['bl'](im,L['arr'](S),int(x-450),int(max(z[1]+dy,235)-45),ap(a))
    def lado(i,a,l,dx=0):
        z=A.get(i,{}).get(n)
        if z: L['rotulo'](im,z[0]+dx,z[1],NOME[i],ap(a),l)
    if m==2:
        u=min(max(s/(D-.35),0),1);grande(f'{int(round(60*u*(1.08-.08*u)))} min',330,92,ap(.1,.2))
    elif m==4: lado(0,.9,1,52)
    elif m==5: centro(1,.3,-112);centro(2,1.0,-300)
    elif m==7:
        u=min(max(s/D,0),1);grande(f'+{2*u**1.1:.1f} bilhões de anos'.replace('.',',') if u<.97 else '+2,0 bilhões de anos',300,72,ap(.1,.2))
    elif m==11: centro(3,.4,-40);centro(4,2.9,-40)
    elif m==16:
        u=min(max(s/D,0),1);grande(f'+{4.6+2.4*u:.1f} bilhões de anos'.replace('.',','),300,72,ap(.1,.2))
    elif m==21: centro(5,.4,0);centro(6,1.6,0)
    elif m==22: centro(7,.3,0);centro(8,1.7,0)
    return im
