// Voar pelo Valles Marineris (Marte): relevo medido por satélite, globo, corte da crosta, desabamento, rio da Terra e gelo no solo.
// uso: ./esp largura altura quadro0 quadro1 passo planos.txt [rotulos] -> rgb24 no stdout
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
#include "../../ferramentas/ceu.h"
#include "../../ferramentas/planeta.h"
#include "../../ferramentas/formas.h"
#include "../../ferramentas/tecido.h"
#include "../../ferramentas/astronauta.h"
#include "../../ferramentas/natural.h"
#define PI 3.14159265f
#define G2R .0174533f
enum{DUNA,REL,GLO,BLOCO,PAO,RIO,SOLO,SAT};
static int W,H,MODE,FAM;static float K,TS,PR,DUR,S_,px;static V P,F,R,U,SOL;static float FOCO,ABERT,REB;static Cor CG;
static float *im,*zb;static inline float p2(float x){return x*x;}
// ---------- material e quadro do relevo.h com três ajustes: faixas de rocha mais visíveis, areia escura em manchas naturais e planeta além da borda do mapa
static float FAIXA=1;
/** de muito alto o céu vira espaço: só sobra um véu no horizonte */
static V mc_ceu(const RlDia*D,V p,V d){V c=rl_ceu_cor(D,d);float a=expf(-fmaxf(p.y-4000,0)/16000);if(a>.98f)return c;float hz=sqrtf(fmaxf(2*fmaxf(p.y,0)/3396190.f,0)),y=d.y+hz;return mixv(mul(c,expf(-fmaxf(y,0)*22)*.9f),c,a);}
static V mc_veu(const RlDia*D,V p,V d){return mul(rl_ceu_cor(D,norm(v(d.x,fmaxf(d.y,.015f),d.z))),mx(.72f,1,expf(-fmaxf(p.y-4000,0)/16000)));}
static float mc_fora(V p,V d){float k=(d.x*d.x+d.z*d.z)/(2*3396190.f),b=d.y,c=p.y-1500,q=b*b-4*k*c;if(b>=0||q<0)return -1;float t=(-b-sqrtf(q))/(2*k);if(k<1e-9f)t=-c/b;return t;}
static Mat mc_material(const RlDia*D,V p,float pix,V*n){Mat m;m.metal=0;m.rug=.92f;m.forca=0;m.emis=v(0,0,0);V n0=*n,r,mapa=rl_cor(p.x,p.z,pix);float inc=1-n0.y,pared=ss(.10f,.32f,inc+.06f*(noise(v(p.x*.013f,p.y*.013f,p.z*.013f))-.5f)),g=0,w=0;V q=p;
 // três escalas de foto (2 m, 90 m, 1,4 km): a que cabe no pixel manda, as outras completam
 for(int k=0;k<3;k++){float T=k==0?RL_T[0].tam:k==1?90:1400,a=ss(T*.10f,T*.012f,pix);if(k==0)a*=ss(.05f,.012f,pix);if(a<=.01f)continue;const Tx*c=k==0?&RL_T[0]:&RL_T[2],*b=k==0?&RL_T[1]:&RL_T[3];float e=c->tam/T,eb=k==0?1:b->tam/(T*.8f);float l=tx_lod(c,pix*e),lb=tx_lod(b,pix*eb);V x=v(0,0,0),y=x;
  if(pared<.99f)x=tx_chao(c,p.x*e,p.z*e,l,&r);if(pared>.01f)y=tx_pedra(b,mul(q,eb),n0,lb,&r);float mc=k==0?(D->lua?.105f:.21f):.17f,mb=k==0?.20f:.16f;float gx=(.30f*x.x+.59f*x.y+.11f*x.z)/mc,gy=(.30f*y.x+.59f*y.y+.11f*y.z)/mb;float gg=mx(gx,gy,pared);g+=(gg-1)*(k==2?.55f:.75f)*a;w+=a;
  float f=(k==0?1.f:k==1?.85f:.65f)*a;if(pared<.99f)*n=norm(mixv(tx_chao_normal(c,p.x*e,p.z*e,*n,l,f),*n,pared));if(pared>.01f)*n=norm(mixv(*n,tx_pedra_normal(b,mul(q,eb),*n,lb,f),pared));}
 g=cl(1+g,.38f,1.75f);
 if(FAIXA>1.5f)pared=fmaxf(pared,ss(.015f,.09f,inc));float faixa=0;{float y=p.y/RL_EX+38*(noise(v(p.x*.0021f,1,p.z*.0021f))-.5f)+9*(noise(v(p.x*.017f,4,p.z*.017f))-.5f);float a=noise(v(y*.011f,3,1)),b=noise(v(y*.047f,8,2)),c=noise(v(y*.19f,2,7));faixa=(a-.5f)*.75f*ss(60,25,pix)+(b-.5f)*.60f*ss(20,8,pix)+(c-.5f)*.45f*ss(4,1.2f,pix);} // camadas de rocha empilhadas
 if(D->lua){float y=.30f*mapa.x+.59f*mapa.y+.11f*mapa.z;(void)y;m.cor=mul(mixv(v(.115f,.110f,.103f),v(.20f,.192f,.180f),pared*.7f+.3f*fbm(v(p.x*.0009f,2,p.z*.0009f),4)),g);return m;}
 float y=.30f*mapa.x+.59f*mapa.y+.11f*mapa.z;{float lim=.105f+.035f*ss(.105f,.30f,y);if(y>.105f){mapa=mul(mapa,lim/y);y=lim;}}mapa=had(mapa,v(1.12f,.95f,.80f));V po=mixv(v(.45f,.235f,.118f),v(.27f,.145f,.088f),ss(.55f,.35f,fbm(v(p.x*.00031f,5,p.z*.00031f),4))),ro=mixv(v(.120f,.066f,.047f),v(.300f,.172f,.108f),cl(.42f+faixa*1.0f*FAIXA,0,1.15f));ro=mul(ro,(1+faixa*.65f)*.92f);
 float mm=cl(y/.13f,.55f,1.35f);V c=mul(mixv(po,ro,pared),mx(1,mm,.55f));c=mixv(c,mul(mapa,1.45f),mx(.20f,.62f,ss(12,120,pix)));
 float areia=ss(.10f,.02f,inc)*ss(.50f,.72f,fbm(v(p.x*.00052f,9,p.z*.00021f),5))*ss(60,10,pix);c=mixv(c,v(.105f,.078f,.070f),areia*.65f); // areia escura de basalto no fundo
 m.cor=mul(c,g);return m;}
static float mc_raio(V p,V d,float tmax,float pix1,float T0){const Rl*M=&RL_G;float hz=sqrtf(d.x*d.x+d.z*d.z),k=hz*hz/(2*M->raio),t=0;int l=4;float topo=(rl_teto(M,M->n-1,0,0)-RL_Y0)*RL_EX+M->res*.30f*RL_DET*RL_EX+60;if(p.y>topo){if(d.y>=0)return -1;t=(topo-p.y)/d.y*.98f;if(t<0)t=0;}
 float folga=(M->res*(RL_LUA?.26f:.22f)*RL_DET+(RL_FINO?2:0))*RL_EX;float ix=fabsf(d.x)<1e-7f?1e-7f:d.x,iz=fabsf(d.z)<1e-7f?1e-7f:d.z;
 for(int i=0;i<900&&t<tmax;i++){float y=p.y+d.y*t+k*t*t;if(y>topo&&d.y+2*k*t>=0)return -1;double X=RL_X+p.x+d.x*(double)t,Z=RL_Z+p.z+d.z*(double)t;float a=(float)(X/M->res+M->W*.5-.5),b=(float)(M->H*.5-.5-Z/M->res);if(a<1||b<1||a>M->W-2||b>M->H-2)return -1;
  float c=(float)(1<<l),fa=floorf(a/c)*c,fb=floorf(b/c)*c;float ta=((d.x>0?fa+c:fa)-a)*M->res/ix,tb=-((d.z>0?fb:fb+c)-b)*M->res/iz;float dt=fminf(ta,tb)+M->res*.004f,t2=t+fmaxf(dt,M->res*.004f);
  float y2=p.y+d.y*t2+k*t2*t2,ym=fminf(y,y2),tv=-d.y/(2*k+1e-20f);if(tv>t&&tv<t2)ym=p.y+d.y*tv+k*tv*tv;float te=(rl_teto(M,l,X,Z)-RL_Y0)*RL_EX+folga;
  if(ym>te){t=t2;if(l<M->n-1)l++;continue;}if(l>0){l--;continue;}
  // dentro de um quadrado do mapa: anda de verdade, com passo do tamanho da folga até o chão
  float s=t;for(int j=0;j<900&&s<t2;j++){float px=fmaxf((s+T0)*pix1,.002f),q=p.y+d.y*s+k*s*s-rl_alt(p.x+d.x*s,p.z+d.z*s,px*2);if(q<px*.35f){if(s>1&&q<0){float u=s-fmaxf(px,.02f)*3>t?s-fmaxf(px,.02f)*3:t,w=s;for(int m=0;m<7;m++){float n=.5f*(u+w);if(p.y+d.y*n+k*n*n<rl_alt(p.x+d.x*n,p.z+d.z*n,px*2))w=n;else u=n;}s=w;}return s;}s+=fmaxf(q*.50f,px*.75f);}
  t=t2;l=1;}
 return -1;}
static float base(float,float);static int GRADE,GRADE2;
// segunda grade: 3 m por ponto, 950 m para cada lado. Só acha onde o raio bate; cor e relevo fino continuam vindo do mapa
#define G2N 640
#define G2S 3.f
static float*L2;static double L2X=1e9,L2Z;static int L2M=-9;
static void grade_media(int chave){if(L2X==RL_X&&L2Z==RL_Z&&L2M==chave)return;L2X=RL_X;L2Z=RL_Z;L2M=chave;if(!L2)L2=malloc(G2N*G2N*4);
 #pragma omp parallel for schedule(dynamic,8)
 for(int j=0;j<G2N;j++)for(int i=0;i<G2N;i++)L2[j*G2N+i]=rl_alt((i-G2N/2)*G2S,(j-G2N/2)*G2S,.5f);}
static inline float base2(float x,float z){float a=cl(x/G2S+G2N/2,0,G2N-1.01f),b=cl(z/G2S+G2N/2,0,G2N-1.01f);int i=a,j=b;a-=i;b-=j;const float*q=L2+j*G2N+i;return(q[0]*(1-a)+q[1]*a)*(1-b)+(q[G2N]*(1-a)+q[G2N+1]*a)*b;}
#define GR_L 49.f
/** anda na grade fina (raio de 49 m) e só depois no mapa: mesmo chão, dez vezes mais leve. *perto = 1 se bateu na grade */
static float mc_bate(V p,V d,float tmax,float pix1,float T0,int*perto){*perto=0;float t=0;if(GRADE&&fabsf(p.x)<GR_L&&fabsf(p.z)<GR_L){t=.01f;for(int i=0;i<260;i++){float x=p.x+d.x*t,z=p.z+d.z*t;if(fabsf(x)>GR_L||fabsf(z)>GR_L)break;float h=p.y+d.y*t-base(x,z);if(h<.0004f*(t+T0)){*perto=1;return t;}if(h>30&&d.y>0)break;t+=fmaxf(h*.62f,.0012f*(t+T0)+.002f);}t=fmaxf(0,t-.5f);}if(GRADE2&&fabsf(p.x)<940&&fabsf(p.z)<940){for(int i=0;i<420;i++){float x=p.x+d.x*t,z=p.z+d.z*t;if(fabsf(x)>940||fabsf(z)>940)break;float h=p.y+d.y*t-base2(x,z);if(h<.0004f*(t+T0))return t;if(h>500&&d.y>0)break;t+=fmaxf(h*.6f,.0012f*(t+T0)+.004f);}t=fmaxf(0,t-6);}float h=mc_raio(mad(p,d,t),d,tmax,pix1,T0+t);return h<0?-1:h+t;}
static float mc_sombra(V p,V n,V sol,float pix){if(sol.y<-.05f)return 0;float e=fmaxf(pix*2.2f,.05f);int k;V q=mad(mad(p,n,e),sol,e);return mc_bate(q,sol,120000,fmaxf(pix*.0012f,.0011f),GRADE?25.f:0,&k)<0?1:0;}
static V mc_normal(float x,float z,float e){return norm(v(base(x-e,z)-base(x+e,z),2*e,base(x,z-e)-base(x,z+e)));}
static V mc_cena(const RlDia*D,V p,V d,float pix1,float*t){int pt;float h=mc_bate(p,d,900000,pix1,0,&pt);if(h<0){float g=mc_fora(p,d);if(g>0&&p.y>20000){*t=g;V q=mad(p,d,g);float n=fbm(v(q.x*.00002f+3,1,q.z*.00002f),5),n2=fbm(v(q.x*.00011f,4,q.z*.00011f),4);V c=mul(had(mixv(v(.30f,.150f,.082f),v(.42f,.235f,.140f),n),D->luz),fmaxf(D->sol.y,.05f)*(.75f+.5f*n2));return mixv(mc_veu(D,p,d),c,rl_ar(D,p,d,g));}*t=4e5f;return add(mc_ceu(D,p,d),rl_sol(D,d));}*t=h;V q=mad(p,d,h);float pix=h*pix1;q.y=pt?base(q.x,q.z):rl_alt(q.x,q.z,pix);V nb=pt?mc_normal(q.x,q.z,fmaxf(pix*1.1f,.16f)):rl_normal(q.x,q.z,fmaxf(pix*1.1f,.04f),pix),n=nb;Mat m=mc_material(D,q,pix,&n);float s=dot(nb,D->sol)>-.04f?mc_sombra(q,nb,D->sol,pix):0;V c=rl_luz(D,m,q,n,nb,d,s);
 float a=rl_ar(D,p,d,h);if(a<.999f){V hz=mc_veu(D,p,d);c=mixv(hz,c,a);}return c;}
