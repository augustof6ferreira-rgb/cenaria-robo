// Betelgeuse: supergigante fervendo, explosão em volume, Órion com estrelas reais, lago à noite e de dia, corte com onda de choque, tanque de neutrinos, distância e nebulosa do Caranguejo.
// uso: ./esp largura altura quadro0 quadro1 passo planos.txt -> rgb24 no stdout. Com ROT=1 no ambiente só imprime onde ficam os rótulos. Terra, Lua, Marte e Júpiter: NASA. Estrelas: ESA/Hipparcos. Caranguejo: NASA/ESA/ASU. Texturas: Poly Haven (CC0).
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
#include "../../ferramentas/planeta.h"
#include "../../ferramentas/ceu.h"
#include "../../ferramentas/formas.h"
#include "../../ferramentas/luz.h"
#include "../../ferramentas/camera.h"
#include "../../ferramentas/fogo.h"
#include "../../ferramentas/natural.h"
#include "../../ferramentas/tecido.h"
#define PI MT_PI
#define LONGE 1e6f
enum{ESTR=1,EXPL,ORION,LAGO,SIST,CORTE,GLOBO,TANQUE,REGUA,NEBU};
static int W,H,MODE,FAM;static float XT,K,TS,DUR,PR,S_,PIX,px,EST,FOCO,ABERT;static V P,F,R,U,SOL,LUZ;static Cor CG;static float*im,*zb;
static inline float p2(float x){return x*x;}
static V ry(V p,float a){float c=cosf(a),s=sinf(a);return v(p.x*c+p.z*s,p.y,p.z*c-p.x*s);}
static V rz(V p,float a){float c=cosf(a),s=sinf(a);return v(p.x*c-p.y*s,p.x*s+p.y*c,p.z);}
static float marcha(float(*f)(V),V p,V d,float t,float tm,int n,float k){for(int i=0;i<n&&t<tm;i++){float h=f(mad(p,d,t));if(h<PIX*t*.5f+1e-4f)return t;t+=h*k;}return -1;}
static V nrm(float(*f)(V),V p,float e){V a=v(e,-e,-e),b=v(-e,-e,e),c=v(-e,e,-e),d=v(e,e,e);return norm(add(add(mul(a,f(add(p,a))),mul(b,f(add(p,b)))),add(mul(c,f(add(p,c))),mul(d,f(add(p,d))))));}
static float terr(float(*h)(float,float),V p,V d,float t,float tm,float teto,float k){for(int i=0;i<260&&t<tm;i++){V q=mad(p,d,t);if(d.y>=0&&q.y>teto)return -1;float s=q.y-h(q.x,q.z);if(s<PIX*t*.5f+2e-4f)return t;t+=s*k+t*2e-4f;}return d.y<0&&t<tm?t:-1;}
static V hn(float(*h)(float,float),float x,float z,float e){return norm(v(h(x-e,z)-h(x+e,z),2*e,h(x,z-e)-h(x,z+e)));}
static int proj(V q,float*X,float*Y,float*z){V d=sub(q,P);float a=dot(d,F);if(z)*z=a;if(a<.02f)return 0;*X=W*.5f+dot(d,R)/(a*px);*Y=H*.5f-dot(d,U)/(a*px);return 1;}
static void brilho(float X,float Y,float r,V c){int q=r*4;for(int j=fmaxf(0,Y-q);j<=fminf(H-1,Y+q);j++)for(int i=fmaxf(0,X-q);i<=fminf(W-1,X+q);i++){float d=(p2(i+.5f-X)+p2(j+.5f-Y))/(r*r);if(d>16)continue;float k=(expf(-d*2.2f)*.8f+.10f/(1+d*3))*ss(16,5,d);float*o=im+((size_t)j*W+i)*3;o[0]+=c.x*k;o[1]+=c.y*k;o[2]+=c.z*k;}}
static void gota_(float X,float Y,float r,V c,float z){if(r<.8f){c=mul(c,p2(r/.8f));r=.8f;}int q=r*2.5f+1;if(X<-q||Y<-q||X>W+q||Y>H+q)return;for(int j=fmaxf(0,Y-q);j<=fminf(H-1,Y+q);j++)for(int i=fmaxf(0,X-q);i<=fminf(W-1,X+q);i++){size_t o=(size_t)j*W+i;if(zb[o]<z)continue;float k=expf(-(p2(i+.5f-X)+p2(j+.5f-Y))/(r*r));if(k<.02f)continue;im[o*3]+=c.x*k;im[o*3+1]+=c.y*k;im[o*3+2]+=c.z*k;}}
static float fbr(V p,int o){float a=.5f,s=0;for(int i=0;i<o;i++){s+=a*noise(p);p=v(1.62f*p.x+1.22f*p.y+.30f*p.z+7,-1.10f*p.x+1.22f*p.y+1.20f*p.z+3,.54f*p.x-1.08f*p.y+1.64f*p.z+11);a*=.5f;}return s/(1-powf(.5f,o));} // oitavas giradas: sem grade visível
#define RAIO(X,Y) norm(add(F,add(mul(R,((X)-W*.5f)*px),mul(U,(H*.5f-(Y))*px))))
static float sv(int i,int k,int s){return h01(i,k,s)*2-1;}
static V dir_(int i,int s){float y=sv(i,1,s),a=6.2832f*h01(i,2,s),q=sqrtf(1-y*y);return v(q*cosf(a),y,q*sinf(a));}
static void risca(V a,V b,float r,V c){ // fio de luz entre dois pontos da cena
 float X,Y,z,X2,Y2,z2;if(!proj(a,&X,&Y,&z)||!proj(b,&X2,&Y2,&z2))return;float L_=sqrtf(p2(X2-X)+p2(Y2-Y)),z_=fminf(z,z2),rp=fmaxf(r/(z_*px),.8f);if(L_>W*1.2f||rp>40)return;int n=1+(int)(L_/(rp*.8f));if(n>160)n=160;for(int i=0;i<=n;i++){float u=(i+.5f)/(n+1),q=u*(2-u);gota_(mx(X,X2,u),mx(Y,Y2,u),fmaxf(r/(mx(z,z2,u)*px),.8f),mul(c,q*q*fminf(1,.8f*rp/fmaxf(L_/(n+1),.01f))),mx(z,z2,u));}}
static void usa(Cam c){cm_mao(&c,S_,.0035f);P=c.P;cm_eixos(&c,&F,&R,&U);px=2*tanf(c.fov*.00872665f)/H;PIX=px;}
// ================================================================ BETELGEUSE (raio 1): bolhas enormes, silhueta torta, gás solto em volta
static float RAD=1,BRK,GAS=1,AQ=1;static V CEN;
static V rampa(float x){x=fmaxf(x,0);V a=v(.035f,.0022f,.0006f),b=v(.46f,.040f,.007f),c=v(1.55f,.30f,.040f),d=v(3.1f,1.12f,.21f);if(x<.35f)return mixv(a,b,x/.35f);if(x<.72f)return mixv(b,c,(x-.35f)/.37f);return mixv(c,d,cl((x-.72f)/.45f,0,1.25f));}
static float gig_h(V n){return .070f*(fbr(add(mul(n,1.6f),v(0,S_*.06f,3)),3)-.5f)*2;}
static V cor_gig(V n,float mu,float fp){float t=S_*.13f;V q=mul(n,2.0f),w=v(fbr(add(q,v(t,0,0)),3)-.5f,fbr(add(q,v(5,t,2)),3)-.5f,fbr(add(q,v(2,9,t)),3)-.5f);float d2,id,d=mt_celula(add(mul(n,2.1f),add(mul(w,1.35f),v(0,t*.35f,0))),&d2,&id);float e2,i2,e=mt_celula(add(mul(n,8.5f),add(mul(w,4.2f),v(t*.6f,0,0))),&e2,&i2);
 float cel=ss(0,.62f,d2-d),gr=ss(0,.50f,e2-e),f=fbr(add(mul(n,6.5f),add(mul(w,3.2f),v(0,t,0))),4),fi=mt_crista(add(mul(n,15),mul(w,7)),3);
 float I=.04f+.56f*cel*(.55f+.65f*id)+.22f*gr*(.45f+i2)+.62f*(f-.5f)+.26f*(fi-.42f);if(fp<.008f)I+=.34f*(mt_crista(add(mul(n,46),mul(w,30)),3)-.42f)*ss(.008f,.002f,fp);if(fp<.0022f)I+=.22f*(fbr(add(mul(n,150),v(0,t*3,0)),2)-.5f)*ss(.0022f,.0007f,fp);
 float l=.34f+.66f*powf(cl(mu,0,1),.62f);V c=rampa(cl(I*1.10f+.10f,.03f,1.3f)*l);c=add(c,mul(v(.75f,.085f,.012f),.55f*powf(1-cl(mu,0,1),3)));
 if(BRK>0){float a=noise(add(mul(n,2.9f),v(13.4f,5.2f,8.7f)))*.55f+noise(add(mul(n,6.3f),v(1,4,2)))*.30f+.15f*noise(mul(n,17)),lim=mx(.86f,.16f,BRK),k=ss(lim,lim-.10f,1-a),b=ss(lim+.10f,lim-.02f,1-a);k=ss(0,1,1-(1-k));k=ss(lim+.0f,lim+.07f,a);b=ss(lim-.11f,lim+.02f,a);float ve=ss(.30f,.05f,fabsf(a-lim));c=add(mul(c,1-k),add(mul(v(4.2f,1.5f,.35f),b*(1-k)*1.3f*(.5f+fi)),mul(v(4.4f,3.3f,2.5f),k*(.12f+1.7f*f*f*fi+.3f*ve))));}
 return c;}
