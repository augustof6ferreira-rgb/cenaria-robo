// Estrela de nêutrons: luz curva (Schwarzschild, rs=1, raio 3.07), feixes de pulsar, cidade em 3D, balança, explosão, astronautas em corrente.
// uso: ./esp largura altura quadro0 quadro1 passo planos.txt  -> rgb24 no stdout. Mapas da Terra: NASA (Blue Marble / Black Marble).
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
#define L(a,b,t) ((a)+((b)-(a))*(t))
static inline float noise(V p){int i=(int)floorf(p.x),j=(int)floorf(p.y),k=(int)floorf(p.z);float x=p.x-i,y=p.y-j,z=p.z-k;x=x*x*(3-2*x);y=y*y*(3-2*y);z=z*z*(3-2*z);
 return L(L(L(h01(i,j,k),h01(i+1,j,k),x),L(h01(i,j+1,k),h01(i+1,j+1,k),x),y),L(L(h01(i,j,k+1),h01(i+1,j,k+1),x),L(h01(i,j+1,k+1),h01(i+1,j+1,k+1),x),y),z);}
static inline float fbm(V p,int o){float a=.5f,s=0,n=0;for(int i=0;i<o;i++){s+=a*noise(p);n+=a;p=v(p.x*2.03f+17,p.y*2.03f+5,p.z*2.03f+9);a*=.5f;}return s/n;}
static inline float crista(V p,int o){float a=.5f,s=0,n=0;for(int i=0;i<o;i++){float r=1-fabsf(2*noise(p)-1);s+=a*r*r;n+=a;p=v(p.x*2.1f+7,p.y*2.1f+15,p.z*2.1f+3);a*=.5f;}return s/n;}
typedef struct{unsigned char*d;int w,h;}Mapa;static Mapa TER,NOI;
static Mapa carrega(const char*n){Mapa m={0,0,0};FILE*f=fopen(n,"rb");int q;if(!f||fscanf(f,"P6 %d %d %d",&m.w,&m.h,&q)!=3){fprintf(stderr,"%s?\n",n);exit(2);}fgetc(f);m.d=malloc(m.w*m.h*3);if(fread(m.d,3,m.w*m.h,f)!=(size_t)m.w*m.h)exit(3);fclose(f);return m;}
static V tex(Mapa*m,V n){float lat=asinf(cl(n.y,-1,1)),lon=atan2f(n.x,n.z),u=lon/(2*M_PI)+.5f;u-=floorf(u);float y=cl((.5f-lat/M_PI)*m->h-.5f,0,m->h-1.001f),x=u*m->w-.5f;if(x<0)x+=m->w;int i=x,j=y;float a=x-i,b=y-j;i%=m->w;int i2=(i+1)%m->w;V c;float*o=&c.x;
 for(int k=0;k<3;k++){float t=L(L(m->d[(j*m->w+i)*3+k],m->d[(j*m->w+i2)*3+k],a),L(m->d[((j+1)*m->w+i)*3+k],m->d[((j+1)*m->w+i2)*3+k],a),b)/255.f;o[k]=powf(t,2.2f);}return c;}
typedef struct{float t0,t1,mode,a0,a1,b0,b1,c0,c1,d0,d1,e0,e1,f0,f1,fov;}Shot;
static Shot*Q;static int MODE;static float A,B_,C_,D_,E_,F_,PROG,TS,S_;static V P,F,R,U;static float px;
static const float RS=3.07f;
static float FASE,DFASE,KB;static V EM; // fase do giro, giro durante a exposição, força da curva da luz, eixo magnético (corpo)
static V stars(V d,float br){V c=v(0,0,0);for(int l=0;l<3;l++){float n=l==0?55:l==1?120:230,ax=fabsf(d.x),ay=fabsf(d.y),az=fabsf(d.z),u,w;int f;
  if(ax>=ay&&ax>=az){f=d.x>0?0:1;u=d.y/ax;w=d.z/ax;}else if(ay>=az){f=d.y>0?2:3;u=d.x/ay;w=d.z/ay;}else{f=d.z>0?4:5;u=d.x/az;w=d.y/az;}
  int i=(int)((u+1)*.5f*n),j=(int)((w+1)*.5f*n),k=f*7+l*61;if(h01(i,j,k)>(l==2?.16f:.09f))continue;float U1=(i+.25f+.5f*h01(i,j,k+1))/n*2-1,Q1=(j+.25f+.5f*h01(i,j,k+2))/n*2-1,m=h01(i,j,k+3);
  V s=norm(f==0?v(1,U1,Q1):f==1?v(-1,U1,Q1):f==2?v(U1,1,Q1):f==3?v(U1,-1,Q1):f==4?v(U1,Q1,1):v(U1,Q1,-1));V e=sub(d,s);float g=px*(l==0?1.25f:.95f),I=(l==0?2.0f:l==1?.6f:.22f)*(.10f+m*m*m*m)*expf(-dot(e,e)/(2*g*g)),t=h01(i,j,k+4);
  c=add(c,v(I*(.75f+.4f*t),I*.92f,I*(1.25f-.45f*t)));}
 float q=dot(d,v(.36f,.80f,.48f)),b=expf(-q*q*11);if(b>.02f){float n=fbm(mul(d,3.1f),4),k=fbm(add(mul(d,6.3f),v(9,2,4)),4);float du=ss(.40f,.66f,k+.18f*expf(-q*q*160));float g=b*(.25f+1.3f*n*n)*(1-.82f*du);c=add(c,v(g*.062f,g*.058f,g*.085f));c=add(c,mul(v(.09f,.018f,.05f),b*powf(cl(n-.45f,0,1)*2,2)*.7f));}
 return mul(c,br);}
// ---------- estrela de nêutrons
static float MANCHA=1,QTDE_FEIXE=1,ALC=1;static int GRADE=0;static V CAMD;static float LIM;static float IMPT=-1;static V IMPN;
static inline V rotz(V n,float a){float c=cosf(a),s=sinf(a);return v(n.x*c-n.y*s,n.x*s+n.y*c,n.z);}
static V casca(V n){ // n no referencial do corpo
 float a=fbm(mul(n,4.2f),4),b=crista(add(mul(n,9.f),v(a*2,a*2,TS*.05f)),4),c=fbm(mul(n,34),3);
 V k=mixv(v(.045f,.10f,.38f),v(.26f,.50f,1.25f),ss(.30f,.72f,a*.6f+b*.4f));k=mul(k,.72f+.55f*c);k=add(k,mul(v(.45f,.75f,1.5f),powf(b,5)*.9f));
 if(MANCHA>0){float cs=dot(n,mul(EM,-1)),an=acosf(cl(cs,-1,1));float w=.05f*(fbm(mul(n,11),3)-.5f)*2;float h=1-ss(.20f,.40f,an+w); // mancha redonda no polo magnético sul
  V e2=norm(v(-.62f,.30f,-.72f));float a2=acosf(cl(dot(n,e2),-1,1)),sd=dot(n,norm(cross(e2,v(.2f,.1f,1))));float cr=(1-ss(.05f,.16f,fabsf(a2-.42f+w)))*ss(-.18f,.12f,sd); // mancha em arco
  float hh=fmaxf(h,cr)*MANCHA;k=add(mul(k,1-.6f*hh),mul(v(3.3f,1.75f,.62f),hh*(.35f+1.25f*c*c+.55f*b*b)));float ha=(expf(-an*an*4)+.7f*expf(-powf(fabsf(a2-.42f),2)*18)*ss(-.35f,.2f,sd))*MANCHA;k=add(k,mul(v(.75f,.32f,.30f),ha*.45f));}
 return k;}
static V superficie(V n,V d){float mu=cl(-dot(n,d),0,1);V k;
 if(GRADE){float lat=asinf(cl(n.z,-1,1))*180/M_PI,lon=atan2f(n.y,n.x)*180/M_PI+C_*0+TS*3;float f=dot(n,CAMD);V fr=v(.08f,.26f,.80f),tr=v(2.6f,.70f,.08f);float m=ss(LIM+.006f,LIM-.006f,f);V co=mixv(fr,tr,m);
  float g1=fabsf(lat/15-roundf(lat/15))*15,cs=fmaxf(cosf(lat*M_PI/180),.05f),g2=fabsf(lon/15-roundf(lon/15))*15*cs,g=fminf(g1,g2);float li=1-ss(.45f,1.0f,g);int ch=((int)floorf(lat/15)+(int)floorf(lon/15))&1;k=mul(co,.20f+.13f*ch);k=add(k,mul(mixv(v(.65f,1.1f,1.9f),v(2.4f,1.3f,.45f),m),li*.9f));return mul(k,.50f+.55f*sqrtf(mu));}
 V nb=rotz(n,-FASE);k=casca(nb);if(DFASE>.05f){for(int i=1;i<5;i++)k=add(k,casca(rotz(n,-FASE+DFASE*i/5)));k=mul(k,.2f);}
 if(IMPT>=0){float an=acosf(cl(dot(n,IMPN),-1,1)),t=IMPT;float on=expf(-powf((an-t*1.15f)/(.03f+.05f*t),2));k=add(k,mul(v(2.6f,3.0f,4.2f),on*expf(-t*1.1f)*2.2f));float on2=expf(-powf((an-t*.62f)/.05f,2));k=add(k,mul(v(4.f,1.8f,.7f),on2*expf(-t*1.2f)));k=add(k,mul(v(9,7.5f,6.5f),expf(-an*an/(.004f+.05f*t))*expf(-t*2.6f)));}
 return mul(k,(.34f+.62f*sqrtf(mu))*.70f);}
static V feixe(V p,float r,float j){V c=v(0,0,0);if(QTDE_FEIXE<=0||r<RS*1.02f)return c;float al=(1-ss(38*ALC,95*ALC,r));if(al<=0)return c;{float z=fabsf(p.z)/r;if(z<.36f||z>.87f)return c;}int n=DFASE>3?12:DFASE>.05f?6:1;float I=0,B=0;
 for(int k=0;k<n;k++){V m=rotz(EM,FASE-DFASE*(k+j)/n);float q=dot(p,m)/r,a2=2*(1-fabsf(q));if(a2>.09f)continue;float a=sqrtf(a2),wd=.105f;I+=expf(-a2/(wd*wd));float e=(a-wd)/.026f;B+=expf(-e*e);}
 if(I+B<=0)return c;float fl=.55f+.9f*noise(v(r*.55f-S_*7,p.z*.3f,p.x*.3f));float k=QTDE_FEIXE*al*ss(RS*1.02f,RS*1.5f,r)*powf(r/RS,-.95f)*fl/n;return add(mul(v(.30f,.52f,1.25f),I*k*.17f),mul(v(.50f,.40f,1.15f),B*k*.18f));}
static V DISCO(V p,V d,float t){ // plano das distâncias (escala 1 = 4,13 km): zona vermelha até 500 km
 V q=mad(p,d,t);float r=sqrtf(q.x*q.x+q.y*q.y);V c=v(0,0,0);if(r>520)return c;float k=ss(.03f,.25f,PROG);float a=r<121?.30f*(.35f+.65f*powf(r/121,3))*(1-ss(119,121,r)):0;c=mul(v(1.2f,.10f,.06f),a);float an=atan2f(q.y,q.x)/(2*M_PI)*24;(void)an;return mul(c,k*.42f);}