// ================================================================ RELEVO: planos sobre terreno medido
static Rl MG[3],MF[2];static int MAPA=-1,ABERTO[3];static RlDia DIA;
static void mapa_abre(int m){static const char*G[3]={"coprates","candor","olimpo"},*Fn[3]={"dunas","candor1m",""};if(!ABERTO[m]){rl_abre(G[m],Fn[m],1,1);MG[m]=RL_G;if(m<2)MF[m]=RL_F;ABERTO[m]=1;}else{RL_G=MG[m];if(m<2)RL_F=MF[m];}RL_FINO=m<2;MAPA=m;}
typedef struct{int modo,mapa;float sg,sa,ar;double ax,az;float ay;double bx,bz;float by;double ox,oz;float oy,fov;int perto,vol;}Tk; // a = começo, b = fim (km no mapa, m acima do chão de a), o = para onde olha
static const Tk TK[]={
 {1,0,285,24,.12,-19.62,9.25,110,-19.75,10.75,260,-21,70,-600,38,2,0},
 {4,0,250,16,.10,-216,117,5200,-211.5,115.5,3600,-150,96,0,40,2,0},
 {5,0,222,16,.10,62,50,15000,52,53.5,14500,-40,83,0,42,2,0},
 {6,0,268,30,.12,0,0,0,0,0,0,0,0,0,42,1,0},
 {7,0,222,26,.12,0,0,0,0,0,0,0,0,0,46,0,0},
 {8,0,222,24,.12,0,0,0,0,0,0,0,0,0,32,0,0},
 {9,0,250,17,.42,0,0,0,0,0,0,0,0,0,42,1,0},
 {10,1,255,18,.05,60,-150,64000,20,-172,72000,-5,-10,0,42,2,0},
 {13,2,262,20,.03,170,-330,215000,60,-345,185000,8,-10,0,36,2,0},
 {17,0,222,26,.12,0,0,0,0,0,0,0,0,0,44,0,1},
 {18,0,222,30,.22,0,0,0,0,0,0,0,0,0,58,0,1},
 {19,0,222,20,.08,0,0,0,0,0,0,0,0,0,46,0,1},
 {20,0,250,24,.20,0,0,0,0,0,0,0,0,0,46,1,0},
 {23,1,250,22,.05,0,0,0,0,0,0,0,0,0,44,0,0},
 {25,0,235,18,.16,-118,86,34,-118.05,86.05,28,-124,96,500,40,0,0},
 {26,1,180,4.2,.5,0,0,0,0,0,0,0,0,0,46,1,0},
 {27,0,250,14,.05,100,-60,45000,112,-66,52000,-20,58,0,42,2,0},
 {29,0,268,30,.12,0,0,0,0,0,0,0,0,0,56,1,0}};
static const Tk*Q_;
static double OX,OZ; // origem da cena em metros no mapa
static void origem(double kx,double kz){OX=kx*1000;OZ=kz*1000;rl_origem(OX,OZ);}
static V no_mapa(double kx,double kz,float alt){float x=(float)(kx*1000-OX),z=(float)(kz*1000-OZ);return v(x,rl_alt(x,z,20)+alt,z);}
static void mira(V p,V al,float fov,float giro){P=p;F=norm(sub(al,p));R=norm(cross(v(0,1,0),F));U=cross(F,R);if(giro!=0){float c=cosf(giro),s=sinf(giro);V r=add(mul(R,c),mul(U,s));U=sub(mul(U,c),mul(R,s));R=r;}px=2*tanf(fov*.5f*G2R)/H;}
// ---------- grade fina em volta da câmera: pedras e astronauta encostam no chão de verdade
#define GP 640
#define GS .16f
static float*LG;static double LGX=1e9,LGZ;static V LC;static Astro AS;static int COM_AS,PEDRAS;
static void grade_local(double kx,double kz){if(LGX==kx&&LGZ==kz)return;LGX=kx;LGZ=kz;if(!LG)LG=malloc(GP*GP*4);
 #pragma omp parallel for schedule(dynamic,8)
 for(int j=0;j<GP;j++)for(int i=0;i<GP;i++)LG[j*GP+i]=rl_alt((i-GP/2)*GS,(j-GP/2)*GS,.02f);}
static float base(float x,float z){float a=cl(x/GS+GP/2,0,GP-1.01f),b=cl(z/GS+GP/2,0,GP-1.01f);int i=a,j=b;a-=i;b-=j;const float*q=LG+j*GP+i;return(q[0]*(1-a)+q[1]*a)*(1-b)+(q[GP]*(1-a)+q[GP+1]*a)*b;}
static Tx ROCHA_;static float ID_;
#pragma omp threadprivate(ID_)
static float d_pedra(V p){float h=p.y-base(p.x,p.z);if(h>1.6f)return h-1.2f;float r=9,k=0,a;V q=v(p.x,h,p.z);a=tx_pedras(v(q.x+.9f,q.y,q.z+.5f),2.9f,.20f,11,&k);if(a<r){r=a;ID_=k;}if(h<.5f){a=tx_pedras(v(q.x+.3f,q.y,q.z+.2f),.62f,.34f,43,&k);if(a<r){r=a;ID_=k+.37f;}}if(h<.13f){a=tx_pedras(q,.16f,.36f,73,&k);if(a<r){r=a;ID_=k+.61f;}}return r;}
static inline float d_as(V p){V q=sub(p,AS.pos);if(dot(q,q)>9)return sqrtf(dot(q,q))-2.1f;return as_mapa(&AS,as_traz(&AS,p),0,0);}
static float d_perto(V p,int*k){float a=PEDRAS?d_pedra(p):9;*k=1;if(COM_AS){float b=d_as(p)*.85f;if(b<a){a=b;*k=2;}}return a;}
static float f_perto(V p){int k;return d_perto(p,&k);}
static float som_perto(V p,V n,float t){float r=1,s=.02f+t*.002f;V q=mad(p,n,.01f+t*.0015f);for(int i=0;i<40&&s<14;i++){int k;float h=d_perto(mad(q,SOL,s),&k);r=fminf(r,h/(.03f*s)*.5f+.5f);if(r<.01f)return 0;s+=cl(h*.8f,.012f+.012f*s,.6f);}return ss(0,1,r);}
static V ilum(Mat a,V p,V n,V d,float s,float oc){V vv=mul(d,-1);float nl=cl(dot(n,SOL),0,1);V c=mul(had(mul(a.cor,1-a.metal),DIA.luz),nl*s);V f0=mixv(v(.04f,.04f,.04f),a.cor,a.metal);c=add(c,mul(had(mt_fresnel(f0,cl(dot(n,vv),0,1),a.rug),DIA.luz),s*nl*.8f*mt_ggx(n,SOL,vv,fmaxf(a.rug,.25f))));
 V cima=rl_ceu_cor(&DIA,norm(v(n.x*.6f,.7f,n.z*.6f))),baixo=mul(had(v(.34f,.20f,.125f),DIA.luz),fmaxf(SOL.y,.06f)*.75f);c=add(c,mul(had(a.cor,mixv(baixo,cima,.5f+.5f*n.y)),oc));if(a.metal>.5f)c=add(c,mul(had(f0,rl_ceu_cor(&DIA,mad(d,n,-2*dot(d,n)))),.8f*oc));return add(c,a.emis);}
static V pinta_perto(V p,V d,float t,int k){float pix=t*px;if(k==1){V a=v(1,-1,-1),b=v(-1,-1,1),c=v(-1,1,-1),f=v(1,1,1);float e=fmaxf(.0015f,pix);V n=norm(add(add(mul(a,d_pedra(mad(p,a,e))),mul(b,d_pedra(mad(p,b,e)))),add(mul(c,d_pedra(mad(p,c,e))),mul(f,d_pedra(mad(p,f,e))))));d_pedra(p);float id=ID_;V q=add(p,v(id*13,id*5,id*9)),rr,n0=n;float lod=tx_lod(&ROCHA_,pix);Mat m;m.cor=tx_pedra(&ROCHA_,q,n,lod,&rr);n=tx_pedra_normal(&ROCHA_,q,n,lod,.8f);m.cor=mul(tx_tinge(m.cor,v(1.42f,.92f,.66f),.72f),1.7f*(.7f+.5f*h01((int)(id*997),3,1)));m.cor=mixv(m.cor,v(.42f,.225f,.118f),ss(.55f,.95f,n0.y)*.55f);m.rug=.85f;m.metal=0;m.emis=v(0,0,0);if(dot(n,d)>0)n=norm(mad(n,d,-1.05f*dot(n,d)));float h=p.y-base(p.x,p.z);return ilum(m,p,n,d,som_perto(p,n0,t),.45f+.55f*ss(0,.25f,h));}
 V q=as_traz(&AS,p),l;int id;as_mapa(&AS,q,&id,&l);AS_ATUAL=&AS;V n=as_normal(q,fmaxf(.0008f,pix*.6f)),dl=as_gira(&AS,d);
 if(id==AS_VISOR){V no=as_solta(&AS,n),r=norm(mad(d,no,-2*dot(d,no)));V e=r.y>0?rl_ceu_cor(&DIA,r):mixv(mul(had(v(.34f,.19f,.11f),DIA.luz),.45f),rl_ceu_cor(&DIA,v(r.x,0,r.z)),ss(-.2f,0,r.y));e=add(e,mul(DIA.luz,30*ss(.9985f,.9995f,dot(r,SOL))));return had(e,v(.85f,.62f,.32f));}
 Mat a;V nn=as_material(id,q,l,n,pix,v(.10f,.42f,.75f),v(.45f,.24f,.13f),&a),no=as_solta(&AS,nn),nl=as_solta(&AS,n);if(dot(no,d)>0)no=norm(mad(no,d,-1.03f*dot(no,d)));(void)dl;return ilum(a,p,no,d,som_perto(p,nl,t),.55f+.45f*ss(0,.5f,q.y));}
