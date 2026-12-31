// Modelo NATUREZA: mata com plantas, pedras e tronco escaneados (ferramentas/malha.h: ml_campo), chão fotografado, sol atravessando as folhas e poça de água. É exemplo, não é vídeo publicado. Só para cenas na Terra.
// uso: ./esp largura altura quadro0 quadro1 passo planos.txt -> rgb24 no stdout. Compilar e rodar de dentro desta pasta.
// planos.txt: t0 t1 | x0 y0 z0 | x1 y1 z1 | olhax olhay olhaz | foco0 foco1 fov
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
typedef struct{float t0,t1,x0,y0,z0,x1,y1,z1,ox,oy,oz,f0,f1,fov;}Shot;
static Tx CHAO,MUSGO;static Malha A[12];static MlCampo C[3];static MlPos TOCO,PED,PED2;static V SOL,LUZ,CIMA,BAIXO;static float PIX;
#define AGUA -.085f
static float chao(float x,float z){float h=.34f*(noise(v(x*.33f,2,z*.33f))-.5f)+.10f*(noise(v(x*1.1f,5,z*1.1f))-.5f);float a=(x-.25f)*(x-.25f)*.8f+(z-2.2f)*(z-2.2f)*1.6f;return h-.20f*expf(-a*2.6f)+.05f*x*x*.2f;}
static float altp(float x,float z){float h=chao(x,z);return h<AGUA+.012f?-9:h;} // nada nasce dentro da poça
static float sombra(V q,float g){MlPos T;const Malha*M;for(int k=0;k<3;k++)if(ml_campo(&C[k],q,ml_torto(SOL,.018f,0,1,g),4,&T,&M,0,1)>0)return 0;if(ml_anda(&A[7],&TOCO,q,SOL,6,0,1)>0||ml_anda(&A[8],&PED,q,SOL,6,0,1)>0||ml_anda(&A[8],&PED2,q,SOL,6,0,1)>0)return 0;
 V c=mad(q,SOL,(3.2f-q.y)/SOL.y);float f=fbm(v(c.x*1.5f+3,1,c.z*1.5f),4);return ss(.40f,.56f,f);} // copa das árvores fora do quadro: luz em manchas
static TxImg MATA;static V fundo(V d){return mul(tx_volta(&MATA,d,.12f,.4f),.34f);} // foto real de mata em 360 graus
static float bate(V p,V d,float tm,MlPos*T,const Malha**M,MlToque*h){float t=-1;MlPos P;const Malha*Q;MlToque g;for(int k=0;k<3;k++){float r=ml_campo(&C[k],p,d,t>0?t:tm,&P,&Q,&g,0);if(r>0&&(t<0||r<t)){t=r;*T=P;*M=Q;*h=g;}}
 const Malha*Z[3]={&A[7],&A[8],&A[8]};const MlPos*Y[3]={&TOCO,&PED,&PED2};for(int k=0;k<3;k++){float r=ml_raio(Z[k],Y[k],p,d,t>0?t:tm,&g);if(r>0){t=r;*T=*Y[k];*M=Z[k];*h=g;}}return t;}
