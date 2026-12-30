// Andrômeda e a Via Láctea: galáxias com volume e poeira, choque por simulação de gravidade (partículas), céu visto de um lago, Terra, gás em choque, moeda.
// uso: ./esp largura altura quadro0 quadro1 passo planos.txt -> rgb24 no stdout. Mapas da Terra: NASA (Blue Marble e Black Marble).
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
#include "../../ferramentas/materiais.h"
#include "../../ferramentas/camera.h"
#include "../../ferramentas/luz.h"
#include "../../ferramentas/formas.h"
#define PI 3.14159265f
static inline float p2(float x){return x*x;}
static inline V ry(V p,float a){float c=cosf(a),s=sinf(a);return v(p.x*c+p.z*s,p.y,-p.x*s+p.z*c);} static inline V rx(V p,float a){float c=cosf(a),s=sinf(a);return v(p.x,p.y*c-p.z*s,p.y*s+p.z*c);} static inline V rz(V p,float a){float c=cosf(a),s=sinf(a);return v(p.x*c-p.y*s,p.x*s+p.y*c,p.z);}
typedef struct{unsigned char*d;int w,h;}Mapa;static Mapa TER,NOI;
static Mapa carrega(const char*n){Mapa m={0,0,0};FILE*f=fopen(n,"rb");int q;if(!f||fscanf(f,"P6 %d %d %d",&m.w,&m.h,&q)!=3){fprintf(stderr,"%s?\n",n);exit(2);}fgetc(f);m.d=malloc((size_t)m.w*m.h*3);if(fread(m.d,3,(size_t)m.w*m.h,f)!=(size_t)m.w*m.h)exit(3);fclose(f);return m;}
// leste = +z visto de fora com o norte para cima (câmera de mão esquerda): o mapa não sai espelhado
static V ll(float la,float lo){la*=PI/180;lo*=PI/180;return v(cosf(la)*cosf(lo),sinf(la),cosf(la)*sinf(lo));}
static V tex(Mapa*m,V n){float la=asinf(cl(n.y,-1,1)),u=atan2f(n.z,n.x)/(2*PI)+.5f;u-=floorf(u);float y=cl((.5f-la/PI)*m->h-.5f,0,m->h-1.001f),x=u*m->w-.5f;if(x<0)x+=m->w;int i=x,j=y;float a=x-i,b=y-j;i%=m->w;int i2=(i+1)%m->w;V c;float*o=&c.x;
 for(int k=0;k<3;k++){float t=L(L(m->d[((size_t)j*m->w+i)*3+k],m->d[((size_t)j*m->w+i2)*3+k],a),L(m->d[((size_t)(j+1)*m->w+i)*3+k],m->d[((size_t)(j+1)*m->w+i2)*3+k],a),b)/255.f;o[k]=powf(t,2.2f);}return c;}
static int MODE,W,H;static float PROG,TS,S_,DUR,E,K,px;static V P,F,R,U;static float*im,*zb;
static float esfera(V p,V d,V c,float r,float*t2){V o=sub(p,c);float b=dot(o,d),q=b*b-dot(o,o)+r*r;if(q<0)return -1;q=sqrtf(q);if(t2)*t2=-b+q;return -b-q;}
static int proj(V q,float*x,float*y,float*zz){V r=sub(q,P);float z=dot(r,F);if(zz)*zz=z;if(z<.002f)return 0;*x=W*.5f+dot(r,R)/z/px;*y=H*.5f-dot(r,U)/z/px;return 1;}
static void ponto(float x,float y,float sg,V c){int Q=(int)(3*sg)+1;if(!(x>-Q&&y>-Q&&x<W+Q&&y<H+Q))return;for(int j=(int)y-Q;j<=(int)y+Q;j++)for(int i=(int)x-Q;i<=(int)x+Q;i++)if(i>=0&&j>=0&&i<W&&j<H){float e=expf(-(p2(i+.5f-x)+p2(j+.5f-y))/(2*sg*sg));float*p=im+((size_t)j*W+i)*3;p[0]+=e*c.x;p[1]+=e*c.y;p[2]+=e*c.z;}}
static void linha(float ax,float ay,float bx,float by,float sg,V c){float l=hypotf(bx-ax,by-ay);int n=(int)(l/(sg*.8f))+1;if(n>6000)return;for(int i=0;i<n;i++){float f=(i+.5f)/n;ponto(ax+(bx-ax)*f,ay+(by-ay)*f,sg,mul(c,.32f));}}
static void linha3(V a,V b,float sg,V c){float x,y,X,Y;if(proj(a,&x,&y,0)&&proj(b,&X,&Y,0))linha(x,y,X,Y,sg,c);}
static void brilho(float x,float y,float r,V c){r*=K;int Q=(int)(r*4);int x0=fmaxf(0,x-Q),x1=fminf(W-1,x+Q),y0=fmaxf(0,y-Q),y1=fminf(H-1,y+Q);
 #pragma omp parallel for
 for(int j=y0;j<=y1;j++)for(int i=x0;i<=x1;i++){float q=hypotf(i+.5f-x,j+.5f-y)/r,e=(1.4f*expf(-q*q*6)+.35f*expf(-q*2.2f))*ss(4,2.2f,q);float*p=im+((size_t)j*W+i)*3;p[0]+=e*c.x;p[1]+=e*c.y;p[2]+=e*c.z;}}
static float CEU_G=0; // giro do céu (graus -> rad), para o tempo acelerado
static V stars(V d,float br){V c=v(0,0,0);for(int l=0;l<3;l++){float n=l==0?46:l==1?105:210,ax=fabsf(d.x),ay=fabsf(d.y),az=fabsf(d.z),u,w;int f;
  if(ax>=ay&&ax>=az){f=d.x>0?0:1;u=d.y/ax;w=d.z/ax;}else if(ay>=az){f=d.y>0?2:3;u=d.x/ay;w=d.z/ay;}else{f=d.z>0?4:5;u=d.x/az;w=d.y/az;}
  int i=(int)((u+1)*.5f*n),j=(int)((w+1)*.5f*n),k=f*7+l*61;if(h01(i,j,k)>(l==2?.13f:.055f))continue;float U1=(i+.12f+.76f*h01(i,j,k+1))/n*2-1,Q=(j+.12f+.76f*h01(i,j,k+2))/n*2-1,m=h01(i,j,k+3);
  V s=norm(f==0?v(1,U1,Q):f==1?v(-1,U1,Q):f==2?v(U1,1,Q):f==3?v(U1,-1,Q):f==4?v(U1,Q,1):v(U1,Q,-1));V e=sub(d,s);float g=px*(l==0?1.15f+.7f*m*m*m:.85f)*fmaxf(K,.6f),q=dot(e,e)/(2*g*g);if(q>12)continue;float I=(l==0?2.2f:l==1?.66f:.24f)*(.10f+m*m*m*m)*expf(-q),t=h01(i,j,k+4);
  c=add(c,mul(t<.25f?v(1.1f,.80f,.55f):t<.6f?v(1,.95f,.88f):v(.72f,.85f,1.2f),I*br));}return c;}
// ---------------------------------------------------------------- GALÁXIAS: mapa de frente (luz + poeira). 0 = Andrômeda, 1 = Via Láctea (barra), 2 = Grande Nuvem de Magalhães
#define GT 2100
static float*GX[3];
static void galtex(int g){float*T_=GX[g]=malloc((size_t)GT*GT*16);
 #pragma omp parallel for schedule(dynamic,8)
 for(int j=0;j<GT;j++)for(int i=0;i<GT;i++){float x=(i+.5f)/GT*2-1,y=(j+.5f)/GT*2-1,r=sqrtf(x*x+y*y)+1e-5f,th=atan2f(y,x);float*o=T_+((size_t)j*GT+i)*4;int s=g*37;V c=v(0,0,0);float po=0;
  float w1=fbm(v(x*3.2f+3+s,y*3.2f+8,1),5)-.5f,w2=fbm(v(x*4+31,y*4+2+s,4),5)-.5f;
  if(g==2){ // irregular: barra torta, nós azuis e cor-de-rosa
   float X=x+.18f+.25f*w1,Y=y+.22f*w2-.25f*x*x,b=expf(-(p2(X/.50f)+p2(Y/.17f))),h=expf(-r*r*4.2f)*ss(1,.55f,r+w1*.5f),n=fbm(v(x*9+5,y*9,7),5),f=mt_crista(v(x*7+w1*3,y*7+w2*3,2),4);
   c=add(mul(v(.95f,.80f,.62f),b*.75f*(.6f+.8f*n)),mul(v(.40f,.62f,1.15f),h*(1.5f*p2(cl((n-.34f)*2.6f,0,1.5f))+.12f)));float k=ss(.60f,.80f,fbm(v(x*11+9,y*11+4,3),4)+.10f*b)*h;c=add(c,mul(v(1.5f,.30f,.52f),k*1.7f));{float dx=x-.42f,dy=y-.30f,q=dx*dx+dy*dy;c=add(c,mul(v(1.7f,.42f,.62f),1.5f*expf(-q/.0035f)*(.5f+f)));}po=.35f*ss(.45f,.75f,f)*h;}
  else{float tp=g?.42f:.27f,u0=logf(r+.03f)/tp,ca=cosf(-u0),sa=sinf(-u0),qx=x*ca-y*sa,qy=x*sa+y*ca; // coordenadas desenroladas: o ruído acompanha os braços
   float fi=fbm(v(qx*7+s,qy*7+3,r*9),5),fd=mt_crista(v(qx*8+5+s,qy*8+w1*2,r*11),5),nn=fbm(v(x*60,y*60,3+s),3);
   float ph=2*(th-u0)+w1*(g?2.4f:3.2f);ph-=2*PI*floorf(ph/(2*PI)+.5f);float ph2=4*(th-u0)+1.1f+w2*4;ph2-=2*PI*floorf(ph2/(2*PI)+.5f);
   float a1=expf(-ph*ph*(g?1.3f:1.0f)),a2=expf(-ph2*ph2*1.2f)*(g?.75f:.40f)*ss(.2f,.45f,r),arm=(a1+a2)*ss(g?.16f:.20f,g?.32f:.38f,r);
   float ed=ss(1.f,.62f,r+w2*.22f),disc=expf(-r*(g?2.5f:2.7f))*ed,ring=g?0:expf(-p2((r-.52f+w1*.05f)/.085f));
   float cl1=powf(cl((fi-.30f)*2.4f,0,1.7f),1.7f);
   float bul=g?.95f*expf(-r*r/.0050f)+.34f*expf(-r/.070f):1.25f*expf(-r*r/.0055f)+.60f*expf(-r/.095f);
   if(g){float c0=cosf(.7f),s0=sinf(.7f),bx=(x*c0+y*s0)/.24f,by=(-x*s0+y*c0)/.070f;bul+=.62f*expf(-(p2(bx*bx)+by*by)*.9f);}
   c=add(mul(v(1.f,.73f,.45f),bul*.70f+disc*(g?.20f:.34f)*(.55f+.9f*nn)),mul(g?v(.40f,.62f,1.20f):v(.48f,.64f,1.10f),disc*(arm+.55f*ring)*(1.35f*cl1+.12f)*(g?3.0f:2.5f)));
   for(int l=0;l<2;l++){float q=l?300:150;int I=floorf(x*q),J=floorf(y*q);if(h01(I+999,J+999,l+5+s)<.30f*(arm+.6f*ring)*(l?1:.8f)){float dx=x*q-I-.3f-.4f*h01(I,J,8),dy=y*q-J-.3f-.4f*h01(I,J,9),e=expf(-(dx*dx+dy*dy)*(l?9:7));c=add(c,mul(!l&&h01(I,J,77)<.45f?v(1.5f,.30f,.50f):v(.75f,.90f,1.3f),e*disc*(l?2.6f:4.4f)));}}
   float pl=ph-.85f;po=(1.25f*expf(-pl*pl*3.4f)+.75f*ss(.30f,.0f,ph2*ph2)*ss(.2f,.4f,r)+(g?0:.8f*expf(-p2((r-.43f)/.05f))))*ss(.36f,.80f,fd)*1.5f+.75f*p2(ss(.45f,.85f,fd))*ss(.08f,.2f,r);po*=ss(.05f,.15f,r)*ss(.98f,.55f,r);}
  if(g==2)c=mul(c,ss(.98f,.72f,r));{float m=fmaxf(c.x,fmaxf(c.y,c.z)),k=g==2?1:.62f*powf(m+1e-4f,.22f);c=mul(c,k);}o[0]=c.x;o[1]=c.y;o[2]=c.z;o[3]=cl(po,0,1.6f);}}
