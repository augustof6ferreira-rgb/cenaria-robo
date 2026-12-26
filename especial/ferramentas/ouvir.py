#!/usr/bin/env python3
"""uso: ouvir.py <pasta do vídeo>. Lê voz/*.wav + video.json (telas = texto exato de cada fala na tela) e grava tempo.json com o tempo de cada palavra."""
import wave,json,glob,re,sys,unicodedata,difflib,numpy as np
from faster_whisper import WhisperModel
d=sys.argv[1].rstrip('/');cfg=json.load(open(f'{d}/video.json'));gap=.10
n=lambda t:re.sub(r'[^a-z0-9]','',unicodedata.normalize('NFD',t.lower()).encode('ascii','ignore').decode())
M=WhisperModel('medium',device='cpu',compute_type='int8',cpu_threads=2);t=.05;T=[];PAL=[]
arq=sorted(glob.glob(f'{d}/voz/*.wav'));assert len(arq)==len(cfg['telas']),(len(arq),len(cfg['telas']))
for p,tela in zip(arq,cfg['telas']):
    f=wave.open(p);sr=f.getframerate();a=np.frombuffer(f.readframes(f.getnframes()),np.int16).astype(np.float32)/32768;dur=len(a)/sr
    b=np.interp(np.arange(int(dur*16000))/16000,np.arange(len(a))/sr,a).astype(np.float32)
    ou=[(w.word.strip(),w.start,w.end) for s in M.transcribe(b,language='pt',beam_size=5,word_timestamps=True)[0] for w in s.words]
    ws=tela.split();A=[n(w) for w in ws];B=[n(w[0]) for w in ou];ini=[None]*len(ws);fi=[None]*len(ws)
    for i,j,k in difflib.SequenceMatcher(None,A,B,autojunk=False).get_matching_blocks():
        for z in range(k): ini[i+z],fi[i+z]=ou[j+z][1:]
    igual=sum(x is not None for x in ini)/len(ws)
    i=0
    while i<len(ws): # trecho sem par (número, nome próprio): divide o espaço pelo tamanho das palavras
        if ini[i] is None:
            j=i
            while j<len(ws) and ini[j] is None:j+=1
            a0=fi[i-1] if i else (ou[0][1] if ou else 0);a1=ini[j] if j<len(ws) else (ou[-1][2] if ou else dur);c=np.cumsum([0]+[len(w)+1 for w in ws[i:j]]);c=a0+(a1-a0)*c/c[-1]
            for z in range(i,j): ini[z],fi[z]=float(c[z-i]),float(c[z-i+1])
            i=j
        else:i+=1
    T.append(t);PAL.append([[w,round(t+x,3),round(t+y,3)] for w,x,y in zip(ws,ini,fi)]);print(f'{t:6.2f} {dur:5.1f}s bate {igual:.0%}',' '.join(o[0] for o in ou),flush=True);t+=dur+gap
json.dump(dict(T=T,fim=t+.35,palavras=PAL),open(f'{d}/tempo.json','w'),ensure_ascii=False)
