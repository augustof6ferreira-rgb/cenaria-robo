// Especial "Buraco de minhoca": luz calculada em espaço curvo (métrica de Ellis), céu real do lado de cá e céu dourado do centro da galáxia do lado de lá (inventado).
// uso: ./esp largura altura quadro0 quadro1 passo planos.txt -> rgb24 no stdout
// planos.txt: t0 t1 modo x0 x1 y0 y1 z0 z1 (câmera) a0 a1 b0 b1 c0 c1 (alvo) fov q0 q1 (parâmetro do modo)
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
#include "../../ferramentas/formas.h"
#include "../../ferramentas/luz.h"
#include "../../ferramentas/camera.h"
#include "../../ferramentas/tecido.h"
#include "../../ferramentas/astronauta.h"
#include "../../ferramentas/ceu.h"
#include "../../ferramentas/planeta.h"
#include "../../ferramentas/natural.h"
#include <unistd.h>
typedef struct{float t0,t1,modo,x0,x1,y0,y1,z0,z1,a0,a1,b0,b1,c0,c1,fov,q0,q1;}Shot;
/* modos: 0 boca com a Terra · 1 com astronauta · 2 do lado de lá · 3 travessia (x = posição l) · 4 boca com energia violeta · 5 energia falhando · 6 boca fechando · 8 Júpiter negativo · 9 lado de lá, com astronauta
   10 só o céu real · 20 malha do túnel · 30 folha de papel · 40 puxa e empurra · 50 placas de metal · 60 porta */
static int M;static float Q,EP,TT_;static V SOL;static Planeta PT,PJ;static Astro AS;static V EIX[3];static V APOS;static float AESC;
// ---------------------------------------------------------------- ESPAÇO CURVO
static float RA_=1;static int CURTO;static float LW; // raio da boca; CURTO = espaço plano logo fora da boca (cena da porta)
#define LONGE 20.f
static inline float rde(float l,float*dr){if(!CURTO){float r=sqrtf(l*l+RA_*RA_)+1e-9f;*dr=l/r;return r;}float a=fabsf(l),s=l<0?-1:1,u=a/LW;if(u>=1){*dr=s;return RA_+a-LW*.5f;}*dr=s*u*u*(3-2*u);return RA_+LW*(u*u*u-u*u*u*u*.5f);}
static inline float lde(float r){if(!CURTO)return sqrtf(fmaxf(r*r-RA_*RA_,0));return r-RA_+LW*.5f;}
static float GLOW;static _Thread_local float JIT=1;
static inline V brilho_boca(V n,float l){ // fios de energia violeta em volta da garganta
 float e=expf(-l*l*14);if(e<.01f)return v(0,0,0);V q=mul(n,3.2f);V w=v(noise(v(q.x+TT_*.35f,q.y,q.z)),noise(v(q.x,q.y+TT_*.30f,q.z+7)),noise(v(q.x+5,q.y,q.z-TT_*.33f)));float a=mt_crista(mad(mul(n,2.6f),w,1.5f),3),b=ss(.72f,.97f,a),f=.035f+1.5f*b*b;
 float g=GLOW*e*f;return v(.55f*g+.5f*g*b,.20f*g+.35f*g*b,1.35f*g);}
/** raio de luz: devolve o lado em que ele termina (1 = nosso, -1 = de lá), de onde sai (Po) e para onde vai (Do) */
static int raio(V P,float l,V d,V*Po,V*Do,V*gl){float r=len(P),dr;V n=mul(P,1/r);int lado=l>=0?1:-1;float dn=dot(d,n),pl=lado*dn;V t=mad(d,n,-dn);float bt=len(t);if(bt<1e-6f){t=norm(cross(n,v(.3f,.9f,.1f)));bt=1e-6f;}else t=mul(t,1/bt);float b=rde(l,&dr)*bt,ph=0;
 float lim=CURTO?LW:LONGE;if(RA_<.004f||(dn>0&&fabsf(l)>lim)||(dn<0&&b>LONGE*1.3f)){*Po=P;*Do=d;return lado;}
 for(int i=0;i<300;i++){float L_=fabsf(l);if(L_>lim&&l*pl>0)break;float h=CURTO?.07f*RA_:.11f*sqrtf(l*l+.45f*RA_*RA_);if(GLOW>0&&L_<.95f)h=.024f;if(i==0)h*=JIT;
  float d1,d2,d4,r1=rde(l,&d1),k1=b*b*d1/(r1*r1*r1),l2=l+.5f*h*pl,p2=pl+.5f*h*k1,r2=rde(l2,&d2),k2=b*b*d2/(r2*r2*r2),l3=l+.5f*h*p2,p3=pl+.5f*h*k2,d3,r3=rde(l3,&d3),k3=b*b*d3/(r3*r3*r3),l4=l+h*p3,p4=pl+h*k3,r4=rde(l4,&d4),k4=b*b*d4/(r4*r4*r4);
  if(GLOW>0&&gl&&L_<1.0f)*gl=mad(*gl,brilho_boca(add(mul(n,cosf(ph)),mul(t,sinf(ph))),l),h);
  ph+=h/6*b*(1/(r1*r1)+2/(r2*r2)+2/(r3*r3)+1/(r4*r4));l+=h/6*(pl+2*p2+2*p3+p4);pl+=h/6*(k1+2*k2+2*k3+k4);}
 int s=l>=0?1:-1;r=rde(l,&dr);float c=cosf(ph),q=sinf(ph);V ne=add(mul(n,c),mul(t,q)),te=sub(mul(t,c),mul(n,q));*Po=mul(ne,r);*Do=norm(add(mul(ne,pl*s),mul(te,b/r)));return s;}
// ---------------------------------------------------------------- CÉU DE LÁ: centro da galáxia, dourado e cheio de poeira
static TxImg CB;static V NUC,POLO;static V*BD,*BC;static int BN=46000;
static V ceu_la(V d){float b=dot(d,POLO),k=dot(d,NUC);V w=v(fbm(mul(d,2.1f),4),fbm(add(mul(d,2.1f),v(7,3,1)),4),fbm(add(mul(d,2.1f),v(2,9,5)),4));V q=mad(mul(d,2.6f),w,2.4f);float n1=fbm(q,6),n2=mt_crista(mad(mul(d,4.2f),w,2.6f),5),n3=fbm(add(mul(q,2.3f),v(9,1,4)),5);
 float bb=b+.30f*(w.x-.5f);float faixa=expf(-bb*bb/.11f),nuc=expf(-(1-k)*5.0f),pt=expf(-(1-k)*42);float I=.030f+.44f*faixa*(.35f+.65f*ss(-1,1,k))+.62f*nuc*faixa+.50f*pt;I*=(.30f+1.35f*n1*n1*1.5f)*(.72f+.56f*fbm(mad(mul(d,17),w,5),4));
 float po=ss(.50f,.84f,n2)*.95f*expf(-bb*bb/.16f)+ss(.52f,.70f,n3)*.75f*expf(-bb*bb/.06f);po*=1-.55f*pt;V c=mixv(v(1.0f,.40f,.16f),v(1.0f,.80f,.50f),cl(I*1.5f,0,1));c=mul(c,I);c=had(c,v(expf(-1.5f*po),expf(-2.2f*po),expf(-3.2f*po)));
 float hg=ss(.60f,.78f,fbm(mad(mul(d,3.4f),w,1.9f),5))*expf(-bb*bb/.10f);c=add(c,mul(v(.55f,.07f,.12f),hg*.50f*(.3f+n1)));float az=ss(.58f,.78f,fbm(add(mad(mul(d,2.2f),w,1.5f),v(4,4,8)),5))*(1-faixa*.6f);c=add(c,mul(v(.012f,.045f,.075f),az*.8f));return c;}
static void prepara_la(void){NUC=norm(v(.30f,.16f,-1));POLO=norm(cross(NUC,v(.62f,-1,.18f)));const int w=4096,h=2048;char nome[80];const char*gd=getenv("CEULA");snprintf(nome,80,"/tmp/ceu_la_%d.ppm",(int)getpid());if(gd&&access(gd,R_OK)==0){tx_img(&CB,gd);goto estrelas_la;}unsigned char*a=malloc(w*h*3);
 #pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){float u=((x+.5f)/w-.5f)*2*MT_PI,t=(.5f-(y+.5f)/h)*MT_PI;V c=ceu_la(v(sinf(u)*cosf(t),sinf(t),-cosf(u)*cosf(t)));float*z=(float*)&c;for(int k=0;k<3;k++)a[(y*w+x)*3+k]=(unsigned char)(255*powf(cl(z[k]*.55f,0,1),1/2.2f)+.5f);}
 FILE*f=fopen(nome,"wb");fprintf(f,"P6 %d %d 255\n",w,h);fwrite(a,1,w*h*3,f);fclose(f);free(a);tx_img(&CB,nome);if(gd)rename(nome,gd);else remove(nome);
 estrelas_la:
 BD=malloc(BN*sizeof(V));BC=malloc(BN*sizeof(V));for(int i=0;i<BN;i++){float u=h01(i,1,5)*6.2832f,y=h01(i,2,5)*2-1,r=sqrtf(1-y*y);V d=v(r*cosf(u),y,r*sinf(u));float g=h01(i,3,5);if(g<.62f){float bb=dot(d,POLO);d=norm(mad(d,POLO,-bb*(.55f+.4f*h01(i,4,5))));}if(g<.24f)d=norm(add(mul(NUC,1.0f),mul(d,1.15f*powf(h01(i,6,5),.8f))));BD[i]=d;
  float m=h01(i,7,5),fl=.0042f*powf(fmaxf(m,1e-4f),-.78f);if(fl>1.1f)fl=1.1f;float k=h01(i,8,5),T=k<.70f?3100+2200*h01(i,9,5):k<.90f?5400+1500*h01(i,9,5):9000+9000*h01(i,9,5);BC[i]=mul(lz_kelvin(fminf(T,15000)),fl);}}