static inline void gx(int g,float x,float y,float*o){float u=(x*.5f+.5f)*GT-.5f,w=(y*.5f+.5f)*GT-.5f;if(!(u>=0&&w>=0&&u<GT-1&&w<GT-1)){o[0]=o[1]=o[2]=o[3]=0;return;}int i=u,j=w;u-=i;w-=j;float*a=GX[g]+((size_t)j*GT+i)*4;for(int c=0;c<4;c++)o[c]=L(L(a[c],a[c+4],u),L(a[c+GT*4],a[c+GT*4+4],u),w);}
typedef struct{V c,e1,e2,n;float r,luz,po,rosa;int g;}Gal;static Gal GA[4];static int NGA;
static void nova(int g,V c,V n,float r,float gir,float luz){Gal*a=&GA[NGA++];n=norm(n);V a1=norm(cross(fabsf(n.y)<.9f?v(0,1,0):v(1,0,0),n)),b1=cross(n,a1);a->g=g;a->c=c;a->n=n;a->r=r;a->luz=luz;a->po=1;a->rosa=0;a->e1=add(mul(a1,cosf(gir)),mul(b1,sinf(gir)));a->e2=cross(n,a->e1);}
/** soma a luz da galáxia e apaga (em *T, por cor) o que está atrás da poeira */
static V galvol(V p,V d,const Gal*a,float jit,V*T){V o=mul(sub(p,a->c),1/a->r);float pd=dot(o,d),m2=dot(o,o)-pd*pd;if(m2>1.10f||(pd>0&&dot(o,o)>1.1f))return v(0,0,0);V q=v(dot(o,a->e1),dot(o,a->e2),dot(o,a->n)),e=v(dot(d,a->e1),dot(d,a->e2),dot(d,a->n));V col=v(0,0,0);
 const float hz=.015f;float iz=fabsf(e.z)<1e-4f?1e4f:1/e.z,t0=(-hz-q.z)*iz,t1=(hz-q.z)*iz;if(t0>t1){float z=t0;t0=t1;t1=z;}float s=1.05f-m2;s=s>0?sqrtf(s):0;t0=fmaxf(fmaxf(t0,-pd-s),0);t1=fminf(t1,-pd+s);
 V bj=v(0,0,0);if(a->g<2){V w=v(q.x,q.y,q.z*1.5f),g=v(e.x,e.y,e.z*1.5f);float gl=len(g);g=mul(g,1/gl);float b=-dot(w,g);if(b>0){float m=dot(w,w)-b*b;float I=(a->g?.8f:1.05f)*expf(-m/.0026f)+.24f*expf(-m/.013f)+.045f*expf(-m/.07f);bj=mul(v(1.f,.74f,.46f),I);}}
 V t=v(1,1,1);float tm=-q.z*iz;int feito=0;if(t1>t0){int N=22;float st=(t1-t0)/N,pes=st/.0092f;pes=fminf(pes,.55f);for(int i=0;i<N;i++){float u=t0+(i+jit)*st;V h=mad(q,e,u);if(!feito&&u>=tm){col=add(col,had(mul(bj,.55f),t));feito=1;}float g[4];gx(a->g,h.x,h.y,g);float zd=h.z/.0037f,zp=h.z/.0030f,I=expf(-.5f*zd*zd)*pes*ss(.02f,.55f,u*a->r);if(a->r<1.01f&&a->g==0){float k=ss(.60f,.20f,u);g[0]=mx(g[0],.10f,k);g[1]=mx(g[1],.10f,k);g[2]=mx(g[2],.13f,k);}if(a->rosa>0){float k=a->rosa*g[2]*.8f*ss(.45f,.7f,noise(v(h.x*21,h.y*21,5)));g[0]+=k*1.5f;g[1]+=k*.30f;g[2]+=k*.62f;}
   col=add(col,had(v(g[0]*I,g[1]*I,g[2]*I),t));float k=g[3]*a->po*expf(-.5f*zp*zp)*pes*2.6f;t=had(t,v(expf(-k*.75f),expf(-k),expf(-k*1.35f)));}}
 if(!feito)col=add(col,had(mul(bj,.55f),t));col=add(col,mul(bj,.38f));col=mul(col,a->luz);col=had(col,*T);*T=had(*T,t);return col;}
// ---------------------------------------------------------------- BATIDA: estrelas e poeira puxadas pela gravidade das duas galáxias
#define NP 3000000
static float*PX[6];static unsigned char*PC;static unsigned char*PT_,*PW;static float ST=-1;static V C1,C2,V1,V2;static int PRONTO=0;
static const float VH[2]={1.0f,1.16f},RH[2]={3.0f,3.6f},RC=.13f;static V NN[2];
static float gh(int k,float r2){float r=sqrtf(r2+1e-6f);return r<RH[k]?VH[k]*VH[k]/(r2+RC*RC):VH[k]*VH[k]*RH[k]/(r2*r);}
/** sorteio de verdade (splitmix): h01 com números seguidos deixava listras nas galáxias */
static inline float rn(unsigned long long*e){unsigned long long z=(*e+=0x9E3779B97F4A7C15ull);z=(z^(z>>30))*0xBF58476D1CE4E5B9ull;z=(z^(z>>27))*0x94D049BB133111EBull;return ((z^(z>>31))>>40)*(1.f/16777216.f);}
static void semeia(){if(!PX[0]){for(int c=0;c<6;c++)PX[c]=malloc(NP*4);PC=malloc(NP*3);PT_=malloc(NP);PW=malloc(NP);}
 NN[0]=norm(v(.25f,.30f,1));NN[1]=norm(v(-.75f,.55f,.62f));C1=v(-1.75f,-.42f,.10f);C2=v(1.55f,.40f,-.10f);V1=v(1.05f,-.12f,0);V2=v(-.80f,.10f,0);
 #pragma omp parallel for schedule(static)
 for(int i=0;i<NP;i++){int g=i>=NP/2,k=0;unsigned long long e_=(i+1)*0x9E3779B97F4A7C15ull;rn(&e_);V n=NN[g],a=norm(cross(v(0,1,0),n)),b=cross(n,a);float R_=g?1.18f:.92f;int tp=0;V q,w;float o[4]={0};float u0=rn(&e_);
  if(u0<.16f){ // bojo
   float r=sqrtf(rn(&e_)*.88f);r=.042f*r/(1-r);PW[i]=255;float z=2*rn(&e_)-1,f=6.283f*rn(&e_),s=sqrtf(1-z*z);q=v(r*s*cosf(f),r*s*sinf(f),r*z*.7f);float vv=sqrtf(gh(g,r*r))*r;V dr=norm(q),tg=norm(cross(dr,norm(v(rn(&e_)-.5f,rn(&e_)-.5f,rn(&e_)-.5f))));w=mul(tg,vv*.95f);tp=1;PC[i*3]=255;PC[i*3+1]=186;PC[i*3+2]=112;}
  else{int po=u0>.84f;float x=0,y=0;for(k=0;k<140;k++){x=2*rn(&e_)-1;y=2*rn(&e_)-1;if(x*x+y*y>1)continue;gx(g?0:1,x,y,o);float l=po?o[3]*.8f:.30f*o[0]+.5f*o[1]+.2f*o[2]+.012f;if(rn(&e_)*(po?1.5f:1.25f)<powf(l,.75f)){PW[i]=255*cl(powf(l,.75f)*1.25f,.02f,1);break;}}if(x*x+y*y>1||k==140){x*=.32f;y*=.32f;gx(g?0:1,x,y,o);}
   float r=sqrtf(x*x+y*y)*R_;q=v(x*R_,y*R_,(rn(&e_)+rn(&e_)-1)*(po?.010f:.028f));float vv=sqrtf(gh(g,r*r))*r;w=mul(v(-y,x,0),vv*R_/fmaxf(r,.01f));w=add(w,mul(v(rn(&e_)-.5f,rn(&e_)-.5f,rn(&e_)-.5f),.13f));tp=po?2:0;
   float m=fmaxf(o[0],fmaxf(o[1],o[2]))+1e-4f;if(!po&&o[2]>o[0]*1.05f)tp=3;PC[i*3]=powf(cl(o[0]/m,.25f,1),1.7f)*255;PC[i*3+1]=powf(cl(o[1]/m,.2f,1),1.5f)*255;PC[i*3+2]=powf(cl(o[2]/m,.2f,1),1.6f)*255;}
  PT_[i]=tp;V X=add(g?C2:C1,add(add(mul(a,q.x),mul(b,q.y)),mul(n,q.z))),Y=add(g?V2:V1,add(add(mul(a,w.x),mul(b,w.y)),mul(n,w.z)));
  PX[0][i]=X.x;PX[1][i]=X.y;PX[2][i]=X.z;PX[3][i]=Y.x;PX[4][i]=Y.y;PX[5][i]=Y.z;}
 ST=0;}
static void centros(float h){V r=sub(C2,C1);float r2=dot(r,r),m1=VH[0]*VH[0]*RH[0],m2=VH[1]*VH[1]*RH[1],f=1/powf(r2+.55f,1.5f);V a1=mul(r,m2*f),a2=mul(r,-m1*f);V dv=sub(V2,V1);float at=1.05f*expf(-r2/1.3f);a1=mad(a1,dv,at*m2/(m1+m2));a2=mad(a2,dv,-at*m1/(m1+m2));V1=mad(V1,a1,h);V2=mad(V2,a2,h);C1=mad(C1,V1,h);C2=mad(C2,V2,h);}
static void anda(float alvo){if(!GX[0])return;if(ST<0||alvo<ST-1e-5f)semeia();while(ST<alvo-1e-5f){float h=fminf(.012f,alvo-ST);centros(h);V a=C1,b=C2;const float A0=VH[0]*VH[0],B0=VH[1]*VH[1],q0=RC*RC;
  #pragma omp parallel for simd schedule(static)
  for(int i=0;i<NP;i++){float x=PX[0][i],y=PX[1][i],z=PX[2][i],dx=x-a.x,dy=y-a.y,dz=z-a.z,r2=dx*dx+dy*dy+dz*dz+1e-6f,g=r2<RH[0]*RH[0]?A0/(r2+q0):A0*RH[0]/(r2*sqrtf(r2)),ex=x-b.x,ey=y-b.y,ez=z-b.z,s2=ex*ex+ey*ey+ez*ez+1e-6f,k=s2<RH[1]*RH[1]?B0/(s2+q0):B0*RH[1]/(s2*sqrtf(s2));
   float vx=PX[3][i]-h*(g*dx+k*ex),vy=PX[4][i]-h*(g*dy+k*ey),vz=PX[5][i]-h*(g*dz+k*ez);PX[3][i]=vx;PX[4][i]=vy;PX[5][i]=vz;PX[0][i]=x+h*vx;PX[1][i]=y+h*vy;PX[2][i]=z+h*vz;}
  if(ST>4.6f&&ST<10){int st=(int)(ST/.012f);float am=.050f;
   #pragma omp parallel for schedule(static)
   for(int i=st%6;i<NP;i+=6){float d1=PX[0][i]-a.x,d2=PX[1][i]-a.y,d3=PX[2][i]-a.z,k=am*2.45f/(1+.25f*(d1*d1+d2*d2+d3*d3));unsigned long long e_=((unsigned long long)st<<32)^(i*0x9E3779B97F4A7C15ull);rn(&e_);for(int c=3;c<6;c++)PX[c][i]+=k*(rn(&e_)+rn(&e_)-1);}}
  ST+=h;}}
