// Modelo CÉU: estrelas e Via Láctea reais (ceu.h), planetas com mapa e relevo medidos (planeta.h) e nebulosa com profundidade. É exemplo, não é vídeo publicado.
// uso: ./esp largura altura quadro0 quadro1 passo planos.txt -> rgb24 no stdout. Compilar e rodar de dentro desta pasta.
// planos.txt: t0 t1 modo(0 terra, 1 lua, 2 marte, 3 orion, 4 nebulosa, 5 via láctea) solx soly solz lon0 lon1 dist0 dist1 desx desy fov via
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
#include "../../ferramentas/ceu.h"
#include "../../ferramentas/planeta.h"
#include "../../ferramentas/natural.h"
typedef struct{float t0,t1,modo,sx,sy,sz,l0,l1,d0,d1,x,y,fov,via;}Shot;
static Planeta PL[3];static CeNeb NB;static int M;static V SOL;static float VIA;
static V cena(V p,V d,float px,float*t){*t=1e6f;if(M==4)return add(ce_neb(&NB,p,d,px,.12f,1.0f),v(.0006f,.0007f,.001f));V c=ce_via(d,px,VIA);if(M<3)c=pl_cena(&PL[M],p,d,SOL,v(3.1f,3.0f,2.85f),px,c,t);return c;}
int main(int ac,char**av){int W=atoi(av[1]),H=atoi(av[2]),f0=atoi(av[3]),f1=atoi(av[4]),stp=atoi(av[5]);(void)ac;
 static Shot S[64];int ns=0;{FILE*g=fopen(av[6],"r");char ln[512];while(fgets(ln,512,g)){if(ln[0]=='#')continue;float*z=(float*)&S[ns];int k=0;char*tk=strtok(ln," \t\n");while(tk&&k<14){z[k++]=atof(tk);tk=strtok(0," \t\n");}if(k==14)ns++;}fclose(g);}
 ce_abre();for(int i=0;i<3;i++)PL[i]=pl_abre(i);NB=ce_nebulosa("montanha-mistica",v(0,0,0),v(0,0,-1),10,.6f);
 size_t N=(size_t)W*H;float*im=malloc(N*12),*z=malloc(N*4),*z2=malloc(N*4),*im2=malloc(N*12);unsigned char*o=malloc(N*3);
 for(int fr=f0;fr<f1;fr+=stp){float s=fr/30.f;int k=0;while(k<ns-1&&s>=S[k+1].t0-1e-4f)k++;Shot*Q=&S[k];M=(int)Q->modo;double t0_=omp_get_wtime();SOL=norm(v(Q->sx,Q->sy,Q->sz));VIA=Q->via;
  NtCam K3[3];for(int q=0;q<3;q++){float e=(s+(q==1?-1:q==2?1:0)/60.f-Q->t0)/(Q->t1-Q->t0);V P=v(M==4?mx(-1.2f,1.2f,e):0,0,-mx(Q->d0,Q->d1,e)),F=norm(sub(v(Q->x,Q->y,0),P));if(M==3||M==5)F=norm(v(mx(-.03f,.03f,e),0,1));V R=norm(cross(v(0,1,0),F));K3[q]=nt_cam(P,F,R,cross(F,R),2*tanf(Q->fov*.5f*M_PI/180)/H);}
  if(M<3)pl_poe(&PL[M],v(0,0,0),1,mx(Q->l0,Q->l1,cl((s-Q->t0)/(Q->t1-Q->t0),0,1)),M==0?23.4f:M==2?25.2f:1.5f);
  if(M==3)ce_vira(83.8f,-1,v(0,0,1),0);else if(M==5)ce_vira(266.4f,-29,v(0,0,1),58);else ce_vira(250,-35,v(.2f,.35f,1),40);
  V P=K3[0].P,F=K3[0].F,R=K3[0].R,U=K3[0].U;float px=K3[0].px;
  #define RAIO(X,Y) norm(add(F,add(mul(R,((X)-W*.5f)*px),mul(U,(H*.5f-(Y))*px))))
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){V d=RAIO(x+.5f,y+.5f);float t;V c=cena(P,d,px,&t);int i=y*W+x;im[i*3]=c.x;im[i*3+1]=c.y;im[i*3+2]=c.z;z[i]=t*dot(d,F);}
  memcpy(im2,im,N*12);memcpy(z2,z,N*4);
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){int i=y*W+x,q=nt_borda(im2,z2,W,H,x,y);if(!q)continue;
   #define TT(c) mul(c,1/(1+fmaxf((c).x,fmaxf((c).y,(c).z))))
   V m=v(im2[i*3],im2[i*3+1],im2[i*3+2]);m=TT(m);for(int k=0;k<q;k++){float t;V c=cena(P,RAIO(x+nt_sx(k),y+nt_sy(k)),px,&t);m=add(m,TT(c));}m=mul(m,1.f/(q+1));m=mul(m,1/(1-fminf(fmaxf(m.x,fmaxf(m.y,m.z)),.98f)));im[i*3]=m.x;im[i*3+1]=m.y;im[i*3+2]=m.z;}
  if(M!=4)ce_estrelas(im,z,W,H,F,R,U,px,1e5f,M<3?.12f:1,M<3?7:8.6f,0);nt_movimento(im,z,W,H,K3[0],K3[1],K3[2],.5f,0);Cor cg=MT_COR_NEUTRA;cg.vinheta=.10f;mt_final(im,o,W,H,cg,fr);
  if(getenv("CONTA"))fprintf(stderr,"%d: %.1f s\n",fr,omp_get_wtime()-t0_);fwrite(o,1,N*3,stdout);fflush(stdout);}
 return 0;}
