// Modelo VIDA: seres de verdade (dinossauros, pessoas, astronautas: ferramentas/vivo.h) em mata cheia, na beira do lago, na Lua e em órbita. É exemplo, não é vídeo publicado.
// uso: ./esp largura altura quadro0 quadro1 passo planos.txt -> rgb24 no stdout. Compilar e rodar de dentro desta pasta, depois de abre.sh.
// planos.txt: t0 t1 | modo (0 lago dos dinossauros, 1 tiranossauro na mata, 2 pessoas no lago, 3 Lua, 4 órbita) | x0 y0 z0 | x1 y1 z1 | olhax olhay olhaz | foco0 foco1 fov
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <omp.h>
typedef struct{float x,y,z;}V;
static inline V v(float a,float b,float c){V r={a,b,c};return r;}
static inline V add(V a,V b){return v(a.x+b.x,a.y+b.y,a.z+b.z);} static inline V sub(V a,V b){return v(a.x-b.x,a.y-b.y,a.z-b.z);} static inline V mul(V a,float s){return v(a.x*s,a.y*s,a.z*s);}
static inline V mad(V a,V b,float s){return v(a.x+b.x*s,a.y+b.y*s,a.z+b.z*s);} static inline V had(V a,V b){return v(a.x*b.x,a.y*b.y,a.z*b.z);}
static inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;} static inline V cross(V a,V b){return v(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x);}
static inline float len(V a){return sqrtf(dot(a,a)+1e-18f);} static inline V norm(V a){return mul(a,1/len(a));}
static inline float cl(float x,float a,float b){return x<a?a:x>b?b:x;} static inline float ss(float a,float b,float x){x=cl((x-a)/(b-a),0,1);return x*x*(3-2*x);} static inline float mx(float a,float b,float t){return a+(b-a)*t;}
static inline V mixv(V a,V b,float t){return v(mx(a.x,b.x,t),mx(a.y,b.y,t),mx(a.z,b.z,t));}
static inline unsigned hs(int x,int y,int z){unsigned h=(unsigned)x*374761393u+(unsigned)y*668265263u+(unsigned)z*2147483647u;h=(h^(h>>13))*1274126177u;return h^(h>>16);}
static inline float h01(int x,int y,int z){return (hs(x,y,z)&0xffffff)*(1.f/16777216.f);}
static inline float noise(V p){int i=(int)floorf(p.x),j=(int)floorf(p.y),k=(int)floorf(p.z);float x=p.x-i,y=p.y-j,z=p.z-k;x=x*x*(3-2*x);y=y*y*(3-2*y);z=z*z*(3-2*z);
 #define L(a,b,t) ((a)+((b)-(a))*(t))
 return L(L(L(h01(i,j,k),h01(i+1,j,k),x),L(h01(i,j+1,k),h01(i+1,j+1,k),x),y),L(L(h01(i,j,k+1),h01(i+1,j,k+1),x),L(h01(i,j+1,k+1),h01(i+1,j+1,k+1),x),y),z);}
