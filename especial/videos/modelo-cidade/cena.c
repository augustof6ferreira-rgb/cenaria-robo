// Modelo CIDADE: rua de dia, rua molhada à noite, avião sobre a cidade no fim da tarde, porto com navio e ponte, e naves em órbita (ferramentas/cidade.h e modelos prontos). É exemplo, não é vídeo publicado.
// uso: ./esp largura altura quadro0 quadro1 passo planos.txt -> rgb24 no stdout. Compilar e rodar de dentro desta pasta, depois de abre.sh.
// planos.txt: t0 t1 | modo (0 rua, 1 noite, 2 voo, 3 porto, 4 órbita) | x0 y0 z0 | x1 y1 z1 | olhax olhay olhaz | foco0 foco1 fov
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
#include "../../ferramentas/cidade.h"
#include "../../ferramentas/ceu.h"
#include "../../ferramentas/planeta.h"
typedef struct{float t0,t1,modo,x0,y0,z0,x1,y1,z1,ox,oy,oz,f0,f1,fov;}Shot;
enum{RUA,NOITE,VOO,PORTO,ORBITA};static int MODO=-1;
static Tx ASF,CAL,CON;static TxImg CEU;static Cidade C;static V SOL,LUZ,CIMA,BAIXO;static float PIX,TEMPO,NOT_;
// ---------- objetos avulsos: avião, navio, ponte, gente, naves. tipo 1 = gente, 2 = pintura lisa que reflete
typedef struct{const Malha*m;MlPos T;int tipo;}Obj;static Obj O_[12];static int NO;
static Vivo HOM,MUL;static Malha AVI,HEL,NAV,BAR,PON,GUI,HUB,ONI;
static int terra_firme(float x,float z){return MODO!=PORTO||z>330;}
static int mar(V q){return MODO==PORTO&&q.z<326;}
static float bate_obj(V p,V d,float tm,int*qual,MlToque*h){float t=-1;for(int i=0;i<NO;i++){MlToque g;float r=ml_raio(O_[i].m,&O_[i].T,p,d,t>0?t:tm,&g);if(r>0){t=r;*qual=i;*h=g;}}return t;}
static float sombra(V q,float g){if(MODO==NOITE)return 0;V l=ml_torto(SOL,MODO==ORBITA?.003f:.006f,0,1,g);for(int i=0;i<NO;i++)if(ml_anda(O_[i].m,&O_[i].T,q,l,500,0,1)>0)return 0;return MODO==ORBITA?1:cd_sol(&C,q,l);}
static V fundo(V d){if(MODO==ORBITA)return v(0,0,0);V e=d;if(e.y<.015f)e.y=.015f;e=norm(e);if(MODO==NOITE){float y=e.y;V c=mixv(v(.060f,.046f,.040f),v(.0045f,.0065f,.014f),1-expf(-y*4.5f));V f=tx_volta(&CEU,e,.1f,2);float n=.3f*f.x+.6f*f.y+.1f*f.z;return mul(c,.55f+1.1f*fminf(n,1.5f));}
 V c=tx_volta(&CEU,e,MODO==VOO?.80f:MODO==PORTO?.55f:.10f,0);float y=.3f*c.x+.59f*c.y+.11f*c.z;c=mixv(c,v(y*.96f,y,y*1.07f),.50f);if(MODO==RUA)return mixv(mul(c,.95f),v(.66f,.74f,.84f),.75f*expf(-fmaxf(d.y,0)*4.5f));if(MODO==VOO)return mixv(mul(c,.46f),v(.62f,.40f,.27f),.96f*expf(-fmaxf(d.y-.01f,0)*6.5f));return mul(c,.66f);}
