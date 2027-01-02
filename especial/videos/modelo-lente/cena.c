// Modelo LENTE: jogo de câmera e de lente (lente.h, camera.h, ritmo.h) na mesma cena de órbita. É exemplo, não é vídeo publicado.
// uso: ./esp largura altura quadro0 quadro1 passo planos.txt -> rgb24 no stdout, depois de abre.sh. FILTRO=0..7 no ambiente força um filtro, para comparar.
// planos.txt: t0 t1 | modo (0 clarão do sol, 1 troca de foco, 2 vertigem, 3 chicote, 4 câmera lenta, 5 maquete, 6 impacto)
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
#include "../../ferramentas/texturas.h"
#include "../../ferramentas/malha.h"
#include "../../ferramentas/luz.h"
#include "../../ferramentas/natural.h"
#include "../../ferramentas/camera.h"
#include "../../ferramentas/ritmo.h"
#include "../../ferramentas/lente.h"
#include "../../ferramentas/vivo.h"
#include "../../ferramentas/planeta.h"
#include "../../ferramentas/ceu.h"
typedef struct{float t0,t1,modo;}Shot;enum{SOLZAO,FOCO,MEDO,VIRA,LENTA,MAQ,PANCADA};static int MODO;
enum{TRAJE,NAVE};
static V SOL,LUZ,CIMA,BAIXO;static float PIX,TEMPO;   // LUZ = sol direto; CIMA e BAIXO = luz que rebate (a Terra ilumina por baixo, em azul)
typedef struct{Vivo*a;MlPos T;int tipo;float R;V c;}Ser;static Ser S_[8];static int NS;
static Vivo EST,AST;
static float bate(V p,V d,float tm,int*qual,MlToque*h){float t=-1;for(int i=0;i<NS;i++){V o=sub(S_[i].c,p);float b=dot(o,d),R=S_[i].R;if(b<-R||dot(o,o)-b*b>R*R)continue;MlToque g;float r=ml_raio(&S_[i].a->m,&S_[i].T,p,d,t>0?t:tm,&g);if(r>0){t=r;*qual=i;*h=g;}}return t;}
static float sombra(V q,float g){V l=ml_torto(SOL,.004f,0,1,g);for(int i=0;i<NS;i++){V o=sub(S_[i].c,q);float b=dot(o,l),R=S_[i].R;if(b<-R||dot(o,o)-b*b>R*R)continue;if(ml_anda(&S_[i].a->m,&S_[i].T,q,l,160,0,1)>0)return 0;}return 1;}
static V cena(V p,V d,float*zz){float g=h01((int)(d.x*91731),(int)(d.y*77711),(int)(d.z*51713));int k=0;MlToque h;float t=bate(p,d,400,&k,&h);if(t<0){*zz=400;return v(0,0,0);}
 *zz=t;Ser*s=&S_[k];V q=mad(p,d,t),n;float pix=t*PIX;Mat a=ml_material(&s->a->m,&s->T,&h,q,d,pix,0,v(0,0,0),&n);
 if(s->tipo==TRAJE)vv_traje(s->a,&s->T,&h,pix,0,v(.3f,.3f,.3f),&a,&n);
 V o=mad(q,n,s->tipo==NAVE?.03f:.006f);float som=sombra(o,g),oc=ml_oclusao(&s->a->m,&s->T,o,n,s->tipo==NAVE?3:.45f,4,g);
 V r=norm(mad(d,n,-2*dot(d,n))),rf=r.y<-.15f?v(.18f,.29f,.51f):v(.004f,.004f,.006f);if(a.metal>.4f)rf=add(rf,mul(LUZ,powf(cl(dot(r,SOL),0,1),900)*7)); // o que o metal e o visor refletem: a Terra embaixo, o sol, o preto
 return ml_ilumina(a,n,d,SOL,LUZ,som,CIMA,BAIXO,rf,oc);}