// ---------- desabamento: mexe nas alturas do mapa (200 m por ponto) quadro a quadro
static uint16_t*H0;static double DX=-102,DZ=131;static float QUEDA=0,FRENTE=0; // borda que cai; queda 0..1; frente = km percorridos
static const float DIRX=.83f,DIRZ=-.557f;static const double PEX=-100.5,PEZ=103.5; // pé do paredão e direção da avalanche no fundo
static void camada(float kx,float kz,float*m,float*esp){float x=kx-(float)PEX,z=kz-(float)PEZ,u=x*DIRX+z*DIRZ,w=-x*DIRZ+z*DIRX;float larg=5+9*ss(-4,26,u),n=fbm(v(u*.22f+3,1,w*.22f),4)-.5f,n2=fbm(v(w*.55f,2,u*.08f),3)-.5f;float f=FRENTE-(w*w)/(2.2f*(6+FRENTE*.42f))+n*5+n2*6-u;*m=ss(0,1.0f,f)*ss(1.05f,.88f,fabsf(w+n*4)/larg)*ss(-9,-4,u);float bor=ss(5.5f,.4f,f);*esp=*m*(150+190*bor+(95+70*bor)*(noise(v(w*1.35f+n*2.5f,5,u*.10f))-.5f)*2+60*n2);}
static void desaba(void){int w=RL_G.W,h=RL_G.H;if(!H0){H0=malloc((size_t)w*h*2);memcpy(H0,RL_G.h,(size_t)w*h*2);}
 #pragma omp parallel for schedule(dynamic,16)
 for(int y=0;y<h;y++){float kz=(float)((h*.5-.5-y)*RL_G.res/1000);if(kz>150||kz<55)continue;for(int x=0;x<w;x++){float kx=(float)((x+.5-w*.5)*RL_G.res/1000);if(kx<-135||kx>-40)continue;size_t i=(size_t)y*w+x;float a=H0[i];
   if(QUEDA>0){float dx=(kx-(float)DX)/7.5f,dz=(kz-(float)DZ),q=1-dx*dx+.35f*(fbm(v(kx*.5f,3,kz*.5f),4)-.5f);if(q>0){float bor=(float)0+4.0f*sqrtf(fmaxf(q,0)),e=ss(bor+.9f,bor-2.2f,dz)*ss(-24,-8,dz);a-=2900*e*QUEDA*ss(0,.35f,q);}}
   if(FRENTE>0){float m,e;camada(kx,kz,&m,&e);a+=e;}
   RL_G.h[i]=(uint16_t)cl(a,0,65535);}}
 for(int i=0;i<RL_G.n;i++)free(RL_G.mx[i]);rl_piramide(&RL_G,&RL_F);MG[MAPA]=RL_G;}
static void restaura(void){if(H0&&MAPA==0&&(QUEDA>0||FRENTE>0)){QUEDA=FRENTE=0;desaba();}}
// ---------- nuvem de poeira com volume (planos 17, 18 e 19)
static V VC,VD;static float VA,VB,VL,VH,VF,VN; // centro no chão, direção, começo e fim ao longo dela, meia largura, altura, posição da frente, tamanho da bola
#define VGN 420
static float*VG_,VGE;static void poeira_chao(void){if(!VG_)VG_=malloc(VGN*VGN*4);VGE=MODE==18?9:170;
 #pragma omp parallel for
 for(int j=0;j<VGN;j++)for(int i=0;i<VGN;i++)VG_[j*VGN+i]=rl_grade(&RL_G,RL_X+VC.x+(i-VGN/2)*VGE,RL_Z+VC.z+(j-VGN/2)*VGE,0);}
static inline float vchao(float x,float z){float a=cl((x-VC.x)/VGE+VGN/2,0,VGN-1.01f),b=cl((z-VC.z)/VGE+VGN/2,0,VGN-1.01f);int i=a,j=b;a-=i;b-=j;const float*q=VG_+j*VGN+i;return(q[0]*(1-a)+q[1]*a)*(1-b)+(q[VGN]*(1-a)+q[VGN+1]*a)*b;}
static float dens(V p,int oit){float x=p.x-VC.x,z=p.z-VC.z,u=x*VD.x+z*VD.z,w=-x*VD.z+z*VD.x;if(u<VA||u>VB||fabsf(w)>VL)return 0;float g=vchao(p.x,p.z),h=(p.y-g)/VH;if(h>1.25f||h<-.3f)return 0;
 float s=1/VN,t=TS,FN=MODE==17?1.7f:2.3f;V q=v(u*s-VF*s*.72f,p.y*s-t*.30f,w*s);float f0=(VF-w*w/(VL*2.2f)*(MODE==17?.2f:1.f)-u)/VN;if(f0<-1.4f)return 0;float a=fbm(q,3),b=1-fabsf(2*fbm(v(q.x*FN+a*1.3f,q.y*FN-t*.5f,q.z*FN),3)-1);float f=(VF-w*w/(VL*2.2f)*(MODE==17?.2f:1.f)-u)/VN+(a-.5f)*2.4f;
 float top=ss(-.1f,2.2f,f)*(MODE==19?.35f+.65f*ss(13,2,f):MODE==17?ss(26,12,f):1)*ss(1,.62f,fabsf(w)/VL);float d=top*(.55f+.75f*a)+(MODE==17?.40f:.30f)*(b-.62f)*ss(0,.25f,top)-h*.80f;return ss(0,.16f,d)*ss(VA,VA+(VB-VA)*.06f,u);}
static V poeira(V p,V d,float tm,float jit,float*T){*T=1;V c=v(0,0,0);float t0=0,t1=tm;{float a=dot(sub(p,VC),v(VD.x,0,VD.z)),b=d.x*VD.x+d.z*VD.z,e=(-(p.x-VC.x)*VD.z+(p.z-VC.z)*VD.x),f=-d.x*VD.z+d.z*VD.x;float o[3]={a,e,p.y},k[3]={b,f,d.y},lo[3]={VA,-VL,VC.y-VH*1.2f},hi[3]={VB,VL,VC.y+(MODE==17?9000:VH*1.9f)};for(int i=0;i<3;i++){if(fabsf(k[i])<1e-6f){if(o[i]<lo[i]||o[i]>hi[i])return c;continue;}float x=(lo[i]-o[i])/k[i],y=(hi[i]-o[i])/k[i];if(x>y){float z=x;x=y;y=z;}t0=fmaxf(t0,x);t1=fminf(t1,y);}}
 if(t1<=t0)return c;int N=MODE==18?54:120;float s=(t1-t0)/N,tr=1,sg=MODE==18?.030f:MODE==17?.0040f:.0030f;if(MODE==18){s=fminf(s,14);N=(int)fminf(90,(t1-t0)/s);}V amb=mul(rl_ceu_cor(&DIA,v(0,1,0)),.95f);float mu=dot(d,SOL),ph=.55f+.45f*mu*mu+.5f*powf(cl(mu,0,1),4);
 for(int i=0;i<N&&tr>.02f;i++){V q=mad(p,d,t0+(i+jit)*s);float a=dens(q,3);if(a<.004f)continue;float o=0,l=VN*.16f;for(int k=0;k<4;k++){o+=dens(mad(q,SOL,l*(k+.6f)),3)*l;l*=1.7f;}float g=cl((q.y-vchao(q.x,q.z))/VH,0,1);float lu=MODE==17?.88f*expf(-o*sg*2.6f)+.12f*expf(-o*sg*.4f):.80f*expf(-o*sg*1.0f)+.20f*expf(-o*sg*.22f);
  V L_=add(mul(DIA.luz,(MODE==18?.40f:.30f)*ph*lu),mul(amb,.45f+.65f*g));V cor=mixv(v(.60f,.335f,.185f),v(.80f,.52f,.33f),g);if(MODE!=18)cor=mul(had(cor,v(1,.90f,.80f)),.72f);float e=expf(-a*sg*s);c=add(c,mul(had(cor,L_),tr*(1-e)));tr*=e;}
 *T=tr;return c;}
// ---------- a pedra que cai
static V PDR;static float PG;static Tx BAS;
static float d_solta(V p){V q=sub(p,PDR);float r=len(q);if(r>1.6f)return r-1.2f;float c=cosf(PG),s=sinf(PG);q=v(q.x*c-q.y*s,q.x*s+q.y*c,q.z);c=cosf(PG*.6f+1);s=sinf(PG*.6f+1);q=v(q.x,q.y*c-q.z*s,q.y*s+q.z*c);V k=v(q.x/.62f,q.y/.46f,q.z/.50f);float d=(len(k)-1)*.46f,m=-9;for(int t=0;t<11;t++){float o=.60f+.22f*h01(t,5,9);m=fmaxf(m,(dot(k,TX_DIR[(t*13+37)&127])-o)*.48f);}d=fmaxf(d,m);return d+.050f*(fbm(mul(q,5),4)-.5f)-.012f*mt_crista(mul(q,9),3);}
static V pinta_solta(V p,V d){float e=.003f;V n=norm(v(d_solta(v(p.x+e,p.y,p.z))-d_solta(v(p.x-e,p.y,p.z)),d_solta(v(p.x,p.y+e,p.z))-d_solta(v(p.x,p.y-e,p.z)),d_solta(v(p.x,p.y,p.z+e))-d_solta(v(p.x,p.y,p.z-e))));V q=sub(p,PDR);float c=cosf(PG),s=sinf(PG);q=v(q.x*c-q.y*s,q.x*s+q.y*c,q.z);c=cosf(PG*.6f+1);s=sinf(PG*.6f+1);q=v(q.x,q.y*c-q.z*s,q.y*s+q.z*c);V rr;float lod=tx_lod(&ROCHA_,.004f);Mat m;m.cor=mul(tx_tinge(tx_pedra(&ROCHA_,q,n,lod,&rr),v(1.38f,.93f,.68f),.70f),1.9f);m.cor=mul(m.cor,.65f+.7f*fbm(mul(q,4),4));n=tx_pedra_normal(&ROCHA_,q,n,lod,.9f);m.rug=.8f;m.metal=0;m.emis=v(0,0,0);if(dot(n,d)>0)n=norm(mad(n,d,-1.05f*dot(n,d)));float so=1;for(int i=1;i<6;i++)so=fminf(so,.5f+.5f*d_solta(mad(mad(p,n,.02f),SOL,.06f*i))/(.03f*i));return ilum(m,p,n,d,cl(so,0,1),.85f);}
// ---------- mapas desenhados por cima: Holanda (plano 23)
static TxImg BR,NL;static inline float forma(const TxImg*t,float x,float y,float meia){float u=x/meia*.5f+.5f,w=.5f-y/meia*.5f;if(u<.004f||w<.004f||u>.996f||w>.996f)return -60;return(tx_n(t,u,w,0,0).x*255-128)*.5f;} // pontos da imagem até a borda (positivo = dentro)
static double NLX=6,NLZ=48;
static V cena_rel(V p,V d,float*zz){float t;V c=mc_cena(&DIA,p,d,px,&t);
 if(MODE==7){float s=2;for(int i=0;i<90&&s<14;i++){float h=d_solta(mad(p,d,s));if(h<.0015f){*zz=s;return pinta_solta(mad(p,d,s),d);}s+=h*.75f;}}
 if(Q_->perto&&(PEDRAS||COM_AS)){float lim=fminf(t,46),s=.15f;for(int i=0;i<150&&s<lim;i++){V q=mad(p,d,s);if(d.y>0&&!COM_AS&&q.y-base(q.x,q.z)>1.6f)break;int k;float h=d_perto(q,&k);if(h<.0006f*s+.0003f){*zz=s;return pinta_perto(q,d,s,k);}s+=fmaxf(h*.8f,.0008f*s);}
  if(t<46){V q=mad(p,d,t);float so=som_perto(q,v(0,1,0),t),oc=1;{int k;float h=d_perto(mad(q,v(0,1,0),.05f),&k);oc=.55f+.45f*ss(0,.14f,h);}c=mul(had(c,mixv(v(.30f,.31f,.36f),v(1,1,1),so)),oc);}}
 if(MODE==19||MODE==17){V q=mad(p,d,t);if(t<3e5f&&FRENTE>0){float m,e;camada((float)((OX+q.x)/1000),(float)((OZ+q.z)/1000),&m,&e);c=had(c,mixv(v(1,1,1),v(1.20f,1.0f,.84f),m*.8f));}}
 if(MODE==23&&t<2e6f){V q=mad(p,d,t);float x=(float)((OX+q.x)/1000-NLX),z=(float)((OZ+q.z)/1000-NLZ),f=forma(&NL,x,z,240)*240/512.f*2;float a=ss(.05f,.45f,PR),pu=.85f+.15f*sinf(TS*2.6f);float o=1.0f*expf(-p2(f/1.9f))+.30f*expf(-fabsf(f)/7),in=ss(-1,3,f)*(.20f+.10f*ss(.45f,.6f,noise(v(x*.05f,TS*.3f,z*.05f))));c=add(mul(c,1-in*a*.8f),mul(v(.20f,.75f,1.35f),(o+in*.8f)*a*pu));}
 *zz=t;return c;}
