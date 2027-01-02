// E se a Terra parasse de girar? 28 planos: espaço (mundo.h), cidade (cidade.h), mar/praia/onda e gelo do polo. Modos e tempos em planos.py.
// uso: ./esp largura altura quadro0 quadro1 passo planos.txt -> rgb24 no stdout
#include <stdio.h>
#include <stdlib.h>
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
#include "../../ferramentas/texturas.h"
#include "../../ferramentas/malha.h"
#include "../../ferramentas/luz.h"
#include "../../ferramentas/natural.h"
#include "../../ferramentas/camera.h"
#include "../../ferramentas/ritmo.h"
#include "../../ferramentas/lente.h"
#include "../../ferramentas/vivo.h"
#include "../../ferramentas/cidade.h"
#include "../../ferramentas/ceu.h"
#include "../../ferramentas/planeta.h"
#include "mundo.h"
typedef struct{float t0,t1,modo;}Shot;
enum{FREIA,VOCE,TRAVA,PROMESSA,EQUADOR,AVIAO,JUNTO,ONIBUS,OLHA,ARCOS,DESLIZA,VENTANIA,PREDIOS,PRAIA,PACIFICO,ALAGADO,ANO,OESTE,MAPA,BARRIGA,ESCORRE,CINTURAO,PODE,LUA,HORA,POLO,GELO,DOIS};
enum{ESP,CID,MAR,NEV};static int GR,MODO=-1;static float PIX,TEMPO,DUR;
static Tx ASF,CAL,CON,ARE,ARM,NEVE;static TxImg CEU;static int CEUQ=-1;static float CGIRO;static Cidade C;static VgPe*BASE;static int NBASE;
static V SOL,LUZ,CIMA,BAIXO,CAR_;static float NEB,NEBH; // CAR_ = cor da névoa, NEB = densidade por metro, NEBH = altura em que cai
static int AGUA;static float NIV,ONDA_,ZF;static int CHAO_; // AGUA 1 plana, 2 onda gigante; CHAO_ 0 nada, 1 cidade, 2 areia, 3 neve
static float PESC=1,FRENTE=-1e6f,FALT=1,FDEN=0;              // parede de poeira que anda para +z (leste)
static Vivo HOM,MUL,OLH,APO;static Malha AVI,NAV,BAR,CASA,ROC,RO2;
typedef struct{const Malha*m;MlPos T;int tipo,id;V vel;V c;float R;}Obj;static Obj O_[40];static int NO; // tipo 1 gente, 2 avião, 3 carro, 4 árvore, 5 casa e barco, 6 pedra
static _Thread_local V VP_;
static int terra_firme(float x,float z){(void)x;return MODO==PREDIOS?x>-140:MODO!=PACIFICO||z>330;}
static void poe(const Malha*m,V o,float giro,V cima,float e,int tipo,int id,V vel){Obj*q=&O_[NO++];q->m=m;q->T=ml_pos(o,giro,cima,e);q->tipo=tipo;q->id=id;q->vel=vel;V c=mul(add(m->mn,m->mx),.5f);q->R=len(sub(m->mx,c))*e;q->c=add(q->T.o,mul(ml_fora(&q->T,c),e));}
static inline int perto(const Obj*o,V p,V d){V q=sub(o->c,p);float b=dot(q,d);return !(b<-o->R||dot(q,q)-b*b>o->R*o->R);}
static float bate_obj(V p,V d,float tm,int*qual,MlToque*h){float t=-1;for(int i=0;i<NO;i++){if(!perto(&O_[i],p,d))continue;MlToque g;float r=ml_raio(O_[i].m,&O_[i].T,p,d,t>0?t:tm,&g);if(r>0){t=r;*qual=i;*h=g;}}return t;}
// ---------- poeira em parede
static float frente_d(V q){if(FDEN<=0)return 0;float n=fbm(v(q.x*.0075f,q.y*.0085f-TEMPO*.25f,(q.z-FRENTE)*.0075f+TEMPO*.1f),4),n2=fbm(v(q.x*.03f,q.y*.03f-TEMPO*.5f,(q.z-FRENTE)*.03f),3);float s=FRENTE-q.z+(n-.5f)*330+(n2-.5f)*60-q.y*.25f,topo=FALT*(.55f+.9f*n)*ss(-60,260,FRENTE-q.z+120);float e=ss(-4,26,s)*ss(topo,topo-45,q.y);return e*FDEN*(.35f+1.1f*n2);}
static V parede(V p,V d,float tm,V c,float jit){if(FDEN<=0)return c;float t0=0,t1=fminf(tm,2600);if(d.z<-1e-4f)t0=fmaxf(t0,(FRENTE+190-p.z)/d.z);else if(d.z>1e-4f)t1=fminf(t1,(FRENTE+190-p.z)/d.z);else if(p.z>FRENTE+190)return c;if(d.y>1e-4f)t1=fminf(t1,(FALT*1.5f-p.y)/d.y);if(t1<=t0)return c;
 float tr=1,t=t0;V s=v(0,0,0);V sol=mixv(v(.62f,.43f,.27f),v(.80f,.58f,.37f),.5f);for(int i=0;i<64&&t<t1&&tr>.02f;i++){float ps=fmaxf(5,t*.016f)*(i<3?.6f:1);V q=mad(p,d,t+ps*jit);float a=frente_d(q);if(a>1e-5f){float o=frente_d(mad(q,SOL,38)),l=expf(-o*46)*.85f+.30f*ss(0,FALT,q.y)+.10f;float e=expf(-a*ps);s=mad(s,mul(sol,l*PESC*(.45f+.55f*cl(LUZ.x/4,0,1))),tr*(1-e));tr*=e;}t+=ps;}
 return add(mul(c,tr),s);}
static float sombra(V q,float g){V l=ml_torto(SOL,.006f,0,1,g);for(int i=0;i<NO;i++)if(perto(&O_[i],q,l)&&ml_anda(O_[i].m,&O_[i].T,q,l,300,0,1)>0)return 0;return CHAO_==1?cd_sol(&C,q,l):1;}
// ---------- chão de areia e de neve
static inline float alt_(float x,float z){if(CHAO_==2){float y=-z*.045f;y+=.10f*(noise(v(x*.11f,1,z*.16f))-.5f)+.5f*(noise(v(x*.021f,4,z*.030f))-.5f)*ss(4,40,z)+ss(-3,-26,z)*.9f;return y;}
 float y=.9f*(noise(v(x*.045f,2,z*.06f))-.5f)*ss(3,30,hypotf(x,z))+.10f*(mt_crista(v(x*.35f+z*.10f,1,z*.11f),3)-.5f);return y+ss(60,420,z)*9*noise(v(x*.006f,3,z*.006f));}
static float raio_alt(V p,V d,float tm){float t=0;if(d.y>.02f&&p.y>alt_(p.x,p.z)+3)return -1;float ant=0;for(int i=0;i<110&&t<tm;i++){V q=mad(p,d,t);float h=q.y-alt_(q.x,q.z);if(h<.0012f*t+.002f){for(int k=0;k<4;k++){float m=(ant+t)*.5f;V r=mad(p,d,m);if(r.y-alt_(r.x,r.z)<0)t=m;else ant=m;}return t;}ant=t;t+=fmaxf(h*.75f,.004f*t+.01f);}return -1;}
// ---------- onda gigante: frente íngreme andando para +z
static inline float onda_y(float x,float z,float*esp){float f=ZF+90*(noise(v(x*.0032f,1,TEMPO*.05f))-.5f)+26*(noise(v(x*.013f,7,TEMPO*.12f))-.5f),s=z-f,A=ONDA_*(.78f+.44f*noise(v(x*.0045f+3,2,1)));float g=s>0?expf(-(s*s)/(46*46)):expf(-(s*s)/(310*310));if(esp)*esp=s;
 float y=A*g;y+=(3.5f*(noise(v(x*.035f,z*.03f,TEMPO*.5f))-.5f)+9*(noise(v(x*.011f,z*.012f,TEMPO*.25f))-.5f))*(.35f+g);return y;}