/** desenha a batida. surto = quanto as nuvens de estrelas novas acendem; ouro = envelhece para dourado */
static void batida(float luz,float surto,float ouro){float gl=.38f+.30f*ouro;int w=W/2,h=H/2,nt=omp_get_max_threads();if(nt>8)nt=8;size_t n=(size_t)w*h;float*D=calloc(n*4*nt,4),*Z=calloc((size_t)W*H*3*nt,4),*tm=malloc(n*12);float esc=1/px;
 #pragma omp parallel num_threads(nt)
 {int id=omp_get_thread_num();float*B=D+n*4*id,*S=Z+(size_t)W*H*3*id;
  #pragma omp for schedule(static)
  for(int i=0;i<NP;i++){float x=PX[0][i]-P.x,y=PX[1][i]-P.y,z=PX[2][i]-P.z,q=x*F.x+y*F.y+z*F.z;if(q<.05f)continue;float X=W*.5f+(x*R.x+y*R.y+z*R.z)/q*esc,Y=H*.5f-(x*U.x+y*U.y+z*U.z)/q*esc;if(!(X>=1&&Y>=1&&X<W-1&&Y<H-1))continue;float f=PW[i]*(1/255.f)*luz*(2.1f*1100000/NP)*p2(W/1080.f)/(q*q);int t=PT_[i];
   float gx_=X*.5f-.5f,gy_=Y*.5f-.5f;int a=gx_,b=gy_;if(gx_<0||gy_<0||a>=w-1||b>=h-1)continue;gx_-=a;gy_-=b;float r=PC[i*3]/255.f,g=PC[i*3+1]/255.f,l=PC[i*3+2]/255.f;
   if(t==2){f*=.95f;for(int k=0;k<4;k++)B[((b+(k>>1))*(size_t)w+a+(k&1))*4+3]+=f*(k&1?gx_:1-gx_)*(k&2?gy_:1-gy_);continue;}
   if(t==3){float u=h01(i,9,9);f*=1+surto*1.1f;if(u<.16f*surto){r=1.5f;g=.30f;l=.55f;f*=1.7f;}}
   if(ouro>0&&t!=1){r=mx(r,1,ouro);g=mx(g,.74f,ouro);l=mx(l,.46f,ouro);}
   for(int k=0;k<4;k++){float m=f*(k&1?gx_:1-gx_)*(k&2?gy_:1-gy_);float*o=B+((b+(k>>1))*(size_t)w+a+(k&1))*4;o[0]+=m*r;o[1]+=m*g;o[2]+=m*l;}
   if((i%40)<2){float s=p2(h01(i,8,8));s=.42f*s*s*luz*(t==3?1.8f:.8f);float*o=S+((int)Y*(size_t)W+(int)X)*3;o[0]+=s*r;o[1]+=s*g;o[2]+=s*l;}}}
 for(int k=1;k<nt;k++){float*B=D+n*4*k,*S=Z+(size_t)W*H*3*k;
  #pragma omp parallel for simd
  for(size_t i=0;i<n*4;i++)D[i]+=B[i];
  #pragma omp parallel for simd
  for(size_t i=0;i<(size_t)W*H*3;i++)Z[i]+=S[i];}
 float*A=malloc(n*12),*A2=malloc(n*12),*T=malloc(n*12);for(size_t i=0;i<n;i++){for(int c=0;c<3;c++)A[i*3+c]=D[i*4+c];T[i*3]=T[i*3+1]=T[i*3+2]=D[i*4+3];}
 mt_borra(A,tm,w,h,1.15f*K);memcpy(A2,A,n*12);mt_borra(A2,tm,w,h,4.2f*K);mt_borra(T,tm,w,h,1.5f*K);
 #pragma omp parallel for
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){float gx_=cl((x+.5f)*.5f-.5f,0,w-1.001f),gy_=cl((y+.5f)*.5f-.5f,0,h-1.001f);int i=gx_,j=gy_;gx_-=i;gy_-=j;const float ab[3]={.75f,1,1.35f};float seg=0;for(int c=0;c<3;c++)seg=fmaxf(seg,.62f*A[((size_t)j*w+i)*3+c]+.38f*A2[((size_t)j*w+i)*3+c]);seg=1/(1+1.15f*seg);for(int c=0;c<3;c++){
   #define BLN(q) L(L(q[((size_t)j*w+i)*3+c],q[((size_t)j*w+i+1)*3+c],gx_),L(q[((size_t)(j+1)*w+i)*3+c],q[((size_t)(j+1)*w+i+1)*3+c],gx_),gy_)
   float t=BLN(T)*ab[c],e=expf(-t*.55f),a=((1-gl)*BLN(A)+gl*BLN(A2))*seg;float*o=im+((size_t)y*W+x)*3+c;*o=*o*expf(-t)+a*(.25f+.75f*e)*(1-.10f*cl(a,0,1))+Z[((size_t)y*W+x)*3+c]*(.4f+.6f*e)*(1-.55f*ouro);}}
 free(D);free(Z);free(tm);free(A);free(A2);free(T);}
// ---------------------------------------------------------------- CÉU
static int ESP=0;static float VIA=1,VTORTA=0,ROSA=0,OURO=0,HAZE=1,EST=1;static V OD,NV=(V){.80f,.30f,-.52f};
static V banda(V d){V n=norm(NV);float s=dot(d,n);V a=norm(cross(n,v(0,1,0))),b=cross(n,a);float l=atan2f(dot(d,a),dot(d,b));s+=VTORTA*.22f*sinf(l*2+1.3f);V q=v(cosf(l)*2.2f+5,sinf(l)*2.2f+5,s*5);float w1=fbm(mul(q,2.1f),5),w2=fbm(v(q.x*5,q.y*5,q.z*4+3),5);float c0=cosf(l-1.75f),wd=.085f+.085f*ss(.2f,1,c0);float e=expf(-s*s/(2*wd*wd)),dk=ss(.42f,.66f,w1*.55f+w2*.45f+.10f*expf(-s*s/.003f))*expf(-s*s/(wd*wd*.55f));
 V c=mul(mixv(v(.12f,.16f,.28f),v(.46f,.36f,.29f),ss(.3f,1,c0)),e*(.35f+.75f*w2)*(.65f+.9f*ss(-.2f,1,c0)));c=mul(c,.62f*(1-.94f*dk)*(.30f+1.5f*p2(w2)));for(int k=0;k<2;k++){float n_=k?520:260,u=l*n_,z=s*n_;int i=floorf(u),j=floorf(z);if(h01(i,j,4+k)<.60f*e*(1-dk)){float x=u-i-.3f-.4f*h01(i,j,6),y=z-j-.3f-.4f*h01(i,j,7),m=h01(i,j,5);c=add(c,mul(v(.85f,.88f,1.f),(k?1.1f:2.0f)*expf(-(x*x+y*y)*(k?11:26))*m*m*m*p2(p2(m)*m)*m));}}return c;}
static V nuvens(V d){V q=mul(d,2.3f);float w=fbm(q,4),w1=fbm(add(q,v(5.2f,1.3f,8.1f)),4),k=fbm(v(q.x*1.7f+w*3,q.y*1.7f+w1*3,q.z*1.7f+w*1.8f),5),f=mt_crista(v(q.x*2.7f+w1*2.6f,q.y*2.7f+w*2.2f,q.z*2.7f),4);float s=dot(d,norm(NV));float m=expf(-p2(s/.42f)),a=ss(.42f,.70f,k)*m,b=ss(.46f,.72f,w1)*m,g=ss(.55f,.9f,f);
 V c=add(mul(v(1.35f,.24f,.46f),a*(.20f+1.0f*g*g)),mul(v(.16f,.36f,.95f),b*(.30f+.5f*k)));c=add(c,mul(v(1.6f,.75f,.65f),a*a*p2(ss(.55f,.8f,k))*.9f));return mul(c,1-.75f*ss(.52f,.75f,w)*m*ss(.75f,.45f,k));}
static V CEUB=(V){.010f,.016f,.036f},CEUH=(V){.030f,.042f,.070f};static float JIT=.5f;
static V ceu(V d,int est){V g=CEU_G!=0?rx(ry(d,CEU_G*.35f),CEU_G):d;V c=ESP?v(.0035f,.005f,.011f):mixv(CEUB,CEUH,powf(1-cl(d.y,0,1),4)*HAZE);V l=v(0,0,0);if(est)l=mul(stars(g,1),EST);if(VIA>0)l=add(l,mul(banda(g),VIA));if(ROSA>0)l=add(l,mul(nuvens(g),ROSA));
 V T=v(1,1,1),s=v(0,0,0);for(int i=0;i<NGA;i++)s=add(s,galvol(P,d,&GA[i],JIT,&T));l=add(had(l,mixv(T,v(1,1,1),.25f)),s);
 if(OURO>0){float a=acosf(cl(dot(d,OD),-1,1)),r=a/.85f+.012f;V k=v(1,.70f,.40f);float I=2.1f*expf(-7.6f*powf(r,.36f)+2.05f);l=add(l,mul(k,I*OURO));float n=260;for(int q=0;q<2;q++,n=130){V z=norm(d);float u=atan2f(z.x,z.z)*n,w=z.y*n;int i=floorf(u),j=floorf(w);if(h01(i,j,40+q)<.30f*expf(-a*(q?2.2f:2.8f))){float x=u-i-.3f-.4f*h01(i,j,41),y=w-j-.3f-.4f*h01(i,j,42);l=add(l,mul(v(1,.80f,.55f),OURO*1.1f*powf(h01(i,j,43),9)*expf(-(x*x+y*y)*(q?48:30))));}}}
 return add(c,mul(l,ESP?1:ss(-.02f,.14f,d.y+.03f)*.75f+.25f));}
// ---------------------------------------------------------------- LAGO, SERRA, BARCO
static int AGUA=1,GENTE=1;static V BP=(V){.9f,0,6.2f};static float BG=.5f,BT=0;static V KD=(V){.2f,.5f,.8f},KC=(V){.3f,.35f,.5f},AMBC=(V){.03f,.04f,.07f};static float LANT=1;static float NEVE=1;
static float serra(float x,float z){float r=ss(38,92,z+.25f*fabsf(x))+.85f*ss(26,64,fabsf(x+4));if(r<=0)return -.9f-.6f*ss(3,14,z);float n=mt_crista(v(x*.026f+7,3,z*.026f),4),m=noise(v(x*.012f+4,1,z*.012f));return -1.2f+r*(5+26*n*n*(.35f+1.1f*m))+.9f*r*(fbm(v(x*.33f,1,z*.33f),4)-.3f);}
static float marcha(V p,V d,float tmax){if(d.y>.34f)return -1;float t=26;if(fabsf(d.x)>.2f)t=fminf(t,(23-fabsf(p.x))/fabsf(d.x));if(t<4)t=4;float a=0,pt=t;for(int i=0;i<110&&t<tmax;i++){V q=mad(p,d,t);if(q.y>29&&d.y>0)return -1;float h=q.y-serra(q.x,q.z);if(h<0){float lo=pt,hi=t;for(int k=0;k<6;k++){float m=(lo+hi)*.5f;V z=mad(p,d,m);if(z.y<serra(z.x,z.z))hi=m;else lo=m;}return hi;}a=h;pt=t;t+=cl(h*.42f,.20f+.004f*t,14);}(void)a;return -1;}
static V barl(V p){V q=ry(sub(p,BP),-BG);return rz(q,BT);} // barco: comprimento em z
static int PARTE;
static float casco(V q){float z=q.z/1.75f,w=.52f*sqrtf(fmaxf(1-z*z*(z>0?1:.62f),0.f)),y=q.y;float bo=.34f+.20f*z*z,fu=-.16f+.16f*z*z;float lado=fabsf(q.x)-w*cl(.55f+.9f*(y-fu),.30f,1.05f);float fora=fmaxf(fmaxf(lado,y-bo),fmaxf(fu-y,fabsf(q.z)-1.75f));float dentro=fmaxf(fmaxf(fabsf(q.x)-w*cl(.55f+.9f*(y-fu),.30f,1.05f)+.045f,fu+.06f-y),fabsf(q.z)-1.66f);return fmaxf(fora,-dentro);}
static float barco(V p){V q=barl(p);float d=casco(q)*.62f;PARTE=0;float b=fm_caixa(sub(q,v(0,.20f,-.35f)),v(.42f,.020f,.14f),.01f);b=fminf(b,fm_caixa(sub(q,v(0,.20f,.75f)),v(.36f,.020f,.12f),.01f));if(b<d)d=b;
 float m=fm_barra(q,v(0,.35f,1.55f),v(0,1.15f,1.62f),.022f,.018f);if(m<d){d=m;}float l=fm_caixa(sub(q,v(0,1.03f,1.44f)),v(.055f,.085f,.055f),.02f);if(l<d){d=l;PARTE=2;}
 if(GENTE){V g=sub(q,v(0,.22f,-.35f));float c=fm_barra(g,v(0,.08f,-.02f),v(0,.50f,.02f),.165f,.125f);c=fm_une(c,fm_barra(g,v(-.13f,.46f,.02f),v(-.20f,.18f,.20f),.055f,.045f),.05f);c=fm_une(c,fm_barra(g,v(.13f,.46f,.02f),v(.20f,.18f,.20f),.055f,.045f),.05f);c=fm_une(c,fm_barra(g,v(-.09f,.04f,.05f),v(-.10f,.05f,.42f),.075f,.06f),.05f);c=fm_une(c,fm_barra(g,v(.09f,.04f,.05f),v(.10f,.05f,.42f),.075f,.06f),.05f);
  float hd=len(sub(g,v(0,.72f,-.02f)))-.105f;hd=fm_une(hd,fm_barra(g,v(0,.52f,0),v(0,.62f,-.01f),.05f,.05f),.04f);float ca=len(v(g.x,(g.y-.75f)*.95f,g.z+.045f))-.118f;if(c<d){d=c;PARTE=3;}if(hd<d){d=hd;PARTE=4;}if(ca<d){d=ca;PARTE=5;}}
 return d;}
