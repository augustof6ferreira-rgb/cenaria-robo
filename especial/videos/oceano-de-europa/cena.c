// Oceano de Europa: mapa real (NASA/JPL/USGS), planície de gelo, sonda, túnel, mar escuro, fundo e nave.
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
typedef struct{unsigned char*d;int w,h;}Mapa;
static inline float p2(float x){return x*x;}
static Mapa carrega(const char*n){Mapa m={0,0,0};FILE*f=fopen(n,"rb");int q;if(!f||fscanf(f,"P6 %d %d %d",&m.w,&m.h,&q)!=3){fprintf(stderr,"%s?\n",n);exit(2);}fgetc(f);m.d=malloc(m.w*m.h*3);if(fread(m.d,3,m.w*m.h,f)!=(size_t)m.w*m.h)exit(3);fclose(f);return m;}
static V tex(Mapa*m,V n){float lat=asinf(cl(n.y,-1,1)),lon=atan2f(n.x,n.z),u=lon/(2*M_PI)+.5f;u-=floorf(u);float y=cl((.5f-lat/M_PI)*m->h-.5f,0,m->h-1.001f),x=u*m->w-.5f;if(x<0)x+=m->w;int i=x,j=y;float a=x-i,b=y-j;i%=m->w;int i2=(i+1)%m->w;V c;float*o=&c.x;
 for(int k=0;k<3;k++){float t=L(L(m->d[(j*m->w+i)*3+k],m->d[(j*m->w+i2)*3+k],a),L(m->d[((j+1)*m->w+i)*3+k],m->d[((j+1)*m->w+i2)*3+k],a),b)/255.f;o[k]=powf(t,2.2f);}return c;}
typedef struct{float t0,t1,mode,a0,a1,b0,b1,c0,c1,d0,d1,e0,e1,f0,f1,fov;}Shot;
static Mapa JUP,EUR;static Shot*Q;static int MODE;static float A,B_,C_,D_,E_,F_,PROG,TS,S_,DUR;static V P,F,R,U;static float px;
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
static inline float smin(float a,float b,float k){float h=cl(.5f+.5f*(b-a)/k,0,1);return mx(b,a,h)-k*h*(1-h);}
static inline float cil(V p,float r,float h,float b){float x=sqrtf(p.x*p.x+p.z*p.z)-r+b,y=fabsf(p.y)-h+b;return fminf(fmaxf(x,y),0)+sqrtf(fmaxf(x,0)*fmaxf(x,0)+fmaxf(y,0)*fmaxf(y,0))-b;}
static inline float caixa(V p,V b,float r){V q=v(fabsf(p.x)-b.x+r,fabsf(p.y)-b.y+r,fabsf(p.z)-b.z+r);return len(v(fmaxf(q.x,0),fmaxf(q.y,0),fmaxf(q.z,0)))+fminf(fmaxf(q.x,fmaxf(q.y,q.z)),0)-r;}
static inline float seg(V p,V a,V b,float r){V q=sub(p,a),e=sub(b,a);float h=cl(dot(q,e)/dot(e,e),0,1);return len(mad(q,e,-h))-r;}
enum{M_GELO=1,M_CHAO,M_PEDRA,M_BRANCO,M_COBRE,M_ALU,M_PRETO,M_LENTE,M_CHAM,M_VERME,M_PLUMA,M_GOTA,M_ARAME,M_PAINEL,M_MONTE,M_MICRO,M_BLOCO,M_OURO,M_PAREDE,M_MURO};
#define C_M(d,mm) {float _d=(d);if(_d<r){r=_d;M=mm;}}
// ---------- estado do plano
static V SUN,SUNC,CIMA,BAIXO,VCO,FOGC,ABS;static Painel PN[2];static Lamp LP[6];static int NPN,NLP,SOMB,fT,fC,fS,fX,fPed,AGUA,PATAS;static float FOGK,HT,FURO,FOC,ABE,GE,NEBU,GLOW,VT0,VT1,CALOR,CICAT;static int VN_;static float(*DV)(V);
static V OP;static float SP,TX,TZ,CABO; // sonda: posição, tamanho, inclinação
static Cor CG;
// ---------- relevo em grade: altura + marca (rachadura vermelha ou quente)
#define GN 1500
#define GS 64.f
static float*GH;static int GT=-1;
static void altG(int tp,float x,float z,float*H_,float*M_){float h=0,m=0;
 if(tp==1){h=1.1f*(fbm(v(x*.10f,3,z*.10f),3)-.5f)+.16f*mt_crista(v(x*.55f,1,z*.55f),3);float rh=sqrtf(x*x+z*z);
  for(int k=0;k<13;k++){float an=h01(k,1,7)*3.1416f,o=(h01(k,2,7)-.5f)*58,al=-x*sinf(an)+z*cosf(an),d=x*cosf(an)+z*sinf(an)-o+4.2f*(noise(v(al*.06f,k*3.1f,0))-.5f)+.7f*(noise(v(al*.45f,k*3.1f,5))-.5f),w=.45f+.85f*h01(k,3,7),hh=(.30f+1.05f*h01(k,4,7))*(.55f+.9f*noise(v(al*.22f,k*2.f,9)))*mx(.25f,1,ss(2.f,6,rh));
   float cob=expf(-p2(d/(w*1.55f)));float pr=expf(-p2((fabsf(d)-w)/(w*.50f)));h=h*(1-.75f*cob)+hh*pr-.30f*hh*expf(-p2(d/(w*.42f)));m=fmaxf(m,expf(-p2(d/(w*1.75f)))*(.45f+.55f*h01(k,5,7))*(.5f+.9f*noise(v(al*.5f,k,d*1.4f))));}
  h+=.07f*mt_crista(v(x*2.1f,4,z*2.1f),3)+.03f*noise(v(x*6,2,z*6));}
 else if(tp==2){h=1.5f*(fbm(v(x*.16f,8,z*.16f),4)-.5f)+.55f*mt_crista(v(x*.34f,2,z*.34f),4)*ss(.35f,.7f,fbm(v(x*.11f,5,z*.11f),2))+.10f*mt_crista(v(x*1.5f,6,z*1.5f),3)+.03f*noise(v(x*7,1,z*7));m=ss(.5f,.7f,fbm(v(x*.6f,11,z*.6f),3));}
 else if(tp==3){float d2,w=.35f*(noise(v(x*.8f,0,z*.8f))-.5f),d=mt_celula(v(x*.52f+w,.5f,z*.52f-w),&d2,0),f=d2-d;h=.8f*(fbm(v(x*.2f,8,z*.2f),4)-.5f)+.20f*ss(0,.32f,f)+.10f*mt_crista(v(x*1.6f,6,z*1.6f),3)*ss(.05f,.3f,f)+.02f*noise(v(x*7,1,z*7));m=ss(.085f,.0f,f)*ss(.35f,.62f,fbm(v(x*.24f,21,z*.24f),3)+.12f);}
 else if(tp==4){float d2,w=.5f*(noise(v(x*.6f,0,z*.6f))-.5f),d=mt_celula(v(x*.62f+w,.5f,z*.62f-w),&d2,0),e=mt_celula(v(x*1.7f+w,.5f,z*1.7f),&d2,0);h=1.0f*(fbm(v(x*.17f,4,z*.17f),3)-.5f)+.30f*(1-d*d)+.09f*(1-e*e)+.03f*noise(v(x*5,1,z*5));m=ss(.45f,.7f,fbm(v(x*.4f,7,z*.4f),3));}
 *H_=h;*M_=m;}
static void relevo(int tp){if(GT==tp)return;GT=tp;if(!GH)GH=malloc((size_t)GN*GN*8);
 #pragma omp parallel for schedule(dynamic,8)
 for(int j=0;j<GN;j++)for(int i=0;i<GN;i++){float*g=GH+((size_t)j*GN+i)*2;altG(tp,((float)i/(GN-1)-.5f)*GS,((float)j/(GN-1)-.5f)*GS,g,g+1);}}
static inline float esp(float u){u-=2*floorf(u*.5f);return u>1?2-u:u;}
static inline float alt(float x,float z,float*m){float a=esp(x/GS+.5f)*(GN-1.001f),b=esp(z/GS+.5f)*(GN-1.001f);int i=a,j=b;a-=i;b-=j;const float*g=GH+((size_t)j*GN+i)*2,*k=g+GN*2;if(m)*m=L(L(g[1],g[3],a),L(k[1],k[3],a),b);return L(L(g[0],g[2],a),L(k[0],k[2],a),b);}
// ---------- sonda (cápsula que derrete o gelo)
static float sonda(V p,int*mm){V o=mul(sub(p,OP),1/SP);*mm=0;float M=0,r=9;float b=len(sub(o,v(0,cl(o.y,-.8f,1.1f),0)))-(PATAS?1.35f:.30f);if(b>.30f){r=b;}else{o=rz(rx(o,TX),TZ);
  V c=v(o.x,o.y-cl(o.y,-.62f,.62f),o.z);float cp=len(c)-.17f;if(o.y>-.2f)cp+=.0035f*ss(.46f,.5f,fabsf(o.y*4-floorf(o.y*4)-.5f));C_M(cp,o.y<-.44f?M_COBRE:o.y<-.20f?M_ALU:M_BRANCO);
  C_M(cil(sub(o,v(0,.30f,0)),.184f,.022f,.008f),M_ALU);C_M(cil(sub(o,v(0,-.20f,0)),.186f,.018f,.008f),M_ALU);C_M(cil(sub(o,v(0,-.44f,0)),.186f,.018f,.008f),M_PRETO);C_M(cil(sub(o,v(0,.80f,0)),.065f,.05f,.012f),M_PRETO);
  float a=atan2f(o.z,o.x),q=sqrtf(o.x*o.x+o.z*o.z),s=1.0471976f,a1=a-s*floorf(a/s+.5f);V e=v(q*cosf(a1),o.y,q*sinf(a1));C_M(len(sub(e,v(.168f,-.32f,0)))-.036f,M_LENTE);
  s=2.0943951f;a1=a-s*floorf(a/s+.5f);e=v(q*cosf(a1),o.y,q*sinf(a1));C_M(caixa(sub(e,v(.20f,.10f,0)),v(.035f,.30f,.012f),.008f),M_ALU);
  if(PATAS){C_M(seg(e,v(.19f,.36f,0),v(.80f,-.10f,0),.020f),M_ALU);C_M(seg(e,v(.80f,-.10f,0),v(1.02f,-.80f,0),.020f),M_ALU);C_M(seg(e,v(.19f,.02f,0),v(.80f,-.10f,0),.013f),M_ALU);C_M(cil(sub(e,v(1.02f,-.80f,0)),.12f,.022f,.016f),M_ALU);C_M(len(sub(e,v(.80f,-.10f,0)))-.036f,M_OURO);}
 }
 if(CABO>0){float y=fmaxf(p.y-OP.y-.8f*SP,0);V k=sub(p,OP);k.x-=.05f*y*sinf(y*.35f+TS*.5f)*CABO;float w=sqrtf(k.x*k.x+k.z*k.z+p2(fminf(p.y-OP.y-.8f*SP,0)))-.013f*SP;w/=SP;if(w<r){r=w;M=M_PRETO;}}
 *mm=(int)M;return r*SP*.95f;}
// ---------- nave (forma genérica de sonda com painéis longos)
static V NO;static float NS;static V NX,NY,NZ;
static float nave(V p,int*mm){V w=sub(p,NO);float b=len(w)/NS-3.4f;if(b>.4f){*mm=0;return b*NS;}V o=mul(v(dot(w,NX),dot(w,NY),dot(w,NZ)),1/NS);int M=0;float r=9;
 C_M(caixa(o,v(.26f,.46f,.26f),.03f),M_OURO);C_M(cil(sub(o,v(0,.58f,0)),.17f,.14f,.02f),M_ALU);
 {V q=sub(o,v(0,-.18f,.62f));V k=sub(q,v(0,0,.42f));float sh=fabsf(len(k)-.62f)-.010f;C_M(fmaxf(sh,q.z-.03f),M_BRANCO);C_M(seg(q,v(0,0,-.2f),v(0,0,.20f),.018f),M_ALU);C_M(len(sub(q,v(0,0,.21f)))-.04f,M_PRETO);}
 {float x=fabsf(o.x);C_M(seg(v(x,o.y,o.z),v(.2f,.08f,0),v(.62f,.08f,0),.022f),M_ALU);float u=(x-.62f)/.52f,k=cl(floorf(u),0,4);V q=v(x-(.62f+.52f*(k+.5f)),o.y-.08f,o.z);C_M(caixa(q,v(.245f,.42f,.010f),.004f),M_PAINEL);C_M(caixa(sub(v(x,o.y,o.z),v(1.92f,.08f,.016f)),v(1.30f,.012f,.010f),.004f),M_ALU);
  C_M(seg(v(x,o.y,o.z),v(1.40f,-.34f,0),v(1.40f,-1.0f,.0f),.007f),M_ALU);C_M(seg(v(x,o.y,o.z),v(2.3f,-.34f,0),v(2.3f,-1.0f,.0f),.007f),M_ALU);}
 C_M(seg(o,v(0,.6f,-.1f),v(.25f,1.9f,-.9f),.010f),M_ALU);for(int i=-1;i<=1;i+=2){C_M(cil(v(o.x-i*.12f,o.z+.27f,o.y+.1f),.07f,.05f,.01f),M_PRETO);}
 *mm=M;return r*NS*.9f;}
