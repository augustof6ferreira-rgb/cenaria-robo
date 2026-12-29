// Modelo de cinema completo: gota na folha -> Terra -> astronauta na Lua -> impacto em câmera lenta -> tecido do traje -> visor -> gota (o fim emenda no começo).
// Usa todas as bibliotecas de ferramentas/. Só exemplo, não é vídeo publicado. Mapa da Terra: NASA. Som: som.json + ferramentas/som_cena.py
// uso: ./esp largura altura quadro0 quadro1 passo planos.txt -> rgb24 no stdout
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
#include "../../ferramentas/formas.h"
#include "../../ferramentas/luz.h"
#include "../../ferramentas/camera.h"
#include "../../ferramentas/fogo.h"
#include "../../ferramentas/tecido.h"
#include "../../ferramentas/astronauta.h"
#include "../../ferramentas/ritmo.h"
// ---------- roteiro de tempo (segundos do vídeo)
#define T_TERRA 4.0f
#define T_IMP 8.2f
#define T_PANO 14.8f
#define T_FIM 19.6f
#define PASSA .34f        // duração das passagens
#define BX .5f            // a bola do corte: gota, Terra e visor ficam aqui
#define BY .42f
#define BR .29f
static float TS,ASP=.5625f,CAMPX_;static V CAM;
#define TERLON (-.85f)   // longitude no centro do disco (radianos): Brasil e Atlântico
#define TERSINAL (1)
static Folha FO[96];static int NF;
static V SOLV; // sol da cena verde (atrás das folhas)
// ====================================================================== 1. GOTA NA FOLHA (unidade = raio da gota)
static V GOTA;static float GALTO,PRESA; // centro, achatamento e quanto ainda está presa na ponta
static const V PONTA={0,1.42f,0};static V FA,FB,FN; // folha grande: para trás ao longo dela, de lado, normal
static inline V folha_uv(V p){V q=sub(p,PONTA);float s=dot(q,FA),w=dot(q,FB);float n=dot(q,FN)+.034f*s*s-.085f*w*w;return v(s,w,n);}
static inline float veia(float s,float w){float a=fabsf(w),k=(s-a*.62f)*1.55f,f=k-floorf(k)-.5f;return fmaxf(ss(.055f,.0f,a),.75f*ss(.075f,.0f,fabsf(f)*.65f)*ss(0,.3f,s));}
static inline float larg_folha(float s){return s<=0?0:2.75f*powf(sinf(3.14159f*cl(powf(s/12.5f,.62f),0,1)),.85f);}
static float d_folha(V p){V u=folha_uv(p);float b=larg_folha(u.x)-fabsf(u.y);float vv=fabsf(u.z)<.4f?veia(u.x,u.y):0;float d=fmaxf(fabsf(u.z+.035f*vv)-.030f-.045f*ss(.25f,0,fabsf(u.y)),-b*.55f);return fmaxf(d,-u.x*.8f)*.72f;}
static float d_contas(V p){V u=folha_uv(p);if(u.x<-.5f||fabsf(u.z)>.5f)return fmaxf(fabsf(u.z)-.3f,.12f);float m=9;for(int i=0;i<15;i++){float s=.9f+7.5f*h01(i,1,5),w=(h01(i,2,5)-.5f)*1.5f*larg_folha(s),r=.07f+.20f*h01(i,3,5)*h01(i,4,5);V q=v(u.x-s,u.y-w,(u.z-.02f)*1.35f);m=fminf(m,(len(q)-r));}return m*.70f;}
static float d_gota(V p){V q=sub(p,GOTA);q.y/=GALTO;q.x*=sqrtf(GALTO);q.z*=sqrtf(GALTO);float d=len(q)-1;if(PRESA>.01f){float n=fm_barra(p,v(0,GOTA.y+.55f,0),v(PONTA.x,PONTA.y+.02f,PONTA.z),.40f*PRESA,.05f);d=fm_une(d,n,.52f*PRESA);}return d*.86f;}
static float d_agua(V p){return fminf(d_gota(p),d_contas(p));}
static V verde(V d){float n=fbm(v(d.x*3.1f+2,d.y*3.4f+GOTA.y*.0f,d.z*3),4),y=d.y+.30f*(n-.5f);V c=mixv(v(.006f,.020f,.008f),v(.040f,.115f,.030f),ss(-.75f,.15f,y));c=mixv(c,v(.62f,.88f,.42f),ss(.05f,.62f,y)*(.35f+.65f*ss(.35f,.62f,n)));c=mixv(c,v(.95f,1.02f,.92f),ss(.50f,.95f,y)*.8f);
 float g=cl(dot(d,SOLV),0,1);c=add(c,mul(v(1.0f,.82f,.48f),.55f*powf(g,7)+2.2f*powf(g,90)+26*ss(.9972f,.9990f,g)));
 float a=atan2f(d.x,d.z)*13,b=d.y*13+GOTA.y*.0f;int i=(int)floorf(a),j=(int)floorf(b);float h=h01(i,j,8);if(h>.70f){float dx=a-i-.3f-.4f*h01(i,j,9),dy=b-j-.3f-.4f*h01(i,j,10);c=add(c,mul(mixv(v(.8f,1.1f,.35f),v(1.3f,1.0f,.55f),h01(i,j,11)),6.5f*(h-.70f)/.30f*ss(.11f,.05f,sqrtf(dx*dx+dy*dy))*ss(-.6f,.2f,d.y)));}return c;}
