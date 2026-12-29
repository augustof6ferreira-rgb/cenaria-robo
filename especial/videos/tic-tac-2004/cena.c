// Tic Tac 2004: mar, caças, porta-aviões, objeto branco, radar, tela de calor (inventada), arquivo, letras e mapa de luzes. Tudo calculado aqui; nenhuma imagem real.
// uso: ./esp largura altura quadro0 quadro1 passo planos.txt -> rgb24 no stdout · ROT=1: só imprime os pontos dos rótulos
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
#define PI 3.14159265f
typedef struct{float t0,t1,mode,a0,a1,b0,b1,c0,c1,d0,d1,e0,e1,f0,f1,fov;}Shot;
static int MODE;static float TS,DUR,PG,PL;static V P,F,R,U;static float px;
static inline float p2(float x){return x*x;}
static inline V rx(V p,float a){float c=cosf(a),s=sinf(a);return v(p.x,p.y*c-p.z*s,p.y*s+p.z*c);} static inline V ry(V p,float a){float c=cosf(a),s=sinf(a);return v(p.x*c+p.z*s,p.y,-p.x*s+p.z*c);} static inline V rz(V p,float a){float c=cosf(a),s=sinf(a);return v(p.x*c-p.y*s,p.x*s+p.y*c,p.z);}
static void olhar(V p,V t,float ro){P=p;F=norm(sub(t,p));V up=fabsf(F.y)>.985f?v(0,0,1):v(0,1,0);R=norm(cross(up,F));U=cross(F,R);V r=add(mul(R,cosf(ro)),mul(U,sinf(ro)));U=sub(mul(U,cosf(ro)),mul(R,sinf(ro)));R=r;}
static int proj(V q,int W,int H,float*x,float*y){V r=sub(q,P);float z=dot(r,F);if(z<.02f)return 0;*x=W*.5f+dot(r,R)/z/px;*y=H*.5f-dot(r,U)/z/px;return 1;}
// ---------------------------------------------------------------- céu
static V SOL,LSOL,ZEN,HOR,HSOL;static float CIRRO=.5f,ALT0;
static void luz(int k){ // 0 = dia, 1 = fim de tarde, 2 = muito alto, 3 = manhã dourada
 if(k==0){SOL=norm(v(-.62f,.66f,.42f));LSOL=v(2.15f,1.95f,1.62f);ZEN=v(.026f,.085f,.255f);HOR=v(.255f,.405f,.56f);HSOL=v(.62f,.60f,.53f);}
 if(k==1){SOL=norm(v(.30f,.115f,.95f));LSOL=v(2.9f,1.45f,.62f);ZEN=v(.030f,.055f,.145f);HOR=v(.27f,.19f,.21f);HSOL=v(.92f,.40f,.14f);}
 if(k==2){SOL=norm(v(-.55f,.62f,.30f));LSOL=v(2.4f,2.25f,2.05f);ZEN=v(.004f,.010f,.040f);HOR=v(.24f,.43f,.68f);HSOL=v(.75f,.80f,.80f);}
 if(k==3){SOL=norm(v(-.80f,.23f,.45f));LSOL=v(2.9f,1.85f,1.05f);ZEN=v(.036f,.080f,.19f);HOR=v(.34f,.34f,.38f);HSOL=v(.95f,.60f,.32f);}}
static V ceu(V d,int det){float y=fmaxf(d.y,0),s=cl(dot(d,SOL),-1,1),q=.5f+.5f*s;V h=mixv(HOR,HSOL,powf(q,5));V c=mixv(h,ZEN,1-expf(-y*(MODE==6?9.f:4.2f)));
 c=add(c,mul(LSOL,.050f*powf(q,24)+.10f*powf(q,220)));if(det>0){c=add(c,mul(LSOL,14*ss(.99984f,.99993f,s)));
  if(CIRRO>0&&d.y>.02f){float k=1/(d.y+.09f);V a=v(d.x*k*.75f+3,d.z*k*2.1f+.3f*d.x*k,1.7f+TS*.004f);float w=fbm(a,3),n=fbm(v(a.x*1.6f+w*2.2f,a.y*1.1f+w,4),5);float m=ss(.50f,.80f,n+.22f*(w-.5f))*ss(.02f,.22f,d.y)*CIRRO;c=mixv(c,add(mul(h,.55f),mul(LSOL,.17f+.28f*powf(q,6))),m*.75f);}}
 return c;}
// ---------------------------------------------------------------- mar calmo com uma mancha de espuma
static float FOAMR,FOAMK=1;static int ESTEIRA;static float SEAV; // SEAV: quanto o mar corre para trás (câmera acompanhando o voo)
static inline float vn(float x,float y,int s,float*dx,float*dy){int i=(int)floorf(x),j=(int)floorf(y);x-=i;y-=j;float a=h01(i,j,s),b=h01(i+1,j,s),c=h01(i,j+1,s),d=h01(i+1,j+1,s),u=x*x*(3-2*x),w=y*y*(3-2*y),k=a-b-c+d;*dx=6*x*(1-x)*((b-a)+k*w);*dy=6*y*(1-y)*((c-a)+k*u);return a+(b-a)*u+(c-a)*w+k*u*w;}
static float mar(float x,float z,float foot,V*n,float*var){static const float la[8]={61,27,13,6.1f,2.9f,1.37f,.64f,.30f},am[8]={.012f,.017f,.022f,.027f,.032f,.036f,.038f,.036f};float h=0,gx=0,gz=0,vr=.0003f;
 for(int i=0;i<8;i++){float w=ss(.62f*la[i],.16f*la[i],foot);vr+=am[i]*am[i]*(1-w*w)*1.1f;if(w<=0)continue;float an=.6f+i*1.27f,c=cosf(an),s=sinf(an),k=1/la[i],vel=1.1f*sqrtf(la[i])*k*TS;
  for(int j=0;j<2;j++){float X=(x*c-z*s)*k*(j?1.13f:1)+(j?-vel:vel),Z=(x*s+z*c)*k*(j?.91f:1)*1.35f+(j?vel*.6f:vel*.3f)+j*7,dx,dz;float q=vn(X,Z,i*2+j,&dx,&dz);h+=w*am[i]*la[i]*.5f*(q-.5f);dx*=w*am[i]*.5f*(j?1.13f:1);dz*=w*am[i]*.5f*1.35f*(j?.91f:1);gx+=dx*c+dz*s;gz+=-dx*s+dz*c;}}
 *n=norm(v(-gx,1,-gz));*var=vr;return h;}
static float espuma(float x,float z,float foot,float*leite){ // 0..1; leite = água clara de bolhas em volta
 float m=0;*leite=0;if(FOAMR>0){float r=sqrtf(x*x+z*z);if(r<FOAMR*2.4f){float a=fbm(v(x*.05f+4,z*.05f,TS*.10f),3)-.5f,q=r+a*FOAMR*1.1f;float c=ss(FOAMR,FOAMR*.35f,q),b=ss(FOAMR*1.75f,FOAMR*.7f,q);V w=v(x*.13f,z*.13f,TS*.55f);float u=noise(w),t=noise(add(w,v(7,3,1)));float s1=mt_crista(v(x*.17f+u*1.8f,z*.17f+t*1.8f,TS*.50f),4),s2=foot<.5f?mt_crista(v(x*.75f+t*1.4f,z*.75f+u*1.4f,TS*.9f),3):.45f;
   m=cl(ss(.36f,.66f,s1*.72f+s2*.34f)*c*1.15f+ss(.55f,.80f,s1*.6f+s2*.5f)*b*.8f,0,1)*FOAMK;*leite=b*FOAMK*(.55f+.45f*u);}}
 if(ESTEIRA&&z<168&&z>-2600&&fabsf(x)<700){float d=-150-z,ax=fabsf(x);float n=mt_crista(v(x*.050f,z*.035f+TS*.25f,TS*.3f),4),n2=mt_crista(v(x*.21f,z*.16f+TS*.9f,TS*.5f),3);
  if(d>-20){float w=17+d*.030f,k=ss(w*1.25f,w*.45f,ax)*expf(-fmaxf(d,0)/1100);m=fmaxf(m,k*ss(.25f,.62f,n*.7f+n2*.4f));*leite=fmaxf(*leite,k*.9f);}
  float w2=20.5f+(165-z)*.20f,e=fabsf(ax-w2)/(1.6f+(165-z)*.012f);float k2=.85f*expf(-e*e)*ss(170,140,z)*expf(-(165-z)/330.f);m=fmaxf(m,k2*ss(.30f,.60f,n*.6f+n2*.5f));
  if(z>-165){float b=ss(8,0,ax-19.5f)*.9f;m=fmaxf(m,b*ss(.28f,.5f,n2));}}
 return m;}
// ---------------------------------------------------------------- objetos
enum{T_CAPS=1,T_JATO,T_NAVIO,T_AVIAO};
enum{M_CINZA=1,M_VIDRO,M_BOCAL,M_QUENTE,M_BOCA,M_BRANCO,M_CONVES,M_CASCO,M_ILHA,M_ANTENA,M_CIVIL,M_JANELA};
typedef struct{int tipo;V o,x,y,z;float r,quente,estica;}Obj;static Obj OB[24];static int NOB;
static Obj*poe(int tipo,V o,V frente,float giro){Obj*b=&OB[NOB++];b->tipo=tipo;b->o=o;b->z=norm(frente);V up=fabsf(b->z.y)>.985f?v(1,0,0):v(0,1,0);V x=norm(cross(up,b->z)),y=cross(b->z,x);b->x=add(mul(x,cosf(giro)),mul(y,sinf(giro)));b->y=cross(b->z,b->x);b->quente=.5f;b->estica=1;b->r=tipo==T_CAPS?7.4f:tipo==T_JATO?10.6f:tipo==T_AVIAO?25.f:178.f;return b;}
static inline V loc(const Obj*b,V p){V q=sub(p,b->o);return v(dot(q,b->x),dot(q,b->y),dot(q,b->z));} static inline V glo(const Obj*b,V q){return add(b->o,add(add(mul(b->x,q.x),mul(b->y,q.y)),mul(b->z,q.z)));} static inline V gdir(const Obj*b,V q){return add(add(mul(b->x,q.x),mul(b->y,q.y)),mul(b->z,q.z));}
static float poli(float x,float y,const float*p,int n){float d=1e9f,s=1;for(int i=0,j=n-1;i<n;j=i++){float ex=p[j*2]-p[i*2],ey=p[j*2+1]-p[i*2+1],wx=x-p[i*2],wy=y-p[i*2+1],t=cl((wx*ex+wy*ey)/(ex*ex+ey*ey),0,1),bx=wx-ex*t,by=wy-ey*t;d=fminf(d,bx*bx+by*by);int c1=y>=p[i*2+1],c2=y<p[j*2+1],c3=ex*wy>ey*wx;if((c1&&c2&&c3)||(!c1&&!c2&&!c3))s=-s;}return s*sqrtf(d);}
static inline float ext(float d,float h){return fminf(fmaxf(d,h),0)+sqrtf(p2(fmaxf(d,0))+p2(fmaxf(h,0)));}
static inline float smin(float a,float b,float k){float h=fmaxf(k-fabsf(a-b),0)/k;return fminf(a,b)-h*h*k*.25f;}
static inline float caixa(V p,V b,float r){V q=v(fabsf(p.x)-b.x+r,fabsf(p.y)-b.y+r,fabsf(p.z)-b.z+r);return len(v(fmaxf(q.x,0),fmaxf(q.y,0),fmaxf(q.z,0)))+fminf(fmaxf(q.x,fmaxf(q.y,q.z)),0)-r;}
static inline float cilz(V p,float r,float h,float b){return ext(sqrtf(p.x*p.x+p.y*p.y)-r+b,fabsf(p.z)-h+b)-b;}
static inline float seg(V p,V a,V b,float r){V q=sub(p,a),e=sub(b,a);float h=cl(dot(q,e)/dot(e,e),0,1);return len(mad(q,e,-h))-r;}
#define C_(d,m) {float _d=(d);if(_d<r){r=_d;M=m;}}
static float jato(V p,int*mm){static const float asa[]={1.0f,1.5f,5.9f,-1.5f,5.9f,-3.7f,1.0f,-4.5f},lex[]={.40f,6.0f,.95f,4.9f,1.75f,1.2f,1.2f,.6f,.40f,.6f},est[]={.9f,-5.7f,3.35f,-7.7f,3.35f,-9.0f,.9f,-8.3f},der[]={0,-3.4f,2.75f,-5.7f,2.75f,-7.2f,0,-6.7f};
 int M=0;float r=99,x=fabsf(p.x);V q=v(x,p.y,p.z);
 {float t=cl((8.9f-p.z)/5.6f,.0f,1),k=powf(t+.0004f,.60f),a=ss(3.2f,-1.5f,p.z),w=.80f*k+.50f*a,h=.74f*k-.06f*a;float cy=-.10f*(1-t)-.02f;float e=sqrtf(p2(p.x/w)+p2((p.y-cy)/h)),d=(e-1)*fminf(w,h);d=fmaxf(d,p.z-8.9f);d=fmaxf(d,-7.3f-p.z);
  float m=cilz(v(x-.66f,p.y+.02f,p.z+3.6f),.66f,3.9f,.15f);d=smin(d,m,.45f);float in=caixa(v(x-1.10f,p.y+.36f,p.z+.6f),v(.42f,.44f,2.5f),.16f);d=smin(d,in,.22f);C_(d,M_CINZA);if(p.z>1.86f&&in<.10f&&fabsf(p.y+.36f)<.33f&&fabsf(x-1.10f)<.32f)M=M_BOCA;}
 C_(ext(poli(x,p.z,lex,5),fabsf(p.y-.14f)-.035f)-.03f,M_CINZA);
 if(p.z<2.2f){float k=cl((x-1)/4.9f,0,1);C_(ext(poli(x,p.z,asa,4),fabsf(p.y-.12f)-mx(.10f,.025f,k)*ss(-4.4f,-2.4f,p.z+1.0f*k))-.022f,M_CINZA);if(x>4.5f)C_(seg(q,v(5.95f,.12f,-.9f),v(5.95f,.12f,-3.8f),.075f),M_CINZA);}
 if(p.z<-3){C_(ext(poli(x,p.z,est,4),fabsf(p.y+.06f)-.045f)-.02f,M_CINZA);V k=v(x-1.02f,p.y-.45f,p.z);float c=.9397f,s=.342f;V g=v(k.x*c-k.y*s,k.x*s+k.y*c,k.z);C_(ext(poli(g.y,g.z,der,4),fabsf(g.x)-.05f)-.02f,M_CINZA);
  V b=v(x-.62f,p.y+.02f,p.z+7.9f);float rr=.60f-.16f*ss(.55f,-.75f,b.z)*1.0f,rd=sqrtf(b.x*b.x+b.y*b.y);C_(fmaxf(ext(rd-rr,fabsf(b.z)-.62f),-(rd-rr+.07f)),M_BOCAL);C_(ext(rd-.5f,fabsf(b.z-.15f)-.03f),M_QUENTE);}
 {V c=v(p.x/.47f,(p.y-.58f)/.66f,(p.z-3.9f)/2.35f);float e=len(c);C_((e-1)*.47f,M_VIDRO);if(M==M_VIDRO&&(fabsf(p.z-4.0f)<.06f||fabsf(p.z-5.15f)<.05f||p.y<.62f))M=M_CINZA;}
 *mm=M;return r;}
