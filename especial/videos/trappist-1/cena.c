// TRAPPIST-1: estrela vermelha, sete planetas, o chão do quarto planeta e o céu cheio de vizinhos. Mapa de Júpiter: NASA/JPL (Cassini). O resto é calculado.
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
#include "../../ferramentas/camera.h"
#include "../../ferramentas/luz.h"
#include "../../ferramentas/formas.h"
#include "../../ferramentas/tecido.h"
#include "../../ferramentas/astronauta.h"
typedef struct{unsigned char*d;int w,h;}Mapa;
static Mapa carrega(const char*n){Mapa m={0,0,0};FILE*f=fopen(n,"rb");int q;if(!f||fscanf(f,"P6 %d %d %d",&m.w,&m.h,&q)!=3){fprintf(stderr,"%s?\n",n);exit(2);}fgetc(f);m.d=malloc(m.w*m.h*3);if(fread(m.d,3,m.w*m.h,f)!=(size_t)m.w*m.h)exit(3);fclose(f);return m;}
static V tex(Mapa*m,V n){float lat=asinf(cl(n.y,-1,1)),lon=atan2f(n.x,n.z),u=lon/(2*M_PI)+.5f;u-=floorf(u);float y=cl((.5f-lat/M_PI)*m->h-.5f,0,m->h-1.001f),x=u*m->w-.5f;if(x<0)x+=m->w;int i=x,j=y;float a=x-i,b=y-j;i%=m->w;int i2=(i+1)%m->w;V c;float*o=&c.x;
 for(int k=0;k<3;k++){float t=L(L(m->d[(j*m->w+i)*3+k],m->d[(j*m->w+i2)*3+k],a),L(m->d[((j+1)*m->w+i)*3+k],m->d[((j+1)*m->w+i2)*3+k],a),b)/255.f;o[k]=powf(t,2.2f);}return c;}
typedef struct{float t0,t1,mode,a0,a1,b0,b1,c0,c1,d0,d1,e0,e1,f0,f1,fov;}Shot;

static Mapa JUP;static int MODE;static float PROG,TS,S_,DUR,EE;static V P,F,R,U;static float px;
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
static void curva(float*im,int W,int H,V a,V b,float sg,V c){float x,y,X,Y;if(proj(a,W,H,&x,&y)&&proj(b,W,H,&X,&Y))linha(im,W,H,x,y,X,Y,sg,c);}
static V via(V d,V n,V c0,float g){V c=stars(ry(d,1.1f),1);c=v(fminf(c.x,1.6f),fminf(c.y,1.6f),fminf(c.z,1.6f));float q=dot(d,n);q+=.10f*(fbm(mul(d,2.2f),3)-.5f);float nu=powf(cl(dot(d,c0)*.5f+.5f,0,1),5);float w=.13f+.12f*nu,b=expf(-q*q/(w*w));float a=fbm(mul(d,5.5f),5),e=fbm(add(mul(d,3.4f),v(4,9,2)),5),f=fbm(add(mul(d,14),v(1,3,8)),4);
 float po=ss(.44f,.62f,e+.20f*expf(-q*q/(.045f*.045f))*(.4f+nu))*expf(-q*q/(w*w*.6f));float I=b*(.03f+2.3f*a*a*a+.55f*f*f)*(.42f+1.25f*nu)*(1-.93f*po);V k=mixv(v(.095f,.145f,.27f),v(.26f,.205f,.21f),nu*.8f);c=add(c,mul(k,I*g));float rs=powf(cl(fbm(add(mul(d,7),v(9,1,5)),3)-.55f,0,1)*3,2);return add(c,mul(v(.42f,.08f,.16f),rs*b*.5f*g));}
#define LIN(a,b,t) mx(a,b,t)
// ================================================================ ESTRELA E PLANETAS
static const V LC={2.15f,1.12f,.62f}; // luz da estrela
static V rampa(float x){V a=v(.030f,.0012f,.0004f),b=v(.36f,.020f,.004f),c=v(1.25f,.125f,.016f),d=v(2.7f,.62f,.115f);x=fmaxf(x,0);if(x<.35f)return mixv(a,b,x/.35f);if(x<.72f)return mixv(b,c,(x-.35f)/.37f);return mixv(c,d,cl((x-.72f)/.48f,0,1.25f));}
static V estrela_cor(V n,float mu,float fp){V q=mul(n,4.2f);float w=fbm(v(q.x+S_*.03f,q.y,q.z),4),w2=fbm(add(mul(n,15),v(w*2.4f,w*2,S_*.07f)),4),c=mt_crista(add(mul(n,27),v(w2*2.2f,0,S_*.05f)),3);
 float I=-.08f+.62f*w+.55f*w2+.34f*c*c;if(fp<.010f)I+=(noise(add(mul(n,90),v(0,0,S_*.35f)))-.5f)*.22f*ss(.010f,.003f,fp);if(fp<.004f)I+=(mt_crista(add(mul(n,150),v(S_*.2f,w2*3,0)),2)-.4f)*.34f*ss(.004f,.0012f,fp);
 float m=fbm(add(mul(n,2.7f),v(5,1.7f,3)),4),um=ss(.585f,.635f,m),pe=ss(.55f,.60f,m);I*=mx(1,.62f,pe);I=mx(I,.20f+.12f*c,um);float r1=ss(.045f,0,fabsf(m-.545f));I+=r1*.24f*c;
 float l=.36f+.64f*powf(cl(mu,0,1),.6f);V k=rampa(fmaxf(I,.02f)*l*1.06f);float rm=powf(1-cl(mu,0,1),4);return add(k,mul(v(1.0f,.13f,.015f),rm*.5f));}
static float crat(V p,float*borda){float id,d=mt_celula(p,0,&id),r=.18f+.30f*id*id;float x=d/r;*borda=ss(.75f,1,x)*ss(1.45f,1.0f,x);return -ss(1,.35f,x)+.55f**borda;}
static float altp(int t,V n){float b;switch(t){
 case 0:return .8f*fbm(mul(n,5),5)+.5f*mt_crista(mul(n,7),4)+.30f*crat(mul(n,6),&b);
 case 1:return .9f*fbm(mul(n,4),5)+.35f*crat(mul(n,5),&b)+.18f*crat(mul(n,12),&b);
 case 6:return .5f*fbm(mul(n,5),5)+.50f*crat(mul(n,4.4f),&b)+.25f*crat(mul(n,10),&b)+.1f*crat(mul(n,22),&b);
 case 4:return .7f*fbm(mul(n,4),5)-.5f*ss(.80f,.95f,mt_crista(add(mul(n,3.1f),v(2,5,1)),4));
 default:return fbm(add(mul(n,3.2f),v(4,1,8)),6);}}
static float NUV=1; // nuvens
/** cor de um planeta: n = normal, l = luz, d = raio; rot = giro próprio; fp = pixel em raios do planeta */
static V planeta(int t,V n,V l,V d,float rot,float fp,float noite){V m=ry(n,rot);
 float df0=dot(n,l),nv=cl(-dot(n,d),0,1);if(t==8){V c=mul(tex(&JUP,m),1.15f);c=v(powf(c.x,1.1f),powf(c.y,1.1f),powf(c.z,1.1f));float df=cl(df0,0,1);return add(mul(had(c,v(1.5f,1.42f,1.30f)),powf(df,.8f)),mul(c,.012f));}
 V lm=ry(l,rot);float h=altp(t,m),e=fmaxf(.012f,fp*1.5f),h2=altp(t,norm(mad(m,lm,e)));float rel=cl(1+(h-h2)/e*.10f*(t==0||t==6||t==1||t==4?1.6f:.8f),.25f,1.9f);
 float f=fbm(mul(m,9),4),g=fbm(add(mul(m,2.3f),v(7,2,1)),4);V a;float nu=0,mar=0;
 if(t==0)a=mixv(v(.10f,.062f,.050f),v(.42f,.23f,.15f),ss(.35f,.95f,h*.7f+.3f*f));
 else if(t==1)a=mixv(v(.30f,.22f,.16f),v(.78f,.62f,.45f),ss(.30f,.75f,g*.6f+f*.4f));
 else if(t==6)a=mixv(v(.36f,.33f,.33f),v(.86f,.80f,.76f),ss(.25f,.75f,f*.5f+g*.5f));
 else if(t==4)a=mixv(v(.62f,.72f,.80f),v(.46f,.25f,.15f),ss(.70f,.93f,mt_crista(add(mul(m,3.1f),v(2,5,1)),4))*.85f),a=mul(a,.7f+.6f*f);
 else if(t==5){float b=m.y*7+1.5f*fbm(mul(m,3),4);a=mixv(v(.12f,.28f,.34f),v(.62f,.74f,.72f),.5f+.5f*sinf(b*2.1f+f*2));}
 else{mar=ss(.515f,.495f,h);a=mixv(mixv(v(.34f,.20f,.11f),v(.62f,.42f,.26f),f),v(.020f,.075f,.120f),mar);if(t==2)a=mixv(v(.50f,.33f,.22f),v(.74f,.58f,.42f),f),mar=0;rel=mx(rel,1,mar);}
 if((t==3||t==2)&&NUV>0){V z=mul(m,4.6f);float s=.02f*S_;V w=v(z.x+1.6f*fbm(mul(z,.7f),3)+s,z.y*1.6f,z.z+1.2f*fbm(add(mul(z,.8f),v(3,8,1)),3));float k=fbm(w,5);nu=ss(.50f,.72f,k+.05f)*NUV;float k2=fbm(mad(w,lm,.16f),4);a=mixv(a,mul(v(.86f,.84f,.82f),cl(.85f+(k-k2)*2.2f,.35f,1.35f)),nu*.92f);rel=mx(rel,1,nu);}
 float df=ss(-.05f,1,df0)*rel;df=df0>-.05f?df:0;V o=had(mul(a,df),LC);
 if(mar>.1f){V hh=norm(sub(l,d));o=add(o,mul(v(3.0f,1.2f,.5f),mar*(1-nu)*powf(cl(dot(n,hh),0,1),70)*.55f*ss(0,.1f,df0)));}
 V ns=mul(had(a,v(.030f,.040f,.075f)),.8f+.4f*rel);if(t==3){float ge=ss(.10f,-.45f,df0);ns=add(ns,mul(v(.012f,.022f,.040f),ge*(.4f+1.2f*f)));}
 return add(o,mul(ns,noite));}