static float terra(V p,V d,float tm){float t=0;for(int i=0;i<160&&t<tm;i++){V q=mad(p,d,t);float s=q.y-chao(q.x,q.z);if(s<.0006f+.0006f*t)return t;t+=s*.7f+.0004f;if(d.y>0&&q.y>1)break;}return -1;}
static V cena(V p,V d,float*zz,int fundo_){MlPos T;const Malha*M;MlToque h;float tc=terra(p,d,26),t=bate(p,d,tc>0?tc:26,&T,&M,&h),ta=d.y<0?(AGUA-p.y)/d.y:-1;V c;float g=h01((int)(d.x*91731),(int)(d.y*77711),(int)(d.z*51713));
 if(fundo_<1&&ta>0&&(tc<0||ta<tc)&&(t<0||ta<t)){V q=mad(p,d,ta);V n=mt_ondas(q.x*1.6f,q.z*1.6f,0,.0022f),r=norm(mad(d,n,-2*dot(d,n))),f;float z2,F=mt_fresnel_agua(-dot(d,n),1.33f);if(r.y<.01f)r.y=.01f;V re=cena(mad(q,n,.002f),r,&z2,1),in=v(0,0,0);if(mt_refrata(d,n,1/1.33f,&f)){in=cena(mad(q,n,-.002f),f,&z2,1);V a=mt_absorve(v(5.5f,4.2f,6.5f),z2);in=had(in,a);}*zz=ta;return add(mul(re,F),mul(in,1-F));}
 if(t<0&&tc<0){*zz=60;return fundo(d);}
 if(t>0){*zz=t;V q=mad(p,d,t),n;Mat a=ml_material(M,&T,&h,q,d,t*PIX,0,v(0,0,0),&n);int fo=ml_folha(M,&h)||M==&A[4]||M==&A[5];V o=mad(q,n,.002f);float s=sombra(fo&&dot(n,SOL)<0?mad(q,n,-.002f):o,g),oc=cl(.35f+2.2f*(q.y-chao(q.x,q.z)),.35f,1);if(fo)a.rug=.42f;V r=norm(mad(d,n,-2*dot(d,n)));c=ml_ilumina(a,n,d,SOL,LUZ,s,CIMA,BAIXO,fundo(r),oc);if(fo)c=add(c,ml_passa(a,n,d,SOL,LUZ,s));}
 else{*zz=t=tc;V q=mad(p,d,t),r,n=norm(v(chao(q.x-.02f,q.z)-chao(q.x+.02f,q.z),.04f,chao(q.x,q.z-.02f)-chao(q.x,q.z+.02f)));float l=tx_lod(&CHAO,t*PIX),lm=tx_lod(&MUSGO,t*PIX),w=ss(.44f,.60f,fbm(v(q.x*1.3f,3,q.z*1.3f),4));V rm;c=tx_chao(&CHAO,q.x,q.z,l,&r);V cm=mul(tx_tinge(tx_chao(&MUSGO,q.x,q.z,lm,&rm),v(1.25f,.95f,.62f),.45f),.55f);w=ss(.35f,.65f,w+(rm.x-r.x)*.6f);c=mixv(c,cm,w);r=mixv(r,rm,w);n=tx_chao_normal(&CHAO,q.x,q.z,n,l,1-w);n=tx_chao_normal(&MUSGO,q.x,q.z,n,lm,w);float mo=ss(.05f,.005f,q.y-AGUA);Mat a={mul(c,mx(1,.45f,mo)),mx(cl(.35f+.6f*r.y,.4f,1),.12f,mo),0,0,{0,0,0}};float s=sombra(mad(q,n,.004f),g);MlPos T2;const Malha*M2;float oc=(.35f+.65f*r.z);for(int k=0;k<1;k++)if(ml_campo(&C[1],mad(q,n,.004f),ml_torto(v(0,1,0),.8f,k,2,g),.5f,&T2,&M2,0,1)>0)oc*=.62f;
  c=ml_ilumina(a,n,d,SOL,LUZ,s,CIMA,BAIXO,fundo(norm(mad(d,n,-2*dot(d,n)))),oc);}
 float ne=1-expf(-powf(*zz*.042f,1.5f));return mixv(c,add(v(.10f,.15f,.075f),mul(v(.9f,.75f,.45f),.35f*powf(cl(dot(d,SOL),0,1),5))),ne);}
