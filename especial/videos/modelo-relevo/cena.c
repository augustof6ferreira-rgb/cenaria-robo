// Modelo RELEVO: voo sobre terreno medido por satélite (ferramentas/relevo.h), em escala real. É exemplo, não é vídeo publicado.
// uso: ./esp largura altura quadro0 quadro1 passo planos.txt -> rgb24 no stdout. Compilar e rodar de dentro desta pasta.
// planos.txt: t0 t1 lugar(0 dunas de Coprates com recorte de 3 m, 1 Candor, 2 Tycho na Lua) solgiro solalt ar | x0 z0 alt0 | x1 z1 alt1 | olhax olhaz olhaalt fov (metros; alt = acima do chão; x leste, z norte; 0,0 = centro do recorte)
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
#include "../../ferramentas/relevo.h"
#include "../../ferramentas/natural.h"
typedef struct{float t0,t1,lugar,sg,sa,ar,x0,z0,a0,x1,z1,a1,ox,oz,oa,fov;}Shot;
int main(int ac,char**av){int W=atoi(av[1]),H=atoi(av[2]),f0=atoi(av[3]),f1=atoi(av[4]),stp=atoi(av[5]);(void)ac;
 static Shot S[64];int ns=0;{FILE*g=fopen(av[6],"r");char ln[512];while(fgets(ln,512,g)){if(ln[0]=='#')continue;float*z=(float*)&S[ns];int k=0;char*tk=strtok(ln," \t\n");while(tk&&k<16){z[k++]=atof(tk);tk=strtok(0," \t\n");}if(k==16)ns++;}fclose(g);}
 size_t N=(size_t)W*H;float*im=malloc(N*12),*z=malloc(N*4),*z2=malloc(N*4),*im2=malloc(N*12);unsigned char*o=malloc(N*3);int aberto=-1;
 for(int fr=f0;fr<f1;fr+=stp){float s=fr/30.f;int k=0;while(k<ns-1&&s>=S[k+1].t0-1e-4f)k++;Shot*Q=&S[k];int lg=(int)Q->lugar;double t0_=omp_get_wtime();
  if(lg!=aberto){aberto=lg;if(lg==0){rl_abre("coprates","dunas",1,1);rl_origem(RL_F.dx,RL_F.dz);}else if(lg==1){rl_abre("candor","candor1m",1,1);rl_origem(0,0);}else{rl_abre("tycho","",0,1);rl_origem(0,0);}rl_prepara(lg==2);}
  RL_Y0=0;float yo=rl_alt(Q->ox,Q->oz,20)+Q->oa,g=Q->sg*.0174533f,e_=Q->sa*.0174533f;RlDia D=rl_dia(v(sinf(g)*cosf(e_),sinf(e_),cosf(g)*cosf(e_)),Q->ar,lg==2);
  // altura da câmera: segue uma versão bem lisa do terreno, para o voo não tremer
  NtCam K3[3];for(int q=0;q<3;q++){float e=(s+(q==1?-1:q==2?1:0)/60.f-Q->t0)/(Q->t1-Q->t0),x=mx(Q->x0,Q->x1,e),w=mx(Q->z0,Q->z1,e);float y0=rl_alt(Q->x0,Q->z0,20)+Q->a0,y1=rl_alt(Q->x1,Q->z1,20)+Q->a1;V P=v(x,mx(y0,y1,e),w),F=norm(sub(v(Q->ox,yo,Q->oz),P)),R=norm(cross(v(0,1,0),F));K3[q]=nt_cam(P,F,R,cross(F,R),2*tanf(Q->fov*.5f*M_PI/180)/H);}
  V P=K3[0].P,F=K3[0].F,R=K3[0].R,U=K3[0].U;float px=K3[0].px;{float c=rl_alt(P.x,P.z,2)+2;if(P.y<c)fprintf(stderr,"camera dentro do chao no quadro %d: suba %.0f m\n",fr,c-P.y);}
  #define RAIO(X,Y) norm(add(F,add(mul(R,((X)-W*.5f)*px),mul(U,(H*.5f-(Y))*px))))
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){V d=RAIO(x+.5f,y+.5f);float t;V c=rl_cena(&D,P,d,px,&t);int i=y*W+x;im[i*3]=c.x;im[i*3+1]=c.y;im[i*3+2]=c.z;z[i]=t*dot(d,F);}
  double t1_=omp_get_wtime();memcpy(im2,im,N*12);memcpy(z2,z,N*4);
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){int i=y*W+x,q=nt_borda(im2,z2,W,H,x,y);if(!q)continue;
   #define TT(c) mul(c,1/(1+fmaxf((c).x,fmaxf((c).y,(c).z))))
   V m=v(im2[i*3],im2[i*3+1],im2[i*3+2]);m=TT(m);for(int k=0;k<q;k++){float t;V c=rl_cena(&D,P,RAIO(x+nt_sx(k),y+nt_sy(k)),px,&t);m=add(m,TT(c));}m=mul(m,1.f/(q+1));m=mul(m,1/(1-fminf(fmaxf(m.x,fmaxf(m.y,m.z)),.98f)));im[i*3]=m.x;im[i*3+1]=m.y;im[i*3+2]=m.z;}
  nt_movimento(im,z,W,H,K3[0],K3[1],K3[2],.5f,0);Cor cg=MT_COR_NEUTRA;cg.expo=lg==2?.95f:1.02f;cg.brilho*=.6f;mt_final(im,o,W,H,cg,fr);
  if(getenv("CONTA"))fprintf(stderr,"%d: raios %.1f s, bordas %.1f s\n",fr,t1_-t0_,omp_get_wtime()-t1_);fwrite(o,1,N*3,stdout);fflush(stdout);}
 return 0;}