static V atmo_cor(int t){return t==3?v(.95f,.62f,.52f):t==2?v(1.1f,.62f,.36f):t==5?v(.45f,.80f,.85f):v(.7f,.55f,.45f);}
// ================================================================ CENA NO ESPAÇO
typedef struct{V c;float r;int t;float rot,atm;}Corpo;
static Corpo CB[12];static int NC;static V SC;static float SR,SHALO,CEU_,NOITE;static V VN,VC;static int LUZ_FIXA;static V LF;static float FAIXA,PLUMA;static float ERUP;static V EDIR;
static V fluxo(V p,V d,float tm,float jit); // erupção
static V espaco(V p,V d,float jit,float*zz){float be=1e9f;int k=-1;for(int i=0;i<NC;i++){float h=esfera(p,d,CB[i].c,CB[i].r,0);if(h>0&&h<be){be=h;k=i;}}V c;float hs_=SR>0?esfera(p,d,SC,SR,0):-1;
 if(hs_>0&&hs_<be){be=hs_;k=20;}
 if(k<0){c=CEU_>0?mul(via(d,VN,VC,1.1f),CEU_):v(0,0,0);}
 else if(k==20){V n=mul(sub(mad(p,d,be),SC),1/SR);float mu=-dot(n,d);c=estrela_cor(n,mu,be*px/SR/fmaxf(mu,.15f));}
 else{Corpo*b=&CB[k];V q=mad(p,d,be),n=mul(sub(q,b->c),1/b->r),l=LUZ_FIXA?LF:norm(sub(SC,b->c));float fp=be*px/b->r/fmaxf(-dot(n,d),.2f);c=planeta(b->t,n,l,d,b->rot,fp,NOITE);float nv=cl(-dot(n,d),0,1),dl=dot(n,l);
  if(b->atm>0){V ac=atmo_cor(b->t);c=add(c,mul(had(ac,LC),b->atm*(powf(1-nv,3.0f)*.55f*ss(-.25f,.5f,dl)+.05f*ss(-.1f,.5f,dl))));c=add(c,mul(v(1.5f,.42f,.14f),b->atm*.22f*expf(-(dl-.02f)*(dl-.02f)/.010f)));}
  if(FAIXA>0&&k==0){float z=dl/.10f;c=mixv(mul(c,.75f),add(c,mul(v(.35f,1.5f,1.15f),expf(-z*z)*(.45f+.4f*nv))),FAIXA);float w=fabsf(fabsf(dl)-.17f);c=add(c,mul(v(.7f,1.9f,1.6f),FAIXA*.9f*ss(.012f+fp,.004f,w)));}}
 if(k!=20||1)for(int i=0;i<NC;i++){Corpo*b=&CB[i];if(b->atm<=0||k==i)continue;V o=sub(b->c,p);float m=dot(o,d);if(m<=0||m>be)continue;V z=mad(p,d,m);float r=len(sub(z,b->c))/b->r;if(r<1||r>1.6f)continue;V n=norm(sub(z,b->c)),l=LUZ_FIXA?LF:norm(sub(SC,b->c));float tras=powf(cl(dot(d,l),0,1),6);float lum=ss(-.35f,.45f,dot(n,l))+tras*1.6f;c=add(c,mul(had(atmo_cor(b->t),LC),b->atm*.62f*expf(-(r-1)/.022f)*lum));}
 if(SR>0){float m=dot(sub(SC,p),d);if(m>0&&(k<0||m<be||k==20)){V z=mad(p,d,m);float r=len(sub(z,SC))/SR;if(r>1){V n=norm(sub(z,SC));float h=r-1;float w=fbm(add(mul(n,22),v(S_*.12f,0,h*18)),3),hh=.004f+.030f*powf(ss(.42f,.78f,w),2);c=add(c,mul(v(2.4f,.42f,.05f),expf(-h/hh)*(.35f+.9f*w)*ss(.9f,.2f,h)));c=add(c,mul(v(1.15f,.20f,.035f),SHALO*(.50f*expf(-h/.07f)+.20f*expf(-h/.42f)+.045f*expf(-h/1.6f))));}}}
 if(ERUP>0)c=add(c,fluxo(p,d,be,jit));
 *zz=be;return c;}
static V fluxo(V p,V d,float tm,float jit){V c=v(0,0,0);V a=mad(SC,EDIR,SR*.9f);float L_=ERUP;/* cone de plasma ao longo de EDIR */float m=dot(sub(mad(a,EDIR,L_*.5f),p),d),w=L_*.62f+.9f;float t0=fmaxf(m-w,.02f),t1=fminf(m+w,tm);if(t1<=t0)return c;int N=44;float st=(t1-t0)/N;
 V u=norm(cross(EDIR,v(.1f,1,.2f))),g=cross(EDIR,u);for(int i=0;i<N;i++){V q=sub(mad(p,d,t0+(i+jit)*st),a);float s=dot(q,EDIR);if(s<0||s>L_)continue;float R0=.13f*SR+.20f*s;float x=dot(q,u),y=dot(q,g),r=sqrtf(x*x+y*y)/R0;if(r>1.25f)continue;float ix=x/R0,iy=y/R0;float n=fbm(v(ix*1.9f,iy*1.9f,s*1.25f-TS*2.6f),4),n2=mt_crista(v(ix*2.3f+n,iy*2.3f,s*.42f-TS*1.3f),3);float bo=(L_-s)-.28f*r*r;if(bo<0)continue;float fr=expf(-bo*2.0f);float de=expf(-r*r*1.8f)*ss(1.25f,.8f,r)*(.05f+1.25f*powf(n2,2.2f)*ss(.30f,.62f,n))*(.55f+1.9f*fr)*ss(0,.05f,bo)*ss(0,.2f,s);
  c=add(c,mul(mixv(v(2.6f,.55f,.10f),v(2.8f,1.5f,.7f),fr),de*st*1.5f));}return c;}
// ================================================================ CHÃO DO QUARTO PLANETA
#define GN 2048
#define GC 4.0f
static float*GR;static float MONTE=1,CX0,CZ0;static float HC[3][4];static int NH;
static void assa(void){GR=malloc(GN*GN*4);
 #pragma omp parallel for schedule(dynamic,16)
 for(int j=0;j<GN;j++)for(int i=0;i<GN;i++){float x=(i-GN/2)*GC,z=(j-GN/2)*GC,r=sqrtf(x*x+z*z);float m=ss(380,1500,r+260*(noise(v(x/420,1,z/420))-.5f)*2)*ss(3900,2900,fmaxf(fabsf(x),fabsf(z)));V w=v(x/980+.35f*noise(v(x/500,3,z/500)),1.5f,z/980+.35f*noise(v(x/500,8,z/500)));float c=mt_crista(w,8),g=fbm(v(x/1500,7,z/1500),3);float h=560*powf(c,2.1f)*(.35f+1.1f*g);float tr=h/46,k=floorf(tr);tr=(k+ss(.25f,.9f,tr-k))*46;h=mx(h,tr,.45f*ss(.45f,.6f,noise(v(x/700,2,z/700))));
  GR[j*GN+i]=m*h+7*(fbm(v(x/120,2,z/120),4)-.5f)*ss(10,120,r)+18*(fbm(v(x/300,5,z/300),3)-.5f)*ss(100,500,r);}}
static inline float grade(float x,float z){x=x/GC+GN/2;z=z/GC+GN/2;x=cl(x,1.5f,GN-3);z=cl(z,1.5f,GN-3);int i=(int)floorf(x+.5f),j=(int)floorf(z+.5f);float a=x-i,b=z-j;float A[3]={.5f*(.5f-a)*(.5f-a),.75f-a*a,.5f*(.5f+a)*(.5f+a)},B[3]={.5f*(.5f-b)*(.5f-b),.75f-b*b,.5f*(.5f+b)*(.5f+b)};float s=0;for(int m=0;m<3;m++){float*g=GR+(j-1+m)*GN+i-1;s+=B[m]*(A[0]*g[0]+A[1]*g[1]+A[2]*g[2]);}return s;}
static float NIVEL;// altura extra do terreno (praia)
static int PRAIA;
static float baseh(float x,float z){float h=MONTE*grade(x+CX0,z+CZ0);for(int i=0;i<NH;i++){float a=x-HC[i][0],b=z-HC[i][1];h+=HC[i][2]*expf(-(a*a+b*b)/(HC[i][3]*HC[i][3]));}
 if(PRAIA){float c=z-34-.45f*x-9*sinf(x*.035f)-5*noise(v(x*.09f,1,3));h=h*.25f-.055f*c*(c>0?1.5f:1)+.4f;}return h+NIVEL;}
static inline float fino(float x,float z,float t){float s=0;s+=1.5f*(fbm(v(x*.13f,2,z*.13f),3)-.5f)*(PRAIA?.45f:1);if(t<260)s+=.16f*(fbm(v(x*1.1f,5,z*1.1f),3)-.5f);if(t<34)s+=.035f*(noise(v(x*7,3,z*7))-.5f);if(t>150)s+=4.5f*(mt_crista(v(x*.045f,4,z*.045f),4)-.5f)*ss(150,900,t);return s;}
// ---------- módulo de pouso (desenho próprio) e astronauta
enum{M_CHAO=1,M_PEDRA,M_OURO,M_BRANCO,M_METAL,M_PRETO,M_VIDRO,M_LUZ,M_ASTRO=20};
static int TEM_NAVE,TEM_AS;static V NV;static Astro AT;static int AID;static V ALOC;static float PID;static float FOGO;
#pragma omp threadprivate(AID,ALOC,PID)
#define UM(d_,m_) {float _d=(d_);if(_d<r){r=_d;M=m_;}}
static float nave(V p,int*mm){V o=sub(p,NV);float b=len(sub(o,v(0,1.9f,0)))-3.0f;if(b>.8f){*mm=M_METAL;return b;}int M=0;float r=9;float cs=.87f,sn=.49f;o=v(o.x*cs-o.z*sn,o.y,o.x*sn+o.z*cs);
 int id;V k=fm_roda(o,8,&id);UM(fmaxf(fm_caixa(sub(k,v(.62f,1.35f,0)),v(.62f,.40f,.52f),.04f),k.x*.99f-1.20f),M_OURO)UM(fm_cilindro(sub(o,v(0,1.80f,0)),1.24f,.045f,.02f),M_METAL)UM(fm_cilindro(sub(o,v(0,.93f,0)),1.12f,.04f,.02f),M_METAL)
 {V q=sub(o,v(0,2.42f,0));float e=len(v(q.x,q.y*1.05f,q.z))-.92f;e=fmaxf(e,-q.y-.60f);UM(e,M_BRANCO)V w=sub(o,v(0,2.50f,-.80f));UM(fmaxf(len(v(w.x,w.y*1.25f,0))-.40f,fabsf(w.z)-.12f),M_METAL)UM(fmaxf(len(v(w.x,w.y*1.25f,0))-.33f,fabsf(w.z+.02f)-.13f),M_VIDRO)}
 UM(fm_cilindro(sub(o,v(0,3.38f,0)),.30f,.10f,.03f),M_METAL)
 {V q=fm_roda(ry(o,.785f),4,&id);UM(len(sub(q,v(1.05f,2.18f,0)))-.30f,M_METAL)}
 {V q=fm_roda(o,4,&id);UM(fm_barra(q,v(1.10f,1.62f,0),v(2.15f,.12f,0),.065f,.05f),M_METAL)UM(fm_barra(q,v(1.12f,.98f,.42f),v(1.92f,.44f,0),.032f,.032f),M_METAL)UM(fm_barra(q,v(1.12f,.98f,-.42f),v(1.92f,.44f,0),.032f,.032f),M_METAL)UM(fm_cilindro(sub(q,v(2.18f,.07f,0)),.34f,.05f,.03f),M_OURO)}
 {V q=sub(o,v(0,.62f,0));float R_=.26f+.22f*cl(.5f-q.y,0,1);float x=sqrtf(q.x*q.x+q.z*q.z);UM(fmaxf(fabsf(x-R_)-.02f,fabsf(q.y)-.30f),M_PRETO)}
 UM(fm_barra(o,v(.45f,3.1f,.3f),v(.62f,4.3f,.35f),.014f,.010f),M_METAL)
 {V q=sub(o,v(-.62f,3.42f,.25f));q=rx(q,.6f);float sh=fabsf(len(sub(q,v(0,.55f,0)))-.66f)-.012f;UM(fmaxf(sh,q.y-.12f),M_BRANCO)UM(fm_barra(q,v(0,-.12f,0),v(0,.40f,0),.016f,.012f),M_METAL)UM(fm_barra(q,v(0,-.1f,0),v(.1f,-.75f,-.1f),.03f,.03f),M_METAL)}
 for(int i=-1;i<=1;i+=2){V q=sub(o,v(i*.55f,1.98f,-1.10f));UM(len(q)-.085f,M_LUZ)}
 *mm=M;return r;}
