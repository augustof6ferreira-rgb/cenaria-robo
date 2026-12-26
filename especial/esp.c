// M87* : raios de luz em espaço curvo (Schwarzschild, rs=1), disco volumétrico, jato, céu com lente. Saída rgb24 no stdout.
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <omp.h>
typedef struct{float x,y,z;}V;
static inline V v(float a,float b,float c){V r={a,b,c};return r;}
static inline V add(V a,V b){return v(a.x+b.x,a.y+b.y,a.z+b.z);} static inline V mul(V a,float s){return v(a.x*s,a.y*s,a.z*s);}
static inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;} static inline V cross(V a,V b){return v(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x);}
static inline V norm(V a){return mul(a,1/sqrtf(dot(a,a)));}
static inline float cl(float x,float a,float b){return x<a?a:x>b?b:x;} static inline float ss(float a,float b,float x){x=cl((x-a)/(b-a),0,1);return x*x*(3-2*x);}
static inline unsigned hs(int x,int y,int z){unsigned h=(unsigned)x*374761393u+(unsigned)y*668265263u+(unsigned)z*2147483647u;h=(h^(h>>13))*1274126177u;return h^(h>>16);}
static inline float h01(int x,int y,int z){return (hs(x,y,z)&0xffffff)*(1.f/16777216.f);}
static inline float noise(float x,float y,float z){int i=(int)floorf(x),j=(int)floorf(y),k=(int)floorf(z);x-=i;y-=j;z-=k;
 x=x*x*(3-2*x);y=y*y*(3-2*y);z=z*z*(3-2*z);
 #define L(a,b,t) ((a)+((b)-(a))*(t))
 return L(L(L(h01(i,j,k),h01(i+1,j,k),x),L(h01(i,j+1,k),h01(i+1,j+1,k),x),y),L(L(h01(i,j,k+1),h01(i+1,j,k+1),x),L(h01(i,j+1,k+1),h01(i+1,j+1,k+1),x),y),z);}
static float bb[512][3]; // corpo negro 1000..26500 K, brilho normalizado
static void initbb(){for(int i=0;i<512;i++){float T=(1000+i*50)/100.f,r,g,b;
 r=T<=66?255:329.7f*powf(T-60,-.1332f);g=T<=66?99.47f*logf(T)-161.1f:288.1f*powf(T-60,-.0755f);b=T>=66?255:T<=19?0:138.5f*logf(T-10)-305.f;
 bb[i][0]=powf(cl(r,0,255)/255,2.2f);bb[i][1]=powf(cl(g,0,255)/255,2.2f);bb[i][2]=powf(cl(b,0,255)/255,2.2f);}}
