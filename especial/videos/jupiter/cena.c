// Júpiter: planeta (mapa real NASA/Cassini PIA07782 + detalhe procedural), nuvens volumétricas em 3 camadas, sonda, interior.
// uso: ./esp largura altura quadro0 quadro1 passo planos.txt  -> rgb24 no stdout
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
static unsigned char*TX;static int TW,TH;
static void carrega(){FILE*f=fopen("mapa.ppm","rb");int m;if(!f||fscanf(f,"P6 %d %d %d",&TW,&TH,&m)!=3){fprintf(stderr,"mapa.ppm?\n");exit(2);}fgetc(f);TX=malloc(TW*TH*3);if(fread(TX,3,TW*TH,f)!=(size_t)TW*TH)exit(3);fclose(f);}
static V tex(float lon,float lat){float u=lon/(2*M_PI);u-=floorf(u);float y=cl((.5f-lat/M_PI)*TH-.5f,0,TH-1.001f),x=u*TW-.5f;if(x<0)x+=TW;int i=x,j=y;float a=x-i,b=y-j;i%=TW;int i2=(i+1)%TW;V c;float*o=&c.x;
 for(int k=0;k<3;k++){float t=L(L(TX[(j*TW+i)*3+k],TX[(j*TW+i2)*3+k],a),L(TX[((j+1)*TW+i)*3+k],TX[((j+1)*TW+i2)*3+k],a),b)/255.f;o[k]=powf(t,2.2f);}return c;}
typedef struct{float t0,t1,mode,a0,a1,b0,b1,c0,c1,d0,d1,e0,e1,f0,f1,fov;}Shot;
static int MODE;static float A,B_,C_,D_,E_,F_,PROG,TS,TG;static V P,F,R,U,SUN;static float px;
static V stars(V d){V c=v(0,0,0);for(int l=0;l<2;l++){float n=l?150:60,ax=fabsf(d.x),ay=fabsf(d.y),az=fabsf(d.z),u,w;int f;
  if(ax>=ay&&ax>=az){f=d.x>0?0:1;u=d.y/ax;w=d.z/ax;}else if(ay>=az){f=d.y>0?2:3;u=d.x/ay;w=d.z/ay;}else{f=d.z>0?4:5;u=d.x/az;w=d.y/az;}
  int i=(int)((u+1)*.5f*n),j=(int)((w+1)*.5f*n),k=f*7+l*61;if(h01(i,j,k)>.09f)continue;float U1=(i+.25f+.5f*h01(i,j,k+1))/n*2-1,Q=(j+.25f+.5f*h01(i,j,k+2))/n*2-1,m=h01(i,j,k+3);
  V s=norm(f==0?v(1,U1,Q):f==1?v(-1,U1,Q):f==2?v(U1,1,Q):f==3?v(U1,-1,Q):f==4?v(U1,Q,1):v(U1,Q,-1));V e=sub(d,s);float g=px*1.0f,I=(l?.35f:1.1f)*(.12f+m*m*m*m)*expf(-dot(e,e)/(2*g*g)),t=h01(i,j,k+4);
  c=add(c,v(I*(1-.2f*t),I*.95f,I*(.8f+.3f*t)));}return c;}
// ---------- planeta
static float raioesf(V p,V d,V c,float r,float*t2){V o=sub(p,c);float b=dot(o,d),q=b*b-dot(o,o)+r*r;if(q<0)return -1;q=sqrtf(q);if(t2)*t2=-b+q;return -b-q;}
static V planeta_cor(V n,float det){ // n = normal na esfera unitária
 float lat=asinf(cl(n.z,-1,1)),lon=atan2f(n.y,n.x)+C_*0;float zon=sinf(lat*17)*.5f+sinf(lat*9+1)*.5f;lon+=TG*.0035f*zon;
 V q=mul(n,14);float w1=fbm(v(q.x+3,q.y,q.z*2.2f+TG*.03f),4)-.5f,w2=fbm(v(q.x+40,q.y+9,q.z*2.2f-TG*.03f),4)-.5f;
 float k=.010f+.012f*det;lon+=w1*k*1.6f;lat+=w2*k;V c=tex(lon,lat);
 if(det>0){V z=mul(n,95);z.z*=2.6f;float w=fbm(v(z.x+w1*9,z.y+w1*9,z.z+w2*12),4),w3=fbm(v(z.x*3.1f+w*5,z.y*3.1f,z.z*3.1f+w*5),3);float m=1+det*((w-.5f)*.75f+(w3-.5f)*.42f);c=v(c.x*m,c.y*(m*.97f+.03f),c.z*(m*.9f+.1f));}
 float g=(c.x+c.y+c.z)/3;c=v(mx(g,c.x,1.28f),mx(g,c.y,1.22f),mx(g,c.z,1.12f));c=v(fmaxf(c.x,0),fmaxf(c.y,0),fmaxf(c.z,0));float y=.3f*c.x+.6f*c.y+.1f*c.z,kk=powf(y/.42f,.55f);return v(c.x*kk,c.y*kk*.96f,c.z*kk*.86f);}
