// Descer em Vênus com a Venera 13: planeta, nuvens de ácido, paraquedas, queda, pouso, forno, corte da sonda, foto, broca e mar antigo.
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
static inline float p2(float x){return x*x;}
typedef struct{float t0,t1,mode,a0,a1,b0,b1,c0,c1,d0,d1,e0,e1,f0,f1,fov;}Shot;
static Shot*Q;static int MODE;static float A,B_,C_,D_,E_,F_,PROG,TS,S_,DUR;static V P,F,R,U;static float px;
static inline V rx(V p,float a){float c=cosf(a),s=sinf(a);return v(p.x,p.y*c-p.z*s,p.y*s+p.z*c);} static inline V ry(V p,float a){float c=cosf(a),s=sinf(a);return v(p.x*c+p.z*s,p.y,-p.x*s+p.z*c);} static inline V rz(V p,float a){float c=cosf(a),s=sinf(a);return v(p.x*c-p.y*s,p.x*s+p.y*c,p.z);}
static float esfera(V p,V d,V c,float r,float*t2){V o=sub(p,c);float b=dot(o,d),q=b*b-dot(o,o)+r*r;if(q<0)return -1;q=sqrtf(q);if(t2)*t2=-b+q;return -b-q;}
static V stars(V d,float br){V c=v(0,0,0);for(int l=0;l<3;l++){float n=l==0?55:l==1?120:230,ax=fabsf(d.x),ay=fabsf(d.y),az=fabsf(d.z),u,w;int f;
  if(ax>=ay&&ax>=az){f=d.x>0?0:1;u=d.y/ax;w=d.z/ax;}else if(ay>=az){f=d.y>0?2:3;u=d.x/ay;w=d.z/ay;}else{f=d.z>0?4:5;u=d.x/az;w=d.y/az;}
  int i=(int)((u+1)*.5f*n),j=(int)((w+1)*.5f*n),k=f*7+l*61;if(h01(i,j,k)>(l==2?.16f:.09f))continue;float U1=(i+.25f+.5f*h01(i,j,k+1))/n*2-1,Q1=(j+.25f+.5f*h01(i,j,k+2))/n*2-1,m=h01(i,j,k+3);
  V s=norm(f==0?v(1,U1,Q1):f==1?v(-1,U1,Q1):f==2?v(U1,1,Q1):f==3?v(U1,-1,Q1):f==4?v(U1,Q1,1):v(U1,Q1,-1));V e=sub(d,s);float g=px*(l==0?1.25f:.95f),I=(l==0?2.0f:l==1?.6f:.22f)*(.10f+m*m*m*m)*expf(-dot(e,e)/(2*g*g)),t=h01(i,j,k+4);
  c=add(c,v(I*(.75f+.4f*t),I*.92f,I*(1.25f-.45f*t)));}
 float q=dot(d,v(.36f,.80f,.48f)),b=expf(-q*q*11);if(b>.02f){float n=fbm(mul(d,3.1f),4),k=fbm(add(mul(d,6.3f),v(9,2,4)),4);float du=ss(.40f,.66f,k+.18f*expf(-q*q*160));float g=b*(.25f+1.3f*n*n)*(1-.82f*du);c=add(c,v(g*.062f,g*.058f,g*.085f));c=add(c,mul(v(.09f,.018f,.05f),b*powf(cl(n-.45f,0,1)*2,2)*.7f));}
 return mul(c,br);}
static void ponto(float*im,int W,int H,float cx,float cy,float sg,V c){int q=(int)(3*sg)+1;if(!(cx>-q&&cy>-q&&cx<W+q&&cy<H+q))return;for(int y=(int)cy-q;y<=(int)cy+q;y++)for(int x=(int)cx-q;x<=(int)cx+q;x++)if(x>=0&&y>=0&&x<W&&y<H){float e=expf(-((x-cx)*(x-cx)+(y-cy)*(y-cy))/(2*sg*sg));float*p=im+(y*W+x)*3;p[0]+=e*c.x;p[1]+=e*c.y;p[2]+=e*c.z;}}
static void linha(float*im,int W,int H,float ax,float ay,float bx,float by,float sg,V c){float l=hypotf(bx-ax,by-ay);if((ax<-60&&bx<-60)||(ay<-60&&by<-60)||(ax>W+60&&bx>W+60)||(ay>H+60&&by>H+60))return;int n=(int)(l/(sg*.8f))+1;if(n>4000)return;for(int i=0;i<n;i++){float f=(i+.5f)/n;ponto(im,W,H,ax+(bx-ax)*f,ay+(by-ay)*f,sg,mul(c,.32f));}}
static int proj(V q,int W,int H,float*x,float*y){V r=sub(q,P);float z=dot(r,F);if(z<.02f)return 0;*x=W*.5f+dot(r,R)/z/px;*y=H*.5f-dot(r,U)/z/px;return 1;}
static void brilho(float*im,int W,int H,float cx,float cy,float I,float K,V c){ // clarão de lente: núcleo + raios finos
 #pragma omp parallel for
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){float dx=(x-cx)/K,dy=(y-cy)/K,r2=dx*dx+dy*dy,r=sqrtf(r2);if(r>620)continue;float ra=0;for(int j=0;j<4;j++){float a=.35f+j*.7854f,pe=fabsf(-sinf(a)*dx+cosf(a)*dy),wd=1.3f+r*.006f;ra+=(j&1?.35f:.9f)*expf(-pe*pe/(wd*wd));}float g=I*(30/(r2+30)+.10f*expf(-r/60)+ra*expf(-r/(60+80*I))*.55f)*ss(620,300,r);float*p=im+(y*W+x)*3;p[0]+=g*c.x;p[1]+=g*c.y;p[2]+=g*c.z;}}
static void olhar(V p,V t,float ro,V up){P=p;F=norm(sub(t,p));R=norm(cross(F,up));U=cross(R,F);V r=add(mul(R,cosf(ro)),mul(U,sinf(ro)));U=add(mul(U,cosf(ro)),mul(R,-sinf(ro)));R=r;}
static void curva(float*im,int W,int H,V a,V b,float sg,V c){float x,y,X,Y;if(proj(a,W,H,&x,&y)&&proj(b,W,H,&X,&Y))linha(im,W,H,x,y,X,Y,sg,c);}
static V na_tela(float x,float y,float z){return add(P,add(mul(F,z),add(mul(R,x),mul(U,y))));}
static const V z0={0,0,0},zz={0,1,0};
enum{M_CHAO=1,M_CASCA,M_ALU,M_ANEL,M_DISCO,M_ANT,M_PRETO,M_LENTE,M_TAMPA,M_CORES,M_PANO,M_CHUMBO,M_FORNO,M_VIDRO,M_TAMBOR,M_TITA,M_ISOL,M_SAL,M_CAIXA,M_MESA,M_MONITOR,M_TELA,M_AZUL,M_BROCA,M_CAPS,M_FIO,M_LUZ};
#define C_M(d,mm) {float _d=(d);if(_d<r){r=_d;M=mm;}}
// ---------- estado do plano
static V SUN,SUNC,CIMA,BAIXO,HOR,ZEN,FOGC,NLUZ,NSOM;static Painel PN[3];static Lamp LP[4];static int NPN,NLP,SOMB,fT,fN,fX,fCH,ESTUDIO,NT,NP_;static float FOGK,FOC,ABE,VT0,VT1,NK;
static V OP;static float OA,TX,TZ,SP_,CAPA,BRA,ME,GIRO,FUNDO;static V CAPQ,CAPN,CP_,AL_,CC;static float CR_,CTX,CTZ;static Cor CG;
// ---------- relevo em grade: altura + quanto é placa de rocha (1) ou terra solta (0)
#define GN 2200
#define GS 44.f
static float*GH;static int GT=-1;
static void altG(int tp,float x,float z,float*H_,float*M_){float w1=noise(v(x*.9f,1,z*.9f))-.5f,w2=noise(v(x*.9f,7,z*.9f))-.5f,d2,id,h,m;float gr=.55f*(fbm(v(x*.13f,3,z*.13f),3)-.5f);
 float es=tp==2?.30f:.46f;float d=mt_celula(v(x*es+.30f*w1,.5f,z*es*1.25f+.30f*w2),&d2,&id),f=(d2-d)/es+.05f*(noise(v(x*7,2,z*7))-.5f);
 float pl=ss(.035f,.13f,f),cam=fbm(v(x*.55f,9,z*.55f),4),deg=floorf(cam*(tp==2?16:11)),fr=cam*(tp==2?16:11)-deg;float lam=(deg+ss(.0f,.50f,fr))*(tp==2?.034f:.036f); // lajes finas empilhadas
 float tilt=(id-.5f)*.10f*sinf(id*40)*x*0;h=gr+pl*(.07f+.13f*id+tilt)+lam-.20f;
 float e2,i2;float c=mt_celula(v(x*1.35f+.4f*w2,.5f,z*1.1f+.4f*w1),&e2,&i2);h-=.030f*ss(.045f,.0f,(e2-c)/1.2f)*pl;h+=pl*(.016f*(fbm(v(x*3.1f,4,z*3.1f),3)-.5f)+.006f*noise(v(x*17,1,z*17)));
 float so=gr+.045f+.10f*(fbm(v(x*.42f,14,z*.42f),3)-.5f)+(tp==2?-.05f:.0f)+.010f*noise(v(x*9,3,z*9));m=ss(-.004f,.022f,h-so);if(h<so){h=so;}
 // cascalho na terra solta
 {float a=mt_celula(v(x*7.5f,.5f,z*7.5f),&e2,&i2);if(i2>.52f)h+=.030f*i2*ss(.34f,.05f,a)*(1-.8f*m);}
 float r0=sqrtf(x*x+z*z),k=mx(.10f,1,ss(1.15f,2.6f,r0));k=fminf(k,mx(.25f,1,ss(.5f,1.3f,hypotf(x-1.2f,z+6.5f))));k=fminf(k,mx(.45f,1,ss(.3f,1.0f,hypotf(x+3.3f,z+2.7f))));h*=k;
 *H_=h;*M_=m;}
static void relevo(int tp){if(GT==tp)return;GT=tp;if(!GH)GH=malloc((size_t)GN*GN*8);
 #pragma omp parallel for schedule(dynamic,8)
 for(int j=0;j<GN;j++)for(int i=0;i<GN;i++){float*g=GH+((size_t)j*GN+i)*2;altG(tp,((float)i/(GN-1)-.5f)*GS,((float)j/(GN-1)-.5f)*GS,g,g+1);}}
