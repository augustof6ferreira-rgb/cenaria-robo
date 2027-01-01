# etiquetas presas aos pontos da cena (rot.json sai de: ROT=1 /tmp/esp 1080 1920 0 <quadros> 1 planos.txt)
import json
R={int(k):a for k,a in json.load(open('rot.json')).items()};G={}
def etiqueta(L,tx,z,cor):
    k=(tx,z,cor)
    if k not in G:
        import cv2
        C=L['C']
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
B=(1,1,1);Q=(1,.80,.60);A=(.66,.88,1)
# modo: [(texto, tamanho, cor, ponto em rot.json ou (x,y), dx, dy, começa, termina)]
E={3:[('SOL',50,Q,0,-170,0,.4,9),('NETUNO',54,A,1,0,-150,.7,9)],
 4:[('-200 °C',110,A,(540,640),0,0,2.2,9)],
 5:[('AVIÃO: 900 km/h',50,B,0,0,-210,.5,9),('VENTO: 2.000 km/h',58,A,(540,1130),0,0,1.0,9)],
 8:[('CARBONO',52,Q,0,0,0,.5,9),('HIDROGÊNIO',42,A,1,0,-120,1.0,9)],
 10:[('NUVENS',48,A,0,-170,-40,.5,9),('FLUIDO QUENTE',48,Q,1,0,-10,1.1,9),('MIOLO',46,B,2,0,-120,1.7,9)],
 12:[('2.000 °C',110,Q,(540,640),0,0,2.9,9)],
 17:[('PLÁSTICO',52,B,(540,470),0,0,.5,1.9)],
 18:[('FIO DE CABELO',54,Q,(540,470),0,0,.4,9)],
 21:[('DIAMANTE',54,A,0,0,-330,.3,9)],
 24:[('VOYAGER 2, 1989',54,B,0,0,-360,1.0,9)]}
def extra(im,t,L):
    P,ss,pl=L['P'],L['ss'],L['planos'];k=max(i for i,p in enumerate(P) if t>=p-1e-4);q=pl[k];d=q[1]-q[0];s=t-q[0];m=int(q[2]);fim=1-ss(d-.14,d,s);r=R.get(int(t*30+1e-6))
    for tx,z,cor,pt,dx,dy,a,b in E.get(m,[]):
        if isinstance(pt,int):
            if not r: continue
            x,y=r[pt*2],r[pt*2+1]
        else: x,y=pt
        if x<-500: continue
        x=min(max(x+dx,260),820);y=min(max(y+dy,390),1240);L['bl'](im,etiqueta(L,tx,z,cor),int(x-540),int(y-60),ss(a,a+.28,s)*(1-ss(b-.3,b,s))*fim)
    if m==3:
        h=min(max((s-.9)/(d-1.5),0),1)*4;L['bl'](im,etiqueta(L,f'{int(h+1e-6)} h',84,B),-230,690,ss(.7,1.0,s)*fim)
    if m==13:
        h=1+149*ss(.3,q[3]+2.3,s)**2;L['bl'](im,etiqueta(L,f'{int(h+.5)}x\no fundo do mar',66,B),0,345,ss(.2,.5,s)*fim)
    return im