// ================================================================ GLOBO: Marte inteiro, com contornos por cima
static Planeta MA;static float LON,INC;static int VIA_=1;
static V azim(V n,float lo0,float la0){float u,w,la;pl_uv(&MA,n,0,&u,&w,&la);float lo=((u-.5f)*360-lo0)*G2R,l0=la0*G2R;float cc=acosf(cl(sinf(l0)*sinf(la)+cosf(l0)*cosf(la)*cosf(lo),-1,1)),k=cc>1e-4f?cc/sinf(cc):1;k*=3390;return v(k*cosf(la)*sinf(lo),k*(cosf(l0)*sinf(la)-sinf(l0)*cosf(la)*cosf(lo)),cc);} // km de verdade em volta do ponto
static V de_ll(float lo,float la){float a=(lo-MA.lon)*G2R,b=la*G2R;return add(add(mul(MA.ex,cosf(b)*sinf(a)),mul(MA.eixo,sinf(b))),mul(MA.ez,-cosf(b)*cosf(a)));}
static V cena_glo(V p,V d,float*t){*t=1e6f;V c=ce_via(d,px,.22f);c=pl_cena(&MA,p,d,SOL,v(3.3f,3.1f,2.9f),px,c,t);if(*t<1e5f){V n=norm(mad(p,d,*t));float mi=fbm(mul(n,95),4)-.5f;c=mul(c,1+.30f*mi);
  if(MODE==2){V q=azim(n,-62.f,-9.5f);float f=forma(&BR,q.x,q.y,2900)*2900/512.f*2,a=ss(-.02f,.06f,PR),lz=px**t*3390;float o=ss(24+lz,10,fabsf(f))*1.2f+.22f*expf(-fabsf(f)/60),in=ss(-10,30,f);c=add(mul(c,1-.14f*in*a),mul(v(.10f,.95f,.52f),(o+in*.045f)*a));}
  if(MODE==28){V q=azim(n,-112,2);float r=len(v(q.x,q.y,0)),e=ss(.08f,.65f,PR);V k=azim(n,-66,-10);(void)k;for(int i=0;i<3;i++){float fr=fmodf(TS*.42f+i/3.f,1),rr=300+2700*fr;c=add(c,mul(v(1.25f,.42f,.12f),e*.55f*ss(70,0,fabsf(r-rr))*(1-fr)*ss(0,.12f,fr)));}c=add(c,mul(v(1.0f,.30f,.06f),e*.38f*expf(-r*r/(2*620*620.f))));}}
 return c;}
// ================================================================ BLOCO: corte da crosta com rocha derretida, inchaço e rachadura
static float INCHA,RACHA,CONE;static Lamp LB[2];
static inline float bojo(float x,float z){return INCHA*.46f*expf(-(p2(x+.36f)*1.7f+p2(z+.05f)*1.2f)/.62f);}
static inline float fenda(float x,float z){float n=.13f*(noise(v(z*2.3f,1,3))-.5f)*2+.05f*(noise(v(z*8,2,3))-.5f)*2,s=0;static const float C_[3][3]={{.56f,.118f,.54f},{.86f,.034f,.16f},{.24f,.030f,.13f}};for(int i=0;i<3;i++){float w=C_[i][1]*RACHA*(1+.35f*(noise(v(z*6,i*3+1,2))-.5f)),dd=fabsf(x-C_[i][0]-n*(i==0?1:.6f));if(w>.002f)s+=C_[i][2]*RACHA*ss(w*1.25f,w*.55f,dd+.02f*(noise(v(z*21,i,x*21))-.5f));}return s;}
static float topo(float x,float z){float h=bojo(x,z)-fenda(x,z)+.030f*(fbm(v(x*3,1,z*3),4)-.5f);static const float C_[3][3]={{-.62f,-.30f,.20f},{-.32f,.10f,.23f},{-.05f,-.42f,.18f}};for(int i=0;i<3;i++){float r=len(v(x-C_[i][0],0,z-C_[i][1]))/C_[i][2]+.10f*(noise(v(x*13,i,z*13))-.5f);h+=CONE*C_[i][2]*.52f*(powf(cl(1-r,0,1),1.25f)-.55f*ss(.20f,.08f,r));}return h;}
static float d_bloco(V p){V b=fm_caixa(v(p.x,p.y+.75f,p.z),v(1.12f,1.6f,.92f),.012f)>.5f?v(9,0,0):v(0,0,0);float c=fm_caixa(v(p.x,p.y+.75f,p.z),v(1.12f,1.6f,.92f),.012f);if(b.x>1)return c;return fmaxf(c,(p.y-topo(p.x,p.z))*.55f);}
static inline float magma(V p){float n=.10f*(fbm(v(p.x*4,p.y*4-TS*.12f,p.z*4),3)-.5f);float a=len(v((p.x+.34f)/1.15f,(p.y+1.62f)/(.42f+.30f*INCHA),p.z*.25f))-.78f;float b=len(v(p.x+.36f+.05f*sinf(p.y*6),0,0))-(.085f+.05f*INCHA+.10f*ss(-.6f,-1.1f,p.y));b=fmaxf(b,p.y-(-.62f+.62f*INCHA));return fm_une(a,b,.25f)+n;} // negativo = rocha derretida
static V cena_bloco(V p,V d,float*zz){V fundo=mul(mixv(v(.060f,.030f,.022f),v(.012f,.010f,.014f),ss(-.35f,.45f,d.y)),1+.8f*expf(-8*p2(d.x)));float t=1.5f;int ok=0;for(int i=0;i<220&&t<12;i++){float h=d_bloco(mad(p,d,t));if(h<.0006f){ok=1;break;}t+=h*.9f;}if(!ok){*zz=12;return fundo;}*zz=t;V q=mad(p,d,t);float e=.0022f;V n=norm(v(d_bloco(v(q.x+e,q.y,q.z))-d_bloco(v(q.x-e,q.y,q.z)),d_bloco(v(q.x,q.y+e,q.z))-d_bloco(v(q.x,q.y-e,q.z)),d_bloco(v(q.x,q.y,q.z+e))-d_bloco(v(q.x,q.y,q.z-e))));
 float hb=bojo(q.x,q.z),pr=hb-q.y;Mat m;m.metal=0;m.rug=.85f;m.emis=v(0,0,0);V rr;int lado=q.z<-.905f||fabsf(q.x)>1.105f;float pix=t*px;
 float ca=pr+.05f*(fbm(v(q.x*1.6f,3,q.z*1.6f),3)-.5f),b1=noise(v(ca*26,1,2)),b2=noise(v(ca*70,4,2)),b3=noise(v(ca*9,7,2));V roc=mixv(mixv(v(.36f,.17f,.095f),v(.55f,.34f,.21f),b1),v(.20f,.105f,.075f),ss(.45f,.75f,b3)*.8f);roc=mul(roc,.7f+.6f*b2);roc=mixv(roc,mul(v(.17f,.095f,.080f),.7f+.8f*fbm(mul(q,9),4)),ss(.55f,.85f,ca));if(!(q.z<-.905f||fabsf(q.x)>1.105f))roc=mul(mixv(roc,v(.36f,.15f,.075f),.6f),1.15f);
 V tx=tx_pedra(&RL_T[3],mul(q,34),n,tx_lod(&RL_T[3],pix*34),&rr);roc=mul(roc,cl((.3f*tx.x+.59f*tx.y+.11f*tx.z)/.16f,.45f,1.7f));
 if(!lado&&n.y>.25f&&pr<.16f){V c=tx_chao(&RL_T[2],q.x*46,q.z*46,tx_lod(&RL_T[2],pix*46),&rr);m.cor=mul(tx_tinge(c,v(1.55f,.86f,.54f),.85f),1.75f);m.cor=mul(m.cor,.75f+.5f*fbm(v(q.x*5,2,q.z*5),4));n=tx_chao_normal(&RL_T[2],q.x*46,q.z*46,n,tx_lod(&RL_T[2],pix*46),1.1f);}else{m.cor=roc;n=norm(mixv(n,tx_pedra_normal(&RL_T[3],mul(q,34),n,tx_lod(&RL_T[3],pix*34),.9f),.8f));}
 float mg=magma(q);if(lado){float k=ss(.012f,-.03f,mg);if(k>0){float fl=fbm(v(q.x*7+1.2f*fbm(mul(q,5),3),q.y*7-TS*.35f,q.z*7),4),qn=ss(.30f,.66f,fl+.25f*ss(0,-.35f,mg));m.cor=mixv(m.cor,v(.05f,.03f,.025f),k);m.emis=mul(mixv(v(.50f,.045f,.004f),v(3.6f,1.05f,.13f),qn*qn),k*(.9f+.1f*sinf(TS*3+fl*9)));}m.emis=add(m.emis,mul(had(m.cor,v(3.2f,.62f,.09f)),expf(-fmaxf(mg,0)*10)*(1-k)));}
 else if(CONE>.3f){static const float C_[3][3]={{-.62f,-.30f,.20f},{-.32f,.10f,.23f},{-.05f,-.42f,.18f}};for(int i=0;i<3;i++){float r=len(v(q.x-C_[i][0],0,q.z-C_[i][1]))/C_[i][2];m.emis=add(m.emis,mul(v(5,1.3f,.2f),ss(.20f,.08f,r)*ss(.3f,1,CONE)));}}
 V l=norm(v(-.62f,.66f,-.42f));float so=1,s=.02f;for(int i=0;i<46&&s<3;i++){float h=d_bloco(mad(mad(q,n,.004f),l,s));so=fminf(so,h/(.05f*s)*.5f+.5f);if(so<.01f){so=0;break;}s+=cl(h,.012f,.12f);}float oc=0;for(int i=1;i<5;i++){float h=.05f*i;oc+=(h-fminf(d_bloco(mad(q,n,h))*1.6f,h))/h;}oc=cl(1-.24f*oc,.15f,1);
 Painel L[2]={mt_painel(v(-3.2f,3.2f,-2.6f),v(0,-.2f,0),1.1f,1.1f,v(15,11.5f,8.6f)),mt_painel(v(3.4f,1.2f,1.8f),v(0,-.3f,0),.8f,1.2f,v(3.7f,3.7f,4.6f))};float sp[2]={ss(0,1,so),oc};return mt_ilumina(m,q,n,d,L,2,sp,0,0,0,v(.16f,.11f,.085f),v(.05f,.03f,.022f),oc);}
