import math
def extra(im,t,L):
    P,ss,W,H,C,pl=L['P'],L['ss'],L['W'],L['H'],L['C'],L['planos']
    k=max(i for i,p in enumerate(P) if t>=p-1e-4);q=pl[k];D=q[1]-q[0];s=t-q[0];x=min(max(s/D,0),1);e=x*x*(3-2*x)*.45+x*.55;m=int(q[2])
    I=lambda i:q[i]+(q[i+1]-q[i])*e
    f=H/2/math.tan(math.radians(q[15]/2));ap=lambda a,b=.3:ss(a,a+b,s)*(1-ss(D-.15,D,s))
    def grande(tx,y,z,al,x0=W/2):
        if al<=0:return
        S,c=L['surf'](1000,190);L['fonte'](c,z);w=c.text_extents(tx)[4];c.move_to(500-w/2,95+z*.36);c.text_path(tx);c.set_source_rgba(0,0,0,.72);c.set_line_width(8);c.set_line_join(C.LINE_JOIN_ROUND);c.stroke_preserve();c.set_source_rgb(1,1,1);c.fill();L['bl'](im,L['arr'](S),int(x0-500),int(y-95),al)
    if m==6: # relógio da volta na Terra
        z=min(max((x-.10)/.82,0),1);z=z*z*(3-2*z);grande(f'{35*z:.0f} min',330,104,ap(.1,.2))
    elif m==31: # segundos da travessia
        a=L['T'][9];grande(f'{min(10*x*1.02,10):.0f} s',330,120,ap(.15,.2))
    elif m==40: # alturas na borda do anel
        hd,inn,ro=(math.radians(I(i)) for i in (5,7,9));p=(I(11),I(13),I(3));F=(math.cos(hd)*math.cos(inn),math.sin(hd)*math.cos(inn),math.sin(inn));n=math.hypot(F[0],F[1]);R=(F[1]/n,-F[0]/n,0);U=(R[1]*F[2]-R[2]*F[1],R[2]*F[0]-R[0]*F[2],R[0]*F[1]-R[1]*F[0])
        R2=tuple(i*math.cos(ro)+j*math.sin(ro) for i,j in zip(R,U));U=tuple(j*math.cos(ro)-i*math.sin(ro) for i,j in zip(R,U))
        def pj(*v): v=[a-b for a,b in zip(v,p)];d=lambda a:sum(i*j for i,j in zip(v,a));w=d(F);return W/2+d(R2)/w*f,H/2-d(U)/w*f
        X,Y=pj(.55,-2.2,.80);L['rotulo'](im,X,Y,'maior prédio: 828 m',ap(1.2),1 if X<W*.45 else -1)
        grande('picos de 2.500 m',360,70,ap(2.6))
    return im