static float capsula(V p,float es,int*mm){*mm=M_BRANCO;float h=4.75f*es;p.z-=cl(p.z,-h,h);return len(p)-2.30f;}
static float aviao(V p,int*mm){static const float asa[]={1.5f,5.0f,17.5f,-4.6f,17.5f,-6.3f,6,-2.6f,1.5f,-2.4f},est[]={.3f,-15.4f,6.2f,-18.6f,6.2f,-19.8f,.3f,-18.6f},der[]={1.2f,-13.2f,7.4f,-18.2f,7.4f,-20.2f,1.2f,-18.8f};int M=0;float r=99,x=fabsf(p.x);
 {float w=1.95f*(1-p2(cl((p.z-13)/7.f,0,1)))*(1-.80f*p2(cl((-p.z-9)/12.f,0,1)))+.02f,cy=.9f*ss(-9,-21,p.z);float d=(sqrtf(p.x*p.x+p2(p.y-cy))-w);d=fmaxf(d,fabsf(p.z)-20.2f)*.8f;C_(d,M_CIVIL);if(d<.05f&&fabsf(p.y-.45f)<.22f&&p.z<15.5f&&p.z>-14&&fabsf(p.z*1.9f-floorf(p.z*1.9f)-.5f)<.27f)M=M_JANELA;}
 float dy=p.y+.9f-.085f*x;C_(ext(poli(x,p.z,asa,5),fabsf(dy)-mx(.26f,.06f,x/17.5f))-.05f,M_CIVIL);C_(ext(poli(x,p.z,est,4),fabsf(p.y-1.1f)-.07f)-.04f,M_CIVIL);C_(ext(poli(p.y,p.z,der,4),x-.10f)-.04f,M_CASCO);
 V e=v(x-5.6f,p.y+1.65f,p.z-3.2f);C_(cilz(e,1.02f,1.75f,.18f),M_CIVIL);if(M==M_CIVIL&&e.z>1.70f&&e.x*e.x+e.y*e.y<.72f)M=M_BOCA;*mm=M;return r;}
static float navio(V p,int*mm){static const float con[]={-13,166,12,166,20,112,31,30,35,-60,30,-150,22,-166,-22,-166,-30,-120,-41,-40,-41,30,-24,78,-19,120};int M=0;float r=1e4f;
 {float t=cl((166-p.z)/95.f,0,1),w=20.5f*powf(t+.0005f,.55f)*mx(.62f,1,ss(-2,17,p.y))*mx(1,.86f,ss(-120,-166,p.z));float d=ext((fabsf(p.x)-w)*.75f,fabsf(p.y-6)-11.5f);d=fmaxf(d,fabsf(p.z)-163.f);C_(d,M_CASCO);}
 C_(ext(poli(p.x,p.z,con,13),fabsf(p.y-18.6f)-1.3f),M_CONVES);C_(caixa(sub(p,v(-31,14.5f,-5)),v(8,3.2f,36),1),M_CASCO);C_(caixa(sub(p,v(28,14.5f,-30)),v(5,3.2f,70),1),M_CASCO);
 {V q=sub(p,v(28.5f,20,-52));if(len(sub(q,v(0,18,0)))<46){C_(caixa(sub(q,v(0,7,0)),v(4.2f,7.5f,14),.6f),M_ILHA);C_(caixa(sub(q,v(-.6f,16,2)),v(5.0f,2.6f,9),.5f),M_ILHA);C_(caixa(sub(q,v(0,20.5f,1)),v(3.4f,2.2f,6),.4f),M_ILHA);C_(seg(q,v(0,20,-1),v(0,43,-1),.55f),M_ANTENA);C_(seg(q,v(-6,33,-1),v(6,33,-1),.28f),M_ANTENA);C_(seg(q,v(-4,38,-1),v(4,38,-1),.22f),M_ANTENA);V a=ry(sub(q,v(0,26.5f,5)),TS*1.1f);C_(caixa(a,v(4.2f,1.5f,.35f),.2f),M_ANTENA);C_(caixa(sub(q,v(0,12,-19)),v(2.6f,12,2.6f),.4f),M_ILHA);C_(len(sub(q,v(2.4f,24.3f,-5)))-1.9f,M_BRANCO);}
  else C_(len(sub(q,v(0,18,0)))-40,M_ILHA);}
 *mm=M;return r;}
static inline float forma(const Obj*b,V q,int*m){return b->tipo==T_JATO?jato(q,m)*.82f:b->tipo==T_CAPS?capsula(q,b->estica,m):b->tipo==T_AVIAO?aviao(q,m)*.85f:navio(q,m)*.8f;}
static int bate(const Obj*b,V p,V d,float tmax,float*t,int*mat,int passos){V o=sub(p,b->o);float br=b->r*(b->tipo==T_CAPS?fmaxf(1,b->estica):1),bb=dot(o,d),q=bb*bb-dot(o,o)+br*br;if(q<0)return 0;q=sqrtf(q);float a=fmaxf(-bb-q,.0f),z=fminf(-bb+q,tmax);if(z<=a)return 0;V lo=loc(b,p),ld=v(dot(d,b->x),dot(d,b->y),dot(d,b->z));
 for(int i=0;i<passos&&a<z;i++){float s=forma(b,mad(lo,ld,a),mat);if(s<.0004f*a+.002f){*t=a;return 1;}a+=s;}return 0;}
static int cena(V p,V d,float tmax,float*t,int*mat,int passos){int h=-1;*t=tmax;for(int i=0;i<NOB;i++){float a;int m;if(bate(&OB[i],p,d,*t,&a,&m,passos)){*t=a;*mat=m;h=i;}}return h;}
static V normo(const Obj*b,V q,float e){int k;V a=v(1,-1,-1),b_=v(-1,-1,1),c=v(-1,1,-1),f=v(1,1,1);return norm(add(add(mul(a,forma(b,mad(q,a,e),&k)),mul(b_,forma(b,mad(q,b_,e),&k))),add(mul(c,forma(b,mad(q,c,e),&k)),mul(f,forma(b,mad(q,f,e),&k)))));}
static float sombrao(V p){float t;int m;return cena(p,SOL,400,&t,&m,44)>=0?0:1;}
static V CMAR;// cor média do mar visto em reflexo
static V amb(V r,float rug){if(r.y>=0){V c=ceu(r,rug<.25f?1:0);return mixv(c,mixv(HOR,ZEN,.45f),rug*.6f);}return mixv(mixv(HOR,HSOL,.2f),CMAR,ss(0,-.30f-rug*.4f,r.y));}
static V pinta(const Obj*b,V p,V d,float t,int m,int nivel){V q=loc(b,p);float e=fmaxf(b->tipo==T_NAVIO?.05f:.004f,t*px*.6f);V nl=normo(b,q,e),cor=v(.3f,.3f,.3f);float rug=.5f,metal=0;V em=v(0,0,0);
 if(b->tipo!=T_NAVIO&&t*px<.03f&&m!=M_VIDRO)nl=mt_relevo(MT_TINTA,mul(q,.35f),nl,.0035f,fmaxf(.004f,t*px*.6f));V n=gdir(b,nl);if(dot(n,d)>0)n=norm(mad(n,d,-1.05f*dot(n,d)));
 float g=fbm(mul(q,b->tipo==T_NAVIO?.12f:.9f),4),f=t*px<.05f?noise(mul(q,14)):.5f;
 switch(m){
  case M_CINZA:{cor=mixv(v(.115f,.128f,.142f),v(.185f,.200f,.212f),ss(-.25f,.10f,q.y+.35f*(g-.5f)));cor=mul(cor,.80f+.40f*g);float lp=t*px/.030f;if(lp<1){float a=fabsf(q.z/1.18f-floorf(q.z/1.18f)-.5f),c=fabsf(q.x/.93f-floorf(q.x/.93f)-.5f),w=.012f+t*px*.4f;cor=mul(cor,1-.45f*(1-lp)*fmaxf(ss(w,w*.3f,a),ss(w,w*.3f,c)*(fabsf(nl.y)>.5f)));}if(q.z>7.1f)cor=mul(cor,.62f);cor=mul(cor,1-.45f*ss(-4.5f,-7.2f,q.z)*g*1.5f);rug=.38f+.25f*g+.08f*f;break;}
  case M_VIDRO:cor=v(.012f,.014f,.016f);rug=.05f;break;
  case M_BOCAL:cor=mul(v(.24f,.21f,.19f),.5f+g);rug=.38f;metal=1;break;
  case M_QUENTE:{cor=v(.02f,.02f,.02f);em=mul(v(9,3.6f,1.2f),b->quente);break;}
  case M_BOCA:cor=v(.010f,.010f,.012f);rug=.8f;break;
  case M_BRANCO:{float w=fbm(v(q.x*1.6f,q.y*1.6f,q.z*.35f+3),4),u=noise(v(q.x*5,q.y*5,q.z*.7f));cor=mul(mixv(v(.60f,.62f,.635f),v(.68f,.685f,.68f),ss(.30f,.62f,w)),.90f+.10f*u+.06f*f);rug=.15f+.13f*ss(.30f,.75f,w);}break;
  case M_CIVIL:cor=mul(v(.74f,.75f,.77f),.92f+.12f*g);rug=.28f;break; case M_JANELA:cor=v(.03f,.03f,.035f);rug=.1f;break;
  case M_CASCO:cor=mul(b->tipo==T_AVIAO?v(.10f,.20f,.34f):v(.20f,.22f,.235f),.72f+.5f*g);if(b->tipo==T_NAVIO){float s=noise(v(q.x*.4f,q.y*.05f,q.z*.5f));cor=mul(cor,.8f+.35f*s);if(q.y<2.2f)cor=v(.06f,.025f,.02f);}rug=.6f;break;
  case M_ILHA:{cor=mul(v(.27f,.29f,.305f),.8f+.4f*g);float w=q.y-36.2f;if(fabsf(w)<.75f&&fabsf(q.z*.55f-floorf(q.z*.55f)-.5f)<.40f)cor=v(.02f,.03f,.035f);rug=.55f;break;}
  case M_ANTENA:cor=v(.24f,.25f,.26f);break;
  case M_CONVES:{cor=mul(v(.052f,.055f,.060f),.70f+.75f*g);rug=.75f;if(nl.y>.7f){float a=.155f,X=q.x+9,Z=q.z+30,u=X*cosf(a)+Z*sinf(a),w=-X*sinf(a)+Z*cosf(a),aa=fmaxf(.25f,t*px);
    float l=0;if(w>-135&&w<118){l=ss(.45f+aa,.45f,fabsf(fabsf(u)-13.5f));l=fmaxf(l,ss(.5f+aa,.5f,fabsf(u))*(fabsf(w*.035f-floorf(w*.035f)-.5f)<.27f));cor=mul(cor,1-.35f*expf(-u*u/40)*noise(v(u*.8f,w*.02f,1)));}
    for(int k=0;k<2;k++){float cx=k?9.5f:-7.f;if(q.z>62&&q.z<160)l=fmaxf(l,.55f*ss(.3f+aa,.3f,fabsf(fabsf(q.x-cx)-1.6f)));}cor=mixv(cor,v(.50f,.50f,.46f),l*.8f*(.6f+.4f*f));}
   else cor=v(.13f,.14f,.15f);break;}}
 V vv=mul(d,-1);float nv=cl(dot(n,vv),.02f,1),nd=cl(dot(n,SOL),0,1);float sh=1,oc=1;V po=mad(p,n,b->tipo==T_NAVIO?.25f:.03f+t*.0005f);
 if(nd>0&&nivel==0)sh=sombrao(po);
 if(nivel==0&&b->tipo!=T_CAPS){int k;float o=0,w=1,h0=b->tipo==T_NAVIO?3.f:.22f;for(int i=1;i<=3;i++){float h=h0*i;o+=fmaxf(h-forma(b,mad(q,nl,h),&k)*1.2f,0)/h0*w;w*=.55f;}oc=cl(1-.42f*o,.15f,1);}
 V f0=mixv(v(.04f,.04f,.04f),cor,metal),Fr=mt_fresnel(f0,nv,rug),r=mad(d,n,-2*dot(d,n));
 V cd=mul(cor,1-metal);V up=mixv(HOR,ZEN,.35f),dn=add(mul(CMAR,.8f),mul(HOR,.10f));{float a=dot(up,v(.3f,.5f,.2f)),b_=dot(dn,v(.3f,.5f,.2f));up=mixv(up,v(a,a,a),.45f);dn=mixv(dn,v(b_,b_,b_),.45f);}V c=mul(had(cd,mixv(dn,up,.5f+.5f*n.y)),oc*1.05f);
 c=add(c,mul(had(cd,LSOL),nd*sh*(b->tipo==T_CAPS?.70f:.92f)));V h=norm(add(SOL,vv));c=add(c,mul(had(LSOL,mt_fresnel(f0,dot(h,vv),0)),mt_ggx(n,SOL,vv,rug)*nd*sh*2.2f));
 c=add(c,mul(had(Fr,amb(r,rug)),oc));return add(c,em);}