static inline float esp(float u){u-=2*floorf(u*.5f);return u>1?2-u:u;}
static inline float alt(float x,float z,float*m){float a=esp(x/GS+.5f)*(GN-1.001f),b=esp(z/GS+.5f)*(GN-1.001f);int i=a,j=b;a-=i;b-=j;const float*g=GH+((size_t)j*GN+i)*2,*k=g+GN*2;if(m)*m=L(L(g[1],g[3],a),L(k[1],k[3],a),b);return L(L(g[0],g[2],a),L(k[0],k[2],a),b);}
// ---------- a sonda: anel de pouso, casca redonda, disco que freia no ar, antena, câmeras, broca e braço (1 = 1 metro)
static float venera(V p,int*mm){V o=sub(p,OP);if(OA!=0)o=ry(o,OA);if(TX!=0)o=rx(o,TX);if(TZ!=0)o=rz(o,TZ);int M=0;float r=9;*mm=0;
 float b=len(sub(o,v(0,1.22f,0)))-1.90f;if(b>.35f)return b;float rho=sqrtf(o.x*o.x+o.z*o.z);int id;
 if(o.y<.55f){float x=rho-.86f,q=sqrtf(x*x+p2(o.y-.13f))-.115f;C_M(q,M_ANEL);if(q<.14f){V e=fm_roda(o,40,&id);C_M(fm_caixa(rz(sub(e,v(.985f,.15f,0)),.0f),v(.045f,.060f,.026f),.008f),M_ANEL);C_M(fm_anel(sub(o,v(0,.13f,0)),.86f,.112f)+0,M_ANEL);}}
 if(o.y<1.05f&&rho>.2f){V e=fm_roda(o,8,&id);C_M(fm_barra(e,v(.80f,.22f,0),v(.38f,.76f,0),.020f,.020f),M_ALU);C_M(fm_barra(v(e.x,e.y,fabsf(e.z)),v(.80f,.22f,.02f),v(.42f,.80f,.17f),.012f,.012f),M_ALU);C_M(fm_barra(e,v(.80f,.22f,0),v(.62f,.45f,0),.036f,.036f),M_DISCO);}
 {V q=sub(o,v(0,1.02f,0));float s=len(q)-.50f;if(s<.08f){float la=asinf(cl(q.y/.5f,-1,1)),k=fabsf(la*2.2f-floorf(la*2.2f+.5f));s+=.0045f*ss(.045f,.0f,k);V e=fm_roda(q,10,&id);s+=.0045f*ss(.012f,.004f,fabsf(fabsf(e.z)-.0f))*(fabsf(la)<1.05f);s+=.0022f*(noise(mul(q,24))-.5f);}C_M(s,M_CASCA);
  C_M(fm_cilindro(q,.528f,.022f,.008f),M_ALU);if(rho>.45f&&fabsf(q.y)<.1f){V e=fm_roda(q,28,&id);C_M(fm_cilindro(sub(e,v(.512f,.026f,0)),.011f,.012f,.003f),M_PRETO);}}
 if(o.y>1.3f){C_M(fm_cilindro(sub(o,v(0,1.56f,0)),.25f,.14f,.02f),M_ALU);
  {float y0=1.70f+.07f*rho*rho,s=fmaxf(fabsf(o.y-y0)-.011f,rho-1.04f)*.9f;C_M(s,M_DISCO);C_M(fm_anel(sub(o,v(0,1.776f,0)),1.035f,.020f),M_ALU);V e=fm_roda(o,16,&id);C_M(fmaxf(fm_caixa(sub(e,v(.62f,1.685f+.04f*rho,0)),v(.40f,.020f,.008f),.003f),-9),M_ALU);}
  {float a=atan2f(o.z,o.x),h=.012f*sinf(a+o.y*58);C_M((fmaxf(rho-.30f-h,fabsf(o.y-2.10f)-.34f))*.7f,M_ANT);C_M(fm_cilindro(sub(o,v(0,2.45f,0)),.315f,.018f,.008f),M_ALU);C_M(fm_cilindro(sub(o,v(0,1.76f,0)),.33f,.022f,.008f),M_ALU);}
  {V e=fm_roda(ry(o,.6f),3,&id);C_M(fm_caixa(sub(e,v(.52f,1.80f,0)),v(.10f,.065f,.085f),.012f),M_CAIXA);C_M(fm_barra(e,v(.42f,1.80f,0),v(.30f,1.80f,0),.012f,.012f),M_PRETO);}}
 {V q=v(o.x,o.y,fabsf(o.z));V c=v(0,1.34f,.50f),a=v(0,-.24f,.97f);V k=sub(q,c);if(len(k)<.45f){float h=dot(k,a);V s=mad(k,a,-h);float rr=len(s);C_M(fmaxf(rr-.088f,fabsf(h)-.12f)-.004f,M_ALU);C_M(fmaxf(fabsf(rr-.095f)-.012f,fabsf(h-.10f)-.022f)-.003f,M_ANEL);C_M(len(sub(k,mul(a,.075f)))-.070f,M_LENTE);if(CAPA<.5f||o.z>0){C_M(fmaxf(rr-.104f,fabsf(h-.145f)-.014f)-.006f,M_TAMPA);}}}
 {V q=sub(o,v(.93f,.46f,.0f));C_M(fm_caixa(q,v(.085f,.15f,.075f),.012f),M_CAIXA);C_M(fm_cilindro(sub(q,v(0,.20f,0)),.045f,.10f,.01f),M_ALU);C_M(fm_barra(q,v(-.08f,0,0),v(-.35f,.20f,0),.016f,.016f),M_ALU);C_M(fm_cilindro(sub(q,v(.0f,-.24f,0)),.034f,.13f,.006f),M_ALU);}
 {V q=sub(o,v(-.80f,.30f,-.36f));if(len(q)<.5f){C_M(fm_cilindro(sub(q,v(0,.06f,0)),.020f,.10f,.004f),M_ALU);C_M(fm_cilindro(sub(q,v(0,.21f,0)),.046f,.055f,.012f),M_ALU);V k=sub(q,v(0,.285f,0));float g=len(k)-.050f+.0022f*(sinf(k.x*260)*sinf(k.y*260)*sinf(k.z*260)>0?1:-1)*0;C_M(g,M_PRETO);C_M(fm_anel(sub(q,v(0,.27f,0)),.050f,.006f),M_ALU);}}
 {V q=sub(o,v(0,.30f,-.92f));if(len(q)<1.05f){q.z=-q.z;float c=cosf(BRA),s=sinf(BRA);V k=v(fabsf(q.x),q.y*c-q.z*s,q.y*s+q.z*c);C_M(fm_barra(k,v(.050f,0,0),v(.030f,0,.63f),.010f,.010f),M_ALU);float u=cl(floorf(k.z/.11f),0,4)*.11f;C_M(fm_barra(v(q.x,k.y,k.z),v(-.05f,0,u),v(.05f,0,u+.11f),.006f,.006f),M_ALU);C_M(fm_cilindro(sub(v(q.x,k.y,k.z),v(0,-.02f,.70f)),.052f,.045f,.01f),M_CAIXA);C_M(fm_cilindro(sub(v(q.x,k.y,k.z),v(0,-.085f,.70f)),.020f,.03f,.004f),M_ALU);C_M(fm_cilindro(v(k.y,q.x,k.z),.030f,.075f,.006f),M_ANEL);}}
 {V q=sub(o,v(-.52f,.285f,-.80f));C_M(fm_caixa(ry(q,.55f),v(.16f,.045f,.010f),.003f),M_CORES);}
 *mm=M;return r*.88f;}
static float chute(V p,int*mm){V o=rz(rx(sub(p,CP_),CTX),CTZ);o=mul(o,1/CR_);int M=0;float r=9;float b=len(sub(o,v(0,-.8f,0)))-2.1f;if(b>.4f){*mm=0;return b*CR_;}
 float a=atan2f(o.z,o.x),rho=sqrtf(o.x*o.x+o.z*o.z),go=fabsf(sinf(a*10));V q=v(o.x,o.y*1.25f,o.z);float R0=1+.035f*go-.02f+.012f*sinf(a*3+TS*5)*ss(.2f,1,rho);float s=fmaxf(fabsf(len(q)-R0)-.010f,-.10f-.05f*go-o.y);s=fmaxf(s,.13f-rho);C_M(s*.75f,M_PANO);
 int id;V e=fm_roda(o,20,&id);if(o.y<.1f){C_M(fm_barra(e,v(.985f,-.12f,0),v(.02f,-2.75f,0),.0035f,.0035f),M_FIO);}C_M(fm_barra(o,v(0,-2.72f,0),v(0,-2.95f,0),.02f,.02f),M_PRETO);
 *mm=M;return r*CR_;}
// ---------- objetos de cada cena
static float chumbo(V p,int*M_){V q=sub(p,CC);float b=len(q)-.95f;if(b>.3f)return b;float a=atan2f(q.z,q.x),rho=sqrtf(q.x*q.x+q.z*q.z),h=alt(p.x,p.z,0);float Rp=(.10f+.42f*ME)*(1+.55f*(noise(v(cosf(a)*1.7f+3,ME*.6f,sinf(a)*1.7f))-.5f)+.16f*(noise(v(cosf(a)*5,2,sinf(a)*5))-.5f));float f=1-rho/Rp;float y=p.y-h-.030f*sqrtf(cl(f*3,0,1));float d=fmaxf(y,(rho-Rp)*.8f);d=fmaxf(d,-1);
 V c=v(q.x,q.y-.165f*(1-.62f*ME),q.z);c=ry(c,.5f);V tm=v(.21f*(1+.10f*ME),.165f*(1-.66f*ME)+.01f,.135f*(1+.12f*ME));tm.x*=1-.22f*cl(c.y/.17f,-1,1)*(1-ME*.5f);tm.z*=1-.22f*cl(c.y/.17f,-1,1)*(1-ME*.5f);float ar=.016f+.055f*ME;float k=fm_caixa(c,tm,fminf(ar,tm.y*.9f))+ME*.030f*(noise(v(c.x*9,c.y*5+TS*.5f,c.z*9))-.5f);
 float r=fm_une(d,k,.03f+.06f*ME);*M_=M_CHUMBO;return r*.7f;}
static float forno(V p,int*M_){V o=ry(sub(p,CC),.32f);int M=0;float r=9;float b=len(o)-.95f;if(b>.3f)return b;float cx=fm_caixa(o,v(.40f,.36f,.32f),.03f);float ja=fm_caixa(sub(o,v(-.0f,-.05f,-.30f)),v(.29f,.20f,.06f),.03f);C_M(fm_corta(cx,ja,.01f),M_FORNO);C_M(fm_caixa(sub(o,v(0,-.05f,-.285f)),v(.30f,.21f,.012f),.01f),M_VIDRO);
 C_M(fm_barra(v(fabsf(o.x),o.y,o.z),v(0,.185f,-.375f),v(.27f,.185f,-.375f),.014f,.014f),M_ALU);C_M(fm_barra(v(fabsf(o.x),o.y,o.z),v(.25f,.185f,-.375f),v(.25f,.185f,-.32f),.010f,.010f),M_ALU);
 {float X=o.x,k=cl(floorf(X/.15f+.5f),-2,2);V q=v(X-k*.15f,o.y-.275f,o.z+.33f);q=v(q.x,q.z,q.y);float bt=fm_cilindro(q,.034f,.022f,.006f);C_M(bt,k==0?M_PRETO:M_ALU);}
 {V q=v(fabsf(o.x)-.33f,o.y+.38f,fabsf(o.z)-.25f);C_M(fm_cilindro(q,.03f,.04f,.006f),M_PRETO);}*M_=M;return r*.9f;}
static float tambor(V p,int*M_){V o=sub(p,CC);float b=len(o)-.85f;if(b>.3f)return b;o=ry(o,.4f);float a=atan2f(o.z,o.x),rho=sqrtf(o.x*o.x+o.z*o.z),c=ME;float y=o.y/(1-.18f*c);float en=cosf(cl(y/.45f,-1,1)*1.45f);
 float am=c*en*(.115f+.085f*cosf(3*a+1+2.2f*y)+.045f*cosf(5*a-3+6*y)+.10f*(mt_crista(v(cosf(a)*1.6f,y*2.7f,sinf(a)*1.6f),2)-.45f));float R0=.29f-am;float an=fabsf(fabsf(y)-.15f);R0+=.010f*ss(.022f,.0f,an);
 float d=fmaxf(rho-R0,fabsf(o.y)-.44f*(1-.18f*c)+.03f*c*noise(v(o.x*6,1,o.z*6)));float t=fm_anel(v(o.x,fabsf(o.y)-.44f*(1-.18f*c),o.z),.285f-.02f*c*(1+cosf(2*a)),.013f);*M_=M_TAMBOR;return fminf(d*.55f,t*.8f);}
static float casca(float l,float a,float b){return fabsf(l-(a+b)*.5f)-(b-a)*.5f;}
static float corte(V p,int*M_){float l=len(p);if(l>1.35f)return l-1.2f;int M=0;float r=9;float w=-p.z-.02f;C_M(fmaxf(casca(l,.93f,1.0f),w),M_TITA);C_M(fmaxf(casca(l,.72f,.93f),w+.004f),M_ISOL);C_M(fmaxf(casca(l,.675f,.72f),w),M_TITA);
 if(l<.80f){float pr=fmaxf(fabsf(p.y+.16f)-.014f,l-.69f);C_M(fmaxf(pr,-p.z-.02f),M_ALU);pr=fmaxf(fabsf(p.y-.22f)-.014f,l-.69f);C_M(fmaxf(pr,-p.z-.02f),M_ALU);
  C_M(fm_caixa(sub(p,v(-.17f,.345f,.20f)),v(.13f,.095f,.10f),.012f),M_CAIXA);C_M(fm_caixa(sub(p,v(.15f,.33f,.18f)),v(.12f,.080f,.10f),.012f),M_CORES);C_M(fm_cilindro(sub(p,v(.0f,.33f,.40f)),.09f,.09f,.01f),M_ALU);C_M(fm_caixa(sub(p,v(.0f,-.33f,.24f)),v(.20f,.12f,.12f),.014f),M_CAIXA);C_M(fm_barra(p,v(-.10f,-.06f,.42f),v(-.1f,.24f,.42f),.018f,.018f),M_FIO);
  float s=9;for(int i=0;i<3;i++){float x=(i-1)*.37f,z=.12f+.06f*(i==1);float g=ME;V q=sub(p,v(x,-.145f+.125f*(1-.70f*g),z));q=ry(q,.3f*(i-1));float d=fm_caixa(q,v(.120f*(1+.32f*g),.125f*(1-.70f*g),.10f*(1+.20f*g)),.012f+.024f*g)+g*.012f*(noise(v(p.x*13,p.y*8-TS*.6f,p.z*13))-.5f);s=fm_une(s,d,.02f+.05f*g);}C_M(s,M_SAL);}
 *M_=M;return r*.85f;}