static float PEDRAS=1,GRANDES=.5f;static inline float lasca(V q,float esc,float cheio,int sd,float*id){float a=mt_pedras(q,esc,cheio,sd,id);if(a<.13f*esc){V w=mul(q,2.6f/esc);float d2,d=mt_celula(add(w,v(sd,3,1)),&d2,0);a+=esc*(.085f*(d-.45f)+.05f*(noise(mul(w,2.3f))-.5f));}return a*.8f;}
static float mapa(V p,float t,int*m){float g=baseh(p.x,p.z),h=p.y-g,r;*m=M_CHAO;float mar=t>150?5.f:1.4f;if(h>mar)r=(h-mar*.75f)*.62f;else{h-=fino(p.x,p.z,t);r=h*.62f;
  if(PEDRAS>0&&t<120&&h<3){float id;V q=v(p.x,h,p.z);
   #define PD(esc,lim,ox,oz,ch,sd,fn,ad) if(t<lim){float tp=.60f*esc;if(h>tp+.12f*esc){float a=(h-tp)*.9f;if(a<r)r=a;}else{float a=fn(v(q.x+ox,q.y,q.z+oz),esc,ch,sd,&id)*.85f;if(a<r){r=a;*m=M_PEDRA;PID=id+ad;}}}
   if(GRANDES>0)PD(3.1f,120,0,0,.42f*PEDRAS*GRANDES,11,lasca,0)
   PD(.95f,45,.6f,.3f,.42f*PEDRAS,41,lasca,.37f)
   PD(.26f,16,.03f,.02f,.50f*PEDRAS,71,mt_pedras,.71f)}}
 if(TEM_NAVE){int k;float s=nave(p,&k);if(s<r){r=s;*m=k;}}
 if(TEM_AS){V q=as_traz(&AT,p);float b=len(sub(q,v(0,.95f,0)))-1.15f;if(b>.3f){if(b<r)r=b;}else{int id;V lo;float s=as_mapa(&AT,q,&id,&lo);if(s<r){r=s;*m=M_ASTRO+id;AID=id;ALOC=lo;}}}
 return r;}
static float marcha(V p,V d,float t,float tm,int n,int*m){float s=9;for(int i=0;i<n&&t<tm;i++){V q=mad(p,d,t);if(d.y>0&&q.y>900)return -1;s=mapa(q,t,m);if(s<.00035f*t+.0004f)return t;t+=fmaxf(s,.0006f*t);}return t<tm&&s<.0035f*t?t:-1;}
static V normal(V p,float t,float e){int k;V a=v(1,-1,-1),b=v(-1,-1,1),c=v(-1,1,-1),f=v(1,1,1);return norm(add(add(mul(a,mapa(mad(p,a,e),t,&k)),mul(b,mapa(mad(p,b,e),t,&k))),add(mul(c,mapa(mad(p,c,e),t,&k)),mul(f,mapa(mad(p,f,e),t,&k)))));}
// ---------- céu
typedef struct{V d;float r;int t;V l;float rot,k;}Viz;static Viz VZ[9];static int NV_;static V LS;static float SRAD=.0189f,DIA,NUVC,TN,BRUMA,SOLK=1,ESTR,EXPS=1;static V SOL2;static float SOL2R;
static V ceu_base(V d){float y=fmaxf(d.y,0),s=dot(d,LS)*.5f+.5f;V h=mixv(v(.105f,.052f,.075f),v(.66f,.175f,.082f),powf(s,1.8f)),z=mixv(v(.016f,.014f,.036f),v(.115f,.042f,.055f),powf(s,1.3f));V c=mixv(z,h,expf(-y*3.4f));float g=cl(dot(d,LS),0,1);return mul(add(c,mul(v(1.3f,.33f,.11f),.16f*powf(g,8)+.28f*powf(g,60)+.45f*powf(g,700))),DIA);}
static V disco(V d,V c,float r,float*in){float k=dot(d,c);*in=-1;if(k<.9f)return v(0,0,0);V x=norm(cross(v(0,1,0),c)),y=cross(c,x);float X=dot(d,x)/r,Y=dot(d,y)/r,q=X*X+Y*Y;*in=sqrtf(q);if(q>=1)return v(0,0,0);float Z=sqrtf(1-q);return add(add(mul(x,X),mul(y,Y)),mul(c,-Z));}
static V ceu(V d,int cheio){V c=ceu_base(d);float in;if(ESTR>0){V s=via(d,VN,VC,1.0f);c=add(c,mul(s,ESTR*ss(0,.12f,d.y)*ss(.985f,.60f,dot(d,LS)*.5f+.5f)));}
 float som=1;for(int i=0;i<NV_;i++){Viz*q=&VZ[i];V n=disco(d,q->d,q->r,&in);if(in<0)continue;float bd=px/q->r;if(in<1+bd){V pc=in<1?planeta(q->t,n,q->l,d,q->rot,bd,0):v(0,0,0);float a=ss(1+bd*.5f,1-bd*.5f,in);if(ESTR>0)c=mixv(c,ceu_base(d),a);c=add(c,mul(pc,q->k*a));som=1-a;}}
 V n=disco(d,LS,SRAD,&in);if(in>=0&&SOLK>0){float bd=px/SRAD;if(in<1+bd){float a=ss(1+bd*.6f,1-bd*.6f,in);V e=in<1?estrela_cor(n,sqrtf(1-in*in),bd):v(1.1f,.13f,.016f);e=add(mul(e,1.1f),v(1.9f,.17f,.06f));c=mixv(c,mul(e,SOLK),a);}else{float h=(in-1);c=add(c,mul(v(1.6f,.25f,.07f),SOLK*(.26f*expf(-h/.20f)+.06f*expf(-h/1.6f))));}}
 if(SOL2R>0){disco(d,SOL2,SOL2R,&in);if(in>=0){float a=ss(1.04f,.96f,in);c=mixv(c,v(7,6.2f,4.6f),a);if(in>1)c=add(c,mul(v(1.5f,1.2f,.7f),.35f*expf(-(in-1)/.5f)));}}
 if(cheio&&NUVC>0&&d.y>.004f){float k=1/(d.y+.10f);V w=v(d.x*k*1.5f+TN,1,d.z*k*1.5f+TN*.35f);w.x+=.8f*fbm(mul(w,.8f),3);float f=fbm(v(w.x*.55f,1,w.z*1.7f),5),f2=fbm(v(w.x*.55f+LS.x*.12f,1,w.z*1.7f+LS.z*.12f),4);float a=ss(.47f,.72f,f)*ss(.004f,.10f,d.y)*NUVC;float s=powf(dot(d,LS)*.5f+.5f,2.0f);V cn=mul(mixv(v(.10f,.055f,.075f),v(1.35f,.42f,.20f),s*(.55f+cl((f-f2)*4+.3f,0,.8f))),DIA);c=mixv(c,cn,a*.80f);}
 (void)som;return c;}