static V gig(V p,V d,V fundo,float*tt){V o=mul(sub(p,CEN),1/RAD);float b=-dot(o,d);V m=mad(o,d,b);float r2=dot(m,m);V c=fundo;float R1=1.075f,hit=-1;if(r2<R1*R1&&b>0){float t=b-sqrtf(R1*R1-r2);if(t<0)t=0;for(int i=0;i<26;i++){V q=mad(o,d,t);float l=len(q),h=l-1-gig_h(mul(q,1/l));if(h<.0012f){hit=t;break;}t+=h*.8f;if(l>R1+.01f&&i>2)break;}}
 if(hit>0){V q=mad(o,d,hit),n=norm(q);float e=.03f;V t1=norm(cross(n,fabsf(n.y)>.9f?v(1,0,0):v(0,1,0))),t2=cross(n,t1);float h0=gig_h(n);V nn=norm(sub(n,add(mul(t1,(gig_h(norm(mad(n,t1,e)))-h0)/e),mul(t2,(gig_h(norm(mad(n,t2,e)))-h0)/e))));float mu=-dot(nn,d);c=mixv(fundo,cor_gig(n,mu,hit*PIX/fmaxf(mu,.15f)),AQ);*tt=fminf(*tt,hit*RAD);}
 if(GAS>0){float fim=hit>0?hit:1e9f,L0=1.5f,I=0;int N=14;float a0=fmaxf(b-L0,0),a1=fminf(b+L0,fim);if(a1>a0&&r2<6.5f){float s=(a1-a0)/N;for(int i=0;i<N;i++){V q=mad(o,d,a0+(i+.5f)*s);float l=len(q);if(l<.98f)continue;V n=mul(q,1/l);float g=fbr(add(mul(n,2.6f),v(3,l*.9f-S_*.10f,1)),3),j=mt_crista(add(mul(n,5.5f),v(g*3,l*1.3f-S_*.16f,0)),2);I+=s*expf(-(l-1)/.19f)*ss(.36f,.70f,g)*(.25f+1.5f*j)*1.9f+s*expf(-(l-1)/.05f)*.9f;}c=add(c,mul(mixv(v(1.35f,.20f,.035f),v(2.4f,1.0f,.45f),BRK),I*GAS*(hit>0?.16f:.72f)));}}
 return c;}
// ================================================================ EXPLOSÃO: casca de gás em pedaços, com volume (raio RE)
static float RE=1,QUE,IDADE;
static V vol_expl(V p,V d,float jit,float*T){float b=-dot(p,d),q2=dot(p,p)-b*b,RM=RE*1.16f;*T=1;V c=v(0,0,0);if(q2>RM*RM)return c;float h=sqrtf(RM*RM-q2),t0=fmaxf(b-h,.02f),t1=b+h;if(t1<=t0)return c;int N=108;float s=(t1-t0)/N,tr=1,ds=s/RE;
 for(int i=0;i<N&&tr>.02f;i++){V q=mul(mad(p,d,t0+(i+jit)*s),1/RE);float u=len(q);if(u>1.16f||u<.05f)continue;V n=mul(q,1/u);float w=fbr(add(mul(n,2.6f),v(2,7,IDADE*.15f)),3),bo=.66f+.62f*(w-.5f)+.16f*(noise(mul(n,11))-.5f);float x=(u-bo)/.085f,casca=expf(-x*x);
  float f1=mt_crista(add(mul(q,4.4f),v(w*2.2f,IDADE*.12f,0)),4),f2=mt_crista(add(mul(q,11),v(f1*2,0,w*3)),2);float fio=p2(ss(.52f,.88f,f1))*(.15f+2.1f*f2*f2),den=casca*(.05f+4.4f*fio)+ss(1.0f,.1f,u/bo)*(.004f+1.9f*fio*fio)+(u<bo?.012f+.25f*QUE:0);
  if(u>bo)den+=.16f*expf(-(u-bo)/.11f)*ss(.45f,.8f,mt_crista(add(mul(n,9),v(0,u*1.2f,0)),2));if(den<.004f)continue;
  float cor=ss(.30f,.66f,1.02f*u/bo-.16f+.60f*(noise(add(mul(q,2.6f),v(9,1,4)))-.5f));V e=mixv(v(.16f,.85f,1.75f),v(2.9f,.42f,.08f),cor);e=mixv(e,v(2.9f,1.75f,.70f),ss(.55f,1.1f,f2*fio*1.4f));e=mixv(e,v(5.0f,4.3f,4.0f),cl(QUE*(1.05f-.55f*u/bo),0,1));
  float a=den*ds*(3.0f+5*QUE);c=mad(c,e,tr*(1-expf(-a))*(.34f+.30f*expf(-u*3.2f))*(1+1.5f*QUE));tr*=expf(-a*1.25f-ds*1.6f*(1-fio)*casca);}
 *T=tr;return c;}
// ================================================================ ÓRION: estrelas do catálogo e o desenho da constelação
static const float OR[8][2]={{88.79f,7.41f},{81.28f,6.35f},{83.78f,9.93f},{85.19f,-1.94f},{84.05f,-1.20f},{83.00f,-.30f},{86.94f,-9.67f},{78.63f,-8.20f}};
static int IB=-1;static V CB;static float BF=1,LIN;
static void acha_b(void){V b=ce_dir0(88.79f,7.41f);float m=-1;for(int i=0;i<CE_N&&i<400;i++){float a=dot(CE_D[i],b);if(a>m){m=a;IB=i;}}CB=CE_C[IB];}
static void orion(float forca){static const int LG_[9][2]={{0,2},{2,1},{0,3},{1,5},{3,4},{4,5},{3,6},{5,7},{6,7}};float X,Y,z;for(int i=0;i<8;i++){V s=mad(P,ce_dir(OR[i][0],OR[i][1]),900);if(!proj(s,&X,&Y,&z))continue;float oc=zb[(size_t)cl(Y,0,H-1)*W+(int)cl(X,0,W-1)]<LONGE*.5f?0:1;if(!i){brilho(X,Y,(7+7*fminf(BF,3))*K,mul(v(2.6f,.62f,.16f),oc*forca*fminf(BF,2.5f)));}else brilho(X,Y,(i==7?12:9)*K,mul(v(.75f,1.05f,1.9f),oc*forca*(i==2?.3f:.9f)));}
 if(LIN>0)for(int k=0;k<9;k++){int a=LG_[k][0],b=LG_[k][1];float f=LIN*((a==0||b==0)?cl(BF,0,1):1);if(f<=0)continue;V A=ce_dir(OR[a][0],OR[a][1]),B=ce_dir(OR[b][0],OR[b][1]);for(int j=0;j<40;j++){float u=(j+.5f)/40,w=.10f+.80f*u;V s=mad(P,norm(mixv(A,B,w)),900);if(!proj(s,&X,&Y,&z))continue;if(zb[(size_t)cl(Y,0,H-1)*W+(int)cl(X,0,W-1)]<LONGE*.5f)continue;V s2=mad(P,norm(mixv(A,B,w+.021f)),900);float X2,Y2;if(!proj(s2,&X2,&Y2,&z))continue;int n=(int)(hypotf(X2-X,Y2-Y)/(1.1f*K))+1;for(int q=0;q<n;q++)gota_(mx(X,X2,q/(float)n),mx(Y,Y2,q/(float)n),1.25f*K,mul(v(.16f,.26f,.46f),f*.55f),0);}}}
// ================================================================ LAGO: margem, água, serras, árvore, pessoa e o céu de cada hora
#define GW 1800
#define GH 1100
static float*GF,*GN;static Tx TG,TS_,TM;static TxImg TDIA,TTAR;static Malha ARV;static MlPos PA;static int TEMA,GENTE;static V PG;static float DIA,SNI,ENTARD,VEN;static V SND,SNC,RD;static Planeta PLU;static float LUAF;static V LUD;
static float hf_calc(float x,float z){float a=z-430-90*(noise(v(x*.006f,1,4))-.5f)*2-40*(noise(v(x*.021f,3,4))-.5f);if(a<-30)return -6;float m=mt_crista(v(x*.0021f+3,1,z*.0021f),5),g=fbm(v(x*.0012f+7,2,z*.0012f),3);float h=ss(0,620,a)*(60+210*(.45f*m+.75f*fbm(v(x*.0042f+1,3,z*.0042f),4))*g*1.7f)+a*.05f*(a<0?1:ss(0,60,a))+ss(0,90,a)*22*(fbm(v(x*.02f,5,z*.02f),4)-.3f);return h;}
static float hn_calc(float x,float z){float s=11.5f+5*(noise(v(x*.085f+2,1,2))-.5f)+1.3f*(noise(v(x*.45f,4,2))-.5f)-z;float h=s>0?1.15f*(1-expf(-s*.085f))+.22f*(fbm(v(x*.22f,2,z*.22f),3)-.5f)*ss(0,4,s)+.05f*(noise(v(x*1.3f,2,z*1.3f))-.5f)*ss(0,2,s):s*.11f;return fmaxf(h,-1.5f);}
static float bil(const float*g,float u,float w){u=cl(u,0,GW-1.01f);w=cl(w,0,GH-1.01f);int i=u,j=w;u-=i;w-=j;const float*a=g+(size_t)j*GW+i;return (a[0]*(1-u)+a[1]*u)*(1-w)+(a[GW]*(1-u)+a[GW+1]*u)*w;}
static float hfar(float x,float z){return bil(GF,(x+1250)/2500*(GW-1),(z-320)/1500*(GH-1));} static float hper(float x,float z){return bil(GN,(x+45)/90*(GW-1),(z+25)/55*(GH-1));}
static void grades(void){GF=malloc((size_t)GW*GH*4);GN=malloc((size_t)GW*GH*4);
 #pragma omp parallel for schedule(dynamic,8)
 for(int j=0;j<GH;j++)for(int i=0;i<GW;i++){GF[(size_t)j*GW+i]=hf_calc(i/(GW-1.f)*2500-1250,j/(GH-1.f)*1500+320);GN[(size_t)j*GW+i]=hn_calc(i/(GW-1.f)*90-45,j/(GH-1.f)*55-25);}}
static float f_gente(V p){V o=p;p=ry(sub(p,PG),.20f);V a=v(fabsf(p.x),p.y,p.z);float lz=p.x>0?.05f:-.04f;float j=tc_dobras(mul(p,.55f),.25f,.0060f);V q=sub(p,v(0,1.20f,0));float s=fm_barra(p,v(0,1.02f,0),v(0,1.33f,-.01f),.150f,.165f);{V e=v(q.x/(.178f+.030f*ss(-.1f,.15f,q.y)),q.y/.30f,q.z/.135f);float k=len(e);s=fminf(s+.03f,(k-1)*.135f);}
 s=fm_une(s,fm_barra(a,v(.095f,.92f,0),v(.115f,.50f,lz*.5f),.098f,.076f),.05f);s=fm_une(s,fm_barra(a,v(.115f,.50f,lz*.5f),v(.125f,.08f,lz-.02f),.076f,.062f),.03f);s=fm_une(s,fm_barra(a,v(.165f,1.395f,0),v(.232f,1.10f,-.01f),.062f,.050f),.05f);s=fm_une(s,fm_barra(a,v(.232f,1.10f,-.01f),v(.215f,.86f,.05f),.049f,.040f),.03f);s+=j;s=fminf(s,fm_barra(a,v(.125f,.05f,lz-.05f),v(.145f,.045f,lz+.12f),.050f,.042f));
 s=fm_une(s,fm_barra(p,v(0,1.44f,-.01f),v(0,1.53f,-.01f),.062f,.056f),.03f);V h=sub(p,v(0,1.655f,-.035f));float c=len(v(h.x/.083f,h.y/.112f,h.z/.100f));float cab=(c-1)*.083f-.008f*noise(mul(h,60));(void)o;return fminf(s,cab);}
