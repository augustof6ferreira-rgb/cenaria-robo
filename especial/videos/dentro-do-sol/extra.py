import math
def extra(im,t,L):
    P,ss,W,H,C,pl=L['P'],L['ss'],L['W'],L['H'],L['C'],L['planos']
    k=max(i for i,p in enumerate(P) if t>=p-1e-4);q=pl[k];m=int(q[2]);D=q[1]-q[0];x=min(max((t-q[0])/D,0),1);e=x*x*(3-2*x)*.45+x*.55
    I=lambda i:q[i]+(q[i+1]-q[i])*e
    A,B,G,R_,E,F_=I(3),I(5),I(7),I(9),I(11),I(13);f=H/2/math.tan(math.radians(q[15]/2));r_=math.radians
    dot=lambda a,b:sum(i*j for i,j in zip(a,b));cr=lambda a,b:(a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
    def nr(a): n=math.sqrt(dot(a,a));return tuple(i/n for i in a)
    def cam(p,d,ro,up):
        Fv=nr(d);R=nr(cr(Fv,up));U=cr(R,Fv);c,s=math.cos(ro),math.sin(ro);R2=tuple(a*c+b*s for a,b in zip(R,U));U=tuple(b*c-a*s for a,b in zip(R,U))
        def pj(z): v=tuple(a-b for a,b in zip(z,p));w=dot(v,Fv);return W/2+dot(v,R2)/w*f,H/2-dot(v,U)/w*f
        return pj
    ap=lambda a,b=.3:ss(a,a+b,t-q[0])*(1-ss(D-.15,D,t-q[0]))
    def grande(tx,y,z,al,x0=W/2):
        if al<=0:return
        s,c=L['surf'](900,170);L['fonte'](c,z);w=c.text_extents(tx)[4];c.move_to(450-w/2,85+z*.36);c.text_path(tx);c.set_source_rgba(0,0,0,.75);c.set_line_width(8);c.set_line_join(C.LINE_JOIN_ROUND);c.stroke_preserve();c.set_source_rgb(1,1,1);c.fill();L['bl'](im,L['arr'](s),int(x0-450),int(y-85),al)
    def rot(pj,z,tx,a,lado=1): X,Y=pj(z);L['rotulo'](im,X,Y,tx,ap(a),lado)
    if m==2:
        pj=cam((0,A,G),(math.sin(r_(B))*math.cos(r_(E)),math.sin(r_(E)),math.cos(r_(B))*math.cos(r_(E))),r_(R_),(0,.001,1))
        rot(pj,(.3037,.45,-.3963),'São Paulo',.6,-1);rot(pj,(-.2963,.45,.3852),'Salvador',1.7,-1)
        X,Y=pj((0,.45,0));grande('1.500 km',Y+90,58,ap(2.0),X+190)
    elif m==10:
        pj=cam((-G,A,B),(0,math.sin(r_(E)),math.cos(r_(E))),r_(R_),(0,.01,1))
        X,Y=pj((1.73,.02,-.35));grande('São Paulo',Y+95,42,ap(.15),max(X,190));X,Y=pj((-1.65,.02,.30));grande('Rio',Y+95,42,ap(.5),min(X,980))
    elif m==6 and q[9]==1:
        z=(t-q[0]-q[13]*D)/2.32
        if z>0: grande(f'{min(z,1)*2.3:.1f} s'.replace('.',','),470,92,ap(q[13]*D,.15))
    elif m==6 and q[9]==2:
        z=min(max((x-q[13])/(q[14]-q[13]),0),1)**1.25;n=int(170000*z/1000)*1000 if z<1 else 170000
        grande(f'{n:,} anos'.replace(',','.'),470,84,ap(.1,.2))
    elif m==6 and q[9]==0:
        a,b,R0=r_(G),r_(B),q[3]*(q[4]/q[3])**e;p=(R0*math.cos(b)*math.cos(a),R0*math.cos(b)*math.sin(a),R0*math.sin(b));Fv=nr(tuple(-i for i in p));Rr=nr(cr(Fv,(0,0,1)));U=cr(Rr,Fv);c,s=math.cos(r_(E)),math.sin(r_(E));pj=cam(p,tuple(i*c+j*s for i,j in zip(Fv,U)),0,(0,0,1))
        rot(pj,(.2,-.06,.12),'centro do Sol',w_(L,1,'centro')-q[0],-1)
    elif m==12:
        al=(0,I(9),0);b,a=r_(B),r_(G);p=(A*math.cos(b)*math.sin(a),al[1]+A*math.sin(b),-A*math.cos(b)*math.cos(a));pj=cam(p,tuple(i-j for i,j in zip(al,p)),0,(0,1,0))
        X,Y=pj((-1.05,.95,0));grande('centro do Sol',Y-34,38,ap(.2),min(X,890));X,Y=pj((.68,2.6,0));L['rotulo'](im,X,Y,'13 cubos de chumbo',ap(1.5),1)
    elif m==14:
        al=(0,I(9),0);b,a=r_(B),r_(G);p=(A*math.cos(b)*math.sin(a),al[1]+A*math.sin(b),-A*math.cos(b)*math.cos(a));pj=cam(p,tuple(i-j for i,j in zip(al,p)),0,(0,1,0))
        X,Y=pj((.62,2.15,0));grande('pedaço do Sol',Y-48,38,ap(.5),max(X,190));grande('20 watts',Y+8,50,ap(1.2),max(X,190));X,Y=pj((-.62,2.15,0));grande('você',Y-48,38,ap(2.2),min(X,890));grande('100 watts',Y+8,50,ap(2.9),min(X,890))
    elif m==13:
        z=t-q[0]-q[13]*D
        if z<0: grande('hidrogênio',430,50,ap(.3))
        else: grande('hélio',430,50,ap(q[13]*D+.3))
    elif m==15:
        w=.50+.62*e;X=W/2+(-.045+(-.24+.045)*e)/w*f;Y=H/2-(.02+.18*e)/w*f;L['rotulo'](im,X+max(.0092/w*f,8)+6,Y,'Terra, em escala',ap(.5),1)
    return im
def w_(L,i,pal): return [a[1] for a in L['J']['palavras'][i] if a[0].lower().startswith(pal)][0]