// ---------- luz do chão
static float sombra(V p,float dist){float r=1,t=.03f+.0015f*dist;int k;float la=.030f;for(int i=0;i<22&&t<500;i++){float s=mapa(mad(p,LS,t),fmaxf(dist,t*3),&k)/.62f;r=fminf(r,s/(la*t)*.5f+.5f);if(r<.01f)return 0;t+=cl(s*.62f,.03f+.055f*t,60);}return ss(0,1,r);}
static float oclus(V p,V n,float t){float o=0,w=1;int k;float e=fmaxf(.05f,t*.002f);for(int i=1;i<=3;i++){float h=e*i*i;o+=(h-fminf(mapa(mad(p,n,h),t,&k)/.70f,h))*w/e;w*=.36f;}return cl(1-.9f*o,.12f,1);}
static V LUZK={3.0f,1.20f,.56f},CIMA,BAIXO;static Lamp FAR[2];static int NF;
static V chao_cor(V p,V d,float t,int m){float e=fmaxf(.0012f,t*px*1.1f);if(m==M_CHAO)e=fmaxf(e,fmaxf(.03f,t*px*mx(1.1f,3.2f,ss(40,140,t))));V n=normal(p,t,e);V N0=n;Mat a={v(.5f,.5f,.5f),.6f,0,0,v(0,0,0)};float oc=oclus(p,n,t);
 if(m==M_CHAO||m==M_PEDRA){V q=m==M_PEDRA?add(p,v(PID*13,PID*5,PID*9)):p;float f=fbm(mul(q,1.7f),4),g=fbm(v(p.x*.05f,2,p.z*.05f),4),ch=ss(.55f,.86f,n.y);
  V ro=mixv(v(.13f,.085f,.075f),v(.34f,.215f,.165f),f),po=mixv(v(.42f,.235f,.145f),v(.60f,.37f,.24f),fbm(mul(p,.6f),3));if(t>60){float s=fm_camadas(mul(p,.02f),9);ro=mixv(ro,mixv(v(.20f,.10f,.075f),v(.46f,.27f,.18f),s),.7f*ss(60,300,t));}
  a.cor=mixv(ro,po,ch*(m==M_PEDRA?ss(.80f,.98f,n.y)*.55f:.35f+.65f*ss(.35f,.6f,g+.25f*(f-.5f))));if(m==M_PEDRA)a.cor=had(a.cor,mixv(v(.70f,.72f,.80f),v(1.25f,1.0f,.82f),fmodf(PID*3.7f,1)));a.cor=mul(a.cor,.75f+.5f*noise(mul(q,31)));a.rug=.60f+.35f*f;
  if(PRAIA){float w=ss(.55f,.04f,p.y+.12f*(f-.5f));a.cor=mul(a.cor,mx(1,.42f,w));a.rug=mx(a.rug,.20f,w);}
  float fo=t<40?.030f*(1-ss(8,40,t)):0;if(fo>0)n=mt_relevo(m==M_PEDRA?MT_ROCHA:MT_AREIA,mul(q,m==M_PEDRA?1:.35f),n,fo*(m==M_PEDRA?1:.5f),fmaxf(.0015f,t*px*.7f));}
 else if(m>=M_ASTRO){V q=as_traz(&AT,p),nl=as_gira(&AT,n);int id;V lo;as_mapa(&AT,q,&id,&lo);nl=as_material(id,q,lo,nl,t*px,v(.10f,.42f,.55f),v(.40f,.23f,.15f),&a);n=as_solta(&AT,nl);if(id==AS_VISOR){a.cor=v(.95f,.62f,.25f);a.metal=1;a.rug=.05f;}}
 else{V q=sub(p,NV);int k=m==M_OURO?MT_OURO:m==M_BRANCO?MT_TINTA:m==M_METAL?MT_ALUMINIO:MT_BORRACHA;a=mt_material(k,q);if(m==M_BRANCO){float x=fabsf(q.y-2.15f);a.cor=mixv(a.cor,v(.08f,.36f,.44f),ss(.055f,.045f,x));}if(m==M_VIDRO){a.cor=v(.03f,.05f,.06f);a.rug=.05f;a.emis=v(.55f,.85f,.80f);a.emis=mul(a.emis,.55f);}if(m==M_LUZ){return v(6,7.5f,7);}n=mt_relevo(k,q,n,a.forca,fmaxf(.0015f,t*px*.7f));}
 if(dot(n,d)>0)n=norm(mad(n,d,-1.05f*dot(n,d)));
 float nl=cl(dot(n,LS),0,1),sh=nl>0&&dot(N0,LS)>-.1f?sombra(mad(p,N0,.01f+.002f*t),t):0;V f0=mixv(v(.04f,.04f,.04f),a.cor,a.metal),cd=mul(a.cor,1-a.metal),r=mad(d,n,-2*dot(d,n)),vv=mul(d,-1);
 V o=a.emis;o=add(o,mul(had(cd,LUZK),nl*sh));V amb=mixv(BAIXO,CIMA,.5f+.5f*n.y);{V lh=norm(v(LS.x,.12f,LS.z));amb=add(amb,mul(v(.30f,.105f,.062f),DIA*.55f*cl(.35f+.65f*dot(n,lh),0,1)));}o=add(o,mul(had(cd,amb),oc));
 V Fr=mt_fresnel(f0,dot(n,vv),a.rug);V re=ceu(a.rug<.3f?r:norm(add(r,mul(n,a.rug))),0);re=v(fminf(re.x,3),fminf(re.y,3),fminf(re.z,3));if(r.y<0)re=mixv(re,mul(BAIXO,1.5f),ss(0,-.25f,r.y));o=add(o,mul(had(Fr,re),oc*(1-.65f*a.rug)*(a.metal>0?1:.6f)));
 if(nl*sh>0)o=add(o,mul(had(LUZK,mt_fresnel(f0,dot(norm(add(LS,vv)),vv),0)),fminf(mt_ggx(n,LS,vv,a.rug),9)*nl*sh*(m<=M_PEDRA?ss(160,25,t):1)));
 for(int i=0;i<NF;i++){V l=sub(FAR[i].p,p);float r2=dot(l,l);l=mul(l,1/sqrtf(r2));float c=FAR[i].cone<=-1?1:ss(FAR[i].cone,mx(FAR[i].cone,1,.5f),-dot(l,FAR[i].dir));o=add(o,mul(had(cd,FAR[i].cor),c*cl(dot(n,l),0,1)/(r2+.3f)));}
 float rim=lz_contorno(n,d,LS,3.2f);o=add(o,mul(had(a.cor,LUZK),rim*.55f*(.3f+.7f*sh)*(m<=M_PEDRA?mx(.15f,1,ss(200,40,t)):1)));
 return o;}
static V horiz(V d){V h=norm(v(d.x,fmaxf(d.y,.0f)*.5f+.012f,d.z));return ceu_base(h);}
static V chao(V p,V d,float jit,float*zz){int m;float tw=PRAIA&&d.y<-1e-5f?-p.y/d.y:1e9f;float t=marcha(p,d,.05f,fminf(7600,tw+1),420,&m);V c;(void)jit;
 if(t>0&&t<tw)c=chao_cor(mad(p,d,t),d,t,m);
 else if(tw<7600){t=tw;V q=mad(p,d,t);float fp=t*px/fmaxf(-d.y,.02f);float hx=0,hz=0,al=0;float pr=ss(.02f,1.3f,-(baseh(q.x,q.z)));for(int k=0;k<7;k++){float f=.35f*powf(1.75f,k),an=1.1f+.75f*sinf(k*2.4f),am=.13f*powf(.60f,k)*ss(2.4f/f,.4f/f,fp*.35f)*(.35f+.65f*pr);float ph=(q.x*sinf(an)+q.z*cosf(an))*f+TS*sqrtf(9*f)*.42f+k*2+2.4f*noise(v(q.x*f*.3f,k,q.z*f*.3f));hx+=cosf(ph)*am*f*sinf(an);hz+=cosf(ph)*am*f*cosf(an);al+=sinf(ph)*am;}
  float rg=.05f+.30f*ss(20,900,t);V n=norm(v(-hx,1,-hz)),r=mad(d,n,-2*dot(d,n));if(r.y<.01f)r.y=.01f;r=norm(r);float fr=mt_fresnel_agua(-dot(d,n),1.33f);V re=ceu(r,1);re=v(fminf(re.x,2.4f),fminf(re.y,2.4f),fminf(re.z,2.4f));int m2;float t3=marcha(v(q.x,.05f,q.z),r,.4f,900,40,&m2);if(t3>0)re=mul(horiz(r),.45f);
  V fu=mul(v(.020f,.030f,.034f),.5f+al*1.5f);c=add(mul(fu,1-fr),mul(re,fr));c=add(c,mul(LUZK,fminf(mt_ggx(n,LS,mul(d,-1),rg),14)*cl(dot(n,LS)+.08f,0,1)*.40f*SOLK));float prof=-baseh(q.x,q.z)-fino(q.x,q.z,t);float es=ss(.50f,.0f,prof+.18f*sinf(TS*1.1f+q.x*.12f))*ss(.44f,.62f,fbm(v(q.x*1.3f,TS*.35f,q.z*1.3f),4))+ss(.17f,.30f,al)*.25f*ss(.45f,.65f,noise(v(q.x*2,1,q.z*2)));c=mixv(c,add(mul(LUZK,.16f),mul(CIMA,1.2f)),cl(es,0,1)*.75f);}
 else{*zz=8000;return ceu(d,1);}
 float al=fmaxf(p.y+d.y*t*.5f,0);float fo=1-expf(-t*BRUMA*expf(-al/420));c=mixv(c,horiz(d),fo);*zz=t;return c;}
// ================================================================ OBJETOS NO ESPAÇO: telescópio de espelhos dourados e sonda antiga
static int OBJ;static float hexd(float x,float y,float r){x=fabsf(x);y=fabsf(y);return fmaxf(x*.866025f+y*.5f,y)-r;}
static float webb(V p,int*mm){int M=0;float r=9;float r2=p.x*p.x+p.y*p.y;{float z=p.z-r2*.031f;if(fabsf(z)>.6f||r2>16){r=fmaxf(sqrtf(fmaxf(r2,0))-3.4f,fabsf(z)-.3f);r=fmaxf(r,.25f);M=M_PRETO;}else{float s=.76f,qy=p.x/(1.7320508f*s)*2/1.f,h=9; // células hexagonais (18 espelhos)
   float a=p.x/(s*1.7320508f),b=p.y/(s*1.5f);(void)qy;int j0=(int)floorf(b+.5f);for(int j=j0-1;j<=j0+1;j++){float of=(j&1)?.5f:0;int i0=(int)floorf(a-of+.5f);for(int i=i0-1;i<=i0+1;i++){int q=i-(j-(j&1))/2,k=j,an=(abs(q)+abs(k)+abs(q+k))/2;if(an<1||an>2)continue;float cx=(i+of)*s*1.7320508f,cy=j*s*1.5f;float hx=hexd(p.y-cy,p.x-cx,0);/* pontas em y */float d=fmaxf(hexd(p.y-cy,p.x-cx,.632f),0);(void)hx;h=fminf(h,d);}}
   float d=sqrtf(h*h+fmaxf(fabsf(z)-.035f,0)*fmaxf(fabsf(z)-.035f,0))-.008f;UM(d,z>0?M_OURO:M_METAL)}}
 {V q=sub(p,v(0,0,-.62f));UM(fm_caixa(q,v(1.5f,1.7f,.35f),.05f),M_PRETO)}
 {V t=v(0,0,6.6f);UM(fm_cilindro(v(p.x,p.z-6.6f,p.y),.40f,.05f,.02f),M_METAL)UM(fm_barra(p,v(0,3.0f,.1f),t,.05f,.04f),M_PRETO)UM(fm_barra(p,v(-2.4f,-2.3f,.1f),t,.05f,.04f),M_PRETO)UM(fm_barra(p,v(2.4f,-2.3f,.1f),t,.05f,.04f),M_PRETO)}
 UM(fm_cilindro(v(p.x,p.z-.5f,p.y),.36f,.62f,.03f),M_PRETO)UM(fm_barra(p,v(0,-2.6f,-.6f),v(0,-4.3f,-.6f),.28f,.28f),M_METAL)
 for(int i=0;i<5;i++){float k=1-.035f*i,yy=-4.15f-.28f*i-.018f*(i+1)*(fabsf(p.x)*.8f+fabsf(p.z)*.5f)+.02f*sinf(p.x*3+p.z*2+i);float e=(fabsf(p.x)/(5.6f*k)+fabsf(p.z+.3f)/(9.2f*k)-1)*4.6f;UM(fmaxf(e,fabsf(p.y-yy)-.012f)*.7f,i==0?M_BRANCO:M_METAL)}
 UM(fm_caixa(sub(p,v(0,-6.1f,-.6f)),v(1.1f,.45f,1.1f),.06f),M_OURO)
 *mm=M;return r;}