static int VIRA;static inline V vira_la(V d){return VIRA?v(-d.x*.627f+d.z*.779f,d.y,-d.x*.779f-d.z*.627f):d;}
static inline V le_la(V d,float pe){d=vira_la(d);float u=atan2f(d.x,-d.z)/(2*MT_PI)+.5f,w=.5f-asinf(cl(d.y,-1,1))/MT_PI;V c=tx_le(&CB,u,cl(w,.001f,.999f),log2f(fmaxf(pe*CB.w/6.2832f,1e-3f)),1);float m=fmaxf(c.x,fmaxf(c.y,c.z));return mul(c,1.0f+1.9f*m);}
// ---------------------------------------------------------------- ESTRELAS vistas através do espaço curvo (cada uma com suas imagens repetidas)
#define NT 2600
static float TH[2][NT],AL[2][NT];
static void tabela(V P,float l){V n=norm(P),t=norm(cross(n,v(.3f,.9f,.1f)));float r,dr;r=rde(l,&dr);float ac=asinf(cl(RA_/r,0,1));
 #pragma omp parallel for
 for(int i=0;i<NT;i++)for(int s=0;s<2;s++){float u=(i+.5f)/NT,x=1-u;x=x*x*x;float al=s==0?ac+(MT_PI-ac)*x:ac*(1-x);V d=add(mul(n,-cosf(al)),mul(t,sinf(al))),Po,Do;
   // ângulo total de chegada, sem dar a volta: refaz a conta plana
   float lado=l>=0?1:-1,pl=-cosf(al)*lado,b=r*sinf(al),L_=l,ph=0;for(int k=0;k<220;k++){if(fabsf(L_)>LONGE&&L_*pl>0)break;float h=.10f*sqrtf(L_*L_+.45f*RA_*RA_),d1,d2,r1=rde(L_,&d1),k1=b*b*d1/(r1*r1*r1),l2=L_+.5f*h*pl,p2=pl+.5f*h*k1,r2=rde(l2,&d2),k2=b*b*d2/(r2*r2*r2),p3=pl+.5f*h*k2,l3=L_+.5f*h*p2,d3,r3=rde(l3,&d3),k3=b*b*d3/(r3*r3*r3),l4=L_+h*p3,p4=pl+h*k3,d4,r4=rde(l4,&d4),k4=b*b*d4/(r4*r4*r4);ph+=h/6*b*(1/(r1*r1)+2/(r2*r2)+2/(r3*r3)+1/(r4*r4));L_+=h/6*(pl+2*p2+2*p3+p4);pl+=h/6*(k1+2*k2+2*k3+k4);}
   (void)d;(void)Po;(void)Do;float re=rde(L_,&dr);TH[s][i]=ph+atan2f(b/re,pl*(L_>=0?1:-1));AL[s][i]=al;}}
static void pinga(float*im,const unsigned char*ob,int W,int H,float X,float Y,float ex,float ey,float st,float sr,V c,float K){float g=c.x*.3f+c.y*.59f+c.z*.11f,bs=g>3?.010f:0;int r=(int)(3.2f*fmaxf(st,sr))+1;if(g>3)r=(int)fmaxf(r,4+6*powf(fminf(g,900),.30f)*K);if(r>70)r=70;float n=1/(6.2832f*st*sr);int x0=(int)floorf(X)-r,y0=(int)floorf(Y)-r;
 for(int y=y0;y<=y0+2*r+1;y++)for(int x=x0;x<=x0+2*r+1;x++){if(x<0||y<0||x>=W||y>=H)continue;int j=y*W+x;if(ob[j])continue;float dx=x-X,dy=y-Y,a=dx*ex+dy*ey,b=dy*ex-dx*ey,w=n*expf(-.5f*(a*a/(st*st)+b*b/(sr*sr)));if(bs>0){float q=dx*dx+dy*dy;w+=bs*.10f/(1+q/(K*K+.2f))*ss(r*r,r*r*.25f,q);}im[j*3]+=c.x*w;im[j*3+1]+=c.y*w;im[j*3+2]+=c.z*w;}}
static void estrelas(float*im,const unsigned char*ob,int W,int H,V P,float l,V F,V R_,V U,float px,float fa,float fb){float K=W/1080.f,s0=.62f*fmaxf(K,.75f);V n=norm(P);tabela(P,l);int lado=l>=0?1:-1;
 for(int z=0;z<2;z++){int cena=z==0?lado:-lado;int N=cena>0?CE_N:BN;float fo=cena>0?fa:fb;if(fo<=0)continue;const float*th=TH[z],*al=AL[z];if(z==1&&RA_<.02f)continue;
  for(int i=0;i<N;i++){if(cena>0&&CE_E[i].m>8300)break;V D=cena>0?ce_fora(CE_D[i]):VIRA?v(-BD[i].x*.627f-BD[i].z*.779f,BD[i].y,BD[i].x*.779f-BD[i].z*.627f):BD[i],c0=mul(cena>0?CE_C[i]:BC[i],fo*120*K*K);float cp=cl(dot(D,n),-1,1),ps=acosf(cp);V w=mad(D,n,-cp);float lw=len(w);if(lw<1e-5f)continue;w=mul(w,1/lw);
   for(int j=0;j<3;j++){float t=j==0?ps:j==1?2*MT_PI-ps:2*MT_PI+ps,sg=j==1?-1:1;if(t<th[0]||t>th[NT-1])continue;int a=0,b=NT-1;while(b-a>1){int m=(a+b)/2;if(th[m]<=t)a=m;else b=m;}float dt=th[b]-th[a]+1e-9f,f=(t-th[a])/dt,A=mx(al[a],al[b],f),mr=fabsf(al[b]-al[a])/dt,mt=fabsf(sinf(A))/fmaxf(fabsf(sinf(t)),.004f);
    V wi=mul(w,sg),d=add(mul(n,-cosf(A)),mul(wi,sinf(A)));float q=dot(d,F);if(q<.05f)continue;float X=dot(d,R_)/(q*px)+W*.5f-.5f,Y=H*.5f-.5f-dot(d,U)/(q*px);if(X<-60||Y<-60||X>W+60||Y>H+60)continue;V c=mul(c0,fminf(mr*mt,9));if(c.x*.3f+c.y*.59f+c.z*.11f<.0022f)continue;
    V t3=cross(n,wi);float ex=dot(t3,R_),ey=-dot(t3,U),le=sqrtf(ex*ex+ey*ey)+1e-6f;pinga(im,ob,W,H,X,Y,ex/le,ey/le,s0*cl(mt,1,9),s0*cl(mr,1,3),c,K);}}}}
