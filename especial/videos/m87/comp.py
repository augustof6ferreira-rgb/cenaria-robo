import json,re,subprocess,sys,numpy as np,cv2,cairocffi as C
W,H=1080,1920;J=json.load(open('tempo.json'));T,fim,P=J['T'],J['fim'],J['planos'];V=json.load(open('voz.json'));NF=int(fim*30)
S=[list(map(float,l.split())) for l in open('planos.txt') if l[0]!='#']
# ---- legendas: palavras ouvidas com o texto do roteiro
FIX={'Centro':'centro','sistema':'Sistema','solar':'Solar','cenário.':'Cenaria.'}
def frase(i):
    ws=[]
    for w,a,b in V[i]['ws']:
        if w.startswith('-') and ws: ws[-1]=(ws[-1][0]+w,ws[-1][1],b);continue
        ws.append((FIX.get(w,w),a,b))
    tx=[w[0] for w in ws]
    def tr(de,para):
        n=len(de)
        for k in range(len(tx)-n+1):
            if tx[k:k+n]==de: tx[k:k+n]=para;return
        raise SystemExit((i,de,tx))
    if i==1: tr(['sai'],['sai,'])
    if i==4: tr(['sombra','é','um'],['sombra?','É','um']);tr(['luz'],['luz,'])
    if i==5: pass
    if i==6: tr(['assusta.','O'],['assusta:','o']);tr(['sóis.','E'],['sóis,','e'])
    if i==8: tr(['avermelhada'],['avermelhada,'])
    if i==9: tr(['normal'],['normal,'])
    if i==10: tr(['amanhã,'],['amanhã:']);tr(['desviar,','resta'],['desviar.','Resta'])
    if i==12: tr(['isso.','No'],['isso:','no']);tr(['M87'],['M87,']);tr(['calma'],['calma,'])
    if i==13: tr(['ver,','comenta'],['ver?','Comenta'])
    return [(x,T[i]+w[1],T[i]+w[2]) for x,w in zip(tx,ws)]
KEY={0:['nada'],1:['sai'],2:['galáxia'],3:['fogo'],4:['truque'],5:['jato'],6:['solar'],7:['macarrão'],8:['avermelhada'],9:['volta'],10:['amanhã'],11:['resiste'],12:['calma'],13:[]}
LEVES=set('um uma o a os as de da do dos das que e em no na por para como mais não sem seu sua este esse eu te só nem tão muito fica'.split())
def partir(ps): # blocos curtos que não terminam em palavra solta
    n=len(ps);best=[(0,None)]+[(1e9,None)]*n
    for j in range(1,n+1):
        for i in range(max(0,j-4),j):
            tx=' '.join(p[0] for p in ps[i:j])
            if len(tx)>24 and j-i>1: continue
            c=1+abs(len(tx)-15)*.09+(1.6 if j<n and re.sub(r'\W','',ps[j-1][0]).lower() in LEVES else 0)+(1.2 if j-i==1 and len(tx)<7 and n>1 else 0)+(2.5 if any(p[0][-1] in '.!?:,' for p in ps[i:j-1]) else 0)
            if best[i][0]+c<best[j][0]: best[j]=(best[i][0]+c,i)
    o=[];j=n
    while j: i=best[j][1];o.append(ps[i:j]);j=i
    return o[::-1]
LEG=[]
for i in range(len(V)):
    b=[];ps=frase(i);k=0
    while k<len(ps):
        q=re.sub(r'[^\wÀ-ú-]','',ps[k][0]).lower()
        if q=='sistema': LEG+=[(x,0) for x in partir(b)] if b else [];LEG.append((ps[k:k+2],1));b=[];k+=2;continue
        if q in KEY[i] and not (q=='jato' and k>8): LEG+=[(x,0) for x in partir(b)] if b else [];LEG.append(([ps[k]],1));b=[]
        else: b.append(ps[k])
        k+=1
    if b: LEG+=[(x,0) for x in partir(b)]