// ================================================================ PÃO no forno: a casca abre igual ao chão
static float ABRE;static float d_pao(V p){float a=len(v(p.x/1.28f,p.y/.60f,p.z/.76f));float d=(a-1)*.60f;if(d>.35f)return d*.8f;d+=.045f*(fbm(mul(p,2.2f),3)-.5f)+.010f*(fbm(mul(p,13),3)-.5f);float z0=.07f*sinf(p.x*3.4f+.5f)+.03f*(noise(v(p.x*9,2,1))-.5f),g=(.035f+.20f*ABRE)*sqrtf(fmaxf(0,1-p2(p.x/1.02f))),q=fabsf(p.z-z0);if(p.y>0&&g>.004f){float lip=.035f*ABRE*expf(-p2((q-g*1.15f)/.045f));d-=lip;d+=(.05f+.17f*ABRE)*ss(g,g*.62f,q)*ss(0,.12f,g);}return fmaxf(d,-.36f-p.y)*.62f;}
static V cena_pao(V p,V d,float*zz){float t=1,tp=(-.36f-p.y)/d.y;if(tp<0)tp=99;int k=0;for(int i=0;i<170&&t<9;i++){float h=d_pao(mad(p,d,t));if(h<.0007f){k=1;break;}t+=h;}V forno=add(mul(v(.040f,.017f,.008f),1),mul(v(2.3f,.62f,.12f),.55f*expf(-p2((d.y-.40f)/.05f))*(.65f+.35f*ss(.35f,.6f,noise(v(d.x*7,2,1))))+.05f*expf(-p2((d.y-.35f)/.28f))));
 LB[0]=(Lamp){v(-1.6f,2.3f,.9f),v(0,-1,0),-1,v(17,9.5f,4.6f)};LB[1]=(Lamp){v(1.7f,1.5f,-1.6f),v(0,-1,0),-1,v(9.5f,6.2f,3.9f)};float sl[2]={1,1};
 if(!k){if(tp>9||fabsf(p.x+d.x*tp)>3.4f||p.z+d.z*tp>2.4f){*zz=9;return forno;}t=tp;V q=mad(p,d,t);V rr,c=tx_chao(&BAS,q.x*.35f+3,q.z*.35f,tx_lod(&BAS,t*px*.35f),&rr);Mat m;m.cor=mul(c,1.6f);m.metal=0;m.rug=.42f;m.emis=v(0,0,0);float o=.25f+.75f*ss(0,.45f,d_pao(v(q.x,q.y+.10f,q.z))/.62f);float fl=ss(.62f,.82f,noise(v(q.x*60,1,q.z*60)))*ss(.45f,.65f,noise(v(q.x*2.1f,5,q.z*2.1f)));m.cor=mixv(m.cor,v(.62f,.55f,.45f),fl*.35f);*zz=t;sl[0]=sl[1]=o;V n=tx_chao_normal(&BAS,q.x*.35f+3,q.z*.35f,v(0,1,0),tx_lod(&BAS,t*px*.35f),.6f);return mt_ilumina(m,q,n,d,0,0,0,LB,2,sl,v(.10f,.045f,.02f),v(.02f,.01f,.005f),o);}
 *zz=t;V q=mad(p,d,t);float e=.0016f;V n=norm(v(d_pao(v(q.x+e,q.y,q.z))-d_pao(v(q.x-e,q.y,q.z)),d_pao(v(q.x,q.y+e,q.z))-d_pao(v(q.x,q.y-e,q.z)),d_pao(v(q.x,q.y,q.z+e))-d_pao(v(q.x,q.y,q.z-e))));float a=len(v(q.x/1.28f,q.y/.60f,q.z/.76f)),fundo=ss(.985f,.93f,a),g1=fbm(mul(q,2.6f),4),g2=fbm(mul(q,17),4),g3=noise(mul(q,130));
 V cas=mixv(v(.50f,.27f,.11f),v(.17f,.070f,.028f),cl(.25f+1.5f*(g1-.42f)+.45f*q.y,0,1));cas=mul(cas,.62f+.75f*g2);float far=ss(.52f,.70f,fbm(v(q.x*5,q.y*5,q.z*5+3),4)+.10f*g3)*ss(.35f,.85f,n.y)*(1-fundo);cas=mixv(cas,v(.80f,.71f,.56f),far*.72f);float d2,ce=mt_celula(mul(q,19),&d2,0),por=ss(.10f,.42f,ce);V mio=mul(mixv(v(.70f,.50f,.27f),v(.90f,.74f,.49f),por),.55f+.55f*g2);
 Mat m;m.cor=mixv(cas,mio,fundo);m.rug=mx(.42f+.3f*g2,.92f,fmaxf(fundo,far));m.metal=0;m.emis=v(0,0,0);{float h=.0024f;V o=v(fbm(mul(v(q.x+h,q.y,q.z),34),3),fbm(mul(v(q.x,q.y+h,q.z),34),3),fbm(mul(v(q.x,q.y,q.z+h),34),3));float b=fbm(mul(q,34),3);V g=mul(sub(o,v(b,b,b)),.010f/h*(1+1.4f*fundo));g=mad(g,n,-dot(g,n));n=norm(sub(n,g));}
 for(int j=0;j<2;j++){V l=sub(LB[j].p,q);float L_=len(l);l=mul(l,1/L_);float s=.03f,r=1;for(int i=0;i<34&&s<2;i++){float h=d_pao(mad(mad(q,n,.006f),l,s));r=fminf(r,h/(.10f*s)*.5f+.5f);if(r<.01f){r=0;break;}s+=cl(h,.012f,.12f);}sl[j]=.06f+.94f*ss(0,1,r);}
 float oc=.45f+.55f*ss(-.36f,.05f,q.y);oc*=1-.35f*fundo;return mt_ilumina(m,q,n,d,0,0,0,LB,2,sl,v(.20f,.085f,.034f),v(.05f,.022f,.010f),oc);}
// ================================================================ RIO na Terra: cânion cavado pela água
static TxImg CEU_;static Tx PEN,SEI;static inline float curso(float z){return 150*sinf(z/330+.4f)+52*sinf(z/131+1);}
static float rio_h(float x,float z,float pix){float d=fabsf(x-curso(z)),n=fbm(v(x/150,1,z/150),4)-.5f;float f=d+150*n*ss(20,140,d)-46-10*(noise(v(x/19,3,z/19))-.5f);if(f<0)return f*.10f;float e=f/430,h;float q=fminf(e,1.02f)*7,i=floorf(q),r=q-i;h=(i+.22f*r+.78f*ss(.36f,.98f,r+.10f*(noise(v(x/26,i,z/26))-.5f)))/7*690;h*=ss(0,.10f,e)*.85f+.15f;h+=26*n*ss(0,.2f,e);if(pix<6)h+=3.2f*(mt_crista(v(x/34,2,z/34),2)-.5f)*ss(.02f,.12f,e);if(pix<1.2f)h+=1.3f*(fbm(v(x/4.2f,2,z/4.2f),3)-.5f)*ss(0,.03f,e);return h;}
static V rio_ceu(V d){V c=tx_volta(&CEU_,v(d.x,fabsf(d.y)+.02f,d.z),.18f,.6f);return mul(c,.92f);}
static float rio_marcha(V p,V d,float t,int N){for(int i=0;i<N&&t<9000;i++){V q=mad(p,d,t);if(q.y>760&&d.y>0)return -1;float h=q.y-rio_h(q.x,q.z,t*px);if(h<.0009f*t+.01f)return t;t+=fmaxf(h*.40f,.0012f*t);}return -1;}
static V rio_pinta(V p,V d,float t,int leve){float pix=t*px,e=fmaxf(pix*3.f,2.2f),h=rio_h(p.x,p.z,pix);V n=norm(v(rio_h(p.x-e,p.z,pix)-rio_h(p.x+e,p.z,pix),2*e,rio_h(p.x,p.z-e,pix)-rio_h(p.x,p.z+e,pix))),n0=n,rr;float y=h+14*(noise(v(p.x/90,1,p.z/90))-.5f),b=noise(v(y/31,1,1)),b2=noise(v(y/8.f,5,1)),b3=noise(v(y/2.4f,8,1));
 V c=mixv(v(.40f,.165f,.085f),v(.62f,.41f,.255f),ss(.35f,.65f,b));c=mixv(c,v(.30f,.12f,.075f),ss(.5f,.8f,b2)*.7f);c=mul(c,.78f+.42f*b3);float S=.055f,pa=ss(.93f,.72f,n0.y);V tp=tx_pedra(&PEN,mul(p,S),n0,tx_lod(&PEN,pix*S),&rr);float g=cl((.3f*tp.x+.59f*tp.y+.11f*tp.z)/.22f,.35f,1.9f);if(!leve)n=norm(mixv(n,tx_pedra_normal(&PEN,mul(p,S),n0,tx_lod(&PEN,pix*S),1.2f),.9f));c=mul(c,mx(1,g,.85f));
 V ch=mixv(v(.42f,.24f,.135f),v(.50f,.35f,.22f),noise(v(p.x/14,2,p.z/14)));float ve=ss(.50f,.62f,noise(v(p.x/5.1f,3,p.z/5.1f))*.6f+.4f*noise(v(p.x/1.9f,4,p.z/1.9f)))*ss(130,8,h)*ss(.2f,2.5f,h);ch=mixv(ch,mul(v(.070f,.105f,.030f),.6f+.9f*noise(v(p.x*1.3f,6,p.z*1.3f))),ve*.92f);c=mixv(ch,c,pa);
 float s=1;if(!leve){float u=3;V o=mad(p,n0,5+e*3);o.y+=2;for(int i=0;i<60&&u<1500;i++){V q=mad(o,SOL,u);float k=q.y-rio_h(q.x,q.z,8);s=fminf(s,(k+3)/(6+.03f*u)*.5f+.5f);if(s<.01f){s=0;break;}u*=1.0f;u+=fmaxf(k*.5f,3+u*.03f);}}float nl=cl(dot(n,SOL),0,1);V amb=mixv(v(.12f,.085f,.060f),v(.27f,.33f,.44f),.5f+.5f*n.y);float ab=.45f+.55f*ss(0,420,h);return add(mul(had(c,v(3.0f,2.55f,2.0f)),nl*ss(0,1,s)),mul(had(c,amb),ab*1.25f));}
static V cena_rio(V p,V d,float*zz){float t=rio_marcha(p,d,2,420),ta=d.y<0?-p.y/d.y:-1;V c;V hz=v(.60f,.66f,.74f);if(ta>0&&(t<0||ta<t+.02f*t)&&rio_h(p.x+d.x*ta,p.z+d.z*ta,1)<0){t=ta;V q=mad(p,d,t);float fo=.10f*ss(900,60,t)+.015f;V n=mt_ondas(q.x*.22f,q.z*.22f-TS*.5f,TS*1.3f,fo),r=norm(mad(d,n,-2*dot(d,n)));r.y=fabsf(r.y)+.004f;r=norm(r);float tr=rio_marcha(q,r,1.5f,130),fr=mt_fresnel_agua(cl(-dot(d,n),0,1),1.33f);V e=tr>0?rio_pinta(mad(q,r,tr),r,tr,1):rio_ceu(r);float raso=ss(46,30,fabsf(q.x-curso(q.z))+6*noise(v(q.x*.1f,1,q.z*.1f)));V fun=mixv(v(.20f,.135f,.070f),v(.070f,.105f,.062f),raso);c=add(mul(fun,(1-fr)*.95f),mul(e,fr));c=add(c,mul(v(3,2.6f,2),.5f*fr*powf(cl(dot(r,SOL),0,1),260)*6));float es=ss(.80f,.95f,noise(v(q.x*.23f,TS*.6f,q.z*.12f-TS*1.1f))*.7f+.3f*noise(v(q.x*1.3f,TS,q.z*.8f-TS*4)));c=mixv(c,v(.75f,.74f,.70f),es*.5f*ss(700,50,t));}
 else if(t<0){*zz=2e4f;return rio_ceu(d);}else c=rio_pinta(mad(p,d,t),d,t,0);*zz=t;return mixv(hz,c,expf(-t*5.5e-5f));}