static float tampa_solta(V p){V k=sub(p,CAPQ);float h=dot(k,CAPN);V s=mad(k,CAPN,-h);float rr=len(s);float d=fmaxf(rr-.104f,fabsf(h)-.014f)-.006f;return fminf(d,fmaxf(fabsf(rr-.086f)-.010f,fabsf(h+.02f)-.02f)-.003f);}
static float monitor(V p,int*M_){int M=0;float r=9;V o=p;C_M(p.y+.62f,M_MESA);float cx=fm_caixa(sub(o,v(0,.02f,.42f)),v(.80f,.60f,.45f),.07f);V q=sub(o,v(-.10f,.06f,0));float ja=fm_caixa(q,v(.60f,.455f,.09f),.08f);C_M(fm_corta(cx,ja,.02f),M_MONITOR);float sx=q.x/.60f,sy=q.y/.455f;C_M(fm_caixa(v(q.x,q.y,q.z-.050f-.035f*(sx*sx+sy*sy)),v(.62f,.475f,.03f),.02f)*.9f,M_TELA);
 {V k=v(o.x-.66f,o.y-.02f,o.z+.045f);float n=cl(floorf(k.y/.20f+.5f),-1,1);k.y-=n*.20f;C_M(fm_cilindro(v(k.x,k.z,k.y),.055f,.035f,.008f),M_PRETO);}{V k=v(o.x-.66f,o.y+.40f,o.z+.04f);C_M(len(k)-.020f,M_LUZ);}
 C_M(fm_caixa(sub(o,v(1.18f,-.38f,.40f)),v(.26f,.24f,.34f),.03f),M_MONITOR);{V k=v(o.x-1.18f,o.y+.30f,o.z-.03f);float n=cl(floorf(k.x/.10f+.5f),-1,1);k.x-=n*.10f;C_M(len(k)-.018f,M_LUZ);}
 *M_=M;return r*.9f;}
static float broca(V p,int*M_){int M=0;float r=9;V o=sub(p,CC);float a=atan2f(o.z,o.x),rho=sqrtf(o.x*o.x+o.z*o.z);if(rho>.5f)return rho-.3f;float f=.0085f*sinf(a-o.y*95+GIRO);C_M(fmaxf(rho-.030f-f,fabsf(o.y-.15f)-.32f)*.55f,M_BROCA);C_M(fm_cilindro(sub(o,v(0,.42f,0)),.062f,.10f,.012f),M_ALU);C_M(fm_cilindro(sub(o,v(0,.36f,0)),.075f,.012f,.004f),M_ANEL);C_M(fm_caixa(sub(o,v(0,.66f,0)),v(.12f,.17f,.11f),.02f),M_CAIXA);C_M(fm_barra(v(fabsf(o.x),o.y,o.z),v(.105f,.75f,.0f),v(.105f,.02f,.0f),.011f,.011f),M_ALU);C_M(fm_cilindro(v(fabsf(o.x)-.105f,o.y-.03f,o.z),.026f,.016f,.004f),M_ANEL);*M_=M;return r*.9f;}
static float capsula(V p,int*M_){V o=rz(ry(sub(p,CC),GIRO),.5f);int M=0;float r=9,l=len(o);float s=l-1;if(s<.1f){s+=.010f*ss(.030f,.010f,fabsf(o.y-.22f));int id;V e=fm_roda(o,12,&id);s+=.006f*ss(.014f,.004f,fabsf(e.z))*(o.y>.24f);}C_M(s,M_CAPS);C_M(fm_anel(sub(o,v(0,.22f,0)),.975f,.022f),M_ALU);C_M(fm_cilindro(sub(o,v(0,1.0f,0)),.16f,.05f,.01f),M_ALU);*M_=M;return r*.9f;}
#define PSUP 4.3f
static float piscina(V p,int*M_){float r=fminf(p.y,fminf(3.4f-fabsf(p.x),4.2f-p.z));*M_=M_AZUL;return r;}
static float mapa(V p,int*m){float r=1e9f;*m=0;int k=0;
 if(fT){float h=alt(p.x,p.z,0);r=(p.y-h)*.66f;*m=M_CHAO;}
 #define JUNTA(e) {float d=e;if(d<r){r=d;*m=k;}}
 if(fN)JUNTA(venera(p,&k)) if(fCH)JUNTA(chute(p,&k))
 switch(fX){case 1:JUNTA(chumbo(p,&k))break;case 2:JUNTA(forno(p,&k))break;case 3:JUNTA(tambor(p,&k))break;case 4:JUNTA(corte(p,&k))break;case 5:k=M_TAMPA;JUNTA(tampa_solta(p))break;case 6:JUNTA(monitor(p,&k))break;case 7:JUNTA(broca(p,&k))break;case 8:JUNTA(capsula(p,&k))break;case 9:JUNTA(piscina(p,&k))break;}
 return r;}
static float marcha(V p,V d,float t,float tm,int n,int*m){for(int i=0;i<n&&t<tm;i++){float s=mapa(mad(p,d,t),m);if(s<.00042f*t+.0003f)return t;t+=s;}if(t<tm&&fT)return t;return -1;}
static V normal(V p,float e){int k;V a=v(1,-1,-1),b=v(-1,-1,1),c=v(-1,1,-1),f=v(1,1,1);return norm(add(add(mul(a,mapa(mad(p,a,e),&k)),mul(b,mapa(mad(p,b,e),&k))),add(mul(c,mapa(mad(p,c,e),&k)),mul(f,mapa(mad(p,f,e),&k)))));}
static float sombra(V p,V l,float tm,float dur,int n){float r=1,t=.03f;int k;for(int i=0;i<n&&t<tm;i++){float s=mapa(mad(p,l,t),&k);r=fminf(r,dur*s/t);if(r<.01f)return 0;t+=cl(s*1.2f,.03f,tm*.10f+.1f);}return ss(0,1,r);}
static float oclusao(V p,V n,float es){float o=0,w=1;int k;for(int i=1;i<=4;i++){float h=.035f*i*i*es;o+=(h-fminf(mapa(mad(p,n,h),&k)*(fT?1.4f:1),h))/es*w;w*=.62f;}return cl(1-2.1f*o,0,1);}
// ---------- céu, luz e materiais
static V ceu(V d){float y=d.y;if(MODE==26){V c=mixv(HOR,ZEN,1-expf(-fmaxf(y,0)*3.4f));if(y>.02f){float n=fbm(v(d.x/(y+.18f)*.9f+TS*.03f,3,d.z/(y+.18f)*.9f),5);c=mixv(c,v(1.05f,1.03f,1.0f),.75f*ss(.50f,.74f,n)*ss(.02f,.16f,y));}float s=cl(dot(d,SUN),0,1);return add(c,mul(SUNC,.10f*powf(s,10)+.5f*powf(s,220)));}
 V c=mixv(HOR,ZEN,1-expf(-fmaxf(y,0)*2.6f));c=mul(c,1+.16f*(fbm(v(d.x*2.2f+TS*.01f,y*6,d.z*2.2f),3)-.5f)*2*ss(.0f,.25f,y));float s=cl(dot(d,SUN),0,1);return add(c,mul(SUNC,.16f*powf(s,5)));}
static V ambiente(V r,float rug){if(ESTUDIO)return mixv(BAIXO,CIMA,ss(-.25f-rug*.5f,.35f+rug*.5f,r.y));V g=mul(CIMA,.20f);return mixv(g,ceu(v(r.x,fabsf(r.y),r.z)),ss(-.16f-rug*.6f,.10f+rug*.6f,r.y));}
static V luz(Mat m,V p,V n,V d,float sh,float oc){int liq=m.metal>1.5f;if(liq)m.metal=1;V vv=mul(d,-1);float nv=cl(dot(n,vv),.02f,1);V r=mad(d,n,-2*dot(d,n)),f0=mixv(v(.04f,.04f,.04f),m.cor,m.metal),F_=mt_fresnel(f0,nv,m.rug),cd=mul(m.cor,1-m.metal),o=m.emis;float so=cl(p2(nv+oc)-1+oc,0,1);
 o=add(o,mul(had(cd,mixv(BAIXO,CIMA,.5f+.5f*n.y)),oc));float nl=cl(dot(n,SUN)*.85f+.15f,0,1);o=add(o,mul(had(cd,SUNC),nl*sh));{V ev=ambiente(r,m.rug);if(liq){float g=(ev.x+ev.y+ev.z)*.62f;ev=mixv(mul(v(1.0f,.97f,.95f),g),ev,.22f);}o=add(o,mul(had(F_,ev),so));}o=add(o,mul(had(F_,SUNC),mt_ggx(n,SUN,vv,fmaxf(m.rug,.22f))*nl*sh*.5f));
 for(int i=0;i<NPN;i++){o=add(o,mul(had(cd,mt_luz_difusa(&PN[i],p,n)),3*(.4f+.6f*sh)*oc));o=add(o,mul(had(F_,PN[i].cor),mt_reflexo(&PN[i],p,r,m.rug)*so));}
 for(int i=0;i<NLP;i++){V l=sub(LP[i].p,p);float r2=dot(l,l);l=mul(l,1/sqrtf(r2+1e-9f));float a=cl(dot(n,l),0,1);if(a<=0)continue;float c=LP[i].cone<=-1?1:ss(LP[i].cone,mx(LP[i].cone,1,.45f),-dot(l,LP[i].dir));V h=norm(add(l,vv));o=add(o,had(LP[i].cor,mul(add(mul(cd,1/MT_PI),mul(mt_fresnel(f0,dot(h,vv),0),fminf(mt_ggx(n,l,vv,fmaxf(m.rug,.12f)),8))),c*a/(r2+.02f)*oc)));}
 return o;}