LEG=[[' '.join(x[0] for x in b),b[0][1]-.05,b[-1][2],k] for b,k in LEG]
for a,b in zip(LEG,LEG[1:]): a[2]=min(b[1],a[2]+.45)
LEG[-1][2]=fim
if '--txt' in sys.argv: print(' | '.join(('*' if l[3] else '')+l[0] for l in LEG));sys.exit()
def surf(w,h): s=C.ImageSurface(C.FORMAT_ARGB32,w,h);return s,C.Context(s)
def arr(s): s.flush();return np.frombuffer(s.get_data(),np.uint8).reshape(s.get_height(),s.get_width(),4).copy()
def texto(txt,imp):
    fs=132 if imp else 60
    s,c=surf(W,260)
    def face(z):
        c.select_font_face('Exo 2' if imp else 'Inter',C.FONT_SLANT_NORMAL,C.FONT_WEIGHT_BOLD);c.set_font_size(z)
    if imp: txt=re.sub(r'[.,:!?]+$','',txt).upper()
    sp=.11 if imp else 0
    face(fs);wd=sum(c.text_extents(ch)[4]+fs*sp for ch in txt)-fs*sp
    if wd>W*.88: fs*=W*.88/wd;face(fs);wd=W*.88
    def path():
        x=W/2-wd/2
        for ch in txt: c.move_to(x,130+fs*.36);c.text_path(ch);x+=c.text_extents(ch)[4]+fs*sp
    path();c.set_source_rgba(0,0,0,.95 if not imp else .85);c.set_line_width(7);c.set_line_join(C.LINE_JOIN_ROUND);c.stroke();sh=arr(s)
    sh=cv2.GaussianBlur(sh,(0,0),7);sh=np.clip(sh.astype(np.float32)*1.5,0,255)
    s,c=surf(W,260);face(fs);path();c.set_source_rgb(.96,.97,.98);c.fill();tx=arr(s).astype(np.float32)
    if imp:
        g=cv2.GaussianBlur(tx,(0,0),16)*1.0;g[...,2]*=.67;g[...,1]*=.82;a=np.clip(g,0,255);sh=np.clip(a+sh*(1-a[...,3:]/255),0,255)
    return np.clip(tx+sh*(1-tx[...,3:]/255),0,255).astype(np.uint8)
def pilula(txt):
    s,c=surf(760,64);c.select_font_face('Inter',C.FONT_SLANT_NORMAL,C.FONT_WEIGHT_BOLD);c.set_font_size(25);w=c.text_extents(txt)[4]
    r=22;c.new_path();c.arc(r+2,24,r,np.pi/2,3*np.pi/2);c.arc(w+34-r,24,r,-np.pi/2,np.pi/2);c.close_path();c.set_source_rgba(0,0,0,.50);c.fill();c.move_to(18,33);c.set_source_rgba(1,1,1,.92);c.show_text(txt);return arr(s)
def bl(im,sp,x,y,al=1.):
    h,w=sp.shape[:2];x0,y0=max(x,0),max(y,0);x1,y1=min(x+w,W),min(y+h,H)
    if x1<=x0 or y1<=y0 or al<=0:return
    q=sp[y0-y:y1-y,x0-x:x1-x].astype(np.float32)*al;d=im[y0:y1,x0:x1];d[:]=np.clip(q[...,2::-1]+d*(1-q[...,3:]/255),0,255).astype(np.uint8)