static const float RIN=2.55f,ROUT=15.f;
typedef struct{float t0,t1,mode,R0,R1,el0,el1,az0,az1,ro0,ro1,pi0,pi1,fov,tilt0,tilt1;}Shot; // modo 0 fora · 1 caindo (referencial em queda livre) · 2 galáxia · 3 foto real (preto) · 4 buraco negro pequeno com o fio
static int MODE;static float PROG,QP;
static inline float jetw(float az){return .32f+.31f*powf(az,.58f);}
static V stars(V d,float px,float gg){V c=v(0,0,0);float gi=cl(powf(gg,2.6f),0,7);if(gi<.0015f)return c;float gt=cl(gg,.35f,2.6f);
 for(int L0=0;L0<3;L0++){float n=L0==0?34:L0==1?80:170;float ax=fabsf(d.x),ay=fabsf(d.y),az=fabsf(d.z),u,w;int f;
  if(ax>=ay&&ax>=az){f=d.x>0?0:1;u=d.y/ax;w=d.z/ax;}else if(ay>=az){f=d.y>0?2:3;u=d.x/ay;w=d.z/ay;}else{f=d.z>0?4:5;u=d.x/az;w=d.y/az;}
  u=(u+1)*.5f*n;w=(w+1)*.5f*n;int i=(int)u,j=(int)w,key=f*7+L0*61;
  float p=L0==0?.05f:L0==1?.085f:.17f;if(h01(i,j,key)>p)continue;
  float sx=.25f+.5f*h01(i,j,key+101),sy=.25f+.5f*h01(i,j,key+202),m=h01(i,j,key+303),U=(i+sx)/n*2-1,Q=(j+sy)/n*2-1;V sd=f==0?v(1,U,Q):f==1?v(-1,U,Q):f==2?v(U,1,Q):f==3?v(U,-1,Q):f==4?v(U,Q,1):v(U,Q,-1);sd=norm(sd);float du=d.x-sd.x,dw=d.y-sd.y,dz=d.z-sd.z;
  float s=px*(L0==0?1.05f+.5f*m:.8f);float e=expf(-(du*du+dw*dw+dz*dz)/(2*s*s));if(e<.002f)continue;
  float I=(L0==0?1.5f:L0==1?.42f:.13f)*(.15f+1.9f*m*m*m*m)*e;int t=(int)((cl((3300+4600*h01(i,j,key+404))*gt,1050,26000)-1000)/50); // M87 é elíptica: estrelas velhas, douradas
  c.x+=I*bb[t][0];c.y+=I*bb[t][1];c.z+=I*bb[t][2];}
 float g=noise(d.x*2.2f+5,d.y*2.2f,d.z*2.2f)*.6f+noise(d.x*5+9,d.y*5,d.z*5)*.4f;g=g*g*.021f;c.x+=g*1.0f;c.y+=g*.72f;c.z+=g*.55f;return mul(c,gi);}
