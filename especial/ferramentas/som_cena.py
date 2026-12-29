#!/usr/bin/env python3
"""SOM DA CENA: barulhos que combinam com a imagem, criados por código (sem direito autoral). Soma à trilha do som.py; não a substitui.
No video.json: som.cena = [{"som":"lava","plano":3,"desloc":0.5,"dur":4,"g":0.6}, ...]
  som      nome de uma função abaixo          plano + desloc   quando começa (ou "t" = segundos do vídeo)
  dur      segundos                           g                volume (0,2 fundo · 0,6 presente · 1 destaque)
  pan      -1 esquerda .. 1 direita           capacete         true = abafado, como ouvido de dentro do traje (use no vácuo)
  some     segundos para entrar e sair        semente          outra versão do mesmo som
No vácuo não há som no ar: use capacete, respiro, radio, coracao, tremor (vem pelo chão) e pedrinhas (batem no capacete).
Vídeo sem voz: som_cena.py <som.json> <segundos> <saida.wav> (som.json = a lista; "emenda" faz o fim continuar no começo)."""
import sys,json,wave,numpy as np
from scipy.signal import butter,sosfilt,sosfiltfilt,fftconvolve
sr=48000;pi2=2*np.pi
def F(x,a,b=None,o=2):
    if b is None: return sosfilt(butter(o,a,'low',fs=sr,output='sos'),x)
    if a is None: return sosfilt(butter(o,b,'high',fs=sr,output='sos'),x)
    return sosfilt(butter(o,[a,b],'band',fs=sr,output='sos'),x)
T=lambda n:np.arange(n)/sr
rm=lambda x,g=.16:x*g/(np.sqrt((x**2).mean())+1e-9)
def lenta(n,r,hz):  # sorteio suave, para volumes que variam
    k=int(n/sr*hz)+4;return np.interp(np.arange(n)*hz/sr,np.arange(k),r.random(k))
def grao(n,r,porseg,faz):  # muitos sons curtos espalhados
    o=np.zeros(n)
    for _ in range(max(1,int(porseg*n/sr))):
        i=r.integers(0,n);x=faz(r);m=min(len(x),n-i);o[i:i+m]+=x[:m]
    return o
# ---------- natureza
def vento(n,r): x=r.standard_normal(n);a=lenta(n,r,.7);return rm(F(x,90,420)*(.3+a)+.35*F(x,500,1400)*a**2)
def folhas(n,r): x=r.standard_normal(n);a=lenta(n,r,3)**2;b=lenta(n,r,17);return rm(F(x,1800,7500)*a*(.3+b)+.4*F(x,500,1500)*a+grao(n,r,14,lambda r:F(r.standard_normal(900),2500,9000)*np.exp(-T(900)*160)*r.random()*1.6),.10)
def insetos(n,r): t=T(n);o=0;[o:=o+np.sin(pi2*f*t+3*np.sin(pi2*31*t))*np.clip(np.sin(pi2*v*t+k),0,1)**6*lenta(n,r,.8) for k,(f,v) in enumerate([(4300,7.3),(5150,5.1),(3700,9.7)])];return rm(o,.05)
def gota(n,r):
    t=T(n);f=620+760*(1-np.exp(-t*26));p=np.cumsum(f)/sr*pi2;x=np.sin(p)*np.exp(-t*15)+.45*np.sin(p*1.51+1)*np.exp(-t*24);e=np.zeros(n)
    for d,g in((0,1),(.11,.34),(.19,.20),(.31,.12),(.47,.07)):
        k=int(d*sr)
        if k<n:e[k:]+=g*x[:n-k]
    return e*.75