static V cor_folha(V p,V n,V d,int det){V u=folha_uv(p);float vv=veia(u.x,u.y),m=fbm(v(u.x*2.3f,u.y*2.3f,3),4),cel=noise(v(u.x*34,u.y*34,1));V alb=mixv(v(.050f,.185f,.022f),v(.115f,.300f,.040f),m);alb=mixv(alb,v(.30f,.42f,.12f),vv*.55f);alb=mul(alb,.82f+.30f*cel);
 if(det){float e=.03f;float g1=veia(u.x+e,u.y)-vv,g2=veia(u.x,u.y+e)-vv,c1=noise(v((u.x+.012f)*34,u.y*34,1))-cel,c2=noise(v(u.x*34,(u.y+.012f)*34,1))-cel;float s=dot(n,FN)>0?1:-1;n=norm(add(n,add(mul(FA,s*(g1*1.1f+c1*.34f)),mul(FB,s*(g2*1.1f+c2*.34f)))));}
 V L=SOLV;V c=had(alb,mixv(v(.10f,.16f,.06f),v(.62f,.80f,.55f),.5f+.5f*n.y));c=add(c,mul(had(alb,v(1.0f,.90f,.70f)),2.6f*cl(dot(n,L),0,1)));c=add(c,lz_translucida(alb,n,d,L,mul(v(1.0f,.88f,.55f),3.9f*(1-.45f*vv)),.72f));
 V r=lz_espelho(d,n);c=add(c,mul(verde(v(r.x,r.y*.6f+.2f,r.z)),mt_fresnel_agua(-dot(d,n),1.42f)*.55f));c=add(c,mul(v(1,.92f,.75f),.35f*mt_ggx(n,L,mul(d,-1),.34f)*cl(dot(n,L),0,1)));return c;}
static V n_de(float(*f)(V),V p,float e){V a=v(1,-1,-1),b=v(-1,-1,1),c=v(-1,1,-1),g=v(1,1,1);return norm(add(add(mul(a,f(mad(p,a,e))),mul(b,f(mad(p,b,e)))),add(mul(c,f(mad(p,c,e))),mul(g,f(mad(p,g,e))))));}
static float anda(float(*f)(V),V p,V d,float t,float tm,int n){for(int i=0;i<n&&t<tm;i++){float s=f(mad(p,d,t));if(s<.0009f)return t;t+=s;}return -1;}
/** tudo que não é água: folha grande, folhagem ao fundo e a mata */
static V seco(V p,V d,float tm,int det,float*zz){float t=anda(d_folha,p,d,.01f,fminf(tm,16),det?90:46);V n;float nv;int k;float tf=fm_folhas(p,d,FO,NF,t>0?t:tm,&n,&nv,&k);
 if(tf>0){V alb=mixv(mixv(v(.030f,.130f,.020f),v(.080f,.230f,.030f),FO[k].tom),v(.18f,.30f,.09f),nv*.5f);if(zz)*zz=tf;V c=had(alb,mixv(v(.06f,.10f,.04f),v(.55f,.70f,.45f),.5f+.5f*n.y));c=add(c,mul(alb,1.5f*cl(dot(n,SOLV),0,1)));c=add(c,lz_translucida(alb,n,d,SOLV,v(2.5f,2.2f,1.3f),.7f));return mixv(c,v(.20f,.30f,.13f),ss(8,46,tf)*.65f);}
 if(t>0){V q=mad(p,d,t);if(zz)*zz=t;return cor_folha(q,n_de(d_folha,q,.004f),d,det);}
 if(zz)*zz=60;return verde(d);}
static V cena_gota(V p,V d,float*zz){float ta=anda(d_agua,p,d,.05f,16,110),ts;V fundo=seco(p,d,ta>0?ta:60,1,&ts);*zz=ts;if(ta<0||ts<ta)return fundo;
 V q=mad(p,d,ta),n=n_de(d_agua,q,.0025f);*zz=ta;V r=lz_espelho(d,n),u,c=v(0,0,0);float f=mt_fresnel_agua(-dot(d,n),1.33f);V re=seco(mad(q,n,.01f),r,60,0,0);
 if(mt_refrata(d,n,1/1.33f,&u)){V o=mad(q,n,-.012f);V luz=v(1,1,1);for(int b=0;b<2;b++){float t=.01f;int bate=0;for(int i=0;i<44&&t<3.2f;i++){V x=mad(o,u,t);float s=-d_agua(x),l=d_folha(x);if(l<.002f){bate=1;break;}if(s<.0009f)break;t+=fminf(s,l+.004f);}V x=mad(o,u,t);luz=had(luz,mt_absorve(v(.055f,.020f,.030f),t));if(bate){c=had(cor_folha(x,n_de(d_folha,x,.004f),u,1),luz);break;}
   V m=mul(n_de(d_agua,x,.0025f),-1),w;if(mt_refrata(u,m,1.33f,&w)){float fi=mt_fresnel_agua(-dot(u,m),1.33f);c=had(seco(mad(x,m,-.012f),w,60,0,0),mul(luz,1-fi*.6f));break;}u=lz_espelho(u,m);o=mad(x,m,.012f);if(b==1)c=mul(had(verde(u),luz),.6f);}}
 return add(mul(c,1-f),mul(re,f));}
/** a gota cresce, treme, solta e cai; s = tempo da cena da gota (negativo = fim do vídeo emendando) */
static void monta_gota(float s){float solta=1.55f,c=s-solta;GOTA=v(0,0,0);GALTO=1.05f+.012f*sinf(s*3.1f);PRESA=.86f-.10f*ss(-.4f,solta,s);if(c>0){PRESA*=ss(.16f,0,c);GOTA.y=-(3.4f*c*c)/(1+.10f*c);GALTO=1+.075f*expf(-c*1.3f)*cosf(c*11);}
 SOLV=norm(v(.42f,.62f,.70f));FA=norm(v(-.80f,.50f,.33f));FB=norm(cross(FA,norm(v(.25f,.75f,-.62f))));FN=cross(FA,FB);if(FN.y<0)FN=mul(FN,-1);
 NF=0;for(int i=0;i<84;i++){float y=6-34*h01(i,1,77),lado=h01(i,2,77)<.5f?-1:1,z=7+15*h01(i,4,77),x=lado*(1.2f+(.36f*z)*h01(i,3,77));float a=6.283f*h01(i,5,77),ve=.06f*sinf(s*1.6f+i);V d=norm(v(cosf(a)*.7f-lado*.5f+ve,.45f+.6f*h01(i,6,77),sinf(a)*.6f)),l=norm(cross(d,norm(v(.3f*sinf(a),.25f,-1))));Folha f={v(x,y,z),d,l,3.2f+3.6f*h01(i,7,77),.75f+.65f*h01(i,8,77),.25f*(h01(i,9,77)-.5f),h01(i,10,77)<.72f?0:1,h01(i,11,77)};if(f.tipo)f.larg*=.35f;FO[NF++]=f;}}
