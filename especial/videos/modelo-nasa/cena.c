// Modelo NASA: sonda de verdade (acervo grátis da NASA, ferramentas/malha.h) no chão fotografado de Marte. É exemplo, não é vídeo publicado.
// uso: ./esp largura altura quadro0 quadro1 passo planos.txt -> rgb24 no stdout. Compilar e rodar de dentro desta pasta.
// planos.txt: t0 t1 modelo(0 curiosity, 1 perseverance, 2 ingenuity) giro poeira camx0 camx1 alt0 alt1 camz0 camz1 alvox alvoy foco0 foco1 fov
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
#include "../../ferramentas/natural.h"
typedef struct{float t0,t1,mode,giro,po,b0,b1,c0,c1,d0,d1,ax,ay,f0,f1,fov;}Shot;
static Malha SONDA[3];static const Malha*MO;static MlPos MP;static float POEIRA;
#define MZ 6.2f // a sonda fica aqui, na frente da câmera
static Tx SOLO,PEDRA,PARED,SOLO_L,PEDRA_L,BASALTO;static TxImg CEU;static V CAM,SOL,LUZ;static int LUA,NOVO;static float PIX;
#pragma omp threadprivate(NOVO)
enum{M_CHAO=1,M_PEDRA};
static inline float cratera(float x,float z,float cx,float cz,float r){float d=sqrtf((x-cx)*(x-cx)+(z-cz)*(z-cz))/r;if(d>2.2f)return 0;float f=d<1?-(1-d*d)*.24f*r:0;return f+.075f*r*expf(-(d-1)*(d-1)*(d<1?28:7));}
/** terreno liso; longe = com serras e paredões */
static float base0(float x,float z){float h;
 if(LUA){h=.55f*(noise(v(x*.11f,2,z*.11f))-.5f)+.16f*(noise(v(x*.45f,5,z*.45f))-.5f)+.045f*(noise(v(x*1.7f,8,z*1.7f))-.5f);h+=cratera(x,z,1.9f,8.2f,2.5f)+cratera(x,z,-5.2f,15.5f,3.6f)+cratera(x,z,-1.5f,4.0f,.55f)+cratera(x,z,-.35f,2.75f,.20f)+cratera(x,z,.95f,3.6f,.28f)+cratera(x,z,9,27,6);
  if(z>18){float i=floorf(x/3.1f),j=floorf(z/3.1f);for(int a=0;a<2;a++)for(int b=0;b<2;b++){int I=(int)floorf(x/3.1f-.5f)+a,J=(int)floorf(z/3.1f-.5f)+b;if(h01(I,J,5)<.6f)h+=cratera(x,z,(I+.5f)*3.1f,(J+.5f)*3.1f,.35f+.75f*h01(I,J,6)*h01(I,J,7));}(void)i;(void)j;}
  if(z>60){float m=ss(75,330,z),r=fbm(v(x*.0062f+1.9f,3,z*.0052f),5);h+=m*(ss(.36f,.74f,r)*64+r*12);}return h;}
 h=.42f*(noise(v(x*.16f,2,z*.16f))-.5f)+.13f*(noise(v(x*.6f,5,z*.6f))-.5f);
 float o=noise(v(x*.22f+4,1,z*.22f)),q=z*3.6f+x*1.1f+1.8f*noise(v(x*.7f,4,z*.7f)),w=.5f+.5f*sinf(q);h+=.045f*w*w*ss(.45f,.68f,o); // ondinhas de areia
 if(z>30){float m=ss(55,150,z),r=fbm(v(x*.0135f+7.3f,2,z*.010f+1),5);float e=ss(.44f,.52f,r)*16+ss(.53f,.60f,r)*20+r*6;h+=m*e+ss(30,120,z)*1.6f*(fbm(v(x*.05f,1,z*.05f),3)-.5f);}return h;}