// ---------------------------------------------------------------- ASTRONAUTA flutuando
static inline V ce_ca(V d,float pe,float f){V c=ce_via(d,pe,f);return add(had(c,v(.86f,.98f,1.32f)),v(.0011f*f,.0022f*f,.0052f*f));}
static inline V a_dentro(V p){V q=mul(sub(p,APOS),1/AESC);q=v(dot(q,EIX[0]),dot(q,EIX[1]),dot(q,EIX[2]));return add(q,v(0,1.05f,0));}
static inline V a_dir(V d){return v(dot(d,EIX[0]),dot(d,EIX[1]),dot(d,EIX[2]));}
static inline V a_fora(V d){return add(add(mul(EIX[0],d.x),mul(EIX[1],d.y)),mul(EIX[2],d.z));}
static void a_poe(V pos,float esc,V frente,V cima){APOS=pos;AESC=esc;V f=norm(frente),x=norm(cross(cima,f));EIX[2]=f;EIX[0]=x;EIX[1]=cross(f,x);AS=as_pose(v(0,0,0),v(0,0,1),0,TT_);for(int i=0;i<2;i++){float s=i?1:-1;AS.co[i]=v(s*.47f,1.17f+.01f*sinf(TT_*.9f+i),.05f);AS.pu[i]=v(s*.56f,1.02f+.03f*sinf(TT_*.7f+i*2),.22f);AS.jo[i]=v(s*.16f,.52f+.03f*i,.13f);AS.to[i]=v(s*.19f,.17f+.05f*i,-.08f+.03f*sinf(TT_*.6f+i));}AS_ATUAL=&AS;}
static float d_as(V p){return as_mapa(&AS,p,0,0);}
static int astro(V p0,V d0,float px,V ouro,V luz,V*c,float*tt){V p=a_dentro(p0),d=a_dir(d0);V oc=sub(p,v(0,.95f,0));float b=dot(oc,d),q=dot(oc,oc)-1.25f*1.25f,h=b*b-q;if(h<0)return 0;h=sqrtf(h);float t=fmaxf(-b-h,.01f),tm=-b+h;int ok=0;for(int i=0;i<110&&t<tm;i++){float m=d_as(mad(p,d,t))*.8f;if(m<.0006f+t*px*.3f){ok=1;break;}t+=m;}if(!ok)return 0;
 V x=mad(p,d,t),l;int id;as_mapa(&AS,x,&id,&l);float pix=t*px;V n=as_normal(x,fmaxf(.0007f,pix*.6f)),sl=a_dir(SOL),bo=a_dentro(v(0,0,0));
 if(id==AS_VISOR){V r=lz_espelho(d,n),R=a_fora(r);V wp=mad(p0,d0,t*AESC),Po,Do;int la=raio(wp,(M==9?-1:1)*lde(len(wp)),R,&Po,&Do,0);V e=la>0?ce_ca(Do,.004f,2.2f):mul(le_la(Do,.004f),1.5f);float s=dot(r,sl);e=add(e,mul(v(1,.95f,.85f),30*ss(.9985f,.9996f,s)+.8f*powf(cl(s,0,1),160)));*c=add(had(e,v(1,.70f,.34f)),v(.012f,.010f,.008f));*tt=t*AESC;return 1;}
 Mat a;V nn=as_material(id,x,l,n,pix,v(.86f,.25f,.045f),v(.55f,.54f,.52f),&a);if(dot(nn,d)>0)nn=norm(mad(nn,d,-1.03f*dot(nn,d)));float o=lz_oclusao(d_as,x,n,.12f),so=lz_sombra(d_as,mad(x,n,.01f),sl,1.6f,.02f,26);float lb=len(sub(bo,x));
 Lamp K[2]={{mul(sl,60),v(0,0,0),-2,mul(luz,3600)},{bo,v(0,0,0),-2,mul(ouro,lb*lb*2.2f)}};float sk[2]={so,.35f+.65f*o};*c=mt_ilumina(a,x,nn,d,0,0,0,K,2,sk,v(.012f,.014f,.02f),v(.010f,.011f,.016f),o);*tt=t*AESC;return 1;}
// ---------------------------------------------------------------- ESPAÇO: junta tudo
static V CP,CF,CR,CU;static float CL_;static int COMAS;
static V espaco(V d,float px,float pe,float*t,int*ob,int*lado,V*dir){*ob=0;V Po,Do,gl=v(0,0,0);V c;if(COMAS&&astro(CP,d,px,M==9?v(.55f,.62f,.85f):M==11?v(1.15f,.80f,.46f):v(1.05f,.66f,.30f),M==9?v(2.4f,1.7f,1.0f):v(2.3f,2.25f,2.15f),&c,t)){*ob=2;if(lado)*lado=0;return c;}
 int s=raio(CP,CL_,d,&Po,&Do,&gl);if(lado)*lado=s;if(dir)*dir=Do;float r=len(CP);*t=1e6f;if(pe<=0)pe=px;
 if(s>0){c=ce_ca(Do,pe,M==8?.5f:M==7?3.0f:1.9f);float tp=1e6f;if(M==8)c=pl_cena(&PJ,Po,Do,SOL,v(2.5f,2.4f,2.25f),pe,c,&tp);else if(M!=6||1)c=pl_cena(&PT,Po,Do,SOL,v(2.9f,2.8f,2.7f),pe,c,&tp);if(tp<1e5f){*ob=1;*t=tp+r;}}
 else c=mul(le_la(Do,pe),1);
 if((CL_>=0?1:-1)!=s)*t=fmaxf(r-RA_,.3f);return add(c,gl);}
// ---------------------------------------------------------------- MALHA DO TÚNEL (desenho da equação)
static float NECK,PULSO,FAISCA;
static inline float perfil(float y){float g=expf(-y*y/.55f);return mx(.62f+y*y*.30f+.012f*y*y*y*y,NECK,g);}
static V malha(V p,V d,float px,float jit,float*t){V c=v(.0035f,.0055f,.011f);{float g=ss(-.9f,.9f,d.y);c=mixv(v(.014f,.008f,.004f),v(.003f,.007f,.016f),g);}*t=1e6f;float T=1,ant=0,ta=0;V gl=v(0,0,0);float tt=.4f+.02f*jit;int na=0;
 for(int i=0;i<230&&tt<15;i++){V q=mad(p,d,tt);float ro=sqrtf(q.x*q.x+q.z*q.z),h=3.25f;float y=cl(q.y,-h,h),R=perfil(y),dR=(perfil(y+.02f)-perfil(y-.02f))/.04f,f=(ro-R)/sqrtf(1+dR*dR);if(fabsf(q.y)>h+.02f){float a=fabsf(q.y)-h;f=f>0?f+a:f-a;}
  float bp=len(sub(q,v(0,PULSO,0)));float st=cl(fabsf(f)*.55f,.010f,.16f);if(FAISCA>=0){gl=mad(gl,mixv(v(1.0f,.95f,.80f),v(.7f,.85f,1),.3f),st*.020f*FAISCA*(1/(bp*bp*60+.02f)+.10f/(bp*bp*6+.05f))*T);}
  if(na&&ant*f<0&&fabsf(q.y)<h){float k=ant/(ant-f),tc=mx(ta,tt,k);V x=mad(p,d,tc);float yy=x.y,an=atan2f(x.z,x.x)/(2*MT_PI)*36,RR=perfil(yy);float pix=tc*px;
   V n=norm(v(x.x/RR,-dR,x.z/RR));float ca=fabsf(dot(n,d));
   float arc=yy*1.9f+yy*fabsf(yy)*.45f-TT_*.0f;float g1=fabsf(an-floorf(an+.5f))*2*MT_PI*RR/36,g2=fabsf(arc*3-floorf(arc*3+.5f))/3/(1.9f+.9f*fabsf(yy))*sqrtf(1+dR*dR);float lw=.0085f+.0016f*tc,f1=ss(lw+pix*1.2f,lw*.3f,g1),f2=ss(lw+pix*1.2f,lw*.3f,g2);float li=fmaxf(f1,f2);float halo=expf(-g1*g1*900)+expf(-g2*g2*900);
   V cor=mixv(v(1.0f,.52f,.14f),v(.16f,.55f,1.0f),ss(-.55f,.55f,yy));float borda=ss(h,h-1.1f,fabsf(yy)),bl=expf(-powf((yy-PULSO)*2.6f,2))*(FAISCA>0?FAISCA:0);
   V s=mul(cor,(.50f*li+.035f*halo)*(1+1.6f*bl)*(1-.55f*ss(1.2f,3.2f,yy))+.016f+.10f*powf(1-ca,2.5f));float esp=powf(cl(dot(lz_espelho(d,dot(n,d)>0?mul(n,-1):n),norm(v(-.5f,.7f,-.6f))),0,1),30);s=add(s,mul(v(.7f,.8f,1),.35f*esp));s=add(s,mul(v(1,.92f,.75f),bl*.10f));float op=(.30f+.45f*li+.25f*powf(1-ca,2))*borda;c=c;gl=mad(gl,s,T*borda);T*=1-op;if(*t>1e5f)*t=tc;if(T<.05f)break;}
  ant=f;ta=tt;na=1;tt+=st;}
 return add(mul(c,T),gl);}