static V ceu_lago(V d,float viz){V c=v(0,0,0);float n=1-DIA-ENTARD;if(n>.01f){float y=fmaxf(d.y,0);V b=add(mixv(v(.020f,.030f,.058f),v(.0026f,.0045f,.0125f),1-expf(-y*3.0f)),ce_via(d,PIX,1.15f*ss(.0f,.35f,y)));c=mad(c,b,n);}if(DIA>.01f)c=mad(c,mul(tx_volta(&TDIA,d,.155f,viz),.62f),DIA);if(ENTARD>.01f)c=mad(c,mul(tx_volta(&TTAR,d,.70f,viz),.26f),ENTARD);
 if(SNI>0){float a=acosf(cl(dot(d,SND),-1,1));c=add(c,mul(SNC,SNI*(.0070f/(a*a+.010f)*.10f+.030f*expf(-a*2.2f)*.35f)));}
 if(LUAF>0){float t=LONGE;V l=pl_cena(&PLU,v(0,0,0),d,norm(add(mul(LUD,-.05f),v(.95f,.25f,-.25f))),mul(v(3.2f,3.1f,2.9f),LUAF),PIX,v(-1,0,0),&t);if(l.x>=0)c=add(mul(c,.75f),l);}return c;}
static V nev_lago(V c,float t,V d){float k=1-expf(-powf(t*mx(.00030f,.00030f,DIA),1.15f));V h=ENTARD>.01f?v(.085f,.062f,.100f):mul(ceu_lago(norm(v(d.x,.06f,d.z)),5),1);return mixv(c,h,k);}
static float som_lago(V q,V l,float larg,int n,float g){float s=1;if(TEMA)s=ml_sombra(&ARV,&PA,q,l,larg,n,g);if(s>0&&GENTE&&p2(q.x-PG.x)+p2(q.z-PG.z)<60){V o=q;if(marcha(f_gente,o,l,.02f,6,50,.85f)>0)s=0;}return s;}
static V luzes(Mat a,V n,V d,V q,float g,float oc,V refl,int sombra){V cima,baixo=v(.004f,.005f,.006f),c=v(0,0,0);V sol=norm(v(.86f,.52f,-.16f));cima=add(add(mul(v(.038f,.056f,.105f),1-DIA-ENTARD),mul(v(.34f,.50f,.80f),DIA)),mul(v(.16f,.15f,.22f),ENTARD));baixo=add(baixo,add(mul(v(.10f,.10f,.05f),DIA),mul(v(.030f,.028f,.030f),ENTARD)));
 if(SNI>0&&sombra!=2){float s=sombra?som_lago(q,SND,.0012f,2,g):1;c=ml_ilumina(a,n,d,SND,mul(SNC,SNI*mx(.62f,.10f,fmaxf(DIA,ENTARD))),s,v(0,0,0),v(0,0,0),v(0,0,0),oc);}
 if(DIA>.01f){float s=sombra==1?som_lago(q,sol,.008f,3,g):1;c=add(c,ml_ilumina(a,n,d,sol,mul(v(3.1f,2.85f,2.4f),DIA),s,v(0,0,0),v(0,0,0),v(0,0,0),oc));}
 return add(c,ml_ilumina(a,n,d,v(0,1,0),v(0,0,0),0,cima,baixo,refl,oc));}
static V lago_(V p,V d,float*tt,int nivel){float g=h01((int)(d.x*91731),(int)(d.y*77711),(int)(d.z*51713));float ta=d.y<0?-p.y/d.y:-1,t=LONGE;int q_=0;V n=v(0,1,0);MlToque h;
 if(!nivel||p.z<40){float t1=terr(hper,p,d,.05f,fminf(70,ta>0?ta+6:70),3,.7f);if(t1>0&&t1<60){V q=mad(p,d,t1);if(q.y>-.02f&&q.z<29&&fabsf(q.x)<44){t=t1;q_=1;}}}
 if(t>=LONGE){float t0=fmaxf((330-p.z)/fmaxf(d.z,.02f),.5f);if((d.z>.02f||p.z>330)&&t0<6000&&(ta<0||ta>t0*.9f)){float t2=terr(hfar,p,d,t0,fminf(2200,t0+2200),420,.62f);if(t2>0&&t2<2150){V q=mad(p,d,t2);if(q.y>-.5f&&fabsf(q.x)<1240&&q.z<1800){t=t2;q_=2;}}}}
 if(TEMA){float t3=ml_raio(&ARV,&PA,p,d,fminf(t,200),&h);if(t3>0&&t3<t){t=t3;q_=3;}}
 if(GENTE){V o=sub(p,v(PG.x,PG.y+.9f,PG.z));float b=-dot(o,d),m=dot(o,o)-b*b;if(m<1.3f&&b>0){float t4=marcha(f_gente,p,d,fmaxf(b-1.2f,.05f),b+1.2f,70,.8f);if(t4>0&&t4<t){t=t4;q_=4;}}}
 if(ta>0&&ta<t&&nivel==0){V q=mad(p,d,ta);*tt=ta;float pe=ta*PIX/fmaxf(-d.y,.02f);float e=fmaxf(.03f,pe*.5f),T_=S_*.9f;
  #define ON(x,z) ((noise(v((x)*.55f+T_*.25f,(z)*.9f-T_*.5f,T_*.2f))-.5f)*.060f*ss(8,1,pe)+(noise(v((x)*1.9f-T_*.4f,(z)*2.6f-T_*.7f,T_*.4f+3))-.5f)*.020f*ss(2.2f,.3f,pe)+(noise(v((x)*6.1f,(z)*7.7f-T_*1.6f,T_*.7f+8))-.5f)*.0058f*ss(.6f,.08f,pe))
  float h0=ON(q.x,q.z);n=norm(v(-(ON(q.x+e,q.z)-h0)/e*VEN,1,-(ON(q.x,q.z+e)-h0)/e*VEN));V r=norm(mad(d,n,-2*dot(d,n)));if(r.y<.004f)r.y=.004f;float z2,f=mt_fresnel_agua(-dot(d,n),1.33f);V re=lago_(mad(q,v(0,1,0),.01f),r,&z2,1);
  V fu=add(mul(v(.0022f,.0050f,.0085f),1-DIA-ENTARD),add(mul(v(.012f,.050f,.070f),DIA),mul(v(.010f,.016f,.026f),ENTARD)));float raso=ss(1.2f,.0f,-hper(q.x,q.z))*(q.z<29?1:0);if(raso>0){V r_;V ch=tx_chao(&TS_,q.x,q.z,tx_lod(&TS_,ta*PIX),&r_);V L_=add(mul(v(.9f,.95f,.85f),DIA),add(mul(SNC,SNI*.10f),mul(v(.10f,.10f,.13f),ENTARD)));fu=mixv(fu,mul(had(ch,L_),.55f),raso*.85f);}
  V c=add(mul(re,f),mul(fu,1-f));
  if(SNI>0){V hh=norm(sub(SND,d));float s2=.0016f+.00022f*fminf(pe,9);float sl=(p2(hh.x/hh.y-n.x/n.y)+p2(hh.z/hh.y-n.z/n.y));float fr=mt_fresnel_agua(dot(SND,hh),1.33f);c=add(c,mul(SNC,SNI*fminf(expf(-sl/s2)*fr*.085f/s2*.12f,9)*(DIA>.5f?.35f:1)));}
  return nev_lago(c,ta,d);}
 if(!q_){*tt=LONGE;return ceu_lago(d,nivel?1.5f:0);}
 *tt=t;V q=mad(p,d,t),r,c;Mat a={{0,0,0},.8f,0,0,{0,0,0}};
 if(q_==1){float l=tx_lod(&TG,t*PIX),ls=tx_lod(&TS_,t*PIX);V r2;c=tx_chao(&TG,q.x,q.z,l,&r);c=mul(tx_tinge(c,v(.62f,.80f,.30f),.30f),.85f);V cs=tx_chao(&TS_,q.x,q.z,ls,&r2);float w=ss(.50f,.10f,q.y+.25f*(fbm(v(q.x*.9f,1,q.z*.9f),3)-.5f));w=ss(.3f,.7f,w+(r2.x-r.x)*.5f);c=mixv(c,cs,w);n=hn(hper,q.x,q.z,.06f);n=tx_chao_normal(&TG,q.x,q.z,n,l,(1-w)*1.2f);n=tx_chao_normal(&TS_,q.x,q.z,n,ls,w);float mo=ss(.10f,.01f,q.y);a.cor=mul(c,mx(1,.45f,mo));a.rug=mx(.85f,.25f,mo);float oc=.45f+.55f*mx(r.z,r2.z,w);if(GENTE)oc*=lz_contato(.55f,len(sub(q,PG)));return nev_lago(luzes(a,n,d,mad(q,n,.006f),g,oc,v(0,0,0),1),t,d);}
 if(q_==2){float l=tx_lod(&TM,t*PIX);n=hn(hfar,q.x,q.z,fmaxf(2,t*PIX));c=tx_chao(&TM,q.x,q.z,l,&r);float ma=ss(.30f,.62f,fbm(v(q.x*.045f,q.y*.03f,q.z*.045f),4)),in=ss(.70f,.50f,n.y);V mata=mul(mixv(v(.011f,.026f,.009f),v(.040f,.060f,.020f),noise(v(q.x*.35f,1,q.z*.35f))),.55f+.9f*noise(v(q.x*.16f,q.y*.16f,q.z*.16f)));a.cor=mixv(mata,mul(c,.8f),in*.65f+.10f*ma);n=norm(add(n,mul(v(noise(v(q.x*.22f,1,q.z*.22f))-.5f,0,noise(v(q.x*.22f,7,q.z*.22f))-.5f),.40f*(1-in))));a.rug=1;V lz=luzes(a,n,d,q,g,1,v(0,0,0),2);lz=add(lz,mul(had(a.cor,SNC),SNI*.30f*cl(dot(n,SND)+.15f,0,1)*(1-DIA*.8f)));return nev_lago(lz,t,d);}
 if(q_==3){a=ml_material(&ARV,&PA,&h,q,d,t*PIX,0,v(0,0,0),&n);int fo=ml_folha(&ARV,&h);V o=mad(q,n,fo&&dot(n,SND)<0?-.01f:.01f);c=luzes(a,n,d,o,g,.75f,v(0,0,0),nivel==0);if(fo&&SNI>0)c=add(c,ml_passa(a,n,d,SND,mul(SNC,SNI*.25f*(1-DIA)),1));return c;}
 n=nrm(f_gente,q,fmaxf(.003f,t*PIX));V l=sub(ry(sub(q,PG),.20f),v(0,0,0));if(l.y>1.52f){a.cor=v(.040f,.024f,.016f);a.rug=.55f;if(l.z>.030f&&l.y<1.71f&&fabsf(l.x)<.07f)a.cor=v(.34f,.19f,.12f);}else if(l.y<.91f&&l.y>.6f&&fm_barra(v(fabsf(l.x),l.y,l.z),v(.232f,1.10f,-.01f),v(.215f,.86f,.05f),.049f,.040f)<.010f){a.cor=v(.34f,.19f,.12f);a.rug=.6f;}else if(l.y<.10f){a.cor=v(.10f,.09f,.085f);}else if(l.y<.93f)n=tc_veste(TC_JEANS,l,n,v(.045f,.055f,.080f),v(.17f,.18f,.20f),.0011f,t*PIX,&a);else n=tc_veste(TC_LA,l,n,v(.42f,.10f,.045f),v(.50f,.14f,.07f),.0030f,t*PIX,&a);
 c=luzes(a,n,d,mad(q,n,.012f),g,cl(.45f+.5f*l.y,.4f,1),v(0,0,0),1);return add(c,mul(SNC,SNI*.05f*lz_contorno(n,d,SND,2.5f)));}
