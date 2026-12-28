// Modelo de materiais: sonda pousada à beira de um lago em Titã. Usa as 10 técnicas de ferramentas/materiais.h.
// uso: ./esp largura altura quadro0 quadro1 passo planos.txt -> rgb24 no stdout · modo 10 no planos.txt (ou ANTES=1) mostra a mesma cena com a luz simples de antes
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
typedef struct{float t0,t1,mode,a0,a1,b0,b1,c0,c1,d0,d1,e0,e1,f0,f1,fov;}Shot;
static float TS;static int ANTES;static V CAM;
enum{M_CHAO=1,M_PEDRA,M_OURO,M_BRANCO,M_METAL,M_PRETO,M_LENTE,M_RADIADOR};
#define SX .10f
#define SZ .25f
// ---------- terreno: praia que desce para o lago (água em y = 0, margem perto de z = -1.3)
static inline float chao(float x,float z){float s=z+1.35f+.30f*sinf(x*1.3f+.6f)+.35f*(noise(v(x*.8f,3,z*.8f))-.5f);return (s>0?.10f*s:.24f*s/(1-.22f*s))+.10f*(noise(v(x*1.7f,9,z*1.7f))-.5f)*ss(-3,1,s)+.035f*(noise(v(x*5.f,1,z*5.f))-.5f);}
static float CY; // altura do chão sob a sonda
static inline float cil(V p,float r,float h,float b){float x=sqrtf(p.x*p.x+p.z*p.z)-r+b,y=fabsf(p.y)-h+b;return fminf(fmaxf(x,y),0)+sqrtf(fmaxf(x,0)*fmaxf(x,0)+fmaxf(y,0)*fmaxf(y,0))-b;}
static inline float caixa(V p,V b,float r){V q=v(fabsf(p.x)-b.x+r,fabsf(p.y)-b.y+r,fabsf(p.z)-b.z+r);return len(v(fmaxf(q.x,0),fmaxf(q.y,0),fmaxf(q.z,0)))+fminf(fmaxf(q.x,fmaxf(q.y,q.z)),0)-r;}
static inline float seg(V p,V a,V b,float r){V q=sub(p,a),e=sub(b,a);float h=cl(dot(q,e)/dot(e,e),0,1);return len(mad(q,e,-h))-r;}
static inline float hexa(V p,float r,float h,float b){float x=fabsf(p.x),z=fabsf(p.z);float q=fmaxf(x*.866025f+z*.5f,z)-r+b,y=fabsf(p.y)-h+b;return fminf(fmaxf(q,y),0)+sqrtf(fmaxf(q,0)*fmaxf(q,0)+fmaxf(y,0)*fmaxf(y,0))-b;}
#define C_(d,m) {float _d=(d);if(_d<r){r=_d;M=m;}}
static float sonda(V p,int*mm){V o=v(p.x-SX,p.y-CY,p.z-SZ);float b=len(sub(o,v(0,1.05f,0)))-1.42f;if(b>.35f){*mm=0;return b;}int M=0;float r=9;
 float cs=.9211f,sn=.3894f;o=v(o.x*cs-o.z*sn,o.y,o.x*sn+o.z*cs); // giro de 22 graus
 C_(hexa(sub(o,v(0,.86f,0)),.47f,.23f,.035f),M_OURO);C_(cil(sub(o,v(0,1.115f,0)),.50f,.022f,.008f),M_METAL);C_(cil(sub(o,v(0,.615f,0)),.44f,.018f,.008f),M_METAL);
 C_(caixa(sub(o,v(-.20f,1.22f,-.10f)),v(.13f,.085f,.15f),.015f),M_BRANCO);C_(caixa(sub(o,v(.24f,1.185f,.10f)),v(.12f,.05f,.12f),.012f),M_PRETO);
 {V q=sub(o,v(.12f,1.20f,-.10f));C_(cil(q,.035f,.20f,.006f),M_METAL);q=sub(o,v(.12f,1.62f,-.12f));float c=cosf(-.75f),s=sinf(-.75f);q=v(q.x,q.y*c-q.z*s,q.y*s+q.z*c);float R_=.62f;V k=sub(q,v(0,.46f,0));float sh=fabsf(len(k)-R_)-.008f;C_(fmaxf(sh,q.y-.045f),M_BRANCO);C_(seg(q,v(0,-.14f,0),v(0,.22f,0),.012f),M_METAL);C_(cil(sub(q,v(0,.23f,0)),.045f,.018f,.006f),M_PRETO);
  for(int i=0;i<3;i++){float a=i*2.094f+.4f;C_(seg(q,v(.36f*cosf(a),.02f,.36f*sinf(a)),v(0,.22f,0),.0055f),M_METAL);}}
 C_(seg(o,v(-.36f,1.1f,.2f),v(-.40f,1.95f,.24f),.007f),M_METAL);
 {float a=atan2f(o.z,o.x)+.52f,s=2.0943951f;a-=s*floorf(a/s+.5f);float q=sqrtf(o.x*o.x+o.z*o.z);V e=v(q*cosf(a),o.y,q*sinf(a));C_(seg(e,v(.42f,.80f,0),v(.92f,.10f,0),.024f),M_METAL);C_(seg(e,v(.42f,.64f,.13f),v(.80f,.27f,0),.013f),M_METAL);C_(seg(e,v(.42f,.64f,-.13f),v(.80f,.27f,0),.013f),M_METAL);C_(seg(e,v(.62f,.52f,0),v(.80f,.27f,0),.034f),M_OURO);C_(cil(sub(e,v(.93f,.055f,0)),.135f,.030f,.022f),M_METAL);}
 for(int i=-1;i<=1;i+=2){V q=sub(o,v(i*.21f,.86f,-.52f));V z=v(q.x,q.z,q.y);C_(cil(z,.078f,.055f,.012f),M_PRETO);C_(cil(v(z.x,z.y+.052f,z.z),.060f,.010f,.006f),M_LENTE);}
 C_(caixa(sub(o,v(0,.86f,-.475f)),v(.075f,.10f,.03f),.01f),M_RADIADOR);
 *mm=M;return r;}
