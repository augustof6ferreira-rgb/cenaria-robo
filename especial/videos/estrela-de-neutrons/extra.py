import math
sen,cos=math.sin,math.cos
def base(P,T,ro,up):
    n=lambda a:[x/math.sqrt(sum(y*y for y in a)) for x in a];cr=lambda a,b:[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]]
    F=n([T[k]-P[k] for k in range(3)]);R=n(cr(F,up));U=cr(R,F);return P,F,[R[k]*cos(ro)+U[k]*sen(ro) for k in range(3)],[U[k]*cos(ro)-R[k]*sen(ro) for k in range(3)]
def extra(im,t,L): # rótulos: repetem a conta de câmera da cena.c
    Pl,ss=L['P'],L['ss'];q=max(i for i,p in enumerate(Pl) if t>=p-1e-4);s=L['planos'][q];a,b=s[0],s[1];m=int(s[2]);x=min(max((t-a)/(b-a),0),1);e=x*x*(3-2*x)*.45+x*.55
    i=lambda k:s[k]+(s[k+1]-s[k])*e;A=i(3);la,lo,ro,pi=math.radians(i(5)),math.radians(i(7)),i(9),math.radians(i(11));f=960/math.tan(math.radians(s[15]/2));fim=ss(b,b-.25,t);r=L['rotulo']
    if m in(2,3,5):
        A=s[3]*(s[4]/s[3])**e;P,F,R,U=base([A*cos(la)*cos(lo),A*cos(la)*sen(lo),A*sen(la)],[0,0,0],math.radians(ro),[0,0,1]);F,U=[F[k]*cos(pi)+U[k]*sen(pi) for k in range(3)],[U[k]*cos(pi)-F[k]*sen(pi) for k in range(3)]
    elif m==16: P,F,R,U=base([A*sen(la)*cos(pi),A*sen(pi),-A*cos(la)*cos(pi)],[0,ro,0],.20,[0,1,0])
    elif m==17: y=[-.8+1.05*e,A,s[5]+(s[6]-s[5])*e];P,F,R,U=base(y,[y[0]*.4,ro,y[2]+6],pi,[0,1,0])
    elif m==14: P=None
    else: P=None
    def pr(z):
        v=[z[k]-P[k] for k in range(3)];D=lambda w:sum(v[k]*w[k] for k in range(3));return (540+D(R)/D(F)*f,960-D(U)/D(F)*f) if D(F)>.05 else (-999,-999)
    if m==2:
        k=ss(s[13],s[14],t and x);X,Y=pr((0,0,0));rr=3.07/A*f*1.215;r(im,X+rr*cos(.75),Y-rr*sen(.75),'lado de trás',ss(.75,1,k)*fim,-1)
    if m==3:
        X,Y=pr((0,0,13.5));r(im,X+14,Y,'você',ss(a+.3,a+.7,t)*fim,1);X,Y=pr((0,0,-3.0));r(im,X+90,Y+6,'lado de trás',ss(a+.8,a+1.2,t)*fim,1)
    if m==5:
        for j,(d,tx) in enumerate(((121,'500 km'),(242,'1.000 km'),(484,'2.000 km'))):
            z=max(((d*cos(g/10),d*sen(g/10),0) for g in range(63)),key=lambda z:-pr(z)[1] if pr(z)[0]>0 else -9e9);X,Y=pr(z)
            if 230<Y<1300: r(im,X,Y,tx,ss(a+.5+.4*j,a+.8+.4*j,t)*fim,1)
        X,Y=pr((0,0,0));r(im,X+14,Y,'estrela',ss(a+1.8,a+2.2,t)*fim,1)
    if m==16: X,Y=pr((.95,.5,0));r(im,X,Y-6,'telescópio NICER',ss(a+.6,a+1,t)*fim,1 if X<520 else -1)
    if m==17: X,Y=pr((0,.2,6.5));r(im,X+16,Y-4,'menos de 1 mm',ss(a+1.4,a+1.8,t)*fim,1)
    return im