// ================================================================ SOLO: corte do chão com gelo embaixo da poeira
static Tx SOLO_;static inline float solo_h(float x,float z){return .10f*(noise(v(x*1.1f,2,z*1.1f))-.5f)+.035f*(noise(v(x*3.7f,5,z*3.7f))-.5f)+tx_chao_alt(&SOLO_,x,z,1.5f)*.8f;}
static float d_solo(V p,int*k){*k=0;float a=(p.y-solo_h(p.x,p.z))*.8f;float id;float b=tx_pedras(v(p.x+.3f,p.y-.02f,p.z+.1f),.75f,.42f,43,&id);if(b<a){a=b;ID_=id;*k=1;}if(p.y<.2f){b=tx_pedras(v(p.x,p.y-.01f,p.z),.17f,.40f,73,&id);if(b<a){a=b;ID_=id+.4f;*k=1;}}return fmaxf(a,-p.z);}
static inline float gelo_lim(float x,float z){return -.46f+.13f*(noise(v(x*1.3f,3,z*1.3f))-.5f)*2+.05f*(noise(v(x*5,4,z*5))-.5f);}
static V cena_solo(V p,V d,float*zz){float t=.2f;int k=0,ok=0;for(int i=0;i<240&&t<60;i++){V q=mad(p,d,t);if(q.y>1&&d.y>0)break;float h=d_solo(q,&k);if(h<.0004f*t+.0002f){ok=1;break;}t+=fmaxf(h*.9f,.0004f*t);}if(!ok){*zz=400;return rl_ceu_cor(&DIA,d);}*zz=t;V q=mad(p,d,t);float pix=t*px,so,h=solo_h(q.x,q.z),e=fmaxf(.0015f,pix);int kk;V n;Mat m;m.metal=0;m.rug=.9f;m.emis=v(0,0,0);V rr;
 #define DS(a) d_solo(a,&kk)
 n=norm(v(DS(v(q.x+e,q.y,q.z))-DS(v(q.x-e,q.y,q.z)),DS(v(q.x,q.y+e,q.z))-DS(v(q.x,q.y-e,q.z)),DS(v(q.x,q.y,q.z+e))-DS(v(q.x,q.y,q.z-e))));DS(q);float id=ID_;int face=q.z<.004f+pix&&q.y<h-.004f;float oc=1;
 if(face){n=v(0,0,-1);float L_=gelo_lim(q.x,0),y=q.y-L_,g=fbm(v(q.x*5,q.y*5,3),4),g2=fbm(v(q.x*24,q.y*24,5),3);V r2;V c=tx_pedra(&SOLO_,v(q.x,q.y,0),n,tx_lod(&SOLO_,pix),&rr);V ter=mul(tx_tinge(c,v(1.5f,.88f,.60f),.8f),.85f);ter=mul(ter,mx(.62f,1.05f,ss(-.30f,0,q.y-h+.15f))*(.7f+.6f*g));n=norm(add(n,mul(v(g2-.5f,noise(v(q.x*31,q.y*31,9))-.5f,0),.9f)));
  {float idp,a=tx_pedras(v(q.x*1.0f+7,(q.y-.8f)*0+.02f,q.y+3),.21f,.34f,91,&idp);if(a<0&&y>.02f){V cc=tx_pedra(&ROCHA_,v(q.x,q.y,idp*5),n,tx_lod(&ROCHA_,pix),&r2);ter=mul(tx_tinge(cc,v(1.35f,.95f,.72f),.7f),1.6f*(.6f+.7f*idp));n=norm(add(n,v(0,.35f*ss(-.03f,0,a),0)));}}
  float ge=ss(.03f,-.05f,y+.10f*(g-.5f));V d2=v(q.x*3.1f+.9f*g,q.y*3.1f,1.5f);float c2,ce=mt_celula(d2,&c2,0),ra=ss(.055f,.0f,c2-ce),bo=ss(.62f,.80f,fbm(v(q.x*9,q.y*14,1),4));V gl=mixv(v(.34f,.56f,.70f),v(.80f,.90f,.96f),.30f*bo+.8f*ra+.35f*(g2-.3f));float suj=ss(.50f,.58f,.05f*(g2-.5f)+.07f*(fbm(v(q.x*46,q.y*46,2),3)-.5f)+fbm(v(q.x*2.6f,q.y*6.5f,7),4));{float c3,cc=mt_celula(v(q.x*17+2.2f*g2,q.y*17,4),&c3,0),c5,cd=mt_celula(v(q.x*52,q.y*52,6),&c5,0),fi=fbm(v(q.x*120,q.y*120,3),3),jn=ss(.10f,.0f,c3-cc),j2=ss(.12f,.0f,c5-cd);gl=mul(gl,(.50f+.42f*fi)*(.86f+.30f*jn+.12f*j2)*(.80f+.40f*h01((int)floorf(cc*9),(int)floorf(c3*9),3)));n=norm(add(n,v(.55f*(cc-.35f)*ge,.55f*(c3-.55f)*ge+.35f*(fi-.5f)*ge,0)));}gl=mixv(gl,mul(ter,1.1f),suj*.80f);m.cor=mixv(ter,gl,ge);m.rug=mx(.9f,.16f+.35f*g2,ge*(1-suj*.8f));m.emis=mul(v(.035f,.085f,.115f),ge*(1-suj)*(1-.4f*ra)*ss(-1.7f,-.4f,q.y)*1.5f);if(ge>.3f)n=norm(add(n,v(.5f*(g-.5f),.6f*(fbm(v(q.x*7,q.y*7,8),3)-.5f),0)));oc=.65f+.35f*ss(.0f,.10f,h-q.y);oc*=.8f+.2f*ss(-1.6f,-.3f,q.y);}
 else if(k==1){V q2=add(q,v(id*13,id*5,id*9));m.cor=mul(tx_tinge(tx_pedra(&ROCHA_,q2,n,tx_lod(&ROCHA_,pix),&rr),v(1.42f,.92f,.66f),.72f),1.7f);n=tx_pedra_normal(&ROCHA_,q2,n,tx_lod(&ROCHA_,pix),.8f);oc=.5f+.5f*ss(0,.12f,q.y-h);}
 else{float lod=tx_lod(&SOLO_,pix);m.cor=mul(tx_tinge(tx_chao(&SOLO_,q.x,q.z,lod,&rr),v(1.5f,.88f,.60f),.8f),1.1f);n=tx_chao_normal(&SOLO_,q.x,q.z,n,lod,.6f);}
 if(dot(n,d)>0)n=norm(mad(n,d,-1.05f*dot(n,d)));so=1;{float s=.012f;for(int i=0;i<44&&s<5;i++){float a=DS(mad(mad(q,n,.006f),SOL,s));so=fminf(so,a/(.03f*s)*.5f+.5f);if(so<.01f){so=0;break;}s+=cl(a,.01f,.2f);}so=ss(0,1,so);}return ilum(m,q,n,d,so,oc);}
// ================================================================ DUNAS de areia escura no fundo do cânion, com areia correndo no vento
static Tx AREIA_;static inline float crista(float x,float z,float*fr,float*amp){float u=x+.28f*z+46*(noise(v(x/210,1,z/150))-.5f)*2+13*(noise(v(x/60,7,z/48))-.5f)*2,f=u/118,k=floorf(f);f-=k;*fr=f;*amp=.55f+.75f*noise(v(k*.73f,3,z/170));return k;}
static float duna_h(float x,float z){float f,a;crista(x,z,&f,&a);float c=.70f,h=f<c?.5f*(f/c)*(1+(f/c)):cl(1-(f-c)/(1-c),0,1);if(f>=c)h=h*(.86f+.14f*h);float b=(17*a*h+2.4f*(noise(v(x/70,4,z/70))-.5f))*ss(2600,1500,z);
 if(z>2200){float m=ss(2200,11500,z),r=fbm(v(x/1900+2,1,z/2600),5),q=(r+m*.75f)*5,i=floorf(q),t=q-i;b+=m*((i+.35f*t+.65f*ss(.5f,.95f,t))/5*1500+230*(mt_crista(v(x/620,2,z/900),4)-.4f));}return b;}
static V cena_duna(V p,V d,float*zz){float t=.4f,veu=0;int ok=0;for(int i=0;i<620&&t<16000;i++){V q=mad(p,d,t);if(q.y>3300&&d.y>0)break;float h=q.y-duna_h(q.x,q.z);if(h<.0007f*t+.004f){ok=1;break;}float s=fmaxf(h*.42f,(t>900?.0045f:.0016f)*t);if(h<2.6f&&t<420){float f,a;crista(q.x,q.z,&f,&a);float w=ss(.40f,.69f,f)*ss(.995f,.72f,f);if(w>.01f)veu+=fminf(s,3)*w*expf(-h/.55f)*ss(.42f,.72f,fbm(v(q.x*.16f-TS*2.3f,q.y*.7f,q.z*.55f),3));}t+=s;}
 V c;float pix=t*px;if(!ok){*zz=2e4f;c=rl_ceu_cor(&DIA,d);t=2e4f;}else{*zz=t;V q=mad(p,d,t);float e=fmaxf(pix*1.1f,.10f);V n=norm(v(duna_h(q.x-e,q.z)-duna_h(q.x+e,q.z),2*e,duna_h(q.x,q.z-e)-duna_h(q.x,q.z+e))),n0=n,rr;Mat m;m.metal=0;m.rug=.95f;m.emis=v(0,0,0);
  if(q.z<2300){float f,a;crista(q.x,q.z,&f,&a);float lod=tx_lod(&AREIA_,pix);V tx=tx_chao(&AREIA_,q.x,q.z,lod,&rr);float g=cl((.3f*tx.x+.59f*tx.y+.11f*tx.z)/.30f,.6f,1.5f),po=fbm(v(q.x/34,3,q.z/21),4);m.cor=mul(mixv(v(.092f,.064f,.053f),v(.25f,.145f,.088f),ss(.50f,.72f,po)*.55f+.22f*ss(.74f,.98f,f)),g);
   // marcas de vento: ondinhas de 30 cm, sempre de través para o vento, que somem ao longe e na face que escorrega
   float w=ss(.09f,.02f,pix)*ss(.76f,.66f,f),W2=ss(.9f,.2f,pix)*ss(.76f,.66f,f),u=q.x*9.5f+q.z*1.6f+3.6f*noise(v(q.x*.55f,5,q.z*.55f))+1.1f*noise(v(q.x*2.1f,6,q.z*2.1f)),u2=q.x*1.35f+q.z*.33f+3.2f*noise(v(q.x*.09f,5,q.z*.12f));n=norm(v(n.x-.20f*w*cosf(u*2)-.075f*W2*cosf(u2*2),n.y,n.z-.05f*w*cosf(u*2)));m.cor=mul(m.cor,1+.13f*w*sinf(u*2)+.05f*W2*sinf(u2*2));
   float es=ss(.50f,.80f,fbm(v(q.x*.055f-TS*1.25f,2,q.z*.42f),4))*ss(.1f,.6f,f)*ss(.80f,.70f,f);m.cor=mixv(m.cor,v(.46f,.27f,.165f),es*.42f);}
  else{float y=q.y+30*noise(v(q.x/300,1,q.z/300)),b1=noise(v(y/95,1,1)),b2=noise(v(y/31,5,1));m.cor=mixv(mixv(v(.22f,.120f,.080f),v(.40f,.235f,.145f),b1),v(.15f,.085f,.062f),ss(.5f,.8f,b2)*.6f);V tx=tx_pedra(&RL_T[3],mul(q,.055f),n,tx_lod(&RL_T[3],pix*.055f),&rr);m.cor=mul(m.cor,cl((.3f*tx.x+.59f*tx.y+.11f*tx.z)/.16f,.6f,1.5f));}
  float s=1,u=e*2+.3f;for(int i=0;i<54&&u<2600;i++){V k=mad(mad(q,n0,.02f+pix),SOL,u);float h=k.y-duna_h(k.x,k.z);s=fminf(s,h/(.02f*u)*.5f+.5f);if(s<.01f){s=0;break;}u+=fmaxf(h*.55f,.10f+u*.045f);}c=ilum(m,q,n,d,ss(0,1,s),.9f);
  float ar=expf(-t*4.6e-5f);c=mixv(mul(rl_ceu_cor(&DIA,norm(v(d.x,.02f,d.z))),.95f),c,ar);}
 float a=1-expf(-veu*.42f);return mixv(c,add(mul(had(v(.46f,.27f,.16f),DIA.luz),.42f),v(.05f,.032f,.02f)),a*.85f);}