static float ID;
#pragma omp threadprivate(ID)
static float mapa(V p,int*m){float id=0,h=p.y>1.2f?p.y-.9f:p.y-chao(p.x,p.z),r=h*.80f;*m=M_CHAO;if(h<.75f){V q=v(p.x,h,p.z);float a=mt_pedras(q,.46f,.62f,11,&id);if(a*.85f<r){r=a*.85f;*m=M_PEDRA;ID=id;}float b=mt_pedras(v(q.x+.13f,q.y,q.z+.07f),.155f,.70f,41,&id);if(b*.85f<r){r=b*.85f;*m=M_PEDRA;ID=id+.37f;}if(h<.10f){float c=mt_pedras(v(q.x+.03f,q.y,q.z+.02f),.055f,.60f,71,&id);if(c*.85f<r){r=c*.85f;*m=M_PEDRA;ID=id+.71f;}}}
 int k;float s=sonda(p,&k);if(s<r){r=s;*m=k;}return r;}
static float marcha(V p,V d,float t,float tm,int n,int*m){for(int i=0;i<n&&t<tm;i++){float s=mapa(mad(p,d,t),m);if(s<.0005f*t+.0003f)return t;t+=s;}return t<tm&&n<70?t:-1;}
static V normal(V p,float e){int k;V a=v(1,-1,-1),b=v(-1,-1,1),c=v(-1,1,-1),f=v(1,1,1);return norm(add(add(mul(a,mapa(mad(p,a,e),&k)),mul(b,mapa(mad(p,b,e),&k))),add(mul(c,mapa(mad(p,c,e),&k)),mul(f,mapa(mad(p,f,e),&k)))));}
static float sombra(V p,V l,float tm,float dur){float r=1,t=.02f;int k;for(int i=0;i<26&&t<tm;i++){float s=mapa(mad(p,l,t),&k);r=fminf(r,dur*s/t);if(r<.01f)return 0;t+=cl(s,.018f,.22f);}return ss(0,1,r);}
static float oclusao(V p,V n){float o=0,w=1;int k;for(int i=1;i<=4;i++){float h=.035f*i*i*.8f;o+=(h-fminf(mapa(mad(p,n,h),&k),h))*w;w*=.62f;}return cl(1-2.6f*o,0,1);}
// ---------- luz da cena
static Painel PN[2];static Lamp LP[3];static V CIMA,BAIXO;
static void luzes(void){PN[0]=mt_painel(v(-3.4f,4.6f,-1.6f),v(.1f,.8f,0),1.7f,1.3f,v(5.6f,3.7f,2.05f));PN[1]=mt_painel(v(3.6f,2.2f,2.4f),v(.1f,.9f,0),.5f,1.5f,v(4.2f,2.0f,.85f));
 float cs=.9211f,sn=-.3894f;for(int i=0;i<2;i++){float x=(i?.21f:-.21f),z=-.60f;LP[i].p=v(SX+x*cs-z*sn,CY+.86f,SZ+x*sn+z*cs);V d=v(x*.35f,-.28f,-1);LP[i].dir=norm(v(d.x*cs-d.z*sn,d.y,d.x*sn+d.z*cs));LP[i].cone=.80f;LP[i].cor=v(6.0f,8.6f,10.5f);}
 float pisca=ss(.55f,1,sinf(TS*4.2f)*.5f+.5f);LP[2].p=v(SX-.52f,CY+1.98f,SZ+.05f);LP[2].dir=v(0,-1,0);LP[2].cone=-1;LP[2].cor=mul(v(2.6f,.18f,.08f),pisca);
 CIMA=v(.135f,.088f,.052f);BAIXO=v(.030f,.018f,.011f);}