static void poe(Vivo*a,MlPos T,int tipo){Ser*s=&S_[NS++];s->a=a;s->T=T;s->tipo=tipo;V c=mul(add(a->m.mn,a->m.mx),.5f);s->R=len(sub(a->m.mx,c))*T.e;s->c=add(T.o,mul(ml_fora(&T,c),T.e));}
/** tudo o que se move: muda só com TEMPO (segundos). ml_pos(lugar em metros, giro em graus, cima, escala); giro 0 = frente para +z, longe da câmera; 180 = de frente para ela */
static void monta(void){NS=0;SOL=norm(v(.62f,.52f,-.58f));LUZ=v(2.1f,2.06f,1.99f);CIMA=v(.012f,.013f,.017f);BAIXO=v(.12f,.20f,.34f);if(MODO==SOLZAO){SOL=norm(v(-.04f,.36f,1));BAIXO=v(.10f,.16f,.28f);LUZ=mul(LUZ,1.5f);}
 poe(&EST,ml_pos(v(4,-6,118),58,norm(v(.20f,.94f,-.28f)),1),NAVE);
 vv_pose(&AST,TEMPO/6);float g=MODO==LENTA?TEMPO*70:TEMPO*4;poe(&AST,ml_pos(v(-.35f,-1.5f,5.2f),160+g,norm(v(-.22f,.95f,MODO==LENTA?.45f*sinf(TEMPO*.8f):.10f)),1),TRAJE);}
/** o plano de câmera: cada plano com um movimento e um motivo. e = 0..1 no plano, t = segundos desde o começo dele */
static Cam camera(int modo,float e,float t){V ast=v(-.30f,-.35f,5.2f),est=v(8,2,112);float p=le_peso(e,.25f,.40f);Cam c;switch(modo){
 case SOLZAO:c=cm_aproxima(v(.7f,-.1f,-.6f),v(-.15f,-.2f,5.2f),52,.28f,p);break;                                  /* CAMERA: aproxima, a pessoa contra o sol */
 case FOCO:c=cm_troca_foco(cm_lateral(v(.25f,-.1f,2.2f),v(.15f,-.25f,5.2f),44,.35f,p),3.0f,105,e);break;          /* do rosto dele para a casa que ficou longe */
 case MEDO:c=cm_vertigem(v(.1f,.2f,1.4f),ast,46,11.5f,p);break;                                                   /* ele do mesmo tamanho, o mundo fugindo atrás */
 case VIRA:c=cm_chicote(v(.9f,.2f,1.0f),ast,v(15,-3,112),46,e);break;                                             /* dele para a estação, na virada da fala */
 case LENTA:c=cm_orbita(ast,4.3f,.35f,-26,14,46,p);break;
 case MAQ:c=cm_grua(v(-26,26,54),v(6,-8,116),40,9,p);break;
 default:c=cm_revela(v(.1f,-.1f,2.6f),ast,46,v(.5f,.5f,-1.2f),p);}                                                /* CAMERA: revela, o tamanho do problema */
 cm_mao(&c,TEMPO,.0035f);if(modo==PANCADA)le_treme(&c,t-.6f,1.3f,.014f);return c;}