ss=lambda a,b,x:(lambda u:u*u*(3-2*u))(min(max((x-a)/(b-a),0),1))
TX=[texto(l[0],l[3]) for l in LEG]
P3=pilula('Simulação artística em 3D');PF=pilula('Foto real · EHT Collaboration (CC BY 4.0)');PG=pilula('Recriação artística da galáxia M87')
s,c=surf(300,50);c.select_font_face('Inter',C.FONT_SLANT_NORMAL,C.FONT_WEIGHT_BOLD);c.set_font_size(25);c.move_to(300-c.text_extents('@cenariavideos')[4]-4,33);c.set_source_rgba(1,1,1,.42);c.show_text('@cenariavideos');MA=arr(s)
eht=cv2.cvtColor(cv2.imread('eht.jpg'),cv2.COLOR_BGR2RGB)
def foto(t):
    x=(t-P[1])/(P[2]-P[1]);z=W/1280*(1.12+.40*x);M=np.float32([[z,0,W/2-645*z],[0,z,H*.44-590*z]]);return cv2.warpAffine(eht,M,(W,H),flags=cv2.INTER_CUBIC,borderMode=cv2.BORDER_REPLICATE)
def cam(i,t):
    q=S[i];x=min(max((t-q[0])/(q[1]-q[0]),0),1);e=x*x*(3-2*x)*.55+x*.45;return q[3]*(q[4]/q[3])**e,960/np.tan(np.radians(q[13]/2))
PL=[(.39,(190,170,150)),(.72,(235,205,150)),(1.,(110,170,255)),(1.52,(235,110,70)),(5.2,(235,190,140)),(9.58,(235,215,160)),(19.2,(150,225,235)),(30.07,(90,130,255))]
ti=T[6]+next(a for w,a,b in V[6]['ws'] if w.lower().startswith('sistema'))-.2
def solar(im,t):
    R,f=cam(10,t);real=.234*f/R;k=ss(ti+1.0,ti+2.7,t);rn=330*(real/330)**k;al=ss(ti,ti+.5,t)*(1-ss(P[11]-1.0,P[11]-.3,t))
    if al<=0:return
    s,c=surf(W,760);cx,cy=W/2,380
    for j,(au,col) in enumerate(PL):
        r=rn*au/30.07;g=ss(ti+.06*j,ti+.5+.06*j,t)
        if r<1.2:continue
        c.set_line_width(2.6 if rn>80 else 1.7);c.set_source_rgba(*[v/255 for v in col],.95*(1 if j==7 or rn>60 else .55));c.new_path();c.arc(cx,cy,r,-1.6,-1.6+2*np.pi*g);c.stroke()
        an=t*2.2/(au**.6)+j*1.3
        if rn>70: c.arc(cx+r*np.cos(an),cy+r*np.sin(an),3.2+(3 if 3<j<6 else 1),0,7);c.set_source_rgba(*[v/255 for v in col],1);c.fill()
    c.arc(cx,cy,max(2.2,rn*.022),0,7);c.set_source_rgb(1,.95,.75);c.fill()
    L=ss(ti+2.5,ti+3.0,t)
    if L>0:
        c.set_source_rgba(1,1,1,.8*L);c.set_line_width(2);c.move_to(cx+rn*.75,cy-rn*.75);c.line_to(cx+rn*.75+46,cy-rn*.75-46);c.stroke()
        c.select_font_face('Inter',C.FONT_SLANT_NORMAL,C.FONT_WEIGHT_BOLD);c.set_font_size(27);c.set_source_rgba(1,1,1,.95*L)
        for n,tx in enumerate(('Sistema Solar até Netuno,','na mesma escala')): 
            w=c.text_extents(tx)[4];c.move_to(cx-w/2,cy-rn*.75-46-40+n*32);c.show_text(tx)
    a=arr(s);g=cv2.GaussianBlur(a,(0,0),6).astype(np.float32);a=np.clip(a+g*.8*(1-a[...,3:]/255),0,255).astype(np.uint8);bl(im,a,0,960-380,al)