static V ceu(V d){float y=d.y;V c=mixv(v(.34f,.180f,.074f),v(.060f,.034f,.022f),ss(-.02f,.70f,y));float n=fbm(v(d.x*2.2f/(fabsf(y)+.25f),y*5,d.z*2.2f/(fabsf(y)+.25f)+TS*.01f),4);c=mul(c,.72f+.55f*n);float s=cl(dot(d,norm(v(-.45f,.30f,.84f))),0,1);return add(c,mul(v(1.0f,.55f,.22f),.60f*powf(s,9)));}
static float dvapor(V q){float r=0;V c[2]={v(-1.05f,0,-.55f),v(1.18f,0,.75f)};for(int i=0;i<2;i++){float h=q.y;if(h<-.05f||h>2.6f)continue;float x=q.x-c[i].x-.16f*h*sinf(h*1.7f-TS*.6f+i),z=q.z-c[i].z-.10f*h,w=.10f+.20f*h,g=(x*x+z*z)/(w*w);if(g>5)continue;float n=fbm(v(q.x*3.4f+i*7,q.y*2.6f-TS*.85f,q.z*3.4f),4);r+=expf(-g)*cl((n-.36f)*4.2f,0,1)*2.6f*expf(-h*.75f);}
 float y=q.y;if(y<.55f&&y>-.02f){float n=fbm(v(q.x*1.1f+TS*.10f,y*3.0f,q.z*1.1f),3);r+=.42f*cl((n-.42f)*3.5f,0,1)*expf(-y*6);}return r+.012f;}