static V fogo_cor(float k){return v(2.6f*k,.85f*k*k+.12f*k,.14f*k*k*k);}
#define TW 360
#define TH 270
static float*FOTO;static float SCAN;
static Mat mater(int m,V h,V*n,V d,float t){Mat r=mt_material(MT_ROCHA,h);V o=sub(h,OP);if(OA!=0)o=ry(o,OA);float e=fmaxf(.001f,t*.0007f),lg=ss(9,2,t);
 switch(m){
  case M_CHAO:{float mk;alt(h.x,h.z,&mk);float g=fbm(v(h.x*.8f,1,h.z*.8f),3),f=fbm(v(h.x*7,h.y*9,h.z*7),4);V ro=mul(mixv(v(.155f,.130f,.112f),v(.40f,.335f,.275f),ss(.30f,.70f,g*.55f+f*.45f)),.55f+.8f*f),so=mul(mixv(v(.050f,.040f,.033f),v(.100f,.080f,.064f),g),.7f+.6f*noise(mul(h,60)));float po=ss(.55f,.75f,fbm(v(h.x*1.9f,6,h.z*1.9f),3))*.55f*n->y;ro=mixv(ro,mul(so,1.25f),po);r.cor=mixv(so,ro,mk);r.rug=mx(.95f,.62f,mk);r.metal=0;r.emis=z0;if(t<16)*n=mt_relevo(MT_ROCHA,h,*n,mx(.014f,.040f,mk)*ss(14,2.5f,t),e);
   if(MODE==25){float rho=sqrtf(h.x*h.x+h.z*h.z),a=atan2f(h.x,-h.z)/(2*M_PI);a-=floorf(a);for(int k=0;k<4;k++){float R0=1.42f+.30f*k,u=cl(ME*4-k,0,1),w=fabsf(rho-R0),on=a<u?1:0;float bo=ss(.075f+px*t,.062f,w);r.emis=add(r.emis,mul(v(1.9f,1.45f,.75f),bo*(on*(.75f+.9f*expf(-fmaxf(u-a,0)*22)*(u<1))+.035f)));}}
   if(MODE==21){for(int k=0;k<9;k++){float T0=.12f+k*.40f;if(TS<T0)break;float X=-1.75f+k*.56f,Z=(k&1?.13f:-.13f)-.55f;float x=(h.x-X)/.150f,z=(h.z-Z)/.056f;float q=sqrtf(x*x+p2(z*(1+.35f*(x<-.1f)+.0f)));float cal=fabsf(x+.32f)<.10f?0:1;float I=ss(1.05f,.88f,q)*cal*(.55f+1.5f*expf(-(TS-T0)*3));r.emis=add(r.emis,mul(v(.40f,.95f,1.35f),I));}}
   if(MODE==11)r.cor=mul(r.cor,1.2f);break;}
  case M_CASCA:{r=mt_material(MT_TINTA,mul(o,1.3f));float g=fbm(mul(o,5),4);r.cor=mul(mixv(v(.70f,.64f,.54f),v(.44f,.36f,.27f),ss(.42f,.72f,g+.18f*(.9f-o.y))),.9f);r.rug=.55f+.3f*g;*n=mt_relevo(MT_TINTA,o,*n,.006f*lg,e);if(MODE==23||MODE==24)r.cor=had(r.cor,v(.92f,.98f,1.05f));break;}
  case M_ALU:r=mt_material(MT_ALUMINIO,o);r.cor=mul(r.cor,.80f);break;
  case M_ANEL:r=mt_material(MT_ALUMINIO,o);r.cor=mul(v(.50f,.48f,.46f),.7f+.5f*fbm(mul(o,9),3));r.rug=.42f+.3f*fbm(mul(o,17),2);*n=mt_relevo(MT_TINTA,o,*n,.010f*lg,e);break;
  case M_DISCO:{r=mt_material(MT_TINTA,mul(o,1.1f));float g=fbm(v(o.x*3,o.y*3,o.z*3),4);r.cor=mul(mixv(v(.80f,.78f,.73f),v(.50f,.43f,.34f),ss(.45f,.75f,g)),.92f);r.rug=.42f+.3f*g;break;}
  case M_ANT:{float g=fbm(mul(o,7),3);r.cor=mul(v(.66f,.40f,.17f),.7f+.6f*g);r.metal=.25f;r.rug=.42f+.2f*g;r.emis=z0;break;}
  case M_PRETO:r=mt_material(MT_BORRACHA,o);break;
  case M_LENTE:r.cor=v(.015f,.018f,.03f);r.rug=.05f;r.metal=0;r.emis=mul(v(.10f,.16f,.35f),p2(cl(-dot(*n,d),0,1))*.25f);break;
  case M_TAMPA:r=mt_material(MT_ALUMINIO,h);r.cor=v(.86f,.84f,.80f);r.rug=.30f;break;
  case M_CORES:{int k=(int)floorf((ry(sub(o,v(-.52f,.285f,-.80f)),.55f).x+.16f)/.064f);if(fX==4)k=(int)floorf((h.x+h.y)*17);static const V Cc[5]={{.70f,.10f,.07f},{.10f,.42f,.16f},{.08f,.16f,.55f},{.75f,.74f,.70f},{.12f,.12f,.12f}};r.cor=Cc[((k%5)+5)%5];r.rug=.45f;r.metal=0;r.emis=z0;break;}
  case M_PANO:{V q=sub(h,CP_);float a=atan2f(q.z,q.x)*20/(2*M_PI);int k=(int)floorf(a);float tr=cl(-dot(*n,SUN),0,1);r.cor=(k&1)?v(.86f,.80f,.68f):v(.80f,.36f,.10f);r.rug=.85f;r.metal=0;r.emis=mul(had(r.cor,SUNC),.38f*(dot(*n,d)>0?1:.4f)*(.35f+tr));break;}
  case M_FIO:r.cor=fX==4?v(.5f,.12f,.06f):v(.62f,.56f,.46f);r.rug=.7f;r.metal=0;r.emis=z0;break;
  case M_CHUMBO:{V q=sub(h,CC);float liq=ss(.11f,.03f,h.y-alt(h.x,h.z,0)-.02f)*ss(.0f,.25f,ME)+.75f*ss(.25f,.8f,ME);liq=cl(liq,0,1);r.cor=v(.86f,.90f,.96f);r.metal=2;r.rug=mx(.40f,.07f,liq);r.emis=z0;float g=fbm(mul(q,14),3);r.cor=mul(r.cor,mx(.45f+.5f*g,.96f,liq));if(liq<.6f)*n=mt_relevo(MT_ROCHA,q,*n,.005f*(1-liq),.0015f);{V w=v(noise(v(h.x*7+TS*.3f,h.y*7,h.z*7))-.5f,0,noise(v(h.x*7,h.y*7+4,h.z*7-TS*.4f))-.5f);*n=norm(mad(*n,w,.22f*liq));}break;}
  case M_FORNO:{r=mt_material(MT_TINTA,h);r.cor=v(.30f,.045f,.035f);r.rug=.22f;r.metal=.0f;break;}
  case M_VIDRO:{V O=ry(sub(h,CC),.32f),D=ry(d,.32f);O.y+=.05f;r.cor=v(.02f,.02f,.02f);r.rug=.08f;r.metal=0;V c=v(.10f,.035f,.012f);float bt=1e9f; // dentro do forno: resistências acesas, grade e pizza
    float tz=(.26f-O.z)/fmaxf(D.z,.02f);V q=mad(O,D,tz);float ed=ss(.27f,.20f,fabsf(q.x))*ss(.20f,.12f,fabsf(q.y));c=mul(v(1.5f,.52f,.13f),.25f+.45f*ed+.25f*ss(-.2f,-.05f,-q.y));bt=tz;
    for(int s=-1;s<=1;s+=2){float ty=(s*.155f-O.y)/D.y;if(ty>0&&ty<bt){V w=mad(O,D,ty);if(fabsf(w.x)<.25f&&w.z<.24f&&w.z>-.28f){float k=fabsf(w.z*11-floorf(w.z*11)-.5f);float on=ss(.20f,.08f,k);c=add(mul(c,.55f),mul(v(4.2f,1.15f,.16f),on*(.85f+.10f*sinf(TS*5))));}}}
    float ty=(-.035f-O.y)/D.y;if(D.y<0&&ty>0&&ty<bt){V w=mad(O,D,ty);float R0=hypotf(w.x,(w.z+.02f));if(R0<.185f){float g=noise(v(w.x*30,1,w.z*30)),pe=0;for(int k=0;k<7;k++){float X=.11f*cosf(k*.9f+.3f),Z=.11f*sinf(k*.9f+.3f);if(k==6)X=Z=0;pe=fmaxf(pe,ss(.032f,.026f,hypotf(w.x-X,w.z+.02f-Z)));}c=R0>.160f?mul(v(.95f,.50f,.18f),.7f+.5f*g):mixv(mul(v(1.55f,.92f,.26f),.75f+.45f*g),v(.95f,.10f,.04f),pe);}else if(fabsf(w.x)<.26f&&w.z<.26f&&fabsf(w.x*22-floorf(w.x*22)-.5f)<.07f)c=v(.55f,.32f,.16f);}
    r.emis=mul(c,.85f);break;}
  case M_TAMBOR:{V q=ry(sub(h,CC),.4f);float g=fbm(mul(q,5),4),fe=ss(.56f,.70f,g+.10f*noise(mul(q,30)));r.cor=mixv(v(.045f,.20f,.46f),v(.30f,.12f,.045f),fe);if(fabsf(fabsf(q.y)-.44f)<.03f)r.cor=mul(r.cor,.6f);r.metal=.15f;r.rug=mx(.28f,.8f,fe);r.emis=z0;*n=mt_relevo(MT_TINTA,q,*n,.008f,e);break;}
  case M_TITA:r=mt_material(MT_ALUMINIO,h);r.cor=v(.66f,.67f,.70f);if(h.z>.005f&&len(h)>.98f)r.cor=v(.5f,.46f,.40f);break;
  case M_ISOL:{float d2,id,c=mt_celula(mul(h,17),&d2,&id);float w=ss(.02f,.16f,d2-c);r.cor=mul(mixv(v(.36f,.20f,.08f),v(.95f,.68f,.32f),w),.75f+.4f*id);r.rug=.9f;r.metal=0;float ca=ss(.72f,1.0f,len(h));r.emis=mul(v(1.6f,.34f,.05f),ca*ca*.55f*(.6f+.4f*w));break;}
  case M_SAL:{float g=fbm(add(mul(h,11),v(0,-TS*.25f*ME,0)),4);r.cor=mixv(v(.90f,.94f,.98f),v(.45f,.80f,.98f),ME*.8f);r.rug=mx(.55f,.06f,ME);r.metal=0;r.emis=mul(v(.10f,.42f,.62f),(.15f+.75f*ME)*(.5f+.9f*g));*n=mt_relevo(MT_GELO,h,*n,.010f*(1-ME),.002f);break;}
  case M_CAIXA:r=mt_material(MT_TINTA,mul(h,1.4f));r.cor=fX==4?mul(v(.12f,.30f,.20f),.7f+.6f*(noise(v(floorf(h.x*46),floorf(h.y*46),2)))):v(.55f,.50f,.42f);break;
  case M_MESA:{float g=fbm(v(h.x*1.2f,h.z*14,2),4);r.cor=mul(mixv(v(.10f,.055f,.030f),v(.22f,.125f,.065f),g),.9f);r.rug=.30f+.25f*g;r.metal=0;r.emis=z0;break;}
  case M_MONITOR:r=mt_material(MT_TINTA,h);r.cor=mul(v(.30f,.33f,.31f),.8f+.4f*fbm(mul(h,6),3));r.rug=.5f;break;
  case M_LUZ:r.cor=v(.1f,.1f,.1f);r.emis=h.x>1?mul(v(.2f,2.2f,.6f),sinf(TS*7+h.x*40)>0?1:.2f):v(2.6f,.5f,.1f);break;
  case M_TELA:{float u=1-(h.x+.10f+.56f)/1.12f,w=(h.y-.06f+.42f)/.84f;r.cor=v(.01f,.012f,.012f);r.rug=.07f;r.metal=0;V c=z0;if(FOTO&&u>0&&u<1&&w>0&&w<1){float X=u*(TW-1.001f),Y=(1-w)*(TH-1.001f);int i=X,j=Y;X-=i;Y-=j;for(int k=0;k<3;k++)((float*)&c)[k]=L(L(FOTO[(j*TW+i)*3+k],FOTO[(j*TW+i+1)*3+k],X),L(FOTO[((j+1)*TW+i)*3+k],FOTO[((j+1)*TW+i+1)*3+k],X),Y);
     float q=u-SCAN;c=mul(c,1.10f*(.90f+.10f*sinf(h.y*620)));if(q>0){float ru=h01((int)(u*150),(int)(w*110),(int)(TS*15));c=mul(v(.05f,.09f,.075f),.35f+.9f*ru);}c=add(c,mul(v(1.6f,2.2f,1.7f),expf(-p2(q/.0045f))));c=mul(c,ss(0,.02f,u)*ss(1,.98f,u)*ss(0,.025f,w)*ss(1,.975f,w));}r.emis=c;break;}
  case M_AZUL:{int pa=n->z<-.5f?1:fabsf(n->x)>.5f?2:0;float a=pa==2?h.z:h.x,b=pa?h.y:h.z;float x=a/.30f,y=b/.30f;int I=(int)floorf(x),J=(int)floorf(y);x-=I;y-=J;float g=fminf(fminf(x,1-x),fminf(y,1-y)),ri=ss(.018f+t*.0012f,.045f+t*.0012f,g);r.cor=mixv(v(.55f,.66f,.68f),mul(v(.12f,.55f,.72f),.85f+.3f*h01(I,J,3)),ri);if(pa==1&&(J==8||J==9))r.cor=mixv(v(.55f,.66f,.68f),mul(v(.03f,.16f,.45f),.85f+.3f*h01(I,J,3)),ri);r.rug=.25f;r.metal=0;float ca=mt_causticas(a*.8f+h.y*.2f,b*.8f,TS*1.3f);r.emis=mul(r.cor,ca*(pa?.28f:.55f));break;}
  case M_BROCA:r=mt_material(MT_ALUMINIO,sub(h,CC));r.cor=v(.74f,.72f,.70f);r.rug=.20f;break;
  case M_CAPS:{V q=rz(ry(sub(h,CC),GIRO),.5f);float g=fbm(mul(q,4),4);r.cor=q.y>.22f?mul(v(.78f,.74f,.66f),.7f+.5f*g):mul(v(.34f,.22f,.13f),.6f+.8f*g);r.rug=.6f+.2f*g;r.metal=0;r.emis=z0;*n=mt_relevo(MT_TINTA,q,*n,.012f,.003f);break;}
 }return r;}
// ---------- nuvens com volume
static float RR,AL2;static V CT;
static float dens(V q){switch(NT){
 case 1:{V w=v(q.x*.115f,q.y*.14f,q.z*.115f);float f=fbm(w,5),b=noise(v(q.x*.040f,2,q.z*.040f));float thr=.455f+.024f*(q.y+3)-.34f*(b-.5f);float li=ss(3.0f,8.5f,hypotf(q.x-P.x,(q.y-P.y)*1.15f));return cl((f-thr)*9,0,1)*.80f*li;}
 case 2:{float g=0;if(q.y<-3){float f=fbm(v(q.x*.10f+TS*.05f,q.y*.13f,q.z*.10f),5);g=cl((f-.34f+.055f*(-5.5f-q.y))*5,0,1)*.6f;}else if(q.y>10){float f=fbm(v(q.x*.07f,q.y*.12f,q.z*.07f+TS*.04f),5);g=cl((f-.42f+.045f*(q.y-15))*5,0,1)*.45f;}return g;}
 case 3:{V o=sub(q,CT);float rho=sqrtf(o.x*o.x+o.z*o.z),a=(rho-RR)/(.22f+.34f*RR*.6f),y=(o.y-.10f-.10f*AL2)/(.16f+.30f*AL2);float e=1-a*a-y*y;if(e<0)return 0;float f=fbm(add(mul(o,2.1f),v(0,-TS*.7f,0)),5);return cl((f-.40f+.22f*e)*4,0,1)*NK*e;}
 case 4:{V o=sub(q,CT);o.x*=.62f;float e=1-dot(o,o)/(RR*RR);if(e<0)return 0;float f=fbm(v(q.x*2.2f-TS*.9f,q.y*2.6f,q.z*2.2f),5);return cl((f-.36f+.25f*e)*4,0,1)*NK*e;}
 case 5:{if(fabsf(q.y-7.3f)>1.3f)return 0;float f=fbm(v(q.x*.55f+TS*.12f,q.y*.8f,q.z*.55f),5);return cl((f-.36f-.20f*p2((q.y-7.3f)/1.2f))*5,0,1)*1.5f;}
 case 6:{float f=fbm(v(q.x*.30f,q.y*.16f-TS*.95f,q.z*.30f),4);return cl((f-.50f)*4,0,1)*NK;}
 }return 0;}