// terreno calculado uma vez por mundo e lido de duas grades (perto e longe): é o que deixa o quadro leve
#define GN 1700
#define GM 2200
static float*GP[2],*GL[2];
static void grades(int l){LUA=l;GP[l]=malloc(GN*(size_t)GM*4);GL[l]=malloc(GN*(size_t)GM*4);
 #pragma omp parallel for schedule(dynamic,16)
 for(int j=0;j<GM;j++)for(int i=0;i<GN;i++){GP[l][j*(size_t)GN+i]=base0((i-GN/2)*.028f,j*.028f-3);GL[l][j*(size_t)GN+i]=base0((i-GN/2)*.45f,j*.45f-3);}}
static inline float grade(const float*g,float a,float b){a=cl(a,0,GN-1.01f);b=cl(b,0,GM-1.01f);int i=(int)a,j=(int)b;a-=i;b-=j;const float*q=g+j*(size_t)GN+i;return (q[0]*(1-a)+q[1]*a)*(1-b)+(q[GN]*(1-a)+q[GN+1]*a)*b;}
static inline float base(float x,float z){float a=x/.028f+GN/2,b=(z+3)/.028f;if(a>1&&b>1&&a<GN-2&&b<GM-2)return grade(GP[LUA],a,b);return grade(GL[LUA],x/.45f+GN/2,(z+3)/.45f);}
static inline V normal_base(float x,float z,float e){return norm(v(base(x-e,z)-base(x+e,z),2*e,base(x,z-e)-base(x,z+e)));}
static inline float lodp(float x,float z,const Tx*t){float a=x-CAM.x,b=z-CAM.z;return tx_lod(t,sqrtf(a*a+b*b+1)*PIX*1.6f);}
static int NAA;
static float ID,NIVEL;
#pragma omp threadprivate(ID,NIVEL)
typedef float(*Pf)(V,float,float,int,float*);
static inline float pedras(V q,float*id,float dist){float r=9,a,k=0;Pf f=NOVO?tx_pedras:mt_pedras;float g=LUA?.13f:.17f,md=LUA?.18f:.36f,pq=LUA?.24f:.40f;
 a=f(v(q.x+.9f,q.y,q.z+.5f),2.6f,g,LUA?11:26,&k);if(a<r){r=a;*id=k;NIVEL=1;}if(q.y<.5f){a=f(v(q.x+.3f,q.y,q.z+.2f),.58f,md,43,&k);if(a<r){r=a;*id=k+.37f;NIVEL=.35f;}}if(q.y<.12f&&dist<15){a=f(v(q.x+.1f,q.y,q.z),.15f,pq,73,&k)+.06f*ss(10,15,dist);if(a<r){r=a;*id=k+.61f;NIVEL=.10f;}}
 return r;}
static float mapa(V p,int*m){float h=p.y-base(p.x,p.z),hs_=h;*m=M_CHAO;float dx=p.x-CAM.x,dz=p.z-CAM.z,D2=dx*dx+dz*dz;
 if(NOVO&&D2<49){const Tx*t=LUA?&SOLO_L:&SOLO;float mxa=.5f*t->alto;h-=h<mxa*1.4f?tx_chao_alt(t,p.x,p.z,lodp(p.x,p.z,t)+.5f)*(1-ss(10,49,D2)):mxa;} // relevo da foto só perto da superfície: longe basta a folga
 float r=h*(p.z>40?.55f:.80f);
 if(hs_<1.3f&&D2<3600){float id=0,d=sqrtf(D2),a=pedras(v(p.x,hs_,p.z),&id,d);if(NOVO&&a<.035f*NIVEL+.004f&&d<12){const Tx*t=LUA?&PEDRA_L:&PEDRA;V w=v(.34f,.32f,.34f);a-=tx_pedra_alt(t,add(p,v(id*13,id*5,id*9)),w,tx_lod(t,d*PIX)+1)*.8f*NIVEL*(1-ss(8,12,d));}if(a*.78f<r){r=a*.78f;*m=M_PEDRA;ID=id;}}
 return r;}