// ---------- objetos próprios de cada cena
static V CHM[5];static float CHR[5],CHH[5];static int NCH;static float IDN;static V DOBRA_A,DOBRA_B;static float QTE;
#pragma omp threadprivate(IDN)
static float chamine(V p,int*M_){float r=9;for(int i=0;i<NCH;i++){V q=sub(p,CHM[i]);float y=q.y/CHH[i];if(y>1.35f)continue;float bx=sqrtf(q.x*q.x+q.z*q.z)-CHR[i]*1.7f;if(bx>.6f){r=fminf(r,bx-.2f);continue;}float w=.18f*CHR[i];q.x+=w*sinf(q.y*2.3f+i);q.z+=w*cosf(q.y*1.9f+i*2);float rho=sqrtf(q.x*q.x+q.z*q.z),yy=cl(y,0,1);
   float R_=CHR[i]*(1-.62f*powf(yy,.7f))+CHR[i]*.42f*(noise(v(q.x*3.1f/CHR[i]*.4f+i*5,q.y*2.6f,q.z*3.1f/CHR[i]*.4f))-.45f)+.05f*mt_crista(mul(add(q,v(i*3,0,0)),5.5f),2);float d=fmaxf(rho-R_,q.y-CHH[i]);d*=.62f;if(d<r){r=d;*M_=M_CHAM;IDN=i*.17f;}}return r;}
static float vermes(V p,float h,int*M_){float e=.17f,r=9;if(p.y-h>.95f)return p.y-h-.8f;{float pp=9;for(int k=0;k<NCH;k++)pp=fminf(pp,hypotf(p.x-CHM[k].x,p.z-CHM[k].z)-CHR[k]*1.2f);if(pp>1.75f)return pp-1.55f;}int I=(int)floorf(p.x/e),J=(int)floorf(p.z/e);for(int b=-1;b<=1;b++)for(int a=-1;a<=1;a++){int i=I+a,j=J+b;float cx=(i+.5f+.55f*(h01(i,j,51)-.5f))*e,cz=(j+.5f+.55f*(h01(i,j,52)-.5f))*e;if((hypotf(p.x-cx,p.z-cz)-.15f)*.8f>r)continue;float pe=1e9f;for(int k=0;k<NCH;k++)pe=fminf(pe,hypotf(cx-CHM[k].x,cz-CHM[k].z)-CHR[k]*1.2f);float den=ss(1.25f,.25f,pe)*ss(-.05f,.12f,pe)*ss(.38f,.56f,noise(v(cx*1.3f,2,cz*1.3f))+.10f);if(h01(i,j,53)>den)continue;
   float y0=alt(cx,cz,0)-.03f,H_=(.26f+.42f*h01(i,j,54));float t=cl((p.y-y0)/H_,0,1),sw=.07f*H_*t*t;float ox=cx+sw*sinf(TS*1.4f+i*1.3f+j)*1.1f+.05f*(h01(i,j,55)-.5f)*t*2,oz=cz+sw*cosf(TS*1.1f+j*1.7f)+.05f*(h01(i,j,56)-.5f)*t*2;V q=v(p.x-ox,p.y-y0-t*H_,p.z-oz);float d=len(q)-.020f*(1+.10f*sinf(p.y*160));if(d<r){r=d;*M_=M_VERME;IDN=h01(i,j,57);}
   V k=v(p.x-ox,(p.y-y0-H_-.045f)*.42f,p.z-oz);d=(len(k)-.036f*(1+.25f*sinf(atan2f(k.z,k.x)*7)))*.8f;if(d<r){r=d;*M_=M_PLUMA;IDN=h01(i,j,58);}}return r*.8f;}
static float micros(V p,int*M_){float r=9;for(int c=0;c<2;c++){float e=c?.30f:.52f;float X=p.x/e-.5f+c*.37f,Z=p.z/e-.5f+c*.21f;int i=(int)floorf(X),j=(int)floorf(Z);for(int b=0;b<2;b++)for(int a=0;a<2;a++){int I=i+a,J=j+b;if(h01(I,J,61+c)>.80f)continue;float cx=(I+.5f+.30f*(h01(I,J,62)-.5f)-c*.37f)*e,cz=(J+.5f+.30f*(h01(I,J,63)-.5f)-c*.21f)*e;if(hypotf(p.x-cx,p.z-cz)-e*.38f>r)continue;float g=6.283f*h01(I,J,64)+.35f*sinf(TS*(.8f+h01(I,J,65))+I),inc=.35f*(h01(I,J,66)-.4f)+.10f*sinf(TS*1.3f+J*2);
   float y=alt(cx,cz,0)+.07f*e/.5f+.02f;V dr=v(cosf(g)*cosf(inc),sinf(inc),sinf(g)*cosf(inc));V q=sub(p,v(cx,y+.05f*sinf(TS*.9f+I*2),cz));float hl=e*(.15f+.12f*h01(I,J,67)),t=cl(dot(q,dr),-hl,hl);q=mad(q,dr,-t);q.y+=.012f*sinf(t*26/e*.5f+TS*4);float rr=e*.085f*(1-.10f*p2(cosf(t/hl*4.7f)));float d=len(q)-rr;if(d<r){r=d;*M_=M_MICRO;IDN=h01(I,J,68);}}}return r*.85f;}
static float gotas(V p,int*M_){float bx=noise(v(p.x*2.2f,1,p.z*2.2f)),r=-(p.y-1.0f-.30f*bx-.10f*noise(v(p.x*7,2,p.z*7)));r=(r)*-1;float te=1.05f+.34f*bx-p.y;r=te;*M_=M_GELO;float g=9;
 for(int i=0;i<7;i++){float x=i==0?0:(h01(i,1,31)-.5f)*2.3f,z=i==0?0:-.2f-(h01(i,2,31))*1.9f,l=i==0?.62f:.30f+.55f*h01(i,3,31),w=i==0?.17f:.09f+.09f*h01(i,4,31);V q=v(p.x-x,p.y,p.z-z);float t=cl((1.30f-q.y)/(l+.25f),0,1),rho=sqrtf(q.x*q.x+q.z*q.z);float yb=1.05f-l;V k=v(q.x,q.y-fmaxf(q.y,yb),q.z);(void)rho;float d=len(k)-w*(1.02f-.86f*t)*(1+.10f*sinf(q.y*19+i)+.08f*noise(mul(p,9)));r=smin(r,d,.10f);
  float per=1.9f+.9f*h01(i,5,31),u=(TS+(i?per*h01(i,6,31):per*.30f))/per;u-=floorf(u);float cr=ss(0,.62f,u),R_=(i?.050f:.082f)*cr;float qy=yb-.05f-R_*.55f;float f=fmaxf(u-.70f,0)*per;qy-=2.6f*f*f;V s=v(q.x,(q.y-qy)*(u<.70f?.86f:1),q.z);d=len(s)-R_;if(u<.72f)d=smin(d,len(v(q.x,q.y-yb,q.z))-.028f,.05f*cr+.001f);g=fminf(g,d);}
 if(g<r){r=g;*M_=M_GOTA;}return r*.72f;}
static float montes(V p,int*M_){float r=9;for(int k=0;k<3;k++){float ap=ss(-.4f+k*.75f,.85f+k*.75f,TS);if(ap<=.02f)continue;float yb=k*1.0f;V q=v(p.x+.52f,p.y-yb,p.z);if(q.y<-.5f||q.y>1.4f){r=fminf(r,q.y<0?-q.y-.1f:q.y-1.0f);continue;}q=ry(q,k*1.7f+.4f);float rho=sqrtf(q.x*q.x+q.z*q.z);if(rho>1.05f){r=fminf(r,rho-.80f);continue;}float py=-9;for(int g=0;g<4;g++){float an=g*1.5708f+.5f*(h01(g,k,3)-.5f);py=fmaxf(py,(q.x+.22f*(noise(v(q.x*2.7f,k*3+1,q.z*2.7f))-.5f))*cosf(an)+(q.z+.22f*(noise(v(q.x*2.7f,k*3+9,q.z*2.7f))-.5f))*sinf(an));}float wq=.17f*(fbm(v(q.x*3.1f+k*7+3,k,q.z*3.1f),4)-.5f);float c=cl(1-(mx(rho,py*1.12f,.75f)+wq*ss(0,.3f,rho))/.74f,0,1);float h=powf(c,1.28f)*(1.0f-.20f*(1-mt_crista(v(q.x*2.6f+k*4+2,1.3f,q.z*2.6f),4))*ss(0,.30f,rho))+.05f*(mt_crista(v(q.x*9,k,q.z*9),2)-.5f)*ss(1,.7f,c);h*=ap;float d=fmaxf((q.y-h)*.36f,-q.y-.035f*ap-.05f*noise(v(q.x*7,k,q.z*7)));d=fmaxf(d,rho-.76f+.10f*noise(v(q.x*5,k,q.z*5)));if(d<r){r=d;*M_=M_MONTE;IDN=k+q.y;}}
 float b=caixa(sub(p,v(.62f,1.64f,0)),v(.36f,1.64f,.36f),.02f)-.018f*noise(mul(p,5));if(b<r){r=b;*M_=M_MURO;}return r;}
static float arame(V p,int*M_){float r=9;float a=smin(seg(p,z0,DOBRA_A,.045f),seg(p,z0,DOBRA_B,.045f),.05f);if(a<r){r=a;*M_=M_ARAME;}
 for(int i=0;i<2;i++){V c=i?DOBRA_B:DOBRA_A,x=norm(c),y=norm(cross(zz,x)),w=cross(x,y);V q=sub(p,mul(x,.72f));q=v(dot(q,x),dot(q,w),dot(q,y));float s=fabsf(q.y);float d=caixa(v(q.x,s-.135f,q.z),v(.26f,.085f,.12f),.02f)-.004f*ss(.3f,.5f,fabsf(q.x*18-floorf(q.x*18)-.5f))*(s<.07f);if(d<r){r=d;*M_=M_ALU;}d=caixa(v(q.x-1.0f,s-.17f,q.z),v(.80f,.075f,.10f),.05f);if(d<r){r=d;*M_=M_COBRE;}}return r*.9f;}
static float TR_;static float tunel(V p,int*M_){float rho=sqrtf(p.x*p.x+p.z*p.z)+1e-6f,y=p.y-TR_;V q=v(p.x/rho*1.3f,y,p.z/rho*1.3f);float w=.80f+.34f*(fbm(v(q.x*1.1f,y*.7f,q.z*1.1f),3)-.5f)+.07f*mt_crista(v(q.x*3,y*2.3f,q.z*3),2);*M_=M_PAREDE;return (w-rho)*.72f;}
static float PAS=.68f;static float mapa(V p,int*m){float r=1e9f;*m=0;int k=0;
 if(fT){float h=alt(p.x,p.z,0),y=p.y-h;r=y*PAS;*m=M_CHAO;if(fPed&&y<.70f){float id=0;float a=mt_pedras(v(p.x,y+.02f,p.z),1.15f,.42f,11,&id)*.8f;if(a<r){r=a;*m=M_PEDRA;IDN=id;}if(y<.3f){a=mt_pedras(v(p.x+.3f,y+.01f,p.z+.17f),.33f,.55f,41,&id)*.8f;if(a<r){r=a;*m=M_PEDRA;IDN=id+.31f;}}}
  if(fX==1||fX==2){float d=chamine(p,&k);if(d<r){r=fX==1?smin(r,d,.10f):d;*m=k;}if(fX==1){d=vermes(p,h,&k);if(d<r){r=d;*m=k;}}}
  if(fX==3){float d=y>.46f?y-.38f:micros(p,&k);if(d<r){r=d;*m=k;}}}
 if(fC){float h=alt(p.x,p.z,0),d=(HT-h-p.y)*.72f;if(FURO>0){float rh=sqrtf(p2(p.x-OP.x)+p2(p.z-OP.z));d=fmaxf(d,(FURO*(1+.35f*(noise(v(p.x*4,p.y*2,p.z*4))-.5f))-rh)*.8f);}if(d<r){r=d;*m=M_GELO;}}
 if(fX==4){float d=gotas(p,&k);if(d<r){r=d;*m=k;}} if(fX==5){float d=montes(p,&k);if(d<r){r=d;*m=k;}} if(fX==6){float d=arame(p,&k);if(d<r){r=d;*m=k;}} if(fX==7){float d=tunel(p,&k);if(d<r){r=d;*m=k;}} if(fX==8){float d=nave(p,&k);if(d<r){r=d;*m=k;}}
 if(fS){float d=sonda(p,&k);if(d<r){r=d;*m=k;}}
 return r;}