static float voy(V p,int*mm){int M=0;float r=9;{V q=sub(p,v(0,.55f,0));float R_=2.35f;V k=sub(q,v(0,R_,0));float sh=fabsf(len(k)-R_)-.022f;float x=sqrtf(q.x*q.x+q.z*q.z);UM(fmaxf(sh,fmaxf(x-1.83f,q.y-R_)),M_BRANCO)UM(fm_cilindro(sub(q,v(0,1.35f,0)),.26f,.05f,.02f),M_BRANCO)int id;V w=fm_roda(q,3,&id);UM(fm_barra(w,v(1.35f,.45f,0),v(.2f,1.32f,0),.022f,.022f),M_METAL)}
 {int id;V k=fm_roda(p,10,&id);UM(fmaxf(fm_caixa(sub(k,v(.62f,0,0)),v(.26f,.235f,.27f),.02f),-k.x),id%3==1?M_OURO:M_PRETO)}UM(fm_cilindro(p,.62f,.22f,.02f),M_PRETO)
 {V a=v(-.8f,-.05f,.1f),b=v(-8.5f,-.35f,1.8f);V q=sub(p,a),e=norm(sub(b,a));float y=cl(dot(q,e),0,7.9f);V c=mad(q,e,-y);float tr=fabsf(len(c)-.10f)*.9f-.008f+.020f*(.5f+.5f*sinf(dot(q,e)*16))*1;UM(fmaxf(tr,len(c)-.12f)*.6f,M_METAL)}
 {UM(fm_barra(p,v(.8f,-.05f,0),v(3.1f,-.45f,-.4f),.035f,.035f),M_METAL)for(int i=0;i<3;i++){V q=sub(p,v(2.0f+.55f*i,-.27f-.09f*i,-.22f-.09f*i));q=rz(q,1.40f);UM(fm_cilindro(q,.19f+.012f*sinf(atan2f(q.z,q.x)*8),.24f,.02f),M_PRETO)}}
 {UM(fm_barra(p,v(.1f,-.1f,.8f),v(.6f,-.35f,2.5f),.035f,.035f),M_METAL)UM(fm_caixa(sub(p,v(.65f,-.35f,2.7f)),v(.30f,.20f,.22f),.03f),M_BRANCO)UM(fm_cilindro(sub(p,v(.82f,-.60f,2.72f)),.11f,.26f,.02f),M_PRETO)}
 {V q=sub(p,v(.35f,-.02f,-.83f));UM(fm_cilindro(v(q.x,q.z,q.y),.16f,.02f,.008f),M_OURO)}
 UM(fm_barra(p,v(-.3f,-.2f,-.5f),v(-3.6f,-2.6f,-3.2f),.014f,.010f),M_METAL)UM(fm_barra(p,v(.1f,-.2f,-.6f),v(3.0f,-2.8f,-3.0f),.014f,.010f),M_METAL)
 *mm=M;return r;}
static float omap(V p,int*m){return OBJ==0?webb(p,m):voy(p,m);}
static float osom(V p,V l){float r=1,t=.05f;int k;for(int i=0;i<34&&t<12;i++){float s=omap(mad(p,l,t),&k);r=fminf(r,9*s/t);if(r<.01f)return 0;t+=cl(s,.03f,.5f);}return ss(0,1,r);}
static Painel PN[2];static V KEY,KEYC;
static V objeto(V p,V d,float jit,float*zz){float t=.3f;int m=0,ok=0;for(int i=0;i<170&&t<70;i++){float s=omap(mad(p,d,t),&m);if(s<.0005f*t+.0005f){ok=1;break;}t+=s*.9f;}(void)jit;if(!ok){V c=mul(via(d,VN,VC,1.25f),CEU_);V k=norm(sub(SC,p));float a=acosf(cl(dot(d,k),-1,1));c=add(c,mul(v(3.4f,.80f,.18f),1.4f*expf(-a*a/(SR*SR))+.30f*expf(-a/(SR*3.2f))+.05f*expf(-a/(SR*14))));*zz=60;return c;}
 V q=mad(p,d,t);float e=.0010f+t*.0004f;int k;V a_=v(1,-1,-1),b_=v(-1,-1,1),c_=v(-1,1,-1),f_=v(1,1,1);V n=norm(add(add(mul(a_,omap(mad(q,a_,e),&k)),mul(b_,omap(mad(q,b_,e),&k))),add(mul(c_,omap(mad(q,c_,e),&k)),mul(f_,omap(mad(q,f_,e),&k)))));if(dot(n,d)>0)n=mul(n,-1);
 int espelho=OBJ==0&&m==M_OURO&&q.z>-.2f&&q.y>-4;int mt=m==M_OURO?MT_OURO:m==M_BRANCO?MT_TINTA:m==M_METAL?MT_ALUMINIO:MT_BORRACHA;Mat a=mt_material(mt,q);if(espelho){a.cor=v(1.0f,.68f,.26f);a.rug=.05f;a.forca=0;}if(OBJ==0&&(m==M_BRANCO||(m==M_METAL&&q.y<-3.9f))){a.cor=m==M_BRANCO?v(.90f,.70f,.80f):v(.78f,.70f,.80f);a.metal=.85f;a.rug=.14f+.10f*noise(mul(q,.7f));a.forca=0;n=norm(add(n,mul(v(noise(mul(q,3.1f))-.5f,0,noise(add(mul(q,2.7f),v(3,1,2)))-.5f),.13f)));}
 if(a.forca>0)n=mt_relevo(mt,q,n,a.forca*.6f,fmaxf(.002f,t*px*.8f));float s=dot(n,KEY)>0?osom(mad(q,n,.01f),KEY):0;float sp[2]={s*.5f+.5f,1};
 V c=mt_ilumina(a,q,n,d,PN,2,sp,0,0,0,v(.050f,.058f,.090f),v(.030f,.018f,.016f),.9f);c=add(c,mul(had(mul(a.cor,1-a.metal*.7f),KEYC),cl(dot(n,KEY),0,1)*s));c=add(c,mul(had(mt_fresnel(mixv(v(.04f,.04f,.04f),a.cor,a.metal),-dot(n,d),a.rug),KEYC),fminf(mt_ggx(n,KEY,mul(d,-1),a.rug),7)*cl(dot(n,KEY),0,1)*s));
 V r=mad(d,n,-2*dot(d,n));V bg=mul(via(r,VN,VC,1.3f),espelho?3.0f:.8f);c=add(c,mul(had(a.cor,bg),a.metal*(1-a.rug)));if(espelho){c=add(c,mul(a.cor,.10f+.16f*fbm(add(mul(r,2.1f),v(4,2,1)),3)));}
 *zz=t;return c;}