// ================================================================ SONDA em órbita (forma genérica, sem marca), com Marte embaixo
static float GS_;static V SO;static inline V sat_l(V p){V q=sub(p,SO);float c=cosf(GS_),s=sinf(GS_);q=v(q.x*c-q.z*s,q.y,q.x*s+q.z*c);c=cosf(.42f);s=sinf(.42f);return v(q.x*c-q.y*s,q.x*s+q.y*c,q.z);}
static float d_sat(V p,int*k){V q=sat_l(p);float r=len(q);if(r>4.2f){*k=0;return r-3.9f;}float a=fm_caixa(q,v(.42f,.62f,.40f),.03f),b;*k=1;for(int i=0;i<3;i++){b=fm_cilindro(sub(q,v(-.22f+.22f*i,-.72f,.05f*i)),.075f,.12f,.01f);if(b<a){a=b;*k=3;}}V w=v(fabsf(q.x)-2.05f,q.y-.05f,q.z);{float c=cosf(.5f),s=sinf(.5f);w=v(w.x,w.y*c-w.z*s,w.y*s+w.z*c);}b=fm_caixa(w,v(1.35f,.50f,.018f),.006f);if(b<a){a=b;*k=2;}b=fm_barra(q,v(-.8f,.05f,0),v(.8f,.05f,0),.035f,.035f);if(b<a){a=b;*k=3;}{V o=sub(q,v(0,.62f,-.42f));float c=cosf(.7f),s=sinf(.7f);o=v(o.x,o.y*c-o.z*s,o.y*s+o.z*c);float rr=sqrtf(o.x*o.x+o.z*o.z),y=o.y-.55f*rr*rr;b=fmaxf(fabsf(y)*.75f-.012f,rr-.52f);if(b<a){a=b;*k=4;}b=fm_barra(o,v(0,0,0),v(0,.34f,0),.02f,.045f);if(b<a){a=b;*k=3;}}return a;}
static V cena_sat(V p,V d,float*zz){float tg;V fundo=cena_glo(p,d,&tg);V dc=v(dot(d,R),dot(d,U),dot(d,F)),l=v(dot(SOL,R),dot(SOL,U),dot(SOL,F));V baixo=v(dot(norm(mul(p,-1)),R),dot(norm(mul(p,-1)),U),dot(norm(mul(p,-1)),F));float t=2;int k=0,ok=0;for(int i=0;i<150&&t<22;i++){float h=d_sat(mul(dc,t),&k);if(h<.0012f){ok=1;break;}t+=h*.9f;}if(!ok){*zz=1e6f;return fundo;}*zz=t;V q=mul(dc,t);float e=.0018f;int kk;V n=norm(v(d_sat(v(q.x+e,q.y,q.z),&kk)-d_sat(v(q.x-e,q.y,q.z),&kk),d_sat(v(q.x,q.y+e,q.z),&kk)-d_sat(v(q.x,q.y-e,q.z),&kk),d_sat(v(q.x,q.y,q.z+e),&kk)-d_sat(v(q.x,q.y,q.z-e),&kk)));V s=sat_l(q);Mat m;if(k==1){m=mt_material(MT_OURO,mul(s,1.6f));n=mt_relevo(MT_OURO,mul(s,2.2f),n,.030f,.004f);if(fabsf(s.x)<.26f&&s.z<-.38f&&s.y>-.35f&&s.y<.30f){m=mt_material(MT_TINTA,s);m.cor=mul(v(.75f,.75f,.74f),.8f+.3f*fbm(mul(s,9),3));}}
 else if(k==2){float x=fabsf(s.x)-2.05f,a=fabsf(x/.225f-floorf(x/.225f)-.5f),c=cosf(.5f),b=(s.y-.05f)*c-s.z*sinf(.5f);float bb=fabsf(b/.166f-floorf(b/.166f)-.5f),g=fmaxf(ss(.462f,.485f,a),ss(.455f,.48f,bb)),fi=ss(.40f,.5f,fabsf(b/.0277f-floorf(b/.0277f)-.5f));float id=h01((int)floorf(x/.225f)+9,(int)floorf(b/.166f)+9,s.x>0);m.cor=mixv(mul(v(.022f,.036f,.105f),.7f+.7f*id),v(.55f,.56f,.58f),fmaxf(g*.85f,fi*.22f));m.metal=g*.7f;m.rug=.20f+.25f*g+.1f*id;m.emis=v(0,0,0);}
 else if(k==4){m.cor=mul(v(.82f,.81f,.78f),.85f+.2f*fbm(mul(s,6),3));m.metal=0;m.rug=.45f;m.emis=v(0,0,0);}else{m=mt_material(MT_ALUMINIO,mul(s,3));m.rug=.3f;}
 if(dot(n,dc)>0)n=mul(n,-1);float so=1,u=.03f;for(int i=0;i<44&&u<5;i++){float h=d_sat(mad(mad(q,n,.008f),l,u),&kk);so=fminf(so,h/(.02f*u)*.5f+.5f);if(so<.01f){so=0;break;}u+=cl(h,.012f,.4f);}so=ss(0,1,so);V luz=v(2.6f,2.5f,2.35f),vv=mul(dc,-1),f0=mixv(v(.045f,.045f,.045f),m.cor,m.metal),c=mul(had(mul(m.cor,1-m.metal),luz),cl(dot(n,l),0,1)*so);c=add(c,mul(had(mt_fresnel(f0,cl(dot(n,vv),0,1),m.rug),luz),so*cl(dot(n,l),0,1)*fminf(mt_ggx(n,l,vv,fmaxf(m.rug,.18f)),9)));V r=mad(dc,n,-2*dot(dc,n));V amb=mul(v(.42f,.20f,.105f),ss(-.25f,.8f,dot(n,baixo))*.75f);c=add(c,had(m.cor,amb));c=add(c,mul(had(mt_fresnel(f0,cl(dot(n,vv),0,1),m.rug),v(.62f,.30f,.16f)),ss(.05f,.55f+m.rug*.4f,dot(r,baixo))));Painel L={0};(void)L;c=add(c,had(f0,mul(v(.07f,.075f,.09f),ss(.2f,-.8f,dot(r,baixo)))));return c;}
// ================================================================ CÂMERAS
static V V3(float a,float b,float c){return v(a,b,c);}
static float su(float e){return mx(e,e*e*(3-2*e),.6f);}
static void prepara(int ultimo){FOCO=10;ABERT=0;REB=0;CG=MT_COR_NEUTRA;CG.expo=1.02f;CG.brilho*=.6f;COM_AS=PEDRAS=0;Q_=0;GRADE=GRADE2=0;for(size_t i=0;i<sizeof TK/sizeof*TK;i++)if(TK[i].modo==MODE)Q_=&TK[i];float e=PR,g;
 if(Q_){FAM=REL;const Tk*q=Q_;if(MAPA!=q->mapa){mapa_abre(q->mapa);LGX=1e9;}if(!RL_TOK)rl_prepara(0);RL_Y0=0;RL_EX=MODE==13?2.5f:1;FAIXA=MODE==8||MODE==17?2.1f:MODE==7?1.8f:1;if(MODE!=17&&MODE!=18&&MODE!=19)restaura();float a=q->sg*G2R,b=q->sa*G2R;if(MODE==26)b=mx(4.6f,2.9f,e)*G2R;SOL=v(sinf(a)*cosf(b),sinf(b),cosf(a)*cosf(b));DIA=rl_dia(SOL,q->ar,0);
  switch(MODE){
  case 6:{origem(-19.80,10.935);grade_local(-19.80,10.935);COM_AS=PEDRAS=1;float y=base(0,0);AS=as_pose(v(0,y-.01f,0),v(-.12f,0,1),ss(.35f,.6f,e),S_);float s=su(e);V c0=v(1.5f,y+2.0f,-6.6f),c1=v(-2.2f,y+7.2f,-16.5f);V p=mixv(c0,c1,s);p.y=fmaxf(p.y,base(p.x,p.z)+1.0f);mira(p,v(mx(-.3f,-1.2f,s),y+mx(.9f,1.6f,s),mx(0,14.0f,s)),mx(42,46,s),0);REB=1.1f;break;}
  case 7:{origem(-52,93);float y0=2600,tq=61*powf(cl(e,0,1.02f),1.0f),y=y0-.5f*3.71f*tq*tq*1.0f;float g_=rl_alt(0,0,200);y=fmaxf(y,g_+260);PDR=v(0,y,0);PG=TS*1.5f;float an=mx(-.25f,.10f,e);V p=v(sinf(an)*5.2f,y+1.1f,-cosf(an)*5.2f);mira(p,v(-.15f+.25f*sinf(TS*.8f),y-.35f,0),46,.03f*sinf(TS*1.3f));break;}
  case 8:{origem(-52,92);float s=su(e);V al=no_mapa(mx(-53.0,-51.6,s),112.5,0);al.y=mx(2900,300,s);V p=no_mapa(mx(-51,-53.4,s),mx(97,97.6,s),0);p.y=fmaxf(mx(3300,-300,s),no_mapa(mx(-51,-53.4,s),mx(97,97.6,s),260).y);mira(p,al,mx(36,40,s),0);break;}
  case 9:{origem(-150,90);grade_local(-150,90);COM_AS=PEDRAS=1;float y=base(0,0),s=su(e);AS=as_pose(v(0,y-.01f,0),v(.25f,0,-1),0,S_);V p=mixv(v(-1.6f,y+1.7f,6.4f),v(3.0f,y+5.2f,19.f),s);p.y=fmaxf(p.y,base(p.x,p.z)+1.0f);mira(p,v(0,y+mx(1.3f,1.9f,s),0),42,0);REB=1.1f;break;}
  case 3:break;
  case 17:{DX=-53;DZ=119;origem(-52,100);QUEDA=ss(.03f,.80f,e);FRENTE=0;if(ultimo)desaba();float s=su(e);V al=no_mapa(-52.8,112,0);al.y=mx(2500,1300,s);V p=no_mapa(mx(-50.5,-54,s),mx(93,91.5,s),0);p.y=mx(2600,2100,s);mira(p,al,mx(36,40,s),0);VC=v((float)(DX*1000-OX),-1500,(float)((DZ+1)*1000-OZ));VD=v(.05f,0,-.9987f);VA=-1500;VB=26000;VL=9500;VH=760;VF=mx(-1800,14500,powf(cl(e,0,1),1.2f));VN=1050;break;}
  case 18:{DX=-102;DZ=131;origem(-84,92.5);QUEDA=1;FRENTE=0;if(ultimo)desaba();float u=TS*100;V D_=v(DIRX,0,DIRZ);VC=v(0,rl_alt(0,0,100),0);VD=D_;VA=-1500;VB=900;VL=1500;VH=330;VF=u;VN=105;float c=u+mx(560,330,su(e));V p=v(D_.x*c+60,0,D_.z*c);p.y=rl_alt(p.x,p.z,40)+mx(34,16,e);V al=v(D_.x*(u-60)-20,p.y+118,D_.z*(u-60));mira(p,al,60,.02f*sinf(TS*2.1f));P.y+=.8f*(noise(v(TS*7,1,1))-.5f);break;}
  case 19:{DX=-102;DZ=131;origem(-80,88);QUEDA=1;FRENTE=mx(9,40,ss(-.05f,.86f,e));if(ultimo)desaba();float s=su(e);V al=no_mapa(mx(-86,-80,s),mx(95,90,s),0);al.y=-4700;V p=add(al,v(mx(14000,22000,s),mx(40000,50000,s),mx(-52000,-46000,s)));mira(p,al,50,0);VC=v((float)(PEX*1000-OX),-4800,(float)(PEZ*1000-OZ));VD=v(DIRX,0,DIRZ);VA=-6000;VB=44000;VL=13000;VH=mx(1500,450,ss(.55f,1,e));VF=FRENTE*1000;VN=1500;break;}
  case 20:{origem(-140,95);grade_local(-140,95);PEDRAS=1;float s=e;V p=v(mx(-1.5f,.6f,s),0,mx(-4,0,s));p.y=base(p.x,p.z)+mx(1.5f,.62f,su(s));mira(p,v(1.5f,base(1.5f,5)+mx(.25f,-.2f,s),mx(6,3.6f,s)),50,0);REB=1.1f;FOCO=mx(5,2.6f,s);ABERT=2.2f;break;}
  case 23:{origem(NLX,NLZ);float s=su(e);V al=v(0,-2500,-30000);V p=v(mx(-40000,20000,s),mx(430000,360000,s),mx(-260000,-225000,s));mira(p,al,44,0);break;}
  case 26:{origem(160,125.2);grade_local(160,125.2);COM_AS=PEDRAS=1;float y=base(0,0),s=su(e);AS=as_pose(v(0,y-.01f,0),v(.05f,0,-1),0,S_);V p=mixv(v(1.4f,y+1.25f,6.8f),v(.5f,y+1.7f,8.6f),s);p.y=fmaxf(p.y,base(p.x,p.z)+.7f);p.y=fmaxf(y+mx(1.75f,2.0f,s),base(p.x,p.z)+1.2f);mira(p,add(p,v(mx(-.17f,-.09f,s),mx(-.035f,-.05f,s),-1)),46,0);break;}
  case 29:{origem(-19.80,10.935);grade_local(-19.80,10.935);PEDRAS=1;float s=su(cl(e*1.15f,-.02f,1.02f));V p=v(mx(1.2f,.0f,s),0,mx(-13,9,s));p.y=mx(base(1.2f,-13),base(0,9),s)+mx(2.4f,4.5f,s);float an=mx(-7,-27,ss(.1f,.95f,e))*G2R;mira(p,add(p,v(-.10f,tanf(an),1)),56,.012f*sinf(TS*1.7f));break;}
  default:{const char*vs=getenv("VISTA");static Tk vt;if(vs){double z[11];sscanf(vs,"%lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf",z,z+1,z+2,z+3,z+4,z+5,z+6,z+7,z+8,z+9,z+10);if(MAPA!=(int)z[0])mapa_abre((int)z[0]);RL_EX=getenv("EXAG")?atof(getenv("EXAG")):1;vt=(Tk){0,(int)z[0],z[8],z[9],z[10],z[1],z[2],z[3],z[1],z[2],z[3],z[4],z[5],z[6],z[7],0,0};q=&vt;float a=q->sg*G2R,b=q->sa*G2R;SOL=v(sinf(a)*cosf(b),sinf(b),cosf(a)*cosf(b));DIA=rl_dia(SOL,q->ar,0);}origem(q->ax,q->az);float s=e;V a_=no_mapa(q->ax,q->az,q->ay),b_=no_mapa(q->bx,q->bz,0);b_.y=a_.y+(q->by-q->ay);if(q->perto==2)b_.y=a_.y+(q->by-q->ay);V al=no_mapa(q->ox,q->oz,q->oy);if(MODE==4||MODE==25||MODE==24)b_.y=no_mapa(q->bx,q->bz,q->by).y;V p=mixv(a_,b_,s);mira(p,al,q->fov,MODE==1?mx(-.10f,.06f,s):0);}}if((q->perto==1||MODE==25||MODE==18)&&!getenv("VISTA")){if(ultimo)grade_media(MODE);GRADE2=L2M==MODE;}GRADE=q->perto==1&&LG&&!getenv("VISTA");
  if(MODE==3)Q_=0;return;}
 switch(MODE){
 case 3:case 2:case 12:case 28:{FAM=GLO;float s=su(e);float lo=-62,la=-9,D=3,fv=44;V al=v(0,0,0);SOL=norm(v(-.75f,.30f,-.62f));if(MODE==2){lo=mx(-69,-62,s);D=mx(3.75f,3.50f,s);la=-13;fv=44;}
   if(MODE==3){lo=mx(-74,-70,s);D=1+2.3f*powf(.20f,s);la=mx(-6,-10,s);SOL=norm(v(-.82f,.25f,-.5f));}
   if(MODE==12){lo=mx(-104,-92,s);la=2;D=mx(3.0f,2.7f,s);SOL=norm(v(-.80f,.22f,-.55f));}
   if(MODE==28){lo=mx(-84,-92,s);la=-3;D=mx(1.95f,3.1f,s);SOL=norm(v(-.70f,.34f,-.62f));}
   pl_poe(&MA,v(0,0,0),1,lo,0);float a=la*G2R;V p=v(0,sinf(a)*D,-cosf(a)*D);mira(p,al,fv,MODE==3?mx(0,.5f,s):MODE==12?.10f:0);CG.vinheta=.10f;break;}
 case 21:{FAM=SAT;float s=su(e);SOL=norm(v(-.70f,.45f,-.55f));pl_poe(&MA,v(0,0,0),1,mx(-88,-76,s),0);V p=mul(norm(v(0,-.42f,-.91f)),1.62f);mira(p,v(0,.52f,-.30f),50,-.12f);SO=v(mx(-.5f,.35f,s),mx(1.35f,1.0f,s),mx(8.6f,7.4f,s));GS_=mx(-.55f,-.20f,s);CG.vinheta=.12f;break;}
 case 14:case 15:{FAM=BLOCO;if(!RL_TOK)rl_prepara(0);SOL=v(0,1,0);if(MODE==14){INCHA=mx(.05f,1,ss(.05f,.95f,e));CONE=ss(.45f,1,e);RACHA=0;g=mx(-34,-8,su(e));}else{INCHA=1;CONE=1;RACHA=ss(-.05f,.92f,e);g=mx(-8,14,su(e));}
   float D=MODE==14?mx(7.4f,6.3f,su(e)):mx(6.0f,4.3f,su(e));V al=MODE==14?v(0,-.45f,0):mixv(v(.05f,-.35f,0),v(.42f,-.22f,-.2f),su(e));float h=MODE==14?2.6f:mx(2.7f,2.9f,e);mira(add(al,v(sinf(g*G2R)*D,h,-cosf(g*G2R)*D)),al,38,0);FOCO=D;ABERT=1.2f;CG=MT_COR_QUENTE;CG.expo=1.0f;break;}
 case 16:{FAM=PAO;ABRE=mx(.12f,1,ss(-.1f,.9f,e));float s=su(e);g=mx(-30,-14,s)*G2R;float D=mx(4.6f,3.5f,s);mira(add(v(0,.05f,0),v(sinf(g)*D,mx(3.1f,3.6f,s),-cosf(g)*D)),v(0,-.02f,0),42,0);FOCO=D+.3f;ABERT=3.5f;CG=MT_COR_QUENTE;SOL=v(0,1,0);break;}
 case 11:{FAM=RIO;float z=mx(-200,40,e),x=curso(z+40)*.8f;SOL=norm(v(-.62f,.62f,-.35f));x=curso(z+10);mira(v(x,mx(210,120,su(e)),z),v(curso(z+430)*.9f,40,z+470),62,mx(.05f,-.05f,e));CG=MT_COR_QUENTE;CG.expo=.92f;break;}
 case 24:{FAM=DUNA;RL_EX=1;if(!RL_TOK)rl_prepara(0);float a_=286*G2R,b_=19*G2R;SOL=v(sinf(a_)*cosf(b_),sinf(b_),cosf(a_)*cosf(b_));DIA=rl_dia(SOL,.25f,0);float x=mx(34,62,e),z=mx(0,46,e);V p=v(x,0,z);p.y=mx(25.5f,21.5f,su(e));p.y=fmaxf(p.y,duna_h(x,z)+2.2f);mira(p,v(x+mx(-40,-10,su(e)),p.y-mx(17,13,e),z+100),48,.02f*sinf(TS*.9f));CG.expo=1.1f;break;}
 case 22:{FAM=SOLO;if(!RL_TOK)rl_prepara(0);SOL=norm(v(-.55f,.62f,-.56f));DIA=rl_dia(SOL,.35f,0);float s=ss(-.1f,.85f,e);mira(v(mx(-.5f,.25f,e),mx(.75f,-.42f,s),mx(-2.3f,-2.0f,e)),v(mx(0,.15f,e),mx(.02f,-.62f,s),0),50,0);FOCO=2.2f;ABERT=2;REB=.5f;break;}}}