// ---------------------------------------------------------------- FOLHA DE PAPEL
#define L1 2.7f
#define LB 2.36f
#define L2 2.7f
#define HW 1.05f
static float DOBRA,TUBO,LUZS;static int PID;static float PS,PX;static V PONTO,CENTRO,TERRA;
static inline void folha_pt(float s,float*z,float*y,float*nz,float*ny){float th=MT_PI*fmaxf(DOBRA,.004f),R=LB/th;if(s<L1){*z=s-L1;*y=0;*nz=0;*ny=1;}else if(s<L1+LB){float a=(s-L1)/R;*z=R*sinf(a);*y=R-R*cosf(a);*nz=-sinf(a);*ny=cosf(a);}else{float a=s-L1-LB;*z=R*sinf(th)+a*cosf(th);*y=R-R*cosf(th)+a*sinf(th);*nz=-sinf(th);*ny=cosf(th);}}
static float d_papel(V p){float th=MT_PI*fmaxf(DOBRA,.004f),R=LB/th,z=p.z,y=p.y-.010f*sinf(p.x*3.1f+p.z*2.3f)-.012f;float s,d; // lado de baixo
 float a=z-cl(z,-L1,0);d=sqrtf(a*a+y*y);s=cl(z,-L1,0)+L1;
 {float cy=y-R,an=atan2f(z,-cy);if(an<-1.2f)an+=2*MT_PI;float ac=cl(an,0,th);float ez=z-R*sinf(ac),ey=y-(R-R*cosf(ac)),e=sqrtf(ez*ez+ey*ey);if(e<d){d=e;s=L1+ac*R;}}
 {float ez=R*sinf(th),ey=R-R*cosf(th),c=cosf(th),q=sinf(th),k=cl((z-ez)*c+(y-ey)*q,0,L2),fz=z-ez-k*c,fy=y-ey-k*q,e=sqrtf(fz*fz+fy*fy);if(e<d){d=e;s=L1+LB+k;}}
 float bx=fmaxf(fabsf(p.x)-HW,0),q=sqrtf(d*d+bx*bx)-.008f;PS=s;PX=p.x;
 if(TUBO>0){float h=2*LB/MT_PI,cz=-L1+.75f,ro=sqrtf(p.x*p.x+(p.z-cz)*(p.z-cz)),u=cl(p.y/h,0,1),w=2*u-1,rt=(.17f+.30f*w*w*w*w)*TUBO;if(ro<.9f&&p.y>-.2f&&p.y<h+.2f){float furo=ro-rt*.98f;q=fmaxf(q,-furo);float tb=fabsf(ro-rt)-.008f;tb=sqrtf(powf(fmaxf(tb,0),2)+powf(fmaxf(fabsf(p.y-h*.5f)-h*.5f,0),2))+fminf(tb,0);tb*=.62f;if(tb<q){q=tb;PID=3;PS=u;return q;}}}
 PID=1;return q;}
static float d_folha(V p){float a=d_papel(p)*.8f;int id=PID;float s=PS;float m=p.y+.0f;if(m<a){a=m;id=0;}PID=id;PS=s;return a;}
static float d_folha2(V p){return d_folha(p);}
static V papel(V p,V d,float px,float*t){V fundo=mixv(v(.010f,.014f,.022f),v(.05f,.04f,.03f),ss(.25f,-.2f,d.y));*t=40;float tt=.05f;int ok=0;
 #pragma GCC diagnostic ignored "-Wunused-but-set-variable"
 float te=pl_bola(p,d,TERRA,PT.r,0),tg=pl_bola(p,d,CENTRO,.15f,0);
 for(int i=0;i<150&&tt<22;i++){float m=d_folha(mad(p,d,tt));if(m<.0009f*tt){ok=1;break;}tt+=m;}
 if(!ok)tt=22;V c=fundo,x=mad(p,d,tt);int id=PID;float s=PS,xx=PX;
 if(te>0&&te<tt){*t=te;float h=1e6f;V sol=norm(v(-.55f,.75f,-.55f));V e=pl_cena(&PT,p,d,sol,v(2.3f,2.2f,2.05f),px,v(0,0,0),&h);return add(e,v(.004f,.005f,.008f));}
 if(ok){*t=tt;float e=fmaxf(.0012f,tt*px);V n=norm(v(d_folha(v(x.x+e,x.y,x.z))-d_folha(v(x.x-e,x.y,x.z)),d_folha(v(x.x,x.y+e,x.z))-d_folha(v(x.x,x.y-e,x.z)),d_folha(v(x.x,x.y,x.z+e))-d_folha(v(x.x,x.y,x.z-e))));float oc=lz_oclusao(d_folha2,x,n,.45f);Mat a={v(.5f,.5f,.5f),.8f,0,0,v(0,0,0)};float pix=tt*px;
  if(id==0){float g=fbm(v(x.x*1.3f,1,x.z*1.3f),5),f=noise(v(x.x*55,2,x.z*3.5f)),f2=noise(v(x.x*16,5,x.z*.9f));float tb=x.x/.62f;tb=fabsf(tb-floorf(tb+.5f))*.62f;a.cor=mul(mixv(v(.085f,.042f,.022f),v(.16f,.085f,.045f),f2*.7f+g*.3f),.7f+.5f*f);a.cor=mul(a.cor,.25f+.75f*ss(.002f,.008f,tb));a.rug=.32f+.25f*g+.15f*f;}
  else{float u=xx,w=s;if(id==3){u=atan2f(x.x,x.z+L1-.75f)*.3f;w=s*1.5f;}float fb=fbm(v(u*38,w*38,3),3),mn=fbm(v(u*2.1f,w*2.1f,9),4),fio=ss(.80f,.95f,noise(v(u*140,w*19,4)))+ss(.80f,.95f,noise(v(u*17,w*150,8)));a.cor=mul(mixv(v(.66f,.61f,.50f),v(.80f,.76f,.66f),mn),.90f+.16f*fb);a.cor=mul(a.cor,1-.07f*fio*ss(.004f,.001f,pix));
   float la=id==3?.15f:.30f,g1=fabsf(u/la-floorf(u/la+.5f))*la,g2=fabsf(w/la-floorf(w/la+.5f))*la,lw=.0030f,ink=fmaxf(ss(lw+pix,lw*.4f,g1),ss(lw+pix,lw*.4f,g2))*.55f*(.7f+.6f*fb);
   {int I=(int)floorf(u*9+40),J=(int)floorf(w*9);float k=h01(I,J,31);if(k<.42f&&id==1){float dx=u*9+40-I-.25f-.5f*h01(I,J,32),dy=w*9-J-.25f-.5f*h01(I,J,33);float R=.05f+.10f*h01(I,J,34)*h01(I,J,35),q=sqrtf(dx*dx+dy*dy),an=atan2f(dy,dx);ink=fmaxf(ink,.85f*ss(R*(1+.28f*cosf(an*5))+.02f,R*(1+.28f*cosf(an*5)),q));}}
   a.cor=mixv(a.cor,v(.030f,.075f,.20f),ink);if(id==3)a.cor=had(a.cor,v(1.0f,.86f,.66f));a.rug=.72f+.2f*fb;n=norm(add(n,mul(v(noise(mul(x,70))-.5f,noise(mul(x,71))-.5f,noise(mul(x,72))-.5f),.10f*ss(.006f,.001f,pix))));}
  Painel Pn[2]={mt_painel(v(-3.2f,4.6f,-3.4f),v(0,.3f,-.6f),1.5f,1.5f,v(4.6f,4.2f,3.7f)),mt_painel(v(3.6f,2.6f,2.4f),v(0,.5f,-.5f),.8f,1.4f,v(1.0f,1.7f,2.9f))};float sp[2];V q=mad(x,n,.012f);for(int i=0;i<2;i++){V l=sub(Pn[i].c,q);float D=len(l);sp[i]=lz_sombra(d_folha2,q,mul(l,1/D),D*.8f,.16f,30);if(pl_bola(q,mul(l,1/D),TERRA,PT.r,0)>0)sp[i]*=.35f;}
  Lamp K[2]={{CENTRO,v(0,0,0),-2,v(1.5f,.85f,.30f)},{PONTO,v(0,0,0),-2,LUZS>0?v(.50f,.55f,.60f):v(0,0,0)}};float ct=lz_contato(.22f,len(sub(x,TERRA))-PT.r);
  c=mt_ilumina(a,x,n,d,Pn,2,sp,K,2,0,v(.035f,.045f,.065f),v(.030f,.022f,.016f),oc*ct);if(id!=0){V l=norm(sub(Pn[0].c,x));c=add(c,mul(had(a.cor,v(1,.86f,.62f)),.22f*cl(-dot(n,l),0,1)));}
  float ne=expf(-fmaxf(tt-7,0)*.10f);c=mixv(fundo,c,ne);}
 {V o=sub(CENTRO,p);float b=dot(o,d),q=dot(o,o)-b*b;if(b>0&&b<tt+.2f){float r=sqrtf(fmaxf(q,0));V u=sub(mad(p,d,b),CENTRO);float an=atan2f(u.y,u.x)+6*r;float br=.5f+.5f*cosf(2*an+18*r+TT_*.4f);c=add(c,mul(v(1,.72f,.36f),5.5f*expf(-q/.0032f)+.55f*(.5f+br)*expf(-r*9)));if(r<.1f)*t=fminf(*t,b);}}
 if(LUZS>0){V o=sub(PONTO,p);float b=dot(o,d),q=dot(o,o)-b*b;if(b>0&&b<tt+.1f)c=add(c,mul(v(.85f,.95f,1),9*expf(-q/.00045f)+.7f*expf(-sqrtf(fmaxf(q,0))*22)));}
 (void)tg;return c;}