static inline float fbm(V p,int o){float a=.5f,s=0;for(int i=0;i<o;i++){s+=a*noise(p);p=v(p.x*2.03f+17,p.y*2.03f+5,p.z*2.03f+9);a*=.5f;}return s/(1-powf(.5f,o));}
#include "../../ferramentas/materiais.h"
#include "../../ferramentas/materiais.h"
#include "../../ferramentas/texturas.h"
#include "../../ferramentas/malha.h"
#include "../../ferramentas/luz.h"
#include "../../ferramentas/natural.h"
#include "../../ferramentas/vivo.h"
#include "../../ferramentas/planeta.h"
typedef struct{float t0,t1,modo,x0,y0,z0,x1,y1,z1,ox,oy,oz,f0,f1,fov;}Shot;
enum{LAGO,REX,GENTE,LUA,ORBITA};static int MODO=-1;
static Tx CHAO,FOLHAS,SOLO;static TxImg CEU;static Mata F;static V SOL,LUZ,CIMA,BAIXO,CAM0,CAM1;static float PIX,TEMPO;
// ---------- seres em cena: couro = tamanho da escama (0 = gente ou traje), barro = sujeira nas patas, po = poeira da Lua
typedef struct{Vivo*a;MlPos T;float couro,barro,po;}Ser;static Ser S_[12];static int NS;
static Vivo SAU,SAU2,TRI,EST,REXX,HOM,MUL,SEN,ASA,ASF;
// ---------- terreno: y = 0 é a água
static float beira(float x,float z){float n=1.5f*(noise(v(x*.22f,3,z*.22f))-.5f)+.5f*(noise(v(x*.9f,8,z*.9f))-.5f);float e=x+2.6f+.9f*sinf(z*.16f+.6f),d=(6.8f+.20f*z)-x+1.1f*sinf(z*.21f),p=z-4.3f+.10f*x,l=46-z+.12f*x;return fminf(fminf(e,d),fminf(p,l))+n;} // > 0 dentro do lago
static float alt(float x,float z){if(MODO==LUA)return .10f*(noise(v(x*.5f,2,z*.5f))-.5f)+.55f*(noise(v(x*.06f,4,z*.06f))-.5f)+(z>40?(z-40)*.06f:0);
 float b,h;if(MODO==REX){b=-3;h=.5f*(noise(v(x*.20f,2,z*.20f))-.5f)+.10f*(noise(v(x*1.1f,5,z*1.1f))-.5f)+.012f*x*x*.3f+1;return h;}
 b=beira(x,z);if(b>0)return -fminf(b*.22f,1.3f)-.02f;h=fminf(-b,14);float lado=mx(.05f,mx(.13f,.30f,ss(2,-4,x)),ss(4,11,z));h=.10f*ss(0,.5f,-b)+lado*fmaxf(h-.5f,0);return h+.09f*(noise(v(x*1.3f,5,z*1.3f))-.5f)*ss(.1f,1,-b)+.30f*(noise(v(x*.3f,9,z*.3f))-.5f)*ss(1,4,-b);}