static float marcha(V p,V d,float t,float tm,int n,int*m){int i;for(i=0;i<n&&t<tm;i++){float s=mapa(mad(p,d,t),m);if(s<.00045f*t+.0003f)return t;t+=s;}return t<tm&&fT&&!AGUA?t:t<tm&&(fT||fC)?t:-1;}
static V normal(V p,float e){int k;V a=v(1,-1,-1),b=v(-1,-1,1),c=v(-1,1,-1),f=v(1,1,1);return norm(add(add(mul(a,mapa(mad(p,a,e),&k)),mul(b,mapa(mad(p,b,e),&k))),add(mul(c,mapa(mad(p,c,e),&k)),mul(f,mapa(mad(p,f,e),&k)))));}
static float sombra(V p,V l,float tm,float dur){float r=1,t=.03f;int k;for(int i=0;i<30&&t<tm;i++){float s=mapa(mad(p,l,t),&k);r=fminf(r,dur*s/t);if(r<.01f)return 0;t+=cl(s,.02f,tm*.07f+.1f);}return ss(0,1,r);}
static float oclusao(V p,V n,float es){float o=0,w=1;int k;for(int i=1;i<=4;i++){float h=.04f*i*i*es;o+=(h-fminf(mapa(mad(p,n,h),&k),h))/es*w;w*=.62f;}return cl(1-1.9f*o,0,1);}
// ---------- mundos: Europa (mapa real + detalhe), Júpiter, Lua
typedef struct{V c;float r;int tipo;V eixo;float est;}Bola;static Bola BO[4];static int NBO;
static void bola(V c,float r,int tipo){BO[NBO++]=(Bola){c,r,tipo,{0,0,0},1};}
static float eg(V n){return sqrtf(tex(&EUR,n).x)*1.05f;}
static V europa_cor(V n0,float det,V*nm){V n=ry(n0,GE);float g=eg(n);
 float w=fbm(mul(n,6),3)-.5f;V q=add(mul(n,11),v(w*3.2f,-w*2.6f,w*2));float l1=powf(1-fabsf(2*noise(q)-1),26),l2=powf(1-fabsf(2*noise(add(mul(q,1.9f),v(7,3,1)))-1),22),l3=powf(1-fabsf(2*noise(add(mul(q,4.1f),v(2,9,5)))-1),16);
 float li=cl(l1*.85f+l2*.55f*ss(.35f,.6f,noise(mul(n,4)))+l3*.35f*det,0,1);float tan_=ss(.45f,.70f,fbm(add(mul(n,2.3f),v(3,8,1)),4));
 float k=cl((.66f-g)*3.4f,0,1);k=cl(k*.85f+li*.60f+tan_*.12f,0,1);V c=mixv(v(.56f,.66f,.78f),v(.36f,.135f,.060f),k);c=mul(c,.10f+1.15f*g+.18f*(fbm(mul(n,38),3)-.5f)*(1+det));
 if(nm){float e=.004f;V t1=norm(cross(v(.1f,1,.05f),n)),t2=cross(n,t1);float g1=eg(norm(mad(n,t1,e))),g2=eg(norm(mad(n,t2,e)));V b=add(mul(t1,g1-g),mul(t2,g2-g));b=add(b,mul(v(noise(mul(n,60))-.5f,noise(add(mul(n,60),v(5,2,1)))-.5f,noise(add(mul(n,60),v(1,7,3)))-.5f),.05f));*nm=norm(sub(n0,mul(ry(b,-GE),1.5f)));}
 return c;}
static float jrot;static V jup_cor(V n){V m=rx(n,.05f);float w=fbm(v(m.x*9,m.y*22,m.z*9),3)-.5f;V c=tex(&JUP,ry(norm(v(m.x,m.y+w*.010f,m.z)),jrot+w*.02f));float g=(c.x+c.y+c.z)/3;c=v(mx(g,c.x,1.30f),mx(g,c.y,1.2f),mx(g,c.z,1.1f));return v(fmaxf(c.x,0)*1.12f,fmaxf(c.y,0),fmaxf(c.z,0)*.86f);}
static float bate(const Bola*b,V p,V d){if(b->est==1)return esfera(p,d,b->c,b->r,0);V o=sub(p,b->c);float k=1/b->est,s=sqrtf(b->est);V o2=mul(mad(o,b->eixo,dot(o,b->eixo)*(k/s-1)),1),d2=mad(d,b->eixo,dot(d,b->eixo)*(k/s-1));float l=len(d2);d2=mul(d2,1/l);float t=esfera(o2,d2,z0,b->r,0);return t>0?t/l:-1;}
static V mundos(V p,V d,float*tt){float bt=1e9f;int bi=-1;for(int i=0;i<NBO;i++){float t=bate(&BO[i],p,d);if(t>0&&t<bt){bt=t;bi=i;}}
 if(bi<0){*tt=1e4f;V c=mul(stars(d,1),NEBU);for(int i=0;i<NBO;i++)if(BO[i].tipo==0){V o=sub(p,BO[i].c);float b=-dot(o,d);if(b>0){V q=mad(o,d,b);float h=(len(q)/BO[i].r-1)/.010f;if(h<9)c=add(c,mul(v(.45f,.40f,.42f),.22f*expf(-h)*ss(-.15f,.35f,dot(norm(q),SUN))));}}return c;}
 *tt=bt;const Bola*b=&BO[bi];V h=mad(p,d,bt),n=norm(sub(h,b->c)),c;float nv=cl(-dot(n,d),0,1);
 if(b->tipo==0){float mu=dot(n,SUN);c=jup_cor(n);float l=ss(-.05f,.28f,mu)*powf(cl(mu,0,1),.62f)*(.5f+.5f*powf(nv,.45f));c=mul(had(c,SUNC),.62f*l);c=add(c,mul(v(.40f,.42f,.55f),.10f*powf(1-nv,3)*ss(-.1f,.3f,mu)));return add(c,mul(v(.010f,.008f,.007f),nv));}
 if(b->tipo==2){float g=.30f+.35f*fbm(mul(n,3.1f),4)-.16f*ss(.5f,.62f,fbm(add(mul(n,1.7f),v(4,1,1)),3));return mul(had(v(g,g*.98f,g*.95f),SUNC),.75f*powf(cl(dot(n,SUN),0,1),.7f)+.01f);}
 V nb;float det=ss(3.2f,1.1f,bt/b->r);c=europa_cor(n,det,&nb);float mu=cl(dot(nb,SUN),0,1)*ss(-.03f,.12f,dot(n,SUN));V o=mul(had(c,SUNC),.66f*powf(mu,.85f));
 {V j=v(0,1,0);for(int i=0;i<NBO;i++)if(BO[i].tipo==0)j=norm(sub(BO[i].c,h));o=add(o,mul(had(c,v(.10f,.075f,.055f)),cl(.3f+.7f*dot(n,j),0,1)));}
 if(CALOR>0){float li=powf(1-fabsf(2*noise(add(mul(n,5.2f),v(1,4,2)))-1),14)+.6f*powf(1-fabsf(2*noise(add(mul(n,10.f),v(7,1,2)))-1),12);o=add(o,mul(v(3.2f,.85f,.16f),li*CALOR*(.35f+.65f*fbm(mul(n,4),2))));o=add(o,mul(v(.9f,.22f,.06f),CALOR*.35f*nv));}
 return add(o,mul(v(.35f,.45f,.60f),.10f*powf(1-nv,4)*ss(-.1f,.3f,dot(n,SUN))));}
// ---------- Europa em corte: gelo, oceano, rocha e ferro (camadas na proporção real)
static V corte(V p,V d,float*tt){float t=esfera(p,d,z0,1,0);if(t<0){*tt=1e4f;return mul(stars(d,1),NEBU);}V h=mad(p,d,t);*tt=t;V X=v(1,0,0),Z=v(0,0,1);(void)X;(void)Z;
 if(!(h.x>0&&h.z>0)){V nb;V c=europa_cor(h,ss(1.6f,.3f,t),&nb);float mu=cl(dot(nb,SUN),0,1);return add(mul(had(c,SUNC),.62f*powf(mu,.85f)),mul(c,.035f));}
 float best=1e9f;V q=h;int k=0;if(d.x<0){float s=-p.x/d.x;V z=mad(p,d,s);if(s>t&&z.z>0&&dot(z,z)<1&&s<best){best=s;q=z;k=1;}}if(d.z<0){float s=-p.z/d.z;V z=mad(p,d,s);if(s>t&&z.x>0&&dot(z,z)<1&&s<best){best=s;q=z;k=2;}}
 if(!k){float t2;esfera(p,d,z0,1,&t2);q=mad(p,d,t2);*tt=t2;return mul(europa_cor(q,.2f,0),.10f);}
 *tt=best;float r=len(q),n1=fbm(mul(q,9),4)-.5f,n2=fbm(mul(q,34),3)-.5f;float ge=.984f+.0022f*n1*2,oc=.920f+.012f*n1;V c;
 V qw=add(mul(q,8),v(n1*5,fbm(add(mul(q,7),v(3,1,4)),3)*4,n1*3));float ro=.55f*mt_crista(qw,4)+.45f*fbm(mul(qw,2.3f),4);V rocha=mul(mixv(v(.20f,.125f,.085f),v(.44f,.27f,.17f),ss(.2f,.75f,ro+n2*.5f)),1.0f);rocha=add(rocha,mul(v(1.3f,.36f,.07f),.42f*ss(.80f,.42f,r)));
 float fe=.36f+.02f*n1;V ferro=mul(mixv(v(1.5f,.52f,.13f),v(.62f,.17f,.05f),ss(.05f,fe,r)),.72f+.9f*fbm(add(mul(q,7),v(0,TS*.15f,0)),4));
 float po=(r-oc)/(ge-oc);V mar=mixv(v(.012f,.085f,.17f),v(.05f,.62f,.86f),powf(cl(po,0,1),1.5f));float on=powf(1-fabsf(2*noise(v(q.x*52+TS*.7f,q.y*52+n1*4,q.z*52-TS*.5f))-1),5);mar=add(mul(mar,1.0f+.35f*n2),mul(v(.16f,.75f,.9f),on*.35f*cl(po,0,1)));
 V gelo=mul(mixv(v(.62f,.78f,.90f),v(.95f,.98f,1),ss(.3f,.7f,noise(mul(q,60)))),1.02f);
 float e=fmaxf(px*t*1.2f,.0006f);c=mixv(ferro,rocha,ss(-.01f,.01f,r-fe));c=mixv(c,mar,ss(-e,e,r-oc));c=mixv(c,gelo,ss(-e,e,r-ge));float ao=.72f+.28f*ss(0,.35f,k==1?q.z:q.x);return mul(c,ao*(k==1?1.0f:.82f));}