// ---------------------------------------------------------------- PUXA E EMPURRA
static V BA,BB;
static V bolas(V p,V d,float px,float*t){*t=1e6f;V c=mul(ce_via(d,px,.7f),1);c=add(c,v(.0015f,.002f,.004f));float a=pl_bola(p,d,BA,.62f,0),b=pl_bola(p,d,BB,.62f,0);
 {V o=sub(BB,p);float k=dot(o,d),q=sqrtf(fmaxf(dot(o,o)-k*k,0));if(k>0&&q>.55f)c=add(c,mul(v(.42f,.16f,1.0f),.34f*expf(-(q-.62f)*4.2f)));}
 if(a>0){*t=a;V x=mad(p,d,a),q=sub(x,BA),n=norm(q);float g=TT_*.10f,cs=cosf(g),sn=sinf(g);q=v(q.x*cs-q.z*sn,q.y,q.x*sn+q.z*cs);V qq=mul(q,2.2f);float pix=a*px;float id,d2,cr=mt_celula(mul(qq,1.5f),&d2,&id);(void)cr;Mat m=mt_material(MT_ROCHA,mul(qq,1.1f));m.cor=mul(mixv(m.cor,v(.34f,.33f,.32f),.72f),.95f);
  float e=.004f;
  #define HR(z) (fm_rocha(mul(z,1.6f),.055f)+.012f*fbm(mul(z,17),3))
  float h0=HR(qq);V gr=v(HR(v(qq.x+e,qq.y,qq.z))-h0,HR(v(qq.x,qq.y+e,qq.z))-h0,HR(v(qq.x,qq.y,qq.z+e))-h0);gr=mul(gr,1.5f/e);gr=mad(gr,n,-dot(gr,n));float lg=len(gr);if(lg>1.3f)gr=mul(gr,1.3f/lg);V gg=v(gr.x*cs+gr.z*sn,gr.y,-gr.x*sn+gr.z*cs);V nn=norm(sub(n,gg));(void)pix;
  Lamp K[2]={{mul(SOL,60),v(0,0,0),-2,v(9500,9000,8300)},{BB,v(0,0,0),-2,v(1.6f,.7f,4.0f)}};c=mt_ilumina(m,x,nn,d,0,0,0,K,2,0,v(.016f,.018f,.024f),v(.01f,.01f,.014f),1);}
 if(b>0&&b<*t){*t=b;V x=mad(p,d,b),n=norm(sub(x,BB));float ca=-dot(n,d);V w=v(noise(add(mul(n,2.6f),v(TT_*.3f,0,0))),noise(add(mul(n,2.6f),v(3,TT_*.28f,0))),noise(add(mul(n,2.6f),v(0,5,TT_*.3f))));float f=mt_crista(mad(mul(n,2.2f),w,1.6f),4),g=ss(.55f,.95f,f);V e=mul(v(.20f,.06f,.60f),.25f+.5f*powf(1-ca,2));e=add(e,mul(v(.95f,.55f,1.6f),1.5f*g*g));c=add(e,mul(v(.55f,.35f,1.4f),.9f*powf(1-ca,3.5f)));}
 return c;}
static void po_solto(float*im,const float*z,int W,int H,V P,V F,V R_,V U,float px,float t){float K=W/1080.f;for(int s=0;s<2;s++)for(int i=0;i<3000;i++){float u=h01(i,1,90+s)*6.2832f,y=h01(i,2,90+s)*2-1,r=sqrtf(1-y*y);V dir=v(r*cosf(u),y,r*sinf(u));float ve=.16f+.10f*h01(i,3,90+s),ph=h01(i,4,90+s)+t*ve;ph-=floorf(ph);V c0=s?BB:BA;float op;V cor;
  for(int k=0;k<22;k++){float f=ph-k*.0019f;if(f<0)break;float R;V pp;if(s==0){R=.62f+2.1f*powf(1-f,.62f);float gi=1.1f*f*f;V e=norm(cross(dir,v(.2f,1,.1f)));pp=add(mul(dir,R*cosf(gi)),mul(e,R*sinf(gi)));op=ss(0,.18f,f)*(.4f+1.3f*f*f)*ss(1,.97f,f);cor=mixv(v(.55f,.60f,.70f),v(1,.78f,.50f),f);}
   else{R=.66f+2.3f*powf(f,1.5f);pp=mul(dir,R);op=ss(0,.06f,f)*powf(1-f,1.2f)*1.5f;cor=mixv(v(.85f,.6f,1.5f),v(.35f,.30f,1.1f),f);}
   V x=sub(add(c0,pp),P);float q=dot(x,F);if(q<.2f)continue;float X=dot(x,R_)/(q*px)+W*.5f,Y=H*.5f-dot(x,U)/(q*px),sg=fmaxf(.0042f*(.5f+h01(i,5,9))/(q*px),.65f);if(X<-9||Y<-9||X>W+9||Y>H+9)continue;int rr=(int)(2.6f*sg)+1;float I=op*.20f*(1-k/22.f)*fminf(1.f,K*K*1.6f/(sg*sg)*1.6f);for(int yy=(int)Y-rr;yy<=(int)Y+rr;yy++)for(int xx=(int)X-rr;xx<=(int)X+rr;xx++)if(xx>=0&&yy>=0&&xx<W&&yy<H&&z[yy*W+xx]>q){float w=I*expf(-((xx-X)*(xx-X)+(yy-Y)*(yy-Y))/(2*sg*sg));float*a=im+(yy*W+xx)*3;a[0]+=w*cor.x;a[1]+=w*cor.y;a[2]+=w*cor.z;}}}}
// ---------------------------------------------------------------- PLACAS DE METAL
static int LID;static float GAP;
static float d_lab(V p){float m=p.y+1.25f;int id=0;V a=v(fabsf(p.x)-GAP-.11f,p.y,p.z);float q=fm_caixa(a,v(.11f,.92f,.92f),.018f);{V c=v(a.x,fabsf(a.y)-.78f,fabsf(a.z)-.78f);q=fm_corta(q,fm_cilindro(v(c.y,c.x-.11f,c.z),.050f,.045f,.006f),.01f);}if(q<m){m=q;id=1;}
 {V c=v(a.x-.30f,p.y,p.z);float h=fm_cilindro(v(c.y,c.x,c.z),.17f,.22f,.02f);h=fm_une(h,fm_cilindro(v(c.y,c.x-.55f,c.z),.085f,.42f,.01f),.05f);{float an;V r=v(c.y,c.x-.14f,c.z);int i;V k=fm_roda(r,8,&i);an=fm_cilindro(sub(k,v(.125f,0,0)),.018f,.075f,.005f);h=fminf(h,an);}if(h<m){m=h;id=2;}}
 {V c=v(a.x-.92f,p.y+.62f,p.z);float h=fm_caixa(c,v(.13f,.72f,.20f),.025f);h=fm_corta(h,fm_caixa(sub(c,v(0,-.15f,-.2f)),v(.07f,.38f,.06f),.02f),.01f);if(h<m){m=h;id=3;}h=fm_caixa(v(a.x-.75f,p.y+1.19f,p.z),v(.62f,.06f,.52f),.02f);if(h<m){m=h;id=3;}}
 LID=id;return m;}
