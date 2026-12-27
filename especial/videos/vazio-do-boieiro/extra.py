import math
def cam(s,t,geo=False): # mesma conta da cena.c para câmera em volta do centro
    x=min(max((t-s[0])/(s[1]-s[0]),0),1);e=x*x*(3-2*x)*.45+x*.55;i=lambda k:s[k]+(s[k+1]-s[k])*e
    A=s[3]*(s[4]/s[3])**e if geo else i(3);la,lo=math.radians(i(5)),math.radians(i(7));d=(math.cos(la)*math.cos(lo),math.cos(la)*math.sin(lo),math.sin(la))
    P=[A*c for c in d];F=[-c for c in d];n=math.hypot(F[0],F[1]);R=[F[1]/n,-F[0]/n,0]
    cr=lambda a,b:[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]];U=cr(R,F);p=math.radians(i(11));r=math.radians(i(9))
    F,U=[F[k]*math.cos(p)+U[k]*math.sin(p) for k in range(3)],[U[k]*math.cos(p)-F[k]*math.sin(p) for k in range(3)]
    R,U=[R[k]*math.cos(r)+U[k]*math.sin(r) for k in range(3)],[U[k]*math.cos(r)-R[k]*math.sin(r) for k in range(3)]
    f=960/math.tan(math.radians(s[15]/2))
    def pr(q):
        v=[q[k]-P[k] for k in range(3)];D=lambda a:sum(v[k]*a[k] for k in range(3));return 540+D(R)/D(F)*f,960-D(U)/D(F)*f
    return pr,e
def numero(im,L,tx,y,al,z=74):
    if al<=0:return
    s,c=L['surf'](1080,150);L['fonte'](c,z,True);w=c.text_extents(tx)[4];c.move_to(540-w/2,100);c.text_path(tx);c.set_source_rgba(0,0,0,.75);c.set_line_width(8);c.stroke();c.move_to(540-w/2,100);c.set_source_rgb(.80,.92,1);c.show_text(tx);L['bl'](im,L['arr'](s),0,int(y-75),al)
def extra(im,t,L):
    P,ss,S=L['P'],L['ss'],L['planos'];q=max(i for i,p in enumerate(P) if t>=p-1e-4);s=S[q];a,b=s[0],s[1];m=int(s[2]);x=(t-a)/(b-a);fim=ss(b,b-.25,t)
    if m==6 and s[9]<.5: # Arcturo (posição calculada como na cena.c)
        e=x*x*(3-2*x)*.45+x*.55;yw=math.radians(s[7]+(s[8]-s[7])*e);pt=math.radians(s[11]+(s[12]-s[11])*e);de=math.radians(28.5-19.18);ra=math.radians(213.92-219);az=ra*math.cos(de)*.80;al=.50+de*.88
        d=(math.sin(az)*math.cos(al),math.sin(al),math.cos(az)*math.cos(al));F0=(math.sin(yw),0,math.cos(yw));R=(math.cos(yw),0,-math.sin(yw));dot=lambda p,q:sum(i*j for i,j in zip(p,q))
        F=tuple(F0[k]*math.cos(pt)+(0,1,0)[k]*math.sin(pt) for k in range(3));U=tuple((0,1,0)[k]*math.cos(pt)-F0[k]*math.sin(pt) for k in range(3));f=960/math.tan(math.radians(s[15]/2))
        L['rotulo'](im,540+dot(d,R)/dot(d,F)*f+26,960-dot(d,U)/dot(d,F)*f-4,'Arcturo',ss(a+.9,a+1.3,t)*fim,1)
    if m==2 and s[14]<.5:
        pr,_=cam(s,t,True);X,Y=pr((.47,-.27,.004));L['rotulo'](im,X-30,Y,'Sol e estrelas do Boieiro',ss(a+1.7,a+2.1,t)*fim,-1)
    if m==0 and s[14]>1.5: # contador da viagem
        n=int(round(700*ss(0,.86,x)/10))*10;numero(im,L,f'{n} milhões de anos-luz',470,ss(a,a+.3,t)*fim,62)
    if m==3:
        pr,_=cam(s,t);X,Y=pr((0,0,0))
        if s[14]>1.05: L['rotulo'](im,X+0,Y,'quase nada',ss(a+.5,a+.9,t)*fim,1)
        X,Y=pr((0,-.78,0))
        if Y<1900: L['rotulo'](im,X+16,Y,'Terra',ss(a+.2,a+.6,t)*fim,1)
    if m==4:
        e=x*x*(3-2*x)*.45+x*.55;F=s[13]+(s[14]-s[13])*e;n=60+int(1940*(1-min(max((F-.10)/.80,0),1)));n=60 if F>.92 else n
        numero(im,L,f'{n:,}'.replace(',','.')+' galáxias',400,ss(a+.1,a+.4,t)*fim,66)
    if m==9: numero(im,L,'330 milhões de anos-luz',760,ss(a+.9,a+1.3,t)*fim,60)
    return im