static V luzbarco(V p,V n,V alb,float*sp){V c=v(0,0,0);if(LANT>0){V q=add(BP,ry(rz(v(0,1.03f,1.44f),-BT),BG));V l=sub(q,p);float r2=dot(l,l);l=mul(l,1/sqrtf(r2));c=mul(had(alb,v(3.2f,1.5f,.52f)),LANT*(.25f+.75f*cl(dot(n,l),0,1))/(r2+.10f)*.42f);if(sp)*sp=0;}return c;}
static V acende(V p,V n,V d,V alb,float rug,float oc){float a=cl(dot(n,KD),0,1);V h=norm(sub(KD,d));float s=powf(cl(dot(n,h),0,1),mx(90,6,rug))*mx(1.2f,.08f,rug),f=powf(1-cl(-dot(n,d),0,1),4);V c=had(alb,add(mul(KC,a*1.25f),mul(AMBC,oc*(1.0f+.8f*n.y))));c=add(c,mul(KC,(s*a+f*.10f*(1-rug*.6f))*oc));return add(c,luzbarco(p,n,alb,0));}
static V lama(V p,V d,float t){ // fundo seco: placas de barro rachado com sal
 float dd2,d2,id,i2,e=fmaxf(.004f,t*.0012f),big=.62f,w=.10f;V q=v(p.x/big+w*noise(v(p.x*2.7f,1,p.z*2.7f)),0,p.z/big+w*noise(v(p.x*2.7f,7,p.z*2.7f)));
 #define RACHA(X,Z,o,i_) ({float _d=mt_celula(v((X),0.37f,(Z)),&dd2,&i_);o=dd2-_d;0;})
 float a,ax,az,b;RACHA(q.x,q.z,a,id);RACHA(q.x+e/big,q.z,ax,i2);RACHA(q.x,q.z+e/big,az,i2);RACHA(q.x*3.1f+4,q.z*3.1f,b,i2);float perto=ss(60,8,t);float g=.13f,hh=ss(0,g,a),hx=ss(0,g,ax),hz=ss(0,g,az);V n=norm(v(-(hx-hh)*.030f/e*perto+(id-.5f)*.16f,1,-(hz-hh)*.030f/e*perto+(i2-.5f)*.10f));
 float m=fbm(v(p.x*.35f,2,p.z*.35f),4),f=fbm(v(p.x*9,3,p.z*9),3);V alb=mixv(v(.24f,.17f,.115f),v(.62f,.56f,.48f),ss(.42f,.66f,m+.25f*(f-.5f)));alb=mul(alb,(.65f+.6f*f)*(.80f+.4f*id));alb=mul(alb,mx(1,.10f+.90f*ss(.0f,.10f,a),perto)*mx(1,.55f+.45f*ss(0,.10f,b),perto*.8f));return acende(p,n,d,alb,.9f,mx(1,.35f+.65f*ss(0,.16f,a),perto));}
static V solido(V p,V d,float tmax,float*tt,int*ac){*ac=0;V c=v(0,0,0);float t0=esfera(p,d,add(BP,v(0,.45f,0)),2.15f,0),t2;esfera(p,d,add(BP,v(0,.45f,0)),2.15f,&t2);float tb=-1;if(!(t0<0&&len(sub(p,BP))>2.2f)){float t=fmaxf(t0,.02f);for(int i=0;i<70&&t<t2;i++){float h=barco(mad(p,d,t));if(h<.0012f+.0004f*t){tb=t;break;}t+=h*.85f;}}
 if(tb>0&&tb<tmax){V q=mad(p,d,tb);int pa;barco(q);pa=PARTE;float e=.002f,h=barco(q);V n=norm(v(barco(v(q.x+e,q.y,q.z))-h,barco(v(q.x,q.y+e,q.z))-h,barco(v(q.x,q.y,q.z+e))-h));V b=barl(q);V alb;float rg=.8f;*tt=tb;*ac=1;
  if(pa==2){return v(7.5f*LANT+.05f,3.6f*LANT+.04f,1.15f*LANT+.03f);}
  if(pa==3){float tr=noise(v(b.x*160,b.y*160,b.z*160));alb=mul(v(.10f,.055f,.040f),.7f+.6f*tr);}else if(pa==4)alb=v(.36f,.21f,.14f);else if(pa==5)alb=mul(v(.035f,.024f,.018f),.7f+.8f*noise(v(b.x*90,b.y*20,b.z*90)));
  else{float ve=fbm(v(b.x*30,b.y*34,b.z*2.2f),4),tab=fabsf(fmodf(b.y*8.5f+9,1)-.5f);alb=mixv(v(.13f,.070f,.036f),v(.34f,.21f,.12f),ve);alb=mul(alb,.45f+.55f*ss(.0f,.07f,.5f-tab));if(!AGUA)alb=mixv(alb,v(.36f,.33f,.30f),.55f*ss(.4f,.6f,ve));rg=.65f;}
  return acende(q,n,d,alb,rg,cl(.35f+q.y*1.2f+(AGUA?0:.2f),.2f,1));}
 float s=marcha(p,d,fminf(tmax,230));if(s>0){V q=mad(p,d,s);float e=.05f+s*.0016f,h=serra(q.x,q.z);V n=norm(v(-(serra(q.x+e,q.z)-h)/e,1,-(serra(q.x,q.z+e)-h)/e));float f=fbm(v(q.x*.9f,q.y*.9f,q.z*.9f),4);if(p.y>.05f){V w=v(q.x*.34f,q.y*.46f,q.z*.34f);float e2=.05f+s*.0011f,a0=mt_crista(w,4),ax=mt_crista(v(w.x+e2,w.y,w.z),4),ay=mt_crista(v(w.x,w.y+e2,w.z),4),az=mt_crista(v(w.x,w.y,w.z+e2),4);V g=mul(v(ax-a0,ay-a0,az-a0),.30f*ss(.5f,6,q.y)/e2);g=mad(g,n,-dot(g,n));n=norm(sub(n,g));}V alb=mul(mixv(v(.10f,.090f,.085f),v(.24f,.21f,.19f),f),.75f);float nv=NEVE*ss(4.5f,10,q.y+9*(f-.5f))*ss(.30f,.56f,n.y);alb=mixv(alb,v(.80f,.86f,.95f),nv);c=acende(q,n,d,alb,.95f,.8f);
  V hz=mixv(CEUH,mul(KC,.16f),.5f);float k=1-expf(-s*.0065f);c=mixv(c,mul(hz,1.25f),k);*tt=s;*ac=2;return c;}
 return c;}
static V chao(V p,V d,float*tt){float t=1e6f;int ac;float ty=d.y<-1e-4f?(AGUA?0:-.02f)-p.y:0;ty=d.y<-1e-4f?ty/d.y:1e6f;V c=solido(p,d,ty,&t,&ac);if(ac){*tt=t;return c;}
 if(ty>400){*tt=1e4f;return ceu(d,1);}*tt=ty;V q=mad(p,d,ty);
 if(!AGUA){V o=lama(q,d,ty);float k=1-expf(-ty*.010f);{V b=barl(q);float s=ss(.95f,.25f,hypotf(b.x*1.5f,b.z*.52f));o=mul(o,1-.75f*s);}return mixv(o,mul(mixv(CEUH,mul(KC,.16f),.5f),1.3f),k);}
 float fo=.030f/(1+ty*.05f);V n=mt_ondas(q.x*.55f,q.z*.55f,TS*.9f+S_*.1f,fo);{V b=sub(q,BP);float r=hypotf(b.x,b.z),k=.018f*sinf(r*7-TS*2.6f)*ss(5.5f,1.2f,r)/(1+ty*.03f);n=norm(add(n,v(b.x/r*k,0,b.z/r*k)));}
 V r=mad(d,n,-2*dot(d,n));if(r.y<.004f)r.y=.004f;r=norm(r);float f=mt_fresnel_agua(-dot(d,n),1.33f);f=.10f+.90f*f;float t2;V o=solido(mad(q,n,.01f),r,1e5f,&t2,&ac);if(!ac)o=ceu(r,1);V fu=mul(v(.004f,.016f,.026f),1.2f);V res=add(mul(o,f),mul(fu,1-f));float k=1-expf(-ty*.0045f);return mixv(res,mul(mixv(CEUH,mul(KC,.16f),.5f),1.2f),k*.7f);}
// ---------------------------------------------------------------- TERRA E LUA
static V SOL=(V){0,0,1};static int FRU=0;static float SECA=0,TGIR=0,NUV=1,CIDADE=1;
static V terra(V p,V d,V c,float r,float*tt,int est){V o=mul(sub(p,c),1/r);float t=esfera(o,d,v(0,0,0),1,0),b=-dot(o,d);V col=v(0,0,0);if(t>0){*tt=t*r;V n=mad(o,d,t),m=ry(n,TGIR);V a=tex(&TER,m);float mar=ss(0,.05f,a.z-a.x*1.15f),mu=dot(n,SOL),dia=ss(-.06f,.30f,mu);a=mul(a,1.9f);
  if(SECA>0){float w=fbm(mul(m,7),5),f=fbm(mul(m,34),4),nv=ss(SECA*1.35f-.30f,SECA*1.35f-.05f,w*.9f+.05f);V s=mixv(v(.34f,.20f,.11f),v(.74f,.62f,.47f),ss(.40f,.62f,w*.6f+f*.4f));s=mul(s,.75f+.5f*mt_crista(mul(m,26),3));V g=mixv(a,had(a,v(1.45f,.85f,.50f)),SECA);g=mixv(g,v(.36f,.23f,.13f),.65f*SECA*ss(.02f,0,a.x-.10f));a=mixv(g,mixv(s,a,nv),mar);mar*=nv;}
  V z=mul(m,5);float cw=NUV>0?ss(.50f,.74f,fbm(v(z.x+1.5f*fbm(mul(z,.7f),2)+S_*.02f,z.y*1.7f,z.z),6))*NUV:0;a=mixv(a,v(.86f,.90f,.96f),cw*.85f);V h=norm(sub(SOL,d));float sp=powf(cl(dot(n,h),0,1),70)*mar*(1-cw);
  col=mul(a,dia*1.15f*cl(mu*1.1f+.12f,0,1.2f));col=add(col,mul(v(1.3f,1.1f,.8f),sp*dia*(FRU?0:.9f)));if(CIDADE>0){V l=tex(&NOI,m);float I=fmaxf(0,l.x*.5f+l.y*.5f-.022f);col=add(col,mul(v(1.0f,.62f,.28f),powf(I,.85f)*4.2f*(1-dia)*(1-.7f*cw)*CIDADE*(.5f+1.0f*noise(mul(m,900)))));}
  col=add(col,mul(had(a,v(.7f,.85f,1.3f)),.075f*(1-dia)));float f=powf(1-cl(-dot(n,d),0,1),3);V at=SECA>.5f?v(.95f,.62f,.34f):v(.25f,.52f,1.05f);col=add(col,mul(at,f*(.06f+.85f*ss(-.18f,.4f,mu))));return col;}
 *tt=1e6f;if(est)col=ceu(d,1);if(b>0){V q=mad(o,d,b);float h=len(q)-1,mu=dot(norm(q),SOL);V at=mixv(v(.25f,.52f,1.10f),v(1,.55f,.25f),SECA*.8f);col=add(col,mul(at,expf(-h/.018f)*(.05f+1.0f*ss(-.25f,.35f,mu))));}return col;}