static V io_c;static float io_r;
static V espaco(V p,V d){V o=v(p.x,p.y,p.z/.935f),e=v(d.x,d.y,d.z/.935f);float el=len(e);e=mul(e,1/el);float t=raioesf(o,e,v(0,0,0),1,0);V c;
 float ti=raioesf(p,d,io_c,io_r,0);
 if(t>0&&(ti<0||t/el<ti)){V h=mad(o,e,t),n=h;float mu=dot(n,SUN),nv=-dot(n,e);float dist=t/el,det=ss(1.6f,.25f,dist);c=planeta_cor(n,det*.9f+.1f);
  float l=ss(-.06f,.30f,mu)*powf(cl(mu,0,1),.62f);l*=.55f+.45f*powf(cl(nv,0,1),.45f);
  {V tm=sub(io_c,v(h.x,h.y,h.z*.935f));float b=dot(tm,SUN);if(b>0){V y=mad(tm,SUN,-b);float q=len(y);l*=.12f+.88f*ss(io_r*.8f,io_r*1.15f,q);}}
  c=mul(c,1.12f*l);float rim=powf(1-cl(nv,0,1),3.2f)*ss(-.15f,.35f,mu);c=add(c,mul(v(.34f,.44f,.66f),rim*.24f));return c;}
 if(ti>0){V n=norm(sub(mad(p,d,ti),io_c));float l=cl(dot(n,SUN),0,1),w=fbm(mul(n,5),4);V b=mixv(v(.85f,.68f,.26f),v(.62f,.34f,.12f),ss(.42f,.66f,w));b=mixv(b,v(.95f,.90f,.70f),ss(.60f,.78f,fbm(mul(n,9),3)));return mul(b,1.35f*powf(l,.8f));}
 c=stars(d);{float b=-dot(o,e);if(b>0){V q=mad(o,e,b);float r=len(q);float h=(r-1)/.011f;if(h<9){float mu=dot(mul(q,1/r),SUN);c=add(c,mul(v(.42f,.55f,.85f),.34f*expf(-h)*ss(-.12f,.35f,mu)));}}}
 return c;}
// ---------- nuvens (y = altura; 0 = topo do creme, -13 = marrom, -28 = tempestade de água)
static V FL[3];static float FI[3];
static float dens(V p,int o){float y=p.y,h,k;if(y>-3.2f&&y<5.2f){h=(y+3.2f)/8.4f;k=.40f+.36f*h+.10f*ss(.25f,0,h);}else if(y>-17&&y<-8.5f){h=(y+17)/8.5f;k=.43f+.31f*h+.14f*ss(.25f,0,h);}else if(y>-37&&y<-22){h=(y+37)/15.f;k=.41f+.33f*h+.10f*ss(.2f,0,h);}else return 0;
 float s=y<-20?.075f:.115f;V q=v(p.x*s+TS*.05f,p.y*s*1.15f+(y<-20?9:y<-8?5:0),p.z*s*.8f);float n=fbm(q,o>3?3:o);if(n<k-.10f)return 0;if(o>3){V w=v(p.x*.62f+TS*.1f,p.y*.62f-TS*.05f,p.z*.62f);n+=(fbm(w,o-1)-.5f)*.20f;}return cl((n-k)*7.5f,0,1);}
static V ceu(V d,float y){float up=d.y,dk=expf(fminf(y+2,0)/9.f);V z=mixv(v(.46f,.31f,.18f),v(.022f,.055f,.15f),ss(-.02f,.55f,up));V base=v(.42f,.25f,.13f);if(up<0)z=mixv(z,base,ss(0,-.35f,up));float s=cl(dot(d,SUN),0,1);z=add(z,v(.50f*powf(s,14),.31f*powf(s,16),.14f*powf(s,20)));z=add(z,mul(v(1,.88f,.66f),10*powf(s,6000)));
 V deep=mixv(v(.060f,.034f,.022f),v(.050f,.012f,.005f),ss(-22,-40,y));z=mul(z,dk);return add(z,mul(deep,1-dk));}
static V nuvens(V p,V d,float jit){V col=v(0,0,0);float T=1,t=.4f+jit*.5f;float cosT=dot(d,SUN),ph=.55f+1.5f*powf(cl(.5f+.5f*cosT,0,1),7);
 for(int i=0;i<150&&t<120;i++){V q=mad(p,d,t);float st=.16f+.026f*t;float y=q.y;
  if(d.y>.02f&&y>5.2f)break; if(y<-37&&d.y<0)break;
  float g=0;if(y>5.2f)g=(y-5.2f);else if(y<-3.2f&&y>-8.5f)g=d.y<0?y+8.5f:-3.2f-y;else if(y<-17&&y>-22)g=d.y<0?y+22:-17-y;if(g>0){float s=g/fmaxf(fabsf(d.y),.02f);if(s>st){t+=fminf(s,9)+.01f;continue;}}
  float n=dens(q,t<28?5:4);
  if(n>.01f){float dk=expf(fminf(y+3,0)/8.5f),lt=0;if(dk>.02f){for(int k=0;k<4;k++){float s=.45f*(1<<k);lt+=dens(mad(q,SUN,s),3)*s;}}
   float sh=expf(-lt*.85f)*.80f+.20f*expf(-lt*.20f),hh=y>-5?ss(-3.2f,4,y):y>-18?ss(-17,-9,y):ss(-37,-24,y);
   V alb=y>-5?v(1,.89f,.70f):y>-18?v(.72f,.42f,.23f):v(.50f,.47f,.47f);if(y>-5)alb=mixv(alb,v(.92f,.60f,.36f),.75f*ss(1.2f,-3,y)*fbm(mul(q,.05f),2)*1.5f);
   V s=had(alb,add(mul(v(1.55f,1.10f,.66f),sh*ph*dk),mul(add(mul(v(.13f,.15f,.21f),dk),v(.030f,.022f,.018f)),.35f+.75f*hh)));
   for(int k=0;k<3;k++)if(FI[k]>.01f){V r=sub(FL[k],q);float D2=dot(r,r);s=add(s,mul(v(.72f,.82f,1.25f),FI[k]*13/(D2+7)));}
   if(y<-26)s=add(s,mul(v(.22f,.045f,.010f),ss(-26,-37,y)*.7f));
   float tr=expf(-n*st*1.15f);col=add(col,mul(s,T*(1-tr)));T*=tr;if(T<.02f){T=0;break;}}
  t+=st*(n>.01f?1:1.5f);}
 V sk=ceu(d,p.y);float fg=0;{float tt=t;fg=1-expf(-tt*(p.y<-18?.035f:.012f));}
 col=add(mul(col,1-fg*(1-T)),mul(sk,fg*(1-T)));return add(col,mul(sk,T));}