// ---------- colunas de água lado a lado: Terra e Europa (mesma escala)
static int ccx(V p,V d,V c,V b,float*t0,float*t1,V*n){V o=sub(p,c);float a=-1e9f,z=1e9f;V nn=z0;float O[3]={o.x,o.y,o.z},D[3]={d.x,d.y,d.z},B[3]={b.x,b.y,b.z};for(int i=0;i<3;i++){float iv=1/(fabsf(D[i])<1e-7f?1e-7f:D[i]),u=(-B[i]-O[i])*iv,w=(B[i]-O[i])*iv;if(u>w){float s=u;u=w;w=s;}if(u>a){a=u;nn=v(i==0?-(iv>0)+(iv<0):0,i==1?-(iv>0)+(iv<0):0,i==2?-(iv>0)+(iv<0):0);}if(w<z)z=w;}if(z<a||z<0)return 0;*t0=a;*t1=z;*n=nn;return 1;}
#define LAR .95f
static V colunas(V p,V d,float*tt){V fu=mixv(v(.012f,.020f,.030f),v(.030f,.060f,.085f),ss(-.5f,.4f,d.y+.25f*(fbm(mul(d,3),3)-.5f)));V c=fu;*tt=60;float bt=1e9f;
 for(int i=0;i<2;i++){float x=i?1.15f:-1.45f,h=i?10.f:1.09f;float t0,t1;V n;
  if(ccx(p,d,v(x,-h*.5f,0),v(LAR,h*.5f,LAR),&t0,&t1,&n)&&t0<bt&&t0>0){bt=t0;V q=mad(p,d,t0),q2=mad(p,d,t1);float y=-q.y/10.f,e=1e9f;float ax=LAR-fabsf(q.x-x),az=LAR-fabsf(q.z),ay=fminf(-q.y,q.y+h);e=fabsf(n.x)>.5f?fminf(az,ay):fabsf(n.y)>.5f?fminf(ax,az):fminf(ax,ay);float ax2=LAR-fabsf(q2.x-x),az2=LAR-fabsf(q2.z),ay2=fminf(-q2.y,q2.y+h);float s_[3]={ax2,az2,ay2};float mn=fminf(s_[0],fminf(s_[1],s_[2])),mxx=fmaxf(s_[0],fmaxf(s_[1],s_[2]));float e2=s_[0]+s_[1]+s_[2]-mn-mxx;
    V w=mixv(v(.045f,.50f,.62f),v(.010f,.052f,.125f),ss(0,.55f,y*1.0f+.0f));if(!i)w=mixv(v(.06f,.55f,.66f),v(.02f,.20f,.34f),ss(0,1,-q.y/1.09f));float nn_=fbm(v(q.x*3,q.y*2.2f-TS*.12f,q.z*3+t1),3),ra=powf(1-fabsf(2*noise(v(q.x*5+TS*.3f,q.y*1.2f,q.z*5))-1),6)*expf(q.y*.9f);w=add(mul(w,.65f+.75f*nn_),mul(v(.25f,.75f,.75f),ra*.5f));w=mul(w,n.x!=0?.72f:n.y!=0?1.3f:1);
    float g=expf(-p2(e/.012f)),g2=expf(-p2(e2/.010f))*.30f;w=add(w,mul(v(.35f,1.0f,1.15f),(g*.55f+g2)*mx(1,.42f,cl(y,0,1))));float su=mt_causticas(q.x*.8f,q.z*.8f+q.y*.6f,TS)*expf(q.y*2.2f);w=add(w,mul(v(.4f,.9f,.9f),su*.35f));c=mixv(fu,w,.94f);*tt=t0;}
  // chão de rocha embaixo e, em Europa, a casca de gelo em cima
  if(ccx(p,d,v(x,-h-.17f,0),v(LAR+.08f,.17f,LAR+.08f),&t0,&t1,&n)&&t0<bt&&t0>0){bt=t0;V q=mad(p,d,t0);Mat a=mt_material(MT_ROCHA,mul(q,.8f));V nr=mt_relevo(MT_ROCHA,mul(q,.8f),n,.05f,.004f);c=add(mul(a.cor,.16f),mul(had(a.cor,v(1.2f,1.5f,1.7f)),cl(dot(nr,norm(v(-.4f,.6f,.7f))),0,1)));*tt=t0;}
  if(i&&ccx(p,d,v(x,1.46f,0),v(LAR+.02f,1.45f,LAR+.02f),&t0,&t1,&n)&&t0<bt&&t0>0){bt=t0;V q=mad(p,d,t0);float d2,dd=mt_celula(mul(q,3.2f),&d2,0);V nr=mt_relevo(MT_ROCHA,mul(q,.8f),n,.03f,.004f);(void)dd;(void)d2;V g=mixv(v(.42f,.62f,.78f),v(.86f,.93f,.98f),ss(.3f,.7f,fbm(mul(q,2.6f),4)));g=mul(g,.70f+.5f*mt_crista(mul(q,2.2f),4));g=mixv(g,v(.42f,.22f,.13f),.5f*ss(2.5f,2.95f,q.y+.3f*noise(mul(q,4))));c=mul(g,.18f+.85f*cl(dot(nr,norm(v(-.4f,.6f,.7f))),0,1));c=add(c,mul(v(.10f,.42f,.50f),expf(-q.y*2.2f)*.8f));*tt=t0;}}
 return c;}
// ---------- fatia do gelo com o radar passando
static float RC;static V fatia(V p,V d,float*tt){float hz=1e9f;*tt=1e4f;int m;if(p.z>0&&d.z<0){float s=-p.z/d.z;V q=mad(p,d,s);float h=alt(q.x*3+9,4,0)*.16f;if(q.y<h){hz=s;*tt=s;float y=h-q.y;float n=fbm(v(q.x*1.6f,q.y*5.2f,3),4),n2=fbm(v(q.x*7,q.y*11,1),3);
   float st=powf(1-fabsf(2*noise(v(q.x*.7f+n*1.2f,q.y*4.6f,2))-1),5);V c=mixv(v(.50f,.70f,.84f),v(.085f,.235f,.40f),ss(0,3.3f,y+.5f*(n-.5f)));c=mul(c,.50f+.45f*n2+.42f*mt_crista(v(q.x*9+n*2,q.y*12,4),3)+.10f*noise(v(q.x*60,q.y*60,1)));c=add(c,mul(v(.20f,.30f,.36f),st*.35f*expf(-y*.35f)));c=mixv(c,v(.42f,.21f,.12f),.65f*ss(.16f,.0f,y+.12f*(n2-.5f)));
   float cr=fabsf(q.x-.55f-.22f*sinf(q.y*2.1f)-.10f*(noise(v(q.y*6,1,1))-.5f)*2);c=mixv(c,v(.33f,.17f,.10f),.6f*ss(.05f*(1-.22f*y),.0f,cr)*ss(3,1.5f,y));
   // bolsas de água e oceano
   V K[3]={v(-.62f,-1.55f,.62f),v(.72f,-2.25f,.42f),v(-.05f,-2.85f,.30f)};float ag=0,bo=0,rev=0;float fr=RC;V nv=NO;float D=len(sub(q,nv));
   for(int i=0;i<3;i++){float ex=(q.x-K[i].x)/K[i].z,ey=(q.y-K[i].y)/(K[i].z*.24f);float e=sqrtf(ex*ex+ey*ey)+.35f*(noise(v(q.x*5,q.y*5,i))-.5f);float a=ss(1.02f,.96f,e);float dk=len(sub(v(K[i].x,K[i].y,0),nv));float vis=ss(dk-.3f,dk+.4f,fr);rev=fmaxf(rev,a*vis);ag=fmaxf(ag,a);bo=fmaxf(bo,expf(-p2((e-1)/.12f))*vis);}
   float oy=q.y+3.55f+.14f*sinf(q.x*2.2f+1)+.06f*(n-.5f);float oc=ss(.02f,-.02f,oy);V mar=mixv(v(.02f,.22f,.36f),v(.006f,.05f,.10f),ss(0,-1.6f,oy));mar=add(mar,mul(v(.10f,.5f,.6f),powf(1-fabsf(2*noise(v(q.x*4+TS*.4f,q.y*7,TS*.3f))-1),6)*.35f));
   c=mixv(c,mul(c,.80f),ag);c=mixv(c,v(.04f,.62f,.78f),rev*.92f);c=add(c,mul(v(.3f,1.1f,1.2f),bo*.55f));c=mixv(c,mar,oc);
   // frentes do radar
   float ang=fabsf(q.x-nv.x)/fmaxf(nv.y-q.y,.05f),con=ss(.62f,.25f,ang);float w=0;for(int k=0;k<9;k++){float f=fr-k*.46f;if(f<0)break;w+=expf(-p2((D-f)/.030f))*expf(-k*.22f);}
   c=add(c,mul(v(1.5f,.72f,.22f),w*con*.85f*expf(-y*.16f)));c=mul(c,.92f);return c;}}
 // chão de cima
 float t=.2f;for(int i=0;i<90&&t<40;i++){V q=mad(p,d,t);float h=q.z>0?-9:alt(q.x*3+9,q.z*3+4,0)*.16f;float s=(q.y-h)*.55f;if(s<.0012f*t){*tt=t;float e=.012f,h0=alt(q.x*3+9,q.z*3+4,0)*.16f,mk;alt(q.x*3+9,q.z*3+4,&mk);V n=norm(v(-(alt((q.x+e)*3+9,q.z*3+4,0)*.16f-h0)/e,1,-(alt(q.x*3+9,(q.z+e)*3+4,0)*.16f-h0)/e));V c=mixv(v(.70f,.76f,.82f),v(.42f,.20f,.11f),cl(mk*1.2f,0,1));float l=cl(dot(n,SUN),0,1);return add(mul(had(c,SUNC),l*.7f),mul(c,.05f));}t+=fmaxf(s,.004f);}
 V c=mundos(p,d,tt);m=0;(void)m;(void)hz;return c;}