static V sombreia(V p,V d,float t,int m,int nivel){ // nivel 0 = principal, 1 = debaixo d'água ou reflexo
 float e=fmaxf(.0009f,t*.0006f);V n=normal(p,e*1.2f);
 if(ANTES){V a=m==M_CHAO?v(.40f,.28f,.17f):m==M_PEDRA?mul(v(.40f,.32f,.25f),.7f+.6f*ID):m==M_OURO?v(.85f,.55f,.18f):m==M_BRANCO?v(.75f,.74f,.70f):m==M_METAL?v(.55f,.56f,.58f):m==M_LENTE?v(1,1,1):v(.06f,.06f,.07f);if(m==M_LENTE)return v(3,3.6f,4);
  V l=norm(sub(PN[0].c,p)),h=norm(sub(l,d));float s=sombra(mad(p,n,.004f),l,4,9);return add(had(a,add(mul(v(1.9f,1.45f,.95f),cl(dot(n,l),0,1)*s),mul(CIMA,.9f+.3f*n.y))),mul(v(1,.8f,.6f),(m==M_OURO||m==M_METAL?.55f:.05f)*powf(cl(dot(n,h),0,1),24)*s));}
 int k=m==M_CHAO?MT_AREIA:m==M_PEDRA?MT_ROCHA:m==M_OURO?MT_OURO:m==M_BRANCO?MT_TINTA:m==M_METAL?MT_ALUMINIO:MT_BORRACHA;V q=p;if(m==M_PEDRA)q=add(p,v(ID*13,ID*5,ID*9));
 float molha=0;if(m==M_CHAO||m==M_PEDRA){molha=ss(.10f,.015f,p.y+.05f*(noise(mul(p,4))-.5f));if(p.y<0)molha=1;}
 Mat a=mt_material(k,q);if(m==M_PEDRA){V tom=mixv(v(.75f,.72f,.72f),v(1.25f,1.02f,.80f),fmodf(ID*3.7f,1));a.cor=had(a.cor,tom);}
 a.cor=mul(a.cor,mx(1,.52f,molha));a.rug=mx(a.rug,.16f+.25f*noise(mul(p,9)),molha*.85f);a.forca*=mx(1,.55f,molha);
 if(m==M_CHAO){float g=noise(v(p.x*3+2,p.y,p.z*3));a.cor=mul(a.cor,.8f+.4f*g);}
 if(m==M_LENTE){V c=v(4.6f,6.0f,7.0f);return c;} if(m==M_RADIADOR){a.cor=v(.55f,.56f,.58f);a.metal=1;a.rug=.3f;float s=fabsf(p.y*42-floorf(p.y*42)-.5f);a.cor=mul(a.cor,.25f+1.1f*ss(.08f,.22f,s));}
 float dist=len(sub(p,CAM));if(a.forca>0&&dist<14)n=mt_relevo(k,q,n,a.forca*(1-.75f*ss(3,14,dist)),fmaxf(.0010f,dist*.0007f));
 if(dot(n,d)>0)n=norm(mad(n,d,-1.05f*dot(n,d)));
 float oc=oclusao(p,n),sp[2],sl[3];V o=mad(p,n,.004f+.0006f*t);{V l=sub(PN[0].c,p);sp[0]=sombra(o,norm(l),4.5f,5);l=sub(PN[1].c,p);sp[1]=nivel?1:sombra(o,norm(l),3,5);}
 for(int i=0;i<2;i++){V l=sub(LP[i].p,p);float r=len(l);l=mul(l,1/r);sl[i]=(dot(n,l)>0&&-dot(l,LP[i].dir)>LP[i].cone)?sombra(o,l,r-.10f,16):0;}sl[2]=1;
 V c=mt_ilumina(a,p,n,d,PN,2,sp,LP,3,sl,CIMA,BAIXO,oc);
 if(p.y<0){float ca=mt_causticas(p.x,p.z,TS)*ss(0,-.06f,p.y)*expf(p.y*1.2f);c=add(c,had(a.cor,mul(v(1.5f,1.05f,.62f),ca*(.25f+.75f*sp[0])*cl(n.y,0,1))));}
 return c;}
