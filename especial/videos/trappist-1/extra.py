import json
A={}
for n,k,x,y in json.load(open('rotulos.json')): A.setdefault(k,{})[n]=(x,y)
NOME={0:'TRAPPIST-1',1:'Júpiter',2:'órbita de Mercúrio',4:'nosso Sol visto da Terra',5:'4º planeta',7:'mais perto',8:'9 dias depois',9:'4º planeta',10:'1º planeta',13:'TRAPPIST-1'}
def extra(im,t,L):
    P,ss,W,H,C,pl=L['P'],L['ss'],L['W'],L['H'],L['C'],L['planos']
    k=max(i for i,p in enumerate(P) if t>=p-1e-4);q=pl[k];D=q[1]-q[0];s=t-q[0];g=min(max(s/D,0),1);m=int(q[2]);n=int(round(t*30))
    ap=lambda a,b=.3:ss(a,a+b,s)*(1-ss(D-.15,D,s))
    def grande(tx,y,z,al,x0=W/2):
        if al<=0:return
        S,c=L['surf'](1000,190);L['fonte'](c,z);w=c.text_extents(tx)[4];c.move_to(500-w/2,95+z*.36);c.text_path(tx);c.set_source_rgba(0,0,0,.72);c.set_line_width(8);c.set_line_join(C.LINE_JOIN_ROUND);c.stroke_preserve();c.set_source_rgb(1,1,1);c.fill();L['bl'](im,L['arr'](S),int(x0-500),int(y-95),al)
    def nome(i,a,lado=None,dx=0,dy=0):
        z=A.get(i,{}).get(n)
        if z and 40<z[0]<W-40 and 220<z[1]<1290: L['rotulo'](im,z[0]+dx,z[1]+dy,NOME[i],ap(a),lado or (1 if z[0]<W*.5 else -1))
    if m==3: nome(0,.3,1);nome(1,.9)
    elif m==5: nome(2,D*.62,1)
    elif m==6: grande(f'{36*g:.0f} horas',330,92,ap(.2,.2))
    elif m==7:
        u=min(max((s-.35)/(D-.9),0),1);grande(f'dia {min(int(u*6.1)+1,6)}' if u<1 else '6 dias = 1 ano',330,92,ap(.2,.2))
    elif m==8: z=A.get(4,{}).get(n);z and grande('nosso Sol visto da Terra',z[1]-110,38,ap(1.0),min(z[0],W-250))
    elif m==11: nome(7,.2,1,60);nome(8,D*.74,-1,-14)
    elif m==15: grande('dia',420,64,ap(.2)*(1-ss(D*.42,D*.52,s)),W/2);grande('noite',420,64,ap(D*.55),W/2)
    elif m==17: grande('+200 °C',330,104,ap(D-2.6))
    elif m==24: grande(f'{700*min(max((s-1.2)/(D-3.4),0),1)**1.4:.0f} mil anos',1190,92,ap(1.1,.2));nome(13,D*.55)
    elif m==23:
        S,c=L['surf'](760,120);x=lambda u:30+700*u
        c.set_line_width(5);c.set_line_join(C.LINE_JOIN_ROUND);N=140
        for i in range(int(N*g)+1):
            u=i/N;y=30+52*ss(.13,.21,u)*(1-ss(.81,.89,u));(c.move_to if i==0 else c.line_to)(x(u),y)
        c.set_source_rgba(0,0,0,.6);c.set_line_width(11);c.stroke_preserve();c.set_source_rgba(1,.86,.62,1);c.set_line_width(5);c.stroke()
        L['bl'](im,L['arr'](S),160,1232,ap(.1));L['rotulo'](im,150,1206,'luz que chega ao Webb',ap(.5))
    return im