static V lua(V n,V l){float m=fbm(mul(n,2.1f),4),d2,d=0,h=0,e=.004f;V g=v(0,0,0);float am=1;for(int k=0;k<4;k++){float s=3.5f*powf(2.1f,k);
  #define CRAT(q) ({float a_=mt_celula(q,&d2,&d);float R_=.20f+.25f*d;a_<R_*1.3f?(a_<R_?-.55f*(1-p2(a_/R_))+.22f*p2(a_/R_):.22f*ss(1.3f,1,a_/R_)):0;})
  V q=mul(n,s);float a=CRAT(q),bx=CRAT(add(q,v(e*s,0,0))),by=CRAT(add(q,v(0,e*s,0))),bz=CRAT(add(q,v(0,0,e*s)));g=mad(g,v(bx-a,by-a,bz-a),am/s/e*.55f);h+=a*am;am*=.75f;}
 V nn=norm(sub(n,mad(g,n,-dot(g,n))));float al=mx(.62f,.26f,ss(.44f,.60f,m))*(.85f+.3f*fbm(mul(n,14),3));return mul(v(1,.97f,.92f),al*cl(dot(nn,l)*1.25f,0,1)+.006f);}
// ---------------------------------------------------------------- GÁS EM CHOQUE
static float APERTO;
static float gd(V q,int o,float*ch,float*lado){float off=mx(2.1f,.10f,APERTO),w=noise(v(q.x*.8f+3,q.y*.8f,q.z*.8f))-.5f,r=hypotf(q.y*.66f+.5f*w,q.z);if(r>2.7f)return 0;float ed=ss(2.7f,.9f,r+1.2f*w),comp=mx(1.05f,.40f,APERTO),xa=(q.x+off+w*1.3f)/comp,xb=(q.x-off+w*1.3f)/comp,a=expf(-xa*xa),b=expf(-xb*xb);if(a+b<.02f){*ch=0;return 0;}
 float sx=q.x+off*(b>a?-1:1);V g_=rx(ry(rz(v(sx,q.y,q.z),.7f),.9f),.6f);float n=fbm(v(g_.x*1.5f+w*1.4f,g_.y*1.5f+4,g_.z*1.5f),o),f=1-fabsf(2*noise(v(g_.x*3.3f+w*4,g_.y*3.3f,g_.z*3.3f+n*3))-1);float k=ss(.40f,.66f,n*.80f+f*f*.20f)*ed;*lado=b/(a+b);*ch=APERTO*expf(-p2((q.x+w*.9f+(n-.5f)*.5f)/.17f))*k*(.3f+.9f*f*f);return k*(a+b);}
static V gas(V p,V d,float t1,float jit,float*T){V c=v(0,0,0);float tr=1,t0=2.2f;int N=52;float st=(fminf(t1,8.2f)-t0)/N;for(int i=0;i<N&&tr>.02f;i++){V q=mad(p,d,t0+(i+jit)*st);float ch=0,la=0,k=gd(q,5,&ch,&la);if(k<.01f)continue;float h2,l2;float so=expf(-2.6f*gd(add(q,v(q.x>0?-.30f:.30f,.14f,-.10f)),3,&h2,&l2));
  V cor=mixv(v(.055f,.20f,.62f),v(.78f,.30f,.055f),la);V L_=mul(cor,k*(.10f+1.5f*so));L_=add(L_,mul(v(1.0f,.13f,.33f),k*so*APERTO*.6f*expf(-fabsf(q.x)*1.5f)));L_=add(L_,mul(v(2.9f,.50f,.95f),ch));float a=k*2.1f;float e=expf(-a*st);c=mad(c,mul(L_,1/a),tr*(1-e)*2.0f);tr*=e;}*T=tr;return c;}
// ---------------------------------------------------------------- MOEDA: gravada com as galáxias (batem / passam)
static V MX,MY,MZ,MC;static float MESA=0;static const float MR=1,ME=.075f;
#define GP 350
static float*GR[2];static void relevos(){for(int g=0;g<2;g++){GR[g]=calloc(GP*GP,4);int k=GT/GP;for(int j=0;j<GT;j++)for(int i=0;i<GT;i++){float*o=GX[g]+((size_t)j*GT+i)*4;GR[g][(j/k)*GP+i/k]+=cl(.35f*o[0]+.45f*o[1]+.2f*o[2]-.20f*o[3],0,1.2f)/(k*k);}
  float*b=malloc(GP*GP*4);for(int r=0;r<3;r++){memcpy(b,GR[g],GP*GP*4);for(int j=1;j<GP-1;j++)for(int i=1;i<GP-1;i++){float s=0;for(int y=-1;y<2;y++)for(int x=-1;x<2;x++)s+=b[(j+y)*GP+i+x];GR[g][j*GP+i]=s/9;}}for(int i=0;i<GP*GP;i++)GR[g][i]=powf(GR[g][i],.55f);free(b);}}
static float rg_(int g,float x,float y){x=(x*.5f+.5f)*GP-.5f;y=(y*.5f+.5f)*GP-.5f;if(!(x>=0&&y>=0&&x<GP-1&&y<GP-1))return 0;int i=x,j=y;x-=i;y-=j;float*a=GR[g]+j*GP+i;return L(L(a[0],a[1],x),L(a[GP],a[GP+1],x),y);}
static float grav(int lado,float x,float y){float r=hypotf(x,y);if(r>.985f)return .02f;if(r>.86f)return .055f*ss(.985f,.965f,r)*ss(.86f,.885f,r);float X,Y;if(lado){X=x*.8f+y*.6f;Y=-x*.6f+y*.8f;float a=rg_(0,(X+.16f)/.74f,(Y+.04f)/.42f);X=x*.75f-y*.66f;Y=x*.66f+y*.75f;return .085f*fmaxf(a,rg_(1,(X-.20f)/.66f,Y/.36f));}
 return .085f*fmaxf(rg_(0,(x+.30f)/.54f,(y-.30f)/.50f),rg_(1,(x-.36f)/.46f,(y+.36f)/.42f));}
static Painel PN[2];
static float moeda(V p,V d,V*n,V*loc,int*tp){V o=sub(p,MC);V q=v(dot(o,MX),dot(o,MY),dot(o,MZ)),e=v(dot(d,MX),dot(d,MY),dot(d,MZ));float best=1e9f;for(int k=0;k<2;k++){float z=k?ME:-ME;if(fabsf(e.z)<1e-5f)continue;float t=(z-q.z)/e.z;if(t<.001f||t>=best)continue;V h=mad(q,e,t);if(h.x*h.x+h.y*h.y<=MR*MR&&e.z*(k?1:-1)<0){best=t;*n=v(0,0,k?1:-1);*loc=h;*tp=k;}}
 float a=e.x*e.x+e.y*e.y,b=q.x*e.x+q.y*e.y,c=q.x*q.x+q.y*q.y-MR*MR,di=b*b-a*c;if(di>0){float t=(-b-sqrtf(di))/a;if(t>.001f&&t<best){V h=mad(q,e,t);if(fabsf(h.z)<=ME){best=t;*n=v(h.x,h.y,0);*loc=h;*tp=2;}}}return best;}
static V fundom(V d,int est){float g=.5f+.5f*d.y;V c=mixv(v(.004f,.008f,.020f),v(.020f,.036f,.085f),g);float w=fbm(mul(d,2.2f),4);c=add(c,mul(v(.05f,.03f,.11f),p2(ss(.45f,.75f,w))));return est?add(c,mul(stars(d,1),.6f)):c;}
static V cormoeda(V p,V d,float t,V n,V loc,int tp){V N;float oc=1;if(tp==2){float a=atan2f(loc.y,loc.x)*90/PI*2;float s=sinf(a*1.0f);V tg=v(-n.y,n.x,0);n=norm(mad(n,tg,s*.55f));}else{float e=fmaxf(.0022f,t*px*.7f),h=grav(tp,loc.x,loc.y),hx=grav(tp,loc.x+e,loc.y),hy=grav(tp,loc.x,loc.y+e);n=norm(v(-(hx-h)/e,-(hy-h)/e,n.z));oc=.62f+.38f*cl(h/.03f,0,1);}
 N=add(add(mul(MX,n.x),mul(MY,n.y)),mul(MZ,n.z));V q=mad(p,d,t);float f=fbm(mul(loc,9),3);Mat m={mixv(v(1.0f,.70f,.27f),v(.95f,.56f,.18f),f),.20f+.16f*f,1,0,v(0,0,0)};V r=mad(d,N,-2*dot(d,N));V c=mt_ilumina(m,q,N,d,PN,2,0,0,0,0,v(.34f,.30f,.30f),v(.10f,.07f,.05f),oc);return add(c,mul(had(m.cor,add(fundom(r,0),mul(v(1.0f,.85f,.65f),.20f*ss(-.5f,.9f,r.y)-.16f*r.z*ss(.2f,-1,r.z)))),1.3f));}
static V cenamoeda(V p,V d,float*tt){V n,l;int tp;float t=moeda(p,d,&n,&l,&tp);float tm=MESA&&d.y<0?-p.y/d.y:1e9f;if(t<tm&&t<1e8f){*tt=t;return cormoeda(p,d,t,n,l,tp);}
 if(tm<60){*tt=tm;V q=mad(p,d,tm);float ve=fbm(v(q.x*1.1f,1,q.z*14),4),gr=fbm(v(q.x*5,3,q.z*60),3);V alb=mul(mixv(v(.030f,.016f,.010f),v(.090f,.045f,.024f),ve),.7f+.6f*gr);V N=norm(v((gr-.5f)*.05f,1,(ve-.5f)*.05f));Mat m={alb,.30f+.25f*gr,0,0,v(0,0,0)};V sc=sub(MC,q);float so=.18f+.82f*ss(.15f,1.5f,hypotf(sc.x,sc.z)/(1+.0f*sc.y)+(MC.y-1)*.8f);V c=mt_ilumina(m,q,N,d,PN,2,0,0,0,0,v(.05f,.06f,.10f),v(0,0,0),so);V r=mad(d,N,-2*dot(d,N));float t2=moeda(q,r,&n,&l,&tp);V rf=t2<1e8f?cormoeda(q,r,t2,n,l,tp):fundom(r,0);c=add(c,mul(rf,.05f+.55f*powf(1-cl(-dot(d,N),0,1),3)));return mixv(c,fundom(v(d.x,.001f,d.z),0),1-expf(-tm*tm*.006f));}
 *tt=1e4f;return fundom(d,1);}

