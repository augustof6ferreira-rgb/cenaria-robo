# etiquetas de cada plano (o número é o modo da cena.c)
G={}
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
Q=(1,.90,.72);F=(.80,.93,1);B=(1,1,1)
#  modo: [(texto, tamanho, cor, x do centro, y do centro da 1ª linha, começa, termina antes do fim)]
E={4:[('1 cm³ de ar',62,B,540,1230,.4)],
 11:[('NÉVOA\n380 mil anos',52,Q,285,1395-1100+130,.5),('NOSSA ESPÉCIE\n300 mil anos',52,F,800,1395-1100+130,2.4)],
 13:[('UNIVERSO  2.700 °C',58,Q,540,470,.5),('SOL  5.500 °C',58,B,500,960,.15)],
 14:[('átomo de hidrogênio',50,F,540,1215,2.6)],
 20:[('PRIMEIRA ESTRELA',62,F,500,760,.3),('SOL',54,Q,870,1010,.6)],
 21:[('luz laranja',56,Q,540,1190,1.2)],
 26:[('vermelho: um pouco mais quente\nazul: um pouco mais frio',42,B,540,400,2.6)],
 29:[('VIA LÁCTEA',62,B,540,1230,.5)]}
def extra(im,t,L):
    P,ss,pl=L['P'],L['ss'],L['planos'];k=max(i for i,p in enumerate(P) if t>=p-1e-4);q=pl[k];d=q[1]-q[0];s=t-q[0];m=int(q[2]);fim=1-ss(d-.14,d,s)
    for tx,z,cor,x,y,a in E.get(m,[]): L['bl'](im,etiqueta(L,tx,z,cor),int(x-540),int(y-60),ss(a,a+.28,s)*fim)
    if m==17:
        n=max(2,int(round(100*ss(.1,2.7,s))));tx=f'{n} milhões de anos' if n<100 else '+ de 100 milhões de anos';L['bl'](im,etiqueta(L,tx,56,F),0,400,ss(.1,.35,s)*fim)
    if m==12:
        v=int(round((10000-7300*ss(.2,d-.1,s))/100)*100);L['bl'](im,etiqueta(L,f'{v:,}'.replace(',','.')+' °C',76,Q),0,400,ss(.08,.36,s)*fim)
    if m==22:
        u=ss(.12,.80,s/d);tx='luz laranja' if u<.33 else 'infravermelho' if u<.80 else 'micro-ondas: invisível';L['bl'](im,etiqueta(L,tx,56,Q if u<.33 else (1,.55,.45) if u<.8 else F),0,1130,ss(.05,.3,s)*fim)
    return im