def agua(n,r): x=r.standard_normal(n);return rm(F(x,300,2400)*(.4+lenta(n,r,2.2))+grao(n,r,26,lambda r:(lambda t,f:np.sin(pi2*(f*t+f*3*t*t))*np.exp(-t*38)*.9*r.random())(T(3600),r.uniform(420,1500))),.13)
def lava(n,r): x=r.standard_normal(n);return rm(F(x,28,110)*2.6*(.5+lenta(n,r,2))+.16*F(x,2500,8000)*lenta(n,r,5)+grao(n,r,3.2,lambda r:(lambda t:np.sin(pi2*(70*t+45*t*t))*np.exp(-t*9)*2.2*r.random())(T(12000)))+grao(n,r,16,lambda r:F(r.standard_normal(500),1200,7000)*np.exp(-T(500)*380)*2.2*r.random()))
def fogo(n,r): x=r.standard_normal(n);return rm(F(x,60,380)*1.6*(.5+lenta(n,r,7))+.12*F(x,3000,9000)*lenta(n,r,9)+grao(n,r,24,lambda r:F(r.standard_normal(420),1500,9000)*np.exp(-T(420)*420)*3*r.random()**2),.14)
def gelo(n,r):  # estalo com o assobio que desce, como em lago congelado
    def e(r):
        m=int(sr*r.uniform(.25,.7));t=T(m);f0=r.uniform(1800,4200);f=300+f0*np.exp(-t*r.uniform(14,34));return (np.sin(np.cumsum(f)/sr*pi2)*np.exp(-t*8)+F(r.standard_normal(m),900,8000)*np.exp(-t*90)*1.4)*r.uniform(.3,1)
    x=r.standard_normal(n);return rm(grao(n,r,3.2,e)+.35*F(x,45,130)*lenta(n,r,1.5),.14)
def pedras(n,r): return rm(grao(n,r,30,lambda r:(lambda t,f:F(r.standard_normal(len(t)),f,f*2.6)*np.exp(-t*60)*r.random()**2)(T(3000),r.uniform(260,1500))),.14)
# ---------- força
def impacto(n,r): t=T(n);p=np.cumsum(30+74*np.exp(-t*11))/sr*pi2;return np.tanh(1.5*(np.sin(p)*np.exp(-t*1.5)+.8*F(r.standard_normal(n),30,260)*np.exp(-t*3.2)*2+1.1*F(r.standard_normal(n),180,1400)*np.exp(-t*5)+.4*F(r.standard_normal(n),300,3500)*np.exp(-t*11)))*np.minimum(t/.002,1)*.8
def tremor(n,r): t=T(n);x=r.standard_normal(n);return np.tanh(rm(F(x,24,75,3)*(.5+lenta(n,r,7))+.35*F(x,90,210)*lenta(n,r,11),.34)*1.4)
def sopro(n,r):  # algo passa rápido: sobe e desce
    x=r.standard_normal(n);u=np.linspace(0,1,n);e=u**2.2*np.exp(-((u-.8)/.22)**2*(u>.8));a=F(x,200,800);b=F(x,900,4200);return rm((a*(1-u)+b*u)*e,.13)
def cresce(n,r): x=r.standard_normal(n);u=np.linspace(0,1,n);return rm((F(x,150,900)*(1-u)+F(x,700,5000)*u*.7)*u**3+.5*np.sin(np.cumsum(60+90*u**2)/sr*pi2)*u**3,.15)
def freio(n,r):  # o tempo freia: tudo desce de tom
    t=T(n);u=t/t[-1];f=34+250*np.exp(-t*3.4);p=np.cumsum(f)/sr*pi2;x=np.sin(p)+.5*np.sin(p*1.5)+.3*np.sin(p*2.01);return rm((x+.6*F(r.standard_normal(n),120,900)*np.exp(-t*4))*np.exp(-t*1.5)*np.minimum(t/.02,1),.20)
def solta(n,r): return freio(n,r)[::-1]
# ---------- dentro do traje
def respiro(n,r,ciclo=3.7):
    x=r.standard_normal(n);t=T(n);o=np.zeros(n);a=.9*F(x,650,1900)+.35*F(x,2300,3900);b=F(x,280,950)+.18*F(x,1200,2200);f=(t%ciclo)/ciclo
    puxa=np.clip(np.sin(np.pi*np.clip((f-.03)/.36,0,1)),0,1)**1.4;solta_=np.clip(np.sin(np.pi*np.clip((f-.47)/.44,0,1)**.72),0,1)**1.5;return rm(a*puxa*.8+b*solta_,.10)
def respiro_rapido(n,r): return respiro(n,r,2.1)
def coracao(n,r):
    o=np.zeros(n);t=T(int(.34*sr));
    for k in np.arange(0,n/sr,1.02):
        for d,g,f in((0,1,52),(.24,.68,60)):
            i=int((k+d)*sr);x=np.sin(pi2*(f*t+7*(1-np.exp(-t*30))/3))*np.exp(-t*17)*np.minimum(t/.006,1)*g;m=min(len(x),n-i)
            if m>0:o[i:i+m]+=x[:m]
    return np.tanh(o*2.6)*.55