// ---------------------------------------------------------------- LARANJAS, SISTEMA SOLAR
static V LJ[2];static float LR=.03f;
static V laranja(V p,V d,V c,V cima){float t=esfera(p,d,c,LR,0);V q=mad(p,d,t),n=norm(sub(q,c));float d2,e=.004f;V m=mul(n,1);float px_=ss(.0f,1,LR/(t*px)/60);
 #define PORO(q) (ss(0,.34f,mt_celula(mul(q,24),&d2,0))*.007f)
 float h=PORO(m);V g=v(PORO(v(m.x+e,m.y,m.z))-h,PORO(v(m.x,m.y+e,m.z))-h,PORO(v(m.x,m.y,m.z+e))-h);g=mul(g,px_/e);g=mad(g,n,-dot(g,n));V N=norm(sub(n,g));float to=dot(n,cima);float f=fbm(mul(n,3),4);Mat M={mixv(v(.90f,.195f,.004f),v(.98f,.27f,.010f),f),.34f,0,0,v(0,0,0)};M.cor=mul(M.cor,.80f+.20f*ss(0,.007f,h));if(to>.965f)M.cor=mixv(M.cor,v(.10f,.22f,.05f),ss(.965f,.975f,to));
 V h_=norm(sub(SOL,d));V o=mul(M.cor,1.25f*cl(dot(N,SOL)*.9f+.18f,0,1)+.05f);o=add(o,mul(v(1,.95f,.85f),.55f*powf(cl(dot(N,h_),0,1),40)));o=add(o,mul(v(.30f,.42f,.75f),.30f*powf(1-cl(-dot(N,d),0,1),3)));return o;}
typedef struct{float a,r,v0;V c1,c2;int anel;}Pla;static const Pla PLA[5]={{.62f,.042f,.3f,{.50f,.45f,.40f},{.75f,.66f,.55f},0},{.98f,.068f,2.3f,{.10f,.26f,.55f},{.75f,.82f,.88f},0},{1.36f,.056f,4.1f,{.50f,.20f,.09f},{.80f,.42f,.22f},0},{1.95f,.170f,5.3f,{.55f,.36f,.22f},{.90f,.76f,.58f},0},{2.65f,.145f,.9f,{.72f,.58f,.36f},{.92f,.80f,.56f},1}};
static V EIX=(V){.25f,.95f,.10f},SC=(V){0,0,0};static V plapos(int i,float t){V n=norm(EIX),a=norm(cross(n,v(0,0,1))),b=cross(n,a);float g=PLA[i].v0+t*.9f*powf(PLA[i].a,-1.5f);return add(SC,add(mul(a,PLA[i].a*cosf(g)),mul(b,PLA[i].a*sinf(g))));}
static V solar(V p,V d,float*tt){float best=1e5f;int k=-1;for(int i=0;i<5;i++){float t=esfera(p,d,plapos(i,TS),PLA[i].r,0);if(t>0&&t<best){best=t;k=i;}}float ts=esfera(p,d,SC,.17f,0);V an=v(0,0,0);float al=0;{V c=plapos(4,TS),n=norm(v(.45f,.85f,.25f));float t=dot(sub(c,p),n)/dot(d,n);if(t>0&&t<best){float r=len(sub(mad(p,d,t),c))/PLA[4].r;if(r>1.35f&&r<2.3f){al=.75f*ss(1.35f,1.42f,r)*ss(2.3f,2.2f,r)*(.4f+.6f*noise(v(r*22,1,1)))*(r>1.92f&&r<2.0f?.15f:1);an=v(.80f,.68f,.48f);}}}
 V o;if(ts>0&&ts<best){V n=norm(sub(mad(p,d,ts),SC));float w=fbm(add(mul(n,9),v(TS*.2f,0,0)),4),nv=-dot(n,d);*tt=ts;o=mul(v(5.2f,3.3f,1.45f),(.45f+.9f*w)*(.45f+.6f*nv));}
 else if(k>=0){V c=plapos(k,TS),n=norm(sub(mad(p,d,best),c)),l=norm(sub(SC,c));const Pla*q=&PLA[k];float w=k>=3?fbm(v(n.x*2,n.y*11,n.z*2),4):fbm(mul(n,3.4f),5);V al_=mixv(q->c1,q->c2,ss(.38f,.62f,w));*tt=best;o=add(mul(al_,1.7f*cl(dot(n,l),0,1)+.03f),mul(q->c2,.35f*powf(1-cl(-dot(n,d),0,1),3)*cl(.3f+dot(n,l),0,1)));}
 else{*tt=1e4f;o=ceu(d,1);}
 return mixv(o,an,al);}
// ---------------------------------------------------------------- PLANOS
static inline V z0_(void){return v(0,0,0);}
enum{LAGO,ESPACO,TERRA,GAS,MOEDA,SOLAR,LUA,FRUTA};static int FAM;static V TC=(V){0,0,0};static float TR=1;static V LC;static float LUR;
static V cena(V p,V d,float*t,float jit){JIT=jit;V c;switch(FAM){case LAGO:return chao(p,d,t);case TERRA:c=terra(p,d,TC,TR,t,1);if(LUR>0){float s=esfera(p,d,LC,LUR,0);if(s>0&&s<*t){*t=s;c=lua(norm(sub(mad(p,d,s),LC)),SOL);}}return c;
  case FRUTA:{c=terra(p,d,TC,TR,t,1);V q=mad(p,d,*t);if(*t<1e5f)for(int i=0;i<2;i++){float r=len(sub(q,norm(LJ[i])));c=mul(c,.25f+.75f*ss(.2f,1.25f,r/LR));}for(int i=0;i<2;i++){float s=esfera(p,d,LJ[i],LR,0);if(s>0&&s<*t){*t=s;c=laranja(p,d,LJ[i],norm(LJ[i]));}}return c;}
  case MOEDA:return cenamoeda(p,d,t);case SOLAR:return solar(p,d,t);case LUA:{*t=1e4f;float s=esfera(p,d,LC,LUR,0);if(s>0){*t=s;return lua(norm(sub(mad(p,d,s),LC)),SOL);}return ceu(d,1);}}
 *t=1e4f;return ceu(d,1);}