// ---------------------------------------------------------------- mar sombreado
static V bruma(V c,V d,float t){float k=1-expf(-t/(MODE==6?90000.f:26000.f));V h=ceu(norm(v(d.x,.012f,d.z)),0);return mixv(c,h,k);}
static V agua(V p,V d,float*tt){float t=-p.y/d.y;V q=mad(p,d,t),n;float cs=-d.y,foot=t*px/powf(fmaxf(cs,.02f),.72f),var,lt;
 if(p.y<80&&t<900)for(int k=0;k<3;k++){float h=mar(q.x,q.z-SEAV,foot,&n,&var);if(FOAMR>0){float r=len(v(q.x,0,q.z));if(r<FOAMR*1.3f)h+=FOAMK*ss(FOAMR*1.2f,FOAMR*.3f,r)*1.9f*(fbm(v(q.x*.20f,q.z*.20f,TS*.9f),3)-.35f);}t=(h-p.y)/d.y;q=mad(p,d,t);}
 else mar(q.x,q.z-SEAV,foot,&n,&var);
 float es=espuma(q.x,q.z,foot,&lt);if(es>0||lt>0){float e=fmaxf(.25f,foot),b;if(foot<3){float ex=espuma(q.x+e,q.z,foot,&b)-es,ez=espuma(q.x,q.z+e,foot,&b)-es;n=norm(add(n,mul(v(-ex,0,-ez),.55f/e*.6f)));}}
 if(dot(n,d)>-.01f)n=norm(mad(n,d,-(dot(n,d)+.02f)));
 V r=mad(d,n,-2*dot(d,n));if(r.y<.01f){r.y=.01f;r=norm(r);}float nv=cl(-dot(d,n),0,1),sr=sqrtf(var);float fr=.02f+.98f*powf(1-nv,5)/(1+9*sr);
 V re=ceu(norm(v(r.x,r.y+sr*.6f,r.z)),0);float sh=1;if(p.y<700&&t<1500){float a;int m,k=cena(mad(q,n,.05f),r,600,&a,&m,40);if(k>=0&&t<700)re=pinta(&OB[k],mad(q,r,a),r,t+a,m,1);sh=t<900?sombrao(v(q.x,.1f,q.z)):1;}
 V fundo=add(mul(v(.0035f,.0170f,.0290f),1),mul(v(.006f,.030f,.034f),cl(SOL.y*1.3f,0,1)));fundo=had(fundo,mul(LSOL,.42f));fundo=add(fundo,mul(had(v(.05f,.26f,.27f),LSOL),lt*.28f*(.4f+.6f*sh)*cl(SOL.y*1.5f,.2f,1)));
 V c=add(mul(fundo,1-fr),mul(re,fr));
 {V vv=mul(d,-1),h=norm(add(SOL,vv));float nh=cl(dot(n,h),.01f,1),c2=nh*nh,s2=var+.0012f,D=expf(-(1-c2)/c2/(2*s2))/(2*PI*s2*c2*c2),f=.02f+.98f*powf(1-cl(dot(h,vv),0,1),5);float s=D*f/(4*fmaxf(nv,.12f))*sh;c=add(c,mul(LSOL,fminf(s,MODE>=25&&MODE<27?3.0f:9)*(1-es)));}
 if(es>0){float dt=.5f;if(foot<1.6f&&FOAMR>0){float k=ss(1.6f,.4f,foot),a=fbm(v(q.x*.55f,q.z*.55f,TS*.75f),4),b=mt_crista(v(q.x*1.5f+a*2,q.z*1.5f,TS*1.1f),3);dt=mx(.5f,.62f*a+.45f*b,k);es*=mx(1,ss(.22f,.52f,dt+.30f*es),k);}float nd=cl(dot(n,SOL)*.75f+.25f*SOL.y,0,1)*(.50f+1.0f*dt);V w=add(mul(had(v(.80f,.84f,.85f),LSOL),nd*.62f*(.25f+.75f*sh)),mul(mixv(HOR,ZEN,.4f),.55f));c=mixv(c,w,cl(es,0,1)*.93f);}
 *tt=t;return c;}
static V fora(V p,V d,float*tt){float t=1e9f;int m,k=-1;float a;k=cena(p,d,1e5f,&a,&m,110);V c;
 if(k>=0&&(d.y>=0||p.y+d.y*a>-.4f)){t=a;c=pinta(&OB[k],mad(p,d,a),d,a,m,0);c=bruma(c,d,a);}
 else if(d.y<-.0004f&&p.y>0){c=agua(p,d,&t);c=bruma(c,d,t);}
 else c=ceu(d,1);*tt=fminf(t,1e6f);return c;}
// ---------------------------------------------------------------- nuvens baixas e vapor (meia resolução)
static float NB=900,NT=1500,NC=0;static int VAPOR;
static float dnuv(V q){float h=(q.y-NB)/(NT-NB);if(h<0||h>1)return 0;V a=v(q.x*.00062f+4,q.y*.0011f,q.z*.00062f+TS*.002f);float m=fbm(a,3);float c=m-(1-NC)-.16f*fabsf(h-.35f);if(c<-.10f)return 0;float n=fbm(mul(q,.0052f),4);return cl((c+.30f*(n-.5f))*9,0,1)*.014f;}
static V nuvens(V p,V d,float tm,float jit,float*T){*T=1;V c=v(0,0,0);if(fabsf(d.y)<1e-4f)d.y=1e-4f;float a=(NB-p.y)/d.y,b=(NT-p.y)/d.y;if(a>b){float x=a;a=b;b=x;}a=fmaxf(a,0);b=fminf(fminf(b,tm),26000);if(b<=a)return c;int N=26;float s=fminf((b-a)/N,260),tr=1,g=cl(dot(d,SOL),0,1);V luzc=mul(LSOL,.62f+1.1f*powf(g,8)),som=add(mul(ZEN,.55f),mul(HOR,.42f));
 for(int i=0;i<N&&tr>.03f;i++){float t=a+(i+jit)*s;V q=mad(p,d,t);float r=dnuv(q);if(r<=0)continue;float o=dnuv(mad(q,SOL,70))*110+dnuv(mad(q,SOL,190))*190;float e=expf(-r*s);V L_=bruma(add(som,mul(luzc,expf(-o*1.1f))),d,t);c=mad(c,L_,tr*(1-e));tr*=e;}*T=tr;return c;}
static float dvap(V q){ // vapor da catapulta no convés
 float z=q.z,x=q.x-9.5f,y=q.y-20;if(y<0||y>9||z<60||z>165)return 0;float w=1.0f+.30f*y+.03f*(165-z),g=(x-.25f*y)*(x-.25f*y)/(w*w);if(g>6)return 0;float n=fbm(v(q.x*.42f,q.y*.36f-TS*.9f,q.z*.30f+TS*2.0f),4);return expf(-g)*cl((n-.38f)*4,0,1)*expf(-y*.42f)*.55f;}
// ---------------------------------------------------------------- cenas de dentro
enum{I_PAREDE=1,I_TELA,I_ACO,I_PLAST,I_BOTAO,I_LATAO,I_LETRA,I_CARTAO,I_TELINHA,I_PINTADO,I_VIDRO};
static float (*MP)(V,int*);static float ID;
#pragma omp threadprivate(ID)
static float imar(V p,V d,float t,float tm,int n,int*m){for(int i=0;i<n&&t<tm;i++){float s=MP(mad(p,d,t),m);if(s<.0004f*t+.0002f)return t;t+=s;}return -1;}
static V inor(V p,float e){int k;V a=v(1,-1,-1),b=v(-1,-1,1),c=v(-1,1,-1),f=v(1,1,1);return norm(add(add(mul(a,MP(mad(p,a,e),&k)),mul(b,MP(mad(p,b,e),&k))),add(mul(c,MP(mad(p,c,e),&k)),mul(f,MP(mad(p,f,e),&k)))));}
static float isom(V p,V l,float tm,float dur){float r=1,t=.012f;int k;for(int i=0;i<28&&t<tm;i++){float s=MP(mad(p,l,t),&k);r=fminf(r,dur*s/t);if(r<.01f)return 0;t+=cl(s,.008f,.18f);}return ss(0,1,r);}
static float iocl(V p,V n){float o=0,w=1;int k;for(int i=1;i<=4;i++){float h=.012f*i*i;o+=(h-fminf(MP(mad(p,n,h),&k),h))*w;w*=.62f;}return cl(1-6*o,0,1);}
static float TX_,TY_;// meia largura e meia altura da tela
static float console(V p,int*mm){int M=0;float r=9;
 {V q=sub(p,v(0,1.15f,0));float b=caixa(q,v(TX_+.085f,TY_+.085f,.09f),.03f),i=caixa(sub(q,v(0,0,-.07f)),v(TX_,TY_,.10f),.035f);C_(fmaxf(b,-i),I_PLAST);C_(caixa(sub(q,v(0,0,.03f)),v(TX_+.01f,TY_+.01f,.05f),.02f),I_TELA);}
 C_(caixa(sub(p,v(0,1.05f,.36f)),v(1.6f,1.1f,.28f),.03f),I_PINTADO);
 for(int k=-1;k<=1;k+=2){V q=sub(p,v(k*(TX_+.40f),1.28f,.02f));C_(fmaxf(caixa(q,v(.25f,.20f,.07f),.02f),-caixa(sub(q,v(0,0,-.07f)),v(.21f,.16f,.05f),.015f)),I_PLAST);C_(caixa(sub(q,v(0,0,.0f)),v(.21f,.16f,.012f),.01f),I_TELINHA);
  V b=sub(p,v(k*(TX_+.40f),.94f,.055f));float X=cl(roundf(b.x/.095f),-2,2),Y=cl(roundf(b.y/.095f),-1,1);V e=v(b.x-X*.095f,b.y-Y*.095f,b.z+.02f);C_(cilz(e,.026f,.030f,.006f),I_ACO);C_(caixa(v(e.x,e.y-.014f,e.z+.032f),v(.004f,.012f,.004f),.001f),I_CARTAO);}
 {V q=sub(p,v(0,.50f+.12f,-.26f));q=rx(q,.42f);C_(caixa(q,v(1.5f,.035f,.26f),.02f),I_PLAST);float X=cl(roundf(q.x/.078f),-14,14),Z=cl(roundf(q.z/.078f),-2,2);V e=v(q.x-X*.078f,q.y-.040f,q.z-Z*.078f);float h=h01((int)X+40,(int)Z+9,3);if(h>.14f){float a=caixa(e,v(.029f,.016f,.029f),.007f);if(a<r){r=a;M=I_BOTAO;ID=h;}}else r=fminf(r,fmaxf(.03f,len(e)-.03f));}
 *mm=M;return r;}
