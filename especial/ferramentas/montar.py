#!/usr/bin/env python3
"""uso: montar.py <pasta> <bruto.mp4> <saida.mp4>  |  montar.py <pasta> --legendas  |  montar.py <pasta> --prova saida.png t1,t2,... (usa /tmp/esp já compilado)
Legenda no estilo do canal, selos, marca, transições e o extra.py do vídeo (extra(im,t,L): desenhos próprios). Saída abaixo de 62 MB."""
import json,re,subprocess,sys,os,importlib.util,numpy as np,cv2,cairocffi as C
W,H=1080,1920;d=os.path.abspath(sys.argv[1]);os.chdir(d);J=json.load(open('tempo.json'));T,fim,P=J['T'],J['fim'],J['planos'];CFG=json.load(open('video.json'))
n_=lambda q:re.sub(r'[^\wÀ-ú-]','',q).lower()
CH=[[n_(x) for x in c.split()] if c else [] for c in CFG['chaves']]  # palavra(s) de impacto de cada fala
LEVES=set('um uma o a os as de da do dos das que e em no na por para como mais não sem seu sua este esse eu te só nem tão muito fica se já'.split())
def partir(ps): # blocos curtos que não terminam em palavra solta
    n=len(ps);best=[(0,None)]+[(1e9,None)]*n
    for j in range(1,n+1):
        for i in range(max(0,j-4),j):
            tx=' '.join(p[0] for p in ps[i:j])
            if len(tx)>24 and j-i>1: continue
            c=1+abs(len(tx)-15)*.09+(1.6 if j<n and n_(ps[j-1][0]) in LEVES else 0)+(1.2 if j-i==1 and len(tx)<7 and n>1 else 0)+sum(7 if p[0][-1] in '.!?' else 2.5 if p[0][-1] in ':,' else 0 for p in ps[i:j-1])
            if best[i][0]+c<best[j][0]: best[j]=(best[i][0]+c,i)
    o=[];j=n
    while j: i=best[j][1];o.append(ps[i:j]);j=i
    return o[::-1]
LEG=[]
for ps,ch in zip(J['palavras'],CH):
    b=[];k=0;m=len(ch);foi=not m
    while k<len(ps):
        if not foi and [n_(p[0]) for p in ps[k:k+m]]==ch: LEG+=[(x,0) for x in partir(b)] if b else [];LEG.append((ps[k:k+m],1));b=[];k+=m;foi=True;continue
        b.append(ps[k]);k+=1
    if b: LEG+=[(x,0) for x in partir(b)]
    if not foi: raise SystemExit(f'chave {ch} não está na fala: '+' '.join(p[0] for p in ps))
LEG=[[' '.join(x[0] for x in b),b[0][1]-.05,b[-1][2],k] for b,k in LEG]
for a,b in zip(LEG,LEG[1:]): a[2]=min(b[1],a[2]+.45)
LEG[-1][2]=fim
if '--legendas' in sys.argv: print(' | '.join(('*' if l[3] else '')+l[0] for l in LEG));sys.exit()
def surf(w,h): s=C.ImageSurface(C.FORMAT_ARGB32,w,h);return s,C.Context(s)
def arr(s): s.flush();return np.frombuffer(s.get_data(),np.uint8).reshape(s.get_height(),s.get_width(),4).copy()
def fonte(c,z,exo=False): c.select_font_face('Exo 2' if exo else 'Inter',C.FONT_SLANT_NORMAL,C.FONT_WEIGHT_BOLD);c.set_font_size(z)
def texto(txt,imp):
    fs=132 if imp else 60;s,c=surf(W,260)
    if imp: txt=re.sub(r'[.,:!?]+$','',txt).upper()
    sp=.11 if imp else 0;fonte(c,fs,imp);wd=sum(c.text_extents(ch)[4]+fs*sp for ch in txt)-fs*sp
    if wd>W*.88: fs*=W*.88/wd;fonte(c,fs,imp);wd=W*.88
    def path():
        x=W/2-wd/2
        for ch in txt: c.move_to(x,130+fs*.36);c.text_path(ch);x+=c.text_extents(ch)[4]+fs*sp
    path();c.set_source_rgba(0,0,0,.85 if imp else .95);c.set_line_width(7);c.set_line_join(C.LINE_JOIN_ROUND);c.stroke();sh=arr(s)
    sh=np.clip(cv2.GaussianBlur(sh,(0,0),7).astype(np.float32)*1.5,0,255);s,c=surf(W,260);fonte(c,fs,imp);path();c.set_source_rgb(.96,.97,.98);c.fill();tx=arr(s).astype(np.float32)
    if imp: g=cv2.GaussianBlur(tx,(0,0),16);g[...,2]*=.67;g[...,1]*=.82;a=np.clip(g,0,255);sh=np.clip(a+sh*(1-a[...,3:]/255),0,255)
    return np.clip(tx+sh*(1-tx[...,3:]/255),0,255).astype(np.uint8)
def pilula(txt):
    s,c=surf(760,64);fonte(c,25);w=c.text_extents(txt)[4];r=22;c.new_path();c.arc(r+2,24,r,np.pi/2,3*np.pi/2);c.arc(w+34-r,24,r,-np.pi/2,np.pi/2);c.close_path();c.set_source_rgba(0,0,0,.50);c.fill();c.move_to(18,33);c.set_source_rgba(1,1,1,.92);c.show_text(txt);return arr(s)
def bl(im,sp,x,y,al=1.):
    h,w=sp.shape[:2];x0,y0=max(x,0),max(y,0);x1,y1=min(x+w,W),min(y+h,H)
    if x1<=x0 or y1<=y0 or al<=0:return
    q=sp[y0-y:y1-y,x0-x:x1-x].astype(np.float32)*al;e=im[y0:y1,x0:x1];e[:]=np.clip(q[...,2::-1]+e*(1-q[...,3:]/255),0,255).astype(np.uint8)