static V trace(V p,V d,float t,float px,float jit){
 float obs=1;if(MODE==1){float r0=sqrtf(dot(p,p));V rh=mul(p,1/r0);float q=1/sqrtf(r0),E=1+q*dot(rh,d);if(E<.004f)return v(0,0,0);d=mul(add(d,mul(rh,q)),1/E);obs=1/E;}
 float h2;{V h=cross(p,d);h2=dot(h,h);}float Lz=-(p.x*d.y-p.y*d.x);V col=v(0,0,0);float T=1;
 for(int it=0;it<900;it++){float r2=dot(p,p),r=sqrtf(r2);if(r<1.02f&&dot(p,d)<0)return col;
  float vr=dot(p,d)/r;if(r>26&&vr>0&&(r>110||(fabsf(p.z)>3&&sqrtf(p.x*p.x+p.y*p.y)>12&&(p.x*d.x+p.y*d.y)>0)))break;
  float rc=sqrtf(p.x*p.x+p.y*p.y),az=fabsf(p.z),H=.018f+.026f*rc;
  float st=.075f*r;if(r<5)st=.05f*r; if(r>20)st=.13f*r;
  if(MODE!=4&&rc<ROUT+2.5f){float q=(az-3*H)*.55f;q=q<H*.34f?H*.34f:q;if(q<st)st=q;}
  else if(MODE!=4){float q=(rc-ROUT-1)*.6f;if(q<st&&az<4)st=q<.4f?.4f:q;}
  float w=0;if(MODE!=4&&az<95){w=jetw(az);float q=(rc-1.9f*w)*.6f;float m=.3f*w;if(q<m)q=m;if(q<st)st=q;}
  if(MODE==1){float sp=dot(d,d);if(sp>1)st/=sqrtf(sp);}
  if(it==0)st*=jit;
  // disco
  if(MODE!=4&&rc>RIN-.4f&&rc<ROUT&&az<3.2f*H&&r<ROUT+1){
   float ph=atan2f(p.y,p.x),Om=sqrtf(.5f/(rc*rc*rc)),a=ph-Om*t;float ca=cosf(a),sa=sinf(a);
   float n1=noise(ca*2.3f+7,sa*2.3f+7,rc*1.9f),n2=noise(ca*5.1f+31,sa*5.1f+3,rc*5.3f),n3=noise(ca*9+3,sa*9+51,rc*13.f+p.z*3/H*.2f),n4=noise(ca*19+13,sa*19+1,rc*27.f);
   float n=.40f*n1+.30f*n2+.19f*n3+.11f*n4;float dens=powf(cl((n-.24f)*1.95f,0,1.4f),2.1f)*1.5f+.035f;
   dens*=ss(RIN-.35f,RIN+.55f,rc)*(1-ss(ROUT*.45f,ROUT,rc));
   float zz=p.z/H;dens*=expf(-.5f*zz*zz*(.7f+.9f*n2));
   if(dens>.002f){float ut=1/sqrtf(1-1.5f/fmaxf(rc,1.75f)),g=1/(ut*(1-Om*Lz));g=cl(g,.2f,2.2f)*cl(obs,.05f,3.5f);
    float Tm=5600*powf(rc/3.f,-.62f)*powf(g,1.15f);int bi=(int)((cl(Tm,1100,25000)-1000)/50);
    float E=7.2f*powf(rc/3.f,-1.55f)*powf(g,2.2f)*dens,k=2.1f*dens/(H*4.f),tr=expf(-k*st),q=T*E*(1-tr)*(.35f+.65f/(1+.0f));
    col.x+=q*bb[bi][0];col.y+=q*bb[bi][1];col.z+=q*bb[bi][2];T*=tr;if(T<.01f)return col;}}
  if(MODE==4&&r<13){ // o "macarrão": matéria esticada num fio que espirala para dentro
   float hd=7.4f*powf(1-PROG,1.2f)+.95f,tl=8.6f-3.0f*PROG,ph=atan2f(p.y,p.x),pc=5.0f-6.4f/sqrtf(rc+.35f),dp=ph-pc;dp-=2*M_PI*floorf(dp/(2*M_PI)+.5f);
   float ln=1/sqrtf(1+powf(3.2f*rc/powf(rc+.35f,1.5f),2)),off=fabsf(rc*dp)*ln,wd=.035f+.40f*powf(1-PROG,2.2f)*(.35f+.65f*rc/9.f),D=sqrtf(off*off+p.z*p.z);
   if(rc>hd-1.5f&&rc<tl+1.5f){float q=(D-2.5f*wd)*.45f,m=.5f*wd;if(q<m)q=m;if(q<st)st=q;
    if(D<4*wd){float e=expf(-D*D/(2*wd*wd))*ss(hd-.25f,hd+.25f,rc)*(1-ss(tl-.5f,tl+.1f,rc)),nn=.55f+.75f*noise(rc*5+t*.5f,off*9,p.z*9);float I=e*nn*st*T*(1.5f/ (wd*3.2f+.12f))*sqrtf(cl(1-1/r,0.02f,1));float k=cl((rc-1)/8.f,0,1);
     col.x+=I*1.5f;col.y+=I*(.62f+.42f*k);col.z+=I*(.26f+.62f*k);}}}
  // jato (o de M87 é mais claro nas bordas)
  if(w>0&&az>.9f&&rc<2.2f*w&&az<95){float q=rc/w,e=expf(-6*(q-.8f)*(q-.8f))+.55f*expf(-9*q*q);float a=atan2f(p.y,p.x)+az*.55f-t*.05f;
   float fl=az-t*.55f;float n=noise(cosf(a)*1.6f+3,sinf(a)*1.6f+9,fl*.55f)*.6f+noise(cosf(a)*4+1,sinf(a)*4+2,fl*1.7f)*.4f;
   n=cl((n-.22f)*1.9f,0,1.5f);n*=n;float I=(p.z>0?.20f:.05f)*e*(.10f+n)*ss(.9f,2.8f,az)*powf(az,-.62f)*powf(1-ss(6,95,az),2.f)/powf(w,.55f)*st*T;
   col.x+=I*.42f;col.y+=I*.68f;col.z+=I*1.25f;}
  // leapfrog
  float f=-1.5f*h2/(r2*r2*r);d=add(d,mul(p,f*st*.5f));p=add(p,mul(d,st));r2=dot(p,p);r=sqrtf(r2);f=-1.5f*h2/(r2*r2*r);d=add(d,mul(p,f*st*.5f));}
 V s=stars(norm(d),px,obs);return add(col,mul(s,T));}