static V nuvem(V p,V d,float t0,float t1,int n,float jit,float*T){V c=z0;float tr=1,s=(t1-t0)/n;if(s<=0){*T=1;return c;}float ls=NT==1||NT==2?2.2f:NT==5?.45f:.16f;
 for(int i=0;i<n&&tr>.02f;i++){float t=t0+(i+jit)*s;V q=mad(p,d,t);float a=dens(q);if(a<.002f)continue;float b=dens(mad(q,SUN,ls));float k=cl(.62f+(a-b)*(NT==1?1.6f:NT==2?1.9f:1.4f)-b*(NT==1?.95f:.45f),0,1);V L_=mixv(NSOM,NLUZ,k);float f=NT==1||NT==2?1-expf(-t*FOGK):0;L_=mixv(L_,ceu(v(d.x,fmaxf(d.y,.03f),d.z)),f);float e=expf(-a*s);c=mad(c,L_,tr*(1-e));tr*=e;}*T=tr;return c;}
// ---------- Vênus vista do espaço (nuvens em faixas curvas, como nas fotos em ultravioleta)
static V PLC;static float PLR;
static V venus(V p,V d,float*tt){float t=esfera(p,d,PLC,PLR,0);if(t<0){*tt=1e4f;V c=mul(stars(d,1),.9f);V o=sub(p,PLC);float b=-dot(o,d);if(b>0){V q=mad(o,d,b);float h=(len(q)/PLR-1)/.012f;c=add(c,mul(v(.95f,.78f,.50f),.55f*expf(-h)*ss(-.35f,.45f,dot(norm(q),SUN))));}return c;}
 *tt=t;V n=mul(sub(mad(p,d,t),PLC),1/PLR),q=rz(ry(n,GIRO*.12f+S_*.02f),.10f);float la=fabsf(q.y);V w=ry(q,1.5f*la+.9f*la*la);float tu=fbm(mul(w,5),4)-.5f;float f=fbm(v(w.x*2.1f+tu*.5f,w.y*8.5f+tu*1.5f,w.z*2.1f),5),g=fbm(v(w.x*6+tu,w.y*19+tu*3,w.z*6),4);float fi=PLR>2?fbm(v(w.x*22+tu*3,w.y*70+tu*9,w.z*22),5):.5f,fj=PLR>2?fbm(v(w.x*80,w.y*190+tu*20,w.z*80),4):.5f;float k=ss(.30f,.70f,PLR>2?f*.25f+fi*.50f+fj*.25f:f*.72f+g*.28f);V c=mixv(v(.40f,.22f,.085f),v(.95f,.78f,.52f),k);c=mixv(c,v(1.02f,.95f,.80f),ss(.72f,.95f,la)*.7f);
 float mu=dot(n,SUN),nv=cl(-dot(n,d),0,1);float l=ss(-.10f,.35f,mu)*powf(cl(mu*.9f+.1f,0,1),.75f);V o=mul(had(c,SUNC),.60f*l);o=add(o,mul(v(1.0f,.82f,.55f),.22f*powf(1-nv,3)*ss(-.2f,.4f,mu)));return add(o,mul(v(.010f,.009f,.012f),nv));}
// ---------- caixas com 1 e 50 bolinhas: quanto ar cabe no mesmo espaço
static const float CXY[2]={.66f,-.56f};static V BP[51];static int NB;
static void poe_bolas(void){NB=0;BP[NB++]=v(0,CXY[0]-.40f+.72f*(1-ss(.0f,.55f,TS-.10f)),0);for(int k=0;k<50;k++){int i=k%5,j=(k/10),l=(k/5)%2;float T0=.55f+j*.26f+.20f*h01(k,1,3),u=TS-T0;if(u<0)continue;float y0=CXY[1]+.55f,y1=CXY[1]-.40f+j*.196f,f=y0-4.2f*u*u*.6f;if(f<y1){float w=u-sqrtf((y0-y1)/(4.2f*.6f));f=y1+.05f*fabsf(sinf(w*11))*expf(-w*6);}BP[NB++]=v((i-2)*.196f+.012f*(h01(k,2,3)-.5f),f,(l-.5f)*.34f+.03f*(h01(k,3,3)-.5f));}}
static V bolas(V p,V d,float*tt,int nivel){float bt=1e9f;int bi=-1;for(int i=0;i<NB;i++){float t=esfera(p,d,BP[i],.090f,0);if(t>.001f&&t<bt){bt=t;bi=i;}}
 // chão de vidro escuro de cada caixa
 int pl=-1;for(int k=0;k<2;k++){float y=CXY[k]-.495f,t=(y-p.y)/d.y;if(d.y<0&&t>.001f&&t<bt){V h=mad(p,d,t);if(fabsf(h.x)<.5f&&fabsf(h.z)<.5f){bt=t;pl=k;}}}
 if(bi<0&&pl<0||bt>1e8f){*tt=1e4f;float y=d.y;return add(mixv(v(.012f,.016f,.034f),v(.045f,.030f,.040f),ss(.25f,-.35f,y)),mul(v(.030f,.030f,.055f),expf(-3*(d.x*d.x+d.y*d.y))));}*tt=bt;V h=mad(p,d,bt);
 if(pl>=0){float oc=1;for(int i=0;i<NB;i++){V q=sub(BP[i],h);if(q.y>0&&q.y<.5f){float r2=q.x*q.x+q.z*q.z;oc*=1-.75f*expf(-r2/.006f)*ss(.4f,.09f,q.y);}}V c=mul(pl?v(.16f,.075f,.03f):v(.04f,.085f,.15f),oc);if(!nivel){float t2;V r=bolas(h,v(d.x,-d.y,d.z),&t2,1);if(t2<1e3f)c=add(c,mul(r,.35f*oc));}return c;}
 V n=mul(sub(h,BP[bi]),1/.090f);int az=bi==0;Mat m={az?v(.10f,.38f,.95f):v(1.0f,.36f,.06f),.18f,0,0,{0,0,0}};float oc=1;for(int i=0;i<NB;i++)if(i!=bi){V q=sub(BP[i],h);float r2=dot(q,q),c=dot(q,n)/sqrtf(r2);oc*=1-cl(c,0,1)*.0081f/r2*.9f;}V c=luz(m,h,n,d,1,oc);return add(c,mul(m.cor,.10f*powf(1-cl(-dot(n,d),0,1),2)));}
// ---------- fundo quando o raio não bate em nada
static V fundo(V p,V d,float*tt){*tt=1e4f;
 if(MODE==4||MODE==28){V c=venus(p,d,tt);return c;}
 if(ESTUDIO){float y=d.y;V c=mixv(v(.045f,.042f,.045f),v(.012f,.012f,.016f),ss(-.3f,.5f,y));if(MODE==3&&y<0){float t=-p.y/y;V h=mad(p,d,t);*tt=t;float r=hypotf(h.x,h.z);V g=mul(v(.13f,.12f,.125f),expf(-r*r*.055f));g=mul(g,mx(.25f,1,ss(.75f,1.35f,r)));c=add(g,mul(v(.010f,.010f,.013f),1));V rf=v(d.x,-d.y,d.z);int m;float s=marcha(h,rf,.03f,7,50,&m);if(s>0){V q=mad(h,rf,s),n=normal(q,.002f);Mat w=mater(m,q,&n,rf,s+t);c=add(c,mul(luz(w,q,n,rf,1,1),.10f+.25f*p2(p2(1+y))));}}return c;}
 if(MODE==10&&d.y<0){float t=(p.y+FUNDO)/-d.y;V h=mad(p,d,t);float a=fbm(v(h.x*.012f,2,h.z*.012f),6),b=mt_crista(v(h.x*.020f,5,h.z*.020f),4);V c=mixv(v(.035f,.012f,.004f),v(.62f,.25f,.060f),ss(.34f,.66f,a*.6f+b*.4f));return mixv(ceu(v(d.x,.02f,d.z)),c,expf(-t*FOGK)*ss(-.02f,-.25f,d.y));}
 if(MODE==11){float y=d.y;V c=mixv(mul(v(1.0f,.42f,.10f),.42f),mul(v(1.0f,.80f,.45f),.30f),ss(-.20f,.10f,y));return mixv(c,v(.030f,.035f,.060f),ss(.10f,.30f,y));}
 return ceu(d);}
static V cena(V p,V d,float*tt){if(MODE==8)return bolas(p,d,tt,0);if(MODE==28)return venus(p,d,tt);
 float TM=fT?90:fX==9?14:fCH?60:30,t0=.05f;int m,N_=fT?130:110;
 float ta=1e9f;if(MODE==26&&d.y<0){ta=(p.y-CC.y)/-d.y;}
 if(fT&&!fN&&!fX&&p.y>.9f&&d.y<0)t0=(p.y-.75f)/-d.y; if(t0>TM)t0=TM;
 float t=marcha(p,d,t0,fminf(TM,ta+.01f),N_,&m);
 if(ta<1e8f&&(t<0||t>ta-.02f)){ // mar antigo
  V h=mad(p,d,ta);float fo=ss(70,3,ta);V n=mt_ondas(h.x*.7f,h.z*.7f,TS*1.5f,.16f*fo+.02f);float c=cl(-dot(n,d),0,1),fr=mt_fresnel_agua(c,1.33f);V r=mad(d,n,-2*dot(d,n));r.y=fabsf(r.y);V rc=ceu(norm(r));V rd;V ab=v(.02f,.16f,.24f);if(ta<26&&mt_refrata(d,n,.75f,&rd)){float s=.02f,H0=0;for(int i=0;i<14;i++){V q=mad(h,rd,s);H0=q.y-alt(q.x,q.z,0);if(H0<.004f)break;s+=H0*.8f;}V q=mad(h,rd,s);float mk;alt(q.x,q.z,&mk);V fc=mul(mixv(v(.24f,.20f,.15f),v(.46f,.40f,.32f),mk*fbm(mul(q,5),3)*1.4f),1.2f+.8f*mt_causticas(q.x,q.z,TS));ab=add(had(fc,mt_absorve(v(3.2f,.85f,.60f),s*1.6f)),had(ab,sub(v(1,1,1),mt_absorve(v(2,1.2f,1),s))));}
  V o=mixv(ab,rc,fr);float s=cl(dot(norm(r),SUN),0,1);o=add(o,mul(SUNC,.8f*powf(s,320)));*tt=ta;return mixv(ceu(v(d.x,.02f,d.z)),o,expf(-ta*.016f));}
 if(fX==9){float ts=(PSUP-p.y)/d.y;if(d.y>0&&(t<0||ts<t)){*tt=ts;V h=mad(p,d,ts);V n=mt_ondas(h.x*1.1f,h.z*1.1f,TS*1.6f,.30f);float k=ss(.45f,.86f,d.y+.35f*n.x+.25f*n.z);V c=mixv(v(.05f,.32f,.42f),v(1.7f,2.1f,2.2f),k);return mixv(FOGC,c,expf(-ts*.10f));}}
 if(t<0){V c=fundo(p,d,tt);
  if(MODE==4&&*tt>30){}
  return c;}
 *tt=t;V h=mad(p,d,t),n;float ep=fmaxf(.0012f,t*.0009f);if(m==M_CHAO){float e=fmaxf(.022f,t*.0014f);n=norm(v(-(alt(h.x+e,h.z,0)-alt(h.x-e,h.z,0))/(2*e),1,-(alt(h.x,h.z+e,0)-alt(h.x,h.z-e,0))/(2*e)));}else n=normal(h,ep);V ng=n;
 Mat mt=mater(m,h,&n,d,t);float oc=m==M_AZUL?1:oclusao(h,ng,m==M_CHAO?1.0f:.55f);float sh=SOMB&&t<30?sombra(mad(h,ng,.012f),SUN,3.2f,2.6f,SOMB):1;if(m==M_AZUL&&h.y<.02f&&fN){float r=hypotf(h.x-OP.x,h.z-OP.z);oc=mx(.45f,1,ss(.5f,1.5f,r));}
 V c=luz(mt,h,n,d,sh,oc);
 if(fX==9){c=mixv(FOGC,had(c,mt_absorve(v(.17f,.030f,.020f),t+.5f*(PSUP-h.y))),expf(-t*.075f));if(m!=M_AZUL&&n.y>0)c=add(c,mul(mt.cor,mt_causticas(h.x,h.z,TS*1.3f)*n.y*.7f));return c;}
 if(FOGK>0){V f=ceu(v(d.x,fmaxf(d.y,.02f),d.z));c=mixv(f,c,expf(-t*FOGK));}
 return c;}