static Cam cam_gota(float s){V g=GOTA;float c=s-1.55f;V olho=g;if(c>0)olho.y+=.95f*ss(0,.35f,c)*ss(1.9f,.75f,c);Cam k=rt_encaixa(olho,1,norm(v(.05f+.02f*sinf(s*.7f)*ss(0,.8f,s)*ss(T_TERRA,T_TERRA-1,s),.02f,1)),30,BX,BY,BR,ASP);k.foco=len(sub(olho,k.P));return k;}
// ====================================================================== 2. A LUA (metros). Sol baixo, sem ar: sombra dura, céu preto, nada de fumaça
static V SOL,ETER;static const V IMP={-6,0,320};static float TAU,FL;static Astro AS;static unsigned char*TER;static int TW,TH;static float H0;
static unsigned char*carrega(const char*n){FILE*f=fopen(n,"rb");if(!f){fprintf(stderr,"falta %s\n",n);exit(1);}int m;if(fscanf(f,"P6 %d %d %d",&TW,&TH,&m)!=3)exit(1);fgetc(f);unsigned char*b=malloc((size_t)TW*TH*3);if(fread(b,1,(size_t)TW*TH*3,f)!=(size_t)TW*TH*3)exit(1);fclose(f);return b;}
static inline float crateras(float x,float z,float esc,int sd,float fundo){float X=x/esc,Z=z/esc;int i=(int)floorf(X),j=(int)floorf(Z);float dx=(X-i-.5f-.2f*(h01(i,j,sd)-.5f))*esc,dz=(Z-j-.5f-.2f*(h01(i,j,sd+1)-.5f))*esc,k=h01(i,j,sd+2),r=esc*(.05f+.15f*k*k),q=sqrtf(dx*dx+dz*dz)/r;if(q>2||h01(i,j,sd+3)<.25f)return 0;float ve=.35f+.65f*h01(i,j,sd+4);return r*fundo*ve*((q<1?-(1-q*q):0)+.30f*expf(-(q-1)*(q-1)*(q<1?30:9))*ss(2,1.5f,q));}
static float relevo(float x,float z,float t){float r=sqrtf(x*x+z*z),h=16*(fbm(v(x*.0042f+3,1,z*.0042f+8),4)-.5f)+2.4f*(noise(v(x*.045f,2,z*.045f))-.5f);
 h+=ss(700,2600,r)*(520*powf(fbm(v(x*.00075f+7.3f,5,z*.00075f+2.2f),5),2.1f))-ss(900,5200,r)*70;
 h+=crateras(x,z,380,11,.32f)+crateras(x+70,z+31,150,21,.36f)+crateras(x+11,z+40,64,31,.40f);if(t<700)h+=crateras(x+5,z,27,41,.42f);if(t<260)h+=crateras(x,z+3,10.5f,51,.42f)+crateras(x+4,z+1,4.3f,61,.40f);
 if(t<90)h+=crateras(x+.7f,z,1.7f,71,.38f)+.085f*(noise(v(x*1.3f,4,z*1.3f))-.5f);if(t<30)h+=crateras(x,z+.2f,.62f,81,.36f)+.022f*(noise(v(x*5.3f,4,z*5.3f))-.5f);if(t<9)h+=.010f*(noise(v(x*17,4,z*17))-.5f)+.0035f*(noise(v(x*61,4,z*61))-.5f);return h;}