static float marcha(V p,V d,float tm,int*m){float t=.05f;int i=0;for(;i<260&&t<tm;i++){V q=mad(p,d,t);if(d.y>0&&q.y>(LUA?125:48))return -1;float s=mapa(q,m);if(s<(t<20?.0006f:.0004f)*t+.0002f)return t;t+=s;}return t<tm&&(t<30||d.y<.012f)?t:-1;}
static V normal(V p,float e){int k;V a=v(1,-1,-1),b=v(-1,-1,1),c=v(-1,1,-1),f=v(1,1,1);return norm(add(add(mul(a,mapa(mad(p,a,e),&k)),mul(b,mapa(mad(p,b,e),&k))),add(mul(c,mapa(mad(p,c,e),&k)),mul(f,mapa(mad(p,f,e),&k)))));}
static float sombra(V p,V l,float t0,float larg){if(p.z>45){p.y=fmaxf(p.y,base(p.x,p.z));float r=1,t=4+1.5f*noise(mul(p,3));for(int i=0;i<44&&t<420;i++){V q=mad(p,l,t);r=fminf(r,(q.y-base(q.x,q.z)+1.6f)/(.17f*t)*.5f+.5f);if(r<.01f)return 0;t*=1.14f;}return ss(0,1,r);} // serra ao longe: anda pela grade, sem listras
 float r=1,t=t0;int k;for(int i=0;i<34&&t<60+t0*60;i++){float s=mapa(mad(p,l,t),&k);r=fminf(r,s/(larg*t)*.5f+.5f);if(r<.01f)return 0;t+=cl(s,.012f+.02f*t,.6f+.2f*t);}return ss(0,1,r);}
static float oclusao(V p,V n,float e){float o=0,w=1;int k;for(int i=1;i<=4;i++){float h=e*i*i;o+=(h-fminf(mapa(mad(p,n,h),&k)*1.25f,h))*w/h;w*=.6f;}return cl(1-.42f*o,0,1);}
static V ceu(V d){if(LUA)return v(0,0,0);V hz=v(.60f,.40f,.255f),zn=v(.27f,.165f,.105f);float s=cl(dot(d,SOL),0,1);
 V g=mixv(hz,zn,1-expf(-fmaxf(d.y,0)*3.4f));g=add(g,mul(v(.55f,.52f,.55f),.55f*powf(s,10)));if(!NOVO)return g;
 V c=tx_ceu(&CEU,d,.29f);float y=.30f*c.x+.59f*c.y+.11f*c.z;float n=cl((y-.72f)*.62f,-.35f,1.1f)*ss(.0f,.10f,d.y);return add(mul(g,1+.42f*fminf(n,0)),mul(v(.60f,.50f,.42f),.62f*fmaxf(n,0)));} // nuvens finas de gelo, na luz de Marte