static float raio_onda(V p,V d,float tm){float t=0,topo=ONDA_*1.35f,ant=0;if(p.y>topo){if(d.y>=0)return -1;t=(topo-p.y)/d.y;}for(int i=0;i<130&&t<tm;i++){V q=mad(p,d,t);if(q.y>topo&&d.y>0)return -1;if(q.z>326){if(d.z>=0)return -1;t=fmaxf(t+.5f,(325.5f-p.z)/d.z);ant=t;continue;}float h=q.y-onda_y(q.x,q.z,0);if(h<.05f+.0006f*t){for(int k=0;k<5;k++){float m=(ant+t)*.5f;V r=mad(p,d,m);if(r.y<onda_y(r.x,r.z,0))t=m;else ant=m;}return t;}ant=t;t+=fmaxf(h*.42f,.3f+.0015f*t);}return d.y<-.002f&&t<tm?fminf(t,tm):-1;}
// ---------- céus
static V aurora(V d){if(d.y<.03f)return v(0,0,0);V s=v(0,0,0);for(int i=0;i<56;i++){float h=90+(i+h01((int)(d.x*9173),(int)(d.y*7771),i)*.45f)*3.15f,t=h/(d.y+.06f),x=d.x*t,z=d.z*t;float w=noise(v(x*.006f+1,z*.006f,TEMPO*.10f))*2-1,l=x*.0105f+z*.0042f+w*1.15f+.35f*sinf(z*.011f+TEMPO*.3f),f=fabsf(l-floorf(l)-.5f);float c=expf(-f*f*260)*(.35f+.65f*noise(v(x*.055f+TEMPO*.5f,z*.055f,2)))*ss(.18f,.55f,noise(v(x*.0035f+9,z*.0035f,TEMPO*.05f)));float k=i/56.f;V cor=mixv(v(.10f,1.0f,.42f),v(.48f,.12f,.85f),ss(.25f,.95f,k));s=mad(s,cor,c*expf(-k*2.6f)*ss(0,.06f,k));}return mul(s,.21f*ss(.03f,.16f,d.y));}
static V ceu_oeste(V d){float s=cl(dot(d,SOL),-1,1),y=fmaxf(d.y,0);V z=mixv(v(.92f,.42f,.14f),v(.10f,.17f,.34f),1-expf(-y*4.6f));z=mixv(z,v(1.0f,.62f,.25f),.55f*powf(fmaxf(s,0),9)*expf(-y*3));float n=fbm(v(d.x/(y+.14f)*1.3f+TEMPO*.05f,2,d.z/(y+.14f)*.9f),5),k=ss(.50f,.72f,n)*ss(.015f,.10f,y);z=mixv(z,mixv(v(1.25f,.52f,.24f),v(.42f,.26f,.30f),ss(.1f,.5f,y)),k*.75f);float a=acosf(s);z=add(z,mul(LUZ,9*ss(.0165f,.0145f,a)+.10f*expf(-a*9)));return mul(z,.72f);}
static V fundo(V d){if(GR==ESP)return v(0,0,0);if(GR==NEV){V c=mixv(v(.012f,.022f,.034f),v(.0035f,.006f,.014f),ss(0,.5f,d.y));return add(add(c,ce_via(d,PIX,.55f)),aurora(d));}if(MODO==OESTE)return ceu_oeste(d);
 V e=d;if(e.y<.012f)e.y=.012f;e=norm(e);V c=tx_volta(&CEU,e,CGIRO,0);float y=.3f*c.x+.59f*c.y+.11f*c.z;c=mixv(c,v(y*.96f,y,y*1.07f),.45f);if(MODO==ALAGADO){float s=cl(dot(d,SOL),0,1),a=acosf(s);c=mul(mixv(c,had(c,v(1.15f,.98f,.78f)),.6f),.75f);c=add(c,mul(LUZ,7*ss(.022f,.018f,a)+.30f*powf(s,90)+.10f*powf(s,10)));}
 c=mul(c,MODO==PACIFICO?.42f:MODO==TRAVA||MODO==DESLIZA||MODO==PREDIOS?.55f:.85f);return mixv(c,CAR_,(NEB>.002f||MODO==AVIAO?1:.80f)*expf(-fmaxf(d.y,0)*(NEB>.002f?3.2f:6.5f)));}