// ---------- cápsula / sonda (SDF) em coordenadas da câmera
static float sdcone(V p,float h,float r1,float r2){float q=sqrtf(p.x*p.x+p.z*p.z);float y=p.y;float a=r2-r1,b=2*h;float qx=q,qy=y;float k1x=r2,k1y=h,k2x=r2-r1,k2y=2*h;float cx=qx-fminf(qx,qy<0?r1:r2),cy=fabsf(qy)-h;float t=cl(((k1x-qx)*k2x+(k1y-qy)*k2y)/(k2x*k2x+k2y*k2y),0,1);float bx=qx-k1x+k2x*t,by=qy-k1y+k2y*t;float s=(bx<0&&cy<0)?-1:1;(void)a;(void)b;return s*sqrtf(fminf(cx*cx+cy*cy,bx*bx+by*by));}
static float sdseg(V p,V a,V b,float r){V q=sub(p,a),e=sub(b,a);float h=cl(dot(q,e)/dot(e,e),0,1);return len(mad(q,e,-h))-r;}
static int MAT;static float DEF;
#pragma omp threadprivate(MAT)
static float nave(V p,int para){float c=sdcone(sub(p,v(0,.0f,0)),.26f,.62f,.34f)-.05f;if(DEF>0)c+=(fbm(mul(p,3.2f),3)-.5f)*DEF*.9f+DEF*DEF*.22f;MAT=0;float a=sdcone(sub(p,v(0,.42f,0)),.10f,.26f,.20f)-.02f;if(DEF>0)a+=DEF*.5f;if(a<c){c=a;MAT=1;}
 {float q=sqrtf(p.x*p.x+p.z*p.z),r=sqrtf((q-.62f)*(q-.62f)+(p.y+.24f)*(p.y+.24f))-.055f;if(DEF>0)r+=DEF*.4f;if(r<c){c=r;MAT=1;}}
 if(para){float an=atan2f(p.z,p.x),s=2*M_PI/10;an-=s*floorf(an/s+.5f);float q=sqrtf(p.x*p.x+p.z*p.z);V e=v(q*cosf(an),p.y,q*sinf(an));float l=sdseg(e,v(.20f,.5f,0),v(1.50f,3.55f,0),.008f);if(l<c){c=l;MAT=2;}
  V o=sub(p,v(0,3.05f,0));float r=len(o),sh=fabsf(r-1.60f)-.018f,cut=.46f-o.y;float vent=.17f-q;float k=fmaxf(fmaxf(sh,cut),vent);if(k<c){c=k;MAT=3;}}
 return c;}
static V rot(V p,float a,float b){float c=cosf(a),s=sinf(a);p=v(p.x*c-p.y*s,p.x*s+p.y*c,p.z);c=cosf(b);s=sinf(b);return v(p.x,p.y*c-p.z*s,p.y*s+p.z*c);}
static V OB;static float OS,OA,OBB,QUENTE;static int PARA; // posição na câmera (x direita, y cima, z frente), escala, ângulos
static int objeto(float X,float Y,V*out,V amb,V luz,V sl){V d=norm(v(X,Y,1));V c=mul(OB,1/OS);float bt=dot(c,d);V m=mad(c,d,-bt);V ct=PARA?v(0,2,0):v(0,.1f,0);float br=PARA?3.2f:1.25f;(void)ct;V cc=add(c,rot(ct,-OA,0));bt=dot(cc,d);m=mad(cc,d,-bt);if(dot(m,m)>br*br)return 0;
 float t=fmaxf(bt-br,.05f);for(int i=0;i<110&&t<bt+br;i++){V q=rot(sub(mul(d,t),c),OA,OBB);float s=nave(q,PARA);if(s<.0016f*t*.25f+.0006f){int ma=MAT;V n;float e=.0015f;float f0=nave(q,PARA);n=norm(v(nave(add(q,v(e,0,0)),PARA)-f0,nave(add(q,v(0,e,0)),PARA)-f0,nave(add(q,v(0,0,e)),PARA)-f0));V l=rot(sl,OA,OBB),vv=rot(d,OA,OBB);if(ma==3&&dot(n,vv)>0)n=mul(n,-1);
   float df=cl(dot(n,l),0,1),wr=cl(.5f+.5f*dot(n,l),0,1);V h=norm(sub(l,vv));float sp=powf(cl(dot(n,h),0,1),ma==1?60:24)*(ma==3?0.05f:.7f);V alb=ma==0?v(.62f,.50f,.30f):ma==1?v(.55f,.56f,.58f):ma==2?v(.7f,.7f,.68f):v(.86f,.83f,.78f);
   if(ma==0){alb=mul(alb,.8f+.4f*noise(mul(q,16)));float an=atan2f(q.z,q.x)*8/M_PI;if(fabsf(an-floorf(an)-.5f)>.47f)alb=mul(alb,.45f);}
   if(ma==3){float an=atan2f(q.z,q.x)*10/M_PI;float fr=an-floorf(an);alb=mul(alb,((int)floorf(an)&1)?1.0f:.74f);alb=mul(alb,1-.35f*ss(.44f,.5f,fabsf(fr-.5f)));float yy=q.y*7;if(fabsf(yy-floorf(yy)-.5f)>.46f)alb=mul(alb,.72f);df=mx(df,wr,.6f);}
   V col=add(had(alb,add(mul(luz,df),mul(amb,.45f+.55f*wr))),mul(luz,sp*.5f));if(QUENTE>0){float k=QUENTE*(.45f+.9f*fbm(mul(q,2.6f),3))*(1.1f-.6f*ss(-.3f,.6f,q.y));if(ma!=3)col=add(col,v(3.2f*k*k,.75f*k*k*k,.10f*k*k*k));}
   if(DEF>.35f){float k=ss(.35f,1.f,DEF);if(noise(mul(q,7))<k*.95f-.05f)return 0;col=add(col,v(2.8f*k,1.1f*k,.25f*k));}
   *out=col;return 1;}t+=s*.75f;}return 0;}
