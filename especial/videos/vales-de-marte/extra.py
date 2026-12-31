import json,math
A={}
for n,k,x,y in json.load(open('rotulos.json')): A.setdefault(k,{})[n]=(x,y)
G={}
def extra(im,t,L):
    P,ss,W,H,C,pl=L['P'],L['ss'],L['W'],L['H'],L['C'],L['planos']
    k=max(i for i,p in enumerate(P) if t>=p-1e-4);q=pl[k];D=q[1]-q[0];s=t-q[0];m=int(q[2]);n=int(round(t*30))
    ap=lambda a,b=.3:ss(a,a+b,s)*(1-ss(D-.16,D-.02,s))
    def letreiro(tx,y,z,al,x0=W/2):
        if al<=0:return
        if (tx,z) not in G:
            S,c=L['surf'](1040,170);L['fonte'](c,z);w=c.text_extents(tx)[4];c.move_to(520-w/2,85+z*.36);c.text_path(tx);c.set_source_rgba(0,0,0,.70);c.set_line_width(8);c.set_line_join(C.LINE_JOIN_ROUND);c.stroke_preserve();c.set_source_rgb(1,1,1);c.fill();G[(tx,z)]=L['arr'](S)
        L['bl'](im,G[(tx,z)],int(x0-520),int(y-85),al)
    def nome(i,tx,a,lado=None,dx=0,dy=0):
        z=A.get(i,{}).get(n)
        if z and 40<z[0]<W-40 and 220<z[1]<1290: L['rotulo'](im,z[0]+dx,z[1]+dy,tx,ap(a),lado or (1 if z[0]<W*.5 else -1))
    if m==2: letreiro('Brasil, na mesma escala',1185,40,ap(.5))
    elif m==5: # o voo de ponta a ponta
        al=ap(.3);u=min(max((s-.4)/(D-1.2),0),1);u=u*u*(3-2*u)
        if al>0:
            S,c=L['surf'](900,150);c.set_line_cap(C.LINE_CAP_ROUND)
            for a,b,w,cor in ((0,1,16,(0,0,0,.45)),(0,1,7,(1,1,1,.45)),(0,u,7,(1,.72,.35,1))):
                c.set_source_rgba(*cor);c.set_line_width(w);c.move_to(60+780*a,75);c.line_to(60+780*b+.1,75);c.stroke()
            c.set_source_rgb(1,1,1);c.arc(60+780*u,75,15,0,7);c.fill();L['bl'](im,L['arr'](S),90,500,al)
            letreiro(f'{4000*u:,.0f} km'.replace(',','.'),452,84,al)
            h=4.7*u;letreiro(f'{int(h)} h {int(h%1*60):02d} min',668,46,al)
    elif m==7: letreiro(f'0:{int(61*min(s/D,1)):02d}' if 61*s/D<60 else f'1:{int(61*s/D)-60:02d}',452,104,ap(.15,.2))
    elif m==11: letreiro('Grand Canyon, na Terra',452,46,ap(.3))
    elif m==12: nome(0,'vulcões de Tharsis',.9,1);nome(1,'Valles Marineris',2.2,-1)
    elif m==13:
        al=ap(1.2,.4)
        if al>0:
            S,c=L['surf'](1080,560);u=ss(1.2,2.4,s);v=ss(2.6,3.4,s)
            for x,h,r,cor in ((330,21.9,u,(.93,.47,.25)),(740,8.8,v,(.72,.84,.95))):
                if r<=0:continue
                a=h*15*r;c.new_path();c.move_to(x-170,470)
                c.curve_to(x-90,470-a*.35,x-60,470-a,x-26,470-a);c.line_to(x+26,470-a) if h>10 else c.line_to(x,470-a*1.0)
                c.curve_to(x+60,470-a,x+90,470-a*.35,x+170,470);c.close_path();c.set_source_rgba(*cor,.92);c.fill_preserve();c.set_source_rgba(0,0,0,.5);c.set_line_width(4);c.stroke()
            L['bl'](im,L['arr'](S),0,330,al);letreiro('Olimpo: 21,9 km',840,40,al*u,330);letreiro('Everest: 8,8 km',840,40,al*v,740)
    elif m==18: letreiro('até 360 km/h',452,84,ap(2.0))
    elif m==19: letreiro(f"{40*min(max((s-.1)/(D*.80),0),1):.0f} km",452,96,ap(.1,.2))
    elif m==22: letreiro('gelo? falta confirmar',1185,42,ap(1.0))
    elif m==23: letreiro('Holanda, na mesma escala',1185,42,ap(1.7))
    return im