static V cena(V p,V d,float*t){switch(FAM){case REL:return cena_rel(p,d,t);case GLO:return cena_glo(p,d,t);case BLOCO:return cena_bloco(p,d,t);case PAO:return cena_pao(p,d,t);case RIO:return cena_rio(p,d,t);case SOLO:return cena_solo(p,d,t);case DUNA:return cena_duna(p,d,t);default:return cena_sat(p,d,t);}}
#define RAIO(X,Y) norm(add(F,add(mul(R,((X)-W*.5f)*px),mul(U,(H*.5f-(Y))*px))))
static void rot(int fr,int k,V q){V a=sub(q,P);float z=dot(a,F);if(z<=0)return;printf("%d %d %.1f %.1f\n",fr,k,W*.5f+dot(a,R)/(z*px),H*.5f-dot(a,U)/(z*px));}
static int tem(const int*m,int n,float S[][3],int ns,int f0,int f1){for(int i=0;i<ns;i++)if(S[i][1]*30>=f0-1&&S[i][0]*30<=f1+1)for(int k=0;k<n;k++)if((int)S[i][2]==m[k])return 1;return 0;}
#define TEM(...) tem((int[]){__VA_ARGS__},sizeof((int[]){__VA_ARGS__})/sizeof(int),S,ns,f0,f1)
int main(int ac,char**av){W=atoi(av[1]);H=atoi(av[2]);int f0=atoi(av[3]),f1=atoi(av[4]),stp=atoi(av[5]),rotulos=ac>7;K=W/1080.f;
 static float S[64][3];int ns=0;{FILE*g=fopen(av[6],"r");char ln[512];while(fgets(ln,512,g))if(ln[0]!='#'&&sscanf(ln,"%f %f %f",&S[ns][0],&S[ns][1],&S[ns][2])==3)ns++;fclose(g);}
 tx_prepara();if(TEM(2,3,12,21,28)){ce_abre();ce_vira(250,-35,v(.2f,.35f,1),40);MA=pl_abre(PL_MARTE);MA.forca=1.9f;}if(TEM(2))tx_img(&BR,"brasil.ppm");if(TEM(23))tx_img(&NL,"holanda.ppm");if(TEM(6,7,9,20,22,26,29))ROCHA_=tx_abre("marte_rocha",.95f,.040f);if(TEM(16))BAS=tx_abre("basalto",.95f,.045f);if(TEM(22))SOLO_=tx_abre("marte_solo",2.0f,.055f);if(TEM(24))AREIA_=tx_abre("areia",1.5f,.02f);if(TEM(11)){PEN=tx_abre("penhasco",1.83f,.15f);tx_img(&CEU_,TX_PASTA"ceu_nuvens_volta.ppm");}
 size_t N=(size_t)W*H;im=malloc(N*12);zb=malloc(N*4);float*im2=malloc(N*12),*z2=malloc(N*4);unsigned char*o=malloc(N*3);int w=W/2,h=H/2;float*vp=malloc((size_t)w*h*12),*vt=malloc((size_t)w*h*12),*tm=malloc((size_t)w*h*12);
 for(int fr=f0;fr<f1;fr+=stp){double t0_=omp_get_wtime();float s0=fr/30.f;int k=0;while(k<ns-1&&s0>=S[k+1][0]-1e-4f)k++;MODE=(int)S[k][2];DUR=S[k][1]-S[k][0];if(rotulos&&MODE!=12&&MODE!=13&&MODE!=28)continue;
  NtCam K3[3];for(int q=2;q>=0;q--){S_=s0+(q==1?-1:q==2?1:0)/60.f;TS=S_-S[k][0];PR=cl(TS/DUR,-.02f,1.02f);prepara(!q);K3[q]=nt_cam(P,F,R,U,px);}
  if(rotulos){if(FAM==GLO){rot(fr,0,de_ll(-113,1));rot(fr,1,de_ll(-68,-11));rot(fr,2,de_ll(-133.8f,18.6f));}else rot(fr,3,no_mapa(8,-10,8000));continue;}
  if(FAM==REL){float c=rl_alt(P.x,P.z,2)+.4f;if(P.y<c&&!getenv("VISTA"))fprintf(stderr,"camera dentro do chao no quadro %d modo %d: suba %.1f m\n",fr,MODE,c-P.y);}
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){float t;V d=RAIO(x+.5f,y+.5f);V c=cena(P,d,&t);size_t i=(size_t)y*W+x;im[i*3]=c.x;im[i*3+1]=c.y;im[i*3+2]=c.z;zb[i]=t*dot(d,F);}
  if(!getenv("RAPIDO")){memcpy(im2,im,N*12);memcpy(z2,zb,N*4);int mxq=FAM==GLO||FAM==SAT||FAM==PAO?7:3;
   #pragma omp parallel for schedule(dynamic,4)
   for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){size_t i=(size_t)y*W+x;int q=nt_borda(im2,z2,W,H,x,y);if(q>mxq)q=mxq;if(!q)continue;
    #define TT(c) mul(c,1/(1+fmaxf((c).x,fmaxf((c).y,(c).z))))
    V m=v(im2[i*3],im2[i*3+1],im2[i*3+2]);m=TT(m);for(int j=0;j<q;j++){float t;V c=cena(P,RAIO(x+nt_sx(j),y+nt_sy(j)),&t);m=add(m,TT(c));}m=mul(m,1.f/(q+1));m=mul(m,1/(1-fminf(fmaxf(m.x,fmaxf(m.y,m.z)),.98f)));im[i*3]=m.x;im[i*3+1]=m.y;im[i*3+2]=m.z;}}
  if(FAM==GLO||FAM==SAT)ce_estrelas(im,zb,W,H,F,R,U,px,1e5f,.11f,7,0);
  if(Q_&&Q_->vol){poeira_chao();
   #pragma omp parallel for schedule(dynamic,4)
   for(int y=0;y<h;y++)for(int x=0;x<w;x++){float T;V d=RAIO(x*2+1,y*2+1);size_t j=(size_t)(y*2+1)*W+x*2+1;V c=poeira(P,d,zb[j]/dot(d,F),h01(x,y,fr),&T);size_t i=((size_t)y*w+x)*3;vp[i]=c.x;vp[i+1]=c.y;vp[i+2]=c.z;vt[i]=vt[i+1]=vt[i+2]=T;}
   mt_borra(vp,tm,w,h,K*1.0f);mt_borra(vt,tm,w,h,K*1.0f);
   #define BLN(a) (((a)[((size_t)j*w+i)*3+c]*(1-gx_)+(a)[((size_t)j*w+i+1)*3+c]*gx_)*(1-gy_)+((a)[((size_t)(j+1)*w+i)*3+c]*(1-gx_)+(a)[((size_t)(j+1)*w+i+1)*3+c]*gx_)*gy_)
   #pragma omp parallel for
   for(int y=0;y<H;y++)for(int x=0;x<W;x++){float gx_=cl((x+.5f)*.5f-.5f,0,w-1.001f),gy_=cl((y+.5f)*.5f-.5f,0,h-1.001f);int i=gx_,j=gy_;gx_-=i;gy_-=j;for(int c=0;c<3;c++){float*u=&im[((size_t)y*W+x)*3+c];*u=*u*BLN(vt)+BLN(vp);}}}
  if(REB>0)nt_luz(im,zb,W,H,px,REB,45,1,.35f);
  if(ABERT>0)mt_foco(im,zb,W,H,FOCO,ABERT*K,14*K);
  if(MODE==7)for(size_t i=0;i<N;i++)if(zb[i]<20)zb[i]=1e7f;
  nt_movimento(im,zb,W,H,K3[0],K3[1],K3[2],.5f,0);mt_final(im,o,W,H,CG,fr);fwrite(o,1,N*3,stdout);fflush(stdout);fprintf(stderr,"%d modo %d %.1fs\n",fr,MODE,omp_get_wtime()-t0_);}
 return 0;}
