#!/usr/bin/env python3
"""Barra o vídeo com defeito: tamanho, duração, quadros, volume, tela preta longa e imagem congelada. uso: conferir.py <pasta> <video.mp4>"""
import json,subprocess,sys,os,re,numpy as np
d,v=sys.argv[1:3];fim=json.load(open(f'{d}/tempo.json'))['fim'];erro=[]
q=lambda *a:subprocess.run(a,capture_output=True,text=True)
i=json.loads(q('ffprobe','-v','error','-show_entries','stream=codec_type,width,height,nb_frames,duration','-show_entries','format=duration','-of','json',v).stdout);vi=[s for s in i['streams'] if s['codec_type']=='video'][0];mb=os.path.getsize(v)/2**20
if (vi['width'],vi['height'])!=(1080,1920): erro.append('formato')
if abs(int(vi['nb_frames'])-int(fim*30))>2: erro.append(f"quadros {vi['nb_frames']} de {int(fim*30)}")
if not any(s['codec_type']=='audio' for s in i['streams']): erro.append('sem áudio')
if mb>62: erro.append(f'{mb:.0f} MB (máximo 62)')
if not 91<=float(i['format']['duration'])<=179: erro.append('duração fora de 91 a 179 s')
s=q('ffmpeg','-i',v,'-vf','blackdetect=d=1.6:pix_th=0.04:pic_th=0.995,freezedetect=n=-62dB:d=2','-af','ebur128','-f','null','-').stderr
for a,b in re.findall(r'black_start:([\d.]+) black_end:([\d.]+)',s): erro.append(f'tela preta {a}-{b}')
for a in re.findall(r'freeze_start: ([\d.]+)',s): erro.append(f'imagem parada em {a}')
vol=float(re.findall(r'I:\s+(-?[\d.]+) LUFS',s)[-1])
if not -17<vol<-11: erro.append(f'volume {vol}')
# bloco defeituoso: área grande que fica branca ou preta em poucos quadros e volta ao que era
r=subprocess.Popen(['ffmpeg','-v','error','-i',v,'-vf','crop=1080:1060:0:220,scale=108:106','-pix_fmt','gray','-f','rawvideo','-'],stdout=subprocess.PIPE);F=np.frombuffer(r.stdout.read(),np.uint8).reshape(-1,106,108).astype(np.int16);ruim=[]
for k in (1,2,4):
    a,m,b=F[:-2*k],F[k:-k],F[2*k:];sal=(np.abs(m-a)>90)&(np.abs(m-b)>90)&(np.abs(a-b)<45);ar=sal.mean((1,2))
    for i in np.where(ar>.04)[0]: # só bloco cheio (160x160 px): bolinhas e textura passando depressa mudam muito, mas espalhado
        c=np.pad(sal[i].astype(np.int32).cumsum(0).cumsum(1),((1,0),(1,0)));w=c[16:,16:]-c[:-16,16:]-c[16:,:-16]+c[:-16,:-16]
        if w.max()>.75*256: ruim.append((i+k)/30)
P=json.load(open(f'{d}/tempo.json'))['planos'];ruim=[t for t in ruim if min(abs(t-p) for p in P)>.3] # troca de cena não conta
if ruim: erro.append(f'clarão ou bloco com defeito em {len(ruim)} pontos, de {min(ruim):.1f} a {max(ruim):.1f} s')
print('conferência:',f"{vi['nb_frames']} quadros, {mb:.1f} MB, {vol} LUFS",'|','; '.join(erro) or 'ok');sys.exit(1 if erro else 0)
