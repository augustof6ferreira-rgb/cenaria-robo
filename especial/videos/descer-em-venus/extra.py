import json,os
A={}
if os.path.exists('rotulos.json'):
    for n,k,x,y in json.load(open('rotulos.json')): A.setdefault(k,{})[n]=(x,y)
def extra(im,t,L):
    P,ss,W,H,C,pl=L['P'],L['ss'],L['W'],L['H'],L['C'],L['planos']
    k=max(i for i,p in enumerate(P) if t>=p-1e-4);q=pl[k];D=q[1]-q[0];s=t-q[0];m=int(q[2]);n=int(round(t*30))
    ap=lambda a,b=.3:ss(a,a+b,s)*(1-ss(D-.15,D,s))
    def grande(tx,y,z,al,x=None):
        if al<=0:return
        S,c=L['surf'](1000,190);L['fonte'](c,z);w=c.text_extents(tx)[4];c.move_to(500-w/2,95+z*.36);c.text_path(tx);c.set_source_rgba(0,0,0,.72);c.set_line_width(8);c.set_line_join(C.LINE_JOIN_ROUND);c.stroke_preserve();c.set_source_rgb(1,1,1);c.fill();L['bl'](im,L['arr'](S),int((W/2 if x is None else x)-500),int(y-95),al)
    def segue(i,tx,a,dy,z=40):
        g=A.get(i,{}).get(n)
        if g: grande(tx,min(max(g[1]+dy,260),1250),z,ap(a),min(max(g[0],210),W-210))
    u=min(max(s/max(D-.3,.1),0),1)
    if m==6: grande(f'{62-12*ss(0,.55,u):.0f} km de altura',300,76,ap(.1,.2))
    elif m==8:
        grande('Terra: 1',268,64,ap(.15,.2));grande('Vênus: 50',962,64,ap(1.5,.25))
    elif m==10: grande(f'{50*(1-u)**1.1:.0f} km de altura',300,76,ap(.1,.2))
    elif m==13:
        grande(f'{457*ss(0,.45,u):.0f} °C',330,120,ap(.05,.2));grande('forno de casa: uns 250 °C',430,44,ap(1.5,.3))
    elif m==14: grande('= 900 m de mar',330,84,ap(1.5,.2))
    elif m==21: segue(0,'vento',.25,-150);segue(1,'pessoa andando',.5,-110)
    elif m==25: grande(f'{127*min(max(s-.15,0)/(D-.9),1):.0f} min',330,110,ap(.1,.2))
    return im