static float arquivo(V p,int*mm){int M=0;float r=9;float X=roundf(p.x/.62f),Y=cl(roundf(p.y/.34f),-6,6);V q=v(p.x-X*.62f,p.y-Y*.34f,p.z);ID=h01((int)X+30,(int)Y+30,5);r=fabsf(p.z-.055f)-.03f;M=I_PLAST;
 float sai=(X==0&&Y==0)?0:.004f*(ID-.5f);C_(caixa(sub(q,v(0,0,sai)),v(.298f,.158f,.022f),.007f),I_PINTADO);C_(caixa(sub(q,v(0,.065f,-.024f)),v(.078f,.032f,.006f),.003f),I_ACO);C_(caixa(sub(q,v(0,.065f,-.030f)),v(.068f,.023f,.003f),.001f),I_CARTAO);
 {V e=sub(q,v(0,-.035f,-.062f));C_(seg(e,v(-.085f,0,0),v(.085f,0,0),.0095f),I_ACO);float x=fabsf(e.x)-.085f;C_(seg(v(x,e.y,e.z),v(0,0,0),v(0,0,.05f),.0095f),I_ACO);}
 {V e=sub(p,v(.200f,-.075f,-.040f));if(len(e)<.16f){C_(caixa(sub(e,v(0,.050f,.008f)),v(.035f,.012f,.014f),.004f),I_ACO);V c=v(e.x,e.y+.012f,e.z+.012f);c.y-=cl(c.y,0,.02f);float a=sqrtf(c.x*c.x+c.y*c.y)-.030f;float to=sqrtf(a*a+c.z*c.z)-.0075f;C_(fmaxf(to,-(e.y+.012f)),I_ACO);C_(caixa(sub(e,v(0,-.050f,-.012f)),v(.050f,.042f,.017f),.008f),I_LATAO);C_(cilz(sub(e,v(0,-.055f,-.030f)),.010f,.004f,.001f),I_PLAST);}else C_(len(e)-.14f,I_LATAO);}
 *mm=M;return r;}
typedef struct{unsigned char*d;int w,h;}Mapa;static Mapa TXT;
static Mapa carrega(const char*n){Mapa m={0,0,0};FILE*f=fopen(n,"rb");int q;if(!f||fscanf(f,"P6 %d %d %d",&m.w,&m.h,&q)!=3){fprintf(stderr,"%s?\n",n);exit(2);}fgetc(f);m.d=malloc(m.w*m.h*3);if(fread(m.d,3,m.w*m.h,f)!=(size_t)m.w*m.h)exit(3);fclose(f);return m;}
static float letra2(float x,float y){float u=(x/1.10f*.5f+.5f)*TXT.w-.5f,w=(.5f-y/.55f*.5f)*TXT.h-.5f;if(u<0||w<0||u>=TXT.w-1||w>=TXT.h-1)return .08f;int i=u,j=w;u-=i;w-=j;const unsigned char*a=TXT.d+(j*TXT.w+i)*3,*b=a+TXT.w*3;float q=L(L(a[0],a[3],u),L(b[0],b[3],u),w)/255.f;return -(q-.5f)*.16f;}
static float letras(V p,int*mm){int M=I_PAREDE;float w=-p.z,r=w-.010f*(mt_crista(mul(p,3.1f),3)-.5f)-.02f;r=r*.85f;if(w<.30f){float a=ext(letra2(p.x,p.y),fabsf(p.z+.055f)-.060f)*.80f-.004f;if(a<r){r=a;M=I_LETRA;}}else r=fminf(r,w-.12f);*mm=M;return r;}
static float cabine(V p,int*mm){int M=0;float r=9;{float a=p.y>-.02f?sqrtf(p.x*p.x*1.35f+p2(p.y+.02f))-.43f:fabsf(p.x)*1.162f-.43f+.10f*(p.y+.02f);C_(sqrtf(a*a+p2(p.z-.95f+.25f*p.y))*.8f-.022f,I_PLAST);}
 {V q=sub(p,v(0,-.565f-.35f*p.x*p.x,.80f));C_(caixa(q,v(.52f,.13f,.24f),.07f)*.9f,I_PAREDE);}
 {V q=sub(p,v(0,-.24f,.66f));float x=fabsf(q.x)-.098f;C_(caixa(v(x,q.y+.02f,q.z),v(.006f,.13f,.012f),.003f),I_ACO);C_(caixa(sub(q,v(0,-.155f,0)),v(.11f,.035f,.05f),.012f),I_PLAST);C_(caixa(sub(q,v(0,.112f,0)),v(.104f,.004f,.008f),.002f),I_ACO);}
 *mm=M;return r;}
// ---------------------------------------------------------------- tela do radar (inventada)
static int TELA;static float RSEL;
static float ponto2(float x,float y,float cx,float cy,float s){return expf(-(p2(x-cx)+p2(y-cy))/(2*s*s));}
static V radar(float u,float w){float r=sqrtf(u*u+w*w),e=0,aa=.0035f;if(r>.97f)return v(.004f,.003f,.002f);float an=atan2f(u,w),var=TS*1.9f+.4f,da=var-an;da-=2*PI*floorf(da/(2*PI));float rast=expf(-da*1.15f);
 for(int k=1;k<=4;k++)e+=.16f*ss(aa*1.6f,0,fabsf(r-.235f*k));e+=.10f*ss(aa*1.4f,0,fabsf(u))+.10f*ss(aa*1.4f,0,fabsf(w));{float a=an/(PI/18);a=fabsf(a-roundf(a))*r*(PI/18);e+=.35f*ss(aa*1.5f,0,a)*(r>.915f&&r<.95f);}
 float cst=u-.60f-.16f*(fbm(v(w*2.2f+3,1,7),4)-.5f)*2+.18f*w;if(cst>0)e+=(.10f+.50f*rast)*ss(.42f,.66f,noise(v(u*42,w*42,floorf(TS*1.5f)))+.18f*expf(-cst*9));
 e+=(.055f+.16f*rast)*noise(v(u*150,w*150,floorf(TS*12)));e+=.22f*rast*ss(.97f,.0f,r)*.35f+.9f*expf(-da*70);V c=mul(v(1.0f,.50f,.10f),e);
 if(TELA==1){for(int i=0;i<7;i++){float a=-2.5f+i*.52f,q=.32f+.44f*h01(i,2,8),x=q*sinf(a)+.012f*TS*(h01(i,3,8)-.5f),y=q*cosf(a)*.8f-.018f*TS,b=ss(.25f*i,.25f*i+.25f,TS);float dd=var-atan2f(x,y);dd-=2*PI*floorf(dd/(2*PI));b*=.55f+.9f*expf(-dd*.8f);c=add(c,mul(v(1.9f,1.9f,1.7f),b*(ponto2(u,w,x,y,.013f)*1.7f+.22f*ponto2(u,w,x,y,.045f))));float q2=fabsf(fmaxf(fabsf(u-x),fabsf(w-y))-.042f);c=add(c,mul(v(1.0f,.75f,.35f),.5f*b*ss(aa*1.5f,0,q2)*(fminf(fabsf(u-x),fabsf(w-y))>.022f)));}}
 if(TELA==2){float x0=-.34f,y0=-.46f,x1=.10f,y1=.52f,k=ss(RSEL,RSEL+.12f,PL),apaga=1-.75f*ss(.10f,.35f,PL);c=add(c,mul(v(1.9f,1.9f,1.7f),apaga*ponto2(u,w,x0,y0,.014f)*1.4f));float pu=fmodf(TS*1.1f,1);
  c=add(c,mul(v(2.2f,2.2f,2.0f),k*(ponto2(u,w,x1,y1,.017f)*1.9f+.3f*ponto2(u,w,x1,y1,.06f))));c=add(c,mul(v(1.3f,1.1f,.7f),k*(1-pu)*ss(.006f,0,fabsf(sqrtf(p2(u-x1)+p2(w-y1))-.04f-.13f*pu))));
  float ex=x1-x0,ey=y1-y0,l2=ex*ex+ey*ey,h=((u-x0)*ex+(w-y0)*ey)/l2,q=fabsf((u-x0)*ey-(w-y0)*ex)/sqrtf(l2),li=ss(RSEL+.05f,RSEL+.30f,PL);if(h>.04f&&h<.95f*li)c=add(c,mul(v(1.2f,1.0f,.6f),ss(.006f,.001f,q)*(fmodf(h*16,1)<.55f)));}
 return c;}
// ---------------------------------------------------------------- câmera de calor (inventada: paleta, mira e desenho próprios)
static V paleta(float x){static const V c[6]={{.006f,.008f,.030f},{.050f,.018f,.150f},{.34f,.030f,.26f},{.95f,.17f,.075f},{1.7f,.80f,.13f},{2.4f,2.2f,1.5f}};x=cl(x,0,.9999f)*5;int i=(int)x;return mixv(c[i],c[i+1],x-i);}
static float termica(float x,float y,int tipo,float bl){ // devolve calor 0..1
 float n=fbm(v(x*1.3f+TS*.10f,y*3.4f+2,TS*.03f),4),e=.10f+.10f*ss(1,-1,y)+.17f*ss(.42f,.78f,n);
 if(tipo==0){float a=.10f+.10f*sinf(TS*.7f),X=x*cosf(a)+y*sinf(a),Y=-x*sinf(a)+y*cosf(a);float jx=.010f*sinf(TS*5.1f)+.008f*sinf(TS*8.3f),jy=.008f*sinf(TS*6.7f+1);X-=jx;Y-=jy;float l=.125f;float r=sqrtf(p2(X-cl(X,-l,l))+Y*Y);e=mx(e,.60f+.26f*ss(.09f,.0f,r)+.07f*(noise(v(x*22,y*22,TS*3))-.5f),ss(.098f,.070f,r));e+=.13f*expf(-fmaxf(r-.08f,0)*14)*ss(.075f,.10f,r);}
 if(tipo==1){V o=v(-13.f,4.0f,-21.f),al=v(0,.2f,-4.6f),f=norm(sub(al,o)),r=norm(cross(v(0,1,0),f)),u=cross(f,r);V d=norm(add(f,add(mul(r,x*.86f),mul(u,y*.86f))));Obj b={T_JATO,{0,0,0},{1,0,0},{0,1,0},{0,0,1},10.6f,1,1};b.o=v(.25f*sinf(TS*1.3f),.25f*sinf(TS*1.7f),0);float t;int m;
  float pl=0;for(int k=0;k<40;k++){float s=10+k*.65f;V q=sub(mad(o,d,s),b.o);float z=-8.3f-q.z;if(z<0||z>17)continue;float w=.50f+.085f*z,X=fabsf(q.x)-.62f;float g=(X*X+q.y*q.y)/(w*w);if(g>7)continue;float nn=fbm(v(q.x*1.1f,q.y*1.1f,z*.55f-TS*9),3);pl+=expf(-g)*(.35f+1.3f*nn)*expf(-z*.13f)*.34f;}
  if(bate(&b,o,d,90,&t,&m,90)){V q=loc(&b,mad(o,d,t)),no=normo(&b,q,.03f);e=.34f+.10f*no.y+.20f*ss(-1.5f,-7.5f,q.z)+.07f*fbm(mul(q,1.2f),3);if(m==M_BOCAL)e=.82f;if(m==M_QUENTE)e=1;if(m==M_VIDRO)e=.24f;if(m==M_BOCA)e=.62f;pl*=.25f;}e+=pl*(1-.35f*e);}
 if(tipo==2){float s=.020f+.060f*bl,k=1/(s*s);float X=x-.010f*sinf(TS*5),Y=y-.008f*sinf(TS*6.1f);float g=0;for(int i=-1;i<=1;i+=2)g+=expf(-(p2(X-i*.105f)+p2(Y+.030f))*k*.55f)*mx(1.25f,.80f,bl);float w=.012f+.050f*bl;float asa=ss(w,0,fabsf(Y-.10f*fabsf(X)+.012f)-.004f)*ss(.50f,.40f,fabsf(X)),fus=ss(w,0,sqrtf(X*X*1.0f+Y*Y)-.050f),der=ss(w,0,fabsf(X)-.007f)*ss(-.02f,.02f,Y)*ss(.19f,.15f,Y),es=ss(w,0,fabsf(Y-.045f)-.004f)*ss(.17f,.13f,fabsf(X));float o=fmaxf(fmaxf(asa*.42f,fus*.50f),fmaxf(der*.42f,es*.40f))*(1-.85f*bl);e=fmaxf(e,o);e+=g;}
 return e;}