static int livre(float x,float z,float r){for(int i=0;i<NS;i++){V o=S_[i].T.o,c=sub(v(x,0,z),o);float a=dot(c,S_[i].T.z),b=dot(c,S_[i].T.x),L=(S_[i].a->m.mx.z-S_[i].a->m.mn.z)*.34f+r,W=(S_[i].a->m.mx.x-S_[i].a->m.mn.x)*.30f+r;if(a*a/(L*L)+b*b/(W*W)<1)return 0;}return 1;}
static float trilha(float x,float z){V a=CAM0,b=sub(CAM1,CAM0);float k=cl(((x-a.x)*b.x+(z-a.z)*b.z)/(b.x*b.x+b.z*b.z+1e-4f),0,1);return hypotf(x-a.x-b.x*k,z-a.z-b.z*k);}
static float altp(float x,float z){float h=alt(x,z);if(h<.07f||trilha(x,z)<(MODO==REX?.9f:.7f)||!livre(x,z,.05f))return -99;if(MODO==REX&&fabsf(x-.10f*z*0)<1.5f+.10f*fabsf(z)&&z<10&&h01((int)(x*9),(int)(z*9),5)<.45f)return -99;return h;}
static float altb(float x,float z){float h=altp(x,z);if(MODO==GENTE&&z<4.6f&&x>-3.2f&&x<3)return -99;if(MODO==REX&&z<9.5f&&fabsf(x-.1f)<1.3f+.07f*z)return -99;if(MODO==LAGO&&z<5&&fabsf(x-2.4f)<2.2f)return -99;return h;} // arbusto não tapa o assunto
static float alta(float x,float z){float h=alt(x,z);if(h<.35f||trilha(x,z)<5.5f||!livre(x,z,2.2f))return -99;if(MODO==REX&&fabsf(x)<4.2f&&z<19)return -99;if(MODO==GENTE&&z<11&&x>-7)return -99;return h-.1f;}
// ---------- raios
static float bate_ser(V p,V d,float tm,int*qual,MlToque*h){float t=-1;for(int i=0;i<NS;i++){MlToque g;float r=ml_raio(&S_[i].a->m,&S_[i].T,p,d,t>0?t:tm,&g);if(r>0){t=r;*qual=i;*h=g;}}return t;}
static float sombra(V q,float g,int folhas,int n){V l=ml_torto(SOL,MODO==LUA?.004f:.0025f,0,1,g);for(int i=0;i<NS;i++)if(ml_anda(&S_[i].a->m,&S_[i].T,q,l,60,0,1)>0)return 0;if(MODO<LUA&&folhas&&!vg_sol(&F,q,l,n?2.2f:7))return 0;return 1;}
static float terra(V p,V d,float tm){if(d.y>0&&p.y>9)return -1;float t=0,o=0;for(int i=0;i<260&&t<tm;i++){V q=mad(p,d,t);float s=q.y-alt(q.x,q.z);if(s<.0008f+.0006f*t){for(int k=0;k<6;k++){float m=(o+t)*.5f;V w=mad(p,d,m);if(w.y<alt(w.x,w.z)+.0005f*m)t=m;else o=m;}return t;}o=t;t+=fmaxf(s*.55f,.0006f+.001f*t);if(d.y>=0&&q.y>7)break;}return -1;}
static V fundo(V d){if(MODO>=LUA)return v(0,0,0);V e=d;if(e.y<.02f)e.y=.02f;V c=tx_volta(&CEU,norm(e),MODO==GENTE?.52f:.10f,0);if(MODO==REX)return mixv(mul(c,.9f),v(.85f,.92f,.78f),.35f);{float y=.3f*c.x+.59f*c.y+.11f*c.z;c=mixv(c,v(y*.96f,y,y*1.06f),.42f);}return mixv(mul(c,MODO==GENTE?.66f:.85f),MODO==GENTE?v(.86f,.66f,.52f):v(.70f,.79f,.86f),.55f*expf(-fmaxf(d.y,0)*5));}
static V ar(V c,V d,float t){if(MODO>=LUA)return c;float k=MODO==REX?.017f:MODO==GENTE?.0050f:.0040f,ne=1-expf(-powf(t*k,1.5f));V a=MODO==REX?v(.62f,.72f,.55f):MODO==GENTE?v(.66f,.54f,.46f):v(.50f,.60f,.70f);return mixv(c,add(a,mul(LUZ,.10f*powf(cl(dot(d,SOL),0,1),6))),ne*.92f);}
static V cena(V p,V d,float*zz,int nivel){float g=h01((int)(d.x*91731),(int)(d.y*77711),(int)(d.z*51713));int q_=0;MlToque h,hp;MlPos T;const Malha*M=0;float tm=MODO==ORBITA?60:190;
 float tc=MODO==ORBITA?-1:terra(p,d,tm),t=bate_ser(p,d,tc>0?tc:tm,&q_,&h);int tp=t>0?2:tc>0?1:0;if(!tp)t=tm;else if(tp==1)t=tc;if(MODO<LUA){float a=vg_raio(&F,p,d,t,&T,&M,&hp);if(a>0){t=a;tp=3;}}
 float ta=(MODO==LAGO||MODO==GENTE)&&d.y<0&&nivel<1?-p.y/d.y:-1;
 if(ta>0&&(!tp||ta<t)){V q=mad(p,d,ta);float perto=ss(40,4,ta);V n=mt_ondas(q.x*1.1f,q.z*1.1f,TEMPO*.6f,.010f*perto+.002f),r=norm(mad(d,n,-2*dot(d,n))),f;float z2,Fr=mt_fresnel_agua(-dot(d,n),1.33f);if(r.y<.012f)r.y=.012f;V re=cena(mad(q,n,.003f),norm(r),&z2,1),in=v(.030f,.040f,.018f);if(ta<22&&mt_refrata(d,n,1/1.33f,&f)){float tf=terra(mad(q,n,-.002f),f,5);if(tf>0){V w=mad(q,f,tf),rr;float l=tx_lod(&CHAO,ta*PIX);V c=mul(tx_chao(&CHAO,w.x,w.z,l,&rr),.55f);c=had(mul(c,.9f+mt_causticas(w.x,w.z,TEMPO)*.5f),mixv(CIMA,LUZ,.30f));V a=mt_absorve(v(1.9f,1.5f,2.9f),tf*1.6f);in=add(had(c,a),had(in,sub(v(1,1,1),a)));}}
  *zz=ta;return ar(add(mul(re,Fr),mul(in,1-Fr)),d,ta);}
 if(!tp){*zz=tm;return fundo(d);}
 *zz=t;V q=mad(p,d,t),n,c;float pix=t*PIX;
 if(tp==2){Ser*s=&S_[q_];Mat a=ml_material(&s->a->m,&s->T,&h,q,d,pix,s->po,v(.16f,.155f,.15f),&n);if(s->couro>0)vv_couro(s->a,&s->T,&h,s->couro,pix,s->barro,v(.085f,.060f,.036f),&a,&n);if(MODO>=LUA)vv_traje(s->a,&s->T,&h,pix,MODO==LUA?1:.15f,v(.15f,.145f,.14f),&a,&n);V o=mad(q,n,.004f);float som=sombra(o,g,1,0),oc=ml_oclusao(&s->a->m,&s->T,o,n,s->couro>0?1.2f:.30f,4,g);if(MODO!=ORBITA)oc*=mx(.45f,1,ss(0,s->couro>0?1.3f:.35f,q.y-alt(q.x,q.z)));V r=norm(mad(d,n,-2*dot(d,n))),rf=fundo(r);
  if(MODO==LUA)rf=r.y<0?mul(v(.20f,.195f,.19f),1.2f):v(.004f,.004f,.005f);if(MODO==ORBITA)rf=r.y<-.1f?mul(v(.16f,.26f,.46f),1.1f):v(.004f,.004f,.006f);if(a.metal>.5f){float s2=powf(cl(dot(r,SOL),0,1),1800);rf=add(rf,mul(LUZ,s2*9));}
  c=ml_ilumina(a,n,d,SOL,LUZ,som,CIMA,BAIXO,rf,oc);if(!s->po&&MODO!=ORBITA)c=add(c,vv_pele(a.cor,n,SOL,LUZ,som));}
 else if(tp==3){Mat a=ml_material(M,&T,&hp,q,d,pix,0,v(0,0,0),&n);int fo=ml_folha(M,&hp);if(fo)a.rug=.62f;{float k=h01((int)(T.o.x*7),(int)(T.o.z*7),3);a.cor=had(a.cor,mixv(v(.95f,1.12f,.72f),v(1.40f,1.30f,.80f),k));}V o=mad(q,n,fo?(dot(n,SOL)<0?-.004f:.004f):fminf(.05f,.012f*(M->mx.y-M->mn.y)*T.e));if(!fo&&(M->mx.y-M->mn.y)*T.e>3)o=mad(o,SOL,.7f);float som=sombra(o,g,1,nivel),base=alt(T.o.x,T.o.z),oc=cl(.30f+.55f*(q.y-base)/fmaxf((M->mx.y-M->mn.y)*T.e*.6f,.12f),.28f,1);c=ml_ilumina(a,n,d,SOL,LUZ,som,CIMA,BAIXO,CIMA,oc);if(fo)c=add(c,ml_passa(a,n,d,SOL,mul(LUZ,.9f),som));}
 else{float e=.03f+t*PIX;n=norm(v(alt(q.x-e,q.z)-alt(q.x+e,q.z),2*e,alt(q.x,q.z-e)-alt(q.x,q.z+e)));V r;Mat a={{0,0,0},.9f,0,0,{0,0,0}};float oc=1;
  if(MODO==LUA){float l=tx_lod(&SOLO,pix);a.cor=mul(tx_chao(&SOLO,q.x,q.z,l,&r),.62f);n=tx_chao_normal(&SOLO,q.x,q.z,n,l,1);oc=.4f+.6f*r.z;}
  else{float l=tx_lod(&CHAO,pix),l2=tx_lod(&FOLHAS,pix),w=ss(.42f,.60f,fbm(v(q.x*.7f,3,q.z*.7f),4));V r2;V c1=tx_chao(&CHAO,q.x,q.z,l,&r),c2=mul(tx_chao(&FOLHAS,q.x,q.z,l2,&r2),.62f);w=ss(.35f,.65f,w+(r2.x-r.x)*.6f);a.cor=vg_longe(mixv(c1,c2,w),q.x,q.z,nivel?t+12:t);r=mixv(r,r2,w);n=tx_chao_normal(&CHAO,q.x,q.z,n,l,1-w);n=tx_chao_normal(&FOLHAS,q.x,q.z,n,l2,w);float mo=ss(.16f,.01f,q.y)*(MODO!=REX);a.cor=mul(a.cor,mx(.8f,.42f,mo));a.rug=mx(cl(.45f+.5f*r.y,.4f,1),.22f,mo);oc=(.45f+.55f*r.z)*.85f;}
  V o=mad(q,n,.006f);float som=sombra(o,g,1,nivel);for(int i=0;i<NS;i++){V k=sub(q,S_[i].T.o);float R=len(sub(S_[i].a->m.mx,S_[i].a->m.mn))*.6f;if(dot(k,k)<R*R)oc*=mx(.35f,1,ml_oclusao(&S_[i].a->m,&S_[i].T,o,n,S_[i].couro>0?1.5f:.5f,4,g));}
  c=ml_ilumina(a,n,d,SOL,LUZ,som,CIMA,BAIXO,CIMA,oc);}
 return ar(c,d,t);}