int main(int ac,char**av){int W=atoi(av[1]),H=atoi(av[2]),f0=atoi(av[3]),f1=atoi(av[4]),stp=atoi(av[5]);(void)ac;
 static Shot S[64];int ns=0;{FILE*g=fopen(av[6],"r");char ln[512];while(fgets(ln,512,g)){if(ln[0]=='#')continue;float*z=(float*)&S[ns];int k=0;char*tk=strtok(ln," \t\n");while(tk&&k<3){z[k++]=atof(tk);tk=strtok(0," \t\n");}if(k==3)ns++;}fclose(g);}
 vv_abre(&EST,"estacao");EST.m.vivo=0;vv_abre(&AST,"astronauta-flutuando"); // troque por "astronauta-jato" para a mochila a jato (modelo parado: não chame vv_pose nele)
 static Planeta TER;TER=pl_abre(PL_TERRA);ce_abre();
 size_t n_=(size_t)W*H;float*im=malloc(n_*12),*z=malloc(n_*4),*z2=malloc(n_*4),*im2=malloc(n_*12);unsigned char*o=malloc(n_*3);
 for(int fr=f0;fr<f1;fr+=stp){float s=fr/30.f;int k=0;while(k<ns-1&&s>=S[k+1].t0-1e-4f)k++;Shot*Q=&S[k];MODO=(int)Q->modo;float t=s-Q->t0,e=t/(Q->t1-Q->t0),vel=1;TEMPO=MODO==LENTA?rt_tempo(t,1.0f,2.2f,.10f,.35f,&vel):t;monta();
  NtCam K3[3];Cam CA;for(int q=2;q>=0;q--){float d=(q==1?-1:q==2?1:0)/60.f;Cam c_=camera(MODO,cl(e+d/(Q->t1-Q->t0),0,1),t+d);V F_,R,U;cm_eixos(&c_,&F_,&R,&U);K3[q]=nt_cam(c_.P,F_,R,U,2*tanf(c_.fov*.00872665f)/H);CA=c_;}
  V P=K3[0].P,FF=K3[0].F,R=K3[0].R,U=K3[0].U;float px=K3[0].px;PIX=px;pl_poe(&TER,v(40,-150,105),150,-48+t*.25f,23.4f);ce_vira(83.8f,-1,v(.1f,.35f,1),20);
  #define RAIO(X,Y) norm(add(FF,add(mul(R,((X)-W*.5f)*px),mul(U,(H*.5f-(Y))*px))))
  #define COR(D,T) ({V d_=(D);float t_;V c_=cena(P,d_,&t_);if(t_>=399){float w_=1e6f;c_=pl_cena(&TER,P,d_,SOL,v(3.0f,2.95f,2.85f),px,ce_via(d_,px,.12f),&w_);t_=w_<1e6f?5000:1e5f;}T=t_;c_;})
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){V d=RAIO(x+.5f,y+.5f);float t;V c=COR(d,t);int i=y*W+x;im[i*3]=c.x;im[i*3+1]=c.y;im[i*3+2]=c.z;z[i]=t*dot(d,FF);}
  memcpy(im2,im,n_*12);memcpy(z2,z,n_*4);
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){int i=y*W+x,q=nt_borda(im2,z2,W,H,x,y);if(q>3)q=3;if(!q)continue;
   #define TT(c) mul(c,1/(1+fmaxf((c).x,fmaxf((c).y,(c).z))))
   V m=v(im2[i*3],im2[i*3+1],im2[i*3+2]);m=TT(m);for(int a=0;a<q;a++){float t;V c=COR(RAIO(x+nt_sx(a),y+nt_sy(a)),t);m=add(m,TT(c));}m=mul(m,1.f/(q+1));m=mul(m,1/(1-fminf(fmaxf(m.x,fmaxf(m.y,m.z)),.98f)));im[i*3]=m.x;im[i*3+1]=m.y;im[i*3+2]=m.z;}
  ce_estrelas(im,z,W,H,FF,R,U,px,2e4f,.10f,5,0);float sx,sy,vis=0;int tem=le_tela(&K3[0],mad(P,SOL,1e5f),W,H,&sx,&sy);if(tem)vis=le_visivel(z,W,H,sx,sy,W*.02f,390); // antes do foco: z ainda é a distância de verdade
  for(size_t i=0;i<n_;i++)z[i]=fminf(z[i],420);if(MODO==FOCO)mt_foco(im,z,W,H,CA.foco,7*W/1080.f,15*W/1080.f);nt_movimento(im,z,W,H,K3[0],K3[1],K3[2],.5f,0);
  if(MODO==MAQ)le_maquete(im,W,H,.50f,.10f,10*W/1080.f);if(tem)le_clarao(im,W,H,sx,sy,v(1.0f,.93f,.82f),1.0f,vis);le_halo(im,W,H,.22f);le_prisma(im,W,H,MODO==PANCADA?.0012f+.005f*ss(.55f,.65f,t)*ss(1.9f,.8f,t):.0012f,.012f);
  Cor cg=MODO==SOLZAO||MODO==VIRA?LE_EPICO:MODO==FOCO||MODO==MEDO||MODO==LENTA?LE_NOITE:MODO==MAQ?LE_SONHO:le_entre(LE_EPICO,LE_TENSAO,ss(.5f,1.4f,t));
  if(getenv("FILTRO")){Cor F8[8]={LE_EPICO,LE_DOURADO,LE_NOITE,LE_TENSAO,LE_GELO,LE_CALOR,LE_ARQUIVO,LE_SONHO};cg=F8[atoi(getenv("FILTRO"))&7];}cg.expo*=.90f*(MODO==SOLZAO?1.25f*le_adapta(t,1.2f,1.7f):1);cg.brilho*=.7f;mt_final(im,o,W,H,cg,fr);fwrite(o,1,n_*3,stdout);fflush(stdout);}
 return 0;}
