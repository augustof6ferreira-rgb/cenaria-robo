import math
def extra(im,t,L):
    P,ss,W,H,C,pl=L['P'],L['ss'],L['W'],L['H'],L['C'],L['planos']
    k=max(i for i,p in enumerate(P) if t>=p-1e-4);q=pl[k];D=q[1]-q[0];s=t-q[0];x=min(max(s/D,0),1);e=x*x*(3-2*x)*.45+x*.55
    I=lambda i:q[i]+(q[i+1]-q[i])*e
    f=H/2/math.tan(math.radians(q[15]/2));ap=lambda a,b=.3:ss(a,a+b,s)*(1-ss(D-.15,D,s))
    def grande(tx,y,z,al,x0=W/2):
        if al<=0:return
        S,c=L['surf'](1000,190);L['fonte'](c,z);w=c.text_extents(tx)[4];c.move_to(500-w/2,95+z*.36);c.text_path(tx);c.set_source_rgba(0,0,0,.72);c.set_line_width(8);c.set_line_join(C.LINE_JOIN_ROUND);c.stroke_preserve();c.set_source_rgb(1,1,1);c.fill();L['bl'](im,L['arr'](S),int(x0-500),int(y-95),al)
    if k==5: grande('900 km/h',1215,64,ap(.7))
    elif k==6:
        z=min(max((x-.04)/.76,0),1);z=z*z*(3-2*z);grande(f'{8*z:.0f} min',330,104,ap(.05,.15))
    elif k==12: grande('mais de 1 hora depois',350,60,ap(1.6))
    elif k==13: grande('12:00',360,120,ap(.15))
    elif k==15:
        z=min(max((x-.10)/.80,0),1);z=z*z*(3-2*z);grande(f'{140*z:.0f} s',330,104,ap(.1,.2))
        a,b,R0=math.radians(I(7)),math.radians(I(5)),q[3]*(q[4]/q[3])**0+ (I(3)-q[3])
        p=(R0*math.cos(b)*math.sin(a),R0*math.sin(b),R0*math.cos(b)*math.cos(a));F=[-i/R0 for i in p];n=math.hypot(F[0],F[2]);R=(-F[2]/n,0,F[0]/n);U=(R[1]*F[2]-R[2]*F[1],R[2]*F[0]-R[0]*F[2],R[0]*F[1]-R[1]*F[0]);ro=math.radians(I(9))
        R2=tuple(i*math.cos(ro)+j*math.sin(ro) for i,j in zip(R,U));U=tuple(j*math.cos(ro)-i*math.sin(ro) for i,j in zip(R,U))
        def pj(la,lo):
            la,lo=math.radians(la),math.radians(lo);v=(math.sin(lo)*math.cos(la)*1.004-p[0],math.sin(la)*1.004-p[1],math.cos(lo)*math.cos(la)*1.004-p[2]);d=lambda a:sum(i*j for i,j in zip(v,a));w=d(F);return W/2+d(R2)/w*f,H/2-d(U)/w*f
        X,Y=pj(4.3,-51.6);L['rotulo'](im,X,Y,'Oiapoque',ap(.3),1)
        if z>.97: X,Y=pj(-33.7,-53.4);L['rotulo'](im,X,Y,'Chuí',ap(D*.86,.2),1)
    elif k==17: grande('−18 °C',350,120,ap(1.0))
    elif k==18:
        z=ss(.3,2.0,s);grande(f'−{18+55*z:.0f} °C',330,120,ap(.05,.15))
    elif k in (22,23):
        A,Yc,E=I(3),I(7),math.radians(I(11))
        def pj(y): v=y-Yc;w=A*math.cos(E)+v*math.sin(E);return H/2-(v*math.cos(E)-A*math.sin(E))/w*f
        a=ap(.9 if k==22 else .3)
        for tx,y in (('gelo',-1.7),('água líquida',-4.6)):
            Y=pj(y)
            if 260<Y<1240: grande(tx,Y,62,a*min((Y-260)/60,(1240-Y)/60,1),300 if tx=='gelo' else 700)
    elif k==27: grande('calor da Terra',400,60,ap(.5))
    return im