ss=lambda a,b,x:(lambda u:u*u*(3-2*u))(min(max((x-a)/(b-a),0),1))
def rotulo(im,x,y,tx,al,lado=1,px=None): # texto com linha até o ponto (x,y)
    if al<=0:return
    s,c=surf(700,120);fonte(c,37);w=c.text_extents(tx)[4];X0=60 if lado>0 else 640
    c.set_source_rgba(1,1,1,.85);c.set_line_width(2.5);c.arc(X0-lado*50,60,5,0,7);c.fill();c.move_to(X0-lado*50,60);c.line_to(X0-lado*8,60);c.stroke()
    for z in (0,1):
        c.move_to(X0 if lado>0 else X0-w,71);c.text_path(tx)
        if z==0: c.set_source_rgba(0,0,0,.8);c.set_line_width(6);c.stroke()
        else: c.set_source_rgb(1,1,1);c.fill()
    bl(im,arr(s),int(x-(X0-lado*50)),int(y-60),al)
L=dict(W=W,H=H,P=P,T=T,fim=fim,J=J,ss=ss,bl=bl,arr=arr,surf=surf,fonte=fonte,rotulo=rotulo,C=C,np=np,cv2=cv2,planos=[list(map(float,l.split())) for l in open('planos.txt') if l[0]!='#'])
extra=None
if os.path.exists('extra.py'): sp_=importlib.util.spec_from_file_location('extra','extra.py');mo=importlib.util.module_from_spec(sp_);sp_.loader.exec_module(mo);extra=mo.extra
TX=[texto(l[0],l[3]) for l in LEG];SELO=[(a,pilula(tx)) for a,tx in CFG['selos']] # [[plano em que começa, texto], ...]
s,c=surf(300,50);fonte(c,25);c.move_to(300-c.text_extents('@cenariavideos')[4]-4,33);c.set_source_rgba(1,1,1,.42);c.show_text('@cenariavideos');MA=arr(s)
y=np.arange(H)/H;G=((1-.32*np.clip((.20-y)/.20,0,1)-.38*np.clip((y-.62)/.38,0,1))*256).astype(np.uint16)[:,None,None]
def quadro(im,n):
    t=n/30;q=max(i for i,p in enumerate(P) if t>=p-1e-4)
    if extra: r=extra(im,t,L);im=r if r is not None else im
    im=((im.astype(np.uint16)*G)>>8).astype(np.uint8);k=1
    for p,a,b in CFG.get('escurecer',[]): # [plano, segundos antes, segundos depois]
        if P[p]-a<t<P[p]: k=min(k,(P[p]-t)/a)
        elif P[p]<=t<P[p]+b: k=min(k,(t-P[p])/b)
    if t<.12:k=min(k,.35+.65*t/.12)
    if k<1: im=(im*max(k,0)).astype(np.uint8)
    bl(im,[z for a,z in SELO if q>=a][-1],*CFG.get('selo_pos',(46,150)),CFG.get('selo_al',1.));bl(im,MA,W-346,157)
    for (tx,a,b,imp),sp in zip(LEG,TX):
        if a<=t<b:
            u=min((t-a+.034)/.13,1);u=1-(1-u)**3;z=(1.18-.18*u) if imp else (.88+.12*u)
            if u<1: sp=cv2.warpAffine(sp,np.float32([[z,0,W/2*(1-z)],[0,z,130*(1-z)]]),(W,260),flags=cv2.INTER_LINEAR)
            bl(im,sp,0,int(H*.735)-130,u);break
    return im
if sys.argv[2]=='--prova':
    from PIL import Image
    ts=[float(a) for a in sys.argv[4].split(',')];o=Image.new('RGB',(len(ts)*300,533))
    for j,t in enumerate(ts): n=int(t*30);b=subprocess.run(['/tmp/esp',str(W),str(H),str(n),str(n+1),'1','planos.txt'],capture_output=True).stdout;o.paste(Image.fromarray(quadro(np.frombuffer(b,np.uint8).reshape(H,W,3).copy(),n)).resize((300,533),Image.LANCZOS),(j*300,0))
    o.save(sys.argv[3]);sys.exit()
kb=min(6500,int(56*8*1024*1.0/fim)-200)
r=subprocess.Popen(['ffmpeg','-v','error','-i',sys.argv[2],'-vf','scale=in_color_matrix=bt709:in_range=tv','-f','rawvideo','-pix_fmt','rgb24','-'],stdout=subprocess.PIPE)
w=subprocess.Popen(['ffmpeg','-v','error','-y','-f','rawvideo','-pix_fmt','rgb24','-s','1080x1920','-r','30','-i','-','-i','mix.wav','-vf','scale=out_color_matrix=bt709:out_range=tv','-c:v','libx264','-preset','medium','-b:v',f'{kb}k','-maxrate',f'{kb*2}k','-bufsize',f'{kb*4}k','-pix_fmt','yuv420p','-color_primaries','bt709','-color_trc','bt709','-colorspace','bt709','-c:a','aac','-b:a','192k','-shortest','-movflags','+faststart',sys.argv[3]],stdin=subprocess.PIPE)
n=0
while True:
    b=r.stdout.read(W*H*3)
    if len(b)<W*H*3:break
    w.stdin.write(quadro(np.frombuffer(b,np.uint8).reshape(H,W,3).copy(),n).tobytes());n+=1
w.stdin.close();w.wait();print(n,'quadros de',int(fim*30),f'{os.path.getsize(sys.argv[3])/1e6:.1f} MB')
