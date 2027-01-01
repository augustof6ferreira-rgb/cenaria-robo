"""gera uma pessoa inventada (MakeHuman/MPFB, CC0: não é ninguém de verdade), vestida, com pose ou passo animado -> .blend. Depois: malha.py saida.blend nome --giro 180 [--poses 0,16,16 --pisa]
uso: python3 gente.py homem|mulher|homem-velho saida.blend ceu|aponta|senta|anda      (outra pessoa: acrescente uma linha em R; roupa sem logotipo)
precisa de: pip install bpy, o complemento MPFB (extensions.blender.org) e os pacotes CC0 makehuman_system_assets, skins01 e skins02 (static.makehumancommunity.org) abertos na pasta de dados dele.
Depois de converter, apague da textura de pele o que a roupa cobre: o repositório é público."""
import bpy,sys,os,math,glob
from mathutils import Matrix,Vector
bpy.ops.wm.read_factory_settings(use_empty=True);bpy.ops.preferences.addon_enable(module='bl_ext.user_default.mpfb')
from bl_ext.user_default.mpfb.services.humanservice import HumanService as H
from bl_ext.user_default.mpfb.services.locationservice import LocationService as L
U=L.get_user_data();ach=lambda p:glob.glob(f'{U}/**/{p}',recursive=True)[0]
R={ # gênero, idade, músculo, peso, altura, raça, pele, cabelo, roupas
 'homem':(1,.55,.55,.5,.55,(.1,.45,.45),'young_african_male.mhmat','short02.mhclo',['male_casualsuit05.mhclo','shoes01.mhclo']),
 'mulher':(0,.5,.5,.45,.5,(.1,.6,.3),'toigo_light_skin_female_bronze.mhmat','ponytail01.mhclo',['male_casualsuit03.mhclo','shoes02.mhclo']),
 'homem-velho':(1,.8,.45,.55,.5,(.1,.8,.1),'old_caucasian_male.mhmat','short04.mhclo',['male_casualsuit01.mhclo','shoes04.mhclo']),
}
g,i,mu,pe,al,ra,pele,cab,rou=R[sys.argv[1]];pose=sys.argv[3]
B=H.create_human(macro_detail_dict=dict(gender=g,age=i,muscle=mu,weight=pe,proportions=.6,height=al,cupsize=.45,firmness=.5,race=dict(asian=ra[0],caucasian=ra[1],african=ra[2])))
A=H.add_builtin_rig(B,'game_engine');H.set_character_skin(ach(pele),B,skin_type='MAKESKIN')
for f,t in [('high-poly.mhclo','Eyes'),(cab,'Hair'),('eyebrow001.mhclo','Eyebrows'),('eyelashes01.mhclo','Eyelashes')]+[(r,'Clothes') for r in rou]:
  try:H.add_mhclo_asset(ach(f),B,asset_type=t,subdiv_levels=0,material_type='MAKESKIN')
  except Exception as e:print('FALTOU',f,repr(e)[:200])
S=bpy.context.scene;P=A.pose.bones;X,Y,Z=Vector((1,0,0)),Vector((0,1,0)),Vector((0,0,1))
if '-v' in sys.argv:print([b.name for b in P])
def gira(n,eixo,gr): # gira o osso no eixo do mundo, em torno da própria junta
  bpy.context.view_layer.update();b=P[n];h=b.head.copy();b.matrix=Matrix.Translation(h)@Matrix.Rotation(math.radians(gr),4,eixo)@Matrix.Translation(-h)@b.matrix
def zera():
  for b in P:b.matrix_basis=Matrix()
def maos(dobra=16): # dedos soltos, um pouco fechados
  bpy.context.view_layer.update()
  for s,l in((1,'l'),(-1,'r')):
    for n in('index','middle','ring','pinky'):
      bpy.context.view_layer.update();e=(P['index_01_'+l].head-P['pinky_01_'+l].head).normalized()*s
      for k in('01','02','03'):gira(f'{n}_{k}_{l}',e,SINAL*dobra*(1.25 if k!='03' else .7)*(1.15 if n in('ring','pinky') else 1))
SINAL=-1
def pernas():
  for s,l in((1,'l'),(-1,'r')):gira('thigh_'+l,Y,s*5.5);gira('foot_'+l,Y,-s*5.5)
def relaxa(braco=True):
  pernas()
  for s,l in((1,'l'),(-1,'r')):gira('upperarm_'+l,Y,s*33);gira('upperarm_'+l,X,5);gira('lowerarm_'+l,X,31);gira('lowerarm_'+l,Y,s*5);gira('hand_'+l,Z,-s*42);gira('hand_'+l,X,-4)
def passo(f):
  zera();relaxa();c=2*math.pi*f
  for l,q in(('l',0),('r',math.pi)):
    a=c+q;s=math.sin(a);co=math.cos(a);coxa=-24*s+3;jo=8+52*max(0,co)**1.5*(1 if co>0 else 0)+6*max(0,s) # s=1 pé à frente; co>0 perna vindo para a frente
    gira('thigh_'+l,X,coxa-4*max(0,co));gira('calf_'+l,X,jo);gira('foot_'+l,X,-(coxa+jo)*.55-8*max(0,s)+16*max(0,-s)*max(0,co+.3))
    gira('upperarm_'+l,X,23*s);gira('lowerarm_'+l,X,-9-12*max(0,-s))
  gira('spine_01',Z,5*math.sin(c));gira('spine_03',Z,-9*math.sin(c));gira('spine_01',X,3);gira('head',Z,4*math.sin(c))
def grava(fr):
  for b in P:
    b.keyframe_insert('location',frame=fr)
    b.keyframe_insert('rotation_quaternion' if b.rotation_mode=='QUATERNION' else 'rotation_euler',frame=fr)
if pose=='anda':
  for k in range(17):passo((k%16)/16);maos(18);grava(k)
  S.frame_start,S.frame_end=0,16
elif pose=='ceu': # em pé, olhando para o alto
  relaxa();gira('thigh_r',X,-6);gira('calf_r',X,9);gira('foot_r',X,-3);gira('spine_03',X,-7);gira('neck_01',X,-15);gira('head',X,-19);gira('head',Z,7)
elif pose=='aponta':
  relaxa();gira('upperarm_r',Y,50);gira('upperarm_r',X,-118);gira('lowerarm_r',X,8);gira('spine_03',X,-5);gira('neck_01',X,-12);gira('head',X,-14);gira('thigh_l',X,-7);gira('calf_l',X,10);gira('foot_l',X,-3)
elif pose=='senta': # sentado no chão, apoiado nos braços, olhando o céu
  for l,s in(('l',1),('r',-1)):
    gira('thigh_'+l,X,-141+s*6);gira('calf_'+l,X,120+s*5);gira('foot_'+l,X,20-s*4);gira('upperarm_'+l,Y,s*27);gira('upperarm_'+l,X,36);gira('lowerarm_'+l,X,12);gira('hand_'+l,X,-58)
  for n in('spine_01','spine_02'):gira(n,X,-13)
  gira('neck_01',X,-10);gira('head',X,-12)
if pose!='anda':maos(8 if pose=='senta' else 18)
bpy.context.view_layer.update();bpy.ops.file.pack_all();bpy.ops.wm.save_as_mainfile(filepath=os.path.abspath(sys.argv[2]))