static V ar(V c,V d,float t,V p){if(MODO==ORBITA)return c;float k=MODO==NOITE?.0016f:MODO==VOO?.00036f:MODO==PORTO?.00052f:.0011f,ne=1-expf(-powf(t*k,1.25f));V a=MODO==NOITE?v(.050f,.036f,.028f):MODO==RUA?v(.60f,.66f,.74f):MODO==VOO?v(.50f,.33f,.24f):v(.64f,.60f,.58f);(void)p;return mixv(c,add(a,mul(LUZ,.09f*powf(cl(dot(d,SOL),0,1),7))),ne*.94f);}
static V cena(V p,V d,float*zz,int nivel){float g=h01((int)(d.x*91731),(int)(d.y*77711),(int)(d.z*51713)),tm=MODO==ORBITA?200:MODO==VOO?24000:1500,t=tm;int q_=0,tp=0,tc=0,kp=0;MlToque h,hc;MlPos T;const Malha*M=0;
 if(MODO!=ORBITA){float a=cd_piso(p,d,&kp);if(a>0&&a<t){t=a;tp=1;V q=mad(p,d,t);if(mar(q)){tp=5;t=(-1.2f-p.y)/d.y;if(mad(p,d,t).z>326)tp=1;}}float r;int k=cd_raio(&C,p,d,t,&r,&T,&M,&hc);if(k){t=r;tp=2;tc=k;}}
 {float a=bate_obj(p,d,t,&q_,&h);if(a>0){t=a;tp=3;}}
 *zz=t;if(!tp){*zz=tm;return fundo(d);}V q=mad(p,d,t),n=v(0,1,0),c,em=v(0,0,0);float pix=t*PIX;
 if(tp==5){float perto=ss(500,15,t);n=norm(add(mt_ondas(q.x*.10f,q.z*.10f,TEMPO*.35f,.024f*perto+.014f),mul(mt_ondas(q.x*.55f,q.z*.55f,TEMPO*.8f,(.013f)*perto),.6f)));V r=norm(mad(d,n,-2*dot(d,n)));if(r.y<.01f)r.y=.01f;r=norm(r);float z2,F=mt_fresnel_agua(-dot(d,n),1.33f);V re=nivel<1?cena(mad(q,n,.02f),r,&z2,1):fundo(r);float br=powf(cl(dot(r,SOL),0,1),420);return ar(add(add(mul(re,F),mul(v(.016f,.040f,.044f),1-F)),mul(LUZ,br*1.6f*F*6)),d,t,p);}
 Mat a={{0,0,0},.9f,0,0,{0,0,0}};float oc=1,refl=0;
 if(tp==1){V r;if(kp==1){float l=tx_lod(&ASF,pix);c=tx_chao(&ASF,q.x,q.z,l,&r);a.rug=cl(.50f+.45f*r.y,.3f,1);c=cd_asfalto(c,q.x,q.z,&a.rug);n=tx_chao_normal(&ASF,q.x,q.z,n,l,1);float guia=fminf(CD_ASF-fminf(fabsf(cd_f(q.x)),9),CD_ASF-fminf(fabsf(cd_f(q.z)),9));guia=fmaxf(CD_ASF-fabsf(cd_f(q.x)),CD_ASF-fabsf(cd_f(q.z)));c=mul(c,mx(.55f,1,ss(0,.45f,guia)));
   if(MODO==NOITE){float w=.35f+.65f*ss(.50f,.34f,fbm(v(q.x*.30f,9,q.z*.30f),4)+.10f*(r.x-.5f));a.cor=c;lz_molha(&a,w);c=a.cor;n=norm(mixv(n,v(0,1,0),.90f*w));refl=w;}}
  else if(kp==4){V f=fabsf(cd_f(q.x))<CD_ASF+.02f?v(0,0,1):v(1,0,0);c=v(.34f,.33f,.31f);n=norm(add(v(0,.3f,0),mul(f,dot(f,d)>0?-1:1)));r=v(.5f,.5f,1);}
  else{const Tx*X=kp==2?&CAL:&CON;float l=tx_lod(X,pix);c=mul(tx_chao(X,q.x,q.z,l,&r),.85f);a.rug=cl(.5f+.4f*r.y,.4f,1);n=tx_chao_normal(X,q.x,q.z,n,l,1);float b=fminf(fabsf(fabsf(cd_f(q.x))-CD_ASF),fabsf(fabsf(cd_f(q.z))-CD_ASF));if(b<.16f&&kp==2)c=mixv(c,v(.36f,.35f,.33f),.8f);if(MODO==NOITE){a.cor=c;lz_molha(&a,.45f);c=a.cor;}}
  a.cor=c;oc=.5f+.5f*r.z;
  for(int i=0;i<C.ncar&&t<60;i++){const CdCarro*k=&C.car[i];V e=sub(q,k->o);float x=fabsf(e.x*k->f.z-e.z*k->f.x)-.92f,z=fabsf(e.x*k->f.x+e.z*k->f.z)-k->l;float w=hypotf(fmaxf(x,0),fmaxf(z,0));if(w<.5f)oc*=mx(.16f,1,ss(-.25f,.45f,w>0?w:fmaxf(x,z)));}}
 else if(tp==2){a=ml_material(M,&T,&hc,q,d,pix,0,v(0,0,0),&n);V l=ml_dentro(&T,q),nl=ml_dir(&T,n);
  if(tc==1){a.metal=0;float y=.3f*a.cor.x+.59f*a.cor.y+.11f*a.cor.z,id=h01(hc.id,3,9);em=cd_janela(q,n,a.cor,hc.id,NOT_*.42f);if(fabsf(n.y)<.3f&&(y<.06f||a.cor.z>a.cor.x*1.18f)){a.rug=.07f;refl=.9f;}a.cor=had(a.cor,mixv(v(.92f,.90f,.86f),v(1.10f,1.06f,1.0f),id));a.cor=mul(a.cor,1.15f);oc=mx(.45f,1,ss(0,9,q.y));}
  else if(tc==2){int vd=(int)M->mat[M->mt[hc.tri]*6+5]<0;a.cor=cd_tinta(a.cor,hc.id);a.metal=0;a.rug=vd?.05f:.22f;refl=vd?1:.75f;em=cd_farol(M,l,nl,NOT_*.9f+.03f,a.cor,0);oc=mx(.25f,1,ss(.05f,.9f,l.y));}
  else if(tc==3){a.metal=.3f;if(l.y>M->mx.y*.86f&&(M->mt[hc.tri]>0))em=mul(v(1,.74f,.42f),NOT_*9);}
  else{if(ml_folha(M,&hc)){a.rug=.6f;a.cor=mul(a.cor,1.15f);}oc=cl(.4f+.2f*(q.y-1.5f),.35f,1);}}
 else{const Obj*o=&O_[q_];a=ml_material(o->m,&o->T,&h,q,d,pix,0,v(0,0,0),&n);a.metal=fminf(a.metal,.6f);if(o->tipo==2){refl=.6f;a.rug=fminf(a.rug,.28f);}oc=MODO==ORBITA?ml_oclusao(o->m,&o->T,mad(q,n,.01f),n,2,3,g):mx(.5f,1,ss(0,1.2f,q.y+ (o->tipo==1?0:3)));if(o->m==&PON){a.cor=v(.10f,.16f,.17f);a.rug=.5f;a.cor=mul(a.cor,.7f+.6f*fbm(mul(q,.4f),3));}}
 int folha=tp==2&&tc==4&&ml_folha(M,&hc);float som=dot(n,SOL)>0||folha?sombra(mad(q,n,folha&&dot(n,SOL)<0?-.01f:fminf(.02f+.00004f*t,.05f)),g):0;V rf=CIMA;
 if(refl>0&&a.rug<.4f){V r=norm(mad(d,n,-2*dot(d,n)));float z2;if(tp==1&&r.y<.02f)r=norm(v(r.x,.02f,r.z));rf=nivel<1&&t<(MODO==VOO?0:220)?cena(mad(q,n,.03f),r,&z2,1):fundo(r);}
 c=ml_ilumina(a,n,d,SOL,LUZ,som,CIMA,BAIXO,rf,oc);if(folha)c=add(c,ml_passa(a,n,d,SOL,LUZ,som));if(tp==3&&O_[q_].tipo==1)c=add(c,vv_pele(a.cor,n,SOL,LUZ,som));
 if(tp==2&&tc==2&&refl>0&&refl<1){float f=.04f+.96f*powf(1-cl(-dot(n,d),0,1),5);c=add(c,mul(rf,f*.8f));}
 if(NOT_>0&&q.y<14){V L=cd_postes(q,n,NOT_*58);if(tp==1)L=add(L,cd_fachos(&C,q,n,NOT_*.85f));c=add(c,mul(had(a.cor,L),oc*.32f));}
 return ar(add(c,em),d,t,p);}