static V ar(V c,V d,float t,V p){if(GR==ESP||NEB<=0)return c;float b=1/NEBH,k=d.y*b,i=fabsf(k*t)<1e-3f?t:(1-expf(-cl(k*t,-30,30)))/k,f=expf(-NEB*expf(-b*fmaxf(p.y,0))*i);V a=add(CAR_,mul(LUZ,.07f*powf(cl(dot(d,SOL),0,1),7)));if(t>2e4f&&MODO!=AVIAO)return c;return mixv(a,c,f);}
static V cena(V p,V d,float*zz,int nivel){float g=h01((int)(d.x*91731),(int)(d.y*77711),(int)(d.z*51713)),tm=GR==ESP?900:MODO==AVIAO?60000:MODO==PACIFICO||MODO==VENTANIA?3500:GR==MAR?5000:GR==NEV?900:1500,t=tm;int q_=0,tp=0,tc=0,kp=0;MlToque h,hc;MlPos T;const Malha*M=0;VP_=v(0,0,0);
 if(CHAO_==1){float a=cd_piso(p,d,&kp);if(a>0&&a<t){V q=mad(p,d,a);if(MODO!=PACIFICO||q.z>326){t=a;tp=1;}}float r;int k=cd_raio(&C,p,d,t,&r,&T,&M,&hc);if(k){t=r;tp=2;tc=k;}}
 if(CHAO_>=2){float a=raio_alt(p,d,t);if(a>0&&a<t){t=a;tp=CHAO_==2?6:7;}}
 {float a=bate_obj(p,d,t,&q_,&h);if(a>0){t=a;tp=3;}}
 if(AGUA==1&&d.y<0&&p.y>NIV){float a=(NIV-p.y)/d.y;if(a<t){t=a;tp=5;}}if(AGUA==2){float a=raio_onda(p,d,t);if(a>0&&a<t){t=a;tp=8;}}
 *zz=t;if(!tp){*zz=tm>=900&&GR!=ESP?3e4f:tm;V c=GR==ESP?v(0,0,0):fundo(d);return nivel?c:parede(p,d,3e4f,c,g);}V q=mad(p,d,t),n=v(0,1,0),c,em=v(0,0,0);float pix=t*PIX;
 if(tp==5){ // mar plano
  float pe=ss(MODO==AVIAO?6000:500,MODO==AVIAO?400:10,t);if(MODO==AVIAO)n=norm(add(mt_ondas(q.x*.012f,q.z*.012f,TEMPO*.3f,.05f*pe+.014f),mul(mt_ondas(q.x*.07f,q.z*.07f,TEMPO*.7f,.04f*pe),.6f)));else n=norm(add(mt_ondas(q.x*.10f,q.z*.10f,TEMPO*.45f,.030f*pe+.014f),mul(mt_ondas(q.x*.8f,q.z*.8f,TEMPO*1.0f,.020f*pe),.6f)));
  V r=norm(mad(d,n,-2*dot(d,n)));if(r.y<.01f)r.y=.01f;r=norm(r);float z2,F=mt_fresnel_agua(-dot(d,n),1.33f);V re=nivel<1&&MODO!=AVIAO&&t<700?cena(mad(q,n,.02f),r,&z2,1):fundo(r);VP_=v(0,0,0);float br=powf(cl(dot(r,SOL),0,1),MODO==AVIAO?220:420);V fu=MODO==ALAGADO?v(.060f,.050f,.034f):MODO==AVIAO?v(.010f,.040f,.060f):v(.012f,.050f,.060f);
  if(CHAO_==2&&MODO!=AVIAO){float pr=NIV-alt_(q.x,q.z),w=fbm(v(q.x*.55f+TEMPO*.2f,1,q.z*.9f-TEMPO*.5f),4);V tr=mt_absorve(v(1.1f,.42f,.34f),pr*2.4f/fmaxf(-d.y,.25f)*.5f);V ar_=mul(had(v(.30f,.235f,.155f),add(mul(LUZ,SOL.y),CIMA)),.45f);fu=add(had(ar_,tr),had(v(.018f,.085f,.090f),sub(v(1,1,1),tr)));
   float es=ss(.34f,.04f,pr+(w-.5f)*.45f)*ss(.42f,.60f,w+.25f*ss(.20f,0,pr));es=fmaxf(es,ss(.62f,.74f,fbm(v(q.x*.16f,q.z*.34f-TEMPO*.8f,2),4))*.55f*ss(60,8,t));V ec=mul(add(mul(LUZ,.6f*SOL.y+.2f),CIMA),.34f);c=add(add(mul(re,F),mul(fu,1-F)),mul(LUZ,br*9*F));return ar(mixv(c,ec,es),d,t,p);}
  c=add(add(mul(re,F),mul(fu,1-F)),mul(LUZ,br*1.6f*F*6));
  if(MODO==AVIAO){float a1=fabsf(q.x-760),a2=fabsf(q.x-560);float s1=expf(-a1*a1/300)+.10f*expf(-a1*.02f),s2=expf(-a2*a2/200)+.08f*expf(-a2*.02f);float u1=(q.z-TEMPO*464)/620,u2=(q.z-TEMPO*250)/620;u1-=floorf(u1);u2-=floorf(u2);float b1=ss(1,.90f,u1),b2=ss(1,.90f,u2);c=add(c,mul(v(1,.48f,.10f),s1*(.18f+3.6f*b1*powf(u1,7))));c=add(c,mul(v(.25f,.70f,1),s2*(.14f+2.9f*b2*powf(u2,7))));}
  return ar(nivel?c:parede(p,d,t,c,g),d,t,p);}
 if(tp==8){float s,e=.5f+t*.0012f;n=norm(v(onda_y(q.x-e,q.z,0)-onda_y(q.x+e,q.z,0),2*e,onda_y(q.x,q.z-e,0)-onda_y(q.x,q.z+e,0)));float y=onda_y(q.x,q.z,&s),k=cl(y/(ONDA_*1.1f),0,1);V n2=norm(add(n,mul(mt_ondas(q.x*.10f,(q.z+q.y)*.10f,TEMPO*.9f,.10f*ss(1500,100,t)+.02f),.55f)));
  V r=norm(mad(d,n2,-2*dot(d,n2)));if(r.y<.01f)r.y=.01f;r=norm(r);float F=mt_fresnel_agua(-dot(d,n2),1.33f);V fu=add(v(.010f,.042f,.050f),mul(v(.040f,.20f,.17f),ss(.35f,1,k)*ss(60,-20,s)*.9f));
  float desce=fbm(v(q.x*.050f,(s-TEMPO*10)*.016f+y*.012f,3),5),fi=fbm(v(q.x*.22f,y*.07f+TEMPO*1.1f,s*.05f),4),es=ss(.80f,.97f,k+(desce-.5f)*.34f);es=fmaxf(es,ss(.50f,.64f,desce)*ss(.10f,.5f,k)*(.35f+.65f*ss(.38f,.60f,fi)));es=fmaxf(es,ss(30,62,s+(fi-.5f)*46)*ss(150,80,s)*.95f);es=fmaxf(es,.6f*ss(.62f,.72f,fbm(v(q.x*.03f,q.z*.05f,TEMPO*.2f),5)));
  float lz=cl(dot(n,SOL)*.8f+.25f,0,1);V ec=mul(add(mul(LUZ,lz),CIMA),.30f*(.6f+.7f*fi));c=add(mul(fundo(r),F),mul(fu,(1-F)*(.9f+lz)));return ar(mixv(c,ec,cl(es,0,1)),d,t,p);}
 Mat a={{0,0,0},.9f,0,0,{0,0,0}};float oc=1,refl=0;int carro=0;
 if(tp==1){V r;if(kp==1){float l=tx_lod(&ASF,pix);c=tx_chao(&ASF,q.x,q.z,l,&r);a.rug=cl(.50f+.45f*r.y,.3f,1);c=cd_asfalto(c,q.x,q.z,&a.rug);n=tx_chao_normal(&ASF,q.x,q.z,n,l,1);float guia=fmaxf(CD_ASF-fabsf(cd_f(q.x)),CD_ASF-fabsf(cd_f(q.z)));c=mul(c,mx(.55f,1,ss(0,.45f,guia)));}
  else if(kp==4){V f=fabsf(cd_f(q.x))<CD_ASF+.02f?v(0,0,1):v(1,0,0);c=v(.34f,.33f,.31f);n=norm(add(v(0,.3f,0),mul(f,dot(f,d)>0?-1:1)));r=v(.5f,.5f,1);}
  else{const Tx*X=kp==2?&CAL:&CON;float l=tx_lod(X,pix);c=mul(tx_chao(X,q.x,q.z,l,&r),.85f);a.rug=cl(.5f+.4f*r.y,.4f,1);n=tx_chao_normal(X,q.x,q.z,n,l,1);float b=fminf(fabsf(fabsf(cd_f(q.x))-CD_ASF),fabsf(fabsf(cd_f(q.z))-CD_ASF));if(b<.16f&&kp==2)c=mixv(c,v(.36f,.35f,.33f),.8f);}
  if(NEB>.002f||MODO==PREDIOS){float pz=ss(.35f,.65f,fbm(v(q.x*.35f,2,q.z*.12f),4));c=mixv(c,v(.33f,.25f,.17f),.55f*pz);}a.cor=c;oc=.5f+.5f*r.z;
  for(int i=0;i<C.ncar&&t<60;i++){const CdCarro*k=&C.car[i];V e=sub(q,k->o);float x=fabsf(e.x*k->f.z-e.z*k->f.x)-.92f,z=fabsf(e.x*k->f.x+e.z*k->f.z)-k->l;float w=hypotf(fmaxf(x,0),fmaxf(z,0));if(w<.5f)oc*=mx(.16f,1,ss(-.25f,.45f,w>0?w:fmaxf(x,z)));}
  for(int i=0;i<NO;i++)if(O_[i].tipo==3&&O_[i].T.o.y<.4f){V e=ml_dentro(&O_[i].T,q);float x=fabsf(e.x)-.92f,z=fabsf(e.z)-O_[i].m->mx.z,w=hypotf(fmaxf(x,0),fmaxf(z,0));if(w<.5f)oc*=mx(.20f,1,ss(-.25f,.45f,w>0?w:fmaxf(x,z)));}}
 else if(tp==6){V r,r2;float l=tx_lod(&ARE,pix),l2=tx_lod(&ARM,pix),e=.03f+pix,mo=MODO==PRAIA?ss(8.5f,11.5f,q.z+.8f*noise(v(q.x*.4f,2,q.z*.2f))):ss(3.0f,5.5f,q.z);n=norm(v(alt_(q.x-e,q.z)-alt_(q.x+e,q.z),2*e,alt_(q.x,q.z-e)-alt_(q.x,q.z+e)));V c1=mul(tx_chao(&ARE,q.x,q.z,l,&r),1.05f),c2=mul(tx_chao(&ARM,q.x,q.z,l2,&r2),.80f);a.cor=mixv(c1,c2,mo);n=tx_chao_normal(&ARE,q.x,q.z,n,l,1-mo);n=tx_chao_normal(&ARM,q.x,q.z,n,l2,mo*.8f);oc=.5f+.5f*mx(r.z,r2.z,mo);
  float po=mo*ss(.50f,.40f,fbm(v(q.x*.11f,6,q.z*.28f),4)+.03f*r2.x);a.rug=mx(.9f,mx(.42f,.06f,po),mo);a.cor=mul(a.cor,1-.35f*po);n=norm(mixv(n,v(0,1,0),.94f*po));refl=.30f*mo+.7f*po;if(refl>0)a.metal=0;for(int i=0;i<NO;i++)if(O_[i].tipo!=2){V k=sub(q,O_[i].T.o);if(dot(k,k)<O_[i].R*O_[i].R*1.6f)oc*=mx(.4f,1,ml_oclusao(O_[i].m,&O_[i].T,mad(q,n,.02f),n,O_[i].tipo==1?.5f:1.8f,4,g));}}
 else if(tp==7){V r;float l=tx_lod(&NEVE,pix),e=.02f+pix;n=norm(v(alt_(q.x-e,q.z)-alt_(q.x+e,q.z),2*e,alt_(q.x,q.z-e)-alt_(q.x,q.z+e)));a.cor=mul(tx_chao(&NEVE,q.x,q.z,l,&r),1.0f);a.rug=.55f;n=tx_chao_normal(&NEVE,q.x,q.z,n,l,.8f);oc=.55f+.45f*r.z;V k=sub(q,O_[0].T.o);if(NO&&dot(k,k)<4)oc*=mx(.35f,1,ml_oclusao(O_[0].m,&O_[0].T,mad(q,n,.01f),n,.6f,5,g));}
 else if(tp==2){a=ml_material(M,&T,&hc,q,d,pix,0,v(0,0,0),&n);
  if(tc==1){a.metal=0;float y=.3f*a.cor.x+.59f*a.cor.y+.11f*a.cor.z,id=h01(hc.id,3,9);if(fabsf(n.y)<.3f&&(y<.06f||a.cor.z>a.cor.x*1.18f)){a.rug=.07f;refl=.9f;}a.cor=had(a.cor,mixv(v(.92f,.90f,.86f),v(1.10f,1.06f,1.0f),id));a.cor=mul(a.cor,1.15f);oc=mx(.45f,1,ss(0,9,q.y));if(MODO==ALAGADO){float su=ss(5,0,q.y-NIV-4*noise(v(q.x*.2f,1,q.z*.2f)));a.cor=mixv(a.cor,v(.17f,.13f,.09f),.25f+.6f*su);refl*=1-su;}if(MODO==PREDIOS)a.cor=mixv(a.cor,v(.30f,.23f,.16f),.35f);}
  else if(tc==2)carro=1;else if(tc==3)a.metal=.3f;else{if(ml_folha(M,&hc)){a.rug=.6f;a.cor=mul(a.cor,1.15f);}oc=cl(.4f+.2f*(q.y-1.5f),.35f,1);}}
 else{const Obj*o=&O_[q_];VP_=o->vel;a=ml_material(o->m,&o->T,&h,q,d,pix,o->tipo==5&&MODO!=PRAIA?.3f:0,v(.3f,.23f,.16f),&n);M=o->m;T=o->T;hc=h;hc.id=o->id;if(o->tipo==3)carro=1;else{a.metal=fminf(a.metal,.6f);if(o->tipo==2){refl=.6f;a.rug=fminf(a.rug,.28f);}oc=o->tipo==2?1:mx(.5f,1,ss(0,1.2f,q.y-(CHAO_>=2?alt_(q.x,q.z):0)));if(o->tipo==4&&ml_folha(M,&h))tc=4;if(o->tipo==5&&nivel<1)oc*=ml_oclusao(o->m,&o->T,mad(q,n,.02f),n,1.5f,3,g);}}
 if(carro){V l=ml_dentro(&T,q);int vd=(int)M->mat[M->mt[hc.tri]*6+5]<0;a.cor=cd_tinta(a.cor,hc.id);a.metal=0;a.rug=vd?.05f:.22f;refl=vd?1:.75f;oc=mx(.25f,1,ss(.05f,.9f,l.y));}
 int folha=(tp==2&&tc==4&&ml_folha(M,&hc))||(tp==3&&tc==4);float som=dot(n,SOL)>0||folha?sombra(mad(q,n,folha&&dot(n,SOL)<0?-.01f:fminf(.02f+.00004f*t,.05f)),g):0;V rf=CIMA;
 if(refl>0&&a.rug<.5f){V r=norm(mad(d,n,-2*dot(d,n)));float z2;if((tp==1||tp==6)&&r.y<.02f)r=norm(v(r.x,.02f,r.z));V gv=VP_;rf=nivel<1&&t<220&&MODO!=VOCE&&MODO!=VENTANIA?cena(mad(q,n,.03f),r,&z2,1):fundo(r);VP_=gv;}
 c=ml_ilumina(a,n,d,SOL,LUZ,som,CIMA,BAIXO,rf,oc);if(folha)c=add(c,ml_passa(a,n,d,SOL,LUZ,som));if(tp==3&&O_[q_].tipo==1)c=add(c,vv_pele(a.cor,n,SOL,LUZ,som));
 if(carro&&refl<1||(tp==6&&refl>0)){float f=.04f+.96f*powf(1-cl(-dot(n,d),0,1),5);c=add(c,mul(rf,f*(carro?.8f:refl)));}
 if(tp==7){V re=norm(add(d,mul(n,-2*dot(d,n))));float br=powf(h01((int)floorf(q.x*160),(int)floorf(q.z*160),3),90)*ss(9,2,t);c=add(c,mul(add(aurora(norm(v(re.x,fabsf(re.y)+.1f,re.z))),v(.02f,.03f,.04f)),.16f+3*br));}
 c=add(c,em);return ar(nivel?c:parede(p,d,t,c,g),d,t,p);}