static inline float trilha(float z){return .16f*sinf(z*.21f)-.055f*z*0-.02f*z;}
static float pegada(float x,float z){if(z>.4f||z<-26)return 0;float cx=trilha(z);if(fabsf(x-cx)>.45f)return 0;float h=0;int i=(int)floorf(-z/.60f+.5f);for(int k=i-1;k<=i+1;k++){float zc=-k*.60f,xc=trilha(zc)+(k&1?.135f:-.135f),a=(x-xc)/.070f,b=(z-zc)/.155f,q=sqrtf(a*a*a*a+b*b*b*b);if(q<2.4f)h+=-.030f*ss(1.12f,.86f,q)+.011f*expf(-(q-1.25f)*(q-1.25f)*16)-(q<.95f?.0055f*ss(-.2f,.5f,sinf((z-zc)*190)):0);}return h;}
static float chao(float x,float z,float t){float r=sqrtf(x*x+z*z),h=relevo(x,z,t)-H0;if(r<7){float w=ss(7,.9f,r);h=mx(h,.30f*(h),w);h-=w*0;}if(t<60)h+=pegada(x,z);return h;}
static float LOD_;
#pragma omp threadprivate(LOD_)
static float d_chao(V p){if(p.y>1.5f&&p.y<40&&fabsf(p.x)<18&&fabsf(p.z)<18)return p.y-1.2f;return p.y-chao(p.x,p.z,LOD_);}
static float d_pedra(V p){float r=sqrtf(p.x*p.x+p.z*p.z);if(r>46||LOD_>50)return 9;if(p.y>3)return p.y-2;if(p.y>1.7f&&r<16)return p.y-1.45f;if(p.z<.6f&&p.z>-27&&fabsf(p.x-trilha(p.z))<.42f)return .10f;float id,c=chao(p.x,p.z,60),h=p.y-c;if(h>1.2f)return h-.8f;float a=9;if(r>1.1f)a=mt_pedras(v(p.x,h+.02f,p.z),3.3f,.085f,517,&id);if(LOD_<22&&r>.7f)a=fminf(a,mt_pedras(v(p.x+.3f,h+.008f,p.z),.60f,.12f,171,&id));if(a<.35f)a-=.085f*(mt_crista(mul(p,1.55f),3)-.45f)+.020f*(noise(mul(p,9))-.5f);return a*.62f;}
static V n_chao(V p,float e){float a=chao(p.x+e,p.z,LOD_)-chao(p.x-e,p.z,LOD_),b=chao(p.x,p.z+e,LOD_)-chao(p.x,p.z-e,LOD_);return norm(v(-a,2*e,-b));}
/** 1 = chão, 2 = pedra, 3 = astronauta */
static int marcha(V p,V d,float t,float tm,int n,int com,float*tt){float ant=t;for(int i=0;i<n&&t<tm;i++){V q=mad(p,d,t);LOD_=t;if(d.y>0&&q.y>560)break;float a=d_chao(q)*.62f,m=a;int k=1;if(t<60&&q.y<4){float b=d_pedra(q);if(b<m){m=b;k=2;}}if(com){float c=as_mapa(&AS,as_traz(&AS,q),0,0)*.80f;if(c<m){m=c;k=3;}}
 if(m<.00045f*t+.0002f){if(k==1&&t>40){float x=ant,y=t;for(int j=0;j<7;j++){float w=(x+y)*.5f;if(d_chao(mad(p,d,w))<.0004f*w)y=w;else x=w;}t=y;}*tt=t;return k;}ant=t;t+=fmaxf(m,t>120?.011f*t:t>26?.0045f*t:.0006f*t);}*tt=tm;return 0;}
static float so_astro(V p){return as_mapa(&AS,as_traz(&AS,p),0,0);}
static float sombra_sol(V p,V n,float t,int com){V o=mad(p,n,.004f+.0012f*t);float r=1,s=.02f+.002f*t;float l0=LOD_;for(int i=0;i<46&&s<900;i++){V q=mad(o,SOL,s);if(q.y>60&&s>120)break;LOD_=t+s*.6f;float h=d_chao(q);if(t<60&&s<8)h=fminf(h,d_pedra(q));if(com&&s<9)h=fminf(h,so_astro(q));r=fminf(r,h/(.011f*s+.0004f*t)*.5f+.5f);if(r<.01f){r=0;break;}s+=cl(h*.75f,.012f+s*.02f,60);}LOD_=l0;return ss(0,1,r);}
static V terra(V d,int*cobre){float cc=dot(d,ETER);*cobre=0;if(cc<.99f)return v(0,0,0);float R_=sinf(.0166f);V q=mul(mad(d,ETER,-cc),1/R_);float r2=dot(q,q);V n0=norm(q);if(r2>=1){float r=sqrtf(r2),g=expf(-(r-1)*42)*ss(-.35f,.5f,dot(n0,SOL));return mul(v(.20f,.45f,1.0f),1.5f*g);}
 *cobre=1;V n=add(q,mul(ETER,-sqrtf(1-r2)));float mu=dot(n,SOL),nv=-dot(n,ETER);V eixo=norm(v(.22f,.95f,.20f)),e1=norm(cross(eixo,ETER)),e2=cross(eixo,e1);float lat=asinf(cl(dot(n,eixo),-1,1)),lon=atan2f(dot(n,e1),dot(n,e2)); // o lado virado para nós fica no centro do mapa pedido
 float u=(lon*(TERSINAL)+TERLON)/6.2831853f+.5f;u-=floorf(u);float X=u*TW-.5f,Y=(.5f-lat/3.14159265f)*TH-.5f;int i=(int)floorf(X),j=(int)floorf(Y);X-=i;Y-=j;V s=v(0,0,0);for(int b=0;b<2;b++)for(int a=0;a<2;a++){int I=((i+a)%TW+TW)%TW,J=j+b<0?0:j+b>=TH?TH-1:j+b;const unsigned char*z=TER+((size_t)J*TW+I)*3;float w=(a?X:1-X)*(b?Y:1-Y);s=add(s,mul(v(powf(z[0]/255.f,2.2f),powf(z[1]/255.f,2.2f),powf(z[2]/255.f,2.2f)),w));}
 V m=v(n.x*2.1f,n.y*2.1f,n.z*2.1f);V g=v(noise(mul(m,1.3f)),noise(add(mul(m,1.3f),v(5,2,8))),noise(add(mul(m,1.3f),v(1,9,4))));float nu=fbm(add(mul(m,1.7f),mul(g,2.3f)),6);nu=ss(.50f,.72f,nu)*(.55f+.45f*fbm(mul(m,9),4));float agua=ss(.02f,.10f,s.z-s.x);
 float lz=ss(-.09f,.30f,mu)*fmaxf(mu*.92f+.08f,0);V c=mul(mul(s,1.35f),lz);{V h=norm(sub(SOL,ETER));c=add(c,mul(v(1,.93f,.8f),agua*(1-nu)*.55f*powf(cl(dot(n,h),0,1),70)*(mu>0)));}c=mixv(c,mul(v(.92f,.95f,1),lz*.95f),nu);
 c=add(c,mul(v(.16f,.36f,.85f),(.06f+.85f*powf(1-nv,2.6f))*ss(-.12f,.35f,mu)));c=add(c,mul(v(.9f,.35f,.12f),.045f*expf(-powf((mu-.02f)/.05f,2))));return mul(c,2.3f);}