// ================================================================ NO LUGAR DO SOL: órbitas em escala, 1 = 3,3 distâncias Terra-Sol
#define UA .30f
static Planeta PLT,PLM,PLJ;static const float ORB[5]={.387f*UA,.723f*UA,1*UA,1.524f*UA,5.203f*UA};static const float ANG[5]={2.4f,5.2f,-.95f,.55f,2.42f};static const float RPL[5]={.014f,.022f,.030f,.024f,.085f};static float ENG=1;
static V ppl(int i){float a=ANG[i]+S_*.16f/powf(ORB[i]/UA,1.5f)*.6f;return v(ORB[i]*cosf(a),0,ORB[i]*sinf(a));}
static V sist(V p,V d,float*tt){V c=mul(ce_via(d,PIX,.5f),.8f);float t=LONGE;
 for(int i=0;i<5;i++){if(ORB[i]-RPL[i]<RAD&&ENG>0&&i<4)continue;V q=ppl(i),s=norm(mul(q,-1));float t2=LONGE;if(i==2||i==3||i==4){Planeta*Z=i==2?&PLT:i==3?&PLM:&PLJ;pl_poe(Z,q,RPL[i],-50+S_*12,15);V k=pl_cena(Z,p,d,s,v(3.0f,2.5f,2.0f),PIX,c,&t2);if(t2<t||i==2)c=k;if(t2<t)t=t2;}else{float h=pl_bola(p,d,q,RPL[i],0);if(h>0&&h<t){t=h;V n=norm(sub(mad(p,d,h),q));c=mul(i?v(.85f,.72f,.48f):v(.45f,.40f,.36f),.03f+2.2f*cl(dot(n,s),0,1)*(.8f+.4f*noise(mul(n,5))));}}}
 CEN=v(0,0,0);float ts=LONGE;V e=gig(p,d,c,&ts);int pl=t<LONGE&&t<ts;if(!pl){c=e;}t=fminf(t,ts);*tt=t;
 if(fabsf(d.y)>1e-4f){float h=-p.y/d.y;if(h>0){V q=mad(p,d,h);float r=len(q),w=h*PIX/fabsf(d.y);if(h<t||r<RAD*1.03f)for(int i=0;i<5;i++){if(pl&&h>t)break;V o=ppl(i);float a=atan2f(q.z,q.x)-atan2f(o.z,o.x);a-=6.28318f*floorf(a/6.28318f);float lw=fmaxf(.0035f,w*.9f*sqrtf(fabsf(d.y))),l=expf(-p2((r-ORB[i])/lw))*(.20f+.80f*powf(a/6.28318f,2.0f));int den=ORB[i]<RAD;V k=i==2?v(.35f,.85f,2.0f):i==3?v(1.9f,.55f,.22f):v(.60f,.62f,.70f);c=add(c,mul(k,l*(den?(i==2||i==3?.85f:.28f):.75f)*(h>t&&!den?0:1)));}}}
 return c;}
// ================================================================ CORTE: metade da estrela retirada, camadas do miolo e onda de choque
static V CN;static float RN,RCH,CAM,BUR;
static V face(V q,float fp){float r=len(q);V a=mul(q,1/fmaxf(r,1e-4f));float t=S_*.12f;V c;
 if(r>CAM){float u=(r-CAM)/(1-CAM);V w=v(fbr(add(mul(q,2.3f),v(t,0,0)),3)-.5f,fbr(add(mul(q,2.3f),v(4,t,1)),3)-.5f,0);float d2,id,d=mt_celula(add(mul(q,3.3f),add(mul(w,3.2f),v(0,0,t))),&d2,&id);float f=fbr(add(mul(q,8),add(mul(w,8),v(0,t,0))),4),ce=ss(0,.45f,d2-d);float I=mx(.66f,.22f,ss(0,1,powf(u,.55f)))+.20f*ce*(.5f+id)+.55f*(f-.5f)+.22f*(mt_crista(add(mul(q,16),mul(w,12)),3)-.45f);c=rampa(cl(I,.06f,1.02f));c=mul(c,.50f+.25f*ss(0,.5f,u));if(r>.975f)c=add(c,mul(v(1.6f,.42f,.07f),ss(.975f,.995f,r)));}
 else{float x=r/CAM+.085f*(fbr(add(mul(q,5/CAM),v(0,t*2,0)),4)-.5f);static const float B[6]={0,.28f,.44f,.60f,.78f,1.01f};static const float C[5][3]={{1.5f,1.75f,2.5f},{.85f,.95f,2.3f},{2.0f,1.55f,1.05f},{2.1f,1.0f,.20f},{1.5f,.38f,.06f}};int k=0;while(k<4&&x>B[k+1])k++;float ed=fminf(x-B[k],B[k+1]-x),f=fbr(add(add(mul(q,5.5f/CAM),mul(a,-S_*.10f)),v(k*5.f,t*3,0)),4),fi=mt_crista(add(mul(q,7.5f/CAM),v(f*3.5f,k*3.f,t*2)),3);c=mul(v(C[k][0],C[k][1],C[k][2]),.03f+.62f*f*f*f*3.2f+.24f*fi*fi*fi);c=add(c,mul(v(1.5f,1.0f,.6f),.42f*expf(-ed/.010f)*(.15f+fi*fi)));}
 if(RCH>0){float on=RCH*(1+.16f*(fbr(add(mul(a,3.1f),v(0,0,S_*.10f)),3)-.5f)+.07f*(noise(add(mul(a,11),v(0,0,S_*.2f)))-.5f));float x=(r-on)/fmaxf(.014f,.034f*RCH);if(r<on){float k=r/on,m=mt_crista(add(mul(q,5.5f/fmaxf(RCH,.2f)),mul(a,1.5f)),4),m2=fbr(add(mul(q,15/fmaxf(RCH,.25f)),v(m*2,S_*.3f,0)),3);V h=mixv(v(.85f,1.25f,2.6f),v(2.5f,1.15f,.38f),ss(.25f,1,k+.4f*(m2-.5f)));c=mixv(c,mul(h,.05f+.80f*m*m*m2*1.9f),.93f);}c=add(c,mul(v(1.9f,2.2f,3.2f),expf(-x*x*2.6f)*1.0f));if(r>on)c=add(c,mul(v(1.3f,.75f,.55f),.55f*expf(-(r-on)/.05f)));}
 (void)fp;return c;}
static V corte(V p,V d,float*tt){V fundo=mul(ce_via(d,PIX,.5f),.8f);CEN=v(0,0,0);float t2,t0=pl_bola(p,d,v(0,0,0),1,&t2);V c=fundo;float tb=RN>0?pl_bola(p,d,v(0,0,0),RN,0):-1;
 if(t2<=0||t0<-1e8f||(t0==-1)){GAS=.55f;float q=LONGE;c=gig(p,d,fundo,&q);*tt=LONGE;return c;}
 float t=fmaxf(t0,0);V h=mad(p,d,t);if(dot(h,CN)<0){float mu=-dot(norm(h),d);*tt=t;return cor_gig(norm(h),mu,t*PIX/fmaxf(mu,.15f));}
 float dn=dot(d,CN),tp=dn<-1e-5f?-dot(p,CN)/dn:-1;if(tb>0&&(tp<0||tb<tp+RN)){V n=norm(mad(p,d,tb));float mu=cl(-dot(n,d),0,1),f=fbr(add(mul(n,4),v(0,S_*.3f,0)),4),g=mt_crista(add(mul(n,7),v(f*2,0,S_*.2f)),3);*tt=tb;V k=mixv(v(.55f,.66f,.90f),v(3.4f,3.7f,4.8f),BUR);return add(mul(k,(.25f+.6f*g+.5f*f)*(.35f+.65f*mu)),mul(v(1.6f,1.2f,1.8f),powf(1-mu,2.5f)*(.5f+BUR)));}
 if(tp>t){V q=mad(p,d,tp);if(dot(q,q)<1){*tt=tp;return face(q,tp*PIX);}}
 GAS=.55f;float q=LONGE;V o=mad(p,d,t2+.001f);(void)o;*tt=LONGE;return add(fundo,mul(v(.5f,.07f,.01f),.10f));(void)q;}