static V traco(V p,V d,float jit){V col=v(0,0,0);V hv=cross(p,d);float h2=dot(hv,hv),r0=len(p);V d0=d;(void)d0;
 for(int it=0;it<260;it++){float r2=dot(p,p),r=sqrtf(r2),vr=dot(p,d)/r;
  if(vr>0&&(r>100*ALC||(QTDE_FEIXE<=0&&r>30&&r>r0)))break; if(vr>0&&QTDE_FEIXE<=0&&r>30)break;
  float st=(r>14?.085f:.06f)*r;if(QTDE_FEIXE<=0&&r>30)st=.3f*r;if(it==0)st*=.4f+.6f*jit;float g=r-RS;if(g<st&&vr<0)st=fmaxf(g*.7f,.012f);
  float f=-1.5f*KB*h2/(r2*r2*r);V d1=mad(d,p,f*st*.5f),p1=mad(p,d1,st);float q2=dot(p1,p1),q=sqrtf(q2);
  if(q<=RS){float o=cl((r-RS)/fmaxf(r-q,1e-5f),0,1);V h=norm(mad(p,d1,st*o));return add(col,superficie(h,norm(d1)));}
  f=-1.5f*KB*h2/(q2*q2*q);d=mad(d1,p1,f*st*.5f);p=p1;if(QTDE_FEIXE>0)col=add(col,mul(feixe(p,q,jit),st));
  if(q<RS*1.6f&&!GRADE){float e=expf(-(q-RS)/.10f)*st;col=add(col,mul(v(.30f,.55f,1.3f),e*.9f));}}
 return add(col,stars(norm(d),GRADE?.55f:1));}
// ---------- supergigante e explosão (modo 7) / desabamento (modo 8)
static V supernova(V d,float jit){V p=P,col=v(0,0,0);float T=1,b=dot(p,d),x=F_; // x<1 estrela inteira; depois, idade da explosão
 if(x<1){float Rg=2.35f*(1+.02f*sinf(TS*9))*(1-.10f*ss(.8f,1.f,x));float q=b*b-dot(p,p)+Rg*Rg;if(q>0){V n=norm(mad(p,d,-b-sqrtf(q)));float mu=cl(-dot(n,d),0,1);float a=fbm(add(mul(n,2.3f),v(0,0,TS*.25f)),4),c=crista(add(mul(n,5),v(a*3,TS*.2f,a*2)),4);V k=mixv(v(.55f,.05f,.012f),v(3.0f,.95f,.20f),ss(.30f,.75f,a*.55f+c*.5f));k=mul(k,(.25f+.85f*mu)*(1+.6f*ss(.6f,1,x)));return k;}
  float m=sqrtf(fmaxf(dot(p,p)-b*b,0));float g=expf(-(m-Rg)*1.6f);V n=norm(mad(p,d,-b));float w=.4f+1.2f*fbm(add(mul(n,3),v(0,0,TS*.3f)),3);return add(stars(d,.8f),mul(v(1.5f,.32f,.06f),g*w*.55f));}
 float t=(x-1)*3.6f,Rs=2.0f+3.9f*(1-expf(-t*1.0f)),mxr=Rs*1.35f;float q=b*b-dot(p,p)+mxr*mxr;if(q>0){q=sqrtf(q);float a=fmaxf(-b-q,.05f),e=-b+q;int N=44;float st=(e-a)/N;for(int i=0;i<N;i++){V s=mad(p,d,a+(i+jit)*st);float r=len(s);V n=mul(s,1/r);float rr=r/Rs;float f1=fbm(mul(n,2.1f),3),rc=crista(add(mul(n,4.2f),mul(n,rr*1.6f)),4);float sh=(rr-.80f-.55f*(f1-.5f))/.13f;float dn=expf(-sh*sh)*(.03f+2.3f*rc*rc*rc*rc);float in=expf(-powf((rr-.45f)/.22f,2))*rc*rc*.35f;
   V ce=mixv(v(.05f,.42f,.85f),v(1.6f,.34f,.07f),ss(.55f,.95f,rr-.3f*(f1-.5f)));ce=mixv(ce,v(1.2f,.22f,.55f),.55f*ss(.5f,.7f,fbm(add(mul(n,3),v(4,8,1)),2)));float k=st/Rs*2.3f*(.40f+.45f*expf(-t*1.2f));col=add(col,mul(ce,T*(dn+in)*k));T*=expf(-dn*st/Rs*1.5f);}}
 float m=sqrtf(fmaxf(dot(p,p)-b*b,0))/ (len(p));col=add(col,mul(v(.7f,.9f,1.5f),expf(-m*m/(px*px*60))*5+.05f*expf(-m*26)));col=add(col,mul(v(2.6f,1.5f,.8f),ss(0,.25f,t)*expf(-t*1.6f)*expf(-m*7.f)));return add(col,mul(stars(d,.9f),T));}
static V desaba(V d,float jit){V p=P,col=v(0,0,0);float T=1,b=dot(p,d);float x=F_,Rc=mx(2.6f,.20f,powf(cl(x,0,1),1.8f)),mxr=5.2f;float q=b*b-dot(p,p)+mxr*mxr;float q2=b*b-dot(p,p)+Rc*Rc*.30f;float ts=q2>0?-b-sqrtf(q2):1e9f;
 if(q>0){q=sqrtf(q);float a=fmaxf(-b-q,.05f),e=fminf(-b+q,ts);int N=46;float st=(e-a)/N;if(st>0)for(int i=0;i<N;i++){V s=mad(p,d,a+(i+jit)*st);float r=len(s);V n=mul(s,1/r);float lr=logf(r+.02f);float an=lr*1.9f;n=rotz(n,an);float c=crista(v(n.x*3.4f+2,n.y*3.4f,n.z*3.4f+lr*2.2f+TS*2.6f),4);float den=c*c*c*c*1.25f*powf((Rc*.6f+.35f)/(r*.8f+.12f),1.1f)*(1-ss(3.2f,5.2f,r));den=fminf(den,4);V ce=mixv(v(.55f,.80f,1.7f),v(1.5f,.36f,.08f),ss(Rc*.7f,Rc*2.2f+.5f,r));col=add(col,mul(ce,T*den*st*.40f));T*=expf(-den*st*.35f);}}
 if(ts<1e8f){V n=norm(mad(p,d,ts));float mu=cl(-dot(n,d),0,1),c=crista(add(mul(n,5),v(0,0,TS)),3);col=add(col,mul(mixv(v(1.5f,.50f,.12f),v(1.2f,1.9f,3.8f),ss(.35f,.95f,x)),T*(.20f+.65f*mu)*(.30f+1.1f*c*c)));T=0;}
 return add(col,mul(stars(d,.8f),T));}
// ---------- cidade à noite com uma esfera por cima (modos 9 e 10). unidade: km
static V ESF,ECOR;static float ER;static int SOL_;
static float densid(float x,float z){float r=sqrtf(x*x+z*z);float n=fbm(v(x*.13f+3,1,z*.13f+8),3);return ss(50,30,r+(n-.5f)*18)*(.55f+.9f*n);}
static float rio(float x,float z){return fabsf(z*.8f+x*.35f+6+3.2f*sinf(x*.21f)+1.3f*sinf(x*.53f+1))-.20f;}
static float predio(int i,int j,float x,float z){float d=densid(x,z);if(d<.15f||rio(x,z)<.18f||h01(i,j,3)<.10f)return 0;float c=ss(.52f,.75f,fbm(v(x*.30f+20,4,z*.30f),3));float h=h01(i,j,4);return d*(.035f+.07f*h+c*.34f*h*h*h+.05f*c);}
static inline float linhas(float x,float per,float w,float fp){float q=fabsf(x/per-roundf(x/per))*per;float cob=2*w/per;return L(1-ss(w,w+fp*.7f+1e-4f,q),cob,ss(per*.22f,per*.8f,fp));}
static V luzesf(V q,V n){V l=sub(ESF,q);float r=len(l);return mul(ECOR,.42f*cl(dot(n,l)/r*.8f+.2f*ER/r,0,1)*ER*ER/(r*r));}
static V chao(float x,float z,float fp){float dn=densid(x,z),ri=rio(x,z);V c=v(.003f,.0035f,.006f);float s=fmaxf(linhas(x,.16f,.012f,fp),linhas(z,.16f,.012f,fp)),a=fmaxf(linhas(x+.05f,1.28f,.030f,fp),linhas(z*.96f+x*.27f,1.92f,.034f,fp));float br=.55f+.9f*fbm(v(x*1.3f,2,z*1.3f),3);
 float up=fp>.05f?fp:0;(void)up;c=add(c,mul(v(1.25f,.60f,.20f),s*dn*br*.75f));c=add(c,mul(v(1.6f,1.15f,.70f),a*dn*br*(fp>.03f?mx(1.5f,.55f,ss(.03f,.12f,fp)):1.5f)));float ruido=h01((int)floorf(x/.05f),(int)floorf(z/.05f),9);c=add(c,mul(mixv(v(1.3f,.9f,.55f),v(.8f,1.0f,1.3f),h01((int)floorf(x/.05f),(int)floorf(z/.05f),8)),dn*(ruido>.90f?.75f:0)*(1-ss(.04f,.14f,fp))+dn*.075f*ss(.04f,.14f,fp)));
 if(ri<0)c=mul(v(.004f,.006f,.012f),1);return c;}