static V ceu(V d){int k;V c=terra(d,&k);if(k||d.y<-.05f)return c;float s=210;int a=(int)floorf(d.x*s),b=(int)floorf(d.y*s),e=(int)floorf(d.z*s);float h=h01(a,b,e);if(h>.9968f){V q=v(d.x*s-a-.5f,d.y*s-b-.5f,d.z*s-e-.5f);c=add(c,mul(v(.95f,.97f,1.05f),(.10f+.55f*h01(a,b,e+9))*expf(-dot(q,q)*11)));}return c;}
// ---------- impacto: cortina de poeira em forma de cone. Sem ar, cada grão segue sua parábola; por isso o cone fica liso e afiado
static V cortina(V p,V d,float tm,float*T){*T=1;V c=v(0,0,0);if(TAU<=.004f)return c;float g2=.81f*TAU*TAU;struct{float t,a;V c;}hit[6];int n=0;
 for(int k=0;k<3;k++){float m=.82f+.20f*k;V o=sub(p,v(IMP.x,-g2,IMP.z));float A=d.y*d.y-m*m*(d.x*d.x+d.z*d.z),B=o.y*d.y-m*m*(o.x*d.x+o.z*d.z),C=o.y*o.y-m*m*(o.x*o.x+o.z*o.z),D=B*B-A*C;if(D<0||fabsf(A)<1e-7f)continue;D=sqrtf(D);
  for(int s=-1;s<=1;s+=2){float t=(-B+s*D)/A;if(t<.5f||t>=tm)continue;V q=mad(p,d,t);if(q.y+g2<0||q.y<-2)continue;float x=q.x-IMP.x,z=q.z-IMP.z,r=sqrtf(x*x+z*z),vv=r/TAU,an=atan2f(z,x);if(vv>240)continue;
   float raio=.55f*fbm(v(cosf(an)*7+k*9,sinf(an)*7,vv*.006f),4)+.45f*fbm(v(cosf(an)*31,sinf(an)*31+k*5,vv*.016f),4),fio=noise(v(cosf(an)*150,sinf(an)*150,vv*.05f+k*7)),gr=noise(v(an*330,vv*.55f,k*3.f));
   float lim=95+190*ss(.36f,.66f,raio);float a=ss(lim*(.75f+.5f*fio),lim*.18f,vv)*ss(2.2f,7,r)*(.10f+2.6f*powf(cl(raio*1.55f-.33f,0,1),1.7f))*(.45f+.8f*fio)*(.55f+.9f*gr*gr);a*=2.1f/(1+r/38)*(k==1?1:.55f);
   V no=norm(v(x/r*m,-1,z/r*m));float cs=fabsf(dot(no,d));a/=fmaxf(cs,.16f);float lado=dot(no,SOL);V luz=mul(v(1,.97f,.92f),.23f+.62f*cl(.35f+.65f*lado,0,1)+.35f*powf(cl(dot(d,SOL),0,1),3));float q0=FL/(1+r*r/900);luz=add(luz,mul(v(1.0f,.46f,.13f),q0*1.4f));
   hit[n].t=t;hit[n].a=1-expf(-a);hit[n].c=mul(luz,(.34f+.75f*fio*fio+.25f*raio)*.95f);n++;}}
 for(int i=0;i<n;i++)for(int j=i+1;j<n;j++)if(hit[j].t<hit[i].t){float t=hit[i].t,a=hit[i].a;V q=hit[i].c;hit[i].t=hit[j].t;hit[i].a=hit[j].a;hit[i].c=hit[j].c;hit[j].t=t;hit[j].a=a;hit[j].c=q;}
 for(int i=0;i<n;i++){c=mad(c,hit[i].c,*T*hit[i].a);*T*=1-hit[i].a;}
 // clarão: rocha derretida e vapor no ponto do choque, some em décimos de segundo
 {V o=sub(v(IMP.x,3+20*TAU,IMP.z),p);float b=dot(o,d);if(b>0&&b<tm+40){float q=len(mad(o,d,-b))/(9+90*TAU);float e=expf(-q*q*2.2f)*FL;c=add(c,mul(v(3.2f,1.65f,.62f),e*2.2f));}}
 return c;}