static V lab(V p,V d,float px,int nivel,float jit,float*t){V fundo=mixv(v(.050f,.062f,.080f),v(.010f,.015f,.024f),ss(-.1f,.55f,d.y));float tt=.02f;int ok=0;for(int i=0;i<(nivel?60:150)&&tt<14;i++){float m=d_lab(mad(p,d,tt));if(m<.0006f*(1+tt)){ok=1;break;}tt+=m*.92f;}*t=ok?tt:30;V c=fundo;
 if(ok){V x=mad(p,d,tt);int id;d_lab(x);id=LID;float e=fmaxf(.0008f,tt*px*.7f);V n=norm(v(d_lab(v(x.x+e,x.y,x.z))-d_lab(v(x.x-e,x.y,x.z)),d_lab(v(x.x,x.y+e,x.z))-d_lab(v(x.x,x.y-e,x.z)),d_lab(v(x.x,x.y,x.z+e))-d_lab(v(x.x,x.y,x.z-e))));float pix=tt*px,oc=nivel?.8f:lz_oclusao(d_lab,x,n,.30f);Mat a;V nn=n;
  if(id==1){a=mt_material(MT_ALUMINIO,mul(x,1.4f));float su=fbm(mul(x,3.3f),4),ri=fm_risco(v(x.y*1.1f,x.z*1.3f,x.x),90)*ss(.006f,.001f,pix);a.cor=mixv(v(.96f,.76f,.46f),v(.86f,.62f,.36f),su);a.rug=.13f+.07f*ss(.35f,.75f,su)+.10f*ri;{float r=sqrtf(x.y*x.y+x.z*x.z);a.rug+=.06f*noise(v(r*190,1,2));}nn=mt_relevo(MT_ALUMINIO,mul(x,1.3f),n,.00045f,fmaxf(.0015f,pix*1.5f));}
  else if(id==2){a=mt_material(MT_ALUMINIO,mul(x,2));a.cor=v(.60f,.62f,.66f);nn=mt_relevo(MT_ALUMINIO,mul(x,2),n,.002f,fmaxf(.001f,pix));}
  else if(id==3){a=mt_material(MT_TINTA,mul(x,2.2f));a.cor=mixv(mul(a.cor,.16f),v(.03f,.035f,.042f),.6f);float q=ss(.965f,1.0f,1-fabsf(d_lab(mad(x,n,-.02f))+.02f)*30);a.cor=mixv(a.cor,v(.4f,.4f,.42f),q*.0f);nn=mt_relevo(MT_TINTA,x,n,.004f,fmaxf(.001f,pix));}
  else{a.cor=mul(v(.10f,.105f,.115f),.6f+.7f*fbm(v(x.x*2,1,x.z*2),4));a.rug=.20f+.25f*fbm(v(x.x*5,4,x.z*5),3);a.metal=0;a.emis=v(0,0,0);a.forca=0;float g1=fabsf(x.x/1.1f-floorf(x.x/1.1f+.5f))*1.1f,g2=fabsf(x.z/1.1f-floorf(x.z/1.1f+.5f))*1.1f;a.cor=mul(a.cor,.3f+.7f*ss(.004f,.012f,fminf(g1,g2)));}
  Painel Pn[2]={mt_painel(v(-3.0f,3.4f,-3.0f),v(0,0,0),1.2f,1.8f,v(12.5f,11.6f,10.4f)),mt_painel(v(3.6f,1.2f,-1.2f),v(0,0,0),.7f,1.9f,v(4.0f,6.4f,11.0f))};float sp[2]={1,1};if(!nivel)for(int i=0;i<2;i++){V l=sub(Pn[i].c,x);float D=len(l);sp[i]=lz_sombra(d_lab,mad(x,n,.01f),mul(l,1/D),D*.8f,.15f,24);}
  Lamp K[1]={{v(0,cl(x.y,-.8f,.8f),cl(x.z,-.8f,.8f)),v(0,0,0),-2,mul(v(.45f,.22f,1.3f),.16f*GLOW)}};c=mt_ilumina(a,x,nn,d,Pn,2,sp,K,1,0,v(.05f,.06f,.08f),v(.025f,.025f,.03f),oc);
  if(nivel<2&&(id==1||id==2||id==0)){V r=lz_espelho(d,norm(mixv(nn,n,.8f)));if(dot(r,n)>0){float t2;V e2=lab(mad(x,n,.006f),r,px*2,nivel+1,jit,&t2);float fr=id==0?mt_fresnel_agua(-dot(nn,d),1.5f)*.8f:.72f;c=add(c,mul(had(e2,id==1?v(.96f,.76f,.46f):v(.7f,.72f,.75f)),fr*(id==0?1:ss(.42f,.08f,a.rug))));}}
  c=mixv(fundo,c,expf(-fmaxf(tt-4,0)*.16f));}
 // luz fraca no vão: fios finos que aparecem e somem
 if(GLOW>0&&fabsf(d.x)>1e-5f){float a=(-GAP-p.x)/d.x,b=(GAP-p.x)/d.x;if(a>b){float q=a;a=b;b=q;}a=fmaxf(a,0);b=fminf(b,*t);if(b>a){if(b-a>3)b=a+3;int N=nivel?8:22;float h=(b-a)/N;for(int i=0;i<N;i++){V x=mad(p,d,a+(i+jit)*h);float q=fmaxf(fabsf(x.y),fabsf(x.z));if(q>.95f)continue;float u=x.x/GAP,f=noise(v(x.y*7+noise(v(x.y*3,x.z*3,TT_*.8f))*3,x.z*7,TT_*1.1f)),g=ss(.55f,.82f,f);float w=cosf(u*MT_PI*.5f);c=add(c,mul(v(.40f,.24f,1.25f),GLOW*w*w*(.14f+1.6f*g*g)*ss(.95f,.75f,q)*h));}}}
 return c;}
// ---------------------------------------------------------------- PORTA: uma boca de um metro dentro de uma sala
static V BOCA;static int SID;
static float d_sala(V p){float m=p.y;int id=0;float w=-p.z; // parede em z = 0, câmera em z < 0
 V q=v(p.x+.62f,p.y-1.05f,p.z);float vao=fm_caixa(q,v(.46f,1.10f,.30f),.005f);float pa=fmaxf(w,-vao);if(pa<m){m=pa;id=1;}
 {float b=fm_caixa(v(p.x,p.y-.07f,p.z+.012f),v(9,.07f,.016f),.006f);b=fmaxf(b,-(fabsf(p.x+.62f)-.53f>0?-(fabsf(p.x+.62f)-.53f):.1f));if(fabsf(p.x+.62f)<.53f)b=fmaxf(b,.53f-fabsf(p.x+.62f));if(b<m){m=b;id=2;}}
 {float o=fm_caixa(q,v(.535f,1.175f,.035f),.010f),i=fm_caixa(q,v(.435f,1.075f,.2f),.004f);V s=v(0,0,0);(void)s;float mo=fmaxf(o,-i);if(mo<m){m=mo;id=2;}}
 {V k=v(q.x,q.y,p.z-.035f);float f=fm_caixa(k,v(.43f,1.07f,.022f),.004f);V r=v(fabsf(k.x)-.20f,fabsf(k.y-.02f)-.50f,k.z+.022f);float a=fm_caixa(r,v(.155f,.40f,.012f),.004f),b=fm_caixa(r,v(.115f,.36f,.016f),.012f);f=fmaxf(f,-a);f=fminf(f,fmaxf(b,-k.z-.030f));if(f<m){m=f;id=3;}
  V h=v(k.x-.355f,k.y+.03f,k.z+.055f);float g=fm_cilindro(v(h.x,h.z-.028f,h.y),.027f,.006f,.003f);g=fminf(g,fm_barra(h,v(0,0,.03f),v(0,0,-.022f),.010f,.010f));g=fm_une(g,fm_barra(h,v(0,0,-.022f),v(-.11f,0,-.026f),.011f,.009f),.008f);if(g<m){m=g;id=4;}}
 SID=id;return m;}
static V sala_ponto(V p,V d,float px,int nivel,float*t);
static V sala(V p,V d,float px,int nivel,float*t){ // primeiro a boca, depois a sala
 float R0=RA_+LW*.5f,t2;float h=pl_bola(p,d,BOCA,R0,&t2);float tt=.02f,lim=h>0?h:16;int ok=0;for(int i=0;i<150&&tt<lim;i++){float m=d_sala(mad(p,d,tt));if(m<.0007f*(1+tt)){ok=1;break;}tt+=m*.9f;}
 if(ok||h<=0){*t=ok?tt:30;if(!ok)return v(.01f,.012f,.016f);V x=mad(p,d,tt);return sala_ponto(x,d,px*tt,nivel,t);}
 V P=sub(mad(p,d,h),BOCA),Po,Do;int s=raio(mul(norm(P),R0),lde(R0),d,&Po,&Do,0);*t=h;if(s<0)return mul(le_la(Do,px*1.1f),2.1f);
 V x0=add(BOCA,Po);tt=.01f;for(int i=0;i<130&&tt<16;i++){float m=d_sala(mad(x0,Do,tt));if(m<.0009f*(1+tt)){float z;return sala_ponto(mad(x0,Do,tt),Do,px*(h+tt),nivel+1,&z);}tt+=m*.9f;}return v(.01f,.012f,.016f);}