// ================================================================ GLOBO: a Terra à noite com os neutrinos passando por dentro
static Planeta PT;static V globo(V p,V d,float*tt){V c=mul(ce_via(d,PIX,.55f),1);c=pl_cena(&PT,p,d,SOL,LUZ,PIX,c,tt);if(*tt<LONGE*.5f){V n=norm(mad(p,d,*tt));float no=ss(.02f,-.14f,dot(n,SOL)),a,b,l;if(no>0){pl_uv(&PT,n,0,&a,&b,&l);V k=tx_le(&PT.noite,a,cl(b,.001f,.999f),.3f,1);float y=.3f*k.x+.59f*k.y+.11f*k.z,f=noise(mul(n,420));c=add(c,mul(v(3.4f,1.75f,.62f),no*ss(.010f,.16f,y)*(.35f+1.2f*f)*fmaxf(-dot(n,d),0)));c=add(c,mul(add(mul(k,.10f),v(.0030f,.0050f,.0105f)),no));}}return c;}
// ================================================================ TANQUE: parede com milhares de bulbos dourados, água e o anel de luz azul
#define TR 17.f
#define TC_ .86f
static V AV[4],AD[4];static float AF[4],ALAR;static int NAN_=0;
static V amb_tq(V d){float y=d.y;V c=mixv(v(.030f,.024f,.020f),v(.55f,.42f,.26f),ss(-.2f,.95f,y));return add(c,mul(v(3.2f,2.5f,1.6f),ss(.80f,.97f,y)*.8f));}
static V bulbo(V q,V n,V nw,V d,V cen,float rg){V r=norm(mad(d,n,-2*dot(d,n)));float mu=cl(-dot(n,d),0,1),ce=cl(dot(n,nw),0,1);V ouro=mixv(v(.85f,.46f,.12f),v(1.0f,.72f,.34f),ce);V c=had(ouro,mul(amb_tq(r),.95f));c=add(c,mul(v(.060f,.034f,.012f),.8f+ce));float an=ss(.80f,.90f,ce)*ss(.99f,.95f,ce);c=mul(c,1-.55f*an);c=add(c,mul(v(.9f,.95f,1),.10f*powf(1-mu,4)));c=add(c,mul(v(4,3.4f,2.6f),.30f*powf(cl(dot(r,norm(v(.3f,.9f,.2f))),0,1),60)));
 float L_=0;for(int k=0;k<NAN_;k++){V u=norm(sub(cen,AV[k]));float a=acosf(cl(dot(u,AD[k]),-1,1)),x=(a-.733f)/.060f;L_+=AF[k]*(expf(-x*x)*(.45f+.75f*rg)+.05f*(rg>.86f)*ss(1.6f,.3f,a));}L_+=ALAR*(rg>.45f?1:0)*(.5f+rg)*.5f;c=add(c,mul(v(.45f,1.55f,4.6f),L_*(.35f+.9f*ce)));(void)q;return c;}
static V tanque(V p,V d,float*tt,int niv){float A=d.x*d.x+d.z*d.z,B=p.x*d.x+p.z*d.z,C=p.x*p.x+p.z*p.z-TR*TR;float tw=(-B+sqrtf(fmaxf(B*B-A*C,0)))/fmaxf(A,1e-6f);float yb=-9.03f,yt=19.78f,ty=d.y>0?(yt-p.y)/d.y:d.y<0?(yb-p.y)/d.y:1e9f;float ag=d.y<0&&!niv?-p.y/d.y:-1;
 if(ag>0&&ag<tw){V q=mad(p,d,ag);float e=fmaxf(.02f,ag*PIX);
  #define OT(x,z) ((noise(v((x)*.9f+S_*.3f,(z)*.9f,S_*.25f))-.5f)*.030f+(noise(v((x)*3.1f,(z)*3.1f-S_*.5f,S_*.4f))-.5f)*.006f)
  float h=OT(q.x,q.z);V n=norm(v(-(OT(q.x+e,q.z)-h)/e*.55f,1,-(OT(q.x,q.z+e)-h)/e*.55f)),r=norm(mad(d,n,-2*dot(d,n))),f;if(r.y<.01f)r.y=.01f;float z2,F_=mt_fresnel_agua(-dot(d,n),1.33f);V c=mul(tanque(mad(q,v(0,1,0),.005f),r,&z2,1),F_);if(mt_refrata(d,n,1/1.33f,&f)){V s=tanque(mad(q,v(0,1,0),-.005f),f,&z2,1);c=add(c,mul(had(add(mul(s,.9f),v(.002f,.010f,.020f)),mt_absorve(v(.085f,.030f,.020f),z2)),1-F_));}*tt=ag;return c;}
 if(ty<tw){V q=mad(p,d,ty),nw=v(0,d.y>0?-1:1,0);*tt=ty;int i0=(int)floorf(q.x/TC_),j0=(int)floorf(q.z/TC_);float m=1e9f;V cc=v(0,0,0);float rg=0;for(int a=-1;a<=1;a++)for(int b=-1;b<=1;b++){V c=v((i0+a+.5f)*TC_,d.y>0?yt:yb,(j0+b+.5f)*TC_);if(c.x*c.x+c.z*c.z>p2(TR-.4f))continue;float h=pl_bola(p,d,c,.325f,0);if(h>0&&h<m){m=h;cc=c;rg=h01(i0+a,j0+b,5);}}
  if(m<1e8f){V h=mad(p,d,m);*tt=m;return bulbo(h,norm(sub(h,cc)),nw,d,cc,rg);}return mul(v(.020f,.017f,.015f),d.y>0?1.5f:1);}
 V q=mad(p,d,tw);int nc=(int)(2*PI*TR/TC_);float da=2*PI/nc,th=atan2f(q.z,q.x);int i0=(int)floorf(th/da),j0=(int)floorf(q.y/TC_);float m=1e9f,rg=0;V cc=v(0,0,0);for(int a=-1;a<=1;a++)for(int b=-2;b<=2;b++){float t=(i0+a+.5f)*da;V c=v(TR*cosf(t),(j0+b+.5f)*TC_,TR*sinf(t));float h=pl_bola(p,d,c,.325f,0);if(h>0&&h<m&&h<tw+.01f){m=h;cc=c;int I=((i0+a)%nc+nc)%nc;rg=h01(I,j0+b,9);}}
 if(m<1e8f){V h=mad(p,d,m);*tt=m;return bulbo(h,norm(sub(h,cc)),norm(v(-cc.x,0,-cc.z)),d,cc,rg);}
 *tt=tw;float fu=th/da-i0,fv=q.y/TC_-j0;int ps=((i0%3)+3)%3==0,pj=((j0%3)+3)%3==0;float l=(ps?ss(.05f,.02f,fu):0)+(pj?ss(.05f,.02f,fv):0);float ao=ss(.28f,.62f,sqrtf(p2(fu-.5f)+p2(fv-.5f)));V c=mul(v(.050f,.041f,.034f),(.25f+.75f*ao)*(.6f+.6f*fbm(v(q.x,q.y*1.3f,q.z),3))*(.55f+.55f*ss(-9,18,q.y)));c=add(c,mul(v(.10f,.085f,.07f),l));float L_=0;for(int k=0;k<NAN_;k++){float a=acosf(cl(dot(norm(sub(q,AV[k])),AD[k]),-1,1)),x=(a-.733f)/.06f;L_+=AF[k]*expf(-x*x);}return add(c,mul(v(.03f,.11f,.30f),L_+ALAR*.4f));}
// ================================================================ RÉGUA: a estrela em cima, a Terra embaixo, 1 = 50 anos-luz
static float ZON,LUZR,REG;static const V EP={0,6,0},ET={0,-6,0};
static V regua(V p,V d,float*tt){V c=mul(ce_via(d,PIX,.55f),.75f);float t=LONGE;CEN=EP;c=gig(p,d,c,&t);pl_poe(&PT,ET,.46f,-50+S_*6,23.4f);c=pl_cena(&PT,p,d,norm(v(-.38f,.35f,-.86f)),v(3.0f,2.9f,2.7f),PIX,c,&t);*tt=t;
 if(ZON>0){float t2,a=pl_bola(p,d,EP,1.0f*ZON+.001f,&t2);for(int k=0;k<2;k++){float h=k?a:t2;if(a<-.5f&&a==-1)break;if(h<=0||h>t)continue;V q=mad(p,d,h),n=mul(sub(q,EP),1/ZON);float f=powf(cl(1-fabsf(dot(n,d)),0,1),2.2f);float la=asinf(cl(n.y,-1,1))*12/PI,lo=atan2f(n.x,n.z)*12/PI,g=fmaxf(ss(.045f,.0f,fabsf(la-floorf(la+.5f))),ss(.045f,0,fabsf(lo-floorf(lo+.5f))));c=add(mul(c,1-.18f*f),mul(v(2.4f,.16f,.07f),(.05f+.65f*f+.20f*g)*ZON));}}
 if(LUZR>0){float t2,a=pl_bola(p,d,EP,LUZR,&t2);if(!(a==-1&&t2<=0)||1){V o=sub(p,EP);float b=-dot(o,d),m=sqrtf(fmaxf(dot(o,o)-b*b,0));if(m<LUZR&&b+sqrtf(p2(LUZR)-m*m)>0){for(int k=0;k<2;k++){float h=b+(k?1:-1)*sqrtf(p2(LUZR)-m*m);if(h<=0||h>t)continue;V q=mad(p,d,h),n=mul(sub(q,EP),1/LUZR);float f=powf(cl(1-fabsf(dot(n,d)),0,1),3.2f),w=fbr(mul(n,7),3),g=mt_crista(add(mul(n,15),v(w*2,S_*.2f,0)),2);c=add(c,mul(v(2.3f,1.55f,.80f),(.004f+1.0f*f*f)*(.25f+1.0f*g*g)));}}}}
 return c;}