static void ser(Vivo*a,float x,float z,float giro,float afunda,float couro,float barro,float po){V n=norm(v(alt(x-.5f,z)-alt(x+.5f,z),1.6f,alt(x,z-.5f)-alt(x,z+.5f)));float y=alt(x,z);S_[NS++]=(Ser){a,ml_pos(v(x,y-afunda,z),giro,n,1),couro,barro,po};}
// ---------- monta a cena do modo. TEMPO já está certo; só o que se mexe muda a cada quadro
static void monta(int modo){MODO=modo;NS=0;
 if(modo==LAGO){SOL=norm(v(.72f,.62f,-.34f));LUZ=v(4.1f,3.7f,3.0f);CIMA=v(.44f,.53f,.50f);BAIXO=v(.09f,.095f,.06f);
  vv_pose(&SAU,TEMPO/3.2f);vv_pose(&SAU2,TEMPO/3.4f+.4f);vv_respira(&TRI,TEMPO,1);vv_respira(&EST,TEMPO+2,1);ser(&SAU,10.5f-TEMPO*1.1f*.4f,33,-78,.10f,.045f,.7f,0);ser(&SAU2,17,44,-62,.10f,.045f,.7f,0);ser(&TRI,7.4f,14.5f,-118,.04f,.030f,.8f,0);ser(&EST,-5.6f,25,128,.05f,.03f,.7f,0);}
 if(modo==REX){SOL=norm(v(-.50f,.70f,.42f));LUZ=v(3.9f,3.5f,2.75f);CIMA=v(.34f,.44f,.33f);BAIXO=v(.06f,.065f,.035f);{float m=TEMPO*.85f,a=-156*.0174533f;vv_anda(&REXX,m);ser(&REXX,1.9f+sinf(a)*m,13.0f+cosf(a)*m,-156,.06f,.036f,.9f,0);}}
 if(modo==GENTE){SOL=norm(v(-.80f,.40f,-.18f));LUZ=v(4.6f,3.4f,2.2f);CIMA=v(.44f,.42f,.40f);BAIXO=v(.09f,.075f,.045f);vv_pose(&MUL,TEMPO*.95f);ser(&MUL,.55f-.25f,2.35f+TEMPO*1.25f*.25f,12,.01f,0,0,0);ser(&HOM,1.05f,3.1f,18,.01f,0,0,0);ser(&SEN,-.55f,3.0f,26,.03f,0,0,0);}
 if(modo==LUA){SOL=norm(v(-.80f,.36f,.10f));LUZ=v(2.7f,2.66f,2.58f);CIMA=v(.012f,.012f,.014f);BAIXO=v(.10f,.098f,.094f);{float m=TEMPO*.38f,a=-158*.0174533f;vv_anda(&ASA,m);ser(&ASA,.25f+sinf(a)*m,4.2f+cosf(a)*m,-158,.02f,0,0,.12f);}}
 if(modo==ORBITA){SOL=norm(v(-.55f,.50f,-.50f));LUZ=v(2.7f,2.66f,2.58f);CIMA=v(.010f,.011f,.014f);BAIXO=v(.10f,.17f,.30f);vv_pose(&ASF,TEMPO/6);float a=TEMPO*.10f;S_[NS++]=(Ser){&ASF,ml_pos(v(.1f,-.9f,3.4f),198+TEMPO*6,norm(v(.32f+.05f*sinf(a),.9f,.22f)),1),0,0,0};}}