static void blur(float*a,float*tmp,int w,int h,float sg){int R=(int)(4.4f*sg);float k[256],s=0;for(int i=0;i<=R;i++){k[i]=expf(-.5f*i*i/(sg*sg));s+=i?2*k[i]:k[i];}for(int i=0;i<=R;i++)k[i]/=s;
 #pragma omp parallel for
 for(int y=0;y<h;y++)for(int x=0;x<w;x++)for(int c=0;c<3;c++){float t=a[(y*w+x)*3+c]*k[0];for(int i=1;i<=R;i++){int l=x-i<0?0:x-i,r=x+i>=w?w-1:x+i;t+=k[i]*(a[(y*w+l)*3+c]+a[(y*w+r)*3+c]);}tmp[(y*w+x)*3+c]=t;}
 #pragma omp parallel for
 for(int y=0;y<h;y++)for(int x=0;x<w;x++)for(int c=0;c<3;c++){float t=tmp[(y*w+x)*3+c]*k[0];for(int i=1;i<=R;i++){int l=y-i<0?0:y-i,r=y+i>=h?h-1:y+i;t+=k[i]*(tmp[(l*w+x)*3+c]+tmp[(r*w+x)*3+c]);}a[(y*w+x)*3+c]=t;}}
static void view(Shot*S,float s,V*pos,V*f,V*r,V*u,float*fov){
 float x=cl((s-S->t0)/(S->t1-S->t0),0,1),e=x*x*(3-2*x)*.55f+x*.45f;
 #define I(a) (S->a##0+(S->a##1-S->a##0)*e)
 float R=S->R0*powf(S->R1/S->R0,e),el=I(el)*M_PI/180,a=I(az)*M_PI/180,ro=I(ro)*M_PI/180,pi=I(pi)*M_PI/180,tl=I(tilt)*M_PI/180;
 *pos=v(R*cosf(el)*cosf(a),R*cosf(el)*sinf(a),R*sinf(el));V F=norm(mul(*pos,-1)),RR=norm(cross(F,v(0,0,1))),U=cross(RR,F);
 V F2=add(mul(F,cosf(pi)),mul(U,sinf(pi))),U2=add(mul(U,cosf(pi)),mul(F,-sinf(pi)));F=F2;U=U2;
 F2=add(mul(F,cosf(tl)),mul(RR,sinf(tl)));RR=add(mul(RR,cosf(tl)),mul(F,-sinf(tl)));F=F2;
 *r=add(mul(RR,cosf(ro)),mul(U,sinf(ro)));*u=add(mul(U,cosf(ro)),mul(RR,-sinf(ro)));*f=F;*fov=tanf(S->fov*.5f*M_PI/180);}
// M87 vista de fora: elíptica dourada, aglomerados globulares e o jato fino que só aparece de perto
static V galaxy(float x,float y,float A,float px){V c=v(0,0,0);float X=x*.94f+y*.34f,Y=(y*.94f-x*.34f)*1.12f,q=sqrtf(X*X+Y*Y)/A;
 float I=2.0f*powf(1+q*q/(.006f),-.74f)*expf(-q*1.1f)+.55f*expf(-q*q/.00001f);
 c=v(I*1.0f,I*.74f,I*.47f);
 for(int L0=0;L0<3;L0++){float n=(L0==0?16:L0==1?40:110)/A;float u=x*n+900,w=y*n+900;int i=floorf(u),j=floorf(w);float p=(L0==2?.40f:.17f)*expf(-q*(L0==2?6.f:2.4f));if(h01(i,j,77+L0)>p)continue;
  float du=(u-i-.25f-.5f*h01(i,j,5+L0))/n,dw=(w-j-.25f-.5f*h01(i,j,6+L0))/n,sg=px*.95f,m=h01(i,j,9+L0);float e=.75f*(.12f+m*m*m)*expf(-(du*du+dw*dw)/(2*sg*sg));c.x+=e;c.y+=e*.84f;c.z+=e*.62f;}
 float jx=(x*.80f+y*.60f)/A,jy=(y*.80f-x*.60f)/A;if(jx>0&&jx<.06f){float wd=.00035f+jx*.022f,k=jx/.045f,kn=.35f+1.3f*powf(noise(jx*900,3,1),2.5f)+.5f*noise(jx*2600,jy*2600,2);float e=4.2f*expf(-jy*jy/(2*wd*wd))*kn*(1-ss(.55f,1.25f,k))*ss(0,.03f,k)*ss(.6f,5.f,A);c.x+=e*.50f;c.y+=e*.72f;c.z+=e*1.35f;}
 return mul(c,1/(1+.30f*A+.05f*A*A));}