static V ceucid(V d){float up=cl(d.y,0,1);V c=mul(stars(d,.9f),ss(.02f,.22f,up));c=add(c,mul(v(.16f,.085f,.05f),expf(-up*9)));V l=norm(sub(ESF,P));float q=cl(dot(d,l),-1,1),an=acosf(q)-asinf(cl(ER/len(sub(ESF,P)),0,.999f));an=fmaxf(an,0);c=add(c,mul(ECOR,.085f*expf(-an*9)+.016f*expf(-an*2.4f)));return c;}
static V cidade(V p,V d){V o=sub(p,ESF);float b=dot(o,d),q=b*b-dot(o,o)+ER*ER,te=1e9f;V ce=v(0,0,0);if(q>0){float t=-b-sqrtf(q);if(t>0){te=t;V n=mul(mad(o,d,t),1/ER);float mu=cl(-dot(n,d),0,1);
   if(SOL_<2){V m=v(n.x,n.z,n.y);m=rotz(m,TS*.35f);if(SOL_){float g=1-crista(mul(m,ER*.55f+4),4),a=fbm(mul(m,5),4);V so=mixv(v(1.3f,.30f,.03f),v(3.4f,1.75f,.45f),ss(.30f,.85f,g*.7f+a*.35f));V az=mul(casca(m),1.5f);ce=mul(mixv(so,az,ss(.55f,1,F_)),.40f+.75f*mu);}else{ce=mul(casca(m),(.40f+.70f*sqrtf(mu))*.86f);ce=add(ce,mul(v(.35f,.62f,1.5f),powf(1-mu,3)*.55f));}}}}
 float tg=d.y<-1e-4f?-p.y/d.y:1e9f,T=1e9f;V c=v(0,0,0);int ac=0;const float cs=.16f,hm=.52f;
 // prédios: anda célula por célula
 float t0=0,t1=fminf(tg,SOL_?95:48);if(p.y>hm){if(d.y>=0)t1=-1;else t0=(hm-p.y)/d.y;}else if(d.y>0)t1=fminf(t1,(hm-p.y)/d.y);
 if(t1>t0){float x=p.x+d.x*t0,z=p.z+d.z*t0;int i=(int)floorf(x/cs),j=(int)floorf(z/cs),si=d.x>0?1:-1,sj=d.z>0?1:-1;float ix=1/(fabsf(d.x)>1e-6f?d.x:1e-6f),iz=1/(fabsf(d.z)>1e-6f?d.z:1e-6f);float tx=((i+(si>0))*cs-p.x)*ix,tz=((j+(sj>0))*cs-p.z)*iz,dx=cs*fabsf(ix),dz=cs*fabsf(iz),t=t0;
  for(int k=0;k<1200&&t<t1;k++){float cx=(i+.5f)*cs,cz=(j+.5f)*cs,h=predio(i,j,cx,cz);float tn=fminf(tx,tz);if(h>0){float ha=cs*(.30f+.09f*h01(i,j,6));float a1=(cx-ha-p.x)*ix,a2=(cx+ha-p.x)*ix,b1=(cz-ha-p.z)*iz,b2=(cz+ha-p.z)*iz,c1=(0-p.y)/(fabsf(d.y)>1e-6f?d.y:1e-6f),c2=(h-p.y)/(fabsf(d.y)>1e-6f?d.y:1e-6f);
    float n1=fminf(a1,a2),n2=fminf(b1,b2),n3=fminf(c1,c2),f=fminf(fminf(fmaxf(a1,a2),fmaxf(b1,b2)),fmaxf(c1,c2)),ne=fmaxf(fmaxf(n1,n2),n3);if(ne<f&&ne>0){V hp=mad(p,d,ne),n=ne==n1?v(-si,0,0):ne==n2?v(0,0,-sj):v(0,1,0);float fp=ne*px;V alb=mul(v(.20f,.21f,.24f),.6f+.8f*h01(i,j,12));c=had(alb,luzesf(hp,n));
      if(n.y<.5f){float uu=(n.x!=0?hp.z-cz:hp.x-cx)/.0125f,vv=hp.y/.0105f;int iu=(int)floorf(uu),iv=(int)floorf(vv);float w=h01(i*131+iu,j*57+iv,n.x!=0?5:6);float on=w<.34f?1:0;float fu=uu-iu,fvv=vv-iv;on*=(fu>.2f&&fu<.8f&&fvv>.25f&&fvv<.8f)?1:0;float far=ss(.004f,.013f,fp);V wc=mixv(v(1.5f,.95f,.48f),v(.75f,.95f,1.35f),h01(i,j,7)>.62f?1:0);c=add(c,mul(wc,L(on*1.7f*(.5f+w*2.4f),.11f,far)));V rf=norm(sub(d,mul(n,2*dot(d,n))));V le=norm(sub(ESF,hp));c=add(c,mul(ECOR,.22f*ss(.965f,1,dot(rf,le)+(.035f))*.5f));}
      else if(h>.22f){float pi=fmaxf(fabsf(hp.x-cx),fabsf(hp.z-cz));if(pi<.008f)c=add(c,v(2.5f*(.5f+.5f*sinf(S_*4+i)),.1f,.08f));}
      T=ne;ac=1;break;}}
   t=tn;if(tx<tz){tx+=dx;i+=si;}else{tz+=dz;j+=sj;}}}
 if(!ac&&tg<400){V h=mad(p,d,tg);float fp=tg*px/fmaxf(-d.y,.03f);c=chao(h.x,h.z,fp*.6f);V lu=luzesf(h,v(0,1,0));c=add(c,had(v(.13f,.14f,.17f),lu));if(rio(h.x,h.z)<0){V rf=v(d.x,-d.y,d.z);V le=sub(ESF,h);float b2=dot(le,rf),q3=b2*b2-dot(le,le)+ER*ER;c=mul(ECOR,q3>0?.34f:.34f*expf(-sqrtf(-q3)*.35f));}T=tg;}
 V sk=ceucid(d);if(te<T){float fg=1-expf(-te/170);return mixv(ce,mul(ECOR,.05f),fg*.4f);}
 if(T>1e8f)return sk;float fg=1-expf(-T/34);V hz=add(mul(ECOR,.022f),v(.030f,.017f,.010f));c=mixv(c,hz,fg*.62f);if(T>45){V h2=ceucid(norm(v(d.x,.012f,d.z)));c=mixv(c,h2,ss(45,130,T));}return c;}
// ---------- objetos (SDF), y para cima
static int MAT;
#pragma omp threadprivate(MAT)
static int OBJ,NPES,EFEITO;static float FAT,INC,CUBO;static V LD,LC,AMB,LD2,LC2;
static inline float smin(float a,float b,float k){float h=cl(.5f+.5f*(b-a)/k,0,1);return L(b,a,h)-k*h*(1-h);}
static inline float caps(V p,V a,V b,float r){V q=sub(p,a),e=sub(b,a);float h=cl(dot(q,e)/dot(e,e),0,1);return len(mad(q,e,-h))-r;}
static inline float caixa(V p,V b,float r){V q=v(fabsf(p.x)-b.x+r,fabsf(p.y)-b.y+r,fabsf(p.z)-b.z+r);V m=v(fmaxf(q.x,0),fmaxf(q.y,0),fmaxf(q.z,0));return sqrtf(dot(m,m))+fminf(fmaxf(q.x,fmaxf(q.y,q.z)),0)-r;}
static inline float cil(V p,float r,float h){float a=sqrtf(p.x*p.x+p.z*p.z)-r,b=fabsf(p.y)-h;return fminf(fmaxf(a,b),0)+sqrtf(powf(fmaxf(a,0),2)+powf(fmaxf(b,0),2));}
static inline V rx(V p,float a){float c=cosf(a),s=sinf(a);return v(p.x,p.y*c-p.z*s,p.y*s+p.z*c);} static inline V ry(V p,float a){float c=cosf(a),s=sinf(a);return v(p.x*c+p.z*s,p.y,-p.x*s+p.z*c);} static inline V rz2(V p,float a){float c=cosf(a),s=sinf(a);return v(p.x*c-p.y*s,p.x*s+p.y*c,p.z);}
#define UN(e,m) {float _d=(e);if(_d<s){s=_d;MAT=m;}}
static float pessoa(V p,int cima,int id){float s=1e9;V a=v(fabsf(p.x),p.y,p.z);float sw=.05f*sinf(S_*1.7f+id*1.3f);
 {float t=caixa(sub(p,v(0,.24f,0)),v(.235f,.31f,.155f),.11f);t=smin(t,caps(a,v(.10f,-.06f,0),v(.15f+sw*.4f,-.50f,.03f),.105f),.07f);t=smin(t,caps(a,v(.15f+sw*.4f,-.50f,.03f),v(.13f+sw,-.86f,-.02f),.092f),.03f);
  if(cima){t=smin(t,caps(a,v(.26f,.46f,0),v(.33f,.86f,.02f),.082f),.05f);t=smin(t,caps(a,v(.33f,.86f,.02f),v(.17f,1.22f,0),.075f),.03f);}else{t=smin(t,caps(a,v(.26f,.46f,0),v(.56f,.34f+sw,.08f),.082f),.05f);t=smin(t,caps(a,v(.56f,.34f+sw,.08f),v(.74f,.60f+sw*2,.18f),.075f),.03f);}
  if(t<s){s=t;MAT=1;}}
 UN(caixa(sub(p,v(0,.30f,-.235f)),v(.20f,.29f,.10f),.05f),2) UN(len(sub(p,v(0,.76f,0)))-.205f,1) UN(len(sub(p,v(0,.77f,.055f)))-.185f,3)
 UN(caixa(sub(a,v(.13f+sw,-.93f,.03f)),v(.075f,.065f,.135f),.04f),2) UN(len(sub(a,cima?v(.165f,1.24f,0):v(.75f,.62f+sw*2,.19f)))-.085f,2) UN(caixa(sub(p,v(0,.30f,.165f)),v(.10f,.07f,.03f),.015f),4) UN(cil(sub(p,v(0,.57f,0)),.17f,.035f),2)
 return s;}