static V calor(float x,float y,int tipo,float bl){float e=termica(x,y,tipo,bl);e+=.035f*(h01((int)(x*400+900),(int)(y*400+900),(int)(TS*30))-.5f);V c=paleta(e);c=mul(c,.93f+.07f*sinf(y*900));
 float r=sqrtf(x*x+y*y);V k=v(.55f,.95f,.90f);float li=0,aa=.0035f;li=fmaxf(li,ss(aa,0,fabsf(r-.36f))*(fabsf(sinf(atan2f(y,x)*2))>.72f));li=fmaxf(li,ss(aa,0,fabsf(x))*(fabsf(y)>.33f&&fabsf(y)<.42f));li=fmaxf(li,ss(aa,0,fabsf(y))*(fabsf(x)>.33f&&fabsf(x)<.42f));return add(c,mul(k,li*.8f));}
// ---------------------------------------------------------------- sombra e luz das cenas de dentro
static Painel PN[3];static int NPN;static Lamp LP[3];static int NLP;static V CIMA,BAIXO;static float ESC=1;
static V tela(float u,float w){return TELA==3?mul(calor(u*TX_/.36f*.56f,w*TY_/.36f*.56f,0,0),1.0f):radar(u,w);}
static V isomb(V p,V d,float t,int m){V n=inor(p,fmaxf(.0006f,t*.0004f));float e=fmaxf(.0006f,t*px*.5f);int k=m==I_PAREDE?MT_ROCHA:m==I_ACO||m==I_LETRA?MT_ALUMINIO:m==I_PINTADO?MT_TINTA:m==I_LATAO?MT_ALUMINIO:MT_BORRACHA;Mat a=mt_material(k,mul(p,ESC));
 if(m==I_TELA||m==I_TELINHA){float re=0;V r=mad(d,n,-2*dot(d,n));V c;if(m==I_TELA){c=mul(tela(p.x/TX_,(p.y-1.15f)/TY_),1.25f);}else{float s=p.x<0?-1:1,x=(p.x-s*(TX_+.40f))/.21f,y=(p.y-1.28f)/.16f;float l=0;if(s<0){float f=.35f*sinf(x*7+TS*2)*noise(v(x*3,TS,2))+.2f*(noise(v(x*18,TS*3,1))-.5f);l=ss(.05f,0,fabsf(y-f))*1.2f;}else{float j=floorf((y+1)*4.5f);l=((y+1)*4.5f-j<.55f)*(x+1<2*(.2f+.75f*h01((int)j,(int)(TS*.8f+j*.37f),4)))*.55f;}l*=(fabsf(x)<.9f&&fabsf(y)<.85f);c=mul(v(.35f,.85f,.80f),l+.02f);}
  for(int i=0;i<NPN;i++)re+=mt_reflexo(&PN[i],p,r,.08f)*(i?1:.0f);return add(c,mul(PN[1].cor,re*.012f));}
 if(m==I_PLAST){a.cor=v(.028f,.030f,.034f);a.rug=.42f+.25f*noise(mul(p,30));} if(m==I_PINTADO){a.cor=had(a.cor,MODE==17?mixv(v(.34f,.44f,.42f),v(.24f,.33f,.33f),ID):v(.10f,.12f,.14f));} if(m==I_CARTAO){a.cor=v(.72f,.68f,.58f);a.metal=0;a.rug=.9f;a.forca=0;if(MODE==17){float y=(p.y/.34f-roundf(p.y/.34f))*.34f-.065f,x=(p.x/.62f-roundf(p.x/.62f))*.62f;if(fabsf(fabsf(y)-.007f)<.0035f&&fabsf(x)<.035f+.02f*ID)a.cor=v(.05f,.05f,.06f);}}
 if(m==I_LATAO)a.cor=v(.80f,.56f,.24f);if(m==I_BOTAO){a.cor=v(.10f,.11f,.12f);a.rug=.5f;float h=ID;if(h>.93f)a.emis=mul(v(1.4f,.55f,.10f),.8f+.4f*sinf(TS*3+h*50));else if(h>.88f)a.emis=v(.10f,.75f,.55f);else if(h>.86f)a.emis=mul(v(1.5f,.10f,.05f),sinf(TS*5+h*90)>0);}
 if(m==I_PAREDE&&MODE==23){a.cor=mul(v(.55f,.75f,1.0f),.035f+.10f*a.cor.y);} if(m==I_PAREDE&&MODE==11){a.cor=v(.020f,.021f,.024f);a.rug=.9f;} if(m==I_LETRA){a.cor=mul(v(.86f,.84f,.80f),.85f+.2f*noise(mul(p,9)));a.metal=0;a.rug=.32f;}
 if(a.forca>0)n=mt_relevo(k,mul(p,ESC),n,a.forca*.7f,e*ESC);if(dot(n,d)>0)n=norm(mad(n,d,-1.05f*dot(n,d)));
 float oc=iocl(p,n),sp[3],sl[3];V o=mad(p,n,.003f);for(int i=0;i<NPN;i++){V l=sub(PN[i].c,p);sp[i]=isom(o,norm(l),fminf(len(l)-.05f,2.5f),7);}for(int i=0;i<NLP;i++){V l=sub(LP[i].p,p);float r=len(l);sl[i]=isom(o,mul(l,1/r),fminf(r-.05f,2.5f),14);}
 return mt_ilumina(a,p,n,d,PN,NPN,sp,LP,NLP,sl,CIMA,BAIXO,oc);}
static V dentro(V p,V d,float*tt){int m;float t=imar(p,d,.02f,14,150,&m);if(t<0){*tt=14;return mul(CIMA,.3f);}*tt=t;return isomb(mad(p,d,t),d,t,m);}
// ---------------------------------------------------------------- objeto feito de peças (dados que faltam)
#define CH 2.05f
#define NA 12
typedef struct{V c,x,y,z;float a,b,br;}Peca;static Peca PC[300];static int NPC;static float FALTA0,FALTA1;static V EX,EY,EZ;
static float COMP;
static inline float perfil(V q){float z=q.z;if(z>CH)return CH+asinf(cl(z-CH,-1,1));if(z<-CH)return -CH-asinf(cl(-z-CH,-1,1));return z;}
static inline int peca(V q,float*u,float*w,int*ia,int*is){float s=(perfil(q)+COMP)/(2*COMP)*14,a=(atan2f(q.y,q.x)/(2*PI)+.5f)*NA;*is=(int)cl(floorf(s),0,13);*ia=(int)floorf(a)%NA;*u=a-floorf(a);*w=s-floorf(s);return *is*NA+*ia;}
static inline float solta(int is,int ia){float f=mx(FALTA0,FALTA1,(is+.5f)/14.f);return (f-h01(ia,is,77))*3.2f;} // <0 presa; >0 há quanto tempo soltou
static float icap(V o,V d,int saida){float ba=-CH*2;V a=v(0,0,CH);V oa=sub(o,a);float baba=4*CH*CH,bard=ba*d.z,baoa=ba*oa.z,rdoa=dot(d,oa),oaoa=dot(oa,oa),A=baba-bard*bard,B=baba*rdoa-baoa*bard,C=baba*oaoa-baoa*baoa-baba,h=B*B-A*C,sg=saida?1:-1;if(h>=0&&A>1e-6f){float t=(-B+sg*sqrtf(h))/A,y=baoa+t*bard;if(y>0&&y<baba)return t;V oc=y<=0?oa:sub(o,v(0,0,-CH));B=dot(d,oc);C=dot(oc,oc)-1;h=B*B-C;if(h>0)return -B+sg*sqrtf(h);}return -1;}
static void pecas(void){NPC=0;COMP=CH+PI*.5f;for(int is=0;is<14;is++)for(int ia=0;ia<NA;ia++){float k=solta(is,ia);if(k<=0||k>2.6f)continue;float s=((is+.5f)/14*2-1)*COMP,a=((ia+.5f)/NA*2-1)*PI,r=1,z=s,nz=0;if(fabsf(s)>CH){float b=fabsf(s)-CH;r=cosf(b);z=(CH+sinf(b))*(s>0?1:-1);nz=sinf(b)*(s>0?1:-1);}V n=v(cosf(a)*r,sinf(a)*r,nz),c=v(cosf(a)*r,sinf(a)*r,z);float g=k*k*.9f+k*.2f;c=add(c,mul(add(n,v(.5f*(h01(ia,is,5)-.5f),.5f*(h01(ia,is,6)-.5f),.9f*(h01(ia,is,7)-.5f))),g));V x=norm(cross(fabsf(n.z)>.9f?v(0,1,0):v(0,0,1),n));V y=cross(n,x);float gi=k*(h01(ia,is,8)*2.4f+.4f);V x2=add(mul(x,cosf(gi)),mul(n,sinf(gi))),n2=cross(x2,y);Peca*q=&PC[NPC++];
  #define GL(q) add(add(mul(EX,(q).x),mul(EY,(q).y)),mul(EZ,(q).z))
  q->c=GL(c);q->x=GL(x2);q->y=GL(y);q->z=GL(n2);q->a=.235f*fmaxf(r,.35f);q->b=COMP/14*.90f;q->br=ss(2.6f,1.6f,k);}}
