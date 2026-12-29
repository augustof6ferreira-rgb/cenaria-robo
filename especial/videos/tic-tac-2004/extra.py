import json
A={}
for n,k,x,y in json.load(open('rotulos.json')): A.setdefault(k,{})[n]=(x,y)
def grande(im,L,tx,y,al,z=74,x0=540,cor=(1,1,1)):
    if al<=0:return
    s,c=L['surf'](1080,190);L['fonte'](c,z);w=c.text_extents(tx)[4];c.move_to(540-w/2,95+z*.36);c.text_path(tx);c.set_source_rgba(0,0,0,.72);c.set_line_width(8);c.set_line_join(L['C'].LINE_JOIN_ROUND);c.stroke_preserve();c.set_source_rgb(*cor);c.fill();L['bl'](im,L['arr'](s),int(x0-540),int(y-95),al)
def extra(im,t,L):
    P,ss,S=L['P'],L['ss'],L['planos'];q=max(i for i,p in enumerate(P) if t>=p-1e-4);s=S[q];a,b=s[0],s[1];m=int(s[2]);D=b-a;n=int(round(t*30));fim=ss(b,b-.2,t)
    ap=lambda x,f=.3:ss(a+x,a+x+f,t)*fim
    def rot(k,tx,t0,lado,dx=0,dy=0):
        p=A.get(k,{}).get(n)
        if p: L['rotulo'](im,p[0]+dx,p[1]+dy,tx,ap(t0),lado)
    if m==6: rot('av','avião: cerca de 12 km',.3,1,40,-60);grande(im,L,'mais de 24 km',330,ap(.9),62)
    if m==10: rot('ob','objeto',.3,1,-60,70);rot('ja','caça',.6,1,-60,70)
    if m==27: 
        if (t-a)/D<.62: rot('d','cerca de 800 m',.3,1,20,-70)
    if m==15: rot('alvo','alvo a cerca de 100 km',D*.62,-1,-20,-90)
    if m==16: rot('sp','São Paulo',.2,1,10,30);rot('ca','Campinas',.9,-1,-16,-40);grande(im,L,'cerca de 100 km',330,ap(1.0),64)
    if m==20: grande(im,L,'caça comum: rastro quente',765,ap(.2),50);grande(im,L,'objeto do vídeo: sem rastro visível',945,ap(1.0),50)
    if m==21: grande(im,L,'hipótese',285,ap(.4),62)
    if m==22: grande(im,L,'2020',330,ap(.2),100)
    return im