static V sombreia(V p,V d,float t,int m){float e=fmaxf(.0012f,t*PIX*1.2f);V n=m==M_CHAO?normal_base(p.x,p.z,t<20?fmaxf(.03f,e*2):fmaxf(2.4f,e*2)):normal(p,e*1.5f);const Tx*T=0;Mat a;float ao=1,pix=t*PIX;float sub=t>14?ss(14,60,t):0;
 if(NOVO){V r;if(m==M_CHAO){T=LUA?&SOLO_L:&SOLO;float cs=fmaxf(-dot(n,d),.12f),lod=tx_lod(T,pix/sqrtf(cs));a.cor=tx_chao(T,p.x,p.z,lod,&r);V n0=n;n=tx_chao_normal(T,p.x,p.z,n,lod+.8f*ss(3,8,t),1-.45f*ss(5,14,t));
   if(sub>0){float zz=p.z+p.y*1.7f;V r2,c2=tx_chao(T,p.x*.11f+5,zz*.11f,lod-3.2f,&r2);a.cor=mixv(a.cor,c2,sub*.6f);n=tx_chao_normal(T,p.x*.11f+5,zz*.11f,n,lod-2.6f,sub*.7f);if(t>90)n=tx_chao_normal(T,p.x*.021f+3,zz*.021f,n,lod-5.0f,ss(90,170,t)*(LUA?1.1f:.6f));}
   float ing=ss(.86f,.66f,n0.y);if(!LUA&&ing>0){V rp,cp=tx_pedra(&PARED,mul(p,.085f),n0,tx_lod(&PARED,pix*.085f),&rp);a.cor=mixv(a.cor,mul(tx_tinge(cp,v(1.50f,.90f,.62f),.62f),1.5f),ing);n=norm(mixv(n,tx_pedra_normal(&PARED,mul(p,.085f),n0,tx_lod(&PARED,pix*.085f),1.5f),ing));r=mixv(r,rp,ing);}
   if(!LUA){float g=noise(v(p.x*.35f,3,p.z*.35f)),g2=fbm(v(p.x*.05f,6,p.z*.05f),3);a.cor=had(a.cor,mixv(v(.92f,.66f,.52f),v(1.22f,.90f,.70f),ss(.3f,.7f,g*.5f+g2*.5f)));a.cor=mul(tx_tinge(a.cor,v(1.50f,.90f,.64f),.75f),1.12f);}else a.cor=mul(tx_tinge(a.cor,v(1,.97f,.92f),.8f),.50f+.16f*fbm(v(p.x*.09f,6,p.z*.09f),3));}
  else{T=LUA?(ID>.72f?&BASALTO:&PEDRA_L):(ID>1.05f?&BASALTO:&PEDRA);V q=add(p,v(ID*13,ID*5,ID*9));V n0=n;float lod=tx_lod(T,pix);a.cor=tx_pedra(T,q,n,lod,&r);n=tx_pedra_normal(T,q,n,lod,.8f);
   if(LUA)a.cor=T==&BASALTO?mul(tx_tinge(a.cor,v(1,.97f,.93f),.8f),7.f):mul(tx_tinge(a.cor,v(1,.97f,.92f),.85f),.52f);else a.cor=T==&BASALTO?mul(tx_tinge(a.cor,v(1.18f,.97f,.84f),.8f),7.5f):mul(tx_tinge(a.cor,v(1.42f,.92f,.66f),.70f),2.0f);
   float po=ss(.62f,.95f,n0.y)*(LUA?.55f:.50f);V rr,cc=tx_chao(LUA?&SOLO_L:&SOLO,p.x,p.z,lod,&rr);cc=LUA?mul(tx_tinge(cc,v(1,.97f,.92f),.8f),.56f):tx_tinge(cc,v(1.50f,.90f,.64f),.75f);a.cor=mixv(a.cor,cc,po);} // poeira pousada em cima
  a.rug=cl(.45f+.55f*r.y,.4f,1);a.metal=0;a.emis=v(0,0,0);ao=.35f+.65f*r.z;ao*=.62f+.38f*ss(.10f,.55f,r.x);}
 else{int k=m==M_CHAO?MT_AREIA:MT_ROCHA;V q=p;if(m==M_PEDRA)q=add(p,v(ID*13,ID*5,ID*9));a=mt_material(k,q);if(LUA)a.cor=mul(tx_tinge(a.cor,v(1,.97f,.92f),1),m==M_PEDRA?.85f:.42f);else a.cor=had(a.cor,m==M_PEDRA?v(1.05f,.72f,.55f):v(.78f,.62f,.50f));
  if(t<14)n=mt_relevo(k,q,n,a.forca*(1-.75f*ss(3,14,t)),fmaxf(.0010f,t*.0007f));}
 if(dot(n,d)>0)n=norm(mad(n,d,-1.05f*dot(n,d)));
 float s=sombra(mad(p,n,.002f+(t<20?.0012f:.006f)*t),SOL,.006f+(t<20?.0015f:.012f)*t,(LUA?.012f:.035f)+ss(20,120,t)*.10f),oc=oclusao(p,n,fmaxf(.012f,t*.0016f))*ao,nl=cl(dot(n,SOL),0,1),nv=cl(-dot(n,d),.03f,1);
 {V q=mad(p,n,.004f);float dx=p.x-MP.o.x,dz=p.z-MP.o.z;if(dx*dx+dz*dz<400){float g=h01((int)(p.x*7919),(int)(p.z*7919),3);if(s>0&&nl>0)s*=ml_sombra(MO,&MP,q,SOL,.022f,6,g);if(dx*dx+dz*dz<16)oc*=ml_oclusao(MO,&MP,q,n,1.6f,12,g);}}
 V vv=mul(d,-1);float dif=LUA?nl/(nl+nv+.05f)*1.55f*(1+.5f*powf(cl(dot(vv,SOL),0,1),8)):nl*(1+.35f*powf(1-nv,2)*(1-nl)); // a poeira da Lua devolve a luz quase por igual
 V c=mul(had(a.cor,LUZ),dif*s);c=add(c,mul(LUZ,s*nl*.05f*mt_ggx(n,SOL,vv,fmaxf(a.rug,.35f))));
 V cima=LUA?v(.012f,.0125f,.014f):v(.50f,.335f,.225f),baixo=LUA?v(.075f,.072f,.066f):v(.20f,.115f,.072f);c=add(c,mul(had(a.cor,mixv(baixo,cima,.5f+.5f*n.y)),oc*(LUA?1:1.05f)));return c;}