static V fundo2(V d){float g=.5f+.5f*d.y;V c=mixv(v(.004f,.010f,.016f),v(.012f,.050f,.066f),g*g);float s=cl(dot(d,norm(v(.25f,.18f,1))),0,1);return add(c,mul(v(.05f,.13f,.15f),powf(s,14)));}
static V cromo(V p,V n,V d,int den,float h){Mat a={v(.80f,.81f,.80f),.22f+.25f*h,0,0,v(0,0,0)};if(den){a.cor=v(.16f,.20f,.22f);a.rug=.5f;}n=mt_relevo(MT_TINTA,mul(p,.7f),n,.003f,.004f);if(dot(n,d)>0)n=norm(mad(n,d,-1.05f*dot(n,d)));return mt_ilumina(a,p,n,d,PN,NPN,0,0,0,0,CIMA,BAIXO,1);}
static V montado(V p,V d,float*tt){V o=v(dot(p,EX),dot(p,EY),dot(p,EZ)),e=v(dot(d,EX),dot(d,EY),dot(d,EZ));V c=fundo2(d);float t=40;*tt=9;V gl=v(0,0,0);
 for(int s=0;s<2;s++){float a=icap(o,e,s);if(a<=0||t<40)continue;V q=mad(o,e,a);float u,w;int ia,is;peca(q,&u,&w,&ia,&is);float r=sqrtf(q.x*q.x+q.y*q.y),bu=fminf(u,1-u)*2*PI/NA*r,bw=fminf(w,1-w)*2*COMP/14,b=fminf(bu,bw);float nz=q.z-cl(q.z,-CH,CH);V n=v(q.x,q.y,nz);
  if(solta(is,ia)<=0){if(b>.012f){c=cromo(mad(p,d,a),GL(mul(n,s?-1:1)),d,s,h01(ia,is,9));c=mul(c,.55f+.45f*ss(.012f,.035f,b));}else c=v(.01f,.012f,.014f);t=a;}
  else gl=add(gl,mul(v(.10f,.62f,.72f),ss(.022f,.004f,b)*(s?.35f:.85f)));}
 float tp=t;for(int i=0;i<NPC;i++){Peca*k=&PC[i];V q=sub(p,k->c);V oo=v(dot(q,k->x),dot(q,k->y),dot(q,k->z)),dd=v(dot(d,k->x),dot(d,k->y),dot(d,k->z));float a[3]={k->a,k->b,.022f},*O=&oo.x,*D=&dd.x,t0=-1e9f,t1=1e9f;int ax=0;float sg=1;for(int j=0;j<3;j++){float iv=1/(fabsf(D[j])<1e-6f?1e-6f:D[j]),x=(-O[j]-a[j]*(iv>0?1:-1))*iv,y=(-O[j]+a[j]*(iv>0?1:-1))*iv;if(x>t0){t0=x;ax=j;sg=iv>0?-1:1;}t1=fminf(t1,y);}
  if(t0<t1&&t0>0&&t0<tp){tp=t0;V n=mul(ax==0?k->x:ax==1?k->y:k->z,sg);c=mixv(fundo2(d),cromo(mad(p,d,t0),n,d,ax==2&&sg<0,.4f),k->br);gl=v(0,0,0);}}
 *tt=fminf(tp,14);return add(c,gl);}
// ---------------------------------------------------------------- mapa de luzes: São Paulo e Campinas (posições aproximadas, 1 unidade = 1 km)
static const float CID[13][4]={{0,0,17,1},{-33,83,8.5f,.80f},{-22,-1,5,.5f},{19,8,6,.55f},{-31,42,5,.62f},{4,-38,6,.42f},{34,38,3.2f,.30f},{-44,60,3,.32f},{-60,96,4,.42f},{52,20,4,.40f},{-62,8,3,.32f},{12,62,2.4f,.22f},{-70,46,2.2f,.22f}};
static const float VIA[9][2]={{0,0},{-7,9},{-11,20},{-20,31},{-29,43},{-30,56},{-37,68},{-34,77},{-33,83}};
static float dens(float x,float z){float s=0;for(int i=0;i<13;i++){float dx=x-CID[i][0],dz=z-CID[i][1],r=sqrtf(dx*dx+dz*dz)/CID[i][2];if(r<2.8f)s+=CID[i][3]*expf(-r*r*1.1f);}if(s<=.003f)return .006f;float n=fbm(v(x*.22f,4,z*.22f),4);return s*(.15f+1.5f*n*n*1.6f);}
static V caminho(float k){k=cl(k,0,1)*8;int i=(int)fminf(k,7);k-=i;return v(mx(VIA[i][0],VIA[i+1][0],k),.35f,mx(VIA[i][1],VIA[i+1][1],k));}
static V luzes(V p,V d,float*tt){if(d.y>-.01f){*tt=900;return mixv(v(.010f,.016f,.034f),v(.002f,.003f,.010f),ss(0,.3f,d.y));}float t=-p.y/d.y;*tt=t;V q=mad(p,d,t);float foot=t*px/powf(-d.y,.6f);float re=fbm(v(q.x*.045f+9,2,q.z*.045f),5);V c=mul(v(.0040f,.0068f,.0110f),.5f+1.6f*re);float D=dens(q.x,q.z);c=add(c,mul(v(.60f,.30f,.10f),.26f*D));
 static const float es[3]={2.2f,1.0f,.46f};for(int l=0;l<3;l++){float s=es[l],vis=l==2?ss(.42f,.12f,foot):1;if(vis<=0)continue;float X=q.x/s,Z=q.z/s;int i=(int)floorf(X-.5f),j=(int)floorf(Z-.5f);for(int a=0;a<2;a++)for(int b=0;b<2;b++){int I=i+a,J=j+b;float h=h01(I,J,l+21);float cx=(I+.5f+.7f*(h01(I,J,l+31)-.5f))*s,cz=(J+.5f+.7f*(h01(I,J,l+41)-.5f))*s;if(h>dens(cx,cz)*1.25f+.012f)continue;float w0=.085f,w=fmaxf(w0,foot*.75f),r2=p2(q.x-cx)+p2(q.z-cz);if(r2>9*w*w)continue;float I0=(w0*w0)/(w*w)*(3.5f+16*p2(p2(h01(I,J,l+51))))*vis,co=h01(I,J,l+61);c=add(c,mul(mixv(v(1.3f,.60f,.18f),v(1.0f,1.05f,1.1f),co>.72f),I0*expf(-r2/(w*w))));}}
 float dm=1e9f,km=0;for(int i=0;i<8;i++){float ex=VIA[i+1][0]-VIA[i][0],ez=VIA[i+1][1]-VIA[i][1],l2=ex*ex+ez*ez,h=cl(((q.x-VIA[i][0])*ex+(q.z-VIA[i][1])*ez)/l2,0,1);float r=sqrtf(p2(q.x-VIA[i][0]-ex*h)+p2(q.z-VIA[i][1]-ez*h));if(r<dm){dm=r;km=i*11+h*11;}}float w=fmaxf(.16f,foot*.6f);c=add(c,mul(v(1.2f,.62f,.22f),(.16f/w)*.55f*expf(-dm*dm/(w*w))*(.6f+.6f*noise(v(km*2.2f-TS*2,1,1)))));
 return mixv(c,v(.010f,.016f,.034f),1-expf(-t/330));}
// ---------------------------------------------------------------- desenhos por cima (luz)
static void ponto(float*im,int W,int H,float cx,float cy,float sg,V c){int q=(int)(3*sg)+1;if(!(cx>-q&&cy>-q&&cx<W+q&&cy<H+q))return;for(int y=(int)cy-q;y<=(int)cy+q;y++)for(int x=(int)cx-q;x<=(int)cx+q;x++)if(x>=0&&y>=0&&x<W&&y<H){float e=expf(-((x-cx)*(x-cx)+(y-cy)*(y-cy))/(2*sg*sg));float*p=im+(y*W+x)*3;p[0]+=e*c.x;p[1]+=e*c.y;p[2]+=e*c.z;}}
static void linha3(float*im,int W,int H,V a,V b,float sg,V ca,V cb){float ax,ay,bx,by;if(!proj(a,W,H,&ax,&ay)||!proj(b,W,H,&bx,&by))return;float l=hypotf(bx-ax,by-ay);int n=(int)(l/(sg*.8f))+1;if(n>5000)return;for(int i=0;i<n;i++){float f=(i+.5f)/n;ponto(im,W,H,ax+(bx-ax)*f,ay+(by-ay)*f,sg,mul(mixv(ca,cb,f),.32f));}}
static int ROT,FRN;static void rot(const char*n,V q,int W,int H){float x,y;if(ROT&&proj(q,W,H,&x,&y))printf("%d %s %.1f %.1f\n",FRN,n,x,y);}
// ---------------------------------------------------------------- cena de cada plano
static int TIPO;/*0 fora 1 dentro 2 calor em tela cheia 3 peças 4 mapa 5 cabine*/static float FOCO,ABERT,EXPO;static Cor CG;static float TREM;static int AMOSTRAS;static V JATO;static float CALB;
static V passeio(float t){ // o objeto muda de lugar de repente, sobre a espuma
 int i=(int)floorf(t/.62f);float k=t/.62f-i;k=ss(0,.42f,k);
 #define PT(j) v((h01(j,1,91)-.5f)*46,13+9*h01(j,2,91),(h01(j,3,91)-.5f)*40)
 return add(mixv(PT(i),PT(i+1),k),v(0,.35f*sinf(t*3.1f),0));}
