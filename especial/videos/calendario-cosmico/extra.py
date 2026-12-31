# data do calendário em cada plano (pequena etiqueta em cima) e o contador do relógio
D={4:'1º JAN  00:00',6:'8 JAN',10:'1º SET',11:'2 SET',12:'30 SET',14:'OUTUBRO e NOVEMBRO',15:'17 DEZ',17:'25 DEZ',18:'30 DEZ  06:00',19:'31 DEZ',20:'31 DEZ  23:57',21:'23:59:50',22:'23:59:58',24:'80 anos = 0,2 segundo'}
G={}
def etiqueta(L,tx,z):
    if (tx,z) not in G:
        C=L['C'];S,c=L['surf'](1060,200);L['fonte'](c,z,True);w=sum(c.text_extents(a)[4]+z*.05 for a in tx)-z*.05
        def caminho():
            x=530-w/2
            for a in tx: c.move_to(x,100+z*.34);c.text_path(a);x+=c.text_extents(a)[4]+z*.05
        caminho();c.set_source_rgba(0,0,0,.55);c.set_line_width(14);c.set_line_join(C.LINE_JOIN_ROUND);c.stroke()
        import cv2;s=L['arr'](S);s=cv2.GaussianBlur(s,(0,0),5);S,c=L['surf'](1060,200);L['fonte'](c,z,True);caminho();c.set_source_rgb(1,.93,.80);c.fill();t=L['arr'](S);a=t[...,3:].astype('f4')/255;G[(tx,z)]=(t+s*(1-a)).clip(0,255).astype('uint8')
    return G[(tx,z)]
def extra(im,t,L):
    P,ss,pl=L['P'],L['ss'],L['planos'];k=max(i for i,p in enumerate(P) if t>=p-1e-4);q=pl[k];d=q[1]-q[0];s=t-q[0];m=int(q[2]);al=ss(.08,.36,s)*(1-ss(d-.14,d,s));x=L['W']//2-530
    if m==2:
        n=int(s)+1;L['bl'](im,etiqueta(L,'+'+f'{n*437:,}'.replace(',','.')+' anos',96),x,330,ss(.05,.2,s))
    elif m in D:
        tx=D[m]
        if m==24: al=ss(.7,1.1,s)*(1-ss(d-.14,d,s))
        L['bl'](im,etiqueta(L,tx,58 if len(tx)>14 else 84),x,330,al)
    return im