static V LUZ_IMP(void){return v(1.0f,.52f,.20f);}
static V pinta_lua(V p,V d,float t,int k,int nivel,int com){V c=v(0,0,0);float pix=t*CAMPX_;LOD_=t;V po=v(.150f,.143f,.134f);
 if(k==3){V q=as_traz(&AS,p),l;int id;as_mapa(&AS,q,&id,&l);AS_ATUAL=&AS;V n=as_normal(q,fmaxf(.0007f,pix*.6f)),dl=as_gira(&AS,d);
  if(id==AS_VISOR){V no=as_solta(&AS,n),r=lz_espelho(d,no);float f=.80f+.20f*powf(1-cl(-dot(d,no),0,1),4);float tt;V o=mad(p,no,.02f);V e;int h=marcha(o,r,.05f,5000,110,0,&tt);float T;V cu=cortina(o,r,h?tt:9000,&T);e=h?pinta_lua(mad(o,r,tt),r,fmaxf(tt,3),h,1,1):ceu(r);e=add(mul(e,T),cu);float s=dot(r,SOL);e=add(e,mul(v(1,.95f,.85f),42*ss(.9990f,.9997f,s)+1.6f*powf(cl(s,0,1),220)));float ris=fm_risco(mul(q,1.2f),160);V c2=had(e,mul(v(1.0f,.70f,.34f),f*(1-.25f*ris)));c2=add(c2,mul(v(.5f,.46f,.40f),.05f*ss(.45f,.8f,fbm(mul(q,13),4))));return c2;}
  Mat a;V nn=as_material(id,q,l,n,pix,v(.86f,.25f,.045f),po,&a);V no=as_solta(&AS,nn),nl=as_solta(&AS,n);if(dot(no,d)>0)no=norm(mad(no,d,-1.03f*dot(no,d)));float oc=nivel?1:lz_oclusao(so_astro,p,nl,.10f),s=nivel?1:sombra_sol(p,nl,t,1);
  V ch=mul(po,1.35f*.55f);c=had(a.cor,mixv(ch,v(.012f,.014f,.020f),.5f+.5f*no.y));c=mul(c,oc);float mu=cl(dot(no,SOL),0,1);V SL=v(3.3f,3.2f,3.0f);c=add(c,mul(had(a.cor,SL),mu*s*.35f));V vv=mul(d,-1);V f0=mixv(v(.04f,.04f,.04f),a.cor,a.metal);if(mu>0)c=add(c,mul(had(mt_fresnel(f0,cl(dot(no,vv),0,1),a.rug),SL),mt_ggx(no,SOL,vv,a.rug)*mu*s*.6f));
  if(a.metal>0){V r=lz_espelho(d,no);c=add(c,mul(had(a.cor,mixv(v(.10f,.095f,.09f),v(.004f,.005f,.008f),ss(-.1f,.1f,r.y))),oc));}
  c=add(c,mul(tc_penugem(a.cor,no,d,.16f*(id==AS_PANO||id==AS_MOCHILA)),s*(.3f+.7f*mu)*2));
  {V L=norm(sub(v(IMP.x,9,IMP.z),p));float q0=cl(dot(no,L),0,1);c=add(c,mul(had(a.cor,LUZ_IMP()),FL*q0*1.5f*(nivel?1:lz_sombra(so_astro,mad(p,nl,.006f),L,2,.05f,14))));c=add(c,mul(LUZ_IMP(),FL*.9f*lz_contorno(nl,d,L,3)));}
  {V TT=ETER;c=add(c,mul(had(a.cor,v(.25f,.45f,1)),.018f*cl(dot(no,TT),0,1)));}return add(c,a.emis);}
 V n=k==2?n_de(d_pedra,p,fmaxf(.004f,t*.0008f)):n_chao(p,fmaxf(.0016f,t*.0011f));float al=mx(.75f,1.25f,fbm(v(p.x*.012f,3,p.z*.012f),4))*(.82f+.36f*noise(v(p.x*.9f,1,p.z*.9f)));V alb=mul(po,al);if(k==2)alb=mul(alb,1.25f);
 if(t<24){float e=fmaxf(.004f,t*.0009f),f=ss(24,6,t);V q=mul(p,1/.011f);float a=noise(q),b=noise(add(q,v(e/.011f,0,0))),g=noise(add(q,v(0,0,e/.011f)));n=norm(add(n,mul(v(a-b,0,a-g),.0042f/e*f)));alb=mul(alb,1+.35f*(noise(mul(p,140))-.5f)*f);}
 float mu=dot(n,SOL),nv=cl(-dot(n,d),.02f,1),s=mu>0?(nivel?(com?sombra_sol(p,n,t,com):1):sombra_sol(p,n,t,1)):0;mu=cl(mu,0,1);float L_=mu*(.45f+1.1f*1/(mu+nv+.12f));c=mul(alb,3.3f*L_*s*.62f);c=add(c,mul(alb,.030f));c=add(c,mul(had(alb,v(.3f,.5f,1)),.05f));
 {V a=sub(v(IMP.x,14,IMP.z),p);float r=len(a);a=mul(a,1/r);float q0=cl(dot(n,a)+.10f,0,1)*FL*26/(1+r*r/9000.f);float sh=1;if(!nivel&&t<40&&FL>.02f){sh=lz_sombra(so_astro,mad(p,n,.01f),a,12,.03f,26);}c=add(c,mul(had(alb,LUZ_IMP()),q0*sh));}
 if(!nivel&&t<20&&k==1){float o=so_astro(p);if(o<.25f)c=mul(c,lz_contato(.16f,o));}
 return c;}
static V cena_lua(V p,V d,float*zz){float t;int k=marcha(p,d,.12f,6500,420,1,&t);V c=k?pinta_lua(mad(p,d,t),d,t,k,0,1):ceu(d);*zz=k?t:9000;float T;V e=cortina(p,d,*zz,&T);return add(mul(c,T),e);}
static void monta_lua(float t){SOL=norm(v(-.80f,.27f,-.44f));ETER=norm(v(.075f,.315f,1));TAU=0;FL=0;float x=t-(T_IMP+1.0f);if(x>0){float vel;TAU=rt_tempo(x,.16f,3.6f,.075f,.35f,&vel);FL=1.25f*expf(-x*7)+.34f*expf(-x*.75f)*fg_tremula(t,3);}
 if(t<T_PANO)AS=as_pose(v(0,0,0),t<T_IMP?v(.08f,0,1):v(-.05f,0,1),ss(T_IMP+1.35f,T_IMP+2.7f,t),t);else AS=as_pose(v(0,0,0),v(-.30f,0,-1),0,t);AS.pos.y=chao(0,0,5)-.012f;AS_ATUAL=&AS;}
