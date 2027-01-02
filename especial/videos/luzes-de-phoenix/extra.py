import json
A={}
for n,k,x,y in json.load(open('rotulos.json')): A.setdefault(k,{})[n]=(x,y)
def grande(im,L,tx,y,al,z=74):
    if al<=0:return
    s,c=L['surf'](1080,190);L['fonte'](c,z);w=c.text_extents(tx)[4];c.move_to(540-w/2,95+z*.36);c.text_path(tx);c.set_source_rgba(0,0,0,.72);c.set_line_width(8);c.set_line_join(L['C'].LINE_JOIN_ROUND);c.stroke_preserve();c.set_source_rgb(1,1,1);c.fill();L['bl'](im,L['arr'](s),0,int(y-95),al)
def extra(im,t,L):
    P,ss,S=L['P'],L['ss'],L['planos'];q=max(i for i,p in enumerate(P) if t>=p-1e-4);a,b=S[q][0],S[q][1];m=int(S[q][2]);D=b-a;n=int(round(t*30));fim=ss(b,b-.2,t)
    ap=lambda x,f=.3:ss(a+x,a+x+f,t)*fim
    def rot(k,tx,t0,lado,dx=0,dy=0):
        p=A.get(k,{}).get(n)
        if p: L['rotulo'](im,p[0]+dx,p[1]+dy,tx,ap(t0),lado)
    if m==4: grande(im,L,'Arizona, Estados Unidos',430,ss(a+.2,a+.5,t)*ss(a+D*.45,a+D*.4,t),60);rot('phx','Phoenix',D*.45,1,22,0)
    if m==6: grande(im,L,'relato: 30 a 45 m de altura',430,ap(1.2),50)
    if m==7: rot('pre','Prescott',.15,1,20,-14);rot('phx','Phoenix',.5,-1,-20,26);rot('tuc','Tucson',1.5,-1,-20,26);grande(im,L,'300 km em 30 minutos',430,ap(1.0),64)
    if m==17: rot('phx','Phoenix',.3,1,24,0);rot('jat','jatos: mais de 80 km',D*.40,-1,-90,-60)
    if m==14: # visor de filmadora inventado
        s,c=L['surf'](1080,1920);c.set_source_rgba(1,1,1,.75);c.set_line_width(5);x0,y0,x1,y1=90,400,990,1260;k=80
        for x,y,i,j in((x0,y0,1,1),(x1,y0,-1,1),(x0,y1,1,-1),(x1,y1,-1,-1)):c.move_to(x+i*k,y);c.line_to(x,y);c.line_to(x,y+j*k);c.stroke()
        L['fonte'](c,38);c.move_to(x1-120,y0+62);c.show_text('REC');c.new_path();c.arc(x1-145,y0+49,13,0,7);c.set_source_rgba(.95,.12,.08,.95 if (t-a)%1<.6 else .25);c.fill();L['bl'](im,L['arr'](s),0,0,ap(0,.2)*.9)
    return im
