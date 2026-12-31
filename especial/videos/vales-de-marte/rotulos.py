# posição dos rótulos na tela (vem da própria câmera da cena.c). Rodar depois de planos.py: python3 rotulos.py
import subprocess,json
n=int(float([l for l in open('planos.txt') if l[0]!='#'][-1].split()[1])*30)
o=subprocess.run(['/tmp/esp','1080','1920','0',str(n),'1','planos.txt','rotulos'],capture_output=True,text=True).stdout.split('\n')
json.dump([[int(a),int(b),round(float(c)),round(float(d))] for a,b,c,d in (l.split() for l in o if l)],open('rotulos.json','w'))