static float seta(V p,float y,float l,float r){float s=cil(sub(p,v(0,y-l*.5f,0)),r,l*.5f);float yy=p.y-(y-l),q=sqrtf(p.x*p.x+p.z*p.z);float h=r*4.2f;float c=fmaxf((q-(yy+h)*(2.4f*r/h))*.86f,yy-0);c=fmaxf(c,-(yy+h));return fminf(s,c);}
static float map(V p){float s=1e9;MAT=0;
 if(OBJ==1){ // balança
  UN(p.y+1.75f,10) UN(cil(sub(p,v(0,-1.66f,0)),.80f,.07f)-.02f,5) UN(cil(sub(p,v(0,-.25f,0)),.065f+.03f*ss(-.6f,-1.6f,p.y),1.45f),5) UN(len(sub(p,v(0,1.32f,0)))-.13f,5)
  V q=rz2(sub(p,v(0,1.2f,0)),-INC);UN(caixa(q,v(1.62f,.045f+.05f*(1-fabsf(q.x)/1.62f),.05f),.02f),5)
  for(int k=-1;k<=1;k+=2){V e=v(k*1.58f*cosf(INC),1.2f+k*1.58f*sinf(INC),0),w=sub(p,e);float pr=1.42f;UN(cil(sub(w,v(0,-pr,0)),.74f,.022f)-.02f,5)
   {float an=atan2f(w.z,w.x),st=2*M_PI/3;an-=st*floorf(an/st+.5f);float r=sqrtf(w.x*w.x+w.z*w.z);V z=v(r*cosf(an),w.y,r*sinf(an));UN(caps(z,v(0,0,0),v(.70f,-pr,0),.010f),5)}
   if(k<0){V c=ry(sub(w,v(0,-pr+.17f+CUBO,0)),.5f);UN(caixa(c,v(.13f,.13f,.13f),.02f),6)}
   else{V m=sub(w,v(0,-pr+.04f,0));float r=sqrtf(m.x*m.x+m.z*m.z);if(r<.95f&&m.y<1.5f){float n=crista(v(m.x*2.6f+3,1,m.z*2.6f+7),5),h=1.12f*powf(cl(1-r/.72f,0,1),1.25f)*(.55f+.75f*n);float dd=fmaxf((m.y-h)*.42f,-m.y);UN(dd,7)}else UN(sqrtf(powf(fmaxf(r-.74f,0),2)+powf(fmaxf(m.y-1.4f,0),2))+.05f,7)}}
 }else if(OBJ==2){ // radiotelescópio num campo
  UN((p.y+1.55f+.16f*(fbm(v(p.x*.35f,0,p.z*.35f),3)-.5f))*.8f,10)
  V b=p;UN(cil(sub(b,v(0,-1.15f,0)),.34f-.10f*(b.y+1.5f),.55f),1) UN(caixa(sub(b,v(0,-.55f,0)),v(.30f,.16f,.30f),.05f),2)
  V q=sub(p,v(0,-.22f,0));q=rx(ry(q,FAT),-INC);float r=sqrtf(q.x*q.x+q.z*q.z),y=r*r*.23f;float d=fmaxf(fabsf(q.y-y)*.72f-.016f,r-1.72f);UN(d,8) {float t=sqrtf(powf(r-1.72f,2)+powf(q.y-.68f,2))-.022f;UN(t,2)}
  {float an=atan2f(q.z,q.x),st=2*M_PI/16;float a2=an-st*floorf(an/st+.5f);V z=v(r*cosf(a2),q.y,r*sinf(a2));UN(fmaxf(caixa(sub(z,v(.9f,z.x*z.x*.23f-.05f,0)),v(.85f,.05f,.008f),.004f)*.7f,.0f),2) st=2*M_PI/3;a2=an-st*floorf(an/st+.5f);z=v(r*cosf(a2),q.y,r*sinf(a2));UN(caps(z,v(1.25f,.36f,0),v(.10f,1.45f,0),.020f),2)}
  UN(cil(sub(q,v(0,1.45f,0)),.13f,.10f),5) UN(caixa(sub(q,v(0,-.14f,0)),v(.32f,.12f,.32f),.05f),2)
 }else if(OBJ==3){ // nave (frente = +z)
  V q=p;float r=sqrtf(q.x*q.x+q.y*q.y);float pf=.34f*sqrtf(cl(1-powf((q.z-.05f)/1.35f,2),0,1));UN((r-pf)*.62f>-.5f?fmaxf((r-pf)*.62f,fabsf(q.z-.05f)-1.35f):1,1)
  {float an=atan2f(q.y,q.x),st=2*M_PI/3,a0=M_PI/2;float a2=an-a0;a2-=st*floorf(a2/st+.5f);V z=v(r*cosf(a2),r*sinf(a2),q.z);UN(caps(z,v(.30f,0,-.45f),v(.74f,0,-1.05f),.045f),2) UN(caps(z,v(.74f,0,-1.45f),v(.74f,0,-.70f),.085f),5)}
  UN(fmaxf(fabsf(r-.24f)-.02f,fabsf(q.z+1.28f)-.16f),2) UN(sqrtf(powf(r-.337f,2)+powf(q.z-.25f,2))-.022f,5) UN(len(v(q.x,q.y-.22f,(q.z-.72f)*.7f))-.16f,3)
 }else if(OBJ==4){ // estação espacial
  UN(caixa(p,v(4.6f,.11f,.11f),.01f),9) V a=v(fabsf(p.x),p.y,p.z);UN(cil(rx(sub(p,v(0,-.36f,.1f)),1.5708f),.27f,1.5f)-.02f,1) UN(cil(rz2(sub(p,v(0,-.36f,1.0f)),1.5708f),.24f,.95f)-.02f,1) UN(cil(sub(p,v(0,-.75f,-.5f)),.22f,.35f)-.02f,1)
  {float x=a.x-3.55f;x=fabsf(x)-.62f;V z=v(x,p.y,fabsf(p.z)-1.75f);UN(caixa(z,v(.44f,.012f,1.5f),.004f),11) UN(caps(z,v(0,0,-1.8f),v(0,0,1.5f),.022f),2)} UN(caixa(sub(a,v(1.55f,-.02f,-.85f)),v(.42f,.012f,.65f),.004f),12)
  {V q=sub(p,v(.95f,.36f,.0f));q=rx(q,-.35f);UN(caixa(q,v(.21f,.15f,.21f),.02f),5) V z=v(q.x-.09f*roundf(cl(q.x/.09f,-2,2)),q.y-.17f,q.z-.09f*roundf(cl(q.z/.09f,-2,2)));UN(cil(z,.030f,.045f),6) UN(caps(p,v(.95f,.1f,0),v(.95f,.26f,0),.04f),2)}
 }else if(OBJ==5){ // astronautas em corrente
  float e=2.16f;int k=(int)cl(roundf(-p.y/e),0,NPES);for(int i=k;i<=k+1&&i<=NPES;i++){float am=.16f*ss(0,12,i);V q=v(p.x-am*sinf(i*.55f+S_*.9f),p.y+i*e,p.z-am*cosf(i*.43f+S_*.7f));q=ry(q,i*1.15f*(i>0)+.15f*sinf(S_*.5f+i));
    float bx=fmaxf(fabsf(q.x)-.86f,fmaxf(fabsf(q.y-.15f)-1.25f,fabsf(q.z)-.4f));if(bx>.3f){if(bx<s){s=bx;MAT=1;}continue;}int m0=MAT;float d=pessoa(q,i>0,i);if(d<s)s=d;else MAT=m0;}
  if(EFEITO==1){V a=v(fabsf(p.x)-.93f,p.y,p.z);float g=.5f+.5f*sinf(S_*4),k=ss(0,.22f,PROG);UN(seta(a,.86f,(.24f+.03f*g)*k+.01f,.042f),13) UN(seta(a,-.55f,(1.12f+.12f*g)*k+.01f,.070f),13)}
  if(EFEITO==2&&FAT>0){float n=fbm(mul(p,4.5f),3);s=fmaxf(s,(FAT*1.25f-.12f-n)*.12f);}}
 else if(OBJ==6){float d2=(p.x*p.x+(p.z-6.5f)*(p.z-6.5f));s=(p.y-.20f*expf(-d2/.16f)*(.8f+.4f*noise(mul(p,5))))*.7f;MAT=14;}
 return s;}
static float sombra(V p,V l){float t=.03f,k=1;for(int i=0;i<18&&t<4;i++){float s=map(mad(p,l,t));k=fminf(k,10*s/t);if(k<.02f)return 0;t+=cl(s,.03f,.35f);}return cl(k,0,1);}
static V fundo_obj(V d);
static int marcha(V p,V d,float tmax,V*out,float*tt){float t=.02f;for(int i=0;i<150&&t<tmax;i++){V q=mad(p,d,t);float s=map(q);if(s<.0007f*t+.0004f){int m=MAT;float e=.0012f*fmaxf(t*.35f,1);V n=norm(add(add(mul(v(1,-1,-1),map(add(q,v(e,-e,-e)))),mul(v(-1,-1,1),map(add(q,v(-e,-e,e))))),add(mul(v(-1,1,-1),map(add(q,v(-e,e,-e)))),mul(v(1,1,1),map(add(q,v(e,e,e)))))));
   V alb=v(.6f,.6f,.62f);float sp=.35f,pw=30;V em=v(0,0,0);
   if(m==1){alb=v(.78f,.79f,.82f);float g=noise(mul(q,22));alb=mul(alb,.88f+.18f*g);if(OBJ==3||OBJ==4){float y=(OBJ==3?q.z:q.x+q.z)*5;if(fabsf(y-roundf(y))<.035f)alb=mul(alb,.5f);}sp=.3f;}
   else if(m==2){alb=v(.30f,.31f,.34f);sp=.5f;}else if(m==3){alb=v(.10f,.07f,.03f);sp=2.2f;pw=90;}else if(m==4){alb=v(.12f,.13f,.16f);int a=(int)floorf(q.x*40),b=(int)floorf(q.y*40);if(h01(a,b,3)>.7f)em=v(.2f,1.2f,.5f);}
   else if(m==5){alb=v(.66f,.47f,.22f);sp=1.3f;pw=50;if(OBJ==4||OBJ==2)alb=v(.7f,.6f,.35f);}else if(m==6){em=OBJ==4?v(.5f,.9f,1.6f):mul(v(1.1f,1.9f,4.0f),.8f+.5f*noise(mul(q,14)));}
   else if(m==7){float hh=q.y;(void)hh;alb=mixv(v(.17f,.135f,.115f),v(.62f,.66f,.74f),ss(.50f,.66f,n.y+.30f*noise(mul(q,9))-.16f+.10f*(q.y+.2f)));sp=.05f;}
   else if(m==8){alb=v(.80f,.81f,.83f);V z=q;(void)z;sp=.15f;}else if(m==9){alb=v(.55f,.56f,.6f);float x=q.x*3.2f;if(fabsf(x-roundf(x))>.36f)alb=mul(alb,.35f);}
   else if(m==10){alb=OBJ==1?v(.05f,.05f,.07f):mul(v(.10f,.085f,.06f),.6f+.8f*noise(mul(q,6)));sp=OBJ==1?.5f:0;}
   else if(m==11){alb=v(.055f,.075f,.22f);float x=q.x*9,z=q.z*7;if(fabsf(x-roundf(x))<.07f||fabsf(z-roundf(z))<.07f)alb=v(.42f,.36f,.22f);sp=1.6f;pw=26;}else if(m==12){alb=v(.85f,.86f,.88f);}
   else if(m==13)em=mul(v(2.6f,.62f,.10f),.8f+.4f*cl(-dot(n,d),0,1));else if(m==14){alb=v(.1f,.2f,.5f);}
   if(EFEITO==2&&OBJ==5&&FAT>0){float n2=fbm(mul(q,4.5f),3),k=ss(.16f,0,n2-(FAT*1.25f-.12f));em=add(em,mul(v(3.2f,1.5f,.55f),k*ss(0,.08f,FAT)));}
   float sh=(OBJ==5||OBJ==3)?1:sombra(mad(q,n,.012f),LD);float ao=OBJ==5?cl(.35f+map(mad(q,n,.13f))/.13f*.65f,.3f,1):1;float df=cl(dot(n,LD),0,1)*sh,d2=cl(dot(n,LD2),0,1);V h=norm(sub(LD,d));float s1=powf(cl(dot(n,h),0,1),pw)*sh*sp;V rf=sub(d,mul(n,2*dot(d,n)));float fr=powf(1-cl(-dot(n,d),0,1),4);
   V c=had(alb,add(add(mul(LC,df),mul(LC2,d2*ao)),mul(AMB,ao*(.6f+.4f*n.y))));c=add(c,mul(LC,s1*.5f));if(m==3||m==5||m==11||(m==10&&OBJ==1)){V r2=fundo_obj(norm(rf));float k=m==3?.9f:m==10?.35f:.35f;c=add(c,mul(m==3?had(r2,v(1,.78f,.45f)):r2,k*(.35f+.65f*fr)));}
   c=add(c,mul(add(LC2,mul(LC,.35f)),fr*.10f));*out=add(c,em);*tt=t;return 1;}t+=s*.88f;}return 0;}