// ---------- monta a cena de cada modo no tempo TEMPO
static void limpa(void){NO=0;AGUA=0;CHAO_=0;NEB=0;NEBH=400;PESC=1;FDEN=0;FRENTE=-1e6f;CGIRO=.1f;CAR_=v(.60f,.66f,.74f);CA_A=1;NOITE_=.035f;KMAR=CA_E=CA_P=BORN=BORC=PO_=EQ=ANEIS=ALVF=FLUI=0;NUV=1;ACESO=1;TER.lonn=0;SOL=norm(v(-.45f,.35f,-.80f));LUZ=v(2.75f,2.68f,2.55f);}
static float TB=1.05f; // instante em que a Terra para, no 1º plano
static V tomba(float a,float b){return norm(v(sinf(a)*cosf(b),cosf(a),sinf(a)*sinf(b)));}
static void carro_(int k,V o,float giro,V cima,V vel,int id){poe(&C.c[k],o,giro,cima,1,3,id*16+k,vel);}
static void monta(int modo){MODO=modo;limpa();float t=TEMPO,e=cl(t/DUR,0,1);V y=v(0,1,0),z0=v(0,0,0);
 GR=modo==AVIAO||modo==PRAIA||modo==OESTE?MAR:modo==GELO?NEV:modo==VOCE||modo==TRAVA||modo==JUNTO||modo==ONIBUS||modo==OLHA||modo==DESLIZA||modo==VENTANIA||modo==PREDIOS||modo==PACIFICO||modo==ALAGADO?CID:ESP;
 if(GR==CID){CHAO_=1;SOL=norm(v(.50f,.62f,-.42f));LUZ=v(4.3f,3.9f,3.3f);CIMA=v(.46f,.54f,.66f);BAIXO=v(.15f,.145f,.135f);NEB=.0008f;}
 #define PO_LUZ SOL=norm(v(.62f,.42f,.30f));LUZ=v(3.6f,2.7f,1.8f);CIMA=v(.34f,.30f,.26f);BAIXO=v(.16f,.125f,.09f);CAR_=v(.50f,.37f,.25f)
 switch(modo){
 case FREIA:{float om=62,x=TB-t,g=x>0?x:0,f=x>0?1:ss(-.30f,0,x);eixo_(&TER,z0,100,-47+om*(g+(x>0?.12f:.12f*f)),v(.20f,.98f,0));BORC=f*om/30*1.2f;float a=fmaxf(-x,0);TER.lonn=-om*.85f*(1-expf(-a*.9f))/.9f;BORN=ss(-.05f,.25f,a)*8+1.2f*f;PO_=.55f*ss(.1f,1.4f,a);}break;
 case PROMESSA:eixo_(&TER,z0,100,-34-t*3,v(.25f,.96f,.05f));SOL=norm(v(.72f,.42f,-.55f));NUV=.6f;ACESO=1.3f;{static const float L[4][2]={{-10,-46},{30,-38},{12,2},{-20,-28}};float k=cl(t/DUR*3.4f,0,2.999f);int i=k;float f=ss(.25f,.85f,k-i);V a=no_globo(&TER,L[i][0],L[i][1]),b=no_globo(&TER,L[i+1][0],L[i+1][1]);ALV=norm(mixv(a,b,f));ALVR=9+3.5f*sinf(f*3.14f)+.7f*sinf(t*6);ALVF=ss(0,.4f,t);}break;
 case EQUADOR:eixo_(&TER,z0,100,-20-t*13,v(0,1,0));EQ=ss(.2f,1.1f,t);TER.lonn=0;SOL=norm(v(-.7f,.45f,-.6f));break;
 case ARCOS:eixo_(&TER,z0,100,-50,v(0,.35f,.94f));SOL=norm(v(-.5f,.7f,-.55f));NUV=.7f;break;
 case ANO:{eixo_(&TER,z0,100,-52,v(.12f,.99f,0));float a=(t-3.1f)*100*.0174533f;SOL=norm(v(sinf(a),.10f,-cosf(a)));NUV=.45f;ACESO=7;NOITE_=.55f;}break;
 case MAPA:eixo_(&TER,z0,100,-38-t*2,v(.15f,.98f,-.1f));KMAR=.02f+.62f*ss(0,1,e);NUV=.15f;break;
 case BARRIGA:eixo_(&TER,z0,100,-34-t*8,v(.14f,.99f,-.06f));NUV=.12f;CA_E=1+.20f*ss(.1f,1.6f,t)+.006f*sinf(t*3)*ss(1.6f,2.2f,t);CA_P=1.002f;SOL=norm(v(-.55f,.35f,-.75f));break;
 case ESCORRE:eixo_(&TER,z0,100,-38-16*(1-expf(-t*1.2f)),v(.14f,.99f,-.06f));NUV=0;{float k=ss(.3f,DUR-.3f,t);KMAR=k;CA_E=mx(1.20f,.985f,k);CA_P=mx(1.002f,1.10f,k);CA_A=1-ss(.70f,1,k);FLUI=-t*2.6f;}SOL=norm(v(-.55f,.35f,-.75f));break;
 case CINTURAO:eixo_(&TER,z0,100,-60+t*17,v(.18f,.98f,-.16f));KMAR=1;NUV=.22f;SOL=norm(v(-.45f,.40f,-.80f));break;
 case PODE:eixo_(&TER,z0,100,-60-t*6,v(.25f,.96f,0));SOL=norm(v(.80f,.42f,-.10f));ACESO=2.6f;NUV=.6f;break;
 case LUA:eixo_(&TER,z0,100,-45-t*14,v(.25f,.96f,0));SOL=norm(v(-.80f,.30f,-.50f));break;
 case HORA:eixo_(&TER,z0,100,-30-t*26,v(.10f,.99f,0));SOL=norm(v(-.60f,.45f,-.65f));break;
 case POLO:eixo_(&TER,z0,100,-60-t*17,v(0,.30f,-.95f));ANEIS=ss(.1f,.8f,t);SOL=norm(v(-.45f,.55f,-.70f));NUV=.35f;break;
 case DOIS:eixo_(&TER,z0,100,-50-t*8,v(.28f,.96f,0));SOL=norm(v(-.75f,.25f,-.60f));break;
 case VOCE:NEB=.0011f;CAR_=v(.66f,.66f,.68f);SOL=norm(v(.30f,.55f,.45f));break;
 case TRAVA:{PO_LUZ;NEB=.0075f;NEBH=90;float v_=58,ve;float s=rt_tempo(t,1.5f,3.2f,.14f,.5f,&ve),w=v_*s;V vel=v(0,0,v_*ve);
   static const float K[7][8]={{-2.0f,.55f,8.5f,20,.55f,1.1f,1.1f,2},{2.1f,1.35f,13,-35,.9f,2.4f,.8f,0},{-.6f,3.1f,18.5f,70,1.5f,.4f,1.3f,5},{3.9f,.3f,22,10,.35f,3.0f,.7f,1},{-4.2f,1.9f,25,-60,1.1f,5.2f,1.0f,3},{1.4f,.5f,32,40,.5f,.9f,.9f,4},{-1.5f,4.6f,38,120,2.1f,4.0f,.8f,6}};
   for(int i=0;i<7;i++){const float*q=K[i];float a=.10f+q[6]*.42f*s*q[4]*1.1f,sobe=ss(0,1.2f,s);poe(&C.c[(int)q[7]],v(q[0],q[1]*sobe+.15f*sinf(s*1.5f+i)*sobe,60+q[2]+w),q[3]+s*18*(i&1?1:-1),tomba(a*sobe,q[5]),1,3,(i*7+3)*16+(int)q[7],vel);}
   poe(&C.arv,v(5.2f,2.6f,60+16+w),40,tomba(1.25f+s*.10f,1.6f),1.0f,4,1,vel);}break;
 case JUNTO:SOL=norm(v(-.62f,.34f,-.40f));LUZ=v(4.6f,3.3f,2.0f);CIMA=v(.40f,.42f,.48f);CAR_=v(.72f,.56f,.42f);vv_anda(&HOM,t*1.3f);vv_anda(&MUL,t*1.28f+.4f);poe(&HOM.m,v(6.95f,CD_GUIA,20.0f+t*1.3f),0,y,1,1,0,v(0,0,1.3f));poe(&MUL.m,v(7.75f,CD_GUIA,19.5f+t*1.28f),0,y,1,1,0,v(0,0,1.28f));break;
 case ONIBUS:{float v_=12,tb=4.0f,a=fmaxf(t-tb,0),ac=11,s=v_*t-.5f*ac*fminf(a,v_/ac)*fminf(a,v_/ac)*(a<v_/ac?1:1)-(a>v_/ac?v_*(a-v_/ac):0),ve=a<=0?v_:fmaxf(v_-ac*a,0),m=a>0?.030f*ss(0,.25f,a)*(a<v_/ac?1:expf(-(a-v_/ac)*5)*cosf((a-v_/ac)*12)):0;SOL=norm(v(-.55f,.50f,-.45f));LUZ=v(4.6f,3.8f,2.8f);CAR_=v(.70f,.62f,.54f);poe(&C.c[CD_ONIBUS],v(1.95f,0,30+s),0,norm(v(0,1,m)),1,3,5*16+CD_ONIBUS,v(0,0,ve));}break;
 case OLHA:SOL=norm(v(.35f,.60f,-.50f));poe(&OLH.m,v(.35f,0,13.4f),12,y,1,1,0,z0);break;
 case DESLIZA:{PO_LUZ;SOL=norm(v(.45f,.45f,.62f));NEB=.0055f;NEBH=70;float vv=30;V vel=v(0,0,vv);static const float K[10][5]={{-1.6f,24,15,.10f,1},{1.9f,12,-40,.2f,0},{.2f,-8,70,.5f,2},{-3.1f,-26,160,.15f,3},{2.9f,-38,-20,.9f,5},{-.6f,-56,35,.25f,4},{1.5f,-74,80,1.4f,6},{-2.4f,-92,10,.3f,1},{2.6f,-108,-60,.2f,2},{-.4f,-128,20,.6f,0}};
   for(int i=0;i<10;i++){const float*q=K[i];float r=q[3]*(1+.35f*sinf(t*2.2f+i)),yy=.12f+(q[3]>.4f?.9f*fabsf(sinf(t*2.5f+i)):0);carro_((int)q[4],v(q[0]+.35f*sinf(t*1.7f+i*2),yy,40+q[1]+vv*t),q[2]+t*30*(i&1?1:-1),tomba(r,i*1.3f),vel,i*5+1);}
   for(int i=0;i<4;i++)poe(&C.arv,v(i&1?3.6f:-3.7f,.9f,36-i*33+vv*.9f*t),30*i+t*20,tomba(1.32f,1.45f+.3f*i),.95f,4,1,mul(vel,.9f));poe(&CASA,v(1.2f,.2f,-126+vv*t),25+t*9,tomba(.14f,1),.9f,5,1,vel);}break;
 case VENTANIA:SOL=norm(v(.55f,.42f,.35f));LUZ=v(4.2f,3.4f,2.5f);CIMA=v(.40f,.42f,.46f);CAR_=v(.66f,.56f,.45f);NEB=.00042f;FDEN=.034f;FALT=430;FRENTE=-900+t*165;break;
 case PREDIOS:PO_LUZ;SOL=norm(v(-.50f,.42f,.55f));NEB=.0009f;NEBH=160;FDEN=.0042f;FALT=185;PESC=mx(.85f,.50f,e);CAR_=mul(CAR_,mx(1,.55f,e));FRENTE=-120+t*100;{for(int i=0;i<NBASE;i++){VgPe*E=&C.gp.pe[i];*E=BASE[i];float a=fmaxf(t-(E->c.z+90)/100,0),h=h01(i,3,8),tl=ss(.25f+.8f*h,3.5f+h,a)*(.30f+.75f*h);MlPos P=E->P;P=(MlPos)E->P;V cy=norm(v(.10f*(h-.5f)*tl,cosf(tl),sinf(tl)));float gr=atan2f(E->P.z.x,E->P.z.z)*57.2958f;vg_poe(E,E->M,ml_pos(v(P.o.x,P.o.y-26*tl*tl,P.o.z+5*tl),gr,cy,P.e),E->id);}vg_grade(&C.gp,CD_P*.5f,C.cx,C.cz,C.raio+CD_P);}break;
 case PACIFICO:AGUA=2;ONDA_=118;ZF=-560+t*150;SOL=norm(v(-.60f,.36f,-.35f));LUZ=v(3.4f,3.0f,2.5f);CIMA=v(.34f,.39f,.45f);CAR_=v(.46f,.50f,.53f);NEB=.00030f;CGIRO=.3f;break;
 case ALAGADO:AGUA=1;NIV=7.5f;SOL=norm(v(-.13f,.235f,.97f));LUZ=v(4.4f,3.1f,1.9f);CIMA=v(.30f,.31f,.33f);CAR_=v(.68f,.49f,.33f);NEB=.0009f;CGIRO=.02f+t*.030f;poe(&BAR,v(-7,NIV-1.3f+.12f*sinf(t*1.2f),92+t*.8f),60,norm(v(.10f+.04f*sinf(t),1,.05f*cosf(t))),1,5,1,z0);poe(&C.arv,v(6,NIV-.3f,64+t*.8f),30,tomba(1.45f,.6f),1.1f,4,1,z0);break;
 case AVIAO:AGUA=1;NIV=0;SOL=norm(v(.45f,.30f,.75f));LUZ=v(4.2f,3.2f,2.1f);CIMA=v(.34f,.40f,.50f);BAIXO=v(.08f,.12f,.16f);CAR_=v(.60f,.50f,.44f);NEB=.00006f;NEBH=900;poe(&AVI,v(-40,520,t*250),0,norm(v(.03f*sinf(t),1,0)),1,2,0,v(0,0,250));break;
 case PRAIA:CHAO_=2;AGUA=1;{float s=t/DUR;NIV=-.45f-8.8f*s*s*(1.35f-.35f*s);}SOL=norm(v(-.55f,.55f,-.35f));LUZ=v(4.3f,3.8f,3.1f);CIMA=v(.46f,.54f,.64f);BAIXO=v(.20f,.17f,.12f);CAR_=v(.62f,.68f,.74f);NEB=.0005f;{float a=alt_(-5,27),b=alt_(5.5f,48),n1=fmaxf(NIV-.55f+.06f*sinf(t*1.6f),a),n2=fmaxf(NIV-.55f+.06f*sinf(t*1.4f+1),b),k1=ss(.0f,-.5f,NIV-.55f-a),k2=ss(.0f,-.5f,NIV-.55f-b);poe(&BAR,v(-5,n1-.25f,27),40,norm(v(.30f*k1,1,-.04f*k1)),1,5,1,z0);poe(&BAR,v(5.5f,n2-.25f,48),-50,norm(v(-.28f*k2,1,.05f)),1,5,2,z0);poe(&NAV,v(60,-7.0f+NIV,520),-60,y,1,5,3,z0);poe(&ROC,v(3.0f,alt_(3.0f,3.5f)-.15f,3.5f),40,y,.55f,6,1,z0);poe(&RO2,v(-3.4f,alt_(-3.4f,8)-.2f,8),120,y,.7f,6,1,z0);}break;
 case OESTE:CHAO_=2;AGUA=1;NIV=-.12f+.03f*sinf(t);{float s=(-.6f+t*1.9f)*.0174533f;SOL=norm(v(-.028f,sinf(s)+.012f,cosf(s)));}LUZ=v(4.6f,2.2f,.9f);CIMA=v(.34f,.25f,.24f);BAIXO=v(.10f,.07f,.05f);CAR_=v(.72f,.38f,.20f);NEB=.0006f;NEBH=60;poe(&OLH.m,v(-.62f,alt_(-.62f,1.2f)-.01f,1.2f),8,y,1,1,0,z0);poe(&APO.m,v(.45f,alt_(.45f,1.0f)-.01f,1.0f),-6,y,1,1,0,z0);break;
 case GELO:CHAO_=3;SOL=norm(v(.3f,.8f,.5f));LUZ=v(.05f,.14f,.10f);CIMA=v(.035f,.085f,.075f);BAIXO=v(.02f,.04f,.045f);CAR_=v(.012f,.030f,.032f);NEB=.0012f;NEBH=60;poe(&OLH.m,v(.5f,alt_(.5f,11)-.03f,11),14,y,1,1,0,z0);break;}}