// plasma da entrada: arco na frente do escudo + rastro para trás
static V plasma(float X,float Y,float I){V d=norm(v(X,Y,1)),c=mul(OB,1/OS),col=v(0,0,0);float bt=dot(c,d);for(int i=0;i<44;i++){float t=bt-3.4f+6.8f*(i+.5f)/44;V q=rot(sub(mul(d,t),c),OA,OBB);float r=sqrtf(q.x*q.x+q.z*q.z);float y=q.y;
  float sh=y+.62f-.42f*r*r; // superfície do choque (na frente = -y)
  float a=expf(-sh*sh*100)*expf(-r*r*.45f)*(1-ss(.8f,2.6f,r));float back=y>-.55f?1:0;float wr=.72f+.16f*(y+.5f);float n=fbm(v(q.x*2.2f,y*1.1f-TS*9,q.z*2.2f),4);float dr=(r-wr*.75f)/fmaxf(.30f+.06f*(y+.6f),.05f),b=back*expf(-dr*dr)*powf(cl(n*1.7f-.45f,0,1.3f),1.7f)*expf(-(y+.5f)*.42f);
  float w=6.8f/44;col=add(col,mul(v(5.2f,3.0f,1.7f),a*w*I*.62f));col=add(col,mul(v(4.2f,1.35f,.32f),b*w*I*.50f));}return col;}
// ---------- fundo: gás quente que vira líquido (A = 0..1 profundidade)
static V fundo(V d,float jit){V col=v(0,0,0);float T=1;float liq=ss(.35f,.8f,A);for(int i=0;i<26;i++){float t=.35f+(i+jit)*.30f;V q=add(P,mul(d,t));V w=v(q.x*.55f,q.y*.55f+TS*.10f,q.z*.55f);float a=fbm(w,3),b=fbm(v(w.x+4+a*2.2f,w.y+a*2.0f,w.z+7),3);V z=v(w.x*2+b*3.4f*liq+a,w.y*2+a*3.0f*liq,w.z*2+b*2.0f*liq);float n=fbm(z,3);
  float fil=powf(1-fabsf(2*n-1),mx(2.2f,6.f,liq)),hz=cl((n-.46f)*3.4f,0,1);float e=mx(hz*.75f,fil*1.25f+hz*.18f,liq);
  V hot=mixv(v(.30f,.035f,.006f),v(1.25f,.27f,.035f),ss(.10f,.85f,A));V hot2=mixv(hot,v(2.6f,1.10f,.26f),powf(fil,2.4f)*liq);
  float I=.05f+1.0f*ss(0,.6f,A);float s=.30f;col=add(col,mul(hot2,T*e*I*s*.42f));T*=expf(-(hz*.55f+.16f)*s*mx(1.1f,1.7f,liq));}
 {float y=.3f*col.x+.6f*col.y+.1f*col.z,k3=powf(y/.30f+1e-6f,mx(.75f,1.9f,liq));col=mul(col,fminf(k3,2.6f)*.62f);}
 return add(col,mul(mixv(v(.003f,.001f,.001f),v(.045f,.009f,.002f),A),T));}
// ---------- hidrogênio metálico
static V metal(float X,float Y){float t=TS*.16f;V p=v(X*2.1f*A,Y*2.1f*A+TS*.12f,t);
 #define HM(q) ({V _q=q;float a_=fbm(_q,4);float b_=fbm(v(_q.x*1.3f+a_*2.6f+5,_q.y*1.3f+a_*2.2f,_q.z+3),4);fbm(v(_q.x*1.1f+b_*3.2f,_q.y*1.1f+a_*2.4f,_q.z*1.2f),4);})
 float e=.012f,h=HM(p),hx=HM(v(p.x+e,p.y,p.z)),hy=HM(v(p.x,p.y+e,p.z));V n=norm(v(-(hx-h)/e*.62f,-(hy-h)/e*.62f,1));V r=v(2*n.z*n.x,2*n.z*n.y,2*n.z*n.z-1);
 float s1=powf(cl(dot(r,norm(v(-.5f,.75f,.55f))),0,1),14),s2=powf(cl(dot(r,norm(v(.8f,-.2f,.5f))),0,1),9),en=.5f+.5f*r.y;V c=mixv(v(.020f,.013f,.013f),v(.16f,.125f,.105f),en*en);c=add(c,mul(v(1.9f,1.50f,1.10f),s1));c=add(c,mul(v(.95f,.36f,.12f),s2*.8f));float gl=ss(.60f,.80f,h);c=add(c,mul(v(1.1f,.42f,.12f),gl*.5f));return c;}
// hidrogênio já líquido: mesma dobra do metal, em âmbar
static V liquido(float X,float Y){V p=v(X*1.15f,Y*1.15f-TS*.10f,TS*.13f+5);float e=.012f,h=HM(p),hx=HM(v(p.x+e,p.y,p.z)),hy=HM(v(p.x,p.y+e,p.z));V n=norm(v(-(hx-h)/e*.50f,-(hy-h)/e*.50f,1));V r=v(2*n.z*n.x,2*n.z*n.y,2*n.z*n.z-1);
 V c=mixv(v(.10f,.016f,.003f),v(.85f,.27f,.045f),ss(.30f,.68f,h));c=add(c,mul(v(1.6f,.85f,.30f),powf(cl(dot(r,norm(v(-.4f,.8f,.5f))),0,1),12)));return add(c,mul(v(.55f,.14f,.02f),.5f+.5f*r.y));}