int main(int ac,char**av){int W=atoi(av[1]),H=atoi(av[2]),f0=atoi(av[3]),f1=atoi(av[4]),stp=atoi(av[5]);(void)ac;
 static Shot S[64];int ns=0;{FILE*g=fopen(av[6],"r");char ln[512];while(fgets(ln,512,g)){if(ln[0]=='#')continue;float*z=(float*)&S[ns];int k=0;char*tk=strtok(ln," \t\n");while(tk&&k<15){z[k++]=atof(tk);tk=strtok(0," \t\n");}if(k==15)ns++;}fclose(g);}
 CHAO=tx_abre("floresta",3.15f,.06f);FOLHAS=tx_abre("folhas",3.0f,.05f);SOLO=tx_abre("lua_solo",3.1f,.105f);
 vv_abre(&SAU,"sauropode");SAU2=vv_copia(&SAU);vv_abre(&TRI,"triceratope");vv_abre(&EST,"estegossauro");vv_abre(&REXX,"tiranossauro");vv_abre(&HOM,"homem-olhando");vv_abre(&MUL,"mulher-andando");vv_abre(&SEN,"homem-sentado");vv_abre(&ASA,"astronauta-andando");vv_abre(&ASF,"astronauta-flutuando");
 static Planeta TER;TER=pl_abre(PL_TERRA);int mata=-1,ceu=-1,plano=-1;
 size_t n_=(size_t)W*H;float*im=malloc(n_*12),*z=malloc(n_*4),*z2=malloc(n_*4),*im2=malloc(n_*12);unsigned char*o=malloc(n_*3);
 for(int fr=f0;fr<f1;fr+=stp){float s=fr/30.f;int k=0;while(k<ns-1&&s>=S[k+1].t0-1e-4f)k++;Shot*Q=&S[k];double t0_=omp_get_wtime();float e0=cl((s-Q->t0)/(Q->t1-Q->t0),0,1);int modo=(int)Q->modo;TEMPO=s-Q->t0;CAM0=v(Q->x0,0,Q->z0);CAM1=v(Q->x1,0,Q->z1);
  int mt=modo==REX?VG_ANTIGA:modo==LAGO?VG_ANTIGA:modo==GENTE?VG_BEIRA:-1;if(mt>=0&&mt!=mata){F=vg_mata(mt,altp,alta,1,5);F.c[2].alt=altb;if(modo==GENTE)F.c[1].e1=1.2f;mata=mt;}int ce=modo==GENTE?1:0;if(modo<LUA&&ce!=ceu){tx_img(&CEU,ce?TX_PASTA"ceu_tarde_volta.ppm":TX_PASTA"ceu_nuvens_volta.ppm");ceu=ce;}if(mt>=0&&plano!=k){float t_=TEMPO;TEMPO=0;monta(modo);vg_planta(&F,Q->x0,Q->z0);TEMPO=t_;plano=k;}monta(modo);
  NtCam K3[3];for(int q=0;q<3;q++){float e=(s+(q==1?-1:q==2?1:0)/60.f-Q->t0)/(Q->t1-Q->t0);V P=v(mx(Q->x0,Q->x1,e),mx(Q->y0,Q->y1,e),mx(Q->z0,Q->z1,e)),F_=norm(sub(v(Q->ox,Q->oy,Q->oz),P)),R=norm(cross(v(0,1,0),F_));K3[q]=nt_cam(P,F_,R,cross(F_,R),2*tanf(Q->fov*.5f*M_PI/180)/H);}
  V P=K3[0].P,FF=K3[0].F,R=K3[0].R,U=K3[0].U;float px=K3[0].px;PIX=px;if(modo==ORBITA)pl_poe(&TER,v(30,-118,150),150,-50+TEMPO*.25f,23.4f);
  #define RAIO(X,Y) norm(add(FF,add(mul(R,((X)-W*.5f)*px),mul(U,(H*.5f-(Y))*px))))
  #define COR(D,T) ({V d_=(D);float t_;V c_=cena(P,d_,&t_,0);if(modo==ORBITA&&t_>=59)c_=pl_cena(&TER,P,d_,SOL,v(3.0f,2.95f,2.85f),px,v(0,0,0),(t_=1e6f,&t_));T=fminf(t_,400);c_;})
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){V d=RAIO(x+.5f,y+.5f);float t;V c=COR(d,t);int i=y*W+x;im[i*3]=c.x;im[i*3+1]=c.y;im[i*3+2]=c.z;z[i]=t*dot(d,FF);}
  memcpy(im2,im,n_*12);memcpy(z2,z,n_*4);double t1_=omp_get_wtime();int lim=getenv("BORDA")?atoi(getenv("BORDA")):3;
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){int i=y*W+x,q=nt_borda(im2,z2,W,H,x,y);if(q>lim)q=lim;if(!q)continue;
   #define TT(c) mul(c,1/(1+fmaxf((c).x,fmaxf((c).y,(c).z))))
   V m=v(im2[i*3],im2[i*3+1],im2[i*3+2]);m=TT(m);for(int a=0;a<q;a++){float t;V c=COR(RAIO(x+nt_sx(a),y+nt_sy(a)),t);m=add(m,TT(c));}m=mul(m,1.f/(q+1));m=mul(m,1/(1-fminf(fmaxf(m.x,fmaxf(m.y,m.z)),.98f)));im[i*3]=m.x;im[i*3+1]=m.y;im[i*3+2]=m.z;}
  if(modo<LUA)nt_luz(im,z,W,H,px,.9f,45,1,.45f);if(modo!=ORBITA)mt_foco(im,z,W,H,mx(Q->f0,Q->f1,e0),5*W/1080.f,14*W/1080.f);nt_movimento(im,z,W,H,K3[0],K3[1],K3[2],.5f,0);Cor cg=modo>=LUA?MT_COR_NEUTRA:MT_COR_QUENTE;cg.expo=modo==GENTE?1.08f:modo==LAGO?1.22f:.95f;cg.brilho*=.6f;mt_final(im,o,W,H,cg,fr);
  if(getenv("CONTA"))fprintf(stderr,"%d: raios %.1f s, bordas %.1f s\n",fr,t1_-t0_,omp_get_wtime()-t1_);fwrite(o,1,n_*3,stdout);fflush(stdout);}
 return 0;}