// ================================================================ POEIRA DO POUSO
static float POT;static float dpo(V q){float x=q.x-NV.x,z=q.z-NV.z,r=sqrtf(x*x+z*z),h=q.y-baseh(q.x,q.z);if(h<-1||h>4.5f||r>26)return 0;float n=fbm(v(q.x*.42f-x/(r+.3f)*TS*2.4f,h*.8f,q.z*.42f-z/(r+.3f)*TS*2.4f),4);return POT*1.15f*cl((n-.40f)*3.2f,0,1)*expf(-fmaxf(h,0)*(1.5f-.045f*r))*ss(26,7,r)*ss(.2f,2.2f,r);}
// ================================================================ PLANOS
#define GR_ .0174533f
static V dirv(float az,float el){az*=GR_;el*=GR_;return v(sinf(az)*cosf(el),sinf(el),cosf(az)*cosf(el));}
static void olha(V p,V al,float fov,float giro,int H){Cam c=cm_faz(p,al,fov);c.giro=giro;P=p;cm_eixos(&c,&F,&R,&U);px=2*tanf(fov*.5f*GR_)/H;}
static void corpo(V c,float r,int t,float rot,float atm){Corpo k={c,r,t,rot,atm};CB[NC++]=k;}
static void viz(float az,float el,float diam,int t,V l,float rot,float k){Viz q={dirv(az,el),diam*.5f*GR_,t,norm(l),rot,k};VZ[NV_++]=q;}
static const float OA[7]={1.154f,1.580f,2.227f,2.925f,3.849f,4.683f,6.189f},OP[7]={1.5108f,2.4219f,4.0492f,6.1010f,9.2075f,12.3524f,18.7729f},OR_[7]={1.116f,1.097f,.788f,.920f,1.045f,1.129f,.755f},OT[7]={2.1f,.4f,3.9f,-1.2f,5.2f,1.5f,3.1f};
static const int TIP[7]={0,1,2,3,4,5,6};
static V orb(int i,float dias){float a=OT[i]+6.2831853f*dias/OP[i];return v(OA[i]*cosf(a),0,OA[i]*sinf(a));}
static float FOCO,ABER,AZ1=8,AZ2=5,MT2=.5f;static int PO;static Cor CG;static float DIAS;
static V na(float X,float Y,float z){return v(X*.262f*z,Y*.466f*z,z);}
static void prepara(int m,int H){float e=EE,g=PROG;NC=0;NV_=0;SR=0;SHALO=1;CEU_=.55f;GRANDES=.5f;NOITE=1;VN=norm(v(.55f,.70f,.30f));VC=norm(v(-.3f,-.2f,1));LUZ_FIXA=0;FAIXA=0;ERUP=0;NUV=1;FOCO=0;ABER=0;PO=0;CG=MT_COR_NEUTRA;CG.brilho=.12f;
 TEM_NAVE=TEM_AS=0;NH=0;MONTE=1;CX0=CZ0=0;PRAIA=0;NIVEL=0;DIA=1;NUVC=.7f;TN=TS*.012f+1;BRUMA=.00020f;SOLK=1;ESTR=0;SOL2R=0;NF=0;PEDRAS=1;FOGO=0;POT=0;SRAD=.0189f;LS=dirv(60,20);CIMA=v(.080f,.040f,.056f);BAIXO=v(.032f,.014f,.012f);LUZK=v(3.2f,1.25f,.58f);
 switch(m){
 case 0:{SC=v(-3.3f,3.5f,13);SR=2.75f;SHALO=.9f;corpo(v(.95f,-1.80f,4.7f),1.22f,3,2.2f+.03f*TS,1);float w=.10f*TS;corpo(na(.10f+w*.10f,.60f,17.5f),.52f,0,1,0);corpo(na(.62f+w*.05f,.70f,17),.62f,1,2,0);corpo(na(.30f,.30f,15),.46f,2,1+.05f*TS,.8f);corpo(na(.80f,.33f,14.5f),.56f,4,3,.5f);corpo(na(-.45f,-.12f,15),.66f,5,.6f+.06f*TS,.7f);corpo(na(.20f,.04f,13.2f),.30f,6,.5f,0);olha(mixv(v(.35f,-.35f,-.9f),v(-.10f,.15f,.9f),e),v(mx(.1f,.25f,e),mx(-.1f,.2f,e),9),50,mx(-.10f,.05f,e),H);}break;
 case 26:{SC=v(-1.5f,4.3f,23);SR=1.75f;SHALO=1.0f;float zz=mx(4,-8,e);for(int i=0;i<7;i++)corpo(v(1.75f*sinf(i*1.95f+.6f+.09f*TS)+.3f,2.75f-.80f*i,18.5f+.6f*sinf(i*2.1f)),.20f+.34f*OR_[i],TIP[i],i*1.3f+.08f*TS,i==3?1:i==2||i==5?.7f:0);LUZ_FIXA=1;LF=norm(v(-.62f,.62f,-.35f));olha(v(mx(1.6f,-1.0f,e),mx(-.6f,.5f,e),zz),v(0,.10f,20),40,mx(.06f,-.04f,e),H);}break;
 case 3:{SC=v(-.30f,1.30f,0);SR=1.163f;corpo(v(.42f,-1.22f,-.3f),1,8,-.9f+.10f*TS,0);LUZ_FIXA=1;LF=norm(v(.75f,.25f,-.62f));SHALO=.8f;CEU_=.6f;float a=mx(-14,12,e)*GR_,D=mx(10.6f,9.2f,e);olha(v(D*sinf(a),mx(.9f,-.2f,e),-D*cosf(a)),v(0,-.62f,0),40,0,H);}break;
 case 4:{SC=v(0,0,0);SR=1;SHALO=.75f;CEU_=.5f;float a=mx(-26,20,e)*GR_,D=mx(1.62f,1.40f,e);V p=v(D*sinf(a),.30f,-D*cosf(a));olha(p,v(.72f*cosf(a)*1.0f+.12f*sinf(a),mx(.62f,.50f,e),.72f*sinf(a)),50,mx(-.30f,-.12f,e),H);CG.expo=1.05f;}break;
 case 5:case 7:{SC=v(0,0,0);SR=.30f;SHALO=.45f;CEU_=.55f;DIAS=m==5?TS*1.1f:6.101f*cl((TS-.35f)/(DUR-.9f),0,1);for(int i=0;i<7;i++)corpo(orb(i,DIAS),(m==5?.19f:.15f)*OR_[i],TIP[i],i+DIAS*.4f,i==3?.8f:0);
   if(m==5){V k=v(38.7f*cosf(1.9f+.02f*TS),0,38.7f*sinf(1.9f+.02f*TS));corpo(k,2.1f,6,0,0);float D=26*powf(225/26.f,ss(.10f,.95f,g)),a=mx(-20,14,e)*GR_,el=mx(24,50,e)*GR_;olha(v(D*cosf(el)*sinf(a),D*sinf(el),-D*cosf(el)*cosf(a)),v(0,-.035f*D,0),40,0,H);}
   else{float D=mx(12.5f,15.2f,e),a=mx(30,-8,e)*GR_,el=mx(20,38,e)*GR_;V al=mul(orb(3,DIAS),.18f);al.y=-.7f;olha(v(D*cosf(el)*sinf(a),D*sinf(el),-D*cosf(el)*cosf(a)),al,42,0,H);}}break;
 case 6:{SC=v(0,0,0);SR=.62f;SHALO=.8f;float th=-.6f-6.2831853f*(g*1.0f);V r=v(cosf(th),0,sinf(th)),t=v(sinf(th),0,-cosf(th));V b=mul(r,2.35f);corpo(b,.22f,0,-atan2f(r.z,r.x),0);V p=add(b,add(mul(t,-mx(2.95f,2.35f,e)),add(mul(r,mx(1.0f,.80f,e)),v(0,mx(.75f,.35f,e),0))));V al=add(add(b,mul(r,-1.0f)),v(0,-.16f,0));olha(p,al,74,mx(.12f,.04f,e),H);NOITE=1.6f;}break;
 case 14:{SC=v(0,0,0);SR=.55f;SHALO=.6f;CEU_=.6f;float th=-1.0f-3.9f*g;V q=v(2.15f*cosf(th),0,2.15f*sinf(th));corpo(q,.46f,3,atan2f(-cosf(th),-sinf(th))+.4f,.9f);corpo(v(9,9,-30),.01f,0,0,0);float D=mx(13.5f,12.0f,e),el=mx(48,30,e)*GR_;olha(v(0,D*sinf(el),-D*cosf(el)),v(0,-.55f,0),40,0,H);NOITE=2.2f;}break;
 case 15:{corpo(v(0,0,0),1,3,1.1f,1);LUZ_FIXA=1;LF=norm(v(-1,.10f,-.12f));NOITE=3.2f;CEU_=.9f;float a=mx(-46,44,ss(.0f,1,e))*GR_,D=mx(4.7f,4.4f,e);olha(v(D*sinf(a),mx(.5f,.15f,e),-D*cosf(a)),v(0,-.28f,0),40,mx(.10f,-.08f,e),H);}break;
 case 17:{corpo(v(0,0,0),1,0,.6f+.03f*TS,0);SR=0;LUZ_FIXA=1;LF=norm(v(-.80f,.42f,-.42f));SHALO=.8f;float a=mx(-30,-4,e)*GR_,D=mx(4.6f,3.7f,e);olha(v(D*sinf(a),mx(.2f,.6f,e),-D*cosf(a)),v(-.10f,.18f,0),44,mx(-.08f,.06f,e),H);}break;
 case 18:{corpo(v(0,0,0),1,0,.6f,0);SC=v(-1.4f,2.3f,8);SR=1.15f;LUZ_FIXA=1;LF=norm(v(-.35f,.42f,1));NOITE=4.6f;SHALO=.8f;CEU_=1.1f;float a=mx(-22,16,e)*GR_,D=mx(3.7f,4.5f,e);olha(v(D*sinf(a),mx(.5f,.1f,e),-D*cosf(a)),v(0,-.18f,0),42,mx(.05f,-.07f,e),H);}break;
 case 19:{corpo(v(0,0,0),1,3,1.6f,1);LUZ_FIXA=1;LF=norm(v(-1,.12f,.0f));NOITE=2.6f;FAIXA=ss(.38f,.60f,g);float a=mx(-62,6,ss(0,.75f,e))*GR_,D=mx(5.3f,4.7f,e);olha(v(D*sinf(a),mx(.9f,.2f,e),-D*cosf(a)),v(0,-.26f,0),40,mx(-.12f,.05f,e),H);}break;
 case 22:{SC=v(-1.35f,2.55f,1.2f);SR=1.45f;SHALO=1+1.6f*expf(-(TS-.5f)*(TS-.5f)*5);V q=v(.92f,-1.02f,-1.1f);corpo(q,.56f,3,2.2f+.05f*TS,1.1f*mx(1,.25f,ss(2.4f,4.2f,TS)));EDIR=norm(sub(q,SC));float L_=len(sub(q,SC))-SR*.9f-.50f;ERUP=L_*ss(.25f,2.1f,TS);NOITE=1.8f;olha(v(mx(1.2f,-.5f,e),mx(-.4f,.3f,e),mx(-10.4f,-9.0f,e)),v(-.05f,.25f,0),42,mx(-.05f,.05f,e),H);}break;
 case 23:{SC=v(0,.42f,0);SR=1;SHALO=.7f;CEU_=.4f;corpo(v(mx(-.62f,.60f,g),.30f+.05f*g,-3.4f),.085f,3,0,1.5f);NOITE=.25f;olha(v(mx(-.10f,.10f,e),0,mx(-6.4f,-5.9f,e)),v(0,0,0),36,0,H);CG.expo=.95f;}break;
 case 16:{OBJ=0;CEU_=.8f;SC=v(-30,34,60);SR=.010f;float a=mx(34,10,e)*GR_,D=mx(27,21,e);V p=v(D*sinf(a),mx(2.5f,-.4f,e),D*cosf(a));KEY=norm(v(.55f,.62f,.75f));KEYC=v(1.5f,1.35f,1.2f);PN[0]=mt_painel(v(-9,7,14),v(0,0,0),5,4,v(2.6f,1.9f,1.3f));PN[1]=mt_painel(v(12,-3,4),v(0,-1,0),2.5f,5,v(.9f,1.5f,2.8f));olha(p,v(0,-2.6f,0),42,mx(-.10f,.03f,e),H);}break;
 case 24:{OBJ=1;CEU_=1.25f;SR=.008f;float a=mx(205,168,e)*GR_,D=mx(8.0f,13.0f,e);V p=v(D*sinf(a),mx(3.0f,1.6f,e),-D*cosf(a));KEY=norm(v(-.5f,.45f,-.75f));KEYC=v(1.8f,1.6f,1.4f);PN[0]=mt_painel(v(-6,5,-8),v(0,0,0),2.6f,2.2f,v(2.6f,2.2f,1.9f));PN[1]=mt_painel(v(7,-1,5),v(0,0,0),1.2f,3,v(2.6f,.60f,.18f));olha(p,v(.1f,-.45f,0),44,mx(.16f,.02f,e),H);SC=add(p,mul(add(F,add(mul(R,-.17f),mul(U,.24f))),90));}break;
 // ---- chão
 case 1:{LS=dirv(-62,13);MONTE=.42f;V p=v(0,baseh(0,0)+mx(9,34,e),0);float az=AZ1;viz(az-1.35f,9.0f,.552f,4,v(-.75f,.15f,-.7f),1,.62f);viz(az+1.25f,7.7f,.551f,2,v(-.95f,.12f,.35f),2,.62f);viz(az+.35f,10.9f,.398f,1,v(-.96f,.1f,.45f),0,.62f);viz(az-.35f,7.0f,.313f,5,v(-.7f,.15f,-.75f),0,.62f);viz(az+1.55f,10.2f,.115f,6,v(-.7f,.1f,-.75f),0,.62f);DIA=.62f;ESTR=.45f;NUVC=.35f;olha(p,add(p,dirv(az+mx(-.5f,.4f,e),mx(6.5f,6.1f,e))),10.5f,0,H);CG=MT_COR_QUENTE;}break;
 case 2:{LS=dirv(-48,17);TEM_NAVE=1;float h=13*powf(1-ss(-.25f,.80f,g),1.25f);NV=v(0,baseh(0,0)+fino(0,0,1)+h+.02f,0);FOGO=ss(.86f,.78f,g);POT=ss(9,1.5f,h)*mx(.25f,1,FOGO);PO=1;NF=1;FAR[0].p=add(NV,v(0,-.6f,0));FAR[0].dir=v(0,-1,0);FAR[0].cone=-1;FAR[0].cor=mul(v(60,34,16),FOGO);viz(17,24,1.1f,4,v(-.8f,.2f,-.55f),1,1.2f);V p=v(mx(6.5f,3.5f,e),baseh(6,-15)+1.9f,mx(-17,-14,e));olha(p,v(0,mx(5.2f,1.2f,ss(0,.85f,g)),0),46,0,H);CG=MT_COR_QUENTE;}break;
 case 8:{NH=1;HC[0][0]=0;HC[0][1]=150;HC[0][2]=17;HC[0][3]=34;LS=dirv(-.2f,8.6f);MONTE=.55f;TEM_AS=1;float y=baseh(1.2f,150)+fino(1.2f,150,150);AT=as_pose(v(1.2f,y-.03f,150),v(.15f,0,1),ss(.35f,.7f,g)*.0f,TS);V p=v(mx(-3.0f,2.2f,e),baseh(0,0)+2.2f,0);SOL2=dirv(1.85f,9.4f);SOL2R=.00465f;NUVC=.55f;DIA=.17f;SOLK=1.0f;PEDRAS=.8f;olha(p,add(p,dirv(.35f,mx(6.6f,6.95f,e))),mx(13.0f,11.0f,e),0,H);BRUMA=.0006f;}break;
 case 9:{LS=dirv(-36,60);TEM_NAVE=TEM_AS=1;NV=v(1.4f,baseh(1.4f,3)+fino(1.4f,3,1),3);V a=v(-1.9f,0,-.9f);a.y=baseh(a.x,a.z)+fino(a.x,a.z,1);AT=as_pose(a,v(.5f,0,1),0,TS);V p=v(mx(-5.6f,-1.8f,e),baseh(-3,-9)+1.35f,-9.4f);viz(24,27,.8f,2,v(-.6f,.8f,.1f),1,1.3f);DIA=1.12f;olha(p,v(mx(-1.0f,.0f,e),1.35f,0),50,0,H);FOCO=9.5f;ABER=9;CG=MT_COR_QUENTE;}break;
 case 10:case 11:{LS=dirv(118,17);MONTE=MT2;NH=1;HC[0][0]=13;HC[0][1]=150;HC[0][2]=10.5f;HC[0][3]=26;TEM_AS=1;{float x=10.5f,y=baseh(x,150)+fino(x,150,150);AT=as_pose(v(x,y-.03f,150),v(.2f,0,1),0,TS);}V p=v(mx(-1.5f,1.5f,e),baseh(0,0)+2.0f,0);DIA=1.0f;NUVC=.45f;LUZK=v(2.5f,.88f,.42f);float az=AZ2;BRUMA=.00013f;
   if(m==10){viz(az+mx(-1.9f,1.0f,g),mx(5.6f,7.5f,sinf(g*1.57f)),.552f,4,v(.10f,.22f,-1),1.2f,.52f);olha(p,add(p,dirv(az+mx(-.5f,.2f,e),mx(4.6f,5.2f,e))),mx(8.6f,7.0f,e),0,H);}
   else{int n=7;for(int i=0;i<n;i++){float u=i/(n-1.f);float ap=ss(.02f+u*.62f,.10f+u*.62f,g);if(ap<=0)continue;viz(az+mx(-1.25f,2.0f,powf(u,.75f)),6.5f+1.15f*u,.552f/(1+6.2f*powf(u,1.25f)),4,v(.10f,.22f,-1),1.2f-u,.55f*ap);}olha(p,add(p,dirv(az+mx(.15f,.45f,e),5.4f)),mx(8.2f,9.4f,e),0,H);}}break;
 case 12:{LS=dirv(3.2f,13.5f);GRANDES=0;TEM_AS=1;float y=baseh(0,0)+fino(0,0,1);AT=as_pose(v(0,y-.02f,0),v(.10f,0,1),0,TS);V p=v(mx(.9f,.35f,e),y+1.45f,mx(-6.2f,-4.1f,e));olha(p,v(.10f,y+1.50f,6),40,0,H);FOCO=5;ABER=10;NUVC=.8f;CG=MT_COR_QUENTE;}break;
 case 13:{LS=dirv(-3,21);MONTE=.7f;GRANDES=.25f;TEM_NAVE=1;NV=v(4.6f,baseh(4.6f,36)+fino(4.6f,36,10),36);TN=TS*.62f;NUVC=.95f;for(int i=0;i<2;i++){float u=g*(i?1.0f:.75f)+(i?-.05f:.12f);viz(mx(-22,19,u),(i?33:19)+6*sinf(u*3.1f),i?1.5f:1.2f,i?2:1,v(i?-.3f:.4f,-.15f,.9f),1,1.5f);}V p=v(mx(-.8f,.6f,e),baseh(0,0)+mx(1.5f,3.4f,e),0);olha(p,add(p,dirv(0,8.0f)),50,0,H);}break;
 case 20:{LS=dirv(-5,mx(1.15f,1.0f,e));GRANDES=.12f;DIA=.36f;ESTR=.9f;NUVC=.45f;LUZK=v(2.6f,.72f,.26f);CIMA=v(.050f,.036f,.066f);BAIXO=v(.018f,.011f,.013f);MONTE=.10f;TEM_AS=1;float z=26,y=baseh(-1.6f,z)+fino(-1.6f,z,10);AT=as_pose(v(-1.6f,y-.03f,z),v(-.2f,0,1),0,TS);viz(9,15,1.0f,4,v(-.65f,-.2f,-.75f),1,1.5f);V p=v(mx(3.0f,-2.4f,e),baseh(0,0)+1.7f,0);olha(p,add(p,dirv(mx(-6,-3,e),5.6f)),32,0,H);}break;
 case 21:{LS=dirv(3,3.4f);PRAIA=1;GRANDES=0;PEDRAS=.6f;MONTE=.5f;DIA=.60f;ESTR=.7f;NUVC=.75f;LUZK=v(2.7f,.90f,.32f);CIMA=v(.060f,.042f,.070f);viz(-9,14,.95f,2,v(.9f,-.1f,.35f),1,1.5f);V p=v(mx(26,18,e),mx(3.4f,2.0f,e),mx(24,62,e));olha(p,add(p,dirv(mx(-3,1.5f,e),mx(-1.0f,2.2f,e))),44,mx(-.07f,.04f,e),H);}break;
 case 25:{LS=dirv(11,7.5f);MONTE=.30f;GRANDES=.2f;TEM_NAVE=TEM_AS=1;NV=v(1.0f,baseh(1.0f,24)+fino(1.0f,24,10),24);V a=v(-2.9f,0,21);a.y=baseh(a.x,a.z)+fino(a.x,a.z,10);AT=as_pose(a,v(-.2f,0,1),0,TS);DIA=.66f;ESTR=.8f;NUVC=.55f;LUZK=v(2.9f,1.05f,.42f);viz(-5,24,1.9f,4,v(.75f,-.2f,-.62f),1,1.4f);viz(6.0f,28,1.5f,2,v(.8f,-.4f,.2f),2,1.4f);viz(-10.5f,14.5f,1.1f,5,v(.8f,-.1f,-.5f),0,1.4f);viz(2,18.5f,.7f,1,v(.8f,-.4f,.3f),0,1.4f);V p=v(mx(-1.5f,1.0f,e),baseh(0,0)+mx(1.4f,6.2f,e),mx(2,-5,e));olha(p,add(p,dirv(0,mx(9.0f,4.2f,e))),mx(46,52,e),0,H);CG=MT_COR_QUENTE;}break;
 }}