// ---------- vapor, fumaça, água turva
static float dagua(V q){float n=fbm(v(q.x*.55f+TS*.05f,q.y*.55f-TS*.03f,q.z*.55f),3);return .030f+.075f*n;}
static float DENS=1;static float dmar(V q){return DENS*(.045f+.05f*noise(v(q.x*.9f,q.y*.9f,q.z*.9f+TS*.1f)));}
static float dbafo(V q){float h=q.y-.05f;if(h<-.3f||h>1.9f)return 0;float rho=sqrtf(q.x*q.x+q.z*q.z);float w=.30f+.55f*fmaxf(h,0),g=expf(-p2(rho/w));if(g<.01f)return 0;float n=fbm(v(q.x*3+2,q.y*2.4f-TS*1.1f,q.z*3),4);return g*cl((n-.42f)*4,0,1)*3.2f*expf(-fmaxf(h,0)*1.7f);}
static float dfumo(V q){float r=0;for(int i=0;i<NCH;i++){float h=q.y-CHM[i].y-CHH[i]*.98f;if(h<0||h>7)continue;float w=CHR[i]*.30f+.24f*h,x=q.x-CHM[i].x-.22f*h*sinf(h*.9f-TS*.35f+i*2)-.10f*h,z=q.z-CHM[i].z-.18f*h*cosf(h*.8f-TS*.3f+i);float g=(x*x+z*z)/(w*w);if(g>3)continue;float n=fbm(v(q.x*2.7f+i*7,q.y*2.1f-TS*1.35f,q.z*2.7f),4);r+=expf(-g*1.2f)*cl((n-.34f+.20f*ss(.5f,0,h))*5.5f,0,1)*5.0f*expf(-h*.26f)*ss(0,.06f,h);}return r+.028f;}
static float dseep(V q){float y=q.y+.2f;if(y>3.4f||y<-1)return .02f;float m;float h=alt(q.x,q.z,&m);float u=q.y-h;if(u<0)return 0;float a=0;for(int i=0;i<3;i++){float mm;alt(q.x+.16f*(i-1)+.10f*sinf(u*4+TS*2),q.z+.12f*(i-1),&mm);a+=mm/3;}a*=.75f;float n=fbm(v(q.x*3.4f,q.y*2.2f-TS*.8f,q.z*3.4f),3);return .007f+a*cl((n-.33f)*4,0,1)*1.1f*expf(-u*.9f);}
static float dtunel(V q){float h=q.y-OP.y+.62f*SP;float rho=sqrtf(q.x*q.x+q.z*q.z);float n=fbm(v(q.x*4,q.y*3-TS*1.6f,q.z*4),3);return .02f+ss(.75f,.1f,rho)*cl((n-.42f)*4,0,1)*.42f*expf(-p2(h/.40f));}
// ---------- cor de cada superfície
static V estudio(V d){V c=mixv(FOGC,VCO,ss(-.6f,.7f,d.y+.35f*(fbm(add(mul(d,2.1f),v(3,1,TS*.03f)),3)-.5f)));return c;}
static V envg(V d){V c=mixv(v(.006f,.022f,.036f),v(.10f,.42f,.58f),ss(-.5f,.8f,d.y));for(int i=0;i<NPN;i++){V l=norm(PN[i].c);c=add(c,mul(PN[i].cor,.22f*ss(.90f,.96f,dot(d,l))));}return c;}
static V sombreia(V p,V d,float t,int m){float e=fmaxf(.0010f,t*.0007f);V n;float mk=0;int gelo=0;
 if(m==M_CHAO){float g=fmaxf(GS/(GN-1)*.8f,t*.0012f);float h=alt(p.x,p.z,&mk);n=norm(v(-(alt(p.x+g,p.z,0)-h)/g,1,-(alt(p.x,p.z+g,0)-h)/g));if(fX==1)n=norm(add(n,mul(normal(p,.01f),.6f)));}else if(m==M_GELO&&fC){float g=fmaxf(GS/(GN-1)*.8f,t*.0012f);n=normal(p,g);alt(p.x,p.z,&mk);}else n=normal(p,e*1.2f);
 Mat a;int k=MT_ROCHA;V q=p;float fr=1;V so=z0;
 if(m==M_BRANCO||m==M_COBRE||m==M_ALU||m==M_PRETO||m==M_OURO||m==M_PAINEL){V w=sub(p,NO);q=fX==8?mul(v(dot(w,NX),dot(w,NY),dot(w,NZ)),1/NS):fX==6?p:mul(sub(p,OP),1/SP);fr=fX==8?NS:fX==6?1:SP;}
 switch(m){
  case M_CHAO:case M_PEDRA:if(GT==1){a=mt_material(MT_GELO,mul(p,.8f));float f=fbm(mul(p,1.7f),4);if(m==M_PEDRA)mk=.12f;a.cor=mul(mixv(v(.62f,.70f,.78f),v(.36f,.155f,.075f),cl(mk*1.45f-.05f+.25f*(f-.5f),0,1)),.62f+.75f*f);a.rug=mx(.34f,.75f,f);a.forca=.034f;gelo=1;}
   else if(GT==3){a=mt_material(k,mul(p,.55f));a.cor=mixv(mul(a.cor,.62f),v(.62f,.57f,.48f),.65f*ss(.1f,.5f,mk)*(1-ss(.6f,1,mk)));a.rug=.75f;a.emis=mul(v(2.3f,.80f,.20f),p2(ss(.45f,1.f,mk))*CALOR*(.55f+.45f*sinf(TS*1.7f+p.x*1.3f+p.z)));}
   else{if(m==M_PEDRA)q=add(p,v(IDN*13,IDN*5,IDN*9));a=mt_material(k,mul(q,.6f));a.cor=had(a.cor,fX==1?v(.70f,.72f,.78f):v(.58f,.72f,.86f));float se=ss(.55f,.95f,n.y)*mk;a.cor=mixv(a.cor,fX==1?v(.46f,.30f,.15f):v(.50f,.50f,.47f),se*(m==M_CHAO?.72f:.25f));a.rug=.85f;a.forca*=1.1f;}break;
  case M_GELO:case M_PAREDE:case M_MURO:{gelo=2;V s=m==M_PAREDE?v(p.x,p.y-TR_,p.z):p;q=s;a=mt_material(MT_GELO,mul(s,.7f));float f=fbm(mul(s,2.3f),4),ca=ss(.42f,.62f,noise(v(1,s.y*(m==M_MURO?7.f:2.6f)+.6f*f,2)));a.cor=mixv(v(.16f,.40f,.58f),v(.72f,.87f,.95f),cl(f*1.2f-.25f+.35f*ca,0,1));a.rug=.12f+.35f*f;a.forca=fX==4?.0045f:.012f;if(m==M_MURO){a.cor=mixv(v(.25f,.50f,.68f),v(.80f,.91f,.97f),cl(f*.8f+.4f*ca-.1f,0,1));a.rug=.5f;}
   if(m==M_PAREDE){float d2,b=mt_celula(mul(s,7),&d2,0);so=add(so,mul(v(.5f,.8f,.9f),.08f*ss(.16f,.08f,b)));}break;}
  case M_BRANCO:k=MT_TINTA;a=mt_material(k,q);if(fX!=8&&fabsf(q.y-.12f)<.035f)a.cor=v(.75f,.22f,.05f);break;
  case M_COBRE:k=MT_OURO;a=mt_material(k,mul(q,1.6f));a.cor=v(.90f,.44f,.24f);if(fX==6){k=MT_BORRACHA;a=mt_material(k,q);a.cor=v(.52f,.05f,.03f);a.rug=.35f;break;}a.forca=.006f;a.rug=.22f+.2f*noise(mul(q,14));a.emis=mul(v(5.5f,1.25f,.22f),CALOR*p2(ss(-.46f,-.74f,q.y)));break;
  case M_OURO:k=MT_OURO;a=mt_material(k,mul(q,.8f));a.forca=.012f;break;
  case M_PRETO:k=MT_BORRACHA;a=mt_material(k,q);a.cor=v(.05f,.05f,.056f);break;
  case M_ALU:k=MT_ALUMINIO;a=mt_material(k,q);break;
  case M_PAINEL:{k=MT_BORRACHA;a=mt_material(k,q);float gx=fabsf(q.x*11-floorf(q.x*11)-.5f),gy=fabsf(q.y*11-floorf(q.y*11)-.5f);a.cor=mixv(v(.020f,.035f,.11f),v(.32f,.33f,.36f),fmaxf(ss(.44f,.47f,gx),ss(.44f,.47f,gy)));a.rug=.16f;a.metal=.35f;a.forca=0;break;}
  case M_LENTE:return mul(v(5.0f,6.2f,6.8f),1);
  case M_CHAM:a=mt_material(k,mul(p,1.1f));{float f=fbm(mul(p,3.3f),4);if(fX==2)a.cor=mul(mixv(v(.62f,.55f,.44f),v(.88f,.84f,.74f),f),.55f+.6f*f);else a.cor=mixv(mul(a.cor,.42f),v(.52f,.24f,.06f),ss(.52f,.72f,f)*.8f);a.forca=.05f;if(fX==1)for(int i=0;i<NCH;i++){float h=(p.y-CHM[i].y)/CHH[i],r=hypotf(p.x-CHM[i].x,p.z-CHM[i].z);a.emis=add(a.emis,mul(v(3.6f,1.0f,.18f),ss(.965f,1.0f,h)*ss(CHR[i]*.42f,CHR[i]*.10f,r)));}}break;
  case M_VERME:k=MT_BORRACHA;a=mt_material(k,p);a.cor=mul(v(.80f,.76f,.68f),.75f+.4f*IDN);a.rug=.5f;a.forca=0;break;
  case M_PLUMA:k=MT_BORRACHA;a=mt_material(k,p);a.cor=mixv(v(.85f,.045f,.03f),v(.60f,.02f,.05f),IDN);a.rug=.4f;a.forca=0;a.emis=v(.035f,.003f,.003f);break;
  case M_ARAME:{k=MT_ALUMINIO;a=mt_material(k,mul(p,1));float r=len(p),c=QTE*expf(-p2(r/.26f));a.forca=.001f;a.rug=.30f;a.cor=mixv(v(.70f,.70f,.72f),v(.22f,.12f,.10f),c);a.emis=add(mul(v(6.5f,1.15f,.10f),powf(c,1.6f)),mul(v(3,2.0f,.7f),powf(c,6)));break;}
  case M_MONTE:{float y=fmodf(IDN,1.0001f);a=mt_material(k,mul(add(p,v(0,floorf(IDN+.15f)*3,0)),2.2f));float ne=ss(.30f,.62f,p.y-floorf(IDN+.15f)+.35f*(fbm(mul(p,7),3)-.5f))*ss(.32f,.62f,n.y);(void)y;a.cor=mixv(mul(a.cor,.85f),v(.86f,.90f,.95f),ne);a.rug=mx(.85f,.5f,ne);a.forca=.02f;break;}
  case M_MICRO:{k=MT_BORRACHA;a=mt_material(k,p);V c=IDN<.45f?v(.10f,.75f,.66f):IDN<.8f?v(.95f,.46f,.12f):v(.55f,.80f,.25f);float nv=cl(-dot(n,d),0,1);a.cor=mul(c,.55f);a.rug=.22f;a.forca=0;a.emis=add(mul(c,.50f*powf(1-nv,1.6f)+.05f),mul(c,.55f*powf(nv,5)*(.7f+.3f*sinf(TS*2.4f+IDN*40))));break;}
  case M_GOTA:{float nv=cl(-dot(n,d),0,1);V u,c;mt_refrata(d,n,1/1.33f,&u);u=norm(mad(u,n,-.9f));c=mul(mixv(v(.004f,.020f,.034f),v(.16f,.60f,.80f),p2(ss(.55f,-.75f,n.y+.25f*u.x))),1.3f);c=add(c,mul(v(.20f,.65f,.85f),.8f*powf(1-nv,3)));float f=mt_fresnel_agua(nv,1.33f);V r=mad(d,n,-2*dot(d,n));V re=envg(r);for(int i=0;i<NPN;i++)re=add(re,mul(PN[i].cor,mt_reflexo(&PN[i],p,r,.05f)*1.2f));return add(mul(c,(1-f)*(.55f+.45f*nv)),mul(re,f+.05f));}
  default:a=mt_material(k,p);}
 float dist=len(sub(p,P));if(a.forca>0&&dist<26)n=mt_relevo(k,q,n,a.forca*(1-.8f*ss(4,24,dist)),fmaxf(.0010f,dist*.0008f/fr));
 if(dot(n,d)>0)n=norm(mad(n,d,-1.05f*dot(n,d)));
 float es=fX==5||fX==7?.6f:1,oc=oclusao(p,n,es),sp[2]={1,1},sl[6]={1,1,1,1,1,1};V o=mad(p,n,.006f+.0008f*t);
 if(NPN>0&&(SOMB&4)){V l=sub(PN[0].c,p);float r=len(l);sp[0]=sombra(o,mul(l,1/r),fminf(r,3.5f),6);}
 for(int i=0;i<NLP&&i<2;i++)if(SOMB&(1<<(i*3))){V l=sub(LP[i].p,p);float r=len(l);l=mul(l,1/r);sl[i]=(dot(n,l)>0&&-dot(l,LP[i].dir)>LP[i].cone)?sombra(o,l,r-(fS&&i==0?.30f*SP+.1f:.05f),10):0;}
 V c=mt_ilumina(a,p,n,d,PN,NPN,sp,LP,NLP,sl,CIMA,BAIXO,oc);c=add(c,so);
 if(SOMB&2){float nl=dot(n,SUN);if(nl>0){float s=sombra(o,SUN,14,9);if(s>0)c=add(c,mul(had(SUNC,add(mul(a.cor,1-a.metal),mul(mixv(v(.04f,.04f,.04f),a.cor,a.metal),mt_ggx(n,SUN,mul(d,-1),fmaxf(a.rug,.25f))*3.1f))),nl*s));}}
 if(gelo==2)for(int i=0;i<NLP;i++){V l=sub(LP[i].p,p);float r2=dot(l,l);c=add(c,had(had(LP[i].cor,v(.10f,.42f,.62f)),mul(v(1,1,1),.050f/(r2+.35f)*(.4f+.6f*oc))));} // luz que entra no gelo
 if(gelo==1&&GLOW>0){float g=fbm(mul(p,.8f),3),g2=noise(mul(p,9));c=add(c,mul(mixv(v(.09f,.62f,.34f),v(.20f,.62f,.62f),ss(.35f,.65f,g)),GLOW*(.04f+2.3f*g*g*g+.18f*g2*g)*(1-.86f*cl(mk*1.5f,0,1))*oc*(.35f+.65f*cl(.5f+.5f*dot(n,v(-.5f,.6f,-.4f)),0,1))));}
 return c;}
static V cena(V p,V d,float*zt){int m;float t;V c;
 if(MODE==1||MODE==10||MODE==24)return mundos(p,d,zt); if(MODE==2)return corte(p,d,zt); if(MODE==14)return colunas(p,d,zt);
 float tm=fT&&!AGUA?70:AGUA?22:MODE==21?34:14;t=marcha(p,d,.03f,tm,fX==5?300:fT&&!AGUA?460:fT?220:130,&m);
 if(MODE==22){V b=fatia(p,d,zt);if(t>0&&t<*zt){*zt=t;return sombreia(mad(p,d,t),d,t,m);}return b;}
 if(t>0){*zt=t;c=sombreia(mad(p,d,t),d,t,m);}
 else if(AGUA){*zt=tm;c=z0;t=tm;}
 else if(fX==4||fX==5||fX==6||fX==3){*zt=20;return estudio(d);}
 else return mundos(p,d,zt);
 if(AGUA){V a=mt_absorve(ABS,t);float f=1-expf(-FOGK*t);V fg=mul(FOGC,.55f+.75f*ss(-.8f,.8f,d.y));c=add(had(c,a),mul(fg,f));}
 return c;}