static V chao_cor(V d){return d.y>0?ceu(d):mixv(v(.34f,.19f,.115f),ceu(v(d.x,0,d.z)),ss(-.25f,0,d.y));}
static V sonda(V p,V d,float t,const MlToque*h){V n;V po=v(.52f,.30f,.185f);Mat a=ml_material(MO,&MP,h,p,d,t*PIX,POEIRA,po,&n);float g=h01((int)(p.x*9973),(int)(p.y*9973),(int)(p.z*9973));V q=mad(p,n,.003f+t*.0004f);
 float s=dot(n,SOL)>0?ml_sombra(MO,&MP,q,SOL,.022f,6,g):0,oc=ml_oclusao(MO,&MP,q,n,.9f,14,g);if(q.y<base(q.x,q.z)+.5f)oc*=.55f+.45f*cl((q.y-base(q.x,q.z))/.5f,0,1);V r=mad(d,n,-2*dot(d,n));
 V refl=chao_cor(r);MlToque k;if(ml_raio(MO,&MP,q,r,8,&k)>0)refl=mul(refl,.35f);return ml_ilumina(a,n,d,SOL,LUZ,s,v(.50f,.335f,.225f),v(.30f,.17f,.105f),refl,oc);}
static V cena(V p,V d,float*zz){int m;MlToque h;float t=marcha(p,d,520,&m),b=ml_raio(MO,&MP,p,d,t<0?1e4f:t,&h);V c;if(b>0){t=b;c=sonda(mad(p,d,t),d,t,&h);}else if(t<0){*zz=400;return ceu(d);}else c=sombreia(mad(p,d,t),d,t,m);
 float g=1-expf(-powf(t/235,1.15f));*zz=t;return mixv(c,v(.555f,.372f,.240f),g);}
