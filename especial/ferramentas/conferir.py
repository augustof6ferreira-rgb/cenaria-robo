#!/usr/bin/env python3
"""Barra o vídeo com defeito: tamanho, duração, quadros, volume, tela preta longa e imagem congelada. uso: conferir.py <pasta> <video.mp4>"""
import json,subprocess,sys,os,re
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
print('conferência:',f"{vi['nb_frames']} quadros, {mb:.1f} MB, {vol} LUFS",'|','; '.join(erro) or 'ok');sys.exit(1 if erro else 0)