static void flocos(float*im,const float*z,int W,int H,int N,float B9,V vel,float tam,V cor,int tipo,int sem){float g=1/px,K=W/1080.f;for(int i=0;i<N;i++){V q=v(h01(i,1,sem)*B9+vel.x*TS+.12f*sinf(TS*.9f+i)-P.x,h01(i,2,sem)*B9+vel.y*TS*(.7f+.6f*h01(i,7,sem))-P.y,h01(i,3,sem)*B9+vel.z*TS+.12f*cosf(TS*.7f+i*2)-P.z);q.x-=B9*floorf(q.x/B9)+B9/2;q.y-=B9*floorf(q.y/B9)+B9/2;q.z-=B9*floorf(q.z/B9)+B9/2;float ww=dot(q,F);if(ww<.22f)continue;float x=W*.5f+dot(q,R)/ww*g,y=H*.5f-dot(q,U)/ww*g;int xi=x,yi=y;if(xi<-40||yi<-40||xi>=W+40||yi>=H+40)continue;int xc=cl(xi,0,W-1),yc=cl(yi,0,H-1);if(z[yc*W+xc]<ww)continue;V wp=add(P,q);
   V L_=mul(CIMA,1.4f);for(int k=0;k<NLP;k++){V l=sub(LP[k].p,wp);float r2=dot(l,l);l=mul(l,1/sqrtf(r2+1e-9f));float cn=LP[k].cone<=-1?1:ss(LP[k].cone,mx(LP[k].cone,1,.35f),-dot(l,LP[k].dir));L_=mad(L_,LP[k].cor,cn*.16f/(r2+.10f));}
   float r=tam*(.45f+.9f*h01(i,4,sem))/ww*g,fd=ss(B9*.5f,B9*.3f,ww);V c=had(had(L_,cor),mul(v(1,1,1),fd));float mxc=fmaxf(c.x,fmaxf(c.y,c.z));if(mxc>2.6f)c=mul(c,2.6f/mxc);
   if(tipo==1&&r>3.2f*K){r=fminf(r,46*K);float a0=6.283f*h01(i,5,sem)+TS*(h01(i,6,sem)-.5f)*2,ach=.35f+.65f*fabsf(sinf(TS*(.6f+h01(i,8,sem))+i)),bl=.55f+.05f*r;for(int b=0;b<6;b++){float a=a0+b*1.0472f,cx=cosf(a),sy=sinf(a)*ach;linha(im,W,H,x,y,x+r*cx,y+r*sy,bl,mul(c,.8f));if(r>7*K)for(int s=-1;s<=1;s+=2){float a2=a+s*1.0472f*.95f;float ox=x+r*.55f*cx,oy=y+r*.55f*sy;linha(im,W,H,ox,oy,ox+r*.34f*cosf(a2),oy+r*.34f*sinf(a2)*ach,bl*.85f,mul(c,.6f));}}}
   else if(tipo==2&&r>2.5f*K){for(int j=0;j<18;j++){float a=j*.349f,a2=(j+1)*.349f;linha(im,W,H,x+r*cosf(a),y+r*sinf(a),x+r*cosf(a2),y+r*sinf(a2),.8f*K+.2f,mul(c,.35f+.5f*fmaxf(0,-sinf(a))));}ponto(im,W,H,x-r*.35f,y-r*.4f,1.3f*K+.3f,c);}
   else ponto(im,W,H,x,y,cl(r*.6f,.85f*K,5*K),mul(c,cl(r/(1.2f*K),.15f,1)*.8f));}}