// ================================================================ PLANOS
static CeNeb NB;static float ROTX[6][3];static int NROT;static void rot(V q){ROTX[NROT][0]=ROTX[NROT][1]=-999;float X,Y,z;if(proj(q,&X,&Y,&z)){ROTX[NROT][0]=X;ROTX[NROT][1]=Y;}NROT++;}
static void ceu_br(float az,float alt,float giro){ce_vira(84.0f,-1.0f,v(sinf(az)*cosf(alt),sinf(alt),cosf(az)*cosf(alt)),giro);SND=ce_dir(88.79f,7.41f);}
static void prepara(void){float e=PR;EST=1;FOCO=0;ABERT=0;CG=MT_COR_NEUTRA;CG.vinheta=.14f;CEN=v(0,0,0);RAD=1;BRK=0;GAS=1;AQ=1;RE=1;QUE=0;IDADE=0;BF=1;LIN=0;TEMA=GENTE=0;DIA=ENTARD=SNI=LUAF=0;SNC=v(1,.95f,.90f);VEN=1;RCH=0;RN=0;CAM=.30f;BUR=0;ZON=LUZR=REG=0;NROT=0;NAN_=0;ALAR=0;ENG=1;CN=norm(v(.30f,.22f,-.93f));LUZ=v(3.1f,3.0f,2.85f);
 switch(MODE){
 case 0:{float tb=.95f;FAM=TS<tb?ESTR:EXPL;BRK=.62f*ss(-.45f,tb*1.05f,TS);if(FAM==EXPL){float a=TS-tb;RE=1.02f+1.55f*powf(a,.62f);QUE=.02f+.75f*expf(-a*4.5f);IDADE=a;}Cam c=cm_revela(v(1.25f,.35f,-2.35f),v(-.05f,.04f,0),48,v(.5f,.15f,-6.4f),e);usa(c);CG=MT_COR_QUENTE;CG.vinheta=.14f;CG.expo=.92f;EST=.35f;break;}
 case 1:{FAM=LAGO;DIA=1;SNI=ss(.05f,.7f,TS)*1.0f;TEMA=1;ceu_br(-.03f,.50f,172);Cam c=cm_faz(v(mx(1.6f,.4f,e),1.75f+hper(1,-1),mx(-2.0f,-.6f,e)),v(.1f,mx(4.6f,5.1f,e),10),62);usa(c);EST=0;break;}
 case 2:{FAM=ORION;LIN=ss(.15f,1.3f,TS);BF=1.6f;ce_vira(84,-.5f,v(0,0,1),172);Cam c=cm_faz(v(0,0,0),v(mx(.05f,-.02f,e),mx(-.05f,-.10f,e),1),mx(42,36,e));usa(c);CG=MT_COR_FRIA;EST=2.4f;rot(mul(ce_dir(88.79f,7.41f),900));rot(mul(ce_dir(84.05f,-1.2f),900));break;}
 case 3:{FAM=LAGO;GENTE=1;PG=v(-.95f,hper(-.95f,6.6f),6.6f);BF=1.5f;ceu_br(.02f,.56f,172);LIN=.5f*ss(.2f,1.2f,TS);Cam c=cm_grua(v(mx(.95f,.35f,e),hper(.6f,1)+.95f,mx(.6f,1.2f,e)),v(.1f,5.3f,11),64,.75f,e);usa(c);CG=MT_COR_FRIA;CG.expo=1.9f;EST=1.0f;break;}
 case 4:{FAM=SIST;RAD=mx(.0155f,3.55f*UA,ss(XT-.9f,XT+1.0f,TS));GAS=.8f*ss(.03f,.5f,RAD);AQ=1;float a=mx(-.5f,.15f,e);Cam c=cm_faz(v(mx(1.5f,3.9f,cm_suave(e))*sinf(a),mx(1.05f,2.9f,cm_suave(e)),-mx(1.5f,3.9f,cm_suave(e))*cosf(a)),v(0,mx(0,-.06f,e),0),50);usa(c);EST=.6f;CG=MT_COR_QUENTE;CG.vinheta=.14f;rot(ppl(2));rot(ppl(3));rot(ppl(4));break;}
 case 5:{FAM=ESTR;float a=mx(-.75f,-.25f,e);Cam c=cm_faz(v(1.95f*sinf(a),mx(.55f,.35f,e),-1.95f*cosf(a)),v(mx(.62f,.45f,e),mx(.42f,.30f,e),0),50);usa(c);EST=.3f;CG=MT_COR_QUENTE;CG.vinheta=.14f;break;}
 case 6:{FAM=CORTE;CAM=.34f;float tc=XT+.05f,k=ss(tc,tc+.34f,TS);RN=mx(.100f,.024f,k*k);BUR=k;CAM=.34f*mx(1,.94f,k);Cam c=cm_aproxima(v(.95f,.72f,-2.55f),v(0,0,0),44,.60f,ss(0,.72f,e)*.95f+.05f*e);usa(c);EST=.3f;CG=MT_COR_QUENTE;CG.vinheta=.14f;CG.expo=.9f;break;}
 case 7:{FAM=CORTE;RN=.024f;BUR=1;RCH=.03f+.50f*powf(cl((TS-XT)/(DUR-XT),0,1),.75f);if(TS<XT)RCH=0;Cam c=cm_revela(v(.38f,.30f,-1.05f),v(0,0,0),46,v(.10f,.45f,-2.25f),e);usa(c);EST=.3f;CG=MT_COR_NEUTRA;CG.expo=.88f;break;}
 case 8:{FAM=ESTR;Cam c=cm_orbita(v(0,0,0),mx(4.1f,3.7f,e),.35f,20,38,46,e);usa(c);EST=.6f;CG=MT_COR_QUENTE;CG.vinheta=.14f;break;}
 case 9:{FAM=CORTE;RN=.016f;BUR=1;RCH=mx(.50f,.985f,cl(e,0,1));Cam c=cm_orbita(v(0,0,0),mx(3.5f,3.9f,e),mx(.9f,.5f,e),-22,8,46,e);usa(c);EST=.3f;CG=MT_COR_NEUTRA;CG.expo=.86f;break;}
 case 10:{FAM=GLOBO;SOL=norm(v(.90f,.16f,.45f));pl_poe(&PT,v(0,0,0),1,mx(-46,-38,e),8);ce_vira(86.5f,2,v(.02f,.62f,1),172);BF=2.2f;Cam c=cm_faz(v(mx(-.35f,.15f,e),-.95f,mx(-4.2f,-3.6f,e)),v(0,mx(.62f,.50f,e),0),50);usa(c);EST=.9f;CG=MT_COR_FRIA;CG.expo=1.1f;break;}
 case 11:{FAM=ESTR;Cam c=cm_orbita(v(0,0,0),mx(3.6f,5.6f,cm_suave(e)),-.25f,-35,-8,48,e);usa(c);EST=.5f;CG=MT_COR_FRIA;CG.vinheta=.14f;break;}
 case 12:{FAM=GLOBO;SOL=norm(v(.95f,-.05f,.25f));pl_poe(&PT,v(0,0,0),1,mx(-46,-38,e),8);ce_vira(86.5f,2,v(-.30f,.60f,1),172);BF=1.3f;Cam c=cm_orbita(v(0,0,0),mx(3.7f,3.2f,e),-.9f,-12,14,50,e);usa(c);EST=.7f;CG=MT_COR_FRIA;CG.expo=1.05f;break;}
 case 13:{FAM=LAGO;GENTE=1;PG=v(.05f,hper(.05f,6.2f),6.2f);BF=1.5f;ceu_br(.02f,.60f,172);RD=SND;SND=norm(v(-.62f,.60f,-.50f));SNC=v(.45f,.85f,1.45f);SNI=.34f;Cam c=cm_orbita(v(.05f,PG.y+1.12f,6.2f),mx(4.3f,3.3f,e),.20f,-24,6,48,e);usa(c);CG=MT_COR_FRIA;CG.expo=1.5f;EST=1;break;}
 case 14:{FAM=TANQUE;float tA[3]={.55f,1.75f,2.75f};NAN_=3;static const V D_[3]={{.10f,.06f,1},{-.22f,.10f,1},{.16f,.12f,1}};for(int k=0;k<3;k++){static const V A_[3]={{-2.5f,4.5f,6.5f},{3.5f,7.5f,8.5f},{.0f,5.5f,4.0f}};AV[k]=A_[k];AD[k]=norm(D_[k]);float x=TS-tA[k];AF[k]=x>0?ss(0,.10f,x)*expf(-x*.75f)*1.6f:0;}ALAR=ss(XT-.05f,XT+.35f,TS)*.85f;Cam c=cm_faz(v(mx(-4.5f,-1.0f,e),mx(5.2f,2.6f,e),mx(-13.5f,-10.0f,e)),v(mx(1.5f,.3f,e),mx(2.2f,3.6f,e),8),66);usa(c);EST=0;CG=MT_COR_QUENTE;CG.vinheta=.16f;CG.expo=1.0f;break;}
 case 15:{FAM=LAGO;GENTE=1;PG=v(-.75f,hper(-.75f,7.0f),7.0f);SNI=1.15f*ss(XT-.1f,XT+.9f,TS);BF=1.5f;ceu_br(.02f,.52f,172);Cam c=cm_aproxima(v(1.35f,hper(1.3f,-1)+1.55f,-1.4f),v(.0f,3.3f,9),60,.16f,e);usa(c);CG=MT_COR_FRIA;CG.expo=mx(1.5f,1.0f,SNI);EST=1.1f*(1-.55f*SNI);break;}
 case 16:{FAM=EXPL;RE=mx(2.3f,3.4f,e);QUE=.02f;IDADE=3+TS;Cam c=cm_orbita(v(0,0,0),mx(5.6f,7.4f,cm_suave(e)),.7f,10,34,54,e);usa(c);EST=.8f;CG=MT_COR_NEUTRA;CG.expo=.95f;break;}
 case 17:{FAM=LAGO;SNI=1.25f;TEMA=1;ceu_br(-.02f,.46f,172);Cam c=cm_lateral(v(.2f,hper(.2f,9.0f)+1.15f,8.2f),v(.0f,2.3f,20),62,2.2f,e);usa(c);CG=MT_COR_FRIA;CG.expo=.95f;EST=.45f;break;}
 case 18:{FAM=LAGO;GENTE=1;PG=v(.75f,hper(.75f,3.6f),3.6f);SNI=1.45f;TEMA=1;ceu_br(-.25f,.50f,172);Cam c=cm_orbita(v(-.1f,hper(0,1)+.5f,2.4f),mx(6.4f,5.4f,e),mx(5.2f,4.0f,e),14,-10,54,e);usa(c);CG=MT_COR_FRIA;CG.expo=1.15f;EST=0;break;}
 case 19:{FAM=LAGO;DIA=1;SNI=1;ceu_br(.03f,.44f,172);Cam c=cm_inclina(v(mx(-1.2f,-.2f,e),hper(-.5f,8)+1.3f,7.4f),v(0,1.2f,18),v(.1f,5.9f,18),62,ss(0,.75f,e));usa(c);EST=0;break;}
 case 20:{FAM=GLOBO;SOL=norm(v(-.75f,.30f,-.58f));pl_poe(&PT,v(0,0,0),1,mx(-60,-52,e),15);ce_vira(88.8f,7.4f,v(.09f,.47f,1),172);BF=.2f;SNI=1;SND=ce_dir(88.79f,7.41f);Cam c=cm_faz(v(mx(-.5f,-.1f,e),.2f,mx(-3.5f,-3.9f,e)),v(.05f,mx(.38f,.48f,e),0),52);usa(c);EST=.3f;CG=MT_COR_NEUTRA;break;}
 case 21:{FAM=REGUA;RAD=.20f;GAS=.8f;float k=ss(.22f,.85f,e);ZON=ss(.05f,.8f,TS);REG=ss(.25f,.80f,e);Cam c=cm_faz(v(mx(1.2f,3.2f,k),mx(6.6f,.2f,k),mx(-4.6f,-20.5f,k)),v(0,mx(5.9f,.10f,k),0),42);usa(c);EST=.6f;CG=MT_COR_NEUTRA;CG.vinheta=.14f;rot(v(0,7.0f,0));rot(v(0,0,0));rot(ET);break;}
 case 22:{FAM=REGUA;RAD=.20f;GAS=.8f;REG=.35f;LUZR=mx(.9f,9.4f,cl((TS-.2f)/(DUR-.1f),0,1));Cam c=cm_faz(v(mx(3.2f,-2.4f,e),mx(-6.2f,-5.6f,e),mx(-20.0f,-16.5f,e)),v(0,mx(.1f,-1.0f,e),0),42);usa(c);EST=.6f;CG=MT_COR_QUENTE;CG.vinheta=.14f;rot(ET);rot(v(0,6-LUZR,0));break;}
 case 23:{FAM=LAGO;TEMA=1;BF=1.5f;ceu_br(mx(-.55f,.50f,e),mx(.42f,.62f,e),mx(125,215,e));Cam c=cm_faz(v(1.2f,hper(1.2f,-3)+1.2f,mx(-3.2f,-2.6f,e)),v(-.3f,4.7f,9),64);usa(c);CG=MT_COR_FRIA;CG.expo=2.0f;EST=1.1f;break;}
 case 24:{FAM=ORION;float k=ss(.4f,XT+.5f,TS);BF=mx(7,0,k);LIN=.9f;ce_vira(84,-.5f,v(0,0,1),172);Cam c=cm_faz(v(0,0,0),v(mx(-.04f,.03f,e),mx(-.10f,-.05f,e),1),mx(35,41,e));usa(c);CG=MT_COR_FRIA;EST=2.4f;rot(mul(ce_dir(88.79f,7.41f),900));break;}
 case 25:{FAM=NEBU;Cam c=cm_faz(v(mx(-1.3f,1.1f,e),mx(-.3f,.4f,e),-mx(11.0f,8.6f,cm_suave(e))),v(mx(-.25f,.1f,e),.05f,0),50);usa(c);EST=0;CG.vinheta=.1f;break;}
 case 26:{FAM=LAGO;ENTARD=.42f;SNI=1.15f;TEMA=1;ceu_br(-.13f,.50f,172);LUAF=1;LUD=norm(v(.17f,.60f,1));pl_poe(&PLU,mul(LUD,100),2.0f,0,0);Cam c=cm_lateral(v(-.4f,hper(-.4f,9)+1.3f,7.2f),v(.1f,3.5f,18),62,-1.9f,e);usa(c);CG=MT_COR_QUENTE;CG.vinheta=.14f;CG.expo=1.05f;EST=.18f;break;}
 case 27:{FAM=LAGO;GENTE=1;PG=v(.0f,hper(0,8.6f),8.6f);SNI=1.1f;ceu_br(.0f,.50f,172);TEMA=1;Cam c=cm_revela(v(.45f,PG.y+1.6f,5.6f),v(.0f,3.1f,14),58,v(.9f,PG.y+2.2f,-1.5f),e);usa(c);CG=MT_COR_FRIA;CG.expo=1.05f;EST=.5f;break;}
 }
 if(IB>=0)CE_C[IB]=mul(CB,MODE==24?fminf(BF,1):SNI>.02f?0:1);}
