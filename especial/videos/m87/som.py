import numpy as np,wave,json,glob
from scipy.signal import butter,sosfiltfilt,sosfilt
sr=48000;J=json.load(open('tempo.json'));T=J['T'];fim=J['fim'];P=J['planos'];N=int(fim*sr);rng=np.random.default_rng(5);t=np.arange(N)/sr
def bp(x,lo,hi,o=2): return sosfiltfilt(butter(o,[lo,hi],'band',fs=sr,output='sos'),x)
voz=np.zeros(N)
for i,p in enumerate(sorted(glob.glob('voz/*.wav'))):
    f=wave.open(p);a=np.frombuffer(f.readframes(f.getnframes()),np.int16)/32768;a=np.interp(np.arange(int(len(a)*sr/f.getframerate()))/sr,np.arange(len(a))/f.getframerate(),a)
    a=sosfilt(butter(2,75,'high',fs=sr,output='sos'),a);e=np.sqrt(np.convolve(a**2,np.ones(2400)/2400,'same'));a=a*.13/np.sqrt((a[e>.03]**2).mean())
    e=np.sqrt(np.convolve(a**2,np.ones(1200)/1200,'same'))+1e-6;a*=np.where(e>.13,(.13/e)**.4,1);s=int(T[i]*sr);a=a[:N-s];voz[s:s+len(a)]+=a
env=np.convolve(np.abs(voz),np.ones(9600)/9600,'same');duck=1-.55*np.clip(env/.05,0,1)
# base: acordes lentos em ré menor, com vento grave
mus=np.zeros((N,2));L=8.0
ac=[(36.7,73.4,110,146.8,174.6),(36.7,73.4,116.5,146.8,233.1),(32.7,65.4,98,130.8,164.8),(34.6,69.3,103.8,138.6,220)]
for k in range(int(fim/L)+2):
    c=k*L;w=np.clip(1-np.abs(t-c)/L,0,1);w=w*w*(3-2*w)
    for m,f in enumerate(ac[k%4]):
        for ch,d in ((0,.997),(1,1.003)): mus[:,ch]+=w*(.30/(1+.55*m))*np.sin(2*np.pi*f*d*t+m*1.7+ch+.5*np.sin(2*np.pi*.11*t+m))
def hit(at,g=1,d=2.2):
    i=int(at*sr);n=min(int(d*sr),N-i)
    if n<=0:return
    x=np.arange(n)/sr;b=np.sin(2*np.pi*(34*x+22*(1-np.exp(-x*9))/9*3))*np.exp(-x*2.1)*np.minimum(x/.004,1);mus[i:i+n]+=(g*.62*b)[:,None]
def riser(at,d,g=1):
    a=int((at-d)*sr);a=max(a,0);n=int(at*sr)-a;x=np.arange(n)/n;y=bp(rng.standard_normal(n+4000),300,2600)[:n]*x**3*.42*g+np.sin(2*np.pi*(55*x*d+70*x**2*d/2))*x**2*.14*g;y*=np.minimum((1-x)/.01,1);mus[a:a+n]+=y[:,None]
wind=bp(rng.standard_normal(N),50,260)*.35;mus+=np.stack([wind,np.roll(wind,900)],1)*(.6+.4*np.sin(2*np.pi*.05*t))[:,None]
for a,g in ((0.02,.9),(P[1],.8),(P[2],.9),(P[4],1.1),(P[8],.7),(P[9],1),(P[11],.8),(P[12],.9),(P[14]+3.1,1.3),(P[17],1.0)): hit(a,g)
for a,d,g in ((P[4],5,1.1),(P[10],2.6,.9),(P[14]+3.1,3,1),(P[17]-.1,4.2,1.25)): riser(a,d,g)
# depois da borda: o som fica abafado; no centro, silêncio
lp=sosfiltfilt(butter(2,170,'low',fs=sr,output='sos'),mus,axis=0);k=np.clip((t-(P[14]+3.1))/1.2,0,1)*np.clip((P[17]-t)/.02,0,1);mus=mus*(1-k)[:,None]+1.5*lp*k[:,None]
mus*=np.where((t>P[17]-.12)&(t<P[17]),.0,1)[:,None]
mus/=np.percentile(np.abs(mus),99.8);mix=mus*.23*duck[:,None]+voz[:,None]*1.0
mix*=(np.minimum(t/.02,1)*np.minimum((fim-t)/.4,1))[:,None];mix=np.tanh(mix*1.25)/1.25
w=wave.open('mix.wav','wb');w.setnchannels(2);w.setsampwidth(2);w.setframerate(sr);w.writeframes((np.clip(mix,-1,1)*32000).astype('<i2').tobytes())