static V DSTAR;static float RAP,GLOW; // direção, raio angular e brilho da estrela vista de longe
static V estrela_longe(V d){float an=acosf(cl(dot(d,DSTAR),-1,1));V c=v(0,0,0);if(an<RAP*1.3f){float q=an/RAP;if(q<1){float mu=sqrtf(1-q*q);V a=norm(cross(DSTAR,v(.1f,.3f,1))),b=cross(a,DSTAR);V n=add(add(mul(a,dot(d,a)/RAP),mul(b,dot(d,b)/RAP)),mul(DSTAR,-mu));FASE=0;c=mul(casca(rotz(norm(n),-S_*1.6f)),(.5f+.6f*mu)*1.8f);c=add(c,v(.18f,.3f,.6f));return c;}}
 float x=fmaxf(an-RAP,0);c=mul(v(.40f,.68f,1.6f),GLOW*(.9f*expf(-x/(RAP*.22f+.004f))+.32f*expf(-x*9)+.10f*expf(-x*2.6f)));return c;}
static V fundo_obj(V d){if(OBJ==1){float y=.5f+.5f*d.y;V c=mixv(v(.030f,.016f,.012f),v(.012f,.020f,.055f),y);float q=expf(-(d.x*d.x*3+powf(d.y-.10f,2)*5));if(d.z<0)c=add(c,mul(v(.10f,.12f,.24f),q));return c;}
 V c=stars(d,OBJ==5?1.15f:1);if(OBJ==2){float u=cl(d.y,0,1);c=mul(c,ss(-.02f,.10f,d.y));c=add(c,mul(v(.05f,.045f,.09f),expf(-u*7)));float an=acosf(cl(dot(d,DSTAR),-1,1));c=add(c,mul(v(1.1f,1.7f,3.4f),GLOW*(4*expf(-an*an/(px*px*14))+.10f*expf(-an*16))));return c;}
 if(RAP>0||GLOW>0)c=add(mul(c,1),estrela_longe(d));return c;}
static V TC;static float TR,TROT;static V SUN; // Terra
static V terra(V p,V d,V bg,float*tt){V o=sub(p,TC);float b=dot(o,d),q=b*b-dot(o,o)+TR*TR;*tt=1e9f;if(q>0){float t=-b-sqrtf(q);if(t>0){*tt=t;V n=mul(mad(o,d,t),1/TR),m=ry(rx(n,TR>50?-.62f:.35f),TROT);float mu=dot(n,SUN),nv=cl(-dot(n,d),0,1);V c=tex(&TER,m);float g=.3f*c.x+.6f*c.y+.1f*c.z;c=v(fmaxf(mx(g,c.x,1.2f),0),fmaxf(mx(g,c.y,1.15f),0),fmaxf(mx(g,c.z,1.1f),0));
   float agua=ss(.0f,.05f,c.z-c.x*1.15f);V h=norm(sub(SUN,d));V z=mul(m,7);float cw=fbm(v(z.x+1.5f*fbm(mul(z,.7f),2),z.y*1.8f,z.z),5),cd=ss(.50f,.72f,cw+(TR>50?.10f*(fbm(mul(m,70),4)-.5f):0));float l=1.35f*powf(cl(mu,0,1),.8f);V k=add(mul(c,l*1.5f),mul(v(1.1f,.95f,.75f),agua*powf(cl(dot(n,h),0,1),70)*ss(0,.2f,mu)*.9f));k=mixv(k,mul(v(.92f,.95f,1),l*.95f+.006f),cd*.85f);
   V no=tex(&NOI,m);float ln=no.x*.6f+no.y*.4f;k=add(k,mul(v(1.8f,1.1f,.45f),powf(ln,1.3f)*2.6f*ss(.06f,-.12f,mu)*(1-.8f*cd)));k=add(k,mul(v(.18f,.38f,.95f),powf(1-nv,2.6f)*(ss(-.2f,.4f,mu)*.95f+.05f)));
   if(GLOW>0&&OBJ!=4)k=add(k,mul(v(.25f,.42f,1.0f),GLOW*cl(dot(n,DSTAR),0,1)*(.12f+.5f*g+.4f*cd)));return k;}}
 if(b<0){float m=sqrtf(fmaxf(dot(o,o)-b*b,0)),h=(m-TR)/(TR*.018f);if(h>0&&h<9){V n=mul(mad(o,d,-b),1/m);bg=add(bg,mul(v(.20f,.45f,1.15f),.75f*expf(-h)*(ss(-.25f,.35f,dot(n,SUN))+.05f)));}}return bg;}
// feixe distante varrendo a Terra (modo 13)
static V FO,FE;static V feixes_longe(V p,V d,float tmax,float jit){V c=v(0,0,0);float I=0;float L_=len(sub(FO,p));float a=0,b=fminf(tmax,L_*1.6f);for(int i=0;i<56;i++){float t=a+(b-a)*(i+jit)/56;V q=sub(mad(p,d,t),FO);float r=len(q),k=fabsf(dot(q,FE))/r,a2=2*(1-k);if(a2<.02f){float w=.030f;I+=(expf(-a2/(w*w))+.6f*expf(-powf((sqrtf(a2)-w)/.008f,2)))*(b-a)/56/(1.2f+r*.40f);}}c=mul(v(.40f,.62f,1.5f),I*1.05f);return c;}
// ---------- superfície lisa de perto (modo 17)
static V liso(V p,V d){V c;float t;V sk;if(d.y>0||0){float u=cl(d.y,0,1);sk=stars(norm(v(d.x,d.y*.55f+.02f,d.z)),1.25f);sk=add(sk,mul(v(.22f,.42f,1.1f),.55f*expf(-u*16)+.12f*expf(-u*4)));}else sk=v(.15f,.28f,.72f);
 int hit=0;t=.1f;for(int i=0;i<120&&t<60;i++){V q=mad(p,d,t);float s=map(q)+t*t*.0011f*0;if(s<.0012f*t){hit=1;break;}t+=fmaxf(s,.002f*t);}
 if(!hit&&d.y<-.002f){t=-p.y/d.y;hit=1;}if(!hit||t>400)return sk;
 V q=mad(p,d,t);float e=.01f,h0=map(q);V n=norm(v(map(add(q,v(e,0,0)))-h0,map(add(q,v(0,e,0)))-h0,map(add(q,v(0,0,e)))-h0));if(t>30)n=v(0,1,0);
 float lod=ss(8,45,t);float a=fbm(v(q.x*.22f,TS*.03f,q.z*.22f),4);float cx=q.x*.62f+a*1.1f,cz=q.z*.62f+a*.9f;float d1=9,d2=9;int ii=floorf(cx),jj=floorf(cz);for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){float X=ii+i+.15f+.7f*h01(ii+i,jj+j,1)-cx,Y=jj+j+.15f+.7f*h01(ii+i,jj+j,2)-cz,D=X*X+Y*Y;if(D<d1){d2=d1;d1=D;}else if(D<d2)d2=D;}
 float ed=sqrtf(d2)-sqrtf(d1);float cr=expf(-ed*ed/(.0009f+.00002f*t*t))*(1-.6f*lod),ha=expf(-ed*7);
 c=mixv(v(.018f,.040f,.15f),v(.07f,.15f,.48f),a*1.2f);c=add(c,mul(v(.55f,.95f,2.1f),cr*.9f*(.5f+.8f*noise(v(q.x*.8f+TS,0,q.z*.8f)))));c=add(c,mul(v(.09f,.16f,.45f),ha*.7f));
 V r=sub(d,mul(n,2*dot(d,n)));r.y=fabsf(r.y);float fr=.10f+.75f*powf(1-cl(-dot(n,d),0,1),3);V rs=stars(norm(v(r.x,r.y*.55f+.02f,r.z)),1.1f);rs=add(rs,mul(v(.22f,.42f,1.1f),.50f*expf(-r.y*10)));c=add(c,mul(rs,fr));
 float hb=map(v(q.x,0,q.z));if(q.y>.01f){float k=ss(.01f,.12f,q.y);c=add(mul(c,1-k*.3f),mul(v(2.2f,1.2f,.45f),k*(.18f+.5f*cl(n.x*.6f+n.y*.5f-n.z*.6f,0,1))));}(void)hb;
 float fg=1-expf(-t/55);return mixv(c,v(.20f,.38f,.98f),fg*.85f);}
// ---------- pós e desenho 2D
static void blur(float*a,float*tmp,int w,int h,float sg){int Q1=(int)(4.4f*sg);float k[256],s=0;for(int i=0;i<=Q1;i++){k[i]=expf(-.5f*i*i/(sg*sg));s+=i?2*k[i]:k[i];}for(int i=0;i<=Q1;i++)k[i]/=s;
 #pragma omp parallel for
 for(int y=0;y<h;y++)for(int x=0;x<w;x++)for(int c=0;c<3;c++){float t=a[(y*w+x)*3+c]*k[0];for(int i=1;i<=Q1;i++){int l=x-i<0?0:x-i,r=x+i>=w?w-1:x+i;t+=k[i]*(a[(y*w+l)*3+c]+a[(y*w+r)*3+c]);}tmp[(y*w+x)*3+c]=t;}
 #pragma omp parallel for
 for(int y=0;y<h;y++)for(int x=0;x<w;x++)for(int c=0;c<3;c++){float t=tmp[(y*w+x)*3+c]*k[0];for(int i=1;i<=Q1;i++){int l=y-i<0?0:y-i,r=y+i>=h?h-1:y+i;t+=k[i]*(tmp[(l*w+x)*3+c]+tmp[(r*w+x)*3+c]);}a[(y*w+x)*3+c]=t;}}