static V cena(V p,V d,float*tt){*tt=LONGE;switch(FAM){
 case ESTR:return gig(p,d,ce_via(d,PIX,.6f),tt);case EXPL:return ce_via(d,PIX,.6f);case ORION:return ce_via(d,PIX,1.5f);case LAGO:return lago_(p,d,tt,0);case SIST:return sist(p,d,tt);case CORTE:return corte(p,d,tt);case GLOBO:return globo(p,d,tt);case TANQUE:return tanque(p,d,tt,0);case REGUA:return regua(p,d,tt);
 case NEBU:return add(ce_neb(&NB,p,d,PIX,.12f,.62f),v(.0006f,.0007f,.001f));}return v(0,0,0);}
static void estrela_nova(V dir,float I,float r0){float X,Y,z;if(!proj(mad(P,dir,900),&X,&Y,&z))return;int ok=0;for(int b=-2;b<=2;b++)for(int a=-2;a<=2;a++){int i=X+a*2*K,j=Y+b*2*K;if(i<0||j<0||i>=W||j>=H)continue;ok+=zb[(size_t)j*W+i]>LONGE*.5f;}float vi=ok/25.f;if(X<-200||Y<-200||X>W+200||Y>H+200)return;if(X<0||Y<0||X>=W||Y>=H)vi=1;if(vi<=0)return;I*=vi;V c=SNC;brilho(X,Y,r0*K,mul(c,9*I));brilho(X,Y,r0*3.2f*K,mul(c,1.3f*I));brilho(X,Y,r0*9*K,mul(c,.16f*I));
 int L_=(int)(r0*13*K);for(int j=-L_;j<=L_;j++)for(int i=-L_;i<=L_;i++){int x=X+i,y=Y+j;if(x<0||y<0||x>=W||y>=H)continue;float dx=(x+.5f-X)/K,dy=(y+.5f-Y)/K,ra=0;for(int k=0;k<4;k++){float a=.30f+k*.7854f,pe=fabsf(-sinf(a)*dx+cosf(a)*dy),al=fabsf(cosf(a)*dx+sinf(a)*dy),w=1.1f+al*.004f;ra+=(k&1?.30f:1)*expf(-pe*pe/(w*w))*expf(-al/(r0*(k&1?1.6f:3.0f)));}if(ra<.002f)continue;float*o=im+((size_t)y*W+x)*3;o[0]+=c.x*ra*1.5f*I;o[1]+=c.y*ra*1.5f*I;o[2]+=c.z*ra*1.5f*I;}}