/** o plano de câmera: um movimento e um motivo para cada fala */
static Cam camera(int modo,float e,float t){float p=le_peso(e,.25f,.40f);Cam c;switch(modo){
 case FREIA:c=cm_aproxima(v(16,26,-470),v(0,4,0),40,.16f,p);break;                                                  /* CAMERA: aproxima, o planeta enche a tela antes do tranco */
 case VOCE:{V q[4]={{2,34,-250},{-.5f,15,-120},{.8f,7.5f,40},{-.2f,6.0f,210}};c=cm_voo(q,4,v(0,9,420),.55f,68,e);}break; /* CAMERA: voo, a pessoa segue em frente pela rua */
 case TRAVA:{float ve,s=rt_tempo(t,1.5f,3.2f,.14f,.5f,&ve),w=58*s;c=cm_orbita(v(-.2f,2.1f,60+16+w),15.5f,.9f,-7,13,54,p);}break; /* CAMERA: órbita em câmera lenta, carros soltos no ar */
 case PROMESSA:c=cm_lateral(v(-60,70,-300),v(2,2,0),42,110,p);break;                                                 /* CAMERA: lateral, procurando o lugar no globo */
 case EQUADOR:c=cm_grua(v(-64,10,-168),v(26,0,-50),50,38,p);break;                                                  /* CAMERA: grua, mostra o tamanho da linha */
 case AVIAO:{float w=250*t;c=cm_lateral(v(-150,560,-70+w),v(-6,500,4+w),52,-26,p);}break;                          /* CAMERA: lateral, ao lado do avião */
 case JUNTO:c=cm_aproxima(v(6.7f,1.65f,13.2f),v(.5f,7.5f,58),58,.05f,p);break;                                       /* CAMERA: aproxima, rua calma */
 case ONIBUS:{float s=12*t;c=cm_faz(v(-4.6f-.6f*p,1.9f,41.5f+s),v(1.6f,1.9f,32+s+1.5f*p),52);c.foco=11;}if(t>4.0f)le_treme(&c,t-4.05f,1.2f,.010f);break; /* CAMERA: lateral ao lado do ônibus; ele freia e a câmera passa direto */
 case OLHA:c=cm_inclina(v(1.25f,1.35f,10.2f),v(.2f,1.9f,20),v(-1.0f,15,42),60,p);break;                              /* CAMERA: inclina, da pessoa para o céu */
 case ARCOS:c=cm_revela(v(0,70,-500),v(10,42,0),42,v(0,60,-640),p);break;                                            /* CAMERA: revela, o caminho para fora */
 case DESLIZA:c=cm_aproxima(v(-1.0f,2.5f,82),v(.4f,1.9f,30),52,.10f,p);le_treme(&c,t-.1f,6,.006f);break;              /* CAMERA: aproxima baixo, tudo vem para cima da lente */
 case VENTANIA:c=cm_revela(v(40,120,250),v(10,110,-400),56,v(46,150,345),p);break;                                   /* CAMERA: revela, a parede de poeira cresce */
 case PREDIOS:c=cm_vertigem(v(-395,88,10),v(0,58,0),36,255,p);le_treme(&c,t-1.0f,3.4f,.006f);break;                 /* CAMERA: vertigem, a cidade cede */
 case PRAIA:c=cm_grua(v(.4f,1.7f,-7.5f),v(0,.1f,40),54,3.4f,p);break;                                                /* CAMERA: grua, o mar indo embora */
 case PACIFICO:c=cm_inclina(v(6,64,640),v(0,36,330),v(-10,66,100),48,p);break;                                       /* CAMERA: inclina, da cidade para o topo da onda */
 case ALAGADO:c=cm_lateral(v(0,13,20),v(-5,22,120),54,5,p);break;                                                    /* CAMERA: lateral, água parada e sol parado */
 case ANO:c=cm_aproxima(v(0,14,-560),v(0,0,0),41,.10f,p);break;                                                      /* CAMERA: aproxima, um ano numa volta */
 case OESTE:c=cm_troca_foco(cm_lateral(v(-.1f,1.25f,-3.4f),v(0,1.55f,8),46,.5f,p),4.5f,300,e);break;                 /* CAMERA: troca de foco, das pessoas para o sol */
 case MAPA:c=cm_orbita(v(0,0,0),430,50,-14,8,40,p);break;                                                            /* CAMERA: órbita, o mapa mudando */
 case BARRIGA:c=cm_revela(v(0,16,-500),v(0,0,0),42,v(0,26,-640),p);break;                                            /* CAMERA: revela, a água inchada no meio */
 case ESCORRE:c=cm_orbita(v(0,0,0),565,70,-10,16,42,p);break;                                                        /* CAMERA: órbita, a água indo para os polos */
 case CINTURAO:c=cm_grua(v(0,-40,-560),v(0,0,0),42,120,p);break;                                                     /* CAMERA: grua, o cinturão inteiro */
 case PODE:c=cm_aproxima(v(-80,40,-330),v(12,14,0),44,.14f,p);break;                                                 /* CAMERA: aproxima, pergunta no lado da noite */
 case LUA:c=cm_lateral(v(6,10,-760),v(-4,-18,0),31,34,p);break;                                                       /* CAMERA: lateral, a Lua na frente e a Terra atrás */
 case HORA:c=cm_orbita(v(0,0,0),660,265,-16,10,41,p);break;                                                           /* CAMERA: órbita, o relógio em volta da Terra */
 case POLO:c=cm_aproxima(v(0,20,-610),v(0,12,0),40,.34f,p);break;                                                    /* CAMERA: aproxima, até o polo quase parado */
 case GELO:c=cm_inclina(v(.1f,1.15f,0),v(.3f,1.5f,12),v(0,3.3f,12),60,p);break;                                       /* CAMERA: inclina, da pessoa para a aurora */
 default:c=cm_revela(v(0,10,-570),v(0,0,0),42,v(0,30,-780),p);}                                                     /* CAMERA: revela, os dois polos */
 if(modo==MAPA||modo==BARRIGA||modo==ESCORRE||modo==CINTURAO||modo==DOIS||modo==ANO||modo==HORA)c.al.y-=(modo==DOIS?.03f:.055f)*len(sub(c.al,c.P));if(GR!=ESP)cm_mao(&c,t,.0030f);if(modo==FREIA)le_treme(&c,t-TB,1.3f,.016f);return c;}