tn=T[8]+next(a for w,a,b in V[8]['ws'] if w.lower().startswith('para'))-.7;ts=T[8]+next(a for w,a,b in V[8]['ws'] if w.lower().startswith('sumiria'))
yy,xx=np.mgrid[-70:70,-70:70].astype(np.float32);RR=np.sqrt(xx**2+yy**2)
def nave(im,t):
    u=t-tn
    if u<0 or t>P[14]:return
    e=np.exp(-u*.74);x=W/2+5-400*e;y=905+520*e;k=ss(.6,ts-tn,u);al=min(u/.3,1)*(1-ss(ts-tn-.2,ts-tn+1.0,u))
    col=np.array([[215,240,255],[255,225,150],[255,120,40],[190,20,8]],np.float32);q=k*3;j=min(int(q),2);c_=col[j]*(1-(q-j))+col[j+1]*(q-j)
    ph=2*np.pi*3.2*(1-np.exp(-u*.55))/.55;b=.55+.45*np.cos(ph)  # a luz pisca cada vez mais devagar
    sz=1-.45*k;g=(np.exp(-RR**2/(2*(8*sz)**2))*1.4+np.exp(-RR/(19*sz))*.62*(.5+.5*b))*al*(.45+.55*b)
    X,Y=int(x),int(y);d=im[Y-70:Y+70,X-70:X+70].astype(np.float32);im[Y-70:Y+70,X-70:X+70]=np.clip(d+g[...,None]*c_*1.0,0,255).astype(np.uint8)
grad=np.ones((H,1,1),np.float32);y=np.arange(H)/H;grad[:,0,0]=1-.32*np.clip((.20-y)/.20,0,1)-.38*np.clip((y-.62)/.38,0,1)
G=(grad*256).astype(np.uint16)
def quadro(im,n):
    t=n/30
    if P[1]<=t<P[2]: im=foto(t);z=min((t-P[1])/.18,(P[2]-t)/.15,1);im=(im*z).astype(np.uint8) if z<1 else im
    im=((im.astype(np.uint16)*G)>>8).astype(np.uint8)
    d=1
    if t<P[4]: d=min(d,max(0,(P[4]-t)/.7)) if t>P[4]-.7 else d
    elif t<P[4]+.6: d=(t-P[4])/.6
    if P[17]-.35<t<P[17]: d=(P[17]-t)/.35
    if t<.12: d=.35+.65*t/.12
    if d<1: im=(im*max(d,0)).astype(np.uint8)
    if P[10]<=t<P[11]: solar(im,t)
    if P[13]<=t<P[14]: nave(im,t)
    bl(im,PF if P[1]<=t<P[2] else PG if P[3]<=t<P[4] else P3,46,150);bl(im,MA,W-346,157)
    for (tx,a,b,k),sp in zip(LEG,TX):
        if a<=t<b:
            q=min((t-a+.034)/.13,1);q=1-(1-q)**3;z=(1.18-.18*q) if k else (.88+.12*q)
            if q<1: M=np.float32([[z,0,W/2*(1-z)],[0,z,130*(1-z)]]);sp=cv2.warpAffine(sp,M,(W,260),flags=cv2.INTER_LINEAR)
            bl(im,sp,0,int(H*.735)-130,q);break
    return im
if __name__=='__main__':
    src,out=sys.argv[1:3]
    r=subprocess.Popen(['ffmpeg','-v','error','-i',src,'-vf','scale=in_color_matrix=bt709:in_range=tv','-f','rawvideo','-pix_fmt','rgb24','-'],stdout=subprocess.PIPE)
    w=subprocess.Popen(['ffmpeg','-v','error','-y','-f','rawvideo','-pix_fmt','rgb24','-s','1080x1920','-r','30','-i','-','-i','mixf.wav','-vf','scale=out_color_matrix=bt709:out_range=tv','-c:v','libx264','-preset','medium','-crf','21','-maxrate','11M','-bufsize','18M','-pix_fmt','yuv420p','-color_primaries','bt709','-color_trc','bt709','-colorspace','bt709','-c:a','aac','-b:a','192k','-shortest','-movflags','+faststart',out],stdin=subprocess.PIPE)
    n=0
    while True:
        b=r.stdout.read(W*H*3)
        if len(b)<W*H*3:break
        w.stdin.write(quadro(np.frombuffer(b,np.uint8).reshape(H,W,3).copy(),n).tobytes());n+=1
    w.stdin.close();w.wait();print(n,'quadros')
