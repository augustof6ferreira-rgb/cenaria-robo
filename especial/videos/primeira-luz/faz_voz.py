import json,uuid
C=[c['narracao'] for c in json.load(open('roteiro.json'))['roteiro']['cenas']]
G=[[0],[1],[2],[3,4],[5,6],[7,8],[9,10],[11,12],[13,14,15],[16,17],[18,19],[20,21],[22,23],[24],[25]]
F=[' '.join(C[i] for i in g) for g in G];json.dump({"voz":"Iapetus","falas":F},open('voz.json','w'),ensure_ascii=False,indent=1)
T=[]
for f in F:
    for a,b in [("quase catorze bilhões","quase 14 bilhões"),("mais de quatrocentos","mais de 400"),("Trezentos e oitenta mil anos","380 mil anos"),("cem milhões","100 milhões"),("cem vezes","100 vezes"),("mil novecentos e sessenta e quatro","1964")]: f=f.replace(a,b)
    T.append(f)
CH=["14 bilhões","400 grãos","antes das estrelas","névoa quente","farol","380 mil anos","primeiros átomos","laranja","só gás","primeira estrela","esticou","pombos","mapa real","já existia luz",""]
try: V=json.load(open('video.json'))
except Exception: V={"id":str(uuid.uuid4()),"selo_pos":[72,300],"selo_al":.7,"escurecer":[],"selos":[[0,"Simulação 3D"]],"som":{"tom":-2,"semente":83,"batidas":[],"subidas":[],"abafar":[]}}
V['telas']=T;V['chaves']=CH;json.dump(V,open('video.json','w'),ensure_ascii=False,indent=1)
