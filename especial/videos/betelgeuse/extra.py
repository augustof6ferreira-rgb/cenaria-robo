# etiquetas presas aos pontos da cena (rot.json sai de: ROT=1 /tmp/esp 1080 1920 0 <quadros> 1 planos.txt)
import json
R={int(k):a for k,a in json.load(open('rot.json')).items()};G={}
def etiqueta(L,tx,z,cor):
    k=(tx,z,cor)
    if k not in G:
        C=L['C'];import cv2
        def des(modo):
            S,c=L['surf'](1080,220);L['fonte'](c,z,True)
            for i,li in enumerate(tx.split('\n')):
                w=sum(c.text_extents(a)[4]+z*.04 for a in li)-z*.04;x=540-w/2
                for a in li: c.move_to(x,60+z*.34+i*z*1.12);c.text_path(a);x+=c.text_extents(a)[4]+z*.04
            if modo: c.set_source_rgba(0,0,0,.70);c.set_line_width(13);c.set_line_join(C.LINE_JOIN_ROUND);c.stroke()
            else: c.set_source_rgb(*cor);c.fill()
            return L['arr'](S)
        s=cv2.GaussianBlur(des(1),(0,0),5);t=des(0);a=t[...,3:].astype('f4')/255;G[k]=(t+s*(1-a)).clip(0,255).astype('uint8')
    return G[k]
B=(1,1,1);Q=(1,.78,.60);A=(.62,.84,1);V=(1,.55,.45)
# modo: [(texto, tamanho, cor, ponto em rot.json ou (x,y), dx, dy, começa, termina)]
E={2:[('BETELGEUSE',54,Q,0,-60,-95,.5,9),('TRÊS MARIAS',50,A,1,225,-5,1.2,9)],
 4:[('TERRA',46,A,0,20,-62,.5,3.2),('MARTE',46,V,1,-70,-58,.9,3.6),('JÚPITER',46,B,2,60,-95,3.9,9)],
 21:[('ZONA DE RISCO',50,V,0,0,-45,.5,3.3),('TERRA',50,A,2,190,0,3.6,9)],
 22:[('TERRA',50,A,0,190,0,.4,9),('LUZ DA EXPLOSÃO',50,Q,1,0,55,.6,4.2)],
 24:[('BETELGEUSE',54,Q,0,-60,-95,.2,3.0)]}
def extra(im,t,L):
    P,ss,pl=L['P'],L['ss'],L['planos'];k=max(i for i,p in enumerate(P) if t>=p-1e-4);q=pl[k];d=q[1]-q[0];s=t-q[0];m=int(q[2]);fim=1-ss(d-.14,d,s);r=R.get(int(t*30+1e-6))
    for tx,z,cor,pt,dx,dy,a,b in E.get(m,[]):
        if isinstance(pt,int):
            if not r: continue
            x,y=r[pt*2],r[pt*2+1]
        else: x,y=pt
        if x<-500: continue
        x=min(max(x+dx,190),890);y=y+dy;y=max(y,1545) if y>1400 else min(max(y,390),1270);L['bl'](im,etiqueta(L,tx,z,cor),int(x-540),int(y-60),ss(a,a+.28,s)*(1-ss(b-.3,b,s))*fim)
    if m==9:
        h=int(24*ss(0,1,min(s/(d-.25),1))**1);L['bl'](im,etiqueta(L,f'{h} h' if h<24 else '1 dia',76,B),0,1180,ss(.1,.35,s)*fim)
    return im