static V cena(V p,V d,float*zz,float jit){int m;float tw=(d.y<-1e-4f&&p.y>0)?-p.y/d.y:1e9f;float ts=marcha(p,d,.02f,16,130,&m);V c;float t=16;
 if(ts>0&&ts<tw){c=sombreia(mad(p,d,ts),d,ts,m,0);t=ts;}
 else if(tw<16){V q=mad(p,d,tw);t=tw;
  if(ANTES){V n=mt_ondas(q.x,q.z,TS,.05f),r=mad(d,n,-2*dot(d,n));float f=mt_fresnel_agua(-dot(d,n),1.3f);c=add(mul(v(.10f,.055f,.028f),1),mul(ceu(r),.15f+f));}
  else{V n=mt_ondas(q.x,q.z,TS,.060f*(1-.7f*ss(3,12,tw)));V r=mad(d,n,-2*dot(d,n));if(r.y<.02f){r.y=.02f;r=norm(r);}float f=mt_fresnel_agua(-dot(d,n),1.27f);V u,fundo=v(.02f,.011f,.006f);
   if(mt_refrata(d,n,1/1.27f,&u)){float t2=marcha(q,u,.01f,3.2f,60,&m);float L_=t2>0?t2:3.2f;if(t2>0)fundo=sombreia(mad(q,u,t2),u,tw+t2,m,1);fundo=add(had(fundo,mt_absorve(v(.55f,.95f,1.55f),L_)),mul(v(.050f,.026f,.010f),1-expf(-.8f*L_)));}
   V re;int m2;float t3=marcha(mad(q,n,.01f),r,.02f,7,60,&m2);re=t3>0?sombreia(mad(q,r,t3),r,tw+t3,m2,1):ceu(r);
   for(int i=0;i<2;i++)re=add(re,mul(PN[i].cor,mt_reflexo(&PN[i],q,r,.10f)*.55f));
   c=add(mul(fundo,1-f),mul(re,f));}}
 else c=ceu(d);
 if(ts<0&&tw>16)t=16;
 {float g=1-expf(-fmaxf(t-2.5f,0)*.085f);c=mixv(c,v(.250f,.134f,.057f),g);} // névoa do horizonte
 *zz=t;return c;}