static Cam cam_lua(float t){Cam c;V a=v(0,1.1f,0);
 if(t<T_IMP){float e=cl((t-T_TERRA)/(T_IMP-T_TERRA),0,1),g=ss(.10f,.80f,e);V P=v(3.0f,0,-41);P.y=chao(P.x,P.z,60)+1.9f+.9f*e;float fov=2*atanf(expf(mx(logf(.0166f/(2*BR*ASP)),logf(tanf(33*.00872665f)),g)))*57.29578f;float x=mx(BX,.63f,g),y=mx(BY,.175f,g);
  V Fd=ETER;for(int i=0;i<6;i++){V R_=norm(cross(v(0,1,0),Fd)),U=cross(Fd,R_);float th=tanf(fov*.00872665f);Fd=norm(sub(ETER,add(mul(R_,(x-.5f)*2*th*ASP),mul(U,(.5f-y)*2*th))));}c=cm_faz(P,mad(P,Fd,40),fov);c.foco=60;return c;}
 if(t<T_PANO){float e=(t-T_IMP)/(T_PANO-T_IMP);V P=v(2.15f-1.9f*cm_suave(e),0,-10.8f+1.7f*e);P.y=1.05f+.35f*e+fmaxf(0,chao(P.x,P.z,60));c=cm_faz(P,add(P,norm(v(-.055f-.035f*0-P.x*.020f,.118f,1))),41);c.foco=11;cm_mao(&c,t,.0022f);float s=t-(T_IMP+4.65f);if(s>0){float f=.010f*ss(0,.12f,s)*expf(-s*1.5f);c.al=add(c.al,v(f*(noise(v(t*17,1,2))-.5f)*2,f*(noise(v(t*19,5,2))-.5f)*2.6f,0));}return c;}
 float e=cl((t-T_PANO)/(T_FIM-T_PANO),0,1);V F=as_solta(&AS,norm(v(.05f,-.015f,-1)));Cam fim=rt_encaixa(as_leva(&AS,v(0,AS_VISOR_Y,.143f)),AS_VISOR_R,F,30,BX,BY,BR,ASP);
 V alvo=as_leva(&AS,v(.300f,1.225f,.06f)),alv2=as_leva(&AS,v(.13f,1.275f,.14f));Cam ini=cm_faz(add(alvo,as_solta(&AS,v(.17f,.05f,.34f))),mixv(alvo,alv2,ss(0,.45f,e)),30);ini.P=add(ini.P,as_solta(&AS,mul(v(-.16f,.03f,.06f),ss(0,.5f,e))));ini.foco=len(sub(ini.al,ini.P));c=rt_mistura(ini,fim,ss(.26f,.93f,e));if(t<T_FIM-.7f)cm_mao(&c,t,.0016f*ss(T_FIM-.7f,T_FIM-1.6f,t));return c;}
// ---------- pontos de rocha derretida e poeira iluminada, com rastro proporcional à velocidade do tempo
static void risca(float*im,const float*zb,int W,int H,V C,V F,V R_,V U,float px,V a,V b,V cor,float tam){V q=sub(a,C),r=sub(b,C);float z0=dot(q,F),z1=dot(r,F);if(z0<.2f||z1<.2f)return;float x0=W*.5f+dot(q,R_)/(z0*px),y0=H*.5f-dot(q,U)/(z0*px),x1=W*.5f+dot(r,R_)/(z1*px),y1=H*.5f-dot(r,U)/(z1*px),R0=tam/(z0*px),e=1,mn=.62f*W/1080.f+.12f;if(R0<mn){e=R0/mn;R0=mn;}if(R0>W*.03f)return;float dx=x1-x0,dy=y1-y0,L_=sqrtf(dx*dx+dy*dy);if(L_>W)return;cor=mul(cor,e/(1+.16f*L_/R0));int X0=fminf(x0,x1)-R0*2-1,X1=fmaxf(x0,x1)+R0*2+2,Y0=fminf(y0,y1)-R0*2-1,Y1=fmaxf(y0,y1)+R0*2+2;if(X0<0)X0=0;if(Y0<0)Y0=0;if(X1>W)X1=W;if(Y1>H)Y1=H;float dd=dx*dx+dy*dy+1e-6f;
 for(int y=Y0;y<Y1;y++)for(int x=X0;x<X1;x++){int k=y*W+x;if(zb[k]<z0)continue;float h=cl(((x+.5f-x0)*dx+(y+.5f-y0)*dy)/dd,0,1),ex=x+.5f-x0-dx*h,ey=y+.5f-y0-dy*h,m=expf(-(ex*ex+ey*ey)/(R0*R0));if(m<.01f)continue;im[k*3]+=cor.x*m;im[k*3+1]+=cor.y*m;im[k*3+2]+=cor.z*m;}}
static void estilhacos(float*im,const float*z,int W,int H,V C,V F,V R_,V U,float px,float t){
 if(t>T_IMP&&t<T_IMP+1.0f){float s=T_IMP+1.0f-t;if(s<.34f){V k=norm(v(.55f,.62f,.25f));V a=add(IMP,mul(k,s*1500)),b=add(IMP,mul(k,s*1500+26));risca(im,z,W,H,C,F,R_,U,px,a,b,v(26,23,18),.55f);}}
 if(TAU<=0)return;float x=t-(T_IMP+1.0f),ve;rt_tempo(x,.16f,3.6f,.075f,.35f,&ve);float dt=ve/55.f;
 for(int i=0;i<1500;i++){float a=6.2831853f*h01(i,1,9),m=.55f+1.15f*h01(i,2,9),vh=14+185*h01(i,3,9)*h01(i,4,9);V w=v(vh*cosf(a),vh*m,vh*sinf(a));float tt=TAU,t2=fmaxf(TAU-dt,0);V p=v(IMP.x+w.x*tt,w.y*tt-.81f*tt*tt,IMP.z+w.z*tt),q=v(IMP.x+w.x*t2,w.y*t2-.81f*t2*t2,IMP.z+w.z*t2);if(p.y<-1)continue;int quente=h01(i,5,9)<.55f;float g=.10f+.42f*h01(i,6,9)*h01(i,7,9);V c;if(quente){float T=fg_esfria(2150,300,TAU,.05f+.55f*g);c=mul(fg_corpo_negro(T),1.7f);if(c.x<.05f)c=v(.35f,.34f,.32f);}else c=mul(v(1,.97f,.92f),.55f+.6f*(.5f+.5f*sinf(t*9*ve+i)));risca(im,z,W,H,C,F,R_,U,px,p,q,c,g);}
 if(TAU>.9f)for(int i=0;i<260;i++){float per=1.4f+1.6f*h01(i,1,31),s=fmodf(TAU+per*h01(i,2,31),per);V w=v((h01(i,3,31)-.5f)*5,-.6f-2.0f*h01(i,4,31),-2.5f-5*h01(i,5,31));V o=v((h01(i,6,31)-.5f)*16,3.6f+2.5f*h01(i,7,31),(t<T_PANO?-7:0)+12*h01(i,8,31)+(t<T_PANO?0:.8f));V p=v(o.x+w.x*s,o.y+w.y*s-.81f*s*s,o.z+w.z*s);if(p.y<.02f)continue;V q=mad(p,v(w.x,w.y-1.62f*s,w.z),-dt);risca(im,z,W,H,C,F,R_,U,px,p,q,mul(v(1,.97f,.92f),1.3f*ss(.9f,1.5f,TAU)),.0035f+.007f*h01(i,9,31));}}