/** relógio de 24 horas em volta da Terra, que ganha mais uma marca */
static V relogio(V p,V d,float tz,float t,V c){V o=sub(p,TER.c);float b=dot(d,TER.eixo);if(fabsf(b)<1e-4f)return c;float s=-dot(o,TER.eixo)/b;if(s<=0||s>tz)return c;V q=mad(o,d,s);float r=len(q)/TER.r;if(r<1.16f||r>1.62f)return c;float a=atan2f(dot(q,TER.ex),-dot(q,TER.ez))*57.2958f,g=ss(1.9f,3.1f,t),n=24+g,ps=360/n;a=a-25;if(a<0)a+=360;float k=a/ps,i=floorf(k+.5f),f=fabsf(k-i)*ps;if(i>=n-.01f&&g<.99f){i=0;}float nova=i>=24&&g>.05f?1:0,w=expf(-f*f/(nova?.9f:.35f)),faixa=ss(1.19f,1.205f,r)*ss(nova?1.50f:1.40f,nova?1.485f:1.385f,r),aro=expf(-powf((r-1.19f)/.007f,2))+.6f*expf(-powf((r-1.42f)/.005f,2));
 V z=nova?v(1,.45f,.08f):v(.45f,.80f,1);c=add(c,mul(z,w*faixa*(nova?3.0f*g:.9f)));c=add(c,mul(v(.35f,.65f,1),aro*.6f));if(nova||i==24)c=add(c,mul(v(1,.45f,.08f),.35f*g*ss(ps*.5f,0,f)*faixa));float pt=fmodf(t*60,360),dd=fabsf(a-pt);c=add(c,mul(v(.45f,.80f,1),.18f*ss(1.19f,1.2f,r)*ss(1.42f,1.41f,r)*(a<pt?ss(70,0,dd):0)));return c;}