static void streaks(float*im,int W,int H,float s,float dur,float fpx,float mx){ // estrelas passando pela nave
 float x0=s/dur;for(int k=0;k<1500;k++){float X=(h01(k,1,1)-.5f)*26,Y=(h01(k,2,1)-.5f)*44,z0=h01(k,3,1)*60;float adv=22*x0+46*x0*x0*x0,z=fmodf(z0-adv+600,60)+.25f,v0=(22+138*x0*x0)/dur/30*.9f;
  if(fabsf(X)<.5f&&fabsf(Y)<.8f)continue;float ax=X/z*fpx+W*.5f,ay=Y/z*fpx+H*.5f,bx=X/(z+v0)*fpx+W*.5f,by=Y/(z+v0)*fpx+H*.5f;float L=hypotf(ax-bx,ay-by);int n=(int)(L*1.2f)+1;if(n>400)n=400;
  float I=mx*(.25f+1.5f*powf(h01(k,4,1),4))*cl(5/z,.10f,1.6f)*(1-ss(45,60,z))/sqrtf(n),sg=cl(2.1f/z,.55f,1.7f)*W/1080.f+.15f;float te=h01(k,5,1);int R=(int)(3*sg)+1;
  for(int i=0;i<n;i++){float f=(i+.5f)/n,cx=ax+(bx-ax)*f,cy=ay+(by-ay)*f;for(int y=(int)cy-R;y<=(int)cy+R;y++)for(int x=(int)cx-R;x<=(int)cx+R;x++)if(x>=0&&y>=0&&x<W&&y<H){float e=I*expf(-((x-cx)*(x-cx)+(y-cy)*(y-cy))/(2*sg*sg));float*p=im+(y*W+x)*3;p[0]+=e*(1.05f-.25f*te);p[1]+=e*.95f;p[2]+=e*(.78f+.42f*te);}}}}