static V sala_ponto(V x,V d,float pix,int nivel,float*t){(void)t;d_sala(x);int id=SID;float e=fmaxf(.0008f,pix*.7f);V n=norm(v(d_sala(v(x.x+e,x.y,x.z))-d_sala(v(x.x-e,x.y,x.z)),d_sala(v(x.x,x.y+e,x.z))-d_sala(v(x.x,x.y-e,x.z)),d_sala(v(x.x,x.y,x.z+e))-d_sala(v(x.x,x.y,x.z-e)))),nn=n;float oc=nivel?.85f:lz_oclusao(d_sala,x,n,.35f);Mat a={v(.5f,.5f,.5f),.8f,0,0,v(0,0,0)};
 if(id==0){float g=fbm(v(x.x*1.1f,2,x.z*1.1f),5),f=noise(v(x.x*3.4f,1,x.z*44)),f2=noise(v(x.x*.9f+floorf(x.z/.16f)*7.3f,floorf(x.z/.16f)*3.1f,x.z*9));float j=fabsf(x.z/.16f-floorf(x.z/.16f+.5f))*.16f,jx=x.x+h01((int)floorf(x.z/.16f),3,4)*1.7f,k=fabsf(jx/1.7f-floorf(jx/1.7f+.5f))*1.7f;a.cor=mul(mixv(v(.13f,.070f,.036f),v(.26f,.150f,.078f),f2),.72f+.5f*f);a.cor=mul(a.cor,mx(.22f,.62f,ss(.001f,.004f,pix))+mx(.78f,.38f,ss(.001f,.004f,pix))*ss(.0005f,.005f+pix*1.6f,fminf(j,k)));a.rug=.22f+.22f*g+.10f*f;}
 else if(id==1){float g=fbm(v(x.x*1.7f,x.y*1.7f,1),5),f=noise(mul(x,160))*.5f+noise(mul(x,70))*.5f;a.cor=mul(mixv(v(.150f,.190f,.215f),v(.205f,.245f,.265f),g),.92f+.16f*f);a.rug=.86f;nn=norm(add(n,mul(v(noise(mul(x,120))-.5f,noise(add(mul(x,120),v(5,5,5)))-.5f,0),.16f*ss(.004f,.001f,pix))));}
 else if(id==4){a=mt_material(MT_ALUMINIO,mul(x,3));a.cor=v(.82f,.62f,.34f);a.rug=.20f+.15f*fbm(mul(x,40),3);}
 else{float g=fbm(v(x.x*9,x.y*1.1f,x.z*9),4),f=noise(v(x.x*95,x.y*2.6f,3)),an=sinf((x.x+.10f*fbm(v(x.x*3,x.y*.8f,2),4))*70);if(id==3){a.cor=mixv(v(.20f,.095f,.042f),v(.36f,.19f,.090f),.5f*g+.28f*f+.22f*(.5f+.5f*an));a.rug=.36f+.22f*f;}else{a.cor=mul(v(.66f,.64f,.60f),.9f+.14f*fbm(mul(x,8),4));a.rug=.42f;}float su=ss(.25f,.02f,x.y);a.cor=mul(a.cor,1-.28f*su*fbm(mul(x,13),3));}
 Painel Pn[1]={mt_painel(v(-2.3f,3.0f,-2.6f),v(-.5f,1,0),.55f,.55f,v(5.0f,4.1f,3.0f))};float sp[1]={1};if(!nivel){V l=sub(Pn[0].c,x);float D=len(l);V ld=mul(l,1/D);sp[0]=lz_sombra(d_sala,mad(x,n,.01f),ld,D*.8f,.12f,26);V o=sub(BOCA,x);float k=dot(o,ld),q=sqrtf(fmaxf(dot(o,o)-k*k,0));if(k>0)sp[0]*=.45f+.55f*ss(RA_*.75f,RA_*1.25f,q);}
 float pul=1;Lamp K[1]={{BOCA,v(0,0,0),-2,mul(v(3.9f,2.1f,.82f),pul)}};V cc=mt_ilumina(a,x,nn,d,Pn,1,sp,K,1,0,v(.030f,.036f,.050f),v(.028f,.018f,.010f),oc);
 if(id==0&&nivel==0){V m=norm(v(.018f*(noise(v(x.x*7,1,x.z*9))-.5f),1,.018f*(noise(v(x.x*7,8,x.z*9))-.5f))),r=lz_espelho(d,m);float t2;V e2=sala(mad(x,n,.006f),r,pix*.5f,1,&t2);cc=add(cc,mul(e2,mt_fresnel_agua(-dot(d,m),1.5f)*(1-a.rug)*1.05f));}
 return cc;}
// ---------------------------------------------------------------- CENA
static V cena(V P,V d,float px,float pe,float jit,float*t,int*ob,int*lado,V*dir){*ob=0;if(lado)*lado=0;
 if((M<10||M==11))return espaco(d,px,pe,t,ob,lado,dir);if(M==10){*t=1e6f;return ce_via(d,px,1.9f);}if(M==20)return malha(P,d,px,jit,t);if(M==30)return papel(P,d,px,t);if(M==40)return bolas(P,d,px,t);if(M==50)return lab(P,d,px,0,jit,t);return sala(P,d,px,0,t);}
static void monta(Shot*S,float s,V*P,V*F,V*R_,V*U){float e=(s-S->t0)/(S->t1-S->t0),k=e<0?e*.4f:e>1?1+(e-1)*.4f:cm_suave(e);EP=cl(e,0,1);TT_=s;M=(int)S->modo;Q=mx(S->q0,S->q1,cl(k,0,1));
 *P=v(mx(S->x0,S->x1,k),mx(S->y0,S->y1,k),mx(S->z0,S->z1,k));V al=v(mx(S->a0,S->a1,k),mx(S->b0,S->b1,k),mx(S->c0,S->c1,k));RA_=1;CURTO=0;GLOW=0;COMAS=0;SOL=M==9?norm(v(.55f,.42f,.25f)):norm(v(-.72f,.42f,-.52f));float giro=0;
 if(M==3){float l=mx(S->x0,S->x1,e);V n=norm(v(S->y0,S->z0,-1));float dr,r=rde(l,&dr);*P=mul(n,r);CL_=l;V f=mul(n,l>=0?-1:1);V up=norm(v(.25f*sinf(s*.5f),1,0)),r0=norm(cross(up,mul(n,-1))),u0=cross(mul(n,-1),r0);V ds=norm(add(f,add(mul(r0,S->a0),mul(u0,mx(S->b0,S->b1,k)))));*F=ds;*R_=norm(mad(r0,ds,-dot(r0,ds)));*U=norm(mad(mad(u0,ds,-dot(u0,ds)),*R_,-dot(u0,*R_)));}
 else{*F=norm(sub(al,*P));V r=norm(cross(v(0,1,0),*F)),u=cross(*F,r);giro=(M<10||M==11)?.05f*sinf(s*.31f):0;float a=cosf(giro),b=sinf(giro);*R_=add(mul(r,a),mul(u,b));*U=sub(mul(u,a),mul(r,b));}
 pl_poe(&PT,v(-27,-20,46),17,-52+s*.8f,23.4f);
 if(M==0||M==1||M==6||M==7||M==8)RA_=Q;if(M==7)PT.c=v(0,0,-4000);if(M==4){GLOW=Q;}if(M==5){GLOW=Q*(.55f+.9f*noise(v(s*5,1,1)));RA_=1-.10f*EP+.035f*sinf(s*17)*EP+.05f*(noise(v(s*6,2,2))-.5f);}
 if(M==6){SOL=norm(v(-.72f,.42f,-.52f));}
 if(M==1||M==9||M==11)COMAS=1;VIRA=M==2||M==9;
 if(M==8)pl_poe(&PJ,v(-3,-9,46),24,40+s*3,3.1f);
 if((M<10||M==11)&&M!=3){float r=len(*P);CL_=(M==2||M==9?-1:1)*lde(fmaxf(r,RA_*1.001f));}
 if(M==20){NECK=mx(S->q0,S->q1,ss(.12f,.95f,EP));PULSO=S->c0!=S->c1?0:9;FAISCA=0;if(S->a1>.5f){PULSO=mx(2.6f,0,ss(0,.62f,EP));FAISCA=1-.0f*EP;if(EP>.62f)FAISCA=1+2.2f*ss(.62f,.72f,EP)*ss(.98f,.74f,EP)-.95f*ss(.78f,1,EP);}*F=norm(sub(v(0,S->b0+(S->b1-S->b0)*k,0),*P));V r=norm(cross(v(0,1,0),*F));*R_=r;*U=cross(*F,r);}
 if(M==30){DOBRA=S->q1>.5f?ss(0,.66f,EP):Q;TUBO=S->q1>.5f?ss(.58f,.86f,EP):0;float z,y,nz,ny;pl_poe(&PT,v(-.60f,.27f,-L1+.75f),.24f,-52+s*6,12);TERRA=PT.c;folha_pt(L1+LB+L2-.75f,&z,&y,&nz,&ny);CENTRO=v(.52f,y+ny*.20f,z+nz*.20f);LUZS=0;}
 if(M==40){BA=v(-.55f,1.70f,0);BB=v(.55f,-.72f,0);SOL=norm(v(-.8f,.55f,-.7f));}
 if(M==50){GAP=.085f;GLOW=Q;}
 if(M==60){CURTO=1;RA_=.5f;LW=.42f;BOCA=v(.42f,1.15f+.02f*sinf(s*1.3f),-1.05f);}}