// ---------- corte do planeta
static V corte(V p,V d){float t=raioesf(p,d,v(0,0,0),1,0);if(t<0)return stars(d);V h=mad(p,d,t);
 // fatia removida: x>0 e y<0 (de frente para a câmera)
 V ax=norm(v(cosf(C_),sinf(C_),0)),ay=v(-ax.y,ax.x,0);float hx=dot(h,ax),hy=dot(h,ay);V sun=SUN;
 if(!(hx>0&&hy>0)){float mu=dot(h,sun),nv=-dot(h,d);V c=planeta_cor(h,.15f);float l=.05f+1.1f*powf(cl(mu,0,1),.6f)*(.5f+.5f*powf(cl(nv,0,1),.5f));return add(mul(c,l),mul(v(.3f,.4f,.6f),powf(1-cl(nv,0,1),4)*.15f));}
 float best=1e9;V q=h;int k=0;float dx=dot(d,ax),dy=dot(d,ay),px_=dot(p,ax),py_=dot(p,ay);
 if(dx<0){float s=-px_/dx;V z=mad(p,d,s);if(s>t&&dot(z,ay)>0&&dot(z,z)<1&&s<best){best=s;q=z;k=1;}} if(dy<0){float s=-py_/dy;V z=mad(p,d,s);if(s>t&&dot(z,ax)>0&&dot(z,z)<1&&s<best){best=s;q=z;k=2;}}
 if(!k){float t2;raioesf(p,d,v(0,0,0),1,&t2);q=mad(p,d,t2);V c=planeta_cor(q,.1f);return mul(c,.18f);}
 float r=len(q),n=fbm(v(q.x*5+TS*.05f,q.y*5,q.z*5),4)-.5f,n2=fbm(v(q.x*17,q.y*17+TS*.12f,q.z*17),4)-.5f,rr=r+n*.045f;
 V gas=v(.42f,.26f,.13f),liq=v(.17f,.060f,.026f),met=v(.050f,.075f,.125f),nuc=v(1.7f,.62f,.13f);V c=mixv(met,liq,ss(.76f,.88f,rr));c=mixv(c,gas,ss(.93f,.985f,rr));float fl=powf(1-fabsf(2*fbm(v(q.x*7+n*4,q.y*7+n*4+TS*.06f,q.z*7),4)-1),7);if(rr<.84f)c=add(c,mul(v(.36f,.46f,.70f),fl*.42f*(1-ss(.72f,.84f,rr))));
 float cr=r+n*.20f;c=mixv(c,nuc,.92f*(1-ss(.10f,.50f,cr)));c=mul(c,1+n2*.5f);c=mul(c,k==1?1.0f:.80f);return mul(c,1.05f);}
// ---------- pós e desenho 2D
static void blur(float*a,float*tmp,int w,int h,float sg){int Q=(int)(4.4f*sg);float k[256],s=0;for(int i=0;i<=Q;i++){k[i]=expf(-.5f*i*i/(sg*sg));s+=i?2*k[i]:k[i];}for(int i=0;i<=Q;i++)k[i]/=s;
 #pragma omp parallel for
 for(int y=0;y<h;y++)for(int x=0;x<w;x++)for(int c=0;c<3;c++){float t=a[(y*w+x)*3+c]*k[0];for(int i=1;i<=Q;i++){int l=x-i<0?0:x-i,r=x+i>=w?w-1:x+i;t+=k[i]*(a[(y*w+l)*3+c]+a[(y*w+r)*3+c]);}tmp[(y*w+x)*3+c]=t;}
 #pragma omp parallel for
 for(int y=0;y<h;y++)for(int x=0;x<w;x++)for(int c=0;c<3;c++){float t=tmp[(y*w+x)*3+c]*k[0];for(int i=1;i<=Q;i++){int l=y-i<0?0:y-i,r=y+i>=h?h-1:y+i;t+=k[i]*(tmp[(l*w+x)*3+c]+tmp[(r*w+x)*3+c]);}a[(y*w+x)*3+c]=t;}}
static void linha(float*im,int W,int H,float ax,float ay,float bx,float by,float sg,V c){float L_=hypotf(bx-ax,by-ay);int n=(int)(L_/(sg*.8f))+1;if(n>3000)return;int Q=(int)(3*sg)+1;for(int i=0;i<n;i++){float f=(i+.5f)/n,cx=ax+(bx-ax)*f,cy=ay+(by-ay)*f;for(int y=(int)cy-Q;y<=(int)cy+Q;y++)for(int x=(int)cx-Q;x<=(int)cx+Q;x++)if(x>=0&&y>=0&&x<W&&y<H){float e=.32f*expf(-((x-cx)*(x-cx)+(y-cy)*(y-cy))/(2*sg*sg));float*p=im+(y*W+x)*3;p[0]+=e*c.x;p[1]+=e*c.y;p[2]+=e*c.z;}}}
static void raio(float*im,int W,int H,float x,float y,float x2,float y2,float amp,int lv,int seed,float sg,V c){if(lv==0){linha(im,W,H,x,y,x2,y2,sg,c);return;}float mxx=(x+x2)/2+(h01(seed,lv,1)-.5f)*amp,my=(y+y2)/2+(h01(seed,lv,2)-.5f)*amp*.5f;raio(im,W,H,x,y,mxx,my,amp*.55f,lv-1,seed*2+1,sg,c);raio(im,W,H,mxx,my,x2,y2,amp*.55f,lv-1,seed*2+2,sg,c);
 if(lv>=3&&h01(seed,lv,3)<.45f)raio(im,W,H,mxx,my,mxx+(h01(seed,lv,4)-.5f)*amp*2.2f,my+amp*(.5f+h01(seed,lv,5)),amp*.4f,lv-2,seed*2+77,sg*.6f,mul(c,.45f));}