// ---------- flocos, poeira e bolhas (tipo 0 = ponto, 1 = floco de gelo com seis braços, 2 = bolha)
static void flocos(float*im,const float*z,int W,int H,int N,float B9,V vel,float tam,V cor,int tipo,int sem){float g=1/px,K=W/1080.f;for(int i=0;i<N;i++){V q=v(h01(i,1,sem)*B9+vel.x*TS+.12f*sinf(TS*.9f+i)-P.x,h01(i,2,sem)*B9+vel.y*TS*(.7f+.6f*h01(i,7,sem))-P.y,h01(i,3,sem)*B9+vel.z*TS+.12f*cosf(TS*.7f+i*2)-P.z);q.x-=B9*floorf(q.x/B9)+B9/2;q.y-=B9*floorf(q.y/B9)+B9/2;q.z-=B9*floorf(q.z/B9)+B9/2;float ww=dot(q,F);if(ww<.22f)continue;float x=W*.5f+dot(q,R)/ww*g,y=H*.5f-dot(q,U)/ww*g;int xi=x,yi=y;if(xi<-40||yi<-40||xi>=W+40||yi>=H+40)continue;int xc=cl(xi,0,W-1),yc=cl(yi,0,H-1);if(z[yc*W+xc]<ww)continue;V wp=add(P,q);
   V L_=mul(CIMA,1.4f);for(int k=0;k<NLP;k++){V l=sub(LP[k].p,wp);float r2=dot(l,l);l=mul(l,1/sqrtf(r2+1e-9f));float cn=LP[k].cone<=-1?1:ss(LP[k].cone,mx(LP[k].cone,1,.35f),-dot(l,LP[k].dir));L_=mad(L_,LP[k].cor,cn*.16f/(r2+.10f));}
   float r=tam*(.45f+.9f*h01(i,4,sem))/ww*g,fd=ss(B9*.5f,B9*.3f,ww);V c=had(had(L_,cor),mul(v(1,1,1),fd));float mxc=fmaxf(c.x,fmaxf(c.y,c.z));if(mxc>2.6f)c=mul(c,2.6f/mxc);
   if(tipo==1&&r>3.2f*K){r=fminf(r,46*K);float a0=6.283f*h01(i,5,sem)+TS*(h01(i,6,sem)-.5f)*2,ach=.35f+.65f*fabsf(sinf(TS*(.6f+h01(i,8,sem))+i)),bl=.55f+.05f*r;for(int b=0;b<6;b++){float a=a0+b*1.0472f,cx=cosf(a),sy=sinf(a)*ach;linha(im,W,H,x,y,x+r*cx,y+r*sy,bl,mul(c,.8f));if(r>7*K)for(int s=-1;s<=1;s+=2){float a2=a+s*1.0472f*.95f;float ox=x+r*.55f*cx,oy=y+r*.55f*sy;linha(im,W,H,ox,oy,ox+r*.34f*cosf(a2),oy+r*.34f*sinf(a2)*ach,bl*.85f,mul(c,.6f));}}}
   else if(tipo==2&&r>2.5f*K){for(int j=0;j<18;j++){float a=j*.349f,a2=(j+1)*.349f;linha(im,W,H,x+r*cosf(a),y+r*sinf(a),x+r*cosf(a2),y+r*sinf(a2),.8f*K+.2f,mul(c,.35f+.5f*fmaxf(0,-sinf(a))));}ponto(im,W,H,x-r*.35f,y-r*.4f,1.3f*K+.3f,c);}
   else ponto(im,W,H,x,y,cl(r*.6f,.85f*K,5*K),mul(c,cl(r/(1.2f*K),.15f,1)*.8f));}}