int main(int ac,char**av){int W=atoi(av[1]),H=atoi(av[2]),f0=atoi(av[3]),f1=atoi(av[4]),stp=atoi(av[5]);(void)ac;
 static Shot S[64];int ns=0;{FILE*g=fopen(av[6],"r");char ln[512];while(fgets(ln,512,g)){if(ln[0]=='#')continue;float*z=(float*)&S[ns];int k=0;char*tk=strtok(ln," \t\n");while(tk&&k<3){z[k++]=atof(tk);tk=strtok(0," \t\n");}if(k==3)ns++;}fclose(g);}
 ASF=tx_abre("asfalto",3,.02f);CAL=tx_abre("calcada",1.92f,.012f);CON=tx_abre("concreto",3,.02f);ARE=tx_abre("areia",1.5f,.02f);ARM=tx_abre("areia_molhada",2,.02f);NEVE=tx_abre("neve",2,.05f);
 cd_abre(&C);C.arv.vivo=1;vv_abre(&HOM,"homem-andando");vv_abre(&MUL,"mulher-andando");vv_abre(&OLH,"homem-olhando");vv_abre(&APO,"mulher-apontando");ml_abre(&AVI,"aviao");ml_abre(&NAV,"navio");ml_abre(&BAR,"barco-pesca");ml_abre(&CASA,"casa-madeira");ml_abre(&ROC,"rochedo");ml_abre(&RO2,"rochedo-2");
 TER=pl_abre(PL_TERRA);LUN=pl_abre(PL_LUA);tx_img(&ALT,"relevo_mundo.ppm");ce_abre();int plano=-1;
 size_t n_=(size_t)W*H;float*im=malloc(n_*12),*z=malloc(n_*4),*z2=malloc(n_*4),*im2=malloc(n_*12),*prop=malloc(n_*8);unsigned char*o=malloc(n_*3);
 for(int fr=f0;fr<f1;fr+=stp){double rt0=omp_get_wtime();float s=fr/30.f;int k=0;while(k<ns-1&&s>=S[k+1].t0-1e-4f)k++;Shot*Q=&S[k];int modo=(int)Q->modo;float t=s-Q->t0;DUR=Q->t1-Q->t0;TEMPO=t;MODO=modo;
  {int ce=modo==JUNTO||modo==AVIAO?1:modo==PACIFICO||modo==ALAGADO||modo==TRAVA||modo==DESLIZA?2:0;if(ce!=CEUQ){for(int i=0;i<CEU.n;i++)free((void*)CEU.m[i]);static const char*N[]={"ceu_nuvens_volta","ceu_tarde_volta","ceu_tempestade_volta"};char b[128];snprintf(b,128,TX_PASTA"%s.ppm",N[ce]);tx_img(&CEU,b);CEUQ=ce;}}
  int ROT=getenv("ROT")!=0;if(plano!=k&&!ROT){plano=k;int cd=modo==VOCE||modo==TRAVA||modo==JUNTO||modo==ONIBUS||modo==OLHA||modo==DESLIZA||modo==VENTANIA||modo==PREDIOS||modo==PACIFICO||modo==ALAGADO;if(cd){if(modo==PACIFICO)cd_constroi(&C,CD_BAIRRO,0,760,560,33,terra_firme);else if(modo==VENTANIA)cd_constroi(&C,CD_CENTRO,0,-150,900,21,0);else if(modo==PREDIOS)cd_constroi(&C,CD_CENTRO,120,0,460,44,terra_firme);else if(modo==JUNTO)cd_constroi(&C,CD_BAIRRO,0,200,480,5,0);else cd_constroi(&C,CD_CENTRO,0,modo==VOCE?150:200,modo==VOCE?700:560,modo==ONIBUS?12:modo==OLHA?17:modo==ALAGADO?27:modo==DESLIZA?31:9,0);free(BASE);NBASE=C.gp.n;BASE=malloc(NBASE*sizeof(VgPe));memcpy(BASE,C.gp.pe,NBASE*sizeof(VgPe));}}
  if(ROT&&modo!=EQUADOR&&modo!=AVIAO&&modo!=ARCOS&&modo!=BARRIGA&&modo!=CINTURAO&&modo!=POLO&&modo!=DOIS&&modo!=OESTE)continue;monta(modo);if(GR==CID&&!ROT){int calmo=modo==JUNTO||modo==OLHA||modo==VENTANIA||modo==PACIFICO;cd_transito(&C,modo==VENTANIA||modo==PACIFICO?30:t+30,modo==ONIBUS?0:calmo?(modo==JUNTO?.55f:.0f):-1,modo==VENTANIA?400:300);if(modo==ONIBUS){int m=0;(void)m;}}
  NtCam K3[3];Cam CA;for(int q=2;q>=0;q--){float d=(q==1?-1:q==2?1:0)/60.f;Cam c_=camera(modo,cl((t+d)/DUR,0,1),t+d);V F_,R,U;cm_eixos(&c_,&F_,&R,&U);K3[q]=nt_cam(c_.P,F_,R,U,2*tanf(c_.fov*.00872665f)/H);CA=c_;}
  V P=K3[0].P,FF=K3[0].F,R=K3[0].R,U=K3[0].U;float px=K3[0].px;PIX=px;if(GR==ESP)ce_vira(modo==DOIS?186:83.8f,modo==DOIS?-60:-1,FF,18);if(GR==NEV)ce_vira(0,89.99f,v(.0f,1,.02f),t*9);
  if(modo==LUA){eixo_(&LUN,v(-21+t*2.0f,-52,-430),27,20,v(.1f,1,0));}
  if(ROT){V a[2];const char*nm[2]={0,0};float w=250*t;switch(modo){case EQUADOR:a[0]=mul(norm(v(-.30f,0,-1)),100.5f);nm[0]="eq";break;case AVIAO:a[0]=v(-40,508,w+2);nm[0]="av";a[1]=v(760,0,w+430);nm[1]="eq";break;
   case ARCOS:{V n0=no_globo(&TER,-4,-50),ea=norm(sub(v(1,0,0),mul(n0,n0.x)));a[0]=mul(add(mul(n0,cosf(.44f)),mul(ea,sinf(.44f))),116);nm[0]="cai";float l=.42f*330;a[1]=add(mul(n0,101+l*.30f+l*l*.0016f),mul(ea,l*.62f));nm[1]="foge";}break;
   case BARRIGA:a[0]=mul(norm(sub(v(.93f,0,-.25f),mul(TER.eixo,dot(v(.93f,0,-.25f),TER.eixo)))),CA_E*100);nm[0]="mar";break;case CINTURAO:a[0]=mul(norm(add(mul(TER.eixo,.80f),v(0,0,-.60f))),100);nm[0]="no";a[1]=mul(norm(add(mul(TER.eixo,-.78f),v(0,0,-.62f))),100);nm[1]="su";break;
   case POLO:a[0]=mul(TER.eixo,101);nm[0]="po";a[1]=mul(norm(sub(v(.25f,-1,0),mul(TER.eixo,dot(v(.25f,-1,0),TER.eixo)))),100);nm[1]="eq";break;case DOIS:{float q=158*(.72f+.28f*ss(0,1.2f,t));a[0]=mul(TER.eixo,q);nm[0]="no";a[1]=mul(TER.eixo,-q);nm[1]="su";}break;case OESTE:a[0]=mad(P,SOL,1e4f);nm[0]="sol";break;}
   for(int i=0;i<2;i++)if(nm[i]){float x,y;if(le_tela(&K3[0],a[i],W,H,&x,&y))printf("[%d,\"%s\",%.1f,%.1f],\n",fr,nm[i],x,y);}continue;}
  float fe=.22f;
  #define RAIO(X,Y) norm(add(FF,add(mul(R,((X)-W*.5f)*px),mul(U,(H*.5f-(Y))*px))))
  #define COR(D,T) ({V d_=(D);float t_;V c_;if(GR==ESP){t_=1e6f;c_=ce_via(d_,px,modo==DOIS||modo==PODE?.50f:.34f);V so_=dot(d_,SOL)>.99996f?v(30,28,25):v(0,0,0);c_=add(c_,so_);c_=terra_cena(P,d_,SOL,LUZ,px,c_,&t_);if(modo==LUA)c_=pl_cena(&LUN,P,d_,SOL,LUZ,px,c_,&t_);if(modo==HORA)c_=relogio(P,d_,t_,t,c_);VP_=v(0,0,0);}else c_=cena(P,d_,&t_,0);T=t_;c_;})
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){V d=RAIO(x+.5f,y+.5f);float tt;V c=COR(d,tt);int i=y*W+x;im[i*3]=c.x;im[i*3+1]=c.y;im[i*3+2]=c.z;z[i]=tt*dot(d,FF);V w=VP_;if(w.x==0&&w.y==0&&w.z==0)prop[i*2]=prop[i*2+1]=0;else{float zi=z[i],a=dot(w,R)/30,b=dot(w,U)/30,cz=dot(w,FF)/30,x0=(x+.5f-W*.5f),y0=(H*.5f-y-.5f);prop[i*2]=(x0*zi*px+a)/((zi+cz)*px)-x0;prop[i*2+1]=-((y0*zi*px+b)/((zi+cz)*px)-y0);}}
  memcpy(im2,im,n_*12);memcpy(z2,z,n_*4);double rt1=omp_get_wtime();int lim=getenv("BORDA")?atoi(getenv("BORDA")):3;
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){int i=y*W+x,q=nt_borda(im2,z2,W,H,x,y);if(q>lim)q=lim;if(!q)continue;
   #define TT(c) mul(c,1/(1+fmaxf((c).x,fmaxf((c).y,(c).z))))
   V m=v(im2[i*3],im2[i*3+1],im2[i*3+2]);m=TT(m);for(int a=0;a<q;a++){float tt;V c=COR(RAIO(x+nt_sx(a),y+nt_sy(a)),tt);m=add(m,TT(c));}m=mul(m,1.f/(q+1));m=mul(m,1/(1-fminf(fmaxf(m.x,fmaxf(m.y,m.z)),.98f)));im[i*3]=m.x;im[i*3+1]=m.y;im[i*3+2]=m.z;}
  if(GR==ESP||GR==NEV)ce_estrelas(im,z,W,H,FF,R,U,px,2e4f,GR==NEV?.55f:modo==DOIS||modo==PODE?.30f:fe,GR==NEV?6.5f:5.5f,GR==NEV?t+1:0);
  float sx,sy,vis=0;int tem=(modo==PODE||modo==ALAGADO||modo==OESTE||modo==VOCE||modo==DESLIZA)&&le_tela(&K3[0],mad(P,SOL,1e5f),W,H,&sx,&sy);if(tem)vis=le_visivel(z,W,H,sx,sy,W*.02f,1.9e4f);
  if(GR==CID&&modo!=VENTANIA&&modo!=PACIFICO)nt_luz(im,z,W,H,px,1.2f,60,1,.45f);if(modo==OESTE||modo==PRAIA)nt_luz(im,z,W,H,px,.8f,40,1,.4f);
  for(size_t i=0;i<n_;i++)if(GR!=ESP)z[i]=fminf(z[i],GR==MAR||modo==PACIFICO||modo==VENTANIA?20000:3000);
  if(modo==OESTE)mt_foco(im,z,W,H,CA.foco,9*W/1080.f,16*W/1080.f);if(modo==JUNTO||modo==ONIBUS||modo==TRAVA||modo==PRAIA||modo==DESLIZA||modo==GELO)mt_foco(im,z,W,H,modo==TRAVA?15:modo==PRAIA?30:modo==DESLIZA?20:modo==ONIBUS?10:12,(modo==PRAIA?2.2f:4)*W/1080.f,(modo==PRAIA?5:9)*W/1080.f);
  // riscos de luz
  if(modo==ARCOS){V n0=no_globo(&TER,-4,-50),ea=norm(sub(v(1,0,0),mul(n0,n0.x)));V p1[61],p2[61];float u=ss(.25f,1.25f,t),w=ss(1.55f,3.9f,t);int a=(int)(u*60)+1,b=(int)(w*60)+1;for(int i=0;i<61;i++){float q=i/60.f,an=q*.62f;p1[i]=mul(add(mul(n0,cosf(an)),mul(ea,sinf(an))),101+70*q*(1-q));float l=q*330;p2[i]=add(mul(n0,101+l*.30f+l*l*.0016f),mul(ea,l*.62f));}if(a>1)risco(im,z,W,H,&K3[0],p1,a,v(.35f,.75f,1),5*W/1080.f,1.3f);if(b>1)risco(im,z,W,H,&K3[0],p2,b,v(1,.50f,.12f),6*W/1080.f,1.9f);}
  if(modo==DOIS||modo==POLO){for(int l=-1;l<=1;l+=2){if(modo==POLO&&l<0)continue;V q[2]={mul(TER.eixo,l*100.5f),mul(TER.eixo,l*(modo==POLO?112:158)*(modo==POLO?1:.72f+.28f*ss(0,1.2f,t)))};risco(im,z,W,H,&K3[0],q,2,v(.40f,.85f,1),(modo==POLO?3:7)*W/1080.f,1.5f+.3f*sinf(t*4+l));}}
  if(modo==LUA){V q[2]={v(-21+t*2.0f,-52,-430),v(0,0,0)};V a=norm(sub(q[1],q[0])),pt[26];float L_=len(sub(q[1],q[0]))-27-101;for(int i=0;i<13;i++){float f=fmodf(i/13.f+t*.10f,1);pt[0]=mad(q[0],a,28+L_*f);pt[1]=mad(q[0],a,28+L_*fminf(f+.035f,1));risco(im,z,W,H,&K3[0],pt,2,v(.45f,.80f,1),3.2f*W/1080.f,1.0f*ss(.2f,1,t)*ss(0,.12f,f)*ss(1,.88f,f));}}
  nt_movimento(im,z,W,H,K3[0],K3[1],K3[2],.5f,prop);
  if(modo==TRAVA||modo==DESLIZA||modo==PREDIOS)le_poeira(im,z,W,H,&K3[0],t,3,900,v(.75f,.58f,.40f),v(0,0,modo==TRAVA?0:9));if(modo==GELO)le_poeira(im,z,W,H,&K3[0],t,3,420,v(.30f,.55f,.50f),v(.35f,-.25f,.1f));
  if(tem)le_clarao(im,W,H,sx,sy,modo==OESTE||modo==ALAGADO?v(1,.72f,.42f):v(1,.92f,.80f),modo==PODE?.9f:.55f,vis);le_halo(im,W,H,.22f);le_prisma(im,W,H,modo==FREIA?.0012f+.004f*ss(TB-.05f,TB+.05f,t)*ss(TB+1.1f,TB+.2f,t):.0012f,.010f);
  Cor cg=GR==ESP?LE_EPICO:modo==JUNTO||modo==ONIBUS||modo==OLHA||modo==AVIAO||modo==OESTE||modo==ALAGADO||modo==VOCE?LE_DOURADO:GR==NEV?LE_EPICO:LE_TENSAO;if(modo==PRAIA)cg=le_entre(LE_EPICO,LE_TENSAO,.25f+.75f*t/DUR),cg.satura*=.86f;if(modo==TRAVA||modo==DESLIZA||modo==VENTANIA||modo==PREDIOS)cg.satura=.86f;if(modo==PACIFICO)cg.satura=.84f;
  if(modo==PREDIOS)cg.contraste=1.34f;cg.expo*=GR==ESP?(modo==PODE?1.25f:.88f):modo==GELO?1.7f:modo==OESTE?.90f:modo==PRAIA?.70f:modo==AVIAO?.85f:modo==ALAGADO?.85f:modo==PACIFICO?.95f:modo==TRAVA?1.25f:.86f;cg.brilho*=.6f;mt_final(im,o,W,H,cg,fr);if(getenv("CONTA"))fprintf(stderr,"%d modo %d: %.1f s (raios %.1f)\n",fr,modo,omp_get_wtime()-rt0,rt1-rt0);fwrite(o,1,n_*3,stdout);fflush(stdout);}
 return 0;}