typedef struct{int id;V p;}Rot;static Rot RT[8];static int NRT;static void rotu(int id,V p){RT[NRT++]=(Rot){id,p};}
// ---------- monta o plano: luz, objetos e câmera
static void orbita(V al,float dist,float el,float az,float ro){el*=M_PI/180;az*=M_PI/180;AL_=al;olhar(add(al,v(dist*sinf(az)*cosf(el),dist*sinf(el),-dist*cosf(az)*cosf(el))),al,ro*M_PI/180,zz);}
static void luz_venus(void){SUN=norm(v(-.42f,.80f,-.42f));SUNC=v(1.22f,.71f,.34f);CIMA=v(.40f,.225f,.105f);BAIXO=v(.075f,.036f,.016f);HOR=v(.60f,.262f,.066f);ZEN=v(.30f,.105f,.022f);FOGK=.026f;CG=MT_COR_QUENTE;CG.expo=.98f;CG.satura=1.04f;CG.contraste=1.15f;SOMB=14;}
static void estudio(void){ESTUDIO=1;SUN=norm(v(-.5f,.7f,-.5f));SUNC=v(.10f,.10f,.11f);CIMA=v(.10f,.11f,.14f);BAIXO=v(.035f,.030f,.030f);FOGK=0;CG=MT_COR_NEUTRA;SOMB=0;}
static float quica(float u){return u;}
static void ajusta(float e){(void)quica;ESTUDIO=0;fT=fN=fX=fCH=NT=NPN=NLP=SOMB=NRT=0;FOGK=0;FOC=0;ABE=0;OP=z0;OA=TX=TZ=0;CAPA=0;BRA=1.25f;ME=0;GIRO=0;CC=z0;VT0=.3f;VT1=30;NP_=40;NK=1;luz_venus();
 V al=v(0,1.15f,0);
 switch(MODE){
 case 1:{fT=1;fN=1;fX=1;CC=v(1.2f,alt(1.2f,-6.5f,0),-6.5f);ME=ss(-.4f,DUR+.5f,TS);al=add(CC,v(-.10f*e,.13f+.20f*e,0));orbita(al,A,B_,C_,D_);PN[NPN++]=mt_painel(v(CC.x-1.6f,1.9f,CC.z-1.2f),CC,.8f,.8f,v(1.6f,2.0f,2.6f));PN[NPN++]=mt_painel(v(CC.x+1.8f,1.1f,CC.z+1.2f),CC,.35f,.9f,v(3.4f,1.5f,.5f));FOC=A;ABE=13;break;}
 case 2:{fT=1;fN=1;CAPA=1;al=v(0,1.05f,0);orbita(al,A,B_,C_,D_);FOGK=.024f;NT=4;CT=v(-2.2f+TS*.5f,.15f,-1.6f);RR=1.1f;NK=.35f;NLUZ=v(.62f,.32f,.13f);NSOM=v(.28f,.12f,.04f);VT1=14;break;}
 case 3:estudio();fN=1;OA=.4f;al=v(0,1.18f,0);orbita(al,A,B_,C_,D_);PN[NPN++]=mt_painel(v(-3.0f,3.0f,-2.6f),v(0,1,0),1.5f,1.1f,v(4.2f,3.9f,3.5f));PN[NPN++]=mt_painel(v(3.4f,1.9f,1.6f),v(0,1,0),1.7f,.40f,v(2.2f,3.8f,6.2f));PN[NPN++]=mt_painel(v(.2f,4.6f,.6f),v(0,1,0),1.2f,1.2f,v(1.2f,1.1f,1.0f));break;
 case 4:{estudio();fX=8;SUN=norm(v(-.75f,.45f,-.35f));SUNC=v(1.75f,1.6f,1.42f);CIMA=v(.03f,.03f,.04f);BAIXO=v(.24f,.18f,.10f);GIRO=.5f+TS*.10f;PLC=v(3.f,-40.f,34.f);PLR=44.f;al=v(.25f*(1-e),-.25f,0);orbita(al,A,B_,C_,D_);break;}
 case 5:{NT=1;SUN=norm(v(.45f,.42f,.75f));SUNC=v(1.5f,1.1f,.60f);HOR=v(.66f,.40f,.17f);ZEN=v(.16f,.17f,.21f);NLUZ=v(1.08f,.64f,.25f);NSOM=v(.13f,.048f,.014f);FOGK=.0065f;VT0=1.f;VT1=95;NP_=78;CG.satura=1.10f;V c=v(6+3*sinf(TS*.5f),B_,-30+TS*A);P=c;olhar(c,add(c,v(C_,D_,10)),E_*M_PI/180,zz);fX=8;CIMA=v(.30f,.24f,.15f);BAIXO=v(.22f,.13f,.05f);CC=add(c,add(mul(F,mx(8.5f,13,e)),add(mul(R,1.1f*sinf(TS*.9f+.5f)),mul(U,.75f+.4f*sinf(TS*1.3f)))));GIRO=.6f+.12f*sinf(TS);break;}
 case 6:case 7:{NT=2;fN=1;fCH=1;SUN=norm(v(-.62f,.50f,-.45f));SUNC=v(1.55f,1.12f,.66f);CIMA=v(.34f,.31f,.27f);BAIXO=v(.30f,.19f,.085f);HOR=v(.66f,.38f,.145f);ZEN=v(.15f,.13f,.13f);NLUZ=v(.94f,.60f,.26f);NSOM=v(.22f,.115f,.04f);FOGK=.010f;VT0=2;VT1=100;NP_=64;CR_=2.5f;float sw=.07f*sinf(TS*1.1f+.6f);OP=v(0,0,0);TX=sw*.6f;TZ=.06f*cosf(TS*.9f);CTX=sw*.5f;CTZ=TZ*.7f;OA=TS*.15f;{V tp=ry(rx(rz(v(0,2.44f,0),-TZ),-TX),-OA),l=rx(rz(v(0,2.95f*CR_,0),-CTZ),-CTX);CP_=add(tp,l);}al=v(0,4.6f,0);
   if(MODE==7){float u=fmaxf(TS-E_,0);OP.y=-1.6f*u*u;CP_.y+=1.9f*u+.8f*u*u;CP_.x+=.5f*u*u;CTX+=.30f*ss(0,1.2f,u);TX+=.10f*u;al=v(0,mx(3.9f,.8f+OP.y*.72f,ss(0,1.1f,u)),0);}FOGK=.008f;SOMB=10;orbita(al,A,B_,C_,D_);break;}
 case 8:estudio();SUN=norm(v(-.45f,.75f,-.55f));SUNC=v(1.6f,1.5f,1.45f);CIMA=v(.26f,.28f,.33f);BAIXO=v(.10f,.07f,.05f);poe_bolas();orbita(v(0,.02f,0),A,B_,C_,D_);PN[NPN++]=mt_painel(v(2.6f,1.2f,1.4f),z0,1.3f,.5f,v(1.6f,2.4f,3.4f));rotu(0,v(-.5f,CXY[0]+.5f,-.5f));rotu(1,v(-.5f,CXY[1]+.5f,-.5f));break;
 case 9:{fX=9;fN=1;SUN=norm(v(-.20f,.95f,-.25f));SUNC=v(1.25f,1.45f,1.45f);CIMA=v(.30f,.52f,.58f);BAIXO=v(.07f,.20f,.25f);HOR=v(.2f,.6f,.7f);ZEN=v(.9f,1.4f,1.5f);FOGC=v(.012f,.15f,.23f);OP=v(0,2.15f-.38f*TS,.6f);TZ=.10f*sinf(TS*1.2f);TX=.06f*cosf(TS*.9f);al=v(0,1.95f-.17f*TS,.4f);SOMB=0;CG=MT_COR_NEUTRA;CG.satura=1.08f;orbita(al,A,B_,C_,D_);break;}
 case 10:{fN=1;float k=ss(.0f,.70f,PROG);HOR=mixv(v(.62f,.50f,.30f),v(.62f,.24f,.050f),k);ZEN=mixv(v(.45f,.38f,.25f),v(.32f,.10f,.018f),k);SUNC=mixv(v(1.3f,1.1f,.80f),v(1.1f,.52f,.18f),k);CIMA=mixv(v(.45f,.39f,.28f),v(.50f,.24f,.08f),k);BAIXO=mixv(v(.26f,.20f,.12f),v(.20f,.07f,.018f),k);FUNDO=mx(150,34,powf(PROG,.85f));FOGK=mx(.016f,.0042f,k);NT=6;NLUZ=mul(HOR,1.12f);NSOM=mul(HOR,.72f);NK=mx(.16f,.035f,k);VT0=1;VT1=22;NP_=26;TX=.10f*sinf(TS*1.5f);TZ=.08f*cosf(TS*1.2f);OA=TS*.22f;al=v(0,.9f,0);orbita(al,A,B_,C_,D_);{float f=FOGK;FOGK=0.0f;FOGK=f;}break;}
 case 11:{fT=1;NT=5;SUN=norm(v(0,1,-.12f));CIMA=v(.80f,.42f,.14f);SUNC=v(1.1f,.55f,.18f);NLUZ=v(.80f,.62f,.38f);NSOM=v(.20f,.11f,.05f);VT0=3;VT1=34;NP_=60;HOR=v(.42f,.18f,.045f);ZEN=HOR;FOGK=.045f;al=v(0,4.6f,0);SOMB=0;orbita(al,A,B_,C_,D_);break;}
 case 12:{fT=1;fN=1;CAPA=0;float q=TS-E_;OP.y=q<0?-7.5f*q:.10f*expf(-q*5)*fabsf(sinf(q*9));TX=q<0?.05f:.05f*expf(-q*4)*cosf(q*12);TZ=q<0?-.03f:-.03f*expf(-q*4)*cosf(q*10);if(q>-.05f){float u=fmaxf(q,0);NT=3;CT=z0;RR=1.0f+2.6f*(1-expf(-u*1.1f));AL2=ss(0,.9f,u);NK=5.5f*expf(-u*.42f)*ss(-.05f,.12f,q);NLUZ=v(.74f,.38f,.16f);NSOM=v(.24f,.10f,.035f);VT1=12;NP_=44;}al=v(0,1.0f+.32f*cl(OP.y,0,3.4f),0);float tr=q>0?.035f*expf(-q*4):0;orbita(add(al,v(tr*sinf(TS*70),tr*cosf(TS*83),0)),A,B_,C_,D_);break;}
 case 13:{fT=1;fN=1;fX=2;CAPA=1;CC=v(1.05f,.46f,-3.1f);CC.y=alt(1.05f,-3.1f,0)+.43f;OP=v(-.9f,0,1.9f);al=add(CC,v(-.05f,.12f,0));LP[NLP++]=(Lamp){add(CC,v(-.25f,-.36f,-.95f)),v(0,0,-1),-1,v(.40f,.14f,.035f)};PN[NPN++]=mt_painel(add(CC,v(-1.5f,1.3f,-1.4f)),CC,.7f,.7f,v(1.3f,1.2f,1.1f));orbita(al,A,B_,C_,D_);FOC=A;ABE=9;break;}
 case 14:{fT=1;fN=1;fX=3;CAPA=1;OP=v(1.9f,0,2.6f);CC=v(-.2f,0,-2.4f);float u=TS-E_;ME=u<0?.07f*ss(-.9f,0,u):fminf(1,.07f+.93f*(1-expf(-u*9)))+.0f;ME=ME-.05f*(u>0?expf(-u*7)*sinf(u*30):0);CC.y=alt(CC.x,CC.z,0)+.44f*(1-.18f*ME)+.01f;if(u>-.05f){NT=3;CT=v(CC.x,CC.y-.42f,CC.z);RR=.45f+1.2f*(1-expf(-fmaxf(u,0)*1.6f));AL2=.35f*ss(0,.8f,u);NK=1.6f*expf(-fmaxf(u,0)*.9f)*ss(-.05f,.1f,u);NLUZ=v(.74f,.38f,.16f);NSOM=v(.24f,.10f,.035f);VT1=8;}al=add(CC,v(0,.06f,0));float tr=u>0?.02f*expf(-u*5):0;PN[NPN++]=mt_painel(add(CC,v(-1.8f,1.2f,-1.2f)),CC,.7f,.9f,v(1.5f,1.6f,1.8f));orbita(add(al,v(tr*sinf(TS*80),tr*cosf(TS*70),0)),A,B_,C_,D_);FOC=A;ABE=8;break;}
 case 15:{fT=1;fN=1;CAPA=1;al=v(0,1.10f,-.1f);HOR=mul(HOR,.70f);ZEN=mul(ZEN,.6f);CIMA=mul(CIMA,.60f);SUNC=mul(SUNC,.55f);PN[NPN++]=mt_painel(v(2.1f,1.5f,.9f),v(0,1,0),1.1f,.3f,v(5.0f,1.7f,.40f));PN[NPN++]=mt_painel(v(-2.3f,1.9f,-.9f),v(0,1,0),.9f,.5f,v(1.2f,1.3f,1.6f));orbita(al,A,B_,C_,D_);break;}
 case 16:{estudio();fX=4;ME=ss(.6f,DUR-.3f,TS);al=v(0,.02f,0);PN[NPN++]=mt_painel(v(-2.4f,2.2f,-2.6f),z0,1.1f,1.1f,v(2.8f,2.7f,2.6f));PN[NPN++]=mt_painel(v(2.6f,.6f,-.8f),z0,1.4f,.35f,v(4.0f,1.5f,.35f));LP[NLP++]=(Lamp){v(0,.05f,-.35f),v(0,0,1),-1,v(.35f,.42f,.50f)};LP[NLP++]=(Lamp){v(0,-.05f,-.12f),v(0,0,1),-1,mul(v(.05f,.35f,.55f),ME)};orbita(al,A,B_,C_,D_);break;}
 case 17:{fT=1;fN=1;fX=5;CAPA=1;float u=fmaxf(TS-E_,0);V a=norm(v(0,-.24f,-.97f));CAPN=norm(add(a,v(.9f*sinf(u*4),1.1f*sinf(u*5.5f),0)));CAPQ=add(add(v(0,1.34f,-.50f),mul(a,.145f+1.0f*u)),v(.30f*u,.35f*u-1.9f*u*u,0));al=v(.0f,1.28f,-.55f);PN[NPN++]=mt_painel(v(-1.4f,2.0f,-1.9f),al,.5f,.5f,v(1.9f,1.9f,2.0f));orbita(al,A,B_,C_,D_);FOC=A;ABE=7;break;}
 case 18:{estudio();fX=6;CIMA=v(.055f,.06f,.075f);BAIXO=v(.02f,.018f,.016f);SCAN=cl(TS/(DUR-.35f),0,1)*1.03f;PN[NPN++]=mt_painel(v(-2.2f,1.5f,-1.6f),v(0,0,.3f),.6f,.6f,v(.9f,1.25f,1.9f));PN[NPN++]=mt_painel(v(2.4f,1.4f,.0f),v(0,0,.3f),.8f,.25f,v(2.4f,1.2f,.4f));LP[NLP++]=(Lamp){v(-.1f,.0f,-.55f),v(0,0,-1),-1,mul(v(.42f,.26f,.13f),.25f+.75f*SCAN)};al=v(.02f,-.02f,.1f);orbita(al,A,B_,C_,D_);break;}
 case 19:{fT=1;fN=1;CAPA=1;BRA=-.15f;FOGK=.024f;al=v(E_,.35f,F_);orbita(al,A,B_,C_,D_);break;}
 case 20:{fT=1;fN=1;CAPA=1;al=v(-.80f,.52f,-.36f);PN[NPN++]=mt_painel(v(-1.8f,1.3f,-1.5f),al,.4f,.5f,v(1.7f,1.6f,1.6f));NT=6;NK=.9f;NT=4;CT=v(-2.2f+TS*.42f,.42f,-.2f);RR=1.0f;NK=.55f;NLUZ=v(.70f,.36f,.15f);NSOM=v(.30f,.13f,.045f);VT1=6;orbita(al,A,B_,C_,D_);FOC=A;ABE=10;break;}
 case 21:{fT=1;FOGK=.034f;al=v(-.35f,.05f,-.35f);NT=4;CT=v(-2.0f+.42f*TS,.30f,.35f);RR=.80f;NK=2.0f;NLUZ=v(1.05f,.60f,.27f);NSOM=v(.34f,.15f,.055f);VT1=14;NP_=50;rotu(0,CT);rotu(1,v(-1.75f+1.40f*fminf(TS-.12f,3.3f),.10f,-.55f));orbita(al,A,B_,C_,D_);break;}
 case 22:{fT=1;fX=7;GIRO=TS*15;CC=v(-3.3f,0,-2.7f);float u=ss(.35f,DUR,TS);CC.y=alt(CC.x,CC.z,0)+.20f-.17f*u;al=v(CC.x,alt(CC.x,CC.z,0)+.16f,CC.z);PN[NPN++]=mt_painel(add(CC,v(-1.0f,.9f,-1.0f)),CC,.35f,.45f,v(2.2f,2.2f,2.3f));PN[NPN++]=mt_painel(add(CC,v(1.0f,.5f,.5f)),CC,.5f,.15f,v(3.2f,1.3f,.4f));orbita(al,A,B_,C_,D_);FOC=A;ABE=9;break;}
 case 23:case 24:{fT=2;fN=1;CAPA=1;HOR=v(.60f,.34f,.13f);ZEN=v(.30f,.155f,.055f);SUNC=v(1.0f,.68f,.38f);CIMA=v(.48f,.33f,.20f);V tp=v(0,alt(0,-1.64f,0)+.045f,-1.64f);OA=0;
   if(MODE==23){BRA=1.25f;al=v(0,1.1f,0);FOGK=.026f;orbita(al,A,B_,C_,D_);break;}
   fX=5;CAPN=norm(v(.05f,1,-.04f));CAPQ=v(tp.x,tp.y-.012f,tp.z);{float u=TS-E_,k=ss(-1.7f,0,u);float fim=-.075f;BRA=mx(1.15f,fim,k*k)+(u>0?.03f*expf(-u*5)*fabsf(sinf(u*14)):0);}al=v(0,.16f,-1.50f);PN[NPN++]=mt_painel(v(-1.2f,1.2f,-2.6f),tp,.4f,.4f,v(1.6f,1.6f,1.7f));orbita(al,A,B_,C_,D_);FOC=A;ABE=7;break;}
 case 25:{fT=1;fN=1;CAPA=1;HOR=mul(HOR,.66f);ZEN=mul(ZEN,.55f);CIMA=mul(CIMA,.60f);SUNC=mul(SUNC,.52f);ME=cl((TS-.15f)/(DUR-.9f),0,1);LP[NLP++]=(Lamp){v(0,.25f,-1.9f),v(0,1,0),-1,mul(v(.6f,.42f,.2f),ME)};al=v(0,.75f,0);orbita(al,A,B_,C_,D_);break;}
 case 26:{fT=1;CC=v(0,.25f,0);SUN=norm(v(.30f,.36f,.80f));SUNC=v(1.05f,.85f,.62f);CIMA=v(.18f,.25f,.36f);BAIXO=v(.09f,.09f,.09f);HOR=v(.34f,.48f,.66f);ZEN=v(.035f,.12f,.36f);FOGK=.012f;SOMB=0;CG=MT_COR_NEUTRA;CG.satura=1.1f;P=v(E_,A,F_);olhar(P,v(E_+C_,B_,F_+10),D_*M_PI/180,zz);break;}
 case 27:{fT=1;fN=1;CAPA=1;BRA=-.10f;FOGK=.026f;al=v(0,E_,F_);orbita(al,A,B_,C_,D_);NT=4;CT=v(-3.2f+.4f*TS,.18f,-2.6f);RR=1.3f;NK=.45f;NLUZ=v(.70f,.36f,.15f);NSOM=v(.30f,.13f,.045f);VT1=16;break;}
 case 28:{estudio();SUN=norm(v(E_,.25f,F_));SUNC=v(1.5f,1.38f,1.22f);PLC=z0;PLR=1;GIRO=TS*.9f+3;orbita(v(0,.16f,0),A,B_,C_,D_);break;}
 }}
static void foto(void){if(FOTO)return;FOTO=malloc(TW*TH*12);int M0=MODE;float a[8]={A,B_,C_,D_,E_,F_,TS,px};MODE=19;TS=1;A=2.6f;B_=20;C_=0;D_=-9;E_=0;F_=-3;px=2*tanf(27*M_PI/180)/TH;relevo(1);ajusta(.5f);fX=5;CAPN=norm(v(.1f,1,0));CAPQ=v(-.35f,alt(-.35f,-1.45f,0)+.03f,-1.45f);BRA=-.12f;P=v(.05f,1.45f,-.80f);olhar(P,v(.25f,.35f,-2.2f),.20f,zz);
 #pragma omp parallel for schedule(dynamic,4)
 for(int y=0;y<TH;y++)for(int x=0;x<TW;x++){V d=norm(add(F,add(mul(R,(x+.5f-TW*.5f)*px),mul(U,(TH*.5f-y-.5f)*px))));float t;V c=cena(P,d,&t);float*o=FOTO+(y*TW+x)*3;o[0]=fminf(c.x,3)*1.5f;o[1]=fminf(c.y,3)*1.5f;o[2]=fminf(c.z,3)*1.5f;}
 MODE=M0;A=a[0];B_=a[1];C_=a[2];D_=a[3];E_=a[4];F_=a[5];TS=a[6];px=a[7];}