// ====================================================================== quadro
static float*im,*im2,*z,*z2;
static void quadro(int qual,float t,int W,int H,int fr,unsigned char*o){size_t N=(size_t)W*H;Cam c;TS=t;if(qual==0){monta_gota(t);c=cam_gota(t);}else{monta_lua(t);c=cam_lua(t);}
 CAM=c.P;V P=c.P,F,R,U;cm_eixos(&c,&F,&R,&U);float px=2*tanf(c.fov*.5f*M_PI/180)/H;CAMPX_=px;
 #define RAIO(X,Y) norm(add(F,add(mul(R,((X)-W*.5f)*px),mul(U,(H*.5f-(Y))*px))))
 #define CENA(d,t) (qual==0?cena_gota(P,d,t):cena_lua(P,d,t))
 #pragma omp parallel for schedule(dynamic,4)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){V d=RAIO(x+.5f,y+.5f);float a;V q=CENA(d,&a);int i=y*W+x;im[i*3]=q.x;im[i*3+1]=q.y;im[i*3+2]=q.z;z[i]=a*dot(d,F);}
 memcpy(im2,im,N*12);memcpy(z2,z,N*4);
 #pragma omp parallel for schedule(dynamic,4)
 for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){int i=y*W+x;float a=0;int vz[4]={i-1,i+1,i-W,i+W};
  #define TM(j) ((im2[(j)*3]+im2[(j)*3+1])/(.35f+im2[(j)*3]+im2[(j)*3+1]))
  for(int q=0;q<4;q++){a=fmaxf(a,fabsf(TM(i)-TM(vz[q])));if(fabsf(z2[i]-z2[vz[q]])>.06f*z2[i]&&(qual||z2[i]<9))a=1;}
  if(qual==0&&z2[i]>9)a*=.5f;
  if(a>(qual&&t>T_PANO?.13f:.070f)){float sx[3]={.25f,.85f,.6f},sy[3]={.8f,.55f,.15f};V m=v(fminf(im2[i*3],7),fminf(im2[i*3+1],7),fminf(im2[i*3+2],7));for(int q=0;q<3;q++){float b;V e=CENA(RAIO(x+sx[q],y+sy[q]),&b);m=add(m,v(fminf(e.x,7),fminf(e.y,7),fminf(e.z,7)));}im[i*3]=m.x*.25f;im[i*3+1]=m.y*.25f;im[i*3+2]=m.z*.25f;}}
 if(qual)estilhacos(im,z,W,H,P,F,R,U,px,t);
 float k=W/1080.f;if(qual==0)mt_foco(im,z,W,H,c.foco,30*k,30*k);else if(t>=T_PANO)mt_foco(im,z,W,H,c.foco,mx(17,13,ss(T_PANO,T_FIM,t))*k,26*k);else if(t>=T_IMP)mt_foco(im,z,W,H,c.foco,2.2f*k,5*k);
 Cor cg;if(qual==0){Cor g={.92f,.12f,1.05f,1.12f,{.93f,1.02f,1.03f},{1.05f,1.00f,.92f},.24f,.009f};cg=g;}else{Cor g={.80f,.11f,1.10f,1.06f,{.90f,.98f,1.12f},{1.04f,1.00f,.95f},.26f,.010f};cg=g;if(t<T_IMP)cg.expo=mx(1.0f,.80f,ss(T_TERRA,T_TERRA+2,t));}
 mt_final(im,o,W,H,cg,fr);}
int main(int ac,char**av){(void)ac;int W=atoi(av[1]),H=atoi(av[2]),f0=atoi(av[3]),f1=atoi(av[4]),stp=atoi(av[5]);ASP=(float)W/H;TER=carrega("terra.ppm");H0=0;H0=relevo(0,0,60);
 size_t N=(size_t)W*H;im=malloc(N*12);im2=malloc(N*12);z=malloc(N*4);z2=malloc(N*4);unsigned char*a=malloc(N*3),*b=malloc(N*3);
 for(int fr=f0;fr<f1;fr+=stp){float t=fr/30.f;int q=t<T_TERRA?0:1;quadro(q,t,W,H,fr,a);
  if(fabsf(t-T_TERRA)<PASSA*.5f){float k=cl((t-T_TERRA)/PASSA+.5f,0,1);quadro(1-q,t,W,H,fr,b);if(q==0)rt_passa(a,b,W,H,BX,BY,BR,k);else{rt_passa(b,a,W,H,BX,BY,BR,k);memcpy(a,b,N*3);}}
  if(t>T_FIM-PASSA){quadro(0,t-T_FIM,W,H,fr,b);rt_passa(a,b,W,H,BX,BY,BR,(t-T_FIM+PASSA)/PASSA);}
  fwrite(a,1,N*3,stdout);fflush(stdout);}
 return 0;}