int main(int ac,char**av){int W=atoi(av[1]),H=atoi(av[2]),f0=atoi(av[3]),f1=atoi(av[4]),stp=atoi(av[5]);(void)ac;
 static Shot S[64];int ns=0;{FILE*g=fopen(av[6],"r");char ln[512];while(fgets(ln,512,g)){if(ln[0]=='#')continue;float*z=(float*)&S[ns];int k=0;char*tk=strtok(ln," \t\n");while(tk&&k<18){z[k++]=atof(tk);tk=strtok(0," \t\n");}if(k==18)ns++;}fclose(g);}
 ce_abre();PT=pl_abre(PL_TERRA);PJ=pl_abre(PL_JUPITER);prepara_la();size_t N=(size_t)W*H;float*im=malloc(N*12),*z=malloc(N*4),*z2=malloc(N*4),*im2=malloc(N*12),*pe=malloc(N*4);V*DI=malloc(N*sizeof(V));signed char*LA=malloc(N);unsigned char*ob=malloc(N),*o=malloc(N*3);
 for(int fr=f0;fr<f1;fr+=stp){float s=fr/30.f;int k=0;while(k<ns-1&&s>=S[k+1].t0-1e-4f)k++;Shot*Sh=&S[k];double t0_=omp_get_wtime();float px=2*tanf(Sh->fov*.5f*M_PI/180)/H;
  NtCam K3[3];for(int q=2;q>=0;q--){V P,F,R,U;monta(Sh,s+(q==1?-1:q==2?1:0)/60.f,&P,&F,&R,&U);K3[q]=nt_cam(P,F,R,U,px);}
  V P=K3[0].P,F=K3[0].F,R=K3[0].R,U=K3[0].U;CP=P;CF=F;CR=R;CU=U;
  if(COMAS){if(M==1){V c=mad(P,F,mx(1.50f,1.62f,EP));c=add(c,add(mul(R,mx(.10f,.03f,EP)),mul(U,mx(-.30f,-.24f,EP))));a_poe(c,.27f,add(mul(F,1),mul(R,.10f)),add(mul(U,1),mul(R,.20f+.10f*EP)));}else if(M==11){V c=mad(P,F,mx(.84f,.50f,cm_suave(EP)));c=add(c,add(mul(R,mx(-.05f,.0f,EP)),mul(U,mx(-.15f,-.165f,EP))));a_poe(c,.30f,add(mul(F,-1),mul(R,mx(.35f,.05f,EP))),add(mul(U,1),mul(R,.16f)));}else{V c=mad(P,F,2.6f);c=add(c,add(mul(R,mx(-.30f,-.18f,EP)),mul(U,-.42f)));a_poe(c,.24f,add(mul(F,.8f),mul(R,.5f)),add(mul(U,1),mul(R,-.35f+.15f*EP)));}}
  if(M==11)ce_vira(266.4f,-29,norm(v(.25f,.12f,-1)),50);else if(M==2||M==9)ce_vira(266.4f,-29,norm(v(-.10f,.05f,-1)),-58);else if(M==7)ce_vira(266.4f,-29,norm(v(0,-.04f,1)),40);else if(M<8||M==11)ce_vira(266.4f,-29,norm(v(.30f,.10f,1)),62);else if(M==10)ce_vira(266.4f,-29,v(0,0,1),58);else ce_vira(83.8f,-1,norm(v(0,.1f,1)),20);
  LUZS=0;
  {if(M==30&&Sh->q0==Sh->q1&&Sh->q0>.001f&&Sh->q0<.01f){LUZS=1;float zz,y,nz,ny;folha_pt(.75f+4.1f*EP*.36f,&zz,&y,&nz,&ny);PONTO=v(-.16f+.10f*EP,y+.055f,zz);}}
  #define RAIO(X,Y) norm(add(F,add(mul(R,((X)-W*.5f)*px),mul(U,(H*.5f-(Y))*px))))
  int esp=(M<10||M==11);
  if(esp){
   #pragma omp parallel for schedule(dynamic,4)
   for(int y=0;y<H;y++)for(int x=0;x<W;x++){int i=y*W+x;V a,b;LA[i]=raio(P,CL_,RAIO(x+.5f,y+.5f),&a,&b,0);DI[i]=b;}
   #pragma omp parallel for
   for(int y=0;y<H;y++)for(int x=0;x<W;x++){int i=y*W+x,a=x<W-1?i+1:i-1,b=y<H-1?i+W:i-W;float e=px*.7f;if(LA[a]==LA[i])e=fmaxf(e,len(sub(DI[a],DI[i])));else e=fmaxf(e,px*8);if(LA[b]==LA[i])e=fmaxf(e,len(sub(DI[b],DI[i])));else e=fmaxf(e,px*8);pe[i]=fminf(e,.5f);}}
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){int i=y*W+x,w;JIT=GLOW>0&&esp?.3f+.7f*h01(x,y,fr+9):1;V d=RAIO(x+.5f,y+.5f);float t;V c=cena(P,d,px,esp?pe[i]:px,h01(x,y,fr),&t,&w,0,0);im[i*3]=c.x;im[i*3+1]=c.y;im[i*3+2]=c.z;z[i]=t*dot(d,F);ob[i]=w;}
  memcpy(im2,im,N*12);memcpy(z2,z,N*4);
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){int i=y*W+x,q=nt_borda(im2,z2,W,H,x,y);if(M==20||M==50)q=q>3?3:q;if(!q)continue;
   #define TT(c) mul(c,1/(1+fmaxf((c).x,fmaxf((c).y,(c).z))))
   V m=v(im2[i*3],im2[i*3+1],im2[i*3+2]);m=TT(m);for(int k=0;k<q;k++){float t;int w;V c=cena(P,RAIO(x+nt_sx(k),y+nt_sy(k)),px,esp?pe[i]:px,h01(x,y,fr*5+k+1),&t,&w,0,0);m=add(m,TT(c));}m=mul(m,1.f/(q+1));m=mul(m,1/(1-fminf(fmaxf(m.x,fmaxf(m.y,m.z)),.98f)));im[i*3]=m.x;im[i*3+1]=m.y;im[i*3+2]=m.z;}
  if(M==8){ // o planeta vira o próprio negativo, de cima para baixo
   float lin=mx(-.15f,1.25f,ss(.30f,.72f,EP));
   #pragma omp parallel for
   for(int y=0;y<H;y++)for(int x=0;x<W;x++){int i=y*W+x;if(ob[i]!=1&&z[i]>1e5f)continue;if(ob[i]!=1)continue;float u=(float)y/H+.02f*sinf(x*6.f/W+s*3),m=ss(lin+.012f,lin-.012f,u),f=expf(-powf((u-lin)*60,2));float*c=im+i*3;float a=mt_aces(c[0]*1.1f),b=mt_aces(c[1]*1.1f),e=mt_aces(c[2]*1.1f);float li=ss(.01f,.10f,.3f*a+.6f*b+.1f*e);V n=v(powf(1-a,1.6f)*.50f,powf(1-b,1.8f)*.34f,powf(1-e,1.2f)*1.05f);n=mul(n,li);c[0]=mx(c[0],n.x,m)+f*.8f;c[1]=mx(c[1],n.y,m)+f*.5f;c[2]=mx(c[2],n.z,m)+f*1.6f;}}
  if(esp)estrelas(im,ob,W,H,P,CL_,F,R,U,px,M==8?.15f:M==7?2.6f:1.3f,M==2||M==3||M==9?1.0f:1.9f);
  if(M==10)ce_estrelas(im,z,W,H,F,R,U,px,1e5f,1.1f,8.6f,0);if(M==40){ce_estrelas(im,z,W,H,F,R,U,px,1e5f,.25f,7.5f,0);po_solto(im,z,W,H,P,F,R,U,px,s);}
  if(M==6){float fl=ss(.80f,.90f,EP)*ss(1,.91f,EP);if(fl>0){V q=sub(v(0,0,0),P);float b=dot(q,F);float X=dot(q,R)/(b*px)+W*.5f,Y=H*.5f-dot(q,U)/(b*px),K=W/1080.f;for(int y=0;y<H;y++)for(int x=0;x<W;x++){float dx=(x-X)/K,dy=(y-Y)/K,r=sqrtf(dx*dx+dy*dy);if(r>420)continue;float w=fl*(7*expf(-r*r/180)+.55f*expf(-r/46)+.35f*expf(-fabsf(dy)/2.2f)*expf(-fabsf(dx)/110));float*a=im+(y*W+x)*3;a[0]+=w;a[1]+=w*.78f;a[2]+=w*.48f;}}}
  if(M==60)nt_luz(im,z,W,H,px,.9f,12,1,.35f);if(M==30)nt_luz(im,z,W,H,px,.8f,14,.8f,.25f);
  if(M==30)mt_foco(im,z,W,H,len(sub(v(0,.4f,-.9f),P)),W*.010f,W*.012f);if(M==50)mt_foco(im,z,W,H,fmaxf(len(P)-.9f,.35f),W*.006f,W*.012f);if(M==60)mt_foco(im,z,W,H,len(sub(v(-.1f,1.1f,-.6f),P)),W*.008f,W*.007f);if(M==1)mt_foco(im,z,W,H,2.2f,W*.0025f,W*.003f);
  nt_movimento(im,z,W,H,K3[0],K3[1],K3[2],.5f,0);Cor cg=M==2||M==9||M==60||M==30?MT_COR_QUENTE:M==50||M==20?MT_COR_FRIA:MT_COR_NEUTRA;if(M==10)cg.vinheta=.10f;cg.grao=.006f;mt_final(im,o,W,H,cg,fr);
  if(getenv("CONTA"))fprintf(stderr,"%d modo %d: %.1f s\n",fr,M,omp_get_wtime()-t0_);fwrite(o,1,N*3,stdout);fflush(stdout);}
 return 0;}
