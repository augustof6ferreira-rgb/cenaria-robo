import math
def suave(e): e=min(max(e,0),1);return e+(e*e*(3-2*e)-e)*.65
def proj(s,x,p): # mesma câmera da cena.c (modos 30, 40 e 60), sem inclinação
    k=suave(x);m=lambda i:s[i]+(s[i+1]-s[i])*k;P=(m(3),m(5),m(7));A=(m(9),m(11),m(13));n=lambda v:(lambda l:tuple(c/l for c in v))(math.sqrt(sum(c*c for c in v)))
    c=lambda a,b:(a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]);d=lambda a,b:sum(i*j for i,j in zip(a,b))
    F=n(tuple(a-b for a,b in zip(A,P)));R=n(c((0,1,0),F));U=c(F,R);q=tuple(a-b for a,b in zip(p,P));z=d(q,F);px=2*math.tan(s[15]*math.pi/360)/1920
    return 540+d(q,R)/(z*px),960-d(q,U)/(z*px)
def numero(im,L,tx,y,al,z=74,cor=(1,1,1)):
    if al<=0:return
    s,c=L['surf'](1080,170);L['fonte'](c,z,True);w=c.text_extents(tx)[4];c.move_to(540-w/2,115);c.text_path(tx);c.set_source_rgba(0,0,0,.75);c.set_line_width(9);c.stroke();c.move_to(540-w/2,115);c.set_source_rgb(*cor);c.show_text(tx);L['bl'](im,L['arr'](s),0,int(y-85),al)
def extra(im,t,L):
    P,ss,S=L['P'],L['ss'],L['planos'];q=max(i for i,p in enumerate(P) if t>=p-1e-4);s=S[q];a,b=s[0],s[1];m=int(s[2]);x=(t-a)/(b-a);fim=ss(b,b-.25,t)
    def rot(p,tx,t0,lado,dx=0,dy=0):
        X,Y=proj(s,x,p);L['rotulo'](im,X+dx,Y+dy,tx,ss(a+t0,a+t0+.4,t)*fim,lado)
    if q==5: # mira procurando no céu, sem achar nada
        sf,c=L['surf'](1080,1920);al=ss(a+.4,a+.9,t)*fim;u=(t-a)*.9;X=540+250*math.sin(u*1.3+.4);Y=800+330*math.sin(u*.9);r=118+8*math.sin(t*5)
        c.set_source_rgba(.62,.86,1,.85);c.set_line_width(3);c.arc(X,Y,r,0,7);c.stroke()
        for k in range(4): w=k*math.pi/2;c.move_to(X+(r-16)*math.cos(w),Y+(r-16)*math.sin(w));c.line_to(X+(r+24)*math.cos(w),Y+(r+24)*math.sin(w));c.stroke()
        L['bl'](im,L['arr'](sf),0,0,al)
    if q==6: numero(im,L,'1935',440,ss(a+.9,a+1.3,t)*fim,110,(.85,.93,1))
    if q==7: rot((-.60,.27,-1.95),'Terra',.5,1,175,-95)
    if q==8: rot((-.60,.27,-1.95),'Terra',.1,1,95,-70);rot((.52,.24,4.31),'centro da galáxia',.6,-1,-26,-8)
    if q==15: numero(im,L,'1962',440,ss(a+.5,a+.9,t)*fim,110,(.85,.93,1))
    if q==18: rot((-.55,1.70,0),'matéria comum',.3,1,110,-95);rot((.55,-.72,0),'energia negativa',1.9,-1,-110,-105)
    if q==20: numero(im,L,'vão ampliado',440,ss(a+.2,a+.6,t)*fim,54,(.90,.86,1))
    if q==21: # medida da boca
        y0=1.15-.5;X0,Y0=proj(s,x,(.42-.5,y0-.10,-1.05));X1,Y1=proj(s,x,(.42+.5,y0-.10,-1.05));sf,c=L['surf'](1080,1920);c.set_source_rgba(1,1,1,.92);c.set_line_width(4);c.move_to(X0,Y0);c.line_to(X1,Y1);c.stroke()
        for X,Y in((X0,Y0),(X1,Y1)): c.move_to(X,Y-16);c.line_to(X,Y+16);c.stroke()
        L['fonte'](c,40);w=c.text_extents('1 metro')[4];c.move_to((X0+X1)/2-w/2,(Y0+Y1)/2+54);c.set_source_rgba(0,0,0,.7);c.text_path('1 metro');c.set_line_width(6);c.stroke();c.move_to((X0+X1)/2-w/2,(Y0+Y1)/2+54);c.set_source_rgb(1,1,1);c.show_text('1 metro');L['bl'](im,L['arr'](sf),0,0,ss(a+.7,a+1.1,t)*fim)
    if q==22: numero(im,L,'menos 1 Júpiter',440,ss(a+(b-a)*.62,a+(b-a)*.72,t)*fim,84,(.88,.80,1))
    return im