static V cor(V d,float jit,float*z){if(MODE==16||MODE==24)return objeto(P,d,jit,z);if(MODE==0||MODE>=26||(MODE>=3&&MODE<=7)||(MODE>=14&&MODE<=19)||MODE==22||MODE==23)return espaco(P,d,jit,z);return chao(P,d,jit,z);}
static int tapado(V z){V dd=sub(z,P);float dl=len(dd);dd=mul(dd,1/dl);for(int i=0;i<NC;i++){float h=esfera(P,dd,CB[i].c,CB[i].r,0);if(h>0&&h<dl*.998f)return 1;}float h=SR>0?esfera(P,dd,SC,SR,0):-1;return h>0&&h<dl*.998f;}
static void anel(float*im,int W,int H,float K,float raio,float a0,float a1,float sg,V c,float cauda){int N=(int)(160*fabsf(a1-a0)/6.28f)+2;if(raio>20)N*=2;for(int j=0;j<N;j++){float u=j/(float)N,w=(j+1)/(float)N;V a=v(raio*cosf(mx(a0,a1,u)),0,raio*sinf(mx(a0,a1,u))),b=v(raio*cosf(mx(a0,a1,w)),0,raio*sinf(mx(a0,a1,w)));if(tapado(a)||tapado(b))continue;curva(im,W,H,a,b,sg*K,mul(c,cauda>0?mx(.12f,1,powf(u,cauda)):1));}}
int main(int ac,char**av){if(getenv("AZ1"))AZ1=atof(getenv("AZ1"));if(getenv("AZ2"))AZ2=atof(getenv("AZ2"));if(getenv("MT2"))MT2=atof(getenv("MT2"));int W=atoi(av[1]),H=atoi(av[2]),f0=atoi(av[3]),f1=atoi(av[4]),stp=atoi(av[5]),SO=ac>7;JUP=carrega("jupiter.ppm");assa();
 static Shot S[64];int ns=0;{FILE*g=fopen(av[6],"r");char ln[512];while(fgets(ln,512,g)){if(ln[0]=='#')continue;float*z=(float*)&S[ns];int k=0;char*tk=strtok(ln," \t\n");while(tk&&k<16){z[k++]=atof(tk);tk=strtok(0," \t\n");}if(k>=3)ns++;}fclose(g);}
 size_t N=(size_t)W*H;float*im=malloc(N*12),*im2=malloc(N*12),*z=malloc(N*4),*z2=malloc(N*4);unsigned char*o=malloc(N*3);int w=W/2,h=H/2;float*vp=malloc((size_t)w*h*12),*vt=malloc((size_t)w*h*12),*tm=malloc((size_t)w*h*12);float K=W/1080.f;
 for(int fr=f0;fr<f1;fr+=stp){float s=fr/30.f;int k=0;while(k<ns-1&&s>=S[k+1].t0-1e-4f)k++;Shot*Q=&S[k];MODE=(int)Q->mode;DUR=Q->t1-Q->t0;S_=s;TS=s-Q->t0;PROG=cl(TS/DUR,0,1);EE=cm_suave(PROG);prepara(MODE,H);
  if(SO){float X,Y;
   #define RO(n,q) if(proj(q,W,H,&X,&Y))printf("%d %d %.1f %.1f\n",fr,n,X,Y);
   if(MODE==3){RO(0,add(SC,mul(add(mul(R,.80f),mul(U,-.55f)),SR)))RO(1,add(CB[0].c,mul(add(mul(R,.6f),mul(U,-.55f)),1)))}
   if(MODE==5){RO(2,v(-38.7f*.72f,0,38.7f*.69f))RO(3,v(6.19f*.7f,0,-6.19f*.7f))}
   if(MODE==8)RO(4,add(P,mul(SOL2,100)))
   if(MODE==7)RO(5,CB[3].c)
   if(MODE==14)RO(6,add(CB[0].c,v(0,.46f,0)))
   if(MODE==11&&NV_>0){RO(7,add(P,mul(VZ[0].d,1000)))if(NV_==7)RO(8,add(P,mul(VZ[6].d,1000)))}
   if(MODE==23)RO(9,CB[0].c)
   if(MODE==6)RO(10,CB[0].c)
   if(MODE==15){RO(11,v(-.62f,.62f,-.4f))RO(12,v(.62f,.62f,-.4f))}
   if(MODE==24)RO(13,SC)
   if(MODE==13)RO(14,add(P,mul(LS,1000)))
   continue;}
  #define RAIO(X,Y) norm(add(F,add(mul(R,((X)-W*.5f)*px),mul(U,(H*.5f-(Y))*px))))
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){V d=RAIO(x+.5f,y+.5f);float t;V c=cor(d,h01(x,y,fr&31),&t);int i=y*W+x;im[i*3]=c.x;im[i*3+1]=c.y;im[i*3+2]=c.z;z[i]=t*dot(d,F);}
  memcpy(im2,im,N*12);memcpy(z2,z,N*4);
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){int i=y*W+x;float a=0;int vz[4]={i-1,i+1,i-W,i+W};
   #define TM(j) (im2[(j)*3]/(1+im2[(j)*3])+.5f*im2[(j)*3+2]/(1+im2[(j)*3+2]))
   for(int q=0;q<4;q++){a=fmaxf(a,fabsf(TM(i)-TM(vz[q])));if(fabsf(z2[i]-z2[vz[q]])>.06f*z2[i]&&z2[i]<900)a=1;}
   int nq=(MODE==1||MODE==2||(MODE>=8&&MODE<=13)||MODE==20||MODE==21||MODE==25)?2:3;if(a>(nq==2?.095f:.060f)){float sx[3]={nq==2?.17f:.25f,.85f,.6f},sy[3]={nq==2?.80f:.8f,nq==2?.17f:.55f,.15f},iq=1.f/(nq+1);V m=v(fminf(im2[i*3],9),fminf(im2[i*3+1],9),fminf(im2[i*3+2],9));for(int q=0;q<nq;q++){float t;V c=cor(RAIO(x+sx[q],y+sy[q]),h01(x,y,(fr&31)+40+q),&t);m=add(m,v(fminf(c.x,9),fminf(c.y,9),fminf(c.z,9)));}im[i*3]=m.x*iq;im[i*3+1]=m.y*iq;im[i*3+2]=m.z*iq;}}
  if(PO){
   #pragma omp parallel for schedule(dynamic,4)
   for(int y=0;y<h;y++)for(int x=0;x<w;x++){int X=x*2+1,Y=y*2+1;V d=RAIO(X,Y);float t=z[Y*W+X]/dot(d,F),T;V c=mt_vapor(P,d,2,fminf(t,42),26,h01(x,y,fr),dpo,v(.78f,.36f,.19f),FAR,NF,&T);int i=(y*w+x)*3;vp[i]=c.x;vp[i+1]=c.y;vp[i+2]=c.z;vt[i]=vt[i+1]=vt[i+2]=T;}
   mt_borra(vp,tm,w,h,K*1.6f);mt_borra(vt,tm,w,h,K*1.6f);
   #pragma omp parallel for
   for(int y=0;y<H;y++)for(int x=0;x<W;x++){float gx=cl((x+.5f)*.5f-.5f,0,w-1.001f),gy=cl((y+.5f)*.5f-.5f,0,h-1.001f);int i=gx,j=gy;gx-=i;gy-=j;for(int c=0;c<3;c++){
     #define BL(q) L(L(q[(j*w+i)*3+c],q[(j*w+i+1)*3+c],gx),L(q[((j+1)*w+i)*3+c],q[((j+1)*w+i+1)*3+c],gx),gy)
     float*u=&im[(y*W+x)*3+c];*u=*u*BL(vt)+BL(vp);}}
   float X,Y,X2,Y2;V a=add(NV,v(0,.35f,0)),b=add(NV,v(0,-2.9f-.35f*sinf(TS*47),0));if(FOGO>0&&proj(a,W,H,&X,&Y)&&proj(b,W,H,&X2,&Y2)){float l=hypotf(X2-X,Y2-Y);int n=60;for(int i=0;i<n;i++){float u=i/(float)n;float an=(.055f+.13f*u)*l*(1+.10f*sinf(u*38-TS*90));float yy=Y+(Y2-Y)*u;if(yy>H-2)break;V g=mixv(v(1.2f,1.3f,1.6f),v(1.6f,.60f,.16f),ss(0,.6f,u));ponto(im,W,H,X+(X2-X)*u,yy,an,mul(g,FOGO*.17f*(1-u)*(1-u)));}}}
  if(ABER>0)mt_foco(im,z,W,H,FOCO,ABER*K,22*K);
  float X,Y;
  if(MODE==5||MODE==7){for(int i=0;i<7;i++){float a=OT[i]+6.2831853f*DIAS/OP[i];int q=MODE==7&&i==3;V c=i==3?v(.35f,1.5f,1.7f):v(1.0f,.42f,.20f);if(MODE==7&&!q)c=mul(c,.40f);anel(im,W,H,K,OA[i],a-6.2831853f,a,q?1.0f:MODE==5?mx(1.7f,.9f,PROG):1.2f,mul(c,q?.35f:.75f),q?0:1.6f);if(q&&DIAS>.02f)anel(im,W,H,K,OA[i],OT[i],a,3.0f,mul(c,1.3f),0);}
   if(MODE==5)anel(im,W,H,K,38.7f,0,6.2831853f,2.2f,mul(v(.75f,.85f,1.1f),ss(.25f,.55f,PROG)*1.2f),0);
   if(MODE==7)for(int i=0;i<6;i++){float a=OT[3]+6.2831853f*(i/6.1010f);V q=v(OA[3]*cosf(a),0,OA[3]*sinf(a));if(!tapado(q)&&proj(q,W,H,&X,&Y))ponto(im,W,H,X,Y,(DIAS>=i?6.5f:3.5f)*K,mul(v(.7f,1.9f,2.0f),DIAS>=i?1.3f:.35f));}}
  if(MODE==6)anel(im,W,H,K,2.35f,0,6.2831853f,1.5f,v(.50f,.20f,.10f),0);
  if(MODE==14){anel(im,W,H,K,2.15f,0,6.2831853f,1.4f,v(.45f,.20f,.11f),0);V c=CB[0].c,l=norm(sub(SC,c)),p0=mad(c,l,.47f);for(int i=0;i<16;i++){float u=(i+.5f*fmodf(TS*2,1)*2)/16.f;V a=mad(p0,l,u*1.12f),b=mad(p0,l,u*1.12f+.035f);if(!tapado(a))curva(im,W,H,a,b,2.4f*K,v(1.0f,1.7f,1.6f));}if(!tapado(mad(c,l,.49f))&&proj(p0,W,H,&X,&Y))ponto(im,W,H,X,Y,8*K,v(2,3,2.8f));}
  if(MODE==22){V q=CB[0].c;V u=norm(cross(EDIR,v(0,1,0))),g=cross(EDIR,u);for(int i=0;i<2600;i++){float per=1.6f+.9f*h01(i,1,3),t0=1.75f+per*h01(i,2,3),x=(TS-t0)/per;if(x<0)continue;x-=floorf(x);float a=6.2831853f*h01(i,3,3),r=.565f*(.80f+.42f*h01(i,4,3))*(1+.55f*x);V b=add(q,add(mul(u,r*cosf(a)),add(mul(g,r*sinf(a)),mul(EDIR,-.10f+2.6f*x*x+.5f*x))));if(tapado(b)||!proj(b,W,H,&X,&Y))continue;ponto(im,W,H,X,Y,(1.4f+2.0f*x)*K,mul(mixv(v(1.3f,.9f,.75f),v(.35f,.55f,.95f),x),.42f*(1-x)*ss(0,.08f,x)*ss(1.75f,2.4f,TS)));}}
  if(MODE==13)for(int i=0;i<NV_;i++)for(int j=1;j<26;j++){float g=PROG-j*.012f;if(g<0)break;float u=g*(i?1.0f:.75f)+(i?-.05f:.12f);V q=dirv(mx(-22,19,u),(i?33:19)+6*sinf(u*3.1f));if(proj(add(P,mul(q,1000)),W,H,&X,&Y))ponto(im,W,H,X,Y,(i?15:12)*K*(1-j*.02f),mul(v(.55f,.30f,.20f),.20f*(1-j/26.f)));}
  if(MODE==9||MODE==12||MODE==25||MODE==13)for(int i=0;i<110;i++){float zz=1.2f+9*h01(i,1,5),yy=h01(i,3,5)+.02f*sinf(S_*.6f+i),xx=h01(i,2,5)+S_*(.05f+.05f*h01(i,5,5))*(MODE==13?4:1);xx-=floorf(xx);ponto(im,W,H,xx*W,yy*H,cl(7/zz,1.0f,4.5f)*K,mul(v(1.2f,.55f,.28f),.16f*cl(1.6f/zz,0,1)));}
  mt_final(im,o,W,H,CG,fr);fwrite(o,1,N*3,stdout);fflush(stdout);}
 return 0;}