def radio(n,r): x=r.standard_normal(n);a=(lenta(n,r,6)>.52)*1.;a=np.convolve(a,np.ones(500)/500,'same');return rm(np.tanh(F(x,500,2600)*4)*(.10+.5*a*lenta(n,r,23))+grao(n,r,9,lambda r:F(r.standard_normal(260),900,3600)*np.exp(-T(260)*600)*2),.055)
def pedrinhas(n,r): return grao(n,r,11,lambda r:(lambda t,f:(np.sin(pi2*f*t)+.5*np.sin(pi2*f*2.63*t))*np.exp(-t*170)*r.random()**2)(T(1700),r.uniform(1300,3600)))*.42
def tecido(n,r): x=r.standard_normal(n);a=lenta(n,r,4.5)**3;return rm(F(x,350,1700)*a*(.5+lenta(n,r,38))+.35*F(x,2200,5200)*a*lenta(n,r,60),.085)
def motor(n,r): x=r.standard_normal(n);t=T(n);return rm(F(x,40,260)*1.8+F(x,500,2400)*.45+.4*np.sin(pi2*47*t),.18)
# ---------- clima sem melodia, para vídeo sem trilha
def _nota(n,r,fs,abre):
    t=T(n);o=np.zeros(n)
    for k,f in enumerate(fs):
        for d in(-.0021,0,.0024):o+=np.sin(pi2*f*(1+d)*t+r.random()*6+.6*np.sin(pi2*.13*t+k))/(1+abre*k)*(.6+.4*np.sin(pi2*(.05+.021*k)*t+k*1.7))
    return rm(o,.13)
def clima_claro(n,r): return _nota(n,r,(73.4,146.8,220,293.7,370,440,554.4),.32)
def clima_escuro(n,r): return _nota(n,r,(36.7,55,73.4,110,130.8,164.8),.62)
def brilho(n,r): return _nota(n,r,(587.3,880,1174.7,1318.5,1760,2349.3),.35)
def capacete(x): y=F(F(x,1150),45,1150);return .8*y+.55*F(x,190,420)
def _sala(x,r,seg=1.6,q=.22): n=int(seg*sr);h=F(r.standard_normal(n),200,3800)*np.exp(-T(n)*4.2);h/=np.sqrt((h**2).sum());return x+q*fftconvolve(x,h)[:len(x)]
def aplica(lista,P,N,taxa=48000,emenda=False):
    """lista de sons -> estéreo (N, 2). P = começo de cada plano em segundos"""
    assert taxa==sr;o=np.zeros((N,2))
    for k,s in enumerate(lista):
        t=s['t'] if 't' in s else P[s['plano']]+s.get('desloc',0);n=int(s['dur']*sr);r=np.random.default_rng(s.get('semente',11+k*7));x=np.asarray(globals()[s['som']](n,r),float)
        if s.get('capacete'):x=capacete(x)
        if s.get('sala'):x=_sala(x,r,q=s['sala'])
        e=s.get('some',.25 if s['som'] not in('gota','impacto','coracao','pedrinhas','freio','solta') else .008);e=e if isinstance(e,list) else [e,e];u=T(n);x=x*np.sin(np.pi/2*np.clip(u/max(e[0],1e-3),0,1))**2*np.sin(np.pi/2*np.clip((n/sr-u)/max(e[1],1e-3),0,1))**2*s.get('g',.6)
        p=(s.get('pan',0)+1)*np.pi/4;y=np.stack([x*np.cos(p),x*np.sin(p)],1)*1.414;i=int(round(t*sr))
        if emenda:np.add.at(o,(np.arange(i,i+n)%N),y)
        else:
            a=max(0,-i);b=min(n,N-i)
            if b>a:o[i+a:i+b]+=y[a:b]
    return o
if __name__=='__main__':
    J=json.load(open(sys.argv[1]));N=int(float(sys.argv[2])*sr);L=J['cena'] if isinstance(J,dict) else J;m=aplica(L,J.get('planos',[]) if isinstance(J,dict) else [],N,emenda=isinstance(J,dict) and J.get('emenda',False))
    m*=.9/max(np.percentile(np.abs(m),99.95),1e-6);m=np.tanh(m*1.1)/1.1;w=wave.open(sys.argv[3],'wb');w.setnchannels(2);w.setsampwidth(2);w.setframerate(sr);w.writeframes((np.clip(m,-1,1)*32000).astype('<i2').tobytes());w.close();print('som da cena ok')
