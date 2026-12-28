import json
A={}
for n,k,x,y in json.load(open('rotulos.json')): A.setdefault(k,{})[n]=(x,y)
def numero(im,L,tx,y,al,z=74,cor=(1,1,1)):
    if al<=0:return
    s,c=L['surf'](1080,170);L['fonte'](c,z,True);w=c.text_extents(tx)[4];c.move_to(540-w/2,115);c.text_path(tx);c.set_source_rgba(0,0,0,.75);c.set_line_width(9);c.stroke();c.move_to(540-w/2,115);c.set_source_rgb(*cor);c.show_text(tx);L['bl'](im,L['arr'](s),0,int(y-85),al)
def extra(im,t,L):
    P,ss,S=L['P'],L['ss'],L['planos'];q=max(i for i,p in enumerate(P) if t>=p-1e-4);s=S[q];a,b=s[0],s[1];m=int(s[2]);x=(t-a)/(b-a);n=int(round(t*30));fim=ss(b,b-.25,t)
    def rot(k,tx,t0,lado,dx=0,dy=0):
        p=A.get(k,{}).get(n)
        if p: L['rotulo'](im,p[0]+dx,p[1]+dy,tx,ss(a+t0,a+t0+.4,t)*fim,lado)
    if m==8: rot('falso','vácuo falso',.35,1,10,-6);rot('real','vácuo verdadeiro',1.3,-1,-30,0)
    if m==13: rot('luz','clarão',.5,1);rot('parede','parede da bolha',1.0,1,0,26)
    if m==14:
        v=.04*min(max((x-.08)/.84,0),1);numero(im,L,f'{v:.3f} s'.replace('.',','),330,ss(a+.1,a+.4,t)*fim,92,(1,.93,.80))
    if m==16: numero(im,L,'1980',330,ss(a+.2,a+.6,t)*ss(a+2.6,a+2.2,t),100,(.85,.93,1))
    if m==19: numero(im,L,'Itália, 2024',330,ss(a+.3,a+.7,t)*fim,72,(.85,.95,1))
    if m==22: numero(im,L,'idade do universo: 11 algarismos',1235,ss(a+.3,a+.7,t)*fim,50,(1,.80,.36));numero(im,L,'prazo calculado: 140 algarismos',745,ss(a+2.2,a+2.6,t)*fim,50,(.50,.85,1))
    return im