int main(int ac,char**av){int W=atoi(av[1]),H=atoi(av[2]),f0=atoi(av[3]),f1=atoi(av[4]),stp=atoi(av[5]);(void)ac;
 static Shot S[64];int ns=0;{FILE*g=fopen(av[6],"r");char ln[512];while(fgets(ln,512,g)){if(ln[0]=='#')continue;float*z=(float*)&S[ns];int k=0;char*tk=strtok(ln," \t\n");while(tk&&k<16){z[k++]=atof(tk);tk=strtok(0," \t\n");}if(k==16)ns++;}fclose(g);}
 SOLO=tx_abre("marte_solo",2.0f,.055f);PEDRA=tx_abre("marte_rocha",.95f,.040f);PARED=tx_abre("paredao",1.83f,.16f);SOLO_L=tx_abre("lua_solo",3.1f,.105f);PEDRA_L=tx_abre("lua_rocha",.95f,.040f);BASALTO=tx_abre("basalto",.95f,.045f);tx_img(&CEU,TX_PASTA"ceu_fino.ppm");
 tx_prepara();grades(0);NOVO=1;ml_abre(&SONDA[0],"curiosity");ml_abre(&SONDA[1],"perseverance");ml_abre(&SONDA[2],"ingenuity");
 size_t N=(size_t)W*H;float*im=malloc(N*12),*z=malloc(N*4),*z2=malloc(N*4),*im2=malloc(N*12);unsigned char*o=malloc(N*3);
 for(int fr=f0;fr<f1;fr+=stp){float s=fr/30.f;int k=0;while(k<ns-1&&s>=S[k+1].t0-1e-4f)k++;Shot*Q=&S[k];float e0=cl((s-Q->t0)/(Q->t1-Q->t0),0,1);LUA=0;MO=&SONDA[(int)Q->mode];POEIRA=Q->po;
  SOL=LUA?norm(v(-.86f,.27f,.16f)):norm(v(.74f,.50f,-.42f));LUZ=LUA?v(3.1f,3.05f,2.95f):v(2.45f,2.08f,1.74f);
  #define I_(a) mx(Q->a##0,Q->a##1,e0)
  {V n=normal_base(0,MZ,.8f);MP=ml_pos(v(0,base(0,MZ)-.045f,MZ),Q->giro,n,1);}
  // a câmera do quadro e a de 1/60 s antes e depois, sempre dentro deste plano: o borrão de movimento sai da diferença
  NtCam K3[3];for(int q=0;q<3;q++){float e=(s+(q==1?-1:q==2?1:0)/60.f-Q->t0)/(Q->t1-Q->t0);V P=v(mx(Q->b0,Q->b1,e),0,mx(Q->d0,Q->d1,e));P.y=base(P.x,P.z)+mx(Q->c0,Q->c1,e);V al=v(Q->ax,base(0,MZ)+Q->ay,MZ),F=norm(sub(al,P)),R=norm(cross(v(0,1,0),F));K3[q]=nt_cam(P,F,R,cross(F,R),2*tanf(Q->fov*.5f*M_PI/180)/H);}
  V P=K3[0].P,F=K3[0].F,R=K3[0].R,U=K3[0].U;float px=K3[0].px;CAM=P;PIX=px;
  #define RAIO(X,Y) norm(add(F,add(mul(R,((X)-W*.5f)*px),mul(U,(H*.5f-(Y))*px))))
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){NOVO=1;V d=RAIO(x+.5f,y+.5f);float t;V c=cena(P,d,&t);int i=y*W+x;im[i*3]=c.x;im[i*3+1]=c.y;im[i*3+2]=c.z;z[i]=t*dot(d,F);}
  memcpy(im2,im,N*12);memcpy(z2,z,N*4);
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){NOVO=1;int i=y*W+x,q=nt_borda(im2,z2,W,H,x,y);if(!q)continue;
   if(getenv("CONTA")){
    #pragma omp atomic
    NAA+=q;}
   #define TT(c) mul(c,1/(1+fmaxf((c).x,fmaxf((c).y,(c).z)))) // média comprimida: um ponto muito claro não serrilha a borda
   V m=v(im2[i*3],im2[i*3+1],im2[i*3+2]);m=TT(m);for(int k=0;k<q;k++){float t;V c=cena(P,RAIO(x+nt_sx(k),y+nt_sy(k)),&t);m=add(m,TT(c));}m=mul(m,1.f/(q+1));m=mul(m,1/(1-fminf(fmaxf(m.x,fmaxf(m.y,m.z)),.98f)));im[i*3]=m.x;im[i*3+1]=m.y;im[i*3+2]=m.z;}
  if(!getenv("SEMLUZ"))nt_luz(im,z,W,H,px,1.1f,45,1,.35f);
  mt_foco(im,z,W,H,I_(f),2.0f*W/1080.f,12*W/1080.f);if(!getenv("SEMMOV"))nt_movimento(im,z,W,H,K3[0],K3[1],K3[2],.5f,0);
  Cor cg=LUA?MT_COR_NEUTRA:MT_COR_NEUTRA;cg.expo=LUA?.92f:.98f;cg.brilho*=.5f;mt_final(im,o,W,H,cg,fr);
  if(getenv("CONTA")){fprintf(stderr,"raios extras %.0f%%\n",100.f*NAA/N);NAA=0;}fwrite(o,1,N*3,stdout);fflush(stdout);}
 return 0;}