static void monta(int W,int H){NOB=0;FOAMR=0;FOAMK=1;ESTEIRA=0;SEAV=0;NC=0;VAPOR=0;CIRRO=.5f;TIPO=0;FOCO=0;ABERT=0;EXPO=1;CG=MT_COR_NEUTRA;AMOSTRAS=1;NLP=NPN=0;TELA=0;luz(0);CIMA=v(.02f,.03f,.045f);BAIXO=v(.008f,.009f,.012f);ESC=1;float e=PG,l=PL,t=TS;V cam=v(0,0,0),al=v(0,0,1);float ro=0;Obj*c,*j,*k;
 switch(MODE){
 case 0:{luz(0);c=poe(T_CAPS,v(0,60+.3f*sinf(t*2.3f),0),v(.05f,.02f,1),0);j=poe(T_JATO,v(mx(13.0f,13.5f,e),70.5f+.4f*sinf(t*1.7f),mx(-34,-46,e)),v(-.02f,-.05f,1),.10f+.05f*sinf(t*1.3f));j->quente=1;SEAV=-t*55;cam=v(mx(-14.5f,-9.0f,e),mx(62.0f,65.0f,e),mx(24.0f,22.5f,e));al=v(mx(2.0f,2.4f,e),mx(59.6f,59.4f,e),-4);ro=mx(-.10f,.03f,e);CIRRO=.8f;break;}
 case 1:{float q=ss(.18f,1,l);float z=26+1500*q*q*q;c=poe(T_CAPS,v(-3+30*q*q,303.5f+80*q*q*q,z),v(.03f,.05f,1),0);c->estica=1+5*q*q;j=poe(T_JATO,v(0,300,0),v(0,.02f,1),mx(-.25f,.28f,e));j->quente=1.3f;SEAV=-t*90;cam=v(mx(-7.5f,-3.0f,e),mx(306.5f,305.0f,e),mx(-27,-23.5f,e));al=v(mx(-1.0f,1.0f,e),mx(299.4f,300.4f,e),14);ro=mx(.04f,-.12f,e);NC=.40f;NB=700;NT=1050;CIRRO=.7f;JATO=v(-3+30*q*q,303.5f+80*q*q*q,z);break;}
 case 2:{FOAMR=34;cam=v(mx(60,30,e),mx(690,650,e),mx(-110,-50,e));al=v(0,mx(200,260,e),0);float kk=(cam.y-505)/(cam.y-al.y);V ce=mad(cam,sub(al,cam),kk);float a=.5f+t*.30f;for(int i=0;i<2;i++){float b=a+i*PI,r=23;j=poe(T_JATO,add(ce,v(r*cosf(b),-8+i*14,r*sinf(b)*1.45f)),v(-sinf(b),0,cosf(b)*1.35f),-.62f);j->quente=.8f;}V q=passeio(t);poe(T_CAPS,v(q.x*.6f,40,q.z*.6f),v(.2f*sinf(t),0,1),0);ro=mx(-.2f,.25f,e);EXPO=1.05f;break;}
 case 4:{luz(3);ESTEIRA=1;poe(T_NAVIO,v(0,0,0),v(0,0,1),0);float zz[9]={-128,-112,-96,-80,-10,8,26,44,62};for(int i=0;i<9;i++){float x=i<4?17:25;V w=v(x+1.5f*h01(i,1,3),21.9f,zz[i]);poe(T_JATO,w,norm(v(-1,0,i<4?.35f:.75f)),0)->quente=0;}SEAV=t*9;float a=mx(-2.45f,-1.95f,e);float r=mx(330,265,e);(void)r;(void)a;cam=v(mx(130,186,e),mx(124,96,e),mx(-430,-360,e));al=v(0,mx(14,10,e),mx(-20,0,e));CG=MT_COR_QUENTE;CIRRO=.9f;break;}
 case 5:case 15:{TIPO=1;MP=console;TELA=MODE==5?1:2;TX_=TY_=.42f;RSEL=.42f;PN[0]=mt_painel(v(-2.3f,2.9f,-1.9f),v(0,1,0),.9f,.6f,v(.55f,1.05f,1.75f));PN[1]=mt_painel(v(0,1.15f,-.10f),v(0,1.0f,-1),.36f,.36f,v(1.0f,.50f,.12f));PN[2]=mt_painel(v(2.4f,1.6f,-.7f),v(0,1.1f,0),.25f,.9f,v(1.6f,.55f,.18f));NPN=3;
   if(MODE==5){cam=v(mx(-.85f,-.30f,e),mx(1.55f,1.36f,e),mx(-1.75f,-1.40f,e));al=v(0,mx(1.06f,1.08f,e),0);}else{cam=v(mx(.62f,.10f,e),mx(1.02f,1.16f,e),mx(-1.55f,-1.36f,e));al=v(0,mx(1.08f,1.10f,e),0);}FOCO=len(sub(v(0,1.15f,0),cam));ABERT=26;CG=MT_COR_QUENTE;EXPO=1.15f;break;}
 case 6:{luz(2);CIRRO=0;SEAV=0;NC=.50f;NB=300;NT=1300;V a=v(mx(-19,3,l),11188,150);j=poe(T_AVIAO,a,v(1,.01f,.55f),.05f);JATO=a;cam=v(0,11200,0);al=v(mx(-.02f,.02f,e),11200+.36f+.05f*e,1);al=add(cam,v(0,mx(.13f,.09f,e),1));ro=mx(.05f,-.03f,e);EXPO=1.1f;break;}
 case 7:{luz(0);NC=.42f;NB=1500;NT=2500;poe(T_JATO,v(0,5200+.25f*sinf(t*1.9f),0),v(0,.02f,1),mx(-.10f,.12f,e))->quente=.9f;poe(T_JATO,v(17,5204+.3f*sinf(t*1.5f+1),-24),v(0,.02f,1),mx(-.02f,.16f,e))->quente=.9f;SEAV=-t*120;cam=v(mx(-13,-17.5f,e),mx(5207.5f,5203.4f,e),mx(27,20,e));al=v(mx(3.5f,4.5f,e),mx(5200.6f,5201.0f,e),mx(-6,-9,e));ro=mx(.12f,-.06f,e);CIRRO=.9f;break;}
 case 8:{FOAMR=34;cam=v(mx(-190,-70,e),mx(300,90,e),mx(-400,-165,e));al=v(mx(20,0,e),0,mx(20,2,e));ro=mx(.10f,0,e);break;}
 case 9:{FOAMR=30;V q=passeio(t+.3f);q.x*=.55f;q.z*=.5f;poe(T_CAPS,q,norm(v(.25f*sinf(t*2.2f),.10f*cosf(t*2.9f),1)),0);cam=v(mx(-46,-40,e),mx(9,13,e),mx(-44,-34,e));al=v(.85f*q.x,mx(12,14,e),0);AMOSTRAS=2;break;}
 case 10:{FOAMR=0;c=poe(T_CAPS,v(-4.6f,120+.25f*sinf(t*2),0),v(0,0,1),0);j=poe(T_JATO,v(5.6f,119,0),v(0,0,1),0);j->quente=.6f;(void)k;cam=v(mx(-4,5,e),mx(181,176,e),mx(-15,-10,e));al=v(1.3f,120,mx(-3.8f,-4.2f,e));SEAV=-t*20;ro=mx(.16f,-.06f,e);JATO=v(-4.6f,120,6.5f);break;}
 case 12:{FOAMR=0;float a=mx(-.55f,.35f,e);c=poe(T_CAPS,v(0,40+.25f*sinf(t*2),0),norm(v(.35f,.05f,1)),0);(void)a;cam=v(mx(-31,-22,e),mx(37.0f,47.5f,e),mx(15,-25,e));al=v(0,mx(39.4f,39.2f,e),0);ro=mx(.50f,.28f,e);SEAV=-t*6;FOCO=len(sub(v(0,40,0),cam))-1.5f;ABERT=10;break;}
 case 11:{TIPO=5;MP=cabine;FOAMR=34;V q=passeio(t);cam=v(mx(-10,-60,e),mx(215,165,e),mx(-225,-140,e));al=v(0,mx(30,22,e),0);poe(T_CAPS,v(q.x*.7f,42,q.z*.7f),v(.1f,0,1),0);ro=mx(-.22f,.10f,e);PN[0]=mt_painel(v(-2.0f,2.4f,1.6f),v(0,0,.8f),.7f,.7f,v(7,6.4f,5.4f));NPN=1;CIMA=v(.25f,.36f,.50f);BAIXO=v(.05f,.07f,.09f);break;}
 case 13:{FOAMR=34;float a=mx(-1.2f,.55f,e);V o=v(80*sinf(a),mx(290,210,e),-80*cosf(a));V f=norm(v(cosf(a),-.52f,sinf(a)));poe(T_JATO,o,f,mx(-.8f,-1.05f,e))->quente=1.1f;V q=passeio(t);poe(T_CAPS,v(q.x*.6f,34,q.z*.6f),v(0,0,1),0);cam=add(o,add(mul(f,mx(-30,-25,e)),v(mx(-6,3,e),mx(15,17,e),-5)));al=mixv(o,v(0,30,0),.05f);ro=mx(-.15f,.18f,e);JATO=o;break;}
 case 14:{FOAMR=32;float g=ss(.05f,.50f,l),s=ss(.30f,1,l);V o=v(mx(4,0,s),mx(22,64,s*s),mx(6,-8,s));V to=norm(v(-.18f,.55f,-1));poe(T_CAPS,o,norm(mixv(v(1,.02f,.12f),to,g)),0);cam=v(mx(30,18,e),mx(100,104,e),mx(-52,-46,e));al=mixv(v(0,10,0),o,mx(.35f,.80f,e));ro=mx(.08f,-.10f,e);break;}
 case 16:{TIPO=4;cam=v(mx(26,-2,e),mx(66,58,e),mx(-88,-66,e));al=v(mx(-12,-13,e),0,mx(16,19,e));CG=MT_COR_QUENTE;break;}
 case 17:{TIPO=1;MP=arquivo;ESC=1.6f;PN[0]=mt_painel(v(-1.7f,1.5f,-1.5f),v(0,0,0),.55f,.35f,v(2.6f,2.2f,1.6f));PN[1]=mt_painel(v(2.0f,-.4f,-1.3f),v(0,0,0),.3f,.8f,v(.35f,.75f,1.1f));NPN=2;LP[0].p=v(mx(-.9f,.35f,ss(0,.75f,l)),.55f,-1.15f);LP[0].dir=norm(sub(v(mx(-.75f,.16f,ss(0,.65f,l)),mx(.2f,-.06f,l),0),LP[0].p));LP[0].cone=.93f;LP[0].cor=v(5.2f,4.6f,3.6f);NLP=1;CIMA=v(.018f,.024f,.030f);cam=v(mx(-.80f,.20f,ss(0,.8f,l)),mx(.42f,-.02f,e),mx(-1.45f,-.98f,e));al=v(mx(-.20f,.185f,ss(0,.8f,l)),mx(.0f,-.14f,e),0);FOCO=len(sub(v(.15f,-.05f,0),cam));ABERT=24;CG=MT_COR_QUENTE;EXPO=1.1f;break;}
 case 18:{luz(3);ESTEIRA=1;VAPOR=1;poe(T_NAVIO,v(0,0,0),v(0,0,1),0);float q=l*l;V o=v(9.5f,22.1f+ss(.62f,1,l)*7,mx(66,236,q));poe(T_JATO,o,v(0,.10f*ss(.5f,.9f,l),1),0)->quente=1.6f;for(int i=0;i<4;i++)poe(T_JATO,v(26,21.9f,-10+i*17),norm(v(-1,0,.75f)),0)->quente=0;JATO=o;SEAV=t*12;cam=v(mx(-9,-15,e),mx(25.2f,30,e),mx(34,58,e));al=v(mx(9,10.5f,l),mx(23.4f,29.5f,ss(.3f,1,l)),mx(66,190,ss(0,.8f,l)));CG=MT_COR_QUENTE;break;}
 case 19:case 22:{TIPO=1;MP=console;TELA=3;TX_=.34f;TY_=.50f;PN[0]=mt_painel(v(-2.3f,2.9f,-1.9f),v(0,1,0),.9f,.6f,v(.60f,.85f,1.55f));PN[1]=mt_painel(v(0,1.15f,-.10f),v(0,1.0f,-1),.3f,.45f,v(.62f,.18f,.24f));PN[2]=mt_painel(v(2.4f,1.6f,-.7f),v(0,1.1f,0),.25f,.9f,v(1.5f,.50f,.30f));NPN=3;if(MODE==19){cam=v(mx(.95f,.06f,e),mx(1.45f,1.14f,e),mx(-1.95f,-1.02f,e));al=v(0,mx(1.05f,1.08f,e),0);}else{cam=v(mx(-.05f,-.75f,e),mx(1.16f,1.50f,e),mx(-1.15f,-2.05f,e));al=v(0,mx(1.06f,1.02f,e),0);}FOCO=len(sub(v(0,1.15f,0),cam));ABERT=24;EXPO=1.1f;break;}
 case 20:TIPO=2;EXPO=1;break; case 21:TIPO=2;CALB=1-ss(.18f,.72f,l);EXPO=1;break;
 case 23:{TIPO=1;MP=letras;ESC=2.2f;PN[0]=mt_painel(v(mx(-2.4f,1.5f,ss(0,1,l)),1.1f,-1.5f),v(0,0,0),.45f,.75f,v(9.5f,7.4f,5.0f));PN[1]=mt_painel(v(mx(2.4f,1.9f,l),-.6f,-1.2f),v(0,0,0),.25f,.8f,v(1.6f,3.4f,4.8f));NPN=2;CIMA=v(.050f,.075f,.10f);cam=v(mx(-1.0f,.45f,e),mx(-.62f,.05f,e),mx(-5.5f,-5.0f,e));al=v(0,mx(-.22f,-.28f,e),0);ABERT=0;break;}
 case 3:case 24:{TIPO=3;float a=(MODE==3?.5f:2.2f)+t*.34f;EZ=norm(v(cosf(a)*.62f,.80f,sinf(a)*.62f));if(MODE==24)EZ=norm(v(cosf(a)*.85f,.55f,sinf(a)*.85f));EX=norm(cross(v(0,1,0),EZ));EY=cross(EZ,EX);{V x=EX;float g=t*.45f;EX=add(mul(x,cosf(g)),mul(EY,sinf(g)));EY=cross(EZ,EX);}if(MODE==3){FALTA0=-.4f+.35f*l;FALTA1=.10f+1.05f*l;}else{FALTA0=-.05f+.85f*l;FALTA1=.05f+.72f*l;}pecas();PN[0]=mt_painel(v(-6,5,-5),v(0,0,0),2.4f,3,v(3.4f,3.0f,2.5f));PN[1]=mt_painel(v(6,-1,2),v(0,0,0),1.2f,4,v(.7f,2.4f,2.9f));NPN=2;CIMA=v(.10f,.16f,.19f);BAIXO=v(.015f,.03f,.035f);cam=v(mx(-1.2f,1.2f,e),mx(-.6f,.5f,e),mx(-13.2f,-12.0f,e));al=v(0,-.75f,0);break;}
 case 25:{luz(1);c=poe(T_CAPS,v(0,mx(19,21,e)+.4f*sinf(t*1.6f),0),norm(v(1,.03f,.35f)),0);for(int i=0;i<2;i++)poe(T_JATO,v(mx(-70,60,l)-i*30,116+i*8,170+i*16),v(1,.02f,.10f),.12f)->quente=1.2f;cam=v(mx(-15,7,e),mx(4.5f,8.0f,e),mx(-42,-35,e));al=v(0,mx(19,20,e),0);CG=MT_COR_QUENTE;CIRRO=1.1f;break;}
 case 26:{luz(1);float q=cl((l-.60f)/.16f,0,1),s=q*q;V o=v(mx(0,60,s),mx(16,330,s)+.3f*sinf(t*1.6f),mx(0,420,s));c=poe(T_CAPS,o,norm(mixv(v(1,.05f,.3f),v(.13f,.65f,1),ss(.38f,.60f,l))),0);c->estica=1+7*s*(q<1);if(q>=1)NOB=0;JATO=o;cam=v(mx(5,0,e),mx(3.0f,3.6f,e),mx(-31,-34,e));al=v(mx(0,1.5f,e),mx(15,24,ss(.45f,.9f,l)),0);ro=mx(-.05f,.04f,e);CG=MT_COR_QUENTE;CIRRO=1.2f;break;}
 case 27:{float q=cl((l-.62f)/.20f,0,1),s=q*q;V c0=v(-4,308,760);JATO=add(c0,v(900*s,300*s,900*s));poe(T_CAPS,JATO,norm(mixv(v(1,.05f,.1f),v(.8f,.3f,.8f),q)),0)->estica=1+14*s;if(q>=1)NOB=0;poe(T_JATO,v(4.5f,299.6f+.3f*sinf(t*1.6f),0),v(0,.02f,1),mx(-.22f,.05f,e))->quente=1.2f;SEAV=-t*110;cam=v(mx(1.5f,3.0f,e),mx(311,307,e),-62);al=v(mx(3.2f,3.6f,e),mx(300.0f,302.0f,e),0);break;}
 }
 CMAR=add(had(v(.010f,.045f,.060f),LSOL),mul(HOR,.10f));if(TREM>0)ro+=TREM;olhar(cam,al,ro);
 if(ROT){if(MODE==27&&l<.62f)rot("d",JATO,W,H);if(MODE==15)rot("alvo",v(.10f*TX_*1.0f,1.15f+.52f*TY_,0),W,H);if(MODE==6){rot("av",JATO,W,H);rot("alto",v(1400,23200,14000),W,H);}if(MODE==16){rot("sp",v(0,0,0),W,H);rot("ca",v(-33,0,83),W,H);}if(MODE==10){rot("ob",v(-4.6f,120,-7.5f),W,H);rot("ja",v(5.6f,119,-9),W,H);}}}