static void usa(Cam c){cm_eixos(&c,&F,&R,&U);P=c.P;px=2*tanf(c.fov*.5f*PI/180)/H;}
static V dir(float az,float el){az*=PI/180;el*=PI/180;return v(sinf(az)*cosf(el),sinf(el),cosf(az)*cosf(el));}
static Cor CG;static int PTS;static float LZ=1;
static struct{int id;V p;}RT[8];static int NRT;static void rot(int id,V p){RT[NRT].id=id;RT[NRT++].p=p;}
static float SIMT,SURTO,OUR;
static void prepara(){LZ=1.1f;float e=E;V z0=v(0,0,0);ESP=0;FRU=MODE==11;NGA=0;VIA=1;VTORTA=0;ROSA=0;OURO=0;HAZE=1;EST=1;CEU_G=0;AGUA=1;GENTE=1;BP=v(.9f,0,7.2f);BG=.6f;BT=.03f*sinf(TS*1.1f);LANT=1;NEVE=1;SECA=0;TGIR=0;NUV=1;CIDADE=1;TC=z0;TR=1;LUR=0;PTS=0;NRT=0;SIMT=-1;SURTO=OUR=0;FAM=ESPACO;NV=v(.80f,.30f,-.52f);
 CG=(Cor){1.10f,.11f,1.06f,1.10f,{.90f,1.00f,1.10f},{1.05f,1.00f,.94f},.26f,.009f};CEUB=v(.007f,.012f,.030f);CEUH=v(.030f,.045f,.080f);KD=dir(-10,40);KC=v(.20f,.25f,.40f);AMBC=v(.022f,.032f,.060f);BP.y=.02f*sinf(TS*.9f);
 switch(MODE){
 case 1:{FAM=LAGO;Cam c=cm_grua(v(mx(-.9f,-.2f,e),.75f,mx(-1.6f,.2f,e)),v(.35f,2.9f,12),72,.45f,e);usa(c);nova(0,mul(dir(-3,31),10),add(mul(dir(-3,31),-.62f),v(.42f,.55f,.15f)),7.4f,.4f+TS*.012f,1.0f);VIA=.55f;NV=v(.93f,.10f,-.30f);KD=dir(-3,36);KC=v(.34f,.33f,.42f);break;}
 case 2:{FAM=TERRA;ESP=1;VIA=.5f;Cam c=cm_orbita(v(.45f,.75f,0),5.0f,.35f,-14,6,46,e);usa(c);SOL=norm(v(-.75f,.45f,-.75f));TGIR=-1.35f+TS*.03f;LC=v(1.30f,2.10f,.6f);LUR=.20f;break;}
 case 3:{FAM=TERRA;ESP=1;VIA=.35f;TGIR=-2.35f+TS*.02f;Cam c=cm_grua(v(mx(-.25f,.10f,e),.30f,-1.62f),v(.0f,1.22f,0),62,.42f,e);usa(c);SOL=norm(v(.45f,-.45f,1));nova(0,v(-1.6f,5.2f,8),v(.45f,-.70f,-.62f),4.6f,.9f+TS*.012f,1.0f);nova(1,v(4.4f,9.2f,11),v(-.6f,-.45f,-.6f),2.6f,2.f,1.0f);break;}
 case 4:{FAM=LAGO;Cam c=cm_inclina(v(-.6f+.3f*e,1.15f,-1.2f),v(.4f,1.7f,12),v(.1f,3.1f,12),68,e);usa(c);BP=v(.55f,BP.y,8.2f);BG=-.7f;VIA=1.0f;NV=v(.86f,.18f,-.40f);EST=1.2f;KC=v(.05f,.07f,.13f);AMBC=v(.018f,.026f,.050f);CEUB=v(.004f,.008f,.022f);CEUH=v(.020f,.034f,.062f);V a=dir(-10,26.5f);rot(0,add(P,mul(a,10)));break;}
 case 5:{FAM=LUA;ESP=1;VIA=0;EST=.8f;V f=v(0,0,1);Cam c=cm_faz(z0,v(mx(.004f,-.002f,e),0,1),mx(6.9f,5.9f,e));usa(c);float k=ss(.05f,.62f,PROG);V a=norm(v(0,.0135f,1));nova(0,mul(a,100),norm(add(mul(f,-.30f),v(-.55f,.78f,0))),2.62f,.3f,mx(.10f,1.05f,k));V m=norm(v(.0135f,-.0145f,1));LC=mul(m,50);LUR=50*.00436f;SOL=norm(v(-.25f,.2f,-1));rot(1,LC);rot(2,mul(a,100));break;}
 case 6:{ESP=1;VIA=0;EST=.35f;nova(0,z0,v(0,1,0),1,.3f+TS*.02f,.75f);V c[4]={v(-1.05f,.98f,-1.15f),v(-.80f,.74f,-.84f),v(-.50f,.56f,-.62f),v(-.12f,.46f,-.50f)};Cam q=cm_voo(c,4,v(.02f,-.05f,.10f),.95f,60,PROG);usa(q);PTS=1;break;}
 case 7:{FAM=LAGO;Cam c=cm_lateral(v(-.2f,1.05f,-1.0f),v(.2f,3.0f,12),70,1.6f,e);usa(c);BP=v(-.35f,BP.y,8.4f);BG=.9f;float g=powf(ss(.02f,1,PROG),1.5f);CEU_G=-1.5f*PROG;VIA=1.0f;NV=v(.86f,.18f,-.40f);V a=dir(3,34);nova(0,mul(a,10),norm(add(mul(a,-.5f),v(.45f,.62f,.1f))),mx(.42f,4.7f,g),.3f+.10f*TS,mx(.42f,1.05f,g));KC=mul(v(.30f,.31f,.42f),mx(.18f,.85f,g));break;}
 case 8:{FAM=LAGO;VTORTA=.6f;Cam c=cm_inclina(v(0,1.1f,-1),v(-2.5f,8.0f,8),v(1.5f,12.5f,8),92,e);c.giro=mx(-.22f,.20f,e);usa(c);BP=v(1.6f,BP.y,5.5f);V a=dir(4,52);nova(0,mul(a,10),norm(add(mul(a,-.80f),v(.40f,.22f,.35f))),17.5f,.9f+TS*.02f,1.05f);VIA=1.2f;NV=v(.62f,-.42f,.52f);break;}
 case 9:{ESP=1;VIA=0;EST=.30f;SIMT=mx(.12f,1.62f,PROG);SURTO=.35f*ss(.4f,1,PROG);anda(SIMT);Cam c=cm_orbita(mul(add(C1,C2),.5f),mx(5.9f,5.0f,e),1.1f,-24,14,56,e);c.giro=-.75f;usa(c);P=mad(P,U,-.55f);break;}
 case 10:{ESP=1;VIA=.8f;EST=.55f;NV=v(.4f,.9f,.2f);Cam c=cm_faz(z0,v(.05f*sinf(TS*.5f),0,1),64);c.giro=.12f*sinf(TS*.35f);usa(c);PTS=2;break;}
 case 11:{FAM=FRUTA;ESP=1;VIA=.3f;V sp=ll(-23.55f,-46.63f),fo=ll(-3.73f,-38.53f);LR=.045f;LJ[0]=mul(sp,1+LR*.93f);LJ[1]=mul(fo,1+LR*.93f);V a=mul(ll(mx(-37,-34,e),mx(-36,-27,e)),mx(1.26f,1.56f,e)),b=ll(mx(-21.0f,-14.5f,e),mx(-44.0f,-43.2f,e));Cam c=cm_faz(a,mul(b,1.0f),58);F=norm(sub(c.al,a));P=a;V up=norm(a);R=norm(cross(up,F));U=cross(F,R);px=2*tanf(58*.5f*PI/180)/H;SOL=norm(add(ll(-28,-88),mul(up,.55f)));NUV=0;CIDADE=0;CG.brilho=.03f;rot(3,mul(sp,1+2.3f*LR));rot(4,mul(fo,1+2.3f*LR));break;}
 case 12:{FAM=GAS;ESP=1;VIA=.25f;EST=.6f;APERTO=ss(.05f,.62f,PROG);Cam c=cm_orbita(z0,mx(6.2f,4.7f,e),.4f,-20,16,58,e);usa(c);break;}
 case 13:{FAM=LAGO;Cam c=cm_lateral(v(0,1.0f,-1.0f),v(.1f,3.2f,12),74,-2.4f,e);usa(c);BP=v(.75f,BP.y,8.2f);BG=-.5f;ROSA=1.05f;VTORTA=1;VIA=1.0f;NV=v(.80f,.10f,-.60f);V a=dir(13,37);nova(0,mul(a,10),norm(add(mul(a,-.45f),v(.55f,.45f,.3f))),5.2f,1.2f,.75f);GA[0].rosa=.25f;KC=v(.42f,.20f,.36f);AMBC=v(.040f,.026f,.055f);CEUH=v(.060f,.036f,.075f);EST=1.4f;break;}
 case 14:{ESP=1;VIA=0;EST=.30f;SIMT=mx(2.35f,3.75f,PROG);SURTO=.75f;anda(SIMT);V m_=mul(add(C1,C2),.5f);Cam c=cm_revela(add(m_,v(1.2f,1.5f,-4.2f)),m_,58,add(m_,v(2.0f,2.8f,-6.4f)),e);c.giro=mx(-.95f,-.70f,e);LZ=1.7f;usa(c);P=mad(P,U,-.45f);break;}
 case 15:{FAM=SOLAR;ESP=1;VIA=0;EST=.8f;Cam c=cm_orbita(z0,mx(4.6f,5.8f,e),mx(1.6f,2.1f,e),-26,22,54,e);usa(c);V a=norm(add(F,add(mul(U,mx(.12f,.34f,e)),mul(R,mx(.10f,-.04f,e)))));nova(1,mad(P,a,20),norm(add(mul(F,-.55f),v(.35f,.75f,0))),mx(15,5.4f,e),.6f,.62f);GA[0].rosa=.3f;break;}
 case 16:{ESP=1;VIA=0;EST=.35f;SIMT=mx(4.6f,20.f,powf(PROG,1.2f));SURTO=.55f*(1-PROG);OUR=ss(.18f,.62f,PROG);LZ=mx(1.7f,2.9f,PROG);anda(SIMT);Cam c=cm_orbita(mul(add(C1,C2),.5f),mx(7.4f,5.0f,e),1.6f,20,-30,56,e);usa(c);break;}
 case 17:{FAM=LAGO;AGUA=0;GENTE=0;LANT=0;BT=.24f;BP=v(.55f,.10f,5.6f);BG=.75f;NEVE=0;VIA=0;OURO=1;OD=dir(-4,33);EST=.5f;Cam c=cm_revela(v(.15f,.62f,2.2f),v(.3f,1.9f,11),70,v(-.35f,1.35f,-1.4f),e);usa(c);KD=dir(-4,38);KC=v(.62f,.42f,.22f);AMBC=v(.050f,.036f,.026f);CEUB=v(.010f,.008f,.012f);CEUH=v(.060f,.038f,.024f);break;}
 case 18:{FAM=TERRA;ESP=1;VIA=.3f;EST=.5f;SECA=ss(.15f,.92f,PROG);NUV=mx(1,.25f,SECA);CIDADE=0;TGIR=-1.25f+TS*.05f;Cam c=cm_orbita(v(.05f,.12f,0),mx(3.5f,3.0f,e),.35f,-10,14,48,e);usa(c);SOL=norm(v(-.62f,.62f,-.55f));break;}
 case 19:{FAM=MOEDA;ESP=1;MESA=0;MC=v(0,mx(-.55f,.35f,ss(0,.8f,PROG)),0);float a=.35f+2.0f*TS-.08f*TS*TS;MX=norm(v(1,.18f,0));V u=cross(v(0,0,1),MX);MY=add(mul(u,cosf(a)),mul(v(0,0,1),sinf(a)));MZ=cross(MX,MY);Cam c=cm_aproxima(v(.5f,-.8f,-4.4f),v(0,.10f,0),50,.24f,e);usa(c);PN[0]=mt_painel(v(-3.4f,2.6f,-3.2f),z0,1.3f,1.6f,v(2.5f,2.15f,1.7f));PN[1]=mt_painel(v(3.6f,.5f,2.5f),z0,.9f,2.0f,v(1.5f,2.6f,5.5f));break;}
 case 20:{FAM=MOEDA;ESP=1;MESA=1;float tl=.05f+.13f*PROG,a=-.6f+2.3f*TS-.05f*TS*TS;V n=norm(v(sinf(tl)*cosf(a*.33f),cosf(tl),sinf(tl)*sinf(a*.33f)));V h=norm(cross(n,v(sinf(a),0,cosf(a))));MX=h;MY=n;MZ=cross(MX,MY);MC=v(0,MR*cosf(tl)+ME*sinf(tl)*.4f,0);Cam c=cm_orbita(v(0,.98f,0),mx(4.6f,3.5f,e),mx(1.3f,.55f,e),-30,24,50,e);usa(c);PN[0]=mt_painel(v(-3.6f,3.4f,-2.6f),v(0,1,0),1.4f,1.5f,v(2.6f,2.2f,1.75f));PN[1]=mt_painel(v(3.8f,1.6f,2.2f),v(0,1,0),.8f,1.8f,v(.55f,1.0f,2.3f));break;}
 case 21:{ESP=1;VIA=0;EST=.6f;nova(1,v(0,.42f,.4f),norm(v(.22f,.80f,-.52f)),1.45f,.5f+TS*.02f,.95f);nova(2,v(mx(.42f,.30f,e),mx(-.95f,-.86f,e),mx(-.7f,-.45f,e)),norm(v(-.2f,.45f,-.85f)),.46f,.3f+TS*.03f,1.0f);Cam c=cm_orbita(v(.06f,-.50f,0),mx(4.9f,3.9f,e),.5f,12,-14,50,e);usa(c);rot(5,add(GA[0].c,v(0,1.02f,0)));rot(6,add(GA[1].c,v(0,.58f,0)));break;}
 case 22:{ESP=1;VIA=0;EST=.5f;float u=PROG;V via=v(mx(-.35f,-1.25f,ss(0,1,u)),mx(-1.55f,.10f,u),0),an=v(mx(.55f,1.15f,u),mx(2.5f,-.55f,u),mx(.5f,.3f,u));nova(1,via,norm(v(.35f,.25f,-.9f)),.92f,TS*.05f,1.0f);nova(0,an,norm(v(-.55f,.40f,-.72f)),1.12f,.5f+TS*.04f,1.0f);nova(2,add(via,v(-.92f,-.42f,-.3f)),norm(v(-.2f,.3f,-.9f)),.27f,1,1.0f);Cam c=cm_revela(v(.3f,.4f,-5.8f),v(0,-.55f,0),56,v(-.4f,-.9f,-6.2f),e);usa(c);rot(7,add(an,v(0,1.0f,0)));rot(8,add(via,v(0,-.80f,0)));break;}
 case 23:{FAM=TERRA;ESP=1;VIA=.2f;EST=.6f;TGIR=-1.1f+TS*.02f;float k=ss(.12f,.70f,PROG);Cam c=cm_orbita(v(0,.62f,0),2.75f,.10f,-16,10,56,e);usa(c);V d0=norm(add(F,add(mul(U,mx(-.20f,.115f,k)),mul(R,.17f))));SOL=d0;nova(0,mad(P,norm(add(F,add(mul(U,.30f),mul(R,-.16f)))),14),norm(v(.50f,.55f,-.60f)),6.0f,.8f,mx(1.0f,.42f,k));nova(1,mad(P,norm(add(F,add(mul(U,.44f),mul(R,.20f)))),18),norm(v(-.62f,.35f,-.6f)),4.6f,2.2f,mx(1.0f,.42f,k));break;}
 case 25:{FAM=LAGO;Cam c=cm_revela(v(.1f,.95f,1.8f),v(.45f,2.6f,13),68,v(-.3f,1.55f,-2.8f),e);usa(c);BP=v(.5f,BP.y,7.6f);BG=.62f;ROSA=.45f;VTORTA=.8f;VIA=1.0f;NV=v(.70f,-.30f,.50f);V a=dir(-8,35);nova(0,mul(a,10),norm(add(mul(a,-.75f),v(-.45f,.45f,.1f))),5.6f,2.1f+TS*.015f,1.15f);GA[0].rosa=.5f;KC=v(.36f,.30f,.44f);break;}
 }}