typedef struct{int id;V p;}Rot;static Rot RT[8];static int NRT;static void rotu(int id,V p){RT[NRT++]=(Rot){id,p};}
static Lamp lampada(V p,V alvo,float cone,V cor){Lamp l={p,norm(sub(alvo,p)),cone,cor};return l;}
static void ajusta(float e){float rd=M_PI/180;fT=fC=fS=fX=fPed=AGUA=PATAS=NPN=NLP=SOMB=NBO=NCH=NRT=0;DV=0;FOC=ABE=0;GE=0;NEBU=.50f;GLOW=0;CALOR=0;CABO=0;FURO=0;TX=TZ=0;SP=1;DENS=1;PAS=MODE==3?.52f:MODE<7?.27f:.68f;OP=z0;NS=1;NO=z0;NX=v(1,0,0);NY=zz;NZ=v(0,0,1);FOGK=0;VCO=z0;VT0=.2f;VT1=8;VN_=26;SUNC=v(2.1f,2.0f,1.88f);SUN=norm(v(.6f,.4f,.7f));CIMA=v(.02f,.024f,.03f);BAIXO=v(.01f,.012f,.015f);CG=MT_COR_FRIA;CG.expo=1.12f;TR_=0;jrot=2.2f;
 float ca=C_*rd,cb=B_*rd;P=v(A*cosf(cb)*sinf(ca),A*sinf(cb),A*cosf(cb)*cosf(ca));V lado=v(cosf(ca),0,-sinf(ca));(void)lado;
 #define FUNDAO(t9) {AGUA=1;fT=1;relevo(t9);FOGC=v(.0045f,.020f,.032f);ABS=v(.16f,.055f,.042f);FOGK=.13f;CIMA=v(.012f,.036f,.050f);BAIXO=v(.004f,.010f,.014f);DV=dmar;VCO=v(.007f,.026f,.038f);VT1=13;}
 switch(MODE){
  case 1:{float c0=(Q->c0+Q->c1)*.5f*rd;GE=(137+F_)*rd-c0;olhar(P,v(0,.30f,0),D_*rd,zz);bola(z0,1,1);V f0=v(-sinf(c0),0,-cosf(c0)),r0=v(cosf(c0),0,-sinf(c0));bola(add(mul(f0,15),add(mul(r0,2.9f),v(0,5.1f,0))),4.6f,0);float s=c0+E_*rd;SUN=norm(v(sinf(s),.32f,cosf(s)));CG=MT_COR_NEUTRA;CG.expo=1.15f;break;}
  case 2:{GE=(137-45)*rd;V al=mixv(norm(v(.78f,.30f,.62f)),v(.05f,.12f,0),ss(.10f,.95f,PROG));olhar(P,al,D_*rd,zz);SUN=norm(v(.30f,.55f,.85f));CG=MT_COR_NEUTRA;CG.expo=1.1f;rotu(9,v(.952f*cosf(.55f),.952f*sinf(.55f),0));rotu(10,v(0,.992f*sinf(.95f),.992f*cosf(.95f)));rotu(11,v(.30f,-.55f,0));break;}
  case 3:{fT=1;relevo(1);fS=1;PATAS=1;fPed=1;float h=alt(0,0,0);OP=v(0,h+.80f-.05f*TS*.3f,0);P=add(P,v(0,h,0));olhar(P,v(0,h+.78f,0),D_*rd,zz);float s=E_*rd;SUN=norm(v(sinf(s),.26f,cosf(s)));SUNC=v(1.55f,1.38f,1.20f);SOMB=2;CALOR=.6f+.4f*ss(0,1.5f,TS);LP[0]=(Lamp){v(0,h+.08f,0),v(0,-1,0),-1,mul(v(3.4f,1.0f,.25f),.35f*CALOR)};NLP=1;DV=dbafo;VCO=v(.30f,.33f,.37f);VT1=6;VN_=30;NPN=1;PN[0]=mt_painel(v(-3.2f*cosf(ca),2.6f,3.2f*sinf(ca)),v(0,.8f,0),1.2f,1.2f,v(.55f,.8f,1.2f));FOC=len(sub(P,OP));ABE=5;break;}
  case 4:{fT=1;relevo(1);float z=A,x=B_;P=v(x,mx(3.2f,2.2f,e)+.6f*alt(x,z,0),z);olhar(P,add(P,v(sinf(ca),E_,cosf(ca))),D_*rd,zz);SUN=norm(v(-.62f,.42f,.52f));SUNC=v(2.1f,1.85f,1.6f);SOMB=2;CIMA=v(.040f,.052f,.080f);break;}
  case 5:{fT=1;relevo(1);P=v(A,alt(A,B_,0)+1.7f,B_);olhar(P,add(P,v(sinf(ca),E_,cosf(ca))),D_*rd,zz);V j=norm(v(sinf(F_*rd),.34f,cosf(F_*rd)));bola(add(P,mul(j,1000)),1000*sinf(6.1f*rd),0);V r0=norm(cross(j,zz));V l=norm(add(j,add(mul(r0,.030f),v(0,-.165f,0))));(void)l;l=norm(add(j,add(mul(r0,-.135f),v(0,.02f,0))));l=norm(add(j,add(mul(r0,.07f),v(0,.150f,0))));bola(add(P,mul(l,900)),900*sinf(.26f*rd),2);rotu(0,add(P,mul(l,900)));rotu(1,add(P,mul(j,1000)));jrot=2.2f+TS*.03f;SUN=norm(add(mul(j,-.55f),add(mul(r0,.75f),v(0,.42f,0))));SUNC=v(2.4f,2.15f,1.9f);SOMB=2;break;}
  case 6:{fT=1;relevo(1);P=v(A,alt(A,B_,0)+1.25f,B_);olhar(P,add(P,v(sinf(ca),E_,cosf(ca))),D_*rd,zz);V j=norm(v(sinf(F_*rd),.40f,cosf(F_*rd)));bola(add(P,mul(j,1000)),1000*sinf(6.1f*rd),0);V r0=norm(cross(j,zz));SUN=norm(add(mul(j,.80f),add(mul(r0,-.55f),v(0,-.25f,0))));SUNC=v(1.6f,1.3f,1.1f);GLOW=.60f*ss(-.4f,1.6f,TS);CIMA=v(.012f,.018f,.026f);BAIXO=v(.002f,.004f,.004f);CG.expo=1.25f;break;}
  case 7:{fX=7;fS=1;SP=.42f;CABO=.3f;TR_=TS*1.05f+3;CALOR=1.1f;TX=.03f*sinf(TS*1.7f);TZ=.03f*cosf(TS*1.3f);olhar(P,v(0,mx(.02f,-.06f,e),0),D_*rd,zz);LP[0]=(Lamp){v(0,-.40f,0),v(0,-1,0),-1,v(.80f,.27f,.08f)};for(int i=0;i<3;i++){float a=i*2.094f+.5f;LP[1+i]=(Lamp){v(.13f*cosf(a),-.13f,.13f*sinf(a)),norm(v(cosf(a),-.4f,sinf(a))),-.2f,v(.42f,.62f,.72f)};}LP[4]=(Lamp){add(P,add(mul(R,.12f),v(0,.10f,0))),zz,-1,v(.34f,.42f,.50f)};NLP=5;CIMA=v(.010f,.030f,.045f);BAIXO=v(.02f,.02f,.02f);DV=dtunel;VCO=v(.03f,.05f,.06f);VT0=.05f;VT1=2.4f;VN_=24;FOC=len(P);ABE=4;break;}
  case 8:{fX=5;olhar(P,v(.02f,mx(1.15f,1.72f,e),0),D_*rd,zz);P=add(P,v(0,mx(1.0f,1.75f,e),0));olhar(P,v(.02f,mx(1.2f,1.72f,e),0),D_*rd,zz);FOGC=v(.012f,.020f,.036f);VCO=v(.045f,.085f,.13f);NPN=2;PN[0]=mt_painel(v(-3.6f,4.5f,3.2f),v(0,1.5f,0),1.8f,1.8f,v(5.2f,4.4f,3.5f));PN[1]=mt_painel(v(3.8f,2.0f,-1.8f),v(0,1.6f,0),1.0f,2.2f,v(1.5f,3.0f,4.6f));SOMB=4;CIMA=v(.13f,.16f,.21f);BAIXO=v(.05f,.055f,.07f);rotu(2,v(-.80f,2.5f,.1f));rotu(3,v(.98f,1.4f,.36f));CG=MT_COR_NEUTRA;CG.expo=1.1f;break;}
  case 9:{fX=4;P=add(P,v(0,.40f,0));olhar(P,v(0,mx(.50f,.36f,e),0),D_*rd,zz);FOGC=v(.004f,.014f,.024f);VCO=v(.020f,.095f,.15f);NPN=2;PN[0]=mt_painel(v(-2.6f,1.8f,1.6f),v(0,.4f,0),.9f,1.3f,v(3.0f,4.6f,5.4f));PN[1]=mt_painel(v(2.8f,.4f,-2.0f),v(0,.4f,0),.7f,1.4f,v(3.8f,1.9f,.9f));CIMA=v(.05f,.14f,.20f);BAIXO=v(.008f,.03f,.045f);LP[0]=(Lamp){v(.3f,1.9f,-.9f),v(0,-1,0),-1,v(1.2f,3.0f,3.8f)};NLP=1;FOC=A-.02f;ABE=17;break;}
  case 10:{float a=(E_+0)*rd;V jd=v(sinf(a),.10f,cosf(a));olhar(P,v(0,.42f,0),D_*rd,zz);bola(z0,.80f,1);BO[0].eixo=norm(jd);float o=sinf(TS*2.7f-.9f);BO[0].est=1+.115f*(o*.5f+.5f);CALOR=.12f+.62f*ss(.8f,DUR-.5f,TS)*(.7f+.3f*o);GE=(137+TS*9)*rd-ca;bola(mul(norm(jd),11),3.7f,0);jrot=2.2f+TS*.10f;SUN=norm(v(.75f,.35f,.62f));SUNC=v(1.75f,1.62f,1.5f);CG=MT_COR_NEUTRA;CG.expo=1.12f;break;}
  case 11:{fX=6;float o=.5f-.5f*cosf(TS*4.1f),b=mx(.10f,.98f,o);DOBRA_A=v(-.62f*cosf(b),-.62f*sinf(b)+.0f,0);DOBRA_B=v(.62f*cosf(b),-.62f*sinf(b),0);QTE=cl(ss(.5f,3.4f,TS)*(.88f+.12f*o),0,1);P=add(P,v(0,-.12f,0));olhar(P,v(0,-.16f,0),D_*rd,zz);FOGC=v(.012f,.010f,.012f);VCO=v(.050f,.040f,.045f);NPN=2;PN[0]=mt_painel(v(-2.4f,2.6f,2.2f),z0,1.1f,1.1f,v(3.6f,3.9f,4.4f));PN[1]=mt_painel(v(2.8f,.8f,-1.8f),z0,.6f,1.6f,v(4.4f,2.3f,1.2f));SOMB=4;LP[0]=(Lamp){v(0,.10f,.14f),zz,-1,mul(v(1.7f,.42f,.08f),QTE*QTE*.8f)};LP[1]=(Lamp){add(P,v(.8f,1.2f,-1.6f)),zz,-1,v(5.5f,5.6f,6.0f)};NLP=2;CIMA=v(.14f,.14f,.16f);BAIXO=v(.05f,.04f,.04f);CG=MT_COR_QUENTE;CG.expo=1.1f;FOC=A;ABE=9;break;}
  case 12:{FUNDAO(4);fT=0;fC=1;HT=2.1f;fS=1;CABO=1;FURO=.46f;OP=v(0,mx(2.75f,.55f,PROG*(2-PROG)),0);TX=.05f*sinf(TS*.9f);CALOR=.35f;olhar(P,v(0,mx(1.35f,.85f,e),0),D_*rd,zz);VN_=48;LP[0]=lampada(add(OP,v(0,-.78f,0)),add(OP,v(.15f,-4,.1f)),.80f,v(9,11.5f,12.5f));LP[1]=(Lamp){add(OP,v(0,-.42f,0)),v(0,-1,0),-1,v(1.6f,2.5f,2.9f)};LP[2]=(Lamp){v(0,3.0f,0),v(0,-1,0),-1,v(.6f,1.7f,2.3f)};NLP=3;DENS=.45f;FOGC=v(.0018f,.009f,.015f);CIMA=v(.004f,.014f,.022f);BAIXO=v(.008f,.028f,.040f);break;}
  case 13:{FUNDAO(4);fT=0;fC=1;HT=2.2f;olhar(P,add(P,v(sinf(ca)*-1,E_,-cosf(ca))),D_*rd,zz);LP[0]=lampada(add(P,add(mul(R,-1.1f),v(0,-.9f,0))),add(P,add(mul(F,5),v(0,1.7f,0))),.62f,v(17,21,23));LP[1]=(Lamp){add(P,add(mul(F,4.2f),add(mul(R,.9f),mul(U,-.2f)))),zz,-1,v(1.3f,3.6f,4.6f)};NLP=2;SOMB=1;DENS=.40f;FOGC=v(.002f,.010f,.017f);CIMA=v(.007f,.028f,.042f);FOC=3.2f;ABE=6;break;}
  case 14:{float y=B_;P=v(A*sinf(ca),y,A*cosf(ca));olhar(P,v(C_>90?0:F_,y+E_,0),D_*rd,zz);for(int i=1;i<=9;i++)if(i==1||i==9)rotu(i==1?4:5,v(i==1?-1.45f:2.15f,i==1?-1.75f:-4.6f,1.0f));CG=MT_COR_NEUTRA;CG.expo=1.12f;break;}
  case 15:{FUNDAO(2);fT=0;fS=1;CABO=1;SP=.9f;TX=.07f*sinf(TS*.8f);TZ=.06f*cosf(TS*.6f);CALOR=.12f;olhar(P,v(0,mx(-.55f,-.2f,e),0),D_*rd,zz);LP[0]=lampada(v(0,-.70f,0),v(.2f,-5,.1f),.84f,v(15,19,21));LP[1]=(Lamp){v(0,-.30f,.0f),v(0,-1,0),-1,v(1.0f,1.6f,1.9f)};NLP=2;NPN=1;PN[0]=mt_painel(add(P,add(mul(R,-2.2f),v(0,2.4f,0))),z0,.8f,.8f,v(.8f,2.0f,2.8f));DV=dagua;VCO=v(.008f,.034f,.050f);VT1=11;VN_=48;break;}
  case 16:{FUNDAO(2);fPed=1;float h=alt(B_,C_,0);P=v(B_,h+A,C_-1.1f*TS*.4f);olhar(P,v(B_+.4f,h-.3f,C_-3.4f),D_*rd,zz);LP[0]=lampada(add(P,add(mul(R,.7f),mul(U,.6f))),add(P,mul(F,6)),.70f,v(30,36,37));NLP=1;SOMB=1;DENS=.55f;FOGK=.20f;ABS=v(.22f,.085f,.066f);break;}
  case 17:{FUNDAO(2);fX=1;NCH=4;float X[4]={-.35f,.95f,-1.45f,.35f},Z[4]={-.2f,-1.1f,-1.5f,-2.6f},H_[4]={2.5f,1.75f,1.9f,3.2f},R_[4]={.40f,.30f,.32f,.46f};for(int i=0;i<4;i++){CHM[i]=v(X[i],alt(X[i],Z[i],0)-.15f,Z[i]);CHR[i]=R_[i];CHH[i]=H_[i];}float h=alt(0,1,0);P=add(P,v(0,h,0));olhar(P,v(0,h+mx(1.25f,1.75f,e),-.6f),D_*rd,zz);LP[0]=lampada(add(P,add(mul(R,-1.5f),mul(U,1.0f))),v(-.1f,h+1.1f,-.6f),.72f,v(46,42,36));LP[1]=lampada(add(P,add(mul(R,1.8f),mul(U,.2f))),v(.2f,h+.6f,-.6f),.66f,v(20,26,28));LP[2]=(Lamp){add(CHM[0],v(0,CHH[0]+.25f,0)),zz,-1,v(1.6f,.55f,.16f)};NLP=3;SOMB=1;FOGC=v(.012f,.088f,.112f);FOGK=.15f;ABS=v(.11f,.040f,.034f);CIMA=v(.03f,.085f,.10f);DV=dfumo;VCO=v(.016f,.050f,.060f);VN_=44;VT1=11;CG=MT_COR_NEUTRA;CG.expo=1.15f;break;}
  case 18:{float XP=F_,ZP=F_*.7f+3;fT=1;relevo(2);fX=3;float h=alt(XP,ZP,0);V al=v(XP,h+.10f,ZP);P=add(al,P);olhar(P,al,D_*rd,zz);AGUA=1;FOGC=v(.030f,.052f,.050f);ABS=v(.05f,.03f,.03f);FOGK=.10f;LP[0]=(Lamp){add(al,v(-1.2f,1.5f,-.6f)),z0,-1,v(5.0f,5.6f,5.2f)};LP[1]=(Lamp){add(al,v(1.4f,.8f,-1.4f)),z0,-1,v(5.5f,2.6f,.9f)};NLP=2;SOMB=1;CIMA=v(.05f,.075f,.075f);BAIXO=v(.02f,.02f,.018f);FOC=A;ABE=16;CG=MT_COR_NEUTRA;CG.expo=1.15f;break;}
  case 19:{float XP=F_,ZP=F_*.7f+3;FUNDAO(2);fPed=1;fS=1;CABO=1;SP=.8f;float h=alt(XP,ZP,0);OP=v(XP,h+1.75f+.08f*sinf(TS*.8f),ZP);TX=.04f*sinf(TS*.7f);P=add(P,v(XP,h,ZP));olhar(P,v(XP,h+1.0f,ZP),D_*rd,zz);VN_=48;LP[0]=lampada(add(OP,v(0,-.62f,0)),add(OP,v(.3f,-3,.5f)),.50f,v(17,20,21));LP[1]=(Lamp){add(OP,v(0,-.3f,0)),zz,-1,v(.9f,1.3f,1.5f)};LP[2]=lampada(add(P,add(mul(R,2.6f),mul(U,2.6f))),v(XP,h,ZP),.70f,v(9,15,19));NLP=3;SOMB=1;break;}
  case 20:{float XP=F_,ZP=F_*.7f+3;FUNDAO(3);float h=alt(XP,ZP,0);P=add(P,v(XP,h,ZP));olhar(P,v(XP,h+E_,ZP),D_*rd,zz);CALOR=mx(.08f,.46f,ss(0,2.2f,TS));LP[0]=lampada(add(P,add(mul(R,-1.6f),mul(U,1.6f))),v(XP,h,ZP),.72f,v(17,22,25));NLP=1;SOMB=1;for(int i=0;i<4;i++){float bm=0;V bq=v(XP,h,ZP);float ox=XP+(i&1?1.1f:-1.1f),oz=ZP+.6f-(i>>1)*2.4f;for(int j=0;j<140;j++){float m9,x9=ox+(h01(j,i,3)-.5f)*2.2f,z9=oz+(h01(j,i,4)-.5f)*2.2f,h9=alt(x9,z9,&m9);if(m9>bm){bm=m9;bq=v(x9,h9+.28f,z9);}}LP[NLP++]=(Lamp){bq,zz,-1,mul(v(2.6f,1.05f,.32f),bm*ss(-.3f,1.8f,TS)*(.85f+.15f*sinf(TS*1.9f+i)))};}DV=dseep;VCO=v(.010f,.022f,.028f);VN_=40;VT1=10;FOGC=v(.003f,.016f,.025f);CG=MT_COR_NEUTRA;CG.expo=1.2f;break;}
  case 21:{fX=8;NZ=norm(v(.30f,-.05f,-.95f));NX=norm(cross(v(.12f,1,.0f),NZ));NY=cross(NZ,NX);NS=1;olhar(P,v(0,E_,0),D_*rd,zz);V f0=NZ;V r0=norm(cross(f0,zz));bola(add(mul(f0,120),add(mul(r0,mx(-13,-9,e)),v(0,24,0))),15,0);bola(add(mul(f0,100),add(mul(r0,14),v(0,38,0))),1.5f,1);GE=1.5f;SUN=norm(v(.42f,.55f,.80f));SUNC=v(3.0f,2.8f,2.5f);SOMB=2;NPN=1;PN[0]=mt_painel(v(-5,-1,-2),z0,2.6f,2.6f,v(1.2f,.85f,.65f));CIMA=v(.02f,.022f,.03f);CG=MT_COR_NEUTRA;CG.expo=1.1f;rotu(6,add(mul(f0,100),add(mul(r0,14),v(0,38,0))));break;}
  case 22:{relevo(1);fX=8;NS=.20f;NO=v(mx(-.95f,.85f,PROG),.95f,.15f);NZ=norm(v(.35f,-.93f,.1f));NX=norm(cross(v(.35f,.1f,1),NZ));NY=cross(NZ,NX);P=v(A*sinf(ca),B_,A*cosf(ca));olhar(P,v(0,E_,0),D_*rd,zz);bola(v(9,14,-46),5.2f,0);SUN=norm(v(-.5f,.55f,.65f));SUNC=v(2.6f,2.4f,2.2f);SOMB=0;SUNC=v(2.4f,2.2f,2.0f);RC=TS*1.55f+.2f;NPN=1;PN[0]=mt_painel(v(-2,3,3),NO,1.5f,1.5f,v(5,4.6f,4.2f));CIMA=v(.10f,.12f,.15f);CG=MT_COR_NEUTRA;CG.expo=1.1f;rotu(7,v(-.05f,-3.95f,0));rotu(8,v(-.62f,-1.55f,0));break;}
  case 23:{float XP=F_,ZP=F_*.7f+3;FUNDAO(2);fPed=1;fX=2;NCH=5;float X[5]={-1.6f,-.7f,1.7f,2.5f,-2.7f},Z[5]={-1.6f,-2.8f,-2.1f,-3.6f,-3.4f},H_[5]={2.1f,3.1f,1.7f,3.6f,2.6f},R_[5]={.34f,.46f,.30f,.55f,.42f};for(int i=0;i<5;i++){CHM[i]=v(XP+X[i],alt(XP+X[i],ZP+Z[i],0)-.15f,ZP+Z[i]);CHR[i]=R_[i];CHH[i]=H_[i];}float h=alt(XP,ZP,0);fS=1;CABO=1;SP=.62f;OP=v(XP+.25f,h+2.0f+.06f*sinf(TS*.9f),ZP-.5f);TX=-.05f+.03f*sinf(TS*.7f);P=add(P,v(XP,h,ZP));olhar(P,v(XP,h+mx(1.0f,1.8f,e),ZP-.9f),D_*rd,zz);VN_=48;LP[0]=lampada(add(OP,v(0,-.48f,0)),add(OP,v(-.2f,-3,-.6f)),.30f,v(17,14.5f,10.5f));LP[1]=(Lamp){add(OP,v(0,-.2f,0)),zz,-1,v(3.4f,2.8f,2.0f)};LP[2]=lampada(add(P,add(mul(R,-2.6f),mul(U,2.2f))),v(XP-.5f,h+1,ZP-2),.72f,v(26,30,30));NLP=3;SOMB=1;FOGC=v(.008f,.036f,.048f);FOGK=.12f;CG=MT_COR_QUENTE;CG.expo=1.18f;break;}
  case 24:{float c0=(Q->c0+Q->c1)*.5f*rd;GE=(120+F_)*rd-c0;olhar(P,v(0,.55f,0),D_*rd,zz);bola(z0,1,1);V f0=v(-sinf(c0),0,-cosf(c0)),r0=v(cosf(c0),0,-sinf(c0));bola(add(mul(f0,22),add(mul(r0,-3.4f),v(0,7.2f,0))),4.4f,0);float s=c0+E_*rd;SUN=norm(v(sinf(s),.12f,cosf(s)));CG=MT_COR_NEUTRA;CG.expo=1.15f;break;}
 }}