static int proj(V q,int W,int H,float*x,float*y){V r=sub(q,P);float z=dot(r,F);if(z<.05f)return 0;*x=W*.5f+dot(r,R)/z/px;*y=H*.5f-dot(r,U)/z/px;return 1;}
int main(int ac,char**av){int W=atoi(av[1]),H=atoi(av[2]),f0=atoi(av[3]),f1=atoi(av[4]),stp=atoi(av[5]);carrega();
 static Shot S[64];int ns=0;{FILE*g=fopen(av[6],"r");char ln[512];while(fgets(ln,512,g)){if(ln[0]=='#')continue;float*z=(float*)&S[ns];int k=0;char*tk=strtok(ln," \t\n");while(tk&&k<16){z[k++]=atof(tk);tk=strtok(0," \t\n");}if(k==16)ns++;}fclose(g);}
 float*im=malloc(W*H*12),*lo=malloc(W*H*12);unsigned char*o=malloc(W*H*3);int w=W/4,h=H/4;float*q=malloc(w*h*12),*q1=malloc(w*h*12),*q2=malloc(w*h*12),*tm=malloc(w*h*12);
 for(int fr=f0;fr<f1;fr+=stp){float s=fr/30.f;int k=0;while(k<ns-1&&s>=S[k+1].t0-1e-4f)k++;Shot*Q=&S[k];MODE=(int)Q->mode;float D=Q->t1-Q->t0;TS=s-Q->t0;TG=TS;PROG=cl(TS/D,0,1);float e=PROG*PROG*(3-2*PROG)*.5f+PROG*.5f;
  #define I_(a) mx(Q->a##0,Q->a##1,e)
  A=I_(a);B_=I_(b);C_=I_(c)*M_PI/180;D_=I_(d)*M_PI/180;E_=I_(e)*M_PI/180;F_=I_(f);px=2*tanf(Q->fov*.5f*M_PI/180)/H;io_r=0;io_c=v(99,99,99);PARA=0;OS=0;QUENTE=0;DEF=0;
  int espac=MODE==0||MODE==3||MODE==5||MODE==6;
  if(espac){float R0=Q->a0*powf(Q->a1/Q->a0,e),la=B_*M_PI/180;P=v(R0*cosf(la)*cosf(C_),R0*cosf(la)*sinf(C_),R0*sinf(la));F=norm(mul(P,-1));R=norm(cross(F,v(0,0,1)));U=cross(R,F);V f=add(mul(F,cosf(E_)),mul(U,sinf(E_))),u=add(mul(U,cosf(E_)),mul(F,-sinf(E_)));F=f;U=u;V r=add(mul(R,cosf(D_)),mul(U,sinf(D_)));U=add(mul(U,cosf(D_)),mul(R,-sinf(D_)));R=r;
   float sl=C_+F_*M_PI/180;SUN=norm(v(cosf(sl),sinf(sl),.10f));if(MODE==0&&F_<900){float a=C_+(.62f-.03f*TS);io_r=.026f;io_c=v(1.75f*cosf(a),1.75f*sinf(a),-.05f);}}
  else{ // nuvens e interior: A altura, B_ rumo (graus), D_ rolagem, E_ inclinação, F_ avanço
   float hd=B_*M_PI/180;P=v(F_*sinf(hd),A,F_*cosf(hd));F=v(sinf(hd)*cosf(E_),sinf(E_),cosf(hd)*cosf(E_));R=norm(cross(v(0,1,0),F));U=cross(F,R);V r=add(mul(R,cosf(D_)),mul(U,sinf(D_)));U=add(mul(U,cosf(D_)),mul(R,-sinf(D_)));R=r;SUN=norm(v(.42f,.30f,.86f));}
  if(MODE==2)P=v(C_*0+3,-TS*.55f,1); 
  for(int i=0;i<3;i++){FI[i]=0;} int rs=0;float rx=0,ry=0,ri=0;
  if(MODE==1&&A<-9){for(int i=0;i<3;i++){float per=1.15f+.45f*i,tt=s/per+i*.37f;int sl=(int)floorf(tt);float x=(tt-sl)*per;if(h01(sl,i,5)<.72f){float en=x<.34f?(expf(-x*9)+.8f*expf(-fabsf(x-.16f)*26)):0;FI[i]=en*ss(-9,-20,A)*(.6f+.8f*h01(sl,i,6));float dst=9+14*h01(sl,i,7),an=(h01(sl,i,8)-.5f)*.9f;V dir=add(mul(F,cosf(an)),mul(R,sinf(an)));dir.y=0;FL[i]=mad(P,norm(dir),dst);FL[i].y=A-1.5f+5*(h01(sl,i,9)-.4f);
     if(i==0&&A<-17&&FI[i]>.05f&&proj(FL[i],W,H,&rx,&ry)){rs=sl+11;ri=FI[i];}}}}
  int esc=(MODE==1||MODE==2||MODE==4)?2:1;int WW=W/esc,HH=H/esc;float*al=esc>1?lo:im;
  if(MODE==7){memset(o,0,W*H*3);fwrite(o,1,W*H*3,stdout);continue;}
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=0;y<HH;y++)for(int x=0;x<WW;x++){V c=v(0,0,0);int n=espac?2:1;for(int j=0;j<n;j++){float jx=n>1?(j?.75f:.25f):.5f,jy=n>1?(j?.25f:.75f):.5f;float X=((x+jx)*esc-W*.5f)*px,Y=(H*.5f-(y+jy)*esc)*px;V d=norm(add(F,add(mul(R,X),mul(U,Y))));
    V k2=MODE==0||MODE==3||MODE==5?espaco(P,d):MODE==1?nuvens(P,d,h01(x,y,fr&7)):MODE==2?({V a_=fundo(d,h01(x,y,fr&7));float m_=.86f*ss(.56f,.80f,A);m_>0?mixv(a_,liquido(X,Y),m_):a_;}):MODE==4?metal(X,Y):corte(P,d);c=add(c,mul(k2,1.f/n));}float*z=al+(y*WW+x)*3;z[0]=c.x;z[1]=c.y;z[2]=c.z;}
  if(esc>1){ // suaviza o ruído do passo e amplia
   blur(lo,im,WW,HH,.75f);float*t2=malloc(WW*HH*12);memcpy(t2,lo,WW*HH*12);
   #pragma omp parallel for
   for(int y=0;y<H;y++)for(int x=0;x<W;x++){float gx=cl((x+.5f)/esc-.5f,0,WW-1.001f),gy=cl((y+.5f)/esc-.5f,0,HH-1.001f);int i=gx,j=gy;gx-=i;gy-=j;for(int c=0;c<3;c++)im[(y*W+x)*3+c]=L(L(t2[(j*WW+i)*3+c],t2[(j*WW+i+1)*3+c],gx),L(t2[((j+1)*WW+i)*3+c],t2[((j+1)*WW+i+1)*3+c],gx),gy);}free(t2);}
  // objetos
  int ob=0;V amb=v(.3f,.3f,.35f),luz=v(2,1.8f,1.5f),sl=v(dot(SUN,R),dot(SUN,U),dot(SUN,F));float pl=0;
  if(MODE==3){ob=1;OB=v(.10f+.05f*sinf(s*9)*.3f,.35f,5.2f);OS=1;OA=-.62f+.02f*sinf(s*13);OBB=.45f;pl=ss(0,.35f,PROG)*(1-.55f*ss(.8f,1,PROG));QUENTE=.25f*pl;}
  if(MODE==1&&Q->c0>0.5f){ob=1;PARA=1;float sw=.09f*sinf(s*1.1f)+.03f*sinf(s*2.3f);float z=mx(13.5f,9.0f,e);OB=v(-.35f+.5f*sinf(s*.5f)*.4f,-2.0f+mx(1.1f,-.2f,e),z);OS=1;OA=sw;OBB=.10f;float dk=expf(fminf(A+3,0)/8.5f);amb=add(mul(v(.24f,.25f,.29f),dk),v(.05f,.030f,.020f));luz=mul(v(1.9f,1.45f,.95f),dk);for(int i=0;i<3;i++){amb=add(amb,mul(v(.8f,.9f,1.2f),FI[i]*.8f));}if(Q->c0>1.5f){QUENTE=mx(.25f,1.0f,e);}}
  if(MODE==2&&Q->c0>0.5f){ob=1;OB=v(.05f,.35f,mx(4.4f,3.9f,e));OS=1;OA=.5f+TS*.16f;OBB=.35f+TS*.10f;DEF=1.05f*ss(.18f,1.12f,PROG);QUENTE=mx(.12f,1.15f,PROG*PROG);amb=v(.10f,.045f,.030f);luz=v(.95f,.36f,.11f);sl=norm(v(.3f,-.7f,.2f));}
  if(ob){
   #pragma omp parallel for schedule(dynamic,8)
   for(int y=0;y<H;y++)for(int x=0;x<W;x++){float*z=im+(y*W+x)*3;V a=v(0,0,0);int n=0;for(int j=0;j<2;j++){V c;float X=(x+(j?.75f:.25f)-W*.5f)*px,Y=(H*.5f-(y+(j?.25f:.75f)))*px;if(objeto(X,Y,&c,amb,luz,sl)){a=add(a,c);n++;}}
     if(n){float f=n*.5f;float fg=MODE==1?.05f:0;z[0]=mx(z[0],mx(a.x/n,z[0],fg),f);z[1]=mx(z[1],mx(a.y/n,z[1],fg),f);z[2]=mx(z[2],mx(a.z/n,z[2],fg),f);}
     if(pl>0){V c=plasma((x+.5f-W*.5f)*px,(H*.5f-y-.5f)*px,pl);z[0]+=c.x;z[1]+=c.y;z[2]+=c.z;}}}
  float K=W/1080.f;
  if(MODE==2&&Q->c0<.5f){float g=.5f*H/tanf(Q->fov*.5f*M_PI/180);for(int i=0;i<420;i++){float X=(h01(i,1,1)-.5f)*9,Z=.5f+7*h01(i,2,1),sp=2.6f+1.6f*h01(i,3,1),Y=fmodf(h01(i,4,1)*14+TS*sp,14)-7;float x=X/Z*g+W*.5f,y=H*.5f-Y/Z*g,l=sp/45/Z*g;if(x<-9||x>W+9||y<-90||y>H+90)continue; // poeira subindo na luz da nave: dá a sensação de queda
    float I=(.30f+1.5f*powf(h01(i,5,1),3))*cl(2.2f/Z,.2f,1.5f)*(1-ss(4.5f,7.5f,Z))*(1-.55f*ss(.4f,.9f,A));linha(im,W,H,x,y,x,y+l,cl(1.5f/Z,.6f,1.7f)*K+.1f,mul(v(1.6f,.95f,.55f),I));}}
  if(rs){float yb=ry+H*(.26f+.2f*h01(rs,3,3)),xb=rx+(h01(rs,4,4)-.5f)*W*.35f;raio(im,W,H,rx,ry-H*.05f,xb,yb,W*.22f,6,rs,1.9f*K,mul(v(3.2f,3.8f,5.4f),cl(ri*1.7f,0,1.5f)));}
  if(MODE==4)for(int i=0;i<5;i++){float per=.42f+.13f*i,tt=s/per+i*.31f;int sl2=(int)floorf(tt);float x=tt-sl2;if(h01(sl2,i,1)<.6f){float I=expf(-x*3.2f)*(.6f+.4f*sinf(x*60));float ax=W*(.05f+.9f*h01(sl2,i,2)),ay=H*(.08f+.75f*h01(sl2,i,3)),an=6.28f*h01(sl2,i,4),l=W*(.35f+.4f*h01(sl2,i,5));raio(im,W,H,ax,ay,ax+l*cosf(an),ay+l*sinf(an),W*.17f,6,sl2*7+i,1.5f*K,mul(v(2.6f,3.3f,5.2f),I));}}
  if(MODE==5){ // linhas do campo magnético (dipolo inclinado) + auroras
   float ti=.17f;V m=v(sinf(ti)*cosf(C_+1.2f),sinf(ti)*sinf(C_+1.2f),cosf(ti)),a1=norm(cross(m,v(0,1,.1f))),a2=cross(m,a1);float ap=ss(.02f,.45f,PROG);
   for(int l=0;l<4;l++)for(int f=0;f<16;f++){float LL=1.75f+l*.72f,ph=f*2*M_PI/16+l*.2f+s*.06f;float lx=0,ly=0;int ok=0;int N=90;for(int i=0;i<=N;i++){float th=.05f+(M_PI-.1f)*i/N,rr=LL*sinf(th)*sinf(th);if(rr<1.0f){ok=0;continue;}V z=add(mul(m,rr*cosf(th)),add(mul(a1,rr*sinf(th)*cosf(ph)),mul(a2,rr*sinf(th)*sinf(ph))));float X,Y;V dd=sub(z,P);float dl=len(dd);dd=mul(dd,1/dl);float t=raioesf(P,dd,v(0,0,0),.985f,0);int vis=!(t>0&&t<dl)&&proj(z,W,H,&X,&Y);
     if(vis&&ok){float u=(float)i/N,pu=u*2.2f-s*.55f+f*.13f;pu-=floorf(pu);float I=ap*(.16f+1.1f*powf(pu,7))*(1-ss(ap*1.05f,ap*1.05f+.05f,fabsf(u-.5f)*2*0+u*.9f))*(l==3?.6f:1);linha(im,W,H,lx,ly,X,Y,1.25f*K,mul(v(.50f,.85f,1.9f),I));}lx=X;ly=Y;ok=vis;}}
   for(int sg=-1;sg<=1;sg+=2)for(int i=0;i<180;i++){float ph=i*2*M_PI/180,th=.27f+.03f*sinf(ph*3+s);V z=add(mul(m,sg*cosf(th)),add(mul(a1,sinf(th)*cosf(ph)),mul(a2,sinf(th)*sinf(ph))));z.z*=.95f;V dd=sub(z,P);float dl=len(dd);dd=mul(dd,1/dl);float t=raioesf(P,dd,v(0,0,0),.93f,0),X,Y;if(!(t>0&&t<dl)&&proj(mul(z,1.012f),W,H,&X,&Y)){float I=ap*(.5f+.8f*noise(v(ph*3,s*1.4f,sg)));linha(im,W,H,X,Y,X+1,Y-7*K*I,2.6f*K,mul(v(.55f,.62f,2.2f),I*1.3f));}}}
  // número inválido viraria um bloco branco no brilho: troca pelo vizinho (roda depois de TUDO que desenha em im)
  for(int i=0;i<W*H*3;i++){union{float f;unsigned u;}b;b.f=im[i];if((b.u&0x7f800000u)==0x7f800000u||(b.u>>31))im[i]=i>2?im[i-3]:0;}
  #pragma omp parallel for
  for(int y=0;y<h;y++)for(int x=0;x<w;x++)for(int c=0;c<3;c++){float a=0;for(int j=0;j<4;j++)for(int i=0;i<4;i++){float z=im[((y*4+j)*W+x*4+i)*3+c];a+=z>12?12:z;}q[(y*w+x)*3+c]=a/16;}
  memcpy(q1,q,w*h*12);memcpy(q2,q,w*h*12);blur(q,tm,w,h,W/540.f);blur(q1,tm,w,h,W/120.f);blur(q2,tm,w,h,W/34.f);
  #pragma omp parallel for
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){float gx=cl((x+.5f)/4-.5f,0,w-1.001f),gy=cl((y+.5f)/4-.5f,0,h-1.001f);int i=gx,j=gy;gx-=i;gy-=j;float vx=(x-W*.5f)/W,vy=(y-H*.5f)/H,vg=1-.5f*(vx*vx+vy*vy);
   #define BB(Z,c) ((Z[(j*w+i)*3+c]*(1-gx)+Z[(j*w+i+1)*3+c]*gx)*(1-gy)+(Z[((j+1)*w+i)*3+c]*(1-gx)+Z[((j+1)*w+i+1)*3+c]*gx)*gy)
   for(int c=0;c<3;c++){float a=im[(y*W+x)*3+c]*.84f+BB(q,c)*.10f+BB(q1,c)*.07f+BB(q2,c)*.06f;a*=vg;a=a*(2.51f*a+.03f)/(a*(2.43f*a+.59f)+.14f);a=powf(cl(a,0,1),1/2.2f);a+=(h01(x,y,fr*3+7)-.5f)*.011f;o[(y*W+x)*3+c]=(unsigned char)(cl(a,0,1)*255+.5f);}}
  fwrite(o,1,W*H*3,stdout);fflush(stdout);}
 return 0;}
