# lugares dos rótulos: a própria cena.c calcula (ROT=1) -> rotulos.json
import subprocess,json,os
n=int([l for l in open('planos.txt') if l[0]!='#'][-1].split()[1].split('.')[0])*30+30
r=subprocess.run(['/tmp/esp','1080','1920','0',str(n),'1','planos.txt'],capture_output=True,text=True,env={**os.environ,'ROT':'1'}).stdout
json.dump(json.loads('['+r.strip().rstrip(',')+']'),open('rotulos.json','w'));print(r.count('\n'),'pontos')