int main(int ac,char**av){int W=atoi(av[1]),H=atoi(av[2]),f0=atoi(av[3]),f1=atoi(av[4]),stp=atoi(av[5]);int SO=ac>7;JUP=carrega("jupiter.ppm");EUR=carrega("europa.ppm");
 static Shot S[64];int ns=0;{FILE*g=fopen(av[6],"r");char ln[512];while(fgets(ln,512,g)){if(ln[0]=='#')continue;float*z=(float*)&S[ns];int k=0;char*tk=strtok(ln," \t\n");while(tk&&k<16){z[k++]=atof(tk);tk=strtok(0," \t\n");}if(k==16)ns++;}fclose(g);}
 size_t N=(size_t)W*H;float*im=malloc(N*12),*z=malloc(N*4),*im2=malloc(N*12);unsigned char*o=malloc(N*3);int w=W/2,h=H/2;float*vp=malloc((size_t)w*h*12),*vt=malloc((size_t)w*h*12),*tm=malloc((size_t)w*h*12);float K=W/1080.f;
 for(int fr=f0;fr<f1;fr+=stp){float s=fr/30.f;int k=0;while(k<ns-1&&s>=S[k+1].t0-1e-4f)k++;Q=&S[k];MODE=(int)Q->mode;DUR=Q->t1-Q->t0;TS=s-Q->t0;S_=s;PROG=cl(TS/DUR,0,1);float e=mx(PROG,PROG*PROG*(3-2*PROG),.5f);
  #define I_(a) mx(Q->a##0,Q->a##1,e)
  A=I_(a);B_=I_(b);C_=I_(c);D_=I_(d);E_=I_(e);F_=I_(f);px=2*tanf(Q->fov*.5f*M_PI/180)/H;ajusta(e);
  if(SO){for(int i=0;i<NRT;i++){float x,y;if(proj(RT[i].p,W,H,&x,&y))printf("%d %d %.1f %.1f\n",fr,RT[i].id,x,y);}continue;}
  #define RAIO(X,Y) norm(add(F,add(mul(R,((X)-W*.5f)*px),mul(U,(H*.5f-(Y))*px))))
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){V d=RAIO(x+.5f,y+.5f);float t;V c=cena(P,d,&t);int i=y*W+x;im[i*3]=c.x;im[i*3+1]=c.y;im[i*3+2]=c.z;z[i]=t*dot(d,F);}
  memcpy(im2,im,N*12);
  if(!getenv("RAPIDO")){ // bordas: mais amostras só onde a cor muda de repente
   #pragma omp parallel for schedule(dynamic,4)
   for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){int i=y*W+x;float a=0;int vz[4]={i-1,i+1,i-W,i+W};
    #define TM_(j) (im2[(j)*3]+im2[(j)*3+1])*.5f/(.6f+(im2[(j)*3]+im2[(j)*3+1])*.5f)
    for(int q=0;q<4;q++)a=fmaxf(a,fabsf(TM_(i)-TM_(vz[q])));
    if(a>(MODE==3||MODE==18?.13f:MODE==17?.10f:.060f)){float sx[3]={.2f,.85f,.6f},sy[3]={.8f,.6f,.12f};V m=v(fminf(im2[i*3],9),fminf(im2[i*3+1],9),fminf(im2[i*3+2],9));int nq=a>.12f&&!(MODE==3||MODE==17||MODE==18)?3:1;for(int q=0;q<nq;q++){float t;V c=cena(P,RAIO(x+(nq==1?.95f:sx[q]),y+(nq==1?.05f:sy[q])),&t);m=add(m,v(fminf(c.x,9),fminf(c.y,9),fminf(c.z,9)));}float f=1.f/(nq+1);im[i*3]=m.x*f;im[i*3+1]=m.y*f;im[i*3+2]=m.z*f;}}}
  if(DV){
   #pragma omp parallel for schedule(dynamic,4)
   for(int y=0;y<h;y++)for(int x=0;x<w;x++){int X=x*2+1,Y=y*2+1;V d=RAIO(X,Y);float t=z[Y*W+X]/dot(d,F),T;V c=mt_vapor(P,d,VT0,fminf(t,VT1),VN_,h01(x,y,fr),DV,VCO,LP,NLP,&T);int i=(y*w+x)*3;vp[i]=c.x;vp[i+1]=c.y;vp[i+2]=c.z;vt[i]=vt[i+1]=vt[i+2]=T;}
   mt_borra(vp,tm,w,h,K*2.2f);mt_borra(vt,tm,w,h,K*2.2f);
   #pragma omp parallel for
   for(int y=0;y<H;y++)for(int x=0;x<W;x++){float gx=cl((x+.5f)*.5f-.5f,0,w-1.001f),gy=cl((y+.5f)*.5f-.5f,0,h-1.001f);int i=gx,j=gy;gx-=i;gy-=j;for(int c=0;c<3;c++){
     #define BL(q) L(L(q[(j*w+i)*3+c],q[(j*w+i+1)*3+c],gx),L(q[((j+1)*w+i)*3+c],q[((j+1)*w+i+1)*3+c],gx),gy)
     float*u=&im[(y*W+x)*3+c];*u=*u*BL(vt)+BL(vp);}}}
  float X,Y;V b1=v(.9f,.95f,1);
  if(MODE==12)flocos(im,z,W,H,900,9,v(.02f,.10f,0),.007f,b1,0,3);
  if(MODE==13){flocos(im,z,W,H,2000,7,v(.05f,.55f,.02f),.026f,v(1.6f,1.7f,1.8f),1,5);flocos(im,z,W,H,700,8,v(.03f,.42f,.02f),.006f,b1,0,6);}
  if(MODE==15)flocos(im,z,W,H,1500,10,v(.05f,2.1f,0),.008f,b1,0,7);
  if(MODE==16||MODE==19||MODE==23)flocos(im,z,W,H,900,9,v(.03f,-.05f,.02f),.006f,b1,0,9);
  if(MODE==17)flocos(im,z,W,H,700,9,v(.05f,.12f,.02f),.006f,b1,0,11);
  if(MODE==20)flocos(im,z,W,H,900,8,v(.02f,.42f,.02f),.007f,v(1.2f,.95f,.7f),0,13);
  if(MODE==18)flocos(im,z,W,H,500,3.2f,v(.05f,.05f,.03f),.006f,b1,0,15);
  if(MODE==7)flocos(im,z,W,H,420,1.9f,v(0,.95f,0),.010f,b1,2,17);
  if(MODE==6){ // partículas que descem e batem no gelo
   for(int i=0;i<150;i++){float per=.45f+.5f*h01(i,1,61),u=TS/per+h01(i,2,61)+3;int sl=(int)floorf(u);float id=(u-sl)*per;float a=(h01(i,sl,62)-.5f)*1.1f,r=2.2f+13*h01(i,sl,63);V g=add(P,add(mul(v(F.x,0,F.z),r),mul(R,a*r)));g.y=alt(g.x,g.z,0)+.02f;V dr=norm(v(-.28f,-.9f,.16f));float ch=.18f,s1=(id-ch)*34,s0=s1-3.2f;if(s1>0)s1=0;if(s0<s1){V a0=mad(g,dr,s0),a1=mad(g,dr,s1);for(int j=0;j<8;j++)curva(im,W,H,mixv(a0,a1,j/8.f),mixv(a0,a1,(j+1)/8.f),1.25f*K,mul(v(.65f,1.5f,2.2f),(.05f+.75f*p2((j+1)/8.f))*cl(6/r,.2f,1)));}
    if(id>ch&&proj(g,W,H,&X,&Y)){int xi=X,yi=Y;float I=expf(-(id-ch)*9);if(xi>0&&yi>0&&xi<W&&yi<H&&z[yi*W+xi]>dot(sub(g,P),F)-.4f)ponto(im,W,H,X,Y,cl(26/r,1.6f,9)*K*(1+(id-ch)*4),mul(v(.35f,2.2f,1.4f),I*1.3f));}}}
  if(MODE==8){float u=ss(.8f,DUR-.2f,TS);V a=v(.62f,3.26f,.39f),b=v(.62f,3.26f-3.22f*u,.39f);for(int j=0;j<24;j++)curva(im,W,H,mixv(a,b,j/24.f),mixv(a,b,(j+1)/24.f),2.6f*K,mul(v(2.6f,.95f,.28f),.35f+.65f*(j+1)/24.f));if(proj(b,W,H,&X,&Y))brilho(im,W,H,X,Y,.55f,K*.8f,v(1.6f,.9f,.45f));}
  if(MODE==14){for(int i=1;i<=9;i++){float ap=ss(.45f+i*.22f,.65f+i*.22f,TS);if(ap<=0)continue;float y=-1.09f*i;V a=v(1.15f-.96f,y,.96f);curva(im,W,H,a,add(a,v(1.92f*ap,0,0)),1.7f*K,v(1.5f,.75f,.30f));}
   float fu=-9.9f*ss(.2f,DUR-.3f,TS);V q=v(1.15f,fu,1.0f);if(proj(q,W,H,&X,&Y))brilho(im,W,H,X,Y,.35f,K*.6f,v(1.4f,1.2f,.9f));}
  if(MODE==21&&proj(add(P,mul(SUN,500)),W,H,&X,&Y)&&X>-80&&Y>-80&&X<W+80&&Y<H+80)brilho(im,W,H,X,Y,1.6f,K,v(1.5f,1.3f,1.1f));
  if((MODE==1||MODE==24)&&proj(add(P,mul(SUN,500)),W,H,&X,&Y)){int xi=X,yi=Y;if(xi>-60&&yi>-60&&xi<W+60&&yi<H+60&&(xi<0||yi<0||xi>=W||yi>=H||z[yi*W+xi]>900))brilho(im,W,H,X,Y,1.8f,K*1.1f,v(1.5f,1.3f,1.1f));}
  if(FOC>0)mt_foco(im,z,W,H,FOC,ABE*K,16*K);
  mt_final(im,o,W,H,CG,fr);fwrite(o,1,N*3,stdout);fflush(stdout);}
 return 0;}