static int tem(const int*m,int n,float S[][4],int ns,int f0,int f1){for(int i=0;i<ns;i++)if(S[i][1]*30>=f0-1&&S[i][0]*30<=f1+1)for(int k=0;k<n;k++)if((int)S[i][2]==m[k])return 1;return 0;}
#define TEM(...) tem((int[]){__VA_ARGS__},sizeof((int[]){__VA_ARGS__})/sizeof(int),S,ns,f0,f1)
int main(int ac,char**av){(void)ac;W=atoi(av[1]);H=atoi(av[2]);int f0=atoi(av[3]),f1=atoi(av[4]),stp=atoi(av[5]);K=W/1080.f;int so=getenv("ROT")!=0;
 static float S[64][4];int ns=0;{FILE*g=fopen(av[6],"r");char ln[512];while(fgets(ln,512,g)){if(ln[0]!='#'&&sscanf(ln,"%f %f %f %f",&S[ns][0],&S[ns][1],&S[ns][2],&S[ns][3])==4)ns++;}fclose(g);}
 tx_prepara();ce_abre();acha_b();int lag=TEM(1,3,13,15,17,18,19,23,26,27);if(lag)grades();
 if(!so){if(TEM(10,12,20,21,22))PT=pl_abre(PL_TERRA);if(TEM(4)){PLT=pl_abre(PL_TERRA);PLM=pl_abre(PL_MARTE);PLJ=pl_abre(PL_JUPITER);}if(TEM(26))PLU=pl_abre(PL_LUA);if(TEM(25))NB=ce_nebulosa("caranguejo",v(0,0,0),v(0,0,-1),7.6f,.45f);
  if(lag){TG=tx_abre("grama",2,.05f);TS_=tx_abre("seixos",2.15f,.05f);TM=tx_abre("serra",50,3);if(TEM(1,19))tx_img(&TDIA,TX_PASTA"ceu_nuvens_volta.ppm");if(TEM(26))tx_img(&TTAR,TX_PASTA"ceu_tarde_volta.ppm");if(TEM(1,17,18,23,26,27)){ml_abre(&ARV,"arvore");if(getenv("CONTA"))fprintf(stderr,"arvore %.1f %.1f %.1f .. %.1f %.1f %.1f\n",ARV.mn.x,ARV.mn.y,ARV.mn.z,ARV.mx.x,ARV.mx.y,ARV.mx.z);}}}
 if(lag)PA=ml_pos(v(-4.6f,hper(-4.6f,9.2f)-.08f,9.2f),35,v(0,1,0),1);
 size_t N=(size_t)W*H;im=malloc(N*12);zb=malloc(N*4);float*im2=malloc(N*12),*z2=malloc(N*4);unsigned char*o=malloc(N*3);int w=W/2,h=H/2;float*vp=malloc((size_t)w*h*12),*vt=malloc((size_t)w*h*12),*tm=malloc((size_t)w*h*12);
 for(int fr=f0;fr<f1;fr+=stp){double t0_=omp_get_wtime();float s0=fr/30.f;int k=0;while(k<ns-1&&s0>=S[k+1][0]-1e-4f)k++;MODE=(int)S[k][2];DUR=S[k][1]-S[k][0];XT=S[k][3];
  if(MODE==18&&lag)PA=ml_pos(v(-2.6f,hper(-2.6f,5.2f)-.08f,5.2f),35,v(0,1,0),3.1f);else if(lag)PA=ml_pos(MODE==27?v(-5.2f,hper(-5.2f,10.5f)-.08f,10.5f):MODE==23?v(-3.6f,hper(-3.6f,7.5f)-.08f,7.5f):v(-3.1f,hper(-3.1f,10.2f)-.08f,10.2f),35,v(0,1,0),3.6f);
  NtCam K3[3];for(int q=2;q>=0;q--){S_=s0+(q==1?-1:q==2?1:0)/60.f;TS=S_-S[k][0];PR=cl(TS/DUR,-.02f,1.02f);if(!q)PR=cl(PR,0,1);prepara();K3[q]=nt_cam(P,F,R,U,px);}
  if(so){if(NROT){printf("%d",fr);for(int i=0;i<NROT;i++)printf(" %.1f %.1f",ROTX[i][0],ROTX[i][1]);printf("\n");}continue;}
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){float t;V c=cena(P,RAIO(x+.5f,y+.5f),&t);size_t i=(size_t)y*W+x;im[i*3]=c.x;im[i*3+1]=c.y;im[i*3+2]=c.z;zb[i]=t*dot(RAIO(x+.5f,y+.5f),F);}
  int liso=FAM==EXPL||FAM==ORION||FAM==NEBU;
  if(!liso&&!getenv("RAPIDO")){memcpy(im2,im,N*12);memcpy(z2,zb,N*4);
   #pragma omp parallel for schedule(dynamic,4)
   for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){size_t i=(size_t)y*W+x;int q=nt_borda(im2,z2,W,H,x,y);if(q>3&&FAM==SIST)q=3;if(!q)continue;
    #define TT(c) mul(c,1/(1+fmaxf((c).x,fmaxf((c).y,(c).z))))
    V m=v(im2[i*3],im2[i*3+1],im2[i*3+2]);m=TT(m);for(int j=0;j<q;j++){float t;V c=cena(P,RAIO(x+nt_sx(j),y+nt_sy(j)),&t);m=add(m,TT(c));}m=mul(m,1.f/(q+1));m=mul(m,1/(1-fminf(fmaxf(m.x,fmaxf(m.y,m.z)),.98f)));im[i*3]=m.x;im[i*3+1]=m.y;im[i*3+2]=m.z;}}
  if(EST>0)ce_estrelas(im,zb,W,H,F,R,U,px,LONGE*.5f,EST*(FAM==LAGO?.75f:.5f),FAM==LAGO?7.2f:8.5f,FAM==LAGO?S_:0);
  if(MODE==23){for(int j=1;j<=26;j++){float e=PR-j*.0045f;ceu_br(mx(-.55f,.50f,e),mx(.42f,.62f,e),mx(125,215,e));ce_estrelas(im,zb,W,H,F,R,U,px,LONGE*.5f,EST*.42f*(1-j/27.f),6.2f,0);}ceu_br(mx(-.55f,.50f,PR),mx(.42f,.62f,PR),mx(125,215,PR));}
  if(FAM==ORION||(FAM==LAGO&&EST>.9f)||(FAM==GLOBO&&BF>1))orion(FAM==ORION?1:FAM==LAGO?.55f*(SNI>.05f?0:1):.7f);
  if(FAM==EXPL){
   #pragma omp parallel for schedule(dynamic,4)
   for(int y=0;y<h;y++)for(int x=0;x<w;x++){float T;V d=RAIO(x*2+1,y*2+1);V c=vol_expl(P,d,h01(x,y,fr),&T);size_t i=((size_t)y*w+x)*3;vp[i]=c.x;vp[i+1]=c.y;vp[i+2]=c.z;vt[i]=vt[i+1]=vt[i+2]=T;}
   mt_borra(vp,tm,w,h,K*.75f);mt_borra(vt,tm,w,h,K*.75f);
   #define BLN(a) (((a)[((size_t)j*w+i)*3+c]*(1-gx_)+(a)[((size_t)j*w+i+1)*3+c]*gx_)*(1-gy_)+((a)[((size_t)(j+1)*w+i)*3+c]*(1-gx_)+(a)[((size_t)(j+1)*w+i+1)*3+c]*gx_)*gy_)
   #pragma omp parallel for
   for(int y=0;y<H;y++)for(int x=0;x<W;x++){float gx_=cl((x+.5f)*.5f-.5f,0,w-1.001f),gy_=cl((y+.5f)*.5f-.5f,0,h-1.001f);int i=gx_,j=gy_;gx_-=i;gy_-=j;for(int c=0;c<3;c++){float*u=&im[((size_t)y*W+x)*3+c];*u=*u*BLN(vt)+BLN(vp);}}}
  float X,Y,z;
  if(FAM==EXPL&&proj(v(0,0,0),&X,&Y,&z)){float f=MODE==0?expf(-IDADE*4.5f):.04f;brilho(X,Y,(60+190*f)*K,mul(v(1.9f,2.0f,2.5f),.05f+.9f*f));if(MODE==0)for(int i=0;i<700;i++){V u=dir_(i,71);float r=RE*(1.0f+.85f*h01(i,4,71)*ss(0,.5f,IDADE));risca(mul(u,r*.86f),mul(u,r),.006f,mul(v(3.2f,1.8f,.9f),.6f*h01(i,5,71)*ss(0,.25f,IDADE)));}}
  if(MODE==4&&RAD<.25f&&proj(v(0,0,0),&X,&Y,&z))brilho(X,Y,(16+60*RAD)*K,mul(v(3.4f,2.6f,1.5f),ss(.25f,.02f,RAD)));
  if(MODE==6){float tc=XT+.05f,k2=ss(tc-.5f,tc+.1f,TS)*ss(tc+.9f,tc+.35f,TS);if(k2>0)for(int i=0;i<520;i++){V u=dir_(i,61);if(dot(u,CN)<.03f)continue;float r=h01(i,4,61)-(TS-tc)*1.9f;r-=floorf(r);r=.05f+r*.55f;risca(mul(u,r+.05f),mul(u,r),.0016f,mul(v(2.2f,2.4f,3.2f),k2*.8f*h01(i,5,61)));}float fl=ss(tc+.20f,tc+.42f,TS)*expf(-fmaxf(TS-tc-.42f,0)*2.6f);if(fl>0&&proj(v(0,0,0),&X,&Y,&z))brilho(X,Y,(40+130*fl)*K,mul(v(4.5f,5,7),fl));}
  if(MODE==7&&proj(v(0,0,0),&X,&Y,&z))brilho(X,Y,60*K,mul(v(2.2f,2.5f,3.6f),.8f));if(MODE==9&&proj(v(0,0,0),&X,&Y,&z))brilho(X,Y,26*K,mul(v(2.2f,2.5f,3.6f),.7f));
  if(MODE==11)for(int i=0;i<3200;i++){V u=dir_(i,13);float r=h01(i,4,13)+TS*.34f;r-=floorf(r);r=.2f+r*6.5f;float ap=ss(.15f,1.0f,TS),l=.16f+.12f*h01(i,6,13);V a=mul(u,r),b=mul(u,r+l);if(dot(sub(a,P),F)<.5f||dot(sub(b,P),F)<.5f)continue;int den=r<1.02f;if(den){float X2,Y2,zz;if(!proj(a,&X,&Y,&z)||!proj(b,&X2,&Y2,&zz))continue;for(int q=0;q<14;q++)gota_(mx(X,X2,q/13.f),mx(Y,Y2,q/13.f),1.2f*K,mul(v(.5f,1.1f,2.2f),ap*.22f*h01(i,5,13)),0);}else risca(a,b,.0035f,mul(v(.55f,1.35f,2.8f),ap*(.35f+h01(i,5,13))*ss(6.6f,4,r)));}
  if(MODE==12||MODE==13){V dr=mul(MODE==12?norm(v(.30f,-.62f,-.72f)):mul(RD,-1),1),o_=MODE==12?v(0,0,0):add(PG,v(0,1.1f,0));float es=MODE==12?1:.9f;V e1=norm(cross(dr,v(0,1,0))),e2=cross(dr,e1);int n=MODE==12?1500:900;for(int i=0;i<n;i++){float a=sv(i,1,19)*2.6f*es,b=sv(i,2,19)*2.9f*es;if(MODE==13&&i%3==0){a*=.11f;b*=.32f;}float r=h01(i,3,19)+TS*(MODE==12?.42f:.55f);r-=floorf(r);r=(r-.5f)*8*es;float l=(.30f+.30f*h01(i,4,19))*es;V q=add(o_,add(add(mul(e1,a),mul(e2,b)),mul(dr,r)));V q2=mad(q,dr,l);if(MODE==13&&q2.y<PG.y-.9f)continue;if(dot(sub(q,P),F)<.5f||dot(sub(q2,P),F)<.5f)continue;float X2,Y2,zz;if(!proj(q,&X,&Y,&z)||!proj(q2,&X2,&Y2,&zz))continue;float I=ss(-.1f,.5f,TS)*(.25f+.75f*h01(i,5,19))*ss(4*es,3*es,fabsf(r));int m=(int)(hypotf(X2-X,Y2-Y)/(1.1f*K))+1;if(m>500)continue;for(int j=0;j<m;j++){float u=(j+.5f)/m,xx=mx(X,X2,u),yy=mx(Y,Y2,u),zz_=mx(z,zz,u);if(xx<0||yy<0||xx>=W||yy>=H)continue;float at=zb[(size_t)yy*W+(int)xx]<zz_?.38f:1;gota_(xx,yy,1.15f*K,mul(v(.34f,.95f,2.1f),I*at*u*u*.75f),0);}}}
  if(MODE==14)for(int k_=0;k_<NAN_;k_++)if(AF[k_]>.02f){V e1=norm(cross(AD[k_],v(0,1,0))),e2=cross(AD[k_],e1);for(int i=0;i<90;i++){float a=i*6.28318f/90;V u=norm(add(mul(AD[k_],.743f),mul(add(mul(e1,cosf(a)),mul(e2,sinf(a))),.669f)));V q=AV[k_];float B=q.x*u.x+q.z*u.z,A=u.x*u.x+u.z*u.z,C=q.x*q.x+q.z*q.z-TR*TR,t=(-B+sqrtf(fmaxf(B*B-A*C,0)))/fmaxf(A,1e-5f);if(u.y<0)t=fminf(t,-q.y/u.y);V q2=mad(q,u,t*.97f);if(dot(sub(q,P),F)<.4f||dot(sub(q2,P),F)<.4f)continue;risca(q,q2,.010f,mul(v(.25f,.75f,2.2f),AF[k_]*.16f));}if(proj(AV[k_],&X,&Y,&z))brilho(X,Y,14*K,mul(v(1.2f,2.6f,6),AF[k_]*.6f));}
  if(FAM==REGUA&&REG>0){int n=12;for(int i=0;i<=n*8;i++){float u=i/(n*8.f);if(u>REG*1.02f&&MODE==21)break;V q=v(0,mx(5.75f,-5.6f,u),0);float X2,Y2,zz;int g=i%8==0;V s=g?mul(R,.16f):mul(R,.0f);if(g)risca(sub(q,s),add(q,s),.014f,mul(v(1.3f,1.4f,1.6f),.8f*(MODE==21?1:.45f)));if(i%2==0){V b=v(0,q.y-.07f,0);(void)X2;(void)Y2;(void)zz;risca(q,b,.012f,mul(v(1.0f,1.15f,1.45f),.9f*(MODE==21?1:.45f)));}}}
  if(FAM==REGUA&&MODE==22&&proj(EP,&X,&Y,&z))brilho(X,Y,26*K,v(5,4.4f,3.4f));
  if(SNI>0&&MODE!=13&&(FAM==LAGO||FAM==GLOBO))estrela_nova(SND,SNI*(DIA>.5f?.95f:1),FAM==GLOBO?8:DIA>.5f?8:10);
  if(FAM==LAGO)nt_luz(im,zb,W,H,px,1.0f,30,.5f,.40f);
  if(ABERT>0)mt_foco(im,zb,W,H,FOCO,ABERT*K,24*K);
  nt_movimento(im,zb,W,H,K3[0],K3[1],K3[2],.5f,0);mt_final(im,o,W,H,CG,fr);fwrite(o,1,N*3,stdout);fflush(stdout);fprintf(stderr,"%d modo %d %.1fs\n",fr,MODE,omp_get_wtime()-t0_);}
 return 0;}