static void poe(const Malha*m,V o,float giro,V cima,float e,int tipo){O_[NO++]=(Obj){m,ml_pos(o,giro,cima,e),tipo};}
static void monta(int modo){MODO=modo;NO=0;NOT_=0;V y=v(0,1,0);
 if(modo==RUA){SOL=norm(v(.50f,.62f,-.42f));LUZ=v(4.3f,3.9f,3.3f);CIMA=v(.46f,.54f,.66f);BAIXO=v(.15f,.145f,.135f);vv_pose(&HOM,TEMPO*.95f);vv_pose(&MUL,TEMPO*.98f+.3f);poe(&HOM.m,v(6.95f,CD_GUIA,21.5f+TEMPO*1.28f),0,y,1,1);poe(&MUL.m,v(7.7f,CD_GUIA,21.0f+TEMPO*1.30f),0,y,1,1);poe(&AVI,v(-60+TEMPO*40,310,520),78,v(.05f,1,0),1,2);}
 if(modo==NOITE){SOL=v(0,1,0);LUZ=v(0,0,0);CIMA=v(.030f,.026f,.028f);BAIXO=v(.034f,.024f,.014f);NOT_=1;vv_pose(&HOM,TEMPO*.95f);poe(&HOM.m,v(7.1f,CD_GUIA,12.5f+TEMPO*1.28f),0,y,1,1);}
 if(modo==VOO){SOL=norm(v(-.74f,.20f,.46f));LUZ=v(4.0f,2.35f,1.25f);CIMA=v(.16f,.18f,.27f);BAIXO=v(.09f,.065f,.055f);NOT_=.75f;poe(&AVI,v(14-TEMPO*7,606,138-TEMPO*6),229,norm(v(.16f,1,-.10f)),1,2);}
 if(modo==PORTO){SOL=norm(v(-.66f,.30f,-.34f));LUZ=v(4.5f,3.5f,2.4f);CIMA=v(.38f,.43f,.52f);BAIXO=v(.09f,.095f,.10f);float b=sinf(TEMPO*.5f)*.008f;poe(&NAV,v(18+TEMPO*3,-7.0f,165),66,norm(v(b,1,b)),1,0);poe(&BAR,v(-13,-2.3f+.15f*sinf(TEMPO*1.1f),38),125,norm(v(sinf(TEMPO)*.04f,1,cosf(TEMPO*.8f)*.03f)),1,0);poe(&PON,v(-30,-3,262),0,y,1.25f,0);}
 if(modo==ORBITA){SOL=norm(v(.62f,.40f,-.55f));LUZ=v(3.3f,3.2f,3.05f);CIMA=v(.012f,.014f,.018f);BAIXO=v(.11f,.18f,.32f);poe(&HUB,v(-4.0f,1.6f,60),30+TEMPO*3,norm(v(.45f,1,-.25f)),1,0);poe(&ONI,v(.5f,-9,66),74,norm(v(-.15f,.62f,-.78f)),1,2);}}