int main(int ac,char**av){int W=atoi(av[1]),H=atoi(av[2]),f0=atoi(av[3]),f1=atoi(av[4]),stp=atoi(av[5]);(void)ac;ANTES=getenv("ANTES")!=0;
 static Shot S[64];int ns=0;{FILE*g=fopen(av[6],"r");char ln[512];while(fgets(ln,512,g)){if(ln[0]=='#')continue;float*z=(float*)&S[ns];int k=0;char*tk=strtok(ln," \t\n");while(tk&&k<16){z[k++]=atof(tk);tk=strtok(0," \t\n");}if(k==16)ns++;}fclose(g);}
 CY=chao(SX,SZ)-.02f;size_t N=(size_t)W*H;float*im=malloc(N*12),*z=malloc(N*4),*z2=malloc(N*4),*im2=malloc(N*12);unsigned char*o=malloc(N*3);int w=W/2,h=H/2;float*vp=malloc((size_t)w*h*12),*vt=malloc((size_t)w*h*12),*tm=malloc((size_t)w*h*12);
 for(int fr=f0;fr<f1;fr+=stp){float s=fr/30.f;int k=0;while(k<ns-1&&s>=S[k+1].t0-1e-4f)k++;Shot*Q=&S[k];float e=cl((s-Q->t0)/(Q->t1-Q->t0),0,1);e=mx(e,e*e*(3-2*e),.6f);TS=s-Q->t0;if(!getenv("ANTES"))ANTES=Q->mode>9;luzes();
  #define I_(a) mx(Q->a##0,Q->a##1,e)
  // planos: a = x, b = altura, c = z da câmera; d = altura do alvo; e = distância do foco; f = abertura
  V P=v(I_(a),I_(b),I_(c));CAM=P;V al=v(Q->mode==1?.02f:.08f,I_(d),SZ-.2f),F=norm(sub(al,P)),R=norm(cross(v(0,1,0),F)),U=cross(F,R);float foco=I_(e),ab=I_(f),px=2*tanf(Q->fov*.5f*M_PI/180)/H;
  #define RAIO(X,Y) norm(add(F,add(mul(R,((X)-W*.5f)*px),mul(U,(H*.5f-(Y))*px))))
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){V d=RAIO(x+.5f,y+.5f);float t;V c=cena(P,d,&t,0);int i=y*W+x;im[i*3]=c.x;im[i*3+1]=c.y;im[i*3+2]=c.z;z[i]=t*dot(d,F);}
  memcpy(im2,im,N*12);memcpy(z2,z,N*4);
  // bordas: mais 3 amostras só onde a cor ou a distância muda de repente
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){int i=y*W+x;float a=0;int vz[4]={i-1,i+1,i-W,i+W};
   #define TM(j) (im2[(j)*3+1]/(1+im2[(j)*3+1]))
   for(int q=0;q<4;q++){a=fmaxf(a,fabsf(TM(i)-TM(vz[q])));if(fabsf(z2[i]-z2[vz[q]])>.05f*z2[i])a=1;}
   if(a>.055f){float sx[3]={.25f,.85f,.6f},sy[3]={.8f,.55f,.15f};V m=v(im2[i*3],im2[i*3+1],im2[i*3+2]);m=v(fminf(m.x,9),fminf(m.y,9),fminf(m.z,9));for(int q=0;q<3;q++){float t;V c=cena(P,RAIO(x+sx[q],y+sy[q]),&t,0);m=add(m,v(fminf(c.x,9),fminf(c.y,9),fminf(c.z,9)));}im[i*3]=m.x*.25f;im[i*3+1]=m.y*.25f;im[i*3+2]=m.z*.25f;}}
  if(!ANTES){ // vapor em meia resolução, com a distância de cada ponto
   #pragma omp parallel for schedule(dynamic,4)
   for(int y=0;y<h;y++)for(int x=0;x<w;x++){int X=x*2+1,Y=y*2+1;V d=RAIO(X,Y);float t=z[Y*W+X]/dot(d,F),T;V c=mt_vapor(P,d,.3f,fminf(t,7.5f),30,h01(x,y,fr),dvapor,v(.40f,.245f,.125f),LP,3,&T);int i=(y*w+x)*3;vp[i]=c.x;vp[i+1]=c.y;vp[i+2]=c.z;vt[i]=vt[i+1]=vt[i+2]=T;}
   mt_borra(vp,tm,w,h,W/1080.f*1.6f);mt_borra(vt,tm,w,h,W/1080.f*1.6f);
   #pragma omp parallel for
   for(int y=0;y<H;y++)for(int x=0;x<W;x++){float gx=cl((x+.5f)*.5f-.5f,0,w-1.001f),gy=cl((y+.5f)*.5f-.5f,0,h-1.001f);int i=gx,j=gy;gx-=i;gy-=j;for(int c=0;c<3;c++){
     #define BL(q) L(L(q[(j*w+i)*3+c],q[(j*w+i+1)*3+c],gx),L(q[((j+1)*w+i)*3+c],q[((j+1)*w+i+1)*3+c],gx),gy)
     float*u=&im[(y*W+x)*3+c];*u=*u*BL(vt)+BL(vp);}}
   mt_foco(im,z,W,H,foco,ab*W/1080.f,30*W/1080.f);}
  Cor cg=ANTES?MT_COR_NEUTRA:MT_COR_QUENTE;cg.expo=ANTES?1.0f:1.12f;mt_final(im,o,W,H,cg,fr);fwrite(o,1,N*3,stdout);fflush(stdout);}
 return 0;}