static void ponto(float*im,int W,int H,float cx,float cy,float sg,V c){int q=(int)(3*sg)+1;if(!(cx>-q&&cy>-q&&cx<W+q&&cy<H+q))return;for(int y=(int)cy-q;y<=(int)cy+q;y++)for(int x=(int)cx-q;x<=(int)cx+q;x++)if(x>=0&&y>=0&&x<W&&y<H){float e=expf(-((x-cx)*(x-cx)+(y-cy)*(y-cy))/(2*sg*sg));float*p=im+(y*W+x)*3;p[0]+=e*c.x;p[1]+=e*c.y;p[2]+=e*c.z;}}
static void linha(float*im,int W,int H,float ax,float ay,float bx,float by,float sg,V c){float l=hypotf(bx-ax,by-ay);if((ax<-60&&bx<-60)||(ay<-60&&by<-60)||(ax>W+60&&bx>W+60)||(ay>H+60&&by>H+60))return;int n=(int)(l/(sg*.8f))+1;if(n>4000)return;for(int i=0;i<n;i++){float f=(i+.5f)/n;ponto(im,W,H,ax+(bx-ax)*f,ay+(by-ay)*f,sg,mul(c,.32f));}}
static int proj(V q,int W,int H,float*x,float*y){V r=sub(q,P);float z=dot(r,F);if(z<.02f)return 0;*x=W*.5f+dot(r,R)/z/px;*y=H*.5f-dot(r,U)/z/px;return 1;}
static int tapa(V z,float raio){V dd=sub(z,P);float dl=len(dd);dd=mul(dd,1/dl);float b=dot(P,dd),q=b*b-dot(P,P)+raio*raio;return q>0&&-b-sqrtf(q)>0&&-b-sqrtf(q)<dl;}
static void brilho(float*im,int W,int H,float cx,float cy,float I,float K,V c){ // clarão de lente: núcleo + raios finos
 #pragma omp parallel for
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){float dx=(x-cx)/K,dy=(y-cy)/K,r2=dx*dx+dy*dy,r=sqrtf(r2);if(r>620)continue;float ra=0;for(int j=0;j<4;j++){float a=.35f+j*.7854f,pe=fabsf(-sinf(a)*dx+cosf(a)*dy),wd=1.3f+r*.006f;ra+=(j&1?.35f:.9f)*expf(-pe*pe/(wd*wd));}float g=I*(30/(r2+30)+.10f*expf(-r/60)+ra*expf(-r/(60+80*I))*.55f)*ss(620,300,r);float*p=im+(y*W+x)*3;p[0]+=g*c.x;p[1]+=g*c.y;p[2]+=g*c.z;}}
static void riscos(float*im,int W,int H,float vel,float I0,V cor,V foco,int sent){float fx,fy;if(!proj(add(P,mul(foco,50)),W,H,&fx,&fy)){fx=W*.5f;fy=H*.5f;}float g=1/px;for(int k=0;k<620;k++){float X=(h01(k,1,1)-.5f)*22,Y=(h01(k,2,1)-.5f)*36,z=fmodf(h01(k,3,1)*50+sent*TS*vel+5000,50)+.4f,l=vel*.030f;if(fabsf(X)<.7f&&fabsf(Y)<.9f)continue;float ax=fx+X/z*g,ay=fy+Y/z*g,bx=fx+X/(z+l)*g,by=fy+Y/(z+l)*g;float I=I0*(.2f+1.4f*powf(h01(k,4,1),4))*cl(6/z,.08f,1.5f)*ss(50,40,z);linha(im,W,H,ax,ay,bx,by,cl(1.7f/z,.6f,1.6f)*W/1080.f+.1f,mul(cor,I));}}
static void olhar(V p,V t,float ro,V up){P=p;F=norm(sub(t,p));R=norm(cross(F,up));U=cross(R,F);V r=add(mul(R,cosf(ro)),mul(U,sinf(ro)));U=add(mul(U,cosf(ro)),mul(R,-sinf(ro)));R=r;}
// Peixes: ascensão reta (graus), declinação, magnitude
static const float PX[][3]={{345.97f,3.82f,4.5f},{349.29f,3.28f,3.7f},{351.73f,1.26f,4.9f},{355.51f,1.78f,4.5f},{354.99f,5.63f,4.1f},{351.99f,6.38f,4.3f},{359.83f,6.86f,4.0f},{12.17f,7.59f,4.4f},{15.74f,7.89f,4.3f},{18.43f,7.58f,4.9f},{22.55f,6.14f,4.8f},{25.36f,5.49f,4.4f},{28.39f,3.19f,4.6f},{30.51f,2.76f,3.8f},{26.35f,9.16f,4.3f},{24.27f,12.14f,5.5f},{22.87f,15.35f,3.6f},{21.56f,19.17f,5.3f},{17.86f,21.03f,4.7f},{18.44f,24.58f,4.7f},{19.87f,27.26f,4.7f},{17.92f,30.09f,4.5f}};
static const int PL[][2]={{0,1},{1,2},{2,3},{3,4},{4,5},{5,1},{4,6},{6,7},{7,8},{8,9},{9,10},{10,11},{11,12},{12,13},{13,14},{14,15},{15,16},{16,17},{17,18},{18,19},{19,20},{20,21},{21,19}};
static V radec(float ra,float de){ra*=M_PI/180;de*=M_PI/180;return v(-sinf(ra)*cosf(de),sinf(de),cosf(ra)*cosf(de));}
static V cor(float X,float Y,float jit){V d=norm(add(F,add(mul(R,X),mul(U,Y))));V c;float t;
 switch(MODE){
 case 0:case 1:case 2:case 3:case 5:case 6:case 19:{V o=traco(P,d,jit);if(MODE==5&&P.z*d.z<0){float tt=-P.z/d.z;o=add(o,DISCO(P,d,tt));}return o;}
 case 7:return supernova(d,jit);case 8:return desaba(d,jit);case 9:case 10:return cidade(P,d);
 case 12:return stars(d,1.15f);
 case 13:{V bg=add(stars(d,1),estrela_longe(d));c=terra(P,d,bg,&t);return add(c,feixes_longe(P,d,fminf(t,400),jit));}
 case 16:{V bg=add(stars(d,1),estrela_longe(d));bg=terra(P,d,bg,&t);if(marcha(P,d,40,&c,&t))return c;return bg;}
 case 17:return liso(P,d);
 default:{if(marcha(P,d,OBJ==5?60+NPES*2.3f:40,&c,&t)){if(OBJ==2){float f=1-expf(-t/38);c=mixv(c,v(.05f,.045f,.09f),f);}return c;}return fundo_obj(d);}}}