static V amostra(V p,V d,float*t){
 if(TIPO==1)return dentro(p,d,t); if(TIPO==3)return montado(p,d,t); if(TIPO==4)return luzes(p,d,t);
 if(TIPO==5){V lo=v(dot(d,R),dot(d,U),dot(d,F));int m;float a=imar(v(0,0,0),lo,.05f,1.6f,90,&m);if(a>0){*t=1;V sP=P;V c=isomb(mul(lo,a),lo,a,m);P=sP;return c;}
  V c=fora(p,d,t);float k=.66f/lo.z,x=lo.x*k,y=lo.y*k+.24f;c=mul(c,.94f);if(fabsf(x)<.098f&&y>-.12f&&y<.11f){c=add(mul(c,.90f),v(.004f,.010f,.007f));float aa=.0011f,l=0,r=sqrtf(x*x+y*y);l=ss(aa,0,fabsf(r-.030f)-.0006f);for(int i=-2;i<=2;i++){float w=y-i*.036f-.012f*sinf(TS);if(i)l=fmaxf(l,ss(aa,0,fabsf(w)-.0005f)*(fabsf(x)>.022f&&fabsf(x)<.055f));}l=fmaxf(l,ss(aa,0,fabsf(x)-.0005f)*(y>.030f&&y<.050f));l=fmaxf(l,ss(aa,0,fabsf(y-.085f)-.0004f)*(fabsf(x)<.07f));{float q=x*90+TS*1.5f;l=fmaxf(l,ss(.10f,.03f,fabsf(q-roundf(q)))*(y>.085f&&y<.094f&&fabsf(x)<.07f));}c=add(c,mul(v(.12f,1.25f,.45f),l*.9f));}return c;}
 return fora(p,d,t);}
int main(int ac,char**av){int W=atoi(av[1]),H=atoi(av[2]),f0=atoi(av[3]),f1=atoi(av[4]),stp=atoi(av[5]);(void)ac;ROT=getenv("ROT")!=0;TXT=carrega("letras.ppm");
 static Shot S[64];int ns=0;{FILE*g=fopen(av[6],"r");char ln[512];while(fgets(ln,512,g)){if(ln[0]=='#')continue;float*z=(float*)&S[ns];int k=0;char*tk=strtok(ln," \t\n");while(tk&&k<16){z[k++]=atof(tk);tk=strtok(0," \t\n");}if(k==16)ns++;}fclose(g);}
 size_t N=(size_t)W*H;float*im=malloc(N*12),*z=malloc(N*4),*z2=malloc(N*4),*im2=malloc(N*12);unsigned char*o=malloc(N*3);int w=W/2,h=H/2;float*vp=malloc((size_t)w*h*12),*vt=malloc((size_t)w*h*12),*tm=malloc((size_t)w*h*12);float K=W/1080.f;
 for(int fr=f0;fr<f1;fr+=stp){float s=fr/30.f;int k=0;while(k<ns-1&&s>=S[k+1].t0-1e-4f)k++;Shot*Q=&S[k];MODE=(int)Q->mode;DUR=Q->t1-Q->t0;TS=s-Q->t0;PL=cl(TS/DUR,0,1);PG=mx(PL,PL*PL*(3-2*PL),.5f);px=2*tanf(Q->fov*.5f*PI/180)/H;FRN=fr;monta(W,H);if(ROT)continue;
  #define RAIO(X,Y) norm(add(F,add(mul(R,((X)-W*.5f)*px),mul(U,(H*.5f-(Y))*px))))
  if(TIPO==2){float bl=CALB;
   #pragma omp parallel for schedule(dynamic,4)
   for(int y=0;y<H;y++)for(int x=0;x<W;x++){V c=v(0,0,0);for(int a=0;a<2;a++){float X=(x+.25f+.5f*a-W*.5f)/W,Y=(H*.5f-y-.25f-.5f*a)/W;V q;if(MODE==21)q=calor(X*.95f,(Y-.13f)*.95f,2,bl);else{float me=.10f;if(Y>me)q=calor(X*1.0f,(Y-me-.36f)*1.0f,1,0);else q=calor(X*1.0f,(Y-me+.30f)*1.0f,0,0);q=mul(q,ss(.002f,.007f,fabsf(Y-me)));}c=add(c,mul(q,.5f));}float*p=im+(y*W+x)*3;p[0]=c.x;p[1]=c.y;p[2]=c.z;}
   CG=MT_COR_NEUTRA;CG.brilho=.16f;mt_final(im,o,W,H,CG,fr);fwrite(o,1,N*3,stdout);fflush(stdout);continue;}
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){V d=RAIO(x+.5f,y+.5f);float t;V c=amostra(P,d,&t);int i=y*W+x;im[i*3]=c.x;im[i*3+1]=c.y;im[i*3+2]=c.z;z[i]=t*dot(d,F);}
  memcpy(im2,im,N*12);memcpy(z2,z,N*4);
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){int i=y*W+x;float a=0;int vz[4]={i-1,i+1,i-W,i+W};
   #define TM(j) (im2[(j)*3+1]/(1+im2[(j)*3+1]))
   for(int q=0;q<4;q++){a=fmaxf(a,fabsf(TM(i)-TM(vz[q])));if(fabsf(z2[i]-z2[vz[q]])>.08f*z2[i]&&z2[i]<3000)a=1;}
   if(a>.05f){float sx[3]={.25f,.85f,.6f},sy[3]={.8f,.55f,.15f};V m=v(fminf(im2[i*3],6),fminf(im2[i*3+1],6),fminf(im2[i*3+2],6));for(int q=0;q<3;q++){float t;V c=amostra(P,RAIO(x+sx[q],y+sy[q]),&t);m=add(m,v(fminf(c.x,6),fminf(c.y,6),fminf(c.z,6)));}im[i*3]=m.x*.25f;im[i*3+1]=m.y*.25f;im[i*3+2]=m.z*.25f;}}
  if(NC>0||VAPOR){
   #pragma omp parallel for schedule(dynamic,4)
   for(int y=0;y<h;y++)for(int x=0;x<w;x++){int X=x*2+1,Y=y*2+1;V d=RAIO(X,Y);float t=z[Y*W+X]/dot(d,F),T;V c=NC>0?nuvens(P,d,t,h01(x,y,fr),&T):mt_vapor(P,d,.5f,fminf(t,190),70,h01(x,y,fr),dvap,add(mul(LSOL,.30f),mul(HOR,.45f)),0,0,&T);int i=(y*w+x)*3;vp[i]=c.x;vp[i+1]=c.y;vp[i+2]=c.z;vt[i]=vt[i+1]=vt[i+2]=T;}
   mt_borra(vp,tm,w,h,K*1.3f);mt_borra(vt,tm,w,h,K*1.3f);
   #pragma omp parallel for
   for(int y=0;y<H;y++)for(int x=0;x<W;x++){float gx=cl((x+.5f)*.5f-.5f,0,w-1.001f),gy=cl((y+.5f)*.5f-.5f,0,h-1.001f);int i=gx,j=gy;gx-=i;gy-=j;for(int c=0;c<3;c++){
     #define BL(q) L(L(q[(j*w+i)*3+c],q[(j*w+i+1)*3+c],gx),L(q[((j+1)*w+i)*3+c],q[((j+1)*w+i+1)*3+c],gx),gy)
     float*u=&im[(y*W+x)*3+c];*u=*u*BL(vt)+BL(vp);}}}
  // desenhos de luz
  if(MODE==1&&PL>.35f){float q=ss(.35f,.7f,PL);linha3(im,W,H,v(-3,303.5f,27),JATO,2.0f*K,v(0,0,0),mul(v(1.0f,1.0f,1.0f),.8f*q));}
  if(MODE==26||MODE==27){float a=MODE==26?.60f:.62f,b=MODE==26?.16f:.20f,q=cl((PL-a)/b,0,1);if(PL>a){float ap=expf(-fmaxf(PL-a-b,0)*DUR*1.6f);V c0=MODE==26?v(0,16,0):v(-4,308,760);V an=c0;for(int i=1;i<=24;i++){float u=q*i/24.f,s2=u*u;V p=MODE==26?v(60*s2,mx(16,330,s2),420*s2):add(c0,v(900*s2,300*s2,900*s2));float g=(float)i/24;linha3(im,W,H,an,p,2.6f*K,mul(v(1.6f,1.5f,1.4f),ap*g*g*.8f),mul(v(1.6f,1.5f,1.4f),ap*g*g*.8f));an=p;}}}
  if(MODE==6)for(int i=0;i<9;i++){float u=PL*1.25f-.09f*i;if(u<=0)continue;V a=v(1400-2600*(h01(i,1,66)-.35f)*(i>0)*1.6f,0,14000+i*500.f);float y0=23200+i*160.f,yv=y0-17500*u*mx(.7f,1.1f,h01(i,2,66));V p=v(a.x+260*u,yv,a.z),tr=v(a.x,fminf(y0,yv+3600),a.z);float X,Y;linha3(im,W,H,tr,p,1.5f*K,v(0,0,0),v(.9f,.95f,1.0f));if(proj(p,W,H,&X,&Y)){ponto(im,W,H,X,Y,3.6f*K,v(3.2f,3.2f,3.1f));ponto(im,W,H,X,Y,11*K,v(.22f,.26f,.30f));}}
  if(MODE==16){float q=ss(.12f,.80f,PL);V an=v(0,1.2f,0);for(int i=1;i<=60;i++){float u=q*i/60;V p=v(-33*u,1.2f+18*4*u*(1-u),83*u);float g=(float)i/60;linha3(im,W,H,an,p,3.0f*K,mul(v(1.5f,1.9f,2.1f),.25f+.75f*g*g),mul(v(1.5f,1.9f,2.1f),.25f+.75f*g*g));an=p;}float X,Y;if(proj(an,W,H,&X,&Y)){ponto(im,W,H,X,Y,6*K,v(4,4,4));ponto(im,W,H,X,Y,22*K,v(.5f,.7f,.8f));}}
  if((MODE==9)&&FOAMR>0)for(int i=0;i<420;i++){float per=.6f+.7f*h01(i,1,71),u=TS/per+h01(i,2,71);int sl=(int)floorf(u);u-=sl;float a=6.283f*h01(i,sl,72),r=FOAMR*.85f*sqrtf(h01(i,sl,73)),v0=3+4.5f*h01(i,sl,74),tt=u*per;V p=v(r*cosf(a)+cosf(a)*tt*1.5f,.6f+v0*tt-4.9f*tt*tt,r*sinf(a)+sinf(a)*tt*1.5f);float X,Y;if(p.y>0&&proj(p,W,H,&X,&Y)&&X>0&&Y>0&&X<W&&Y<H&&z[(int)Y*W+(int)X]>dot(sub(p,P),F)-2)ponto(im,W,H,X,Y,(1.1f+1.3f*h01(i,sl,75))*K,mul(v(1,1,1),.55f));}
  if(ABERT>0)mt_foco(im,z,W,H,FOCO,ABERT*K,26*K);
  CG.expo*=EXPO;mt_final(im,o,W,H,CG,fr);fwrite(o,1,N*3,stdout);fflush(stdout);}
 return 0;}