int main(int ac,char**av){int W=atoi(av[1]),H=atoi(av[2]),f0=atoi(av[3]),f1=atoi(av[4]),stp=atoi(av[5]);initbb();
 static Shot S[64];int ns=0;{FILE*g=fopen(av[6],"r");char ln[512];while(fgets(ln,512,g)){if(ln[0]=='#')continue;float*z=(float*)&S[ns];int k=0;char*tk=strtok(ln," \t\n");while(tk&&k<16){z[k++]=atof(tk);tk=strtok(0," \t\n");}if(k==16)ns++;}fclose(g);}
 float*im=malloc(W*H*12),*im2=malloc(W*H*12);unsigned char*o=malloc(W*H*3);int w=W/4,h=H/4;float*q=malloc(w*h*12),*q1=malloc(w*h*12),*q2=malloc(w*h*12),*tm=malloc(w*h*12);
 for(int fr=f0;fr<f1;fr+=stp){float s=fr/30.f,fov,px;V P,F,R,U;int k=0;while(k<ns-1&&s>=S[k+1].t0-1e-4f)k++;Shot*Q=&S[k];MODE=(int)Q->mode;float D=Q->t1-Q->t0,sl=s-Q->t0,vt=60.f/D;if(vt>11)vt=11;float t=12+sl*vt;PROG=cl(sl/D,0,1);
  if(MODE==3){memset(o,0,W*H*3);fwrite(o,1,W*H*3,stdout);continue;}
  view(Q,s,&P,&F,&R,&U,&fov);px=2*fov/H;float A=MODE==2?Q->R0*powf(Q->R1/Q->R0,PROG*.35f+.65f*PROG*PROG):0;
  #define RAY(X,Y,J) (MODE==2?galaxy(((X)-W*.5f)*px,(H*.5f-(Y))*px,A,px):trace(P,norm(add(F,add(mul(R,((X)-W*.5f)*px),mul(U,(H*.5f-(Y))*px)))),t,px,J))
  #pragma omp parallel for schedule(dynamic,8)
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){V c=RAY(x+.5f,y+.5f,.6f+.8f*h01(x,y,fr));float*p=im+(y*W+x)*3;p[0]=c.x;p[1]=c.y;p[2]=c.z;}
  memcpy(im2,im,W*H*12);
  #pragma omp parallel for schedule(dynamic,8)
  for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){float*p=im+(y*W+x)*3;float l[5];int of[5]={0,3,-3,W*3,-W*3};float mn=9,mx=0;for(int i=0;i<5;i++){float a=p[of[i]]*.4f+p[of[i]+1]*.5f+p[of[i]+2]*.1f;a=a/(1+a);if(a<mn)mn=a;if(a>mx)mx=a;}
   if(mx-mn>.055f){V c=v(p[0],p[1],p[2]);const float jx[3]={.2f,.8f,.55f},jy[3]={.7f,.75f,.15f};for(int i=0;i<3;i++)c=add(c,RAY(x+jx[i],y+jy[i],.6f+.8f*h01(x,y,fr*5+i)));float*z=im2+(y*W+x)*3;z[0]=c.x*.25f;z[1]=c.y*.25f;z[2]=c.z*.25f;}}
  if(MODE==2)streaks(im2,W,H,sl,D,.5f*H/fov,.9f);
  #pragma omp parallel for
  for(int y=0;y<h;y++)for(int x=0;x<w;x++)for(int c=0;c<3;c++){float a=0;for(int j=0;j<4;j++)for(int i=0;i<4;i++){float z=im2[((y*4+j)*W+x*4+i)*3+c];a+=z>12?12:z;}q[(y*w+x)*3+c]=a/16;}
  memcpy(q1,q,w*h*12);memcpy(q2,q,w*h*12);blur(q,tm,w,h,W/540.f);blur(q1,tm,w,h,W/120.f);blur(q2,tm,w,h,W/34.f);
  float fade=1;
  #pragma omp parallel for
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){float gx=cl((x+.5f)/4-.5f,0,w-1.001f),gy=cl((y+.5f)/4-.5f,0,h-1.001f);int i=gx,j=gy;gx-=i;gy-=j;float vx=(x-W*.5f)/W,vy=(y-H*.5f)/H,vg=1-.55f*(vx*vx+vy*vy);
   #define B(A,c) ((A[(j*w+i)*3+c]*(1-gx)+A[(j*w+i+1)*3+c]*gx)*(1-gy)+(A[((j+1)*w+i)*3+c]*(1-gx)+A[((j+1)*w+i+1)*3+c]*gx)*gy)
   for(int c=0;c<3;c++){float a=im2[(y*W+x)*3+c]*.80f+B(q,c)*.14f+B(q1,c)*.10f+B(q2,c)*.085f;a*=vg*fade*1.05f;a=a*(2.51f*a+.03f)/(a*(2.43f*a+.59f)+.14f);a=powf(cl(a,0,1),1/2.2f);
    a+=(h01(x,y,fr*3+7)-.5f)*.011f;o[(y*W+x)*3+c]=(unsigned char)(cl(a,0,1)*255+.5f);}}
  fwrite(o,1,W*H*3,stdout);fflush(stdout);fprintf(stderr,"%d ",fr);}
 return 0;}