int main(int ac,char**av){int W=atoi(av[1]),H=atoi(av[2]),f0=atoi(av[3]),f1=atoi(av[4]),stp=atoi(av[5]);(void)ac;
 static Shot S[64];int ns=0;{FILE*g=fopen(av[6],"r");char ln[512];while(fgets(ln,512,g)){if(ln[0]=='#')continue;float*z=(float*)&S[ns];int k=0;char*tk=strtok(ln," \t\n");while(tk&&k<15){z[k++]=atof(tk);tk=strtok(0," \t\n");}if(k==15)ns++;}fclose(g);}
 ASF=tx_abre("asfalto",3,.02f);CAL=tx_abre("calcada",1.92f,.012f);CON=tx_abre("concreto",3,.02f);cd_abre(&C);vv_abre(&HOM,"homem-andando");vv_abre(&MUL,"mulher-andando");ml_abre(&AVI,"aviao");ml_abre(&NAV,"navio");ml_abre(&BAR,"barco-pesca");ml_abre(&PON,"ponte");ml_abre(&HUB,"hubble");ml_abre(&ONI,"onibus-espacial");AVI.vivo=1;
 static Planeta TER;TER=pl_abre(PL_TERRA);int ceu=-1,plano=-1;
 size_t n_=(size_t)W*H;float*im=malloc(n_*12),*z=malloc(n_*4),*z2=malloc(n_*4),*im2=malloc(n_*12);unsigned char*o=malloc(n_*3);
 for(int fr=f0;fr<f1;fr+=stp){float s=fr/30.f;int k=0;while(k<ns-1&&s>=S[k+1].t0-1e-4f)k++;Shot*Q=&S[k];double t0_=omp_get_wtime();float e0=cl((s-Q->t0)/(Q->t1-Q->t0),0,1);int modo=(int)Q->modo;TEMPO=s-Q->t0;
  int ce=modo==VOO||modo==PORTO;if(modo!=ORBITA&&ce!=ceu){tx_img(&CEU,ce?TX_PASTA"ceu_tarde_volta.ppm":TX_PASTA"ceu_nuvens_volta.ppm");ceu=ce;}monta(modo);
  if(modo!=ORBITA){if(plano!=k){if(modo==VOO)cd_constroi(&C,CD_CENTRO,Q->ox,Q->oz+600,1500,21,0);else if(modo==PORTO)cd_constroi(&C,CD_CENTRO,0,700,760,33,terra_firme);else cd_constroi(&C,CD_CENTRO,Q->x0,Q->z0+200,560,modo==NOITE?8:5,0);plano=k;}C.noite=NOT_>0;cd_transito(&C,TEMPO+30,modo==PORTO?.0f:.75f,modo==VOO?900:330);}
  NtCam K3[3];for(int q=0;q<3;q++){float e=(s+(q==1?-1:q==2?1:0)/60.f-Q->t0)/(Q->t1-Q->t0);V P=v(mx(Q->x0,Q->x1,e),mx(Q->y0,Q->y1,e),mx(Q->z0,Q->z1,e)),F_=norm(sub(v(Q->ox,Q->oy,Q->oz),P)),R=norm(cross(v(0,1,0),F_));K3[q]=nt_cam(P,F_,R,cross(F_,R),2*tanf(Q->fov*.5f*M_PI/180)/H);}
  V P=K3[0].P,FF=K3[0].F,R=K3[0].R,U=K3[0].U;float px=K3[0].px;PIX=px;if(modo==ORBITA)pl_poe(&TER,v(150,-480,600),600,-50+TEMPO*.25f,23.4f);
  #define RAIO(X,Y) norm(add(FF,add(mul(R,((X)-W*.5f)*px),mul(U,(H*.5f-(Y))*px))))
  #define COR(D,T) ({V d_=(D);float t_;V c_=cena(P,d_,&t_,0);if(modo==ORBITA&&t_>=199)c_=pl_cena(&TER,P,d_,SOL,v(3.0f,2.95f,2.85f),px,v(0,0,0),(t_=1e6f,&t_));T=fminf(t_,24000);c_;})
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){V d=RAIO(x+.5f,y+.5f);float t;V c=COR(d,t);int i=y*W+x;im[i*3]=c.x;im[i*3+1]=c.y;im[i*3+2]=c.z;z[i]=t*dot(d,FF);}
  memcpy(im2,im,n_*12);memcpy(z2,z,n_*4);double t1_=omp_get_wtime();int lim=getenv("BORDA")?atoi(getenv("BORDA")):3;
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){int i=y*W+x,q=nt_borda(im2,z2,W,H,x,y);if(q>lim)q=lim;if(!q)continue;
   #define TT(c) mul(c,1/(1+fmaxf((c).x,fmaxf((c).y,(c).z))))
   V m=v(im2[i*3],im2[i*3+1],im2[i*3+2]);m=TT(m);for(int a=0;a<q;a++){float t;V c=COR(RAIO(x+nt_sx(a),y+nt_sy(a)),t);m=add(m,TT(c));}m=mul(m,1.f/(q+1));m=mul(m,1/(1-fminf(fmaxf(m.x,fmaxf(m.y,m.z)),.98f)));im[i*3]=m.x;im[i*3+1]=m.y;im[i*3+2]=m.z;}
  if(modo==RUA||modo==PORTO)nt_luz(im,z,W,H,px,1.2f,60,1,.45f);if(modo==RUA||modo==NOITE)mt_foco(im,z,W,H,mx(Q->f0,Q->f1,e0),5*W/1080.f,11*W/1080.f);nt_movimento(im,z,W,H,K3[0],K3[1],K3[2],.5f,0);Cor cg=modo==ORBITA||modo==NOITE?MT_COR_NEUTRA:MT_COR_QUENTE;cg.expo=modo==NOITE?1.7f:modo==RUA?.84f:modo==VOO?.95f:.82f;if(modo==ORBITA)cg.expo=.9f;if(modo==NOITE)cg.brilho*=1.5f;else cg.brilho*=.6f;mt_final(im,o,W,H,cg,fr);
  if(getenv("CONTA"))fprintf(stderr,"%d: raios %.1f s, bordas %.1f s, predios %d, carros %d\n",fr,t1_-t0_,omp_get_wtime()-t1_,C.gp.n,C.ncar);fwrite(o,1,n_*3,stdout);fflush(stdout);}
 return 0;}