#define RAIO(X,Y) norm(add(F,add(mul(R,((X)-W*.5f)*px),mul(U,(H*.5f-(Y))*px))))
int main(int ac,char**av){(void)ac;W=atoi(av[1]);H=atoi(av[2]);int f0=atoi(av[3]),f1=atoi(av[4]),stp=atoi(av[5]);int SO=getenv("ROT")!=0;K=W/1080.f;if(!SO){TER=carrega("terra.ppm");NOI=carrega("noite.ppm");for(int g=0;g<3;g++)galtex(g);relevos();}
 static float S[64][3];int ns=0;{FILE*g=fopen(av[6],"r");char ln[512];while(fgets(ln,512,g)){if(ln[0]=='#')continue;if(sscanf(ln,"%f %f %f",&S[ns][0],&S[ns][1],&S[ns][2])==3)ns++;}fclose(g);}
 size_t N=(size_t)W*H;im=malloc(N*12);zb=malloc(N*4);float*im2=malloc(N*12);unsigned char*o=malloc(N*3);int w=W/2,h=H/2;float*vp=malloc((size_t)w*h*12),*vt=malloc((size_t)w*h*12),*tm=malloc((size_t)w*h*12);
 for(int fr=f0;fr<f1;fr+=stp){double t0_=omp_get_wtime();S_=fr/30.f;int k=0;while(k<ns-1&&S_>=S[k+1][0]-1e-4f)k++;MODE=(int)S[k][2];DUR=S[k][1]-S[k][0];TS=S_-S[k][0];PROG=cl(TS/DUR,0,1);E=PROG;prepara();
  if(SO){for(int i=0;i<NRT;i++){float x,y;if(proj(RT[i].p,&x,&y,0))printf("%d %d %.1f %.1f\n",fr,RT[i].id,x,y);}continue;}
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){float t;V d=RAIO(x+.5f,y+.5f);V c=cena(P,d,&t,h01(x,y,fr));size_t i=(size_t)y*W+x;im[i*3]=c.x;im[i*3+1]=c.y;im[i*3+2]=c.z;zb[i]=t*dot(d,F);}
  if(FAM!=ESPACO&&FAM!=GAS&&!getenv("RAPIDO")){memcpy(im2,im,N*12); // bordas: mais 3 amostras
   #define TM_(j) (im2[(j)*3]+im2[(j)*3+1])*.5f/(.6f+(im2[(j)*3]+im2[(j)*3+1])*.5f)
   #pragma omp parallel for schedule(dynamic,4)
   for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){size_t i=(size_t)y*W+x;size_t vz[4]={i-1,i+1,i-W,i+W};float a=0,zz=0;for(int q=0;q<4;q++){a=fmaxf(a,fabsf(TM_(i)-TM_(vz[q])));zz=fmaxf(zz,fabsf(zb[i]-zb[vz[q]])/fminf(zb[i],zb[vz[q]]));}
    if(zb[i]>5e3f&&zz<.05f)continue;if(a>.07f||(zz>.15f&&a>.02f)){float sx[3]={.2f,.85f,.6f},sy[3]={.8f,.6f,.12f};V m=v(fminf(im2[i*3],9),fminf(im2[i*3+1],9),fminf(im2[i*3+2],9));for(int q=0;q<3;q++){float t;V c=cena(P,RAIO(x+sx[q],y+sy[q]),&t,h01(x,y,fr+q*7+1));m=add(m,v(fminf(c.x,9),fminf(c.y,9),fminf(c.z,9)));}im[i*3]=m.x*.25f;im[i*3+1]=m.y*.25f;im[i*3+2]=m.z*.25f;}}}
  if(FAM==GAS){
   #pragma omp parallel for schedule(dynamic,4)
   for(int y=0;y<h;y++)for(int x=0;x<w;x++){float T;V c=gas(P,RAIO(x*2+1,y*2+1),20,h01(x,y,fr),&T);size_t i=((size_t)y*w+x)*3;vp[i]=c.x;vp[i+1]=c.y;vp[i+2]=c.z;vt[i]=vt[i+1]=vt[i+2]=T;}
   mt_borra(vp,tm,w,h,K*1.1f);mt_borra(vt,tm,w,h,K*1.1f);
   #pragma omp parallel for
   for(int y=0;y<H;y++)for(int x=0;x<W;x++){float gx_=cl((x+.5f)*.5f-.5f,0,w-1.001f),gy_=cl((y+.5f)*.5f-.5f,0,h-1.001f);int i=gx_,j=gy_;gx_-=i;gy_-=j;for(int c=0;c<3;c++){float*u=&im[((size_t)y*W+x)*3+c];*u=*u*BLN(vt)+BLN(vp);}}
   for(int i=0;i<150;i++){float u=ss(.30f+.5f*h01(i,1,51),.42f+.5f*h01(i,1,51),PROG);if(u<=0)continue;V q=v((h01(i,2,51)-.5f)*.75f,(h01(i,3,51)-.5f)*3.6f,(h01(i,4,51)-.5f)*2.4f);q.x+=.35f*(noise(v(q.y*1.3f,q.z,3))-.5f);float X,Y,z;if(!proj(q,&X,&Y,&z))continue;float m=p2(h01(i,5,51)),f=u*(1+1.8f*expf(-p2((PROG-.42f-.5f*h01(i,1,51))/.03f)));V c=h01(i,6,51)<.75f?v(.75f,.95f,1.6f):v(1.5f,1.2f,.8f);ponto(X,Y,(1.1f+1.9f*m)*K,mul(c,f*(1.5f+4*m)));if(m>.42f)brilho(X,Y,20+34*m,mul(c,.40f*f));}}
  if(SIMT>=0){anda(SIMT);batida(LZ,SURTO,OUR);}
  float X,Y,z;
  if(PTS==1){float r=1/px;for(int i=0;i<150000;i++){float q=-.34f*logf(1-.95f*h01(i,1,61)),a=6.2832f*h01(i,2,61);V s=v(q*cosf(a),(h01(i,3,61)+h01(i,4,61)-1)*.050f,q*sinf(a));V d=sub(s,P);float zz=dot(d,F);if(zz<.012f)continue;float x=W*.5f+dot(d,R)/zz*r,y=H*.5f-dot(d,U)/zz*r;if(!(x>-9&&y>-9&&x<W+9&&y<H+9))continue;float m=h01(i,5,61),f=(.02f+.9f*m*m*m*m)*.030f/(zz*zz);f=fminf(f,3.5f)*ss(.012f,.06f,zz);if(f<.012f)continue;float t=h01(i,6,61);V c=t<.45f?v(.65f,.85f,1.4f):t<.8f?v(1.1f,1,.9f):v(1.4f,.8f,.45f);ponto(x,y,cl(.0013f/zz*r*.5f,.62f,2.6f)*K,mul(c,f));}}
  if(PTS==2){ // duas populações de estrelas que se cruzam sem bater
   for(int i=0;i<2600;i++){int g=i&1;float B=44,sp=g?-2.6f:3.4f;V q=v((h01(i,1,71)-.5f)*B+(g?-.9f:.9f)*TS,(h01(i,2,71)-.5f)*B,h01(i,3,71)*B-sp*TS*1.6f-(g?0:TS*2.0f));q.z-=B*floorf(q.z/B);q.x-=B*floorf(q.x/B+.5f);if(!proj(q,&X,&Y,&z)||z<1.2f)continue;float m=h01(i,4,71),f=(.25f+3.2f*m*m*m)*ss(B,B*.6f,z)*ss(1.2f,3,z);V c=g?v(1.5f,.92f,.42f):v(.55f,.85f,1.6f);float sg=cl(9/z,.8f,3.4f)*K;ponto(X,Y,sg,mul(c,f));if(z<13&&m>.45f)brilho(X,Y,150/z,mul(c,.16f*f));}
   for(int g=0;g<2;g++){V q=g?v(mx(1.9f,-1.1f,PROG),mx(1.6f,1.0f,PROG),mx(15,8.6f,PROG)):v(mx(-2.0f,1.5f,PROG),mx(-.9f,-.25f,PROG),mx(9.5f,6.6f,PROG));float r=g?.62f:.42f;if(!proj(q,&X,&Y,&z))continue;V c=g?v(3.2f,1.55f,.52f):v(1.5f,2.3f,4.0f);float rp=r/z/px;brilho(X,Y,rp/K*1.55f,mul(c,.42f));int Q=rp+2;
    for(int j=fmaxf(0,Y-Q);j<=fminf(H-1,Y+Q);j++)for(int i=fmaxf(0,X-Q);i<=fminf(W-1,X+Q);i++){float x=(i+.5f-X)/rp,y=(j+.5f-Y)/rp,q2=x*x+y*y;if(q2>1.02f)continue;float nz=sqrtf(fmaxf(1-q2,0));V n=ry(v(x,-y,nz),TS*.15f+g);float d2,ce=mt_celula(add(mul(n,g?9:14),v(0,TS*.12f,0)),&d2,0),f=fbm(add(mul(n,4),v(TS*.05f,0,0)),4),l=(.35f+.65f*nz)*(.55f+.75f*f)*(.70f+.55f*ss(.0f,.5f,d2-ce));float al=ss(1.02f,.985f,q2);float*p=im+((size_t)j*W+i)*3;p[0]=mx(p[0],c.x*l*1.15f,al);p[1]=mx(p[1],c.y*l*1.15f,al);p[2]=mx(p[2],c.z*l*1.15f,al);}}}
  if(MODE==2){V a=mul(norm(LC),1.02f),b=mad(LC,norm(LC),-LUR);float u=cl(TS/(DUR-.35f),0,1);u=u*(1.08f-.08f*u);V an=a;for(int i=0;i<=90;i++){float s=i/90.f;V q=mixv(a,b,s);if(i&&i%3)linha3(an,q,1.1f*K,v(.10f,.20f,.34f));an=q;}an=a;for(int i=1;i<=60;i++){float s=u*i/60;V q=mixv(a,b,s);if(s>u-.42f)linha3(an,q,(1.2f+3.2f*p2(1-(u-s)/.42f))*K,mul(v(1.8f,1.5f,2.6f),.9f*p2(1-(u-s)/.42f)));an=q;}if(proj(mixv(a,b,u),&X,&Y,0)){ponto(X,Y,6*K,v(6,5.2f,5.5f));brilho(X,Y,62,v(1.3f,1.05f,1.7f));}}
  if(MODE==11){V a=norm(LJ[0]),b=norm(LJ[1]),an=a;float u=ss(.22f,.72f,PROG);for(int i=0;i<=120;i++){float s=u*i/120.f;V q=mul(norm(mixv(a,b,.055f+.89f*s)),1.05f+.20f*s*(1-s));if(i&&(i/3)%2==0)linha3(an,q,2.4f*K,v(2.4f,1.9f,1.0f));an=q;}}
  if(MODE==15){for(int i=0;i<5;i++){V n=norm(EIX),a=norm(cross(n,v(0,0,1))),b=cross(n,a),an=z0_();(void)an;int ok=0;V q0=v(0,0,0);for(int j=0;j<=240;j++){float g=j*2*PI/240;V q=add(SC,add(mul(a,PLA[i].a*cosf(g)),mul(b,PLA[i].a*sinf(g))));float x,y,zz;int vis=proj(q,&x,&y,&zz)&&x>=0&&y>=0&&x<W&&y<H&&zb[(size_t)(int)y*W+(int)x]>zz;if(ok&&vis)linha3(q0,q,1.1f*K,v(.16f,.30f,.44f));ok=vis;q0=q;}}if(proj(SC,&X,&Y,0))brilho(X,Y,150,v(1.5f,.95f,.45f));}
  if(MODE==4&&proj(RT[0].p,&X,&Y,0)){for(int j=Y-90*K;j<Y+90*K;j++)for(int i=X-90*K;i<X+90*K;i++)if(i>=0&&j>=0&&i<W&&j<H){float x=(i-X)/K,y=(j-Y)/K,a=x*.55f+y*.83f,b=-x*.83f+y*.55f,q=a*a/(26*26.f)+b*b/(9.5f*9.5f),I=.20f*expf(-q*.5f)+.42f*expf(-q*4);float*p=im+((size_t)j*W+i)*3;p[0]+=I;p[1]+=I*.92f;p[2]+=I*.88f;}}
  if(MODE==16&&proj(mul(add(C1,C2),.5f),&X,&Y,0))brilho(X,Y,190,mul(v(.75f,.47f,.22f),.55f*OUR));
  if(MODE==18){if(proj(mad(P,norm(add(F,add(mul(U,.40f),mul(R,-.20f)))),50),&X,&Y,0)){float k=ss(.0f,1,PROG);ponto(X,Y,mx(16,34,k)*K,v(9,8,6));brilho(X,Y,mx(110,230,k),mul(v(1.6f,1.2f,.7f),mx(.9f,1.7f,k)));}}
  if(MODE==22){V a0=v(-.35f,-1.55f,0);for(int g=0;g<2;g++){V an=v(0,0,0);for(int i=0;i<=90;i++){float s=i/90.f*1.12f;V q=g?v(-.35f+.75f*s,-1.55f+1.75f*s,.1f):v(mx(-.35f,-1.25f,ss(0,1,s)),mx(-1.55f,.10f,s),0);if(i&&(i/2)%2==0&&(g||s<PROG))linha3(an,q,1.6f*K,g?v(.55f,.16f,.14f):v(.35f,1.0f,1.4f));an=q;}}(void)a0;}
  if(MODE==23&&proj(mad(P,SOL,400),&X,&Y,0)){V o9=P;float t=esfera(o9,SOL,z0_(),1,0);float b=-dot(o9,SOL),hh=len(mad(o9,SOL,b))-1;float vis=t>0?0:ss(0,.05f,hh);float hor=expf(-p2(hh/.05f));if(vis>0||hor>0){ponto(X,Y,20*K*fmaxf(vis,.01f),mul(v(12,10,7),vis));brilho(X,Y,190,mul(v(1.7f,1.15f,.65f),1.5f*vis+.0f*hor));brilho(X,Y,60,mul(v(2,1.6f,1.1f),vis));}}
  mt_final(im,o,W,H,CG,fr);fwrite(o,1,N*3,stdout);fflush(stdout);fprintf(stderr,"%d modo %d %.1fs\n",fr,MODE,omp_get_wtime()-t0_);}
 return 0;}