int main(int ac,char**av){int W=atoi(av[1]),H=atoi(av[2]),f0=atoi(av[3]),f1=atoi(av[4]),stp=atoi(av[5]);TER=carrega("terra.ppm");NOI=carrega("noite.ppm");
 static Shot S[64];int ns=0;{FILE*g=fopen(av[6],"r");char ln[512];while(fgets(ln,512,g)){if(ln[0]=='#')continue;float*z=(float*)&S[ns];int k=0;char*tk=strtok(ln," \t\n");while(tk&&k<16){z[k++]=atof(tk);tk=strtok(0," \t\n");}if(k==16)ns++;}fclose(g);}
 float*im=malloc(W*H*12),*lo=malloc(W*H*12);unsigned char*o=malloc(W*H*3);int w=W/4,h=H/4;float*q=malloc(w*h*12),*q1=malloc(w*h*12),*q2=malloc(w*h*12),*tm=malloc(w*h*12);float K=W/1080.f;
 for(int fr=f0;fr<f1;fr+=stp){float s=fr/30.f;int k=0;while(k<ns-1&&s>=S[k+1].t0-1e-4f)k++;Q=&S[k];MODE=(int)Q->mode;float D=Q->t1-Q->t0;S_=s;TS=s-Q->t0;PROG=cl(TS/D,0,1);float e=PROG*PROG*(3-2*PROG)*.45f+PROG*.55f;
  #define I_(a) mx(Q->a##0,Q->a##1,e)
  A=I_(a);B_=I_(b)*M_PI/180;C_=I_(c)*M_PI/180;D_=I_(d);E_=I_(e)*M_PI/180;F_=I_(f);px=2*tanf(Q->fov*.5f*M_PI/180)/H;
  FASE=DFASE=0;KB=1;MANCHA=1;QTDE_FEIXE=0;ALC=1;GRADE=0;IMPT=-1;OBJ=0;RAP=GLOW=0;EFEITO=0;NPES=0;FAT=0;INC=0;float ti=50*M_PI/180;EM=v(sinf(ti),0,cosf(ti));float expo=1,cl0=0;V lx=v(0,0,0);
  LD2=v(0,1,0);LC2=v(0,0,0);AMB=v(.05f,.05f,.07f);
  if(MODE<=6||MODE==7||MODE==8||MODE==19){float R0=Q->a0*powf(Q->a1/Q->a0,e);P=v(R0*cosf(B_)*cosf(C_),R0*cosf(B_)*sinf(C_),R0*sinf(B_));olhar(P,v(0,0,0),D_*M_PI/180,v(0,0,1));
   V f=add(mul(F,cosf(E_)),mul(U,sinf(E_))),u=add(mul(U,cosf(E_)),mul(F,-sinf(E_)));F=f;U=u;
   if(MODE<=1||MODE==6||MODE==5){float g0=Q->f0,g1=Q->f1,x=PROG;float n=g0*TS+(g1-g0)*D*x*x*x/3;FASE=2*M_PI*n+.6f;{float g=g0+(g1-g0)*x*x;DFASE=mx(2*M_PI*g/30*.8f,2*M_PI,ss(.45f,1.5f,g));}QTDE_FEIXE=1;if(MODE==5)ALC=mx(1,14,ss(.05f,.5f,PROG));if(MODE==6)ALC=1.6f;}
   if(MODE==4){FASE=2*M_PI*F_;DFASE=0;}
   if(MODE==2){GRADE=1;CAMD=norm(P);LIM=RS/len(P);KB=ss(Q->f0,Q->f1,PROG);}
   if(MODE==3){GRADE=1;CAMD=v(0,0,1);LIM=0;KB=0;}
   if(MODE==19){float x=(PROG-Q->f0)*D;IMPT=x>0?x:-1;float a=C_,b=B_-.30f;IMPN=norm(v(cosf(b)*cosf(a+.12f),cosf(b)*sinf(a+.12f),sinf(b)));FASE=.4f;}}
  if(MODE==4)MODE=0;
  if(MODE==9||MODE==10){ // a = distância; b = altura(*pi/180 desfeito); c = azimute; d = altura do alvo; e = -; f = 0 azul 1 sol (aperto)
   float hc=B_*180/M_PI,az=C_;SOL_=MODE==10;ER=12.5f;ECOR=v(1.15f,1.75f,3.6f);if(SOL_){float x=ss(.10f,.80f,PROG);F_=x;ER=mx(46,12.5f,x);ECOR=mixv(v(2.4f,1.05f,.28f),v(1.7f,2.2f,3.9f),ss(.55f,1,x));if(x>.98f){}ECOR=mul(ECOR,mx(.55f,1.15f,x));}
   float bal=.25f*sinf(TS*.8f);ESF=v(0,ER+(SOL_?1.6f:.9f)+bal,0);P=v(A*sinf(az),hc,-A*cosf(az));olhar(P,v(0,D_,0),E_,v(0,1,0));}
  if(MODE==11){OBJ=1;MODE=20;float x=TS;CUBO=2.6f*powf(1-ss(0,.62f,x),1)*(x<.62f);float z=x-.62f;INC=-.20f+(z>0?.36f*(1-expf(-z*1.5f)*cosf(z*3.4f)):0);
   LD=norm(v(.45f,.75f,-.6f));LC=v(1.9f,1.7f,1.45f);LD2=norm(v(-.8f,.1f,-.3f));LC2=v(.25f,.55f,1.5f);AMB=v(.10f,.11f,.16f);P=v(A*sinf(C_)*cosf(B_),A*sinf(B_)+D_,-A*cosf(C_)*cosf(B_));olhar(P,v(0,D_,0),E_,v(0,1,0));cl0=.55f;lx=v(-1.58f*cosf(INC),1.2f-1.58f*sinf(INC)-1.25f+CUBO,0);}
  if(MODE==12){P=v(0,0,0);V a0=radec(Q->a0+(Q->a0>180?-360:0),Q->b0),a1=radec(Q->a1,Q->b1);V f=norm(mixv(a0,a1,ss(.0f,.85f,PROG)));float z=mx(Q->f0,Q->f1,ss(0,1,PROG));px=2*tanf(z*.5f*M_PI/180)/H;olhar(P,f,D_*M_PI/180,v(0,1,0));}
  if(MODE==13||MODE==16){TC=v(0,0,0);TROT=C_;GLOW=.8f;
   if(MODE==13){OBJ=0;TR=1;SUN=norm(v(.95f,.25f,.35f));P=v(0,.0f,-A);FO=v(-1.9f,3.3f,9.5f);DSTAR=norm(sub(FO,P));RAP=.0035f;float an=2*M_PI*TS*F_+D_;V ax=norm(v(.45f,1,.15f)),u=norm(cross(ax,v(0,0,1))),w2=cross(ax,u);FE=norm(add(mul(ax,.42f),add(mul(u,cosf(an)),mul(w2,sinf(an)))));float al=powf(fabsf(dot(FE,norm(sub(P,FO)))),220);float at=powf(fabsf(dot(FE,norm(mul(FO,-1)))),60);GLOW=.55f+.9f*al;olhar(P,v(0,E_*180/M_PI,0),B_,v(0,1,0));DSTAR=norm(sub(FO,P));if(al>.02f||at>.02f)GLOW+=.45f*at;}
   else{OBJ=4;TR=420;SUN=norm(v(-.55f,.42f,-.45f));TC=v(60,-440,330);LD=SUN;LC=v(2.5f,2.35f,2.1f);LD2=v(0,-1,0);LC2=v(.10f,.18f,.34f);AMB=v(.06f,.08f,.12f);P=v(A*sinf(B_)*cosf(E_),A*sinf(E_),-A*cosf(B_)*cosf(E_));olhar(P,v(0,D_,0),.20f,v(0,1,0));DSTAR=norm(add(F,add(mul(R,-.16f),mul(U,.42f))));RAP=.002f;GLOW=.30f+.35f*powf(.5f+.5f*cosf(S_*2*M_PI*1.6f),8);}}
  if(MODE==14){OBJ=2;MODE=20;EFEITO=0;FAT=.18f+D_;INC=1.02f;float pu=powf(.5f+.5f*cosf(2*M_PI*TS*1.6f),10);DSTAR=norm(v(.10f,.42f,1));GLOW=.18f+1.5f*pu;LD=norm(v(-.5f,.55f,-.5f));LC=add(v(.30f,.38f,.62f),mul(v(.25f,.38f,.8f),pu));LD2=norm(v(.9f,.2f,-.2f));LC2=v(.42f,.24f,.10f);AMB=v(.05f,.055f,.10f);P=v(A*sinf(C_),B_*180/M_PI,-A*cosf(C_));olhar(P,v(0,Q->e0,0),0,v(0,1,0));}
  float esc_=0;
  if(MODE==15){OBJ=3;MODE=20;DSTAR=norm(v(-sinf(C_)*.72f,.21f,cosf(C_)));RAP=mx(.045f,.085f,e);GLOW=1.05f+.35f*sinf(S_*23)*.3f;LD=DSTAR;LC=v(1.6f,1.9f,3.6f);LD2=norm(v(.5f,.6f,-.7f));LC2=v(.42f,.36f,.34f);AMB=v(.05f,.05f,.09f);P=v(A*sinf(C_)*cosf(B_),A*sinf(B_),-A*cosf(C_)*cosf(B_));olhar(P,v(0,D_,.4f),E_,v(0,1,0));esc_=ss(F_-.04f,F_+.08f,PROG);if(Q->f0>2)esc_=0;}
  if(MODE==17){OBJ=6;P=v(mx(-.8f,.25f,e),A,mx(-9,1.6f,e)*1.f+C_*0);if(Q->f0>0)P.z=mx(Q->b0,Q->b1,e);olhar(P,v(P.x*.4f,D_,P.z+6),E_,v(0,1,0));DSTAR=v(0,1,0);}
  if(MODE==18){OBJ=5;MODE=20;NPES=(int)Q->d0;EFEITO=(int)Q->d1;RAP=Q->f0;if(EFEITO==2){FAT=cl((PROG-Q->f1)/(1-Q->f1),0,1);}DSTAR=norm(v(.05f,-1,.42f));GLOW=RAP>.1f?.9f:1.25f;LD=norm(v(.05f,-1,.30f));LC=v(1.35f,1.9f,3.7f);LD2=norm(v(-.55f,.55f,-.65f));LC2=v(.80f,.66f,.56f);AMB=v(.07f,.08f,.13f);float ty=I_(e);if(cosf(C_)<0){DSTAR.z*=-1;LD.z*=-1;LD2.z*=-1;}P=v(A*sinf(C_)*cosf(B_),ty+A*sinf(B_),-A*cosf(C_)*cosf(B_));olhar(P,v(0,ty,0),.05f*sinf(TS*.6f),v(0,1,0));}
  int esc=(MODE==7||MODE==8)?2:1;int WW=W/esc,HH=H/esc;float*al=esc>1?lo:im;int n=(MODE==13)?1:(MODE==9||MODE==10)?4:2;
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=0;y<HH;y++)for(int x=0;x<WW;x++){V c=v(0,0,0);for(int j=0;j<n;j++){float jx=n>1?(j&1?.75f:.25f):.5f,jy=n>1?(j&1?.25f:.75f):.5f;if(n==4){jx=(j*2+1)/8.f;jy=((j*2+1)%4+(j>1?.5f:0)+.25f)/4.f;}c=add(c,mul(cor(((x+jx)*esc-W*.5f)*px,(H*.5f-(y+jy)*esc)*px,h01(x,y,(fr&15)*2+j)),1.f/n));}float*z=al+(y*WW+x)*3;z[0]=c.x;z[1]=c.y;z[2]=c.z;}
  if(esc>1){blur(lo,im,WW,HH,.7f);float*t2=malloc(WW*HH*12);memcpy(t2,lo,WW*HH*12);
   #pragma omp parallel for
   for(int y=0;y<H;y++)for(int x=0;x<W;x++){float gx=cl((x+.5f)/esc-.5f,0,WW-1.001f),gy=cl((y+.5f)/esc-.5f,0,HH-1.001f);int i=gx,j=gy;gx-=i;gy-=j;for(int c=0;c<3;c++)im[(y*W+x)*3+c]=L(L(t2[(j*WW+i)*3+c],t2[(j*WW+i+1)*3+c],gx),L(t2[((j+1)*WW+i)*3+c],t2[((j+1)*WW+i+1)*3+c],gx),gy);}free(t2);}
  float X,Y;MODE=(int)Q->mode;
  if(MODE==1){ // linhas do campo magnético girando junto
   V m=rotz(EM,FASE),a1=norm(cross(m,v(0,.3f,1))),a2=cross(m,a1);float ap=ss(.0f,.30f,PROG);for(int l=0;l<4;l++)for(int f=0;f<12;f++){float LL=RS*(1.55f+l*.75f),ph=f*2*M_PI/12+l*.26f;float ax=0,ay=0;int ok=0,N=64;for(int i=0;i<=N;i++){float th=.05f+(M_PI-.1f)*i/N,rr=LL*sinf(th)*sinf(th);if(rr<RS){ok=0;continue;}V z=add(mul(m,rr*cosf(th)),add(mul(a1,rr*sinf(th)*cosf(ph)),mul(a2,rr*sinf(th)*sinf(ph))));int vis=!tapa(z,RS*1.16f)&&proj(z,W,H,&X,&Y);if(vis&&ok){float u=(float)i/N,pu=u*2-s*.9f+f*.17f;pu-=floorf(pu);float I=ap*(.20f+1.2f*powf(pu,7))*(1-.17f*l);linha(im,W,H,ax,ay,X,Y,1.3f*K,mul(v(.95f,.50f,1.7f),I));}ax=X;ay=Y;ok=vis;}}}
  if(MODE==3){ // raios de luz saindo da estrela e entortando até quem olha (em cima)
   float zo=13.5f,ap=PROG;for(int f=0;f<6;f++){float ph=f*M_PI/6*2+TS*.10f;for(int l=0;l<7;l++){static const float BI[7]={.25f,.52f,.74f,.90f,.968f,.990f,1.010f};float bi=BI[l];float bm=RS/sqrtf(1-1/RS)*.985f*bi; // parâmetro de impacto
      static float pr[7][400][2];static int np[7];if(f==0){float r=zo,sn=bm/zo;V p=v(0,0,zo),d=v(sn,0,-sqrtf(1-sn*sn));float hh=len(cross(p,d));hh*=hh;int c=0;while(c<399){pr[l][c][0]=p.x;pr[l][c][1]=p.z;c++;float r2=dot(p,p);r=sqrtf(r2);if(r<RS||r>20)break;float st=fminf(.10f*r*.6f,.25f);d=mad(d,p,-1.5f*hh/(r2*r2*r)*st);p=mad(p,d,st);}np[l]=c;}
      int c=np[l];float px0=pr[l][c-1][0],pz0=pr[l][c-1][1];int tras=pz0<0;V co=tras?v(2.0f,.70f,.12f):v(.30f,.80f,1.9f);float ax=0,ay=0;int ok=0;(void)px0;for(int i=c-1;i>=0;i--){float u=1-(float)i/c;if(u>ap*1.9f+.05f)break;V z=v(pr[l][i][0]*cosf(ph),pr[l][i][0]*sinf(ph),pr[l][i][1]);int vis=!tapa(z,RS*.995f)&&proj(z,W,H,&X,&Y);if(vis&&ok){float pu=u*1.6f-s*.9f+l*.13f;pu-=floorf(pu);linha(im,W,H,ax,ay,X,Y,(tras?1.9f:1.3f)*K,mul(co,(tras?.42f:.16f)+(tras?1.6f:.8f)*powf(pu,8)));}ax=X;ay=Y;ok=vis;}}}
   if(proj(v(0,0,zo),W,H,&X,&Y))brilho(im,W,H,X,Y,.55f,K*.8f,v(1.2f,1.3f,1.5f));}
  if(MODE==5){static const float rr[3]={121,242,484};static const float cc[3][3]={{2.4f,.35f,.12f},{2.0f,1.0f,.20f},{.45f,.95f,1.7f}};for(int l=0;l<3;l++){float ap=ss(.04f+.12f*l,.22f+.12f*l,PROG),ax=0,ay=0;int ok=0;for(int i=0;i<=240*ap;i++){float a=i*2*M_PI/240+C_+.6f;V z=v(rr[l]*cosf(a),rr[l]*sinf(a),0);int vis=proj(z,W,H,&X,&Y);if(vis&&ok)linha(im,W,H,ax,ay,X,Y,(l==0?2.2f:1.6f)*K,mul(v(cc[l][0],cc[l][1],cc[l][2]),.75f));ax=X;ay=Y;ok=vis;}}
   if(proj(v(0,0,0),W,H,&X,&Y))brilho(im,W,H,X,Y,1.1f*ss(60,500,len(P)),K,v(.75f,1.05f,2.1f));}
  if(MODE==6||MODE==0||MODE==1){float dd=len(P);if(proj(v(0,0,0),W,H,&X,&Y)){float g=ss(34,120,dd);if(g>0)brilho(im,W,H,X,Y,1.3f*g,K*cl(60/dd+.5f,.6f,1.6f),v(.75f,1.05f,2.1f));}if(MODE==6)riscos(im,W,H,26*(1-.6f*PROG)+4,.55f,v(.8f,1.0f,1.5f),mul(F,1),-1);}
  if(MODE==8){for(int i=0;i<300;i++){V n=norm(v(h01(i,1,3)-.5f,h01(i,2,3)-.5f,h01(i,3,3)-.5f));float u=h01(i,4,3)+TS*(.35f+.5f*PROG);u-=floorf(u);float r=5.5f*powf(1-u,.7f)+.15f,r2=r+.06f+.16f*u;float x2,y2;V a=mul(rotz(n,logf(r)*1.9f),r),b=mul(rotz(n,logf(r2)*1.9f),r2);if(len(sub(a,P))<2.2f)continue;if(proj(a,W,H,&X,&Y)&&proj(b,W,H,&x2,&y2)&&!tapa(a,.3f))linha(im,W,H,X,Y,x2,y2,1.0f*K,mul(v(1.5f,1.1f,.9f),.5f*ss(0,.25f,u)));}
   float z=(PROG-.80f)*D;if(z>0&&proj(v(0,0,0),W,H,&X,&Y))brilho(im,W,H,X,Y,2.6f*expf(-z*2.2f)*ss(0,.08f,z)+.5f*ss(0,.3f,z),K*1.4f,v(1.0f,1.2f,2.0f));}
  if(MODE==11&&proj(lx,W,H,&X,&Y))brilho(im,W,H,X,Y,.62f,K*1.1f,v(.45f,.8f,1.9f));
  if(MODE==12){float ap=ss(.02f,.55f,PROG),fo=1-.75f*ss(.72f,.95f,PROG);int NL=sizeof(PL)/8;for(int i=0;i<NL;i++){float a=cl(ap*NL-i,0,1);if(a<=0)continue;const float*u=PX[PL[i][0]],*z=PX[PL[i][1]];float x2,y2;V a0=radec(u[0],u[1]),a1=radec(z[0],z[1]);a1=norm(mixv(a0,a1,a));if(proj(mul(a0,9),W,H,&X,&Y)&&proj(mul(a1,9),W,H,&x2,&y2))linha(im,W,H,X,Y,x2,y2,1.5f*K,mul(v(.35f,.62f,1.35f),.62f*fo));}
   for(int i=0;i<(int)(sizeof(PX)/12);i++)if(proj(mul(radec(PX[i][0],PX[i][1]),9),W,H,&X,&Y)){float m=powf(2.512f,(4.6f-PX[i][2])*.7f);ponto(im,W,H,X,Y,(1.7f+1.3f*m)*K,mul(v(1.5f,1.6f,2.0f),.7f+m*.7f));}
   if(proj(mul(radec(7.614f,4.861f),9),W,H,&X,&Y)){float g=ss(.35f,.95f,PROG);brilho(im,W,H,X,Y,.10f+.12f*powf(.5f+.5f*sinf(s*9),4)*(PROG>.35f)+1.2f*g*g,K*(.5f+.6f*g),v(.75f,1.05f,2.1f));}}
  if(MODE==13&&proj(FO,W,H,&X,&Y))brilho(im,W,H,X,Y,cl(.28f*GLOW,0,1.5f),K*.8f,v(.7f,1.0f,2.0f));
  if(MODE==14){V z=add(P,mul(DSTAR,30));if(proj(z,W,H,&X,&Y))brilho(im,W,H,X,Y,.12f+.38f*GLOW,K*.8f,v(.7f,1.0f,2.0f)); // traçado dos pulsos
   float y0=H*.345f,am=H*.075f,ax=0,ay=0;for(int i=0;i<=360;i++){float u=i/360.f,tt=TS-(1-u)*2.6f;float pu=powf(.5f+.5f*cosf(2*M_PI*tt*1.6f),26);float x=W*(.07f+.86f*u),y=y0-am*pu*(tt>-.2f)+3*K*(noise(v(tt*40,1,1))-.5f);if(i)linha(im,W,H,ax,ay,x,y,2.0f*K,mul(v(.25f,1.6f,1.5f),(.25f+.75f*u)*ss(0,.08f,u)));ax=x;ay=y;}ponto(im,W,H,ax,ay,6*K,v(1.5f,3,3));}
  if(MODE==15){V foc=DSTAR;riscos(im,W,H,30,.75f,v(1.15f,.55f,1.9f),foc,-1);if(proj(add(P,mul(DSTAR,60)),W,H,&X,&Y))brilho(im,W,H,X,Y,.9f,K*1.4f,v(.85f,.85f,2.2f));
   if(esc_>0){ // bolha de blindagem
    #pragma omp parallel for schedule(dynamic,8)
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){V d=norm(add(F,add(mul(R,(x+.5f-W*.5f)*px),mul(U,(H*.5f-y-.5f)*px))));V o2=v(P.x,P.y,P.z),z=v(1/1.12f,1/1.0f,1/1.75f),oo=had(o2,z),dd=had(d,z);float l=len(dd);dd=mul(dd,1/l);float b=dot(oo,dd),q3=b*b-dot(oo,oo)+1;if(q3<=0)continue;V nn=mad(oo,dd,-b-sqrtf(q3)),n2=mad(oo,dd,-b+sqrtf(q3));V c=v(0,0,0);for(int j=0;j<2;j++){V a=j?n2:nn;float nv=fabsf(dot(a,dd)),re=ss(-1.1f,1.1f,a.z*-1+2.4f*esc_-1.2f);float hx=a.x*7,hy=(a.y+a.z*.6f)*7;float g=fabsf(sinf(hx*1.7f)*sinf(hy*1.7f));float im2=powf(cl(dot(a,DSTAR),0,1),5);c=add(c,mul(v(.25f,.75f,1.5f),re*(powf(1-nv,2.6f)*1.0f+.020f+.07f*powf(1-g,12)+im2*(.16f+.35f*noise(v(a.x*6,a.y*6+S_*6,S_*5))))));}float*p=im+(y*W+x)*3;p[0]+=c.x*esc_;p[1]+=c.y*esc_;p[2]+=c.z*esc_;}}}
  if(MODE==18){if(proj(add(P,mul(DSTAR,500)),W,H,&X,&Y))brilho(im,W,H,X,Y,RAP>.1f?.35f:.85f,K*1.1f,v(.75f,1.05f,2.1f));riscos(im,W,H,16,.32f,v(.8f,1.0f,1.6f),DSTAR,1);
   if(EFEITO==2&&FAT>0){for(int i=0;i<1500;i++){float y0=-h01(i,1,1)*(NPES*2.16f+1.5f)+.9f,b0=h01(i,2,1)*.7f,t2=FAT*D*(1-Q->f1)-b0;if(t2<0)continue;V z=v((h01(i,3,1)-.5f)*(.7f+t2*.9f),y0-t2*t2*(1.5f+5*h01(i,5,1)),(h01(i,4,1)-.5f)*(.5f+t2*.9f));float x2,y2;if(proj(z,W,H,&X,&Y)&&proj(add(z,v(0,.06f+t2*.28f,0)),W,H,&x2,&y2))linha(im,W,H,X,Y,x2,y2,cl(1.6f,.6f,2)*K,mul(mixv(v(2.4f,1.2f,.5f),v(.8f,1.2f,2.4f),cl(t2*.8f,0,1)),ss(0,.15f,t2)));}}}
  if(MODE==19){float x=(PROG-Q->f0)*D;V hp=mul(IMPN,RS*1.0f);V di=norm(add(IMPN,add(mul(R,.45f),mul(U,.75f))));if(x<0.03f&&x>-1.4f){float r=-x*9;V a=mad(hp,di,fmaxf(r,0)),b=mad(hp,di,fmaxf(r,0)+2.6f);float x2,y2;if(proj(a,W,H,&X,&Y)&&proj(b,W,H,&x2,&y2)){for(int j=0;j<10;j++){float f=(j+1)/10.f;linha(im,W,H,X,Y,X+(x2-X)*f,Y+(y2-Y)*f,(3.2f-.2f*j)*K,mul(v(2.6f,2.2f,2.4f),.34f));}brilho(im,W,H,X,Y,.8f,K,v(1.6f,1.4f,1.5f));}}
   if(x>=0&&proj(hp,W,H,&X,&Y)){brilho(im,W,H,X,Y,1.9f*expf(-x*3.0f),K*1.5f,v(1.2f,1.2f,1.7f));for(int i=0;i<240;i++){V n=norm(add(mul(IMPN,.5f+1.4f*h01(i,1,8)),v(h01(i,2,8)-.5f,h01(i,3,8)-.5f,h01(i,4,8)-.5f)));float sp=1.0f+2.6f*h01(i,5,8),hh=sp*x-1.6f*x*x;if(hh<0)continue;V z=mad(hp,n,hh),z2=mad(hp,n,hh-.10f*(sp-3.2f*x));float x2,y2;if(proj(z,W,H,&X,&Y)&&proj(z2,W,H,&x2,&y2))linha(im,W,H,X,Y,x2,y2,1.3f*K,mul(v(2.0f,1.4f,1.0f),expf(-x*1.3f)));}}}
  (void)expo;(void)cl0;
  // número inválido viraria bloco branco no brilho: troca pelo vizinho (depois de tudo que desenha em im)
  for(int i=0;i<W*H*3;i++){union{float f;unsigned u;}b;b.f=im[i];if((b.u&0x7f800000u)==0x7f800000u||(b.u>>31))im[i]=i>2?im[i-3]:0;}
  #pragma omp parallel for
  for(int y=0;y<h;y++)for(int x=0;x<w;x++)for(int c=0;c<3;c++){float a=0;for(int j=0;j<4;j++)for(int i=0;i<4;i++){float z=im[((y*4+j)*W+x*4+i)*3+c];a+=z>10?10:z;}q[(y*w+x)*3+c]=a/16;}
  memcpy(q1,q,w*h*12);memcpy(q2,q,w*h*12);blur(q,tm,w,h,W/540.f);blur(q1,tm,w,h,W/120.f);blur(q2,tm,w,h,W/34.f);
  #pragma omp parallel for
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){float gx=cl((x+.5f)/4-.5f,0,w-1.001f),gy=cl((y+.5f)/4-.5f,0,h-1.001f);int i=gx,j=gy;gx-=i;gy-=j;float vx=(x-W*.5f)/W,vy=(y-H*.5f)/H,vg=1-.5f*(vx*vx+vy*vy);
   #define BB(Z,c) ((Z[(j*w+i)*3+c]*(1-gx)+Z[(j*w+i+1)*3+c]*gx)*(1-gy)+(Z[((j+1)*w+i)*3+c]*(1-gx)+Z[((j+1)*w+i+1)*3+c]*gx)*gy)
   for(int c=0;c<3;c++){float a=im[(y*W+x)*3+c]*.84f+BB(q,c)*.10f+BB(q1,c)*.08f+BB(q2,c)*.07f;a*=vg;a=a*(2.51f*a+.03f)/(a*(2.43f*a+.59f)+.14f);a=powf(cl(a,0,1),1/2.2f);a+=(h01(x,y,fr*3+7)-.5f)*.011f;o[(y*W+x)*3+c]=(unsigned char)(cl(a,0,1)*255+.5f);}}
  fwrite(o,1,W*H*3,stdout);fflush(stdout);}
 return 0;}