static void raio(float*im,const float*z,int W,int H,V a,V b,float sg,V c,int n){for(int j=0;j<n;j++){V p=mixv(a,b,(j+.5f)/n);float x,y;if(!proj(p,W,H,&x,&y))continue;int xi=x,yi=y;if(xi<0||yi<0||xi>=W||yi>=H||z[yi*W+xi]<dot(sub(p,P),F))continue;ponto(im,W,H,x,y,sg,c);}}
int main(int ac,char**av){int W=atoi(av[1]),H=atoi(av[2]),f0=atoi(av[3]),f1=atoi(av[4]),stp=atoi(av[5]);int SO=ac>7;
 static Shot S[64];int ns=0;{FILE*g=fopen(av[6],"r");char ln[512];while(fgets(ln,512,g)){if(ln[0]=='#')continue;float*z=(float*)&S[ns];int k=0;char*tk=strtok(ln," \t\n");while(tk&&k<16){z[k++]=atof(tk);tk=strtok(0," \t\n");}if(k==16)ns++;}fclose(g);}
 size_t N=(size_t)W*H;float*im=malloc(N*12),*z=malloc(N*4),*im2=malloc(N*12);unsigned char*o=malloc(N*3);int w=W/2,h=H/2;float*vp=malloc((size_t)w*h*12),*vt=malloc((size_t)w*h*12),*tm=malloc((size_t)w*h*12);float K=W/1080.f;
 for(int fr=f0;fr<f1;fr+=stp){float s=fr/30.f;int k=0;while(k<ns-1&&s>=S[k+1].t0-1e-4f)k++;Q=&S[k];MODE=(int)Q->mode;DUR=Q->t1-Q->t0;TS=s-Q->t0;S_=s;PROG=cl(TS/DUR,0,1);float e=mx(PROG,PROG*PROG*(3-2*PROG),.5f);
  #define I_(a) mx(Q->a##0,Q->a##1,e)
  A=I_(a);B_=I_(b);C_=I_(c);D_=I_(d);E_=I_(e);F_=I_(f);px=2*tanf(Q->fov*.5f*M_PI/180)/H;relevo(MODE==23||MODE==24?2:1);if(MODE==18&&!SO)foto();ajusta(e);
  if(SO){for(int i=0;i<NRT;i++){float x,y;if(proj(RT[i].p,W,H,&x,&y))printf("%d %d %.1f %.1f\n",fr,RT[i].id,x,y);}continue;}
  #define RAIO(X,Y) norm(add(F,add(mul(R,((X)-W*.5f)*px),mul(U,(H*.5f-(Y))*px))))
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){V d=RAIO(x+.5f,y+.5f);float t;V c=cena(P,d,&t);int i=y*W+x;im[i*3]=c.x;im[i*3+1]=c.y;im[i*3+2]=c.z;z[i]=t*dot(d,F);}
  memcpy(im2,im,N*12);
  if(!getenv("RAPIDO")&&MODE!=5){ // bordas: mais amostras só onde a cor muda de repente
   #pragma omp parallel for schedule(dynamic,4)
   for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){int i=y*W+x;float a=0;int vz[4]={i-1,i+1,i-W,i+W};
    #define TM_(j) (im2[(j)*3]+im2[(j)*3+1])*.5f/(.6f+(im2[(j)*3]+im2[(j)*3+1])*.5f)
    for(int q=0;q<4;q++)a=fmaxf(a,fabsf(TM_(i)-TM_(vz[q])));
    if(a>.075f){float sx[3]={.2f,.85f,.6f},sy[3]={.8f,.6f,.12f};V m=v(fminf(im2[i*3],9),fminf(im2[i*3+1],9),fminf(im2[i*3+2],9));int nq=a>.16f?3:1;for(int q=0;q<nq;q++){float t;V c=cena(P,RAIO(x+(nq==1?.95f:sx[q]),y+(nq==1?.05f:sy[q])),&t);m=add(m,v(fminf(c.x,9),fminf(c.y,9),fminf(c.z,9)));}float f=1.f/(nq+1);im[i*3]=m.x*f;im[i*3+1]=m.y*f;im[i*3+2]=m.z*f;}}}
  if(NT){
   #pragma omp parallel for schedule(dynamic,4)
   for(int y=0;y<h;y++)for(int x=0;x<w;x++){int X=x*2+1,Y=y*2+1;V d=RAIO(X,Y);float t=z[Y*W+X]/dot(d,F),T;V c=nuvem(P,d,VT0,fminf(t,VT1),NP_,h01(x,y,fr),&T);int i=(y*w+x)*3;vp[i]=c.x;vp[i+1]=c.y;vp[i+2]=c.z;vt[i]=vt[i+1]=vt[i+2]=T;}
   mt_borra(vp,tm,w,h,K*2.0f);mt_borra(vt,tm,w,h,K*2.0f);
   #pragma omp parallel for
   for(int y=0;y<H;y++)for(int x=0;x<W;x++){float gx=cl((x+.5f)*.5f-.5f,0,w-1.001f),gy=cl((y+.5f)*.5f-.5f,0,h-1.001f);int i=gx,j=gy;gx-=i;gy-=j;for(int c=0;c<3;c++){
     #define BL(q) L(L(q[(j*w+i)*3+c],q[(j*w+i+1)*3+c],gx),L(q[((j+1)*w+i)*3+c],q[((j+1)*w+i+1)*3+c],gx),gy)
     float*u=&im[(y*W+x)*3+c];*u=*u*BL(vt)+BL(vp);}}}
  float X,Y;V po=v(1.1f,.75f,.42f);
  if(MODE==1||MODE==2||MODE==13||MODE==14||MODE==15||MODE==25)flocos(im,z,W,H,500,7,v(.38f,.03f,.08f),.006f,po,0,9);
  if(MODE==19||MODE==20||MODE==21||MODE==27||MODE==23)flocos(im,z,W,H,900,8,v(.42f,.02f,.10f),.007f,po,0,11);
  if(MODE==12)flocos(im,z,W,H,900,8,v(.25f,TS>E_?.35f:0,.1f),.008f,po,0,13);
  if(MODE==9){flocos(im,z,W,H,360,5,v(0,1.1f,0),.020f,v(1.5f,1.7f,1.8f),2,17);for(int i=0;i<90;i++){float u=TS*.9f+h01(i,1,71)*2;u-=floorf(u/2)*2;V q=add(OP,v((h01(i,2,71)-.5f)*1.6f+.1f*sinf(u*5+i),1.9f+u*1.3f,(h01(i,3,71)-.5f)*1.6f));if(q.y<PSUP&&proj(q,W,H,&X,&Y)){float r=(.018f+.035f*h01(i,4,71))/dot(sub(q,P),F)/px;for(int j=0;j<16;j++){float a=j*.3927f,b=a+.3927f;linha(im,W,H,X+r*cosf(a),Y+r*sinf(a)*.85f,X+r*cosf(b),Y+r*sinf(b)*.85f,.9f*K,mul(v(.9f,1.2f,1.25f),.5f+.7f*fmaxf(0,-sinf(a))));}ponto(im,W,H,X-r*.35f,Y-r*.35f,1.6f*K,v(1.2f,1.4f,1.4f));}}}
  if(MODE==5)for(int i=0;i<260;i++){float per=.45f+.5f*h01(i,5,81),u=TS/per+h01(i,1,81);int sl=(int)floorf(u);u-=sl;float a=6.283f*h01(i,sl,82),r=.6f+3.2f*h01(i,sl,83);V q=add(P,add(mul(F,mx(14,.6f,u)),add(mul(R,r*cosf(a)),mul(U,r*sinf(a)))));V g=mad(q,F,.45f);curva(im,W,H,q,g,1.1f*K,mul(v(1.5f,1.25f,.75f),.30f*ss(0,.3f,u)));}
  if(MODE==10)for(int i=0;i<150;i++){float u=TS*(1.1f+.5f*h01(i,1,91))+h01(i,2,91);u-=floorf(u);float a=6.283f*h01(i,3,91),r=1.3f+3.6f*h01(i,4,91);V q=v(r*cosf(a),mx(-6,7,u),r*sinf(a));raio(im,z,W,H,q,v(q.x,q.y+.55f,q.z),.8f*K,mul(HOR,.10f*ss(0,.2f,u)*ss(1,.8f,u)),40);}
  if(MODE==4){float g=ss(DUR*.30f,DUR,TS);V dv=norm(v(.42f,-.72f,.62f)),n1=mad(CC,dv,.92f);if(g>0){V sd=norm(cross(dv,F));for(int i=0;i<420;i++){float u=TS*(1.6f+h01(i,1,95))+h01(i,2,95);u-=floorf(u);float a=(h01(i,3,95)-.5f)*2;V q=add(mad(n1,dv,-(a*a*.9f+u*3.4f)),mul(sd,a*(1.02f+.35f*u)+.05f*sinf(u*20+i)));float x,y;if(!proj(q,W,H,&x,&y))continue;ponto(im,W,H,x,y,(9-4.5f*u)*K*(1+h01(i,4,95)),mul(mixv(v(1.5f,.95f,.5f),v(1.1f,.28f,.05f),u),g*.42f*(1-u)));}if(proj(mad(n1,dv,.10f),W,H,&X,&Y))brilho(im,W,H,X,Y,.85f*g*g,K*2.0f,v(1.6f,.85f,.40f));}}
  if(MODE==8)for(int k=0;k<2;k++){V c=v(0,CXY[k],0),co=k?v(1.0f,.50f,.20f):v(.35f,.75f,1.2f);float q=.5f;for(int a=0;a<4;a++){float x=a&1?q:-q,zz_=a&2?q:-q;raio(im,z,W,H,add(c,v(x,-q,zz_)),add(c,v(x,q,zz_)),1.5f*K,mul(co,.42f),420);raio(im,z,W,H,add(c,v(-q,x,zz_)),add(c,v(q,x,zz_)),1.5f*K,mul(co,.42f),420);raio(im,z,W,H,add(c,v(x,zz_,-q)),add(c,v(x,zz_,q)),1.5f*K,mul(co,.42f),420);}}
  if(MODE==11){static const V co[6]={{1.5f,.20f,.10f},{1.6f,.62f,.08f},{1.4f,1.2f,.12f},{.25f,1.2f,.35f},{.15f,.55f,1.8f},{.45f,.25f,1.7f}};
   float ch=ss(.0f,.7f,TS);raio(im,z,W,H,v(0,13.5f,0),v(0,mx(13.5f,8.3f,ch),0),9*K,v(.55f,.55f,.55f),700);
   for(int c=0;c<6;c++){float x0=(c-2.5f)*.16f,x1=(c-2.5f)*.95f;V a=v(x0*.6f,8.3f,0),b=v(x1,0,0);float fim=c<2?1:c==2?.85f:c==3?.55f:.34f;float u=ss(.55f,1.5f+.2f*c,TS)*fim;for(int j=0;j<900;j++){float f=(j+.5f)/900;if(f>u)break;float I=c<3?1-.55f*f*(c==2?1.5f:1):ss(fim,fim*.55f,f);V q=mixv(a,b,f);raio(im,z,W,H,q,q,(6.5f+3.2f*sinf(f*60-TS*14)*.4f)*K,mul(co[c],.20f*I),1);}
    if(c>=3)for(int i=0;i<80;i++){float f=fim*(.45f+.55f*h01(i,c,97)),t0=.9f+.5f*f,per=1.1f,uu=(TS-t0)/per+h01(i,c,98);if(TS<t0)continue;uu-=floorf(uu);V q=mixv(a,b,f);float an=6.283f*h01(i,c,99);V dr=v(cosf(an),.55f*sinf(an)+.15f,.5f*sinf(an*3));V e0=mad(q,dr,uu*2.9f),e1=mad(q,dr,fmaxf(uu-.12f,0)*2.9f);raio(im,z,W,H,e1,e0,3.0f*K,mul(co[c],.42f*(1-uu)*(1-uu)),30);}}
   if(TS>1.3f&&proj(v(-1.6f,.1f,0),W,H,&X,&Y))brilho(im,W,H,X,Y,.40f*ss(1.3f,2.2f,TS),K*1.6f,v(1.6f,.62f,.14f));}
  if(MODE==16)for(int i=0;i<230;i++){float per=1.5f+h01(i,1,61),u=TS/per+h01(i,2,61);u-=floorf(u);float a=6.283f*h01(i,3,61);V q0=v(1.75f*cosf(a),1.75f*sinf(a),-.12f),q1=v(.30f*cosf(a),-.05f+.10f*sinf(a),-.02f);float f=u*u*(3-2*u);V q=mixv(q0,q1,f);if(!proj(q,W,H,&X,&Y))continue;V c=mixv(v(2.4f,.70f,.12f),v(.25f,1.1f,1.7f),ss(.62f,.95f,f));V qa=mixv(q0,q1,fmaxf(f-.045f,0));curva(im,W,H,qa,q,2.4f*K,mul(c,.55f*ss(0,.15f,u)*ss(1,.86f,u)));}
  if(MODE==21){} 
  if(MODE==22){float y0=alt(CC.x,CC.z,0)+.01f;for(int i=0;i<420;i++){float per=.38f+.35f*h01(i,1,51),u=TS/per+h01(i,2,51);int sl=(int)floorf(u);u=(u-sl)*per;if(TS<.4f)break;float a=6.283f*h01(i,sl,52),vv=.25f+.75f*h01(i,sl,53),vy=.6f+1.1f*h01(i,sl,54);V q=v(CC.x+cosf(a)*(.035f+vv*u),y0+vy*u-4.4f*u*u,CC.z+sinf(a)*(.035f+vv*u));if(q.y<y0-.01f)continue;float x,y;if(!proj(q,W,H,&x,&y))continue;int xi=x,yi=y;if(xi<0||yi<0||xi>=W||yi>=H||z[yi*W+xi]<dot(sub(q,P),F))continue;ponto(im,W,H,x,y,(1.6f+3.2f*h01(i,sl,55))*K,mul(v(1.0f,.62f,.32f),.55f));}
   }
  if(FOC>0)mt_foco(im,z,W,H,FOC,ABE*K,15*K);
  mt_final(im,o,W,H,CG,fr);fwrite(o,1,N*3,stdout);fflush(stdout);}
 return 0;}