int main(int ac,char**av){int W=atoi(av[1]),H=atoi(av[2]),f0=atoi(av[3]),f1=atoi(av[4]),stp=atoi(av[5]);(void)ac;
 static Shot S[64];int ns=0;{FILE*g=fopen(av[6],"r");char ln[512];while(fgets(ln,512,g)){if(ln[0]=='#')continue;float*z=(float*)&S[ns];int k=0;char*tk=strtok(ln," \t\n");while(tk&&k<14){z[k++]=atof(tk);tk=strtok(0," \t\n");}if(k==14)ns++;}fclose(g);}
 CHAO=tx_abre("floresta",3.15f,.06f);MUSGO=tx_abre("folhas",3.0f,.05f);tx_img(&MATA,TX_PASTA"mata_volta.ppm");const char*N[]={"samambaia","samambaia-2","trevo","urtiga","grama","grama-2","dente-de-leao","toco","pedra-musgo"};for(int i=0;i<9;i++)ml_abre(&A[i],N[i]);
 C[0]=(MlCampo){{&A[0],&A[1],&A[6],&A[3]},{.42f,.30f,.16f,.12f},4,.62f,.50f,.55f,1.35f,14,11,altp};C[1]=(MlCampo){{&A[4],&A[5]},{.5f,.5f},2,.27f,.80f,.8f,1.5f,9,37,altp};C[2]=(MlCampo){{&A[2],&A[3]},{.8f,.2f},2,.34f,.42f,.8f,1.5f,7,71,altp};
 SOL=norm(v(.42f,.62f,.62f));LUZ=v(4.4f,3.7f,2.7f);CIMA=v(.30f,.40f,.27f);BAIXO=v(.055f,.060f,.030f);TOCO=ml_pos(v(-.85f,chao(-.85f,3.6f)-.05f,3.6f),40,v(0,1,0),1);PED=ml_pos(v(.95f,chao(.95f,2.9f)-.10f,2.9f),70,v(0,1,0),.62f);PED2=ml_pos(v(-.30f,chao(-.30f,1.75f)-.05f,1.75f),200,v(0,1,0),.28f);
 size_t n_=(size_t)W*H;float*im=malloc(n_*12),*z=malloc(n_*4),*z2=malloc(n_*4),*im2=malloc(n_*12);unsigned char*o=malloc(n_*3);
 for(int fr=f0;fr<f1;fr+=stp){float s=fr/30.f;int k=0;while(k<ns-1&&s>=S[k+1].t0-1e-4f)k++;Shot*Q=&S[k];double t0_=omp_get_wtime();float e0=cl((s-Q->t0)/(Q->t1-Q->t0),0,1);
  NtCam K3[3];for(int q=0;q<3;q++){float e=(s+(q==1?-1:q==2?1:0)/60.f-Q->t0)/(Q->t1-Q->t0);V P=v(mx(Q->x0,Q->x1,e),mx(Q->y0,Q->y1,e),mx(Q->z0,Q->z1,e)),F=norm(sub(v(Q->ox,Q->oy,Q->oz),P)),R=norm(cross(v(0,1,0),F));K3[q]=nt_cam(P,F,R,cross(F,R),2*tanf(Q->fov*.5f*M_PI/180)/H);}
  V P=K3[0].P,F=K3[0].F,R=K3[0].R,U=K3[0].U;float px=K3[0].px;PIX=px;
  #define RAIO(X,Y) norm(add(F,add(mul(R,((X)-W*.5f)*px),mul(U,(H*.5f-(Y))*px))))
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){V d=RAIO(x+.5f,y+.5f);float t;V c=cena(P,d,&t,0);int i=y*W+x;im[i*3]=c.x;im[i*3+1]=c.y;im[i*3+2]=c.z;z[i]=t*dot(d,F);}
  memcpy(im2,im,n_*12);memcpy(z2,z,n_*4);double t1_=omp_get_wtime();
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){int i=y*W+x,q=nt_borda(im2,z2,W,H,x,y);if(q>3)q=3;if(!q)continue;
   #define TT(c) mul(c,1/(1+fmaxf((c).x,fmaxf((c).y,(c).z))))
   V m=v(im2[i*3],im2[i*3+1],im2[i*3+2]);m=TT(m);for(int k=0;k<q;k++){float t;V c=cena(P,RAIO(x+nt_sx(k),y+nt_sy(k)),&t,0);m=add(m,TT(c));}m=mul(m,1.f/(q+1));m=mul(m,1/(1-fminf(fmaxf(m.x,fmaxf(m.y,m.z)),.98f)));im[i*3]=m.x;im[i*3+1]=m.y;im[i*3+2]=m.z;}
  nt_luz(im,z,W,H,px,.35f,12,1,.45f);mt_foco(im,z,W,H,mx(Q->f0,Q->f1,e0),16*W/1080.f,30*W/1080.f);nt_movimento(im,z,W,H,K3[0],K3[1],K3[2],.5f,0);Cor cg=MT_COR_QUENTE;cg.expo=1.0f;mt_final(im,o,W,H,cg,fr);
  if(getenv("CONTA"))fprintf(stderr,"%d: raios %.1f s, bordas %.1f s\n",fr,t1_-t0_,omp_get_wtime()-t1_);fwrite(o,1,n_*3,stdout);fflush(stdout);}
 return 0;}
