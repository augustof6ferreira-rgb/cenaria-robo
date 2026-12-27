// Vazio do Boieiro: teia cósmica por simulação de gravidade própria (partículas em malha), galáxias, mapa 3D, prédio, paisagens, bolhas.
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
// ---------- simulação: 128^3 partículas em caixa periódica (lado 1 = ~900 milhões de anos-luz), vazio central semeado no início
#define NG 128
#define NG3 (NG*NG*NG)
#define NSN 25
typedef struct{short x,y,z,d;}Q4;static Q4*SN;static float ASN[NSN];
static void fft1(float*re,float*im,int inv){static float cs[NG/2],sn[NG/2];static int ok=0;if(!ok){
 #pragma omp critical
 {if(!ok){for(int i=0;i<NG/2;i++){cs[i]=cosf(2*M_PI*i/NG);sn[i]=sinf(2*M_PI*i/NG);}
 #pragma omp flush
 ok=1;}}}
 for(int i=1,j=0;i<NG;i++){int b=NG>>1;for(;j&b;b>>=1)j^=b;j^=b;if(i<j){float t=re[i];re[i]=re[j];re[j]=t;t=im[i];im[i]=im[j];im[j]=t;}}
 for(int l=2;l<=NG;l<<=1){int h=l/2,s=NG/l;for(int i=0;i<NG;i+=l)for(int k=0;k<h;k++){float c=cs[k*s],e=inv?sn[k*s]:-sn[k*s];int a=i+k,b=a+h;float x=re[b]*c-im[b]*e,y=re[b]*e+im[b]*c;re[b]=re[a]-x;im[b]=im[a]-y;re[a]+=x;im[a]+=y;}}}
static void fft3(float*re,float*im,int inv){
 for(int ax=0;ax<3;ax++){int st=ax==0?1:ax==1?NG:NG*NG,s1=ax==0?NG:1,s2=ax==2?NG:NG*NG;
  #pragma omp parallel for
  for(int a=0;a<NG;a++){float r[NG],m[NG];for(int b=0;b<NG;b++){int o=a*s2+b*s1;for(int i=0;i<NG;i++){r[i]=re[o+i*st];m[i]=im[o+i*st];}fft1(r,m,inv);for(int i=0;i<NG;i++){re[o+i*st]=r[i];im[o+i*st]=m[i];}}}}
 if(inv){
  #pragma omp parallel for
  for(int i=0;i<NG3;i++){re[i]/=NG3;im[i]/=NG3;}}}
static inline int fq(int i){return i<=NG/2?i:i-NG;}
static void cic(float*X,float*D){memset(D,0,NG3*4);for(int p=0;p<NG3;p++){float x=X[p*3]*NG,y=X[p*3+1]*NG,z=X[p*3+2]*NG;int i=floorf(x),j=floorf(y),k=floorf(z);x-=i;y-=j;z-=k;for(int c=0;c<8;c++){int a=(i+(c&1))&(NG-1),b=(j+(c>>1&1))&(NG-1),e=(k+(c>>2))&(NG-1);D[(e*NG+b)*NG+a]+=(c&1?x:1-x)*(c&2?y:1-y)*(c&4?z:1-z);}}}
static void simula(){const char*cf="/tmp/esp-sim7.bin";SN=malloc((size_t)NSN*NG3*sizeof(Q4));for(int i=0;i<NSN;i++)ASN[i]=.02f+.98f*powf((float)i/(NSN-1),1.5f);
 FILE*f=fopen(cf,"rb");if(f){size_t n=fread(SN,sizeof(Q4)*NG3,NSN,f);fclose(f);if(n==NSN)return;}
 float*re=malloc(NG3*4),*im=calloc(NG3,4),*G[3],*X=malloc(NG3*12),*M=malloc(NG3*12),*D=malloc(NG3*4),*pr=malloc(NG3*4),*pi=malloc(NG3*4);for(int c=0;c<3;c++)G[c]=malloc(NG3*4);
 for(int i=0;i<NG3;i++){float a=h01(i,17,3)+1e-7f,b=h01(i,91,8);re[i]=sqrtf(-2*logf(a))*cosf(2*M_PI*b);}
 fft3(re,im,0);double var=0;
 for(int k=0;k<NG;k++)for(int j=0;j<NG;j++)for(int i=0;i<NG;i++){int o=(k*NG+j)*NG+i;float kk=sqrtf(fq(i)*fq(i)+fq(j)*fq(j)+fq(k)*fq(k)),h=2*M_PI/193.f*kk,q=h/.19f,A=0;
  if(kk>0){float T=logf(1+2.34f*q)/(2.34f*q)*powf(1+3.89f*q+powf(16.1f*q,2)+powf(5.46f*q,3)+powf(6.71f*q,4),-.25f);A=sqrtf(h)*T*expf(-kk*kk/(2*40.f*40.f));}re[o]*=A;im[o]*=A;}
 fft3(re,im,1);for(int i=0;i<NG3;i++)var+=re[i]*re[i];float sg=2.7f/sqrt(var/NG3);double me=0;
 for(int k=0;k<NG;k++)for(int j=0;j<NG;j++)for(int i=0;i<NG;i++){int o=(k*NG+j)*NG+i;float x=(float)i/NG-.5f,y=(float)j/NG-.5f,z=(float)k/NG-.5f,r2=x*x+y*y*1.08f+z*z*.94f,r=sqrtf(r2);re[o]=re[o]*sg*(1-.45f*expf(-r2/(2*.075f*.075f)))-3.3f*expf(-powf(r/.125f,4))+.9f*expf(-powf((r-.165f)/.03f,2));im[o]=0;me+=re[o];}
 for(int i=0;i<NG3;i++)re[i]-=me/NG3;
 fft3(re,im,0);
 // deslocamento de Zeldovich: psi = i k delta / k^2
 for(int c=0;c<3;c++){
  #pragma omp parallel for
  for(int k=0;k<NG;k++)for(int j=0;j<NG;j++)for(int i=0;i<NG;i++){int o=(k*NG+j)*NG+i;int q[3]={fq(i),fq(j),fq(k)};float k2=(q[0]*q[0]+q[1]*q[1]+q[2]*q[2])*2*M_PI,w=k2>0?q[c]/k2:0;if(abs(q[c])==NG/2)w=0;pr[o]=-im[o]*w;pi[o]=re[o]*w;}
  fft3(pr,pi,1);memcpy(G[c],pr,NG3*4);}
 float a=ASN[0];for(int i=0;i<NG3;i++){int q[3]={i%NG,i/NG%NG,i/NG/NG};for(int c=0;c<3;c++){X[i*3+c]=(float)q[c]/NG+a*G[c][i];M[i*3+c]=powf(a,1.5f)*G[c][i];}}
 for(int s=0;s<NSN;s++){
  #pragma omp parallel for
  for(int i=0;i<NG3*3;i++)D[0]=D[0];
  cic(X,D);
  #pragma omp parallel for
  for(int p=0;p<NG3;p++){Q4 z;float d[3];int q[3]={p%NG,p/NG%NG,p/NG/NG};for(int c=0;c<3;c++)d[c]=(X[p*3+c]-(float)q[c]/NG)*100000;z.x=cl(d[0],-32000,32000);z.y=cl(d[1],-32000,32000);z.z=cl(d[2],-32000,32000);
   float x=X[p*3]*NG,y=X[p*3+1]*NG,w=X[p*3+2]*NG;int i=floorf(x),j=floorf(y),k=floorf(w);x-=i;y-=j;w-=k;float r=0;for(int c=0;c<8;c++)r+=D[(((k+(c>>2))&(NG-1))*NG+((j+(c>>1&1))&(NG-1)))*NG+((i+(c&1))&(NG-1))]*(c&1?x:1-x)*(c&2?y:1-y)*(c&4?w:1-w);
   z.d=cl(log2f(1+r)*2000,0,32000);SN[(size_t)s*NG3+p]=z;}
  if(s==NSN-1)break;int sub=s<4?1:2;float a1=ASN[s+1];
  for(int u=0;u<sub;u++){float A0=mx(ASN[s],a1,(float)u/sub),A1=mx(ASN[s],a1,(u+1.f)/sub),am=(A0+A1)/2,h=(A1-A0)/2;
   #pragma omp parallel for
   for(int i=0;i<NG3*3;i++)X[i]+=M[i]*h*powf((A0+am)/2,-1.5f);
   cic(X,re);for(int i=0;i<NG3;i++){re[i]-=1;im[i]=0;}fft3(re,im,0);
   for(int c=0;c<3;c++){
    #pragma omp parallel for
    for(int k=0;k<NG;k++)for(int j=0;j<NG;j++)for(int i=0;i<NG;i++){int o=(k*NG+j)*NG+i;int q[3]={fq(i),fq(j),fq(k)};float k2=(q[0]*q[0]+q[1]*q[1]+q[2]*q[2])*2*M_PI,w=k2>0?q[c]/k2:0;if(abs(q[c])==NG/2)w=0;w*=1.5f/am*expf(k2/(2*M_PI)*.00012f);pr[o]=-im[o]*w;pi[o]=re[o]*w;}
    fft3(pr,pi,1);memcpy(G[c],pr,NG3*4);}
   #pragma omp parallel for
   for(int p=0;p<NG3;p++){float x=X[p*3]*NG,y=X[p*3+1]*NG,w=X[p*3+2]*NG;int i=floorf(x),j=floorf(y),k=floorf(w);x-=i;y-=j;w-=k;float g[3]={0,0,0};for(int c=0;c<8;c++){int o=(((k+(c>>2))&(NG-1))*NG+((j+(c>>1&1))&(NG-1)))*NG+((i+(c&1))&(NG-1));float t=(c&1?x:1-x)*(c&2?y:1-y)*(c&4?w:1-w);for(int e=0;e<3;e++)g[e]+=G[e][o]*t;}
    for(int e=0;e<3;e++){M[p*3+e]+=g[e]*sqrtf(am)*(A1-A0);X[p*3+e]+=M[p*3+e]*h*powf((am+A1)/2,-1.5f);}}}}
 f=fopen(cf,"wb");if(f){fwrite(SN,sizeof(Q4)*NG3,NSN,f);fclose(f);}
 free(re);free(im);free(X);free(M);free(D);free(pr);free(pi);for(int c=0;c<3;c++)free(G[c]);}
static float*CP;static float CA=-1; // posição (deslocamento) e densidade no fator de escala pedido
static void momento(float a){if(!CP)CP=malloc(NG3*16);if(a==CA)return;CA=a;int s=0;while(s<NSN-2&&a>ASN[s+1])s++;float t=cl((a-ASN[s])/(ASN[s+1]-ASN[s]),0,1);Q4*A0=SN+(size_t)s*NG3,*B0=A0+NG3;
 #pragma omp parallel for
 for(int i=0;i<NG3;i++){CP[i*4]=mx(A0[i].x,B0[i].x,t)*1e-5f;CP[i*4+1]=mx(A0[i].y,B0[i].y,t)*1e-5f;CP[i*4+2]=mx(A0[i].z,B0[i].z,t)*1e-5f;CP[i*4+3]=mx(A0[i].d,B0[i].d,t)*5e-4f;}}
// ---------- câmera e quadro
typedef struct{float t0,t1,mode,a0,a1,b0,b1,c0,c1,d0,d1,e0,e1,f0,f1,fov;}Shot;
static int MODE,W,H;static float A,B_,C_,D_,E_,F_,PROG,TS,EE;static V P,F,R,U;static float px;static float*im;
static float raioesf(V p,V d,V c,float r,float*t2){V o=sub(p,c);float b=dot(o,d),q=b*b-dot(o,o)+r*r;if(q<0)return -1;q=sqrtf(q);if(t2)*t2=-b+q;return -b-q;}
static int proj(V q,float*x,float*y,float*zz){V r=sub(q,P);float z=dot(r,F);if(zz)*zz=z;if(z<.002f)return 0;*x=W*.5f+dot(r,R)/z/px;*y=H*.5f-dot(r,U)/z/px;return 1;}
static void ponto(float x,float y,float sg,V c){int Q=(int)(3*sg)+1;if(x<-Q||y<-Q||x>W+Q||y>H+Q)return;for(int j=(int)y-Q;j<=(int)y+Q;j++)for(int i=(int)x-Q;i<=(int)x+Q;i++)if(i>=0&&j>=0&&i<W&&j<H){float e=expf(-((i+.5f-x)*(i+.5f-x)+(j+.5f-y)*(j+.5f-y))/(2*sg*sg));float*p=im+(j*W+i)*3;p[0]+=e*c.x;p[1]+=e*c.y;p[2]+=e*c.z;}}
static void linha(float ax,float ay,float bx,float by,float sg,V c){float L_=hypotf(bx-ax,by-ay);int n=(int)(L_/(sg*.8f))+1;if(n>6000)return;for(int i=0;i<n;i++){float f=(i+.5f)/n;ponto(ax+(bx-ax)*f,ay+(by-ay)*f,sg,mul(c,.32f));}}
static void linha3(V a,V b,float sg,V c){float x,y,X,Y;if(proj(a,&x,&y,0)&&proj(b,&X,&Y,0))linha(x,y,X,Y,sg,c);}
// estrelas de fundo (cubo)
static V stars(V d,float br){V c=v(0,0,0);for(int l=0;l<3;l++){float n=l==0?44:l==1?110:230,ax=fabsf(d.x),ay=fabsf(d.y),az=fabsf(d.z),u,w;int f;
  if(ax>=ay&&ax>=az){f=d.x>0?0:1;u=d.y/ax;w=d.z/ax;}else if(ay>=az){f=d.y>0?2:3;u=d.x/ay;w=d.z/ay;}else{f=d.z>0?4:5;u=d.x/az;w=d.y/az;}
  int i=(int)((u+1)*.5f*n),j=(int)((w+1)*.5f*n),k=f*7+l*61;if(h01(i,j,k)>(l==2?.20f:.11f))continue;float U1=(i+.25f+.5f*h01(i,j,k+1))/n*2-1,Q=(j+.25f+.5f*h01(i,j,k+2))/n*2-1,m=h01(i,j,k+3);
  V s=norm(f==0?v(1,U1,Q):f==1?v(-1,U1,Q):f==2?v(U1,1,Q):f==3?v(U1,-1,Q):f==4?v(U1,Q,1):v(U1,Q,-1));V e=sub(d,s);float g=px*(l==0?1.25f:.95f),q=dot(e,e)/(2*g*g);if(q>12)continue;float I=(l==0?1.9f:l==1?.60f:.22f)*(.10f+m*m*m*m)*expf(-q),t=h01(i,j,k+4);
  c=add(c,mul(t<.25f?v(1.1f,.80f,.55f):t<.6f?v(1,.95f,.88f):v(.72f,.85f,1.2f),I*br));}return c;}
// ---------- galáxia: textura de frente (1024) e versão pequena
#define GT 1024
static float*GX;static float*GS[5];static int GN[5];
static void galtex(){GX=malloc(GT*GT*16);
 #pragma omp parallel for schedule(dynamic,8)
 for(int j=0;j<GT;j++)for(int i=0;i<GT;i++){float x=(i+.5f)/GT*2-1,y=(j+.5f)/GT*2-1,r=sqrtf(x*x+y*y)+1e-5f,th=atan2f(y,x);float*o=GX+(j*GT+i)*4;V q=v(x*5+3,y*5+8,1);float w1=fbm(q,5)-.5f,w2=fbm(v(x*5+31,y*5+2,4),5)-.5f;
  float ph=th*2-6.4f*logf(r+.10f)+w1*2.6f;ph-=2*M_PI*floorf(ph/(2*M_PI)+.5f);float ph2=th*4-10.5f*logf(r+.12f)+1.3f+w2*3.6f;ph2-=2*M_PI*floorf(ph2/(2*M_PI)+.5f);
  float arm=expf(-ph*ph*1.5f),arm2=expf(-ph2*ph2*1.2f)*.42f*ss(.18f,.42f,r),dl=ph-.95f,dust=expf(-dl*dl*5.5f);
  float n=fbm(v(x*24+w1*6,y*24+w2*6,7),5),nn=fbm(v(x*70,y*70,3),3);float ed=ss(1.f,.55f,r+w2*.25f),disc=expf(-r*3.1f)*ed;
  float a=(arm+arm2)*ss(.10f,.26f,r);float clump=powf(cl((n-.30f)*2.3f,0,1.6f),1.6f);
  float ca=cosf(.6f),sa=sinf(.6f),bx=(x*ca+y*sa)/.24f,by=(-x*sa+y*ca)/.075f,bar=expf(-(bx*bx*bx*bx+by*by)*.9f);float bul=1.7f*expf(-r*r/.0045f)+.55f*expf(-r/.075f);
  V c=add(mul(v(1.f,.74f,.46f),bul*.62f+bar*.30f+disc*.24f*(.35f+1.2f*nn)),mul(v(.42f,.62f,1.15f),disc*a*(1.45f*clump+.10f)*2.9f));
  {float z=0;for(int l=0;l<2;l++){float g=l?230:90;int I=floorf(x*g),J=floorf(y*g);float hh=h01(I+999,J+999,l+5);if(hh<.30f*a*(l?1:.7f)){float dx=x*g-I-.5f,dy=y*g-J-.5f,e=expf(-(dx*dx+dy*dy)*9);z+=e*(l?.8f:1.3f)*disc*4;if(!l&&h01(I,J,77)<.5f)c=add(c,mul(v(1.3f,.32f,.50f),e*disc*3.4f));}}c=add(c,mul(v(.75f,.88f,1.25f),z));}
  float k=1.35f;o[0]=c.x*k;o[1]=c.y*k;o[2]=c.z*k;o[3]=cl(dust*ss(.05f,.16f,r)*ss(.92f,.35f,r)*(.35f+1.5f*ss(.35f,.62f,n))+.5f*ss(.50f,.72f,fbm(v(x*13+9,y*13,11),4))*ss(.95f,.3f,r)*ss(.06f,.2f,r),0,1.3f);}
 int n=256;for(int l=0;l<5;l++,n/=2){GN[l]=n;GS[l]=calloc(n*n,12);int s=GT/n;for(int j=0;j<GT;j++)for(int i=0;i<GT;i++){float*o=GX+(j*GT+i)*4,t=1-.55f*cl(o[3],0,1);float*g=GS[l]+((j/s)*n+i/s)*3;for(int c=0;c<3;c++)g[c]+=o[c]*t/(s*s);}}}
static inline void gx(float x,float y,float*o){float u=(x*.5f+.5f)*GT-.5f,w=(y*.5f+.5f)*GT-.5f;if(u<0||w<0||u>=GT-1||w>=GT-1){o[0]=o[1]=o[2]=o[3]=0;return;}int i=u,j=w;u-=i;w-=j;float*a=GX+(j*GT+i)*4;for(int c=0;c<4;c++)o[c]=L(L(a[c],a[c+4],u),L(a[c+GT*4],a[c+GT*4+4],u),w);}
// disco pequeno em perspectiva: centro (x,y), eixos na tela
static void spr(float x,float y,float r,V n,int tipo,float gir,V cor){ // r em pixels, n = normal na câmera (x dir, y cima, z frente)
 if(r<1.3f){ponto(x,y,.62f+.25f*r,mul(cor,.9f*cl(r,.25f,1.3f)));return;}int Q=(int)r+2;if(x<-Q||y<-Q||x>W+Q||y>H+Q||r>900)return;
 V a=norm(cross(n,fabsf(n.y)<.9f?v(0,1,0):v(1,0,0))),b=cross(n,a);float c0=cosf(gir),s0=sinf(gir);V a1=add(mul(a,c0),mul(b,s0)),b1=add(mul(b,c0),mul(a,-s0));float det=a1.x*b1.y-a1.y*b1.x;float mn=.16f;if(fabsf(det)<mn)det=det<0?-mn:mn;
 int l=0;while(l<4&&GN[l]>r*2.4f)l++;int N=GN[l];float*T=GS[l];
 for(int j=(int)fmaxf(y-Q,0);j<=(int)fminf(y+Q,H-1);j++)for(int i=(int)fmaxf(x-Q,0);i<=(int)fminf(x+Q,W-1);i++){float X=(i+.5f-x)/r,Y=-(j+.5f-y)/r;float*p=im+(j*W+i)*3;float rr=X*X+Y*Y;if(rr>1)continue;
  if(tipo){float e=(n.x*X+n.y*Y),el=rr+e*e*.9f,I=(1.1f*expf(-el*42)+.30f*expf(-sqrtf(el)*6.5f))*(1-rr);p[0]+=I*cor.x;p[1]+=I*cor.y*.80f;p[2]+=I*cor.z*.55f;continue;}
  float u=(X*b1.y-Y*b1.x)/det,w=(Y*a1.x-X*a1.y)/det;float bu=.55f*expf(-rr*75);u=(u*.5f+.5f)*N-.5f;w=(w*.5f+.5f)*N-.5f;if(u>=0&&w>=0&&u<N-1&&w<N-1){int k=u,m=w;u-=k;w-=m;float*t=T+(m*N+k)*3;for(int c=0;c<3;c++)p[c]+=(&cor.x)[c]*.62f*L(L(t[c],t[c+3],u),L(t[c+N*3],t[c+N*3+3],u),w);}
  p[0]+=bu*cor.x;p[1]+=bu*cor.y*.8f;p[2]+=bu*cor.z*.55f;}}
// galáxia grande, com espessura e poeira. centro c, base (e1,e2,n), raio r; fila = discos encostados no eixo x
static V galvol(V p,V d,V c,V e1,V e2,V n,float r,float jit,int fila,float*T){V o=mul(sub(p,c),1/r);V q=v(dot(o,e1),dot(o,e2),dot(o,n)),e=v(dot(d,e1),dot(d,e2),dot(d,n));V col=v(0,0,0);const float hz=.017f;float iz=fabsf(e.z)<1e-4f?1e4f:1/e.z,t0=(-hz-q.z)*iz,t1=(hz-q.z)*iz;if(t0>t1){float z=t0;t0=t1;t1=z;}if(t0<0)t0=0;float tm=(-q.z)*iz;
 // bojo (elipsoide de luz), de trás para a frente do disco
 V bj=v(0,0,0);{float k0=0,k1=0;if(fila){float X=q.x+e.x*fmaxf(tm,0);k0=floorf((X+1)*.5f)-1;k1=k0+2;}for(float k=k0;k<=k1;k++){V w=v(q.x-2*k,q.y,q.z*1.55f),g=v(e.x,e.y,e.z*1.55f);float gl=len(g);g=mul(g,1/gl);float b=-dot(w,g);if(b<=0)continue;float m=dot(w,w)-b*b;float I=1.15f*expf(-m/.0028f)+.26f*expf(-m/.014f)+.04f*expf(-m/.07f);bj=add(bj,mul(v(1.f,.72f,.42f),I/(fila?1+.012f*b*b:1)));}}
 if(t1>t0&&t1>0&&t0<60){int N=18;float st=(t1-t0)/N,pes=fminf(1/fmaxf(fabsf(e.z),.16f),6)/N;for(int i=0;i<N;i++){float t=t0+(i+jit)*st;V h=mad(q,e,t);if(fila)h.x-=2*floorf((h.x+1)*.5f);float r2=h.x*h.x+h.y*h.y;if(r2>1.03f)continue;float g[4];gx(h.x,h.y,g);float zd=h.z/.0060f,zp=h.z/.0040f,at=fila?1/(1+.010f*t*t):1;col=add(col,mul(v(g[0],g[1],g[2]),expf(-zd*zd*.5f)*pes*1.25f*at**T));*T*=expf(-g[3]*expf(-zp*zp*.5f)*pes*5.5f);if(t<tm+st&&t>=tm){col=add(col,mul(bj,.5f**T));}}}
 else col=add(col,mul(bj,.5f));
 return add(col,mul(bj,.35f));}
// ---------- teia: espalha 16 milhões de pontos em níveis de resolução
#define NL 6
static float*LB[16][NL];static float FOG0=.55f,FOG1=1.05f,CUT=0,EXPO=1,GB=1,PT=.05f;static float LX,LY,TE=0; // lente
typedef struct{unsigned id;float br;int tipo;}Gal;static Gal*GA;static int NGA;
static void galaxias(){GA=malloc(sizeof(Gal)*90000);Q4*S=SN+(size_t)(NSN-1)*NG3;for(int i=0;i<NG3&&NGA<90000;i++){float d=S[i].d*5e-4f,k=.040f*ss(1.4f,4.2f,d)+.0009f*ss(.3f,1.4f,d);if(h01(i,5,55)<k){float m=h01(i,6,56);GA[NGA++]=(Gal){i,.35f+1.8f*m*m*m*m+.5f*m,h01(i,7,57)<.15f+.5f*ss(3.5f,6,d)};}}}
static inline V corden(float d){ // log2 da densidade -> cor
 V a=v(.030f,.050f,.150f),b=v(.16f,.13f,.50f),c=v(.75f,.30f,.62f),e=v(1.6f,.95f,.48f),g=v(2.6f,2.0f,1.35f);if(d<1.2f)return mixv(a,b,ss(0,1.2f,d));if(d<2.8f)return mixv(b,c,ss(1.2f,2.8f,d));if(d<4.6f)return mixv(c,e,ss(2.8f,4.6f,d));return mixv(e,g,ss(4.6f,7,d));}
static inline float corte(V q){if(CUT<=0)return 1;float s=dot(q,F);return ss(CUT*1.25f,CUT*.75f,fabsf(s));} // fatia em volta do centro
static void replicas(int*n,int (*I)[3],float zm){*n=0;for(int a=-3;a<=3;a++)for(int b=-3;b<=3;b++)for(int c=-3;c<=3;c++){V q=sub(v(a,b,c),P);float z=dot(q,F),x=dot(q,R),y=dot(q,U),r=.95f;if(z<-r||z-r>zm)continue;float tx=px*W*.5f,ty=px*H*.5f;if(fabsf(x)-tx*fmaxf(z,0)>r*sqrtf(1+tx*tx)||fabsf(y)-ty*fmaxf(z,0)>r*sqrtf(1+ty*ty))continue;if(CUT>0&&fabsf(dot(v(a,b,c),F))>.9f+CUT)continue;if(*n<200){I[*n][0]=a;I[*n][1]=b;I[*n][2]=c;(*n)++;}}}
static void teia(float a,int gals,float gsz){momento(a);int n,I[200][3];replicas(&n,I,FOG1);int nt=omp_get_max_threads();if(nt>16)nt=16;omp_set_num_threads(nt);
 for(int t=0;t<nt;t++)for(int l=0;l<NL;l++){size_t s=(size_t)(W>>l)*(H>>l)*3+64;if(!LB[t][l])LB[t][l]=malloc(s*4);memset(LB[t][l],0,s*4);}
 float tx=px*W*.5f,ty=px*H*.5f;const float m0=EXPO*5.0e-8f/(px*px);
 #pragma omp parallel for schedule(dynamic,2) collapse(2)
 for(int rp=0;rp<n;rp++)for(int k=0;k<NG;k++){float**B=LB[omp_get_thread_num()];V sh=v(I[rp][0]-.5f-P.x,I[rp][1]-.5f-P.y,I[rp][2]-.5f-P.z);
  for(int j=0;j<NG;j++)for(int i=0;i<NG;i++){int o=(k*NG+j)*NG+i;float*c0=CP+o*4;V q=v((i+.5f)/NG+c0[0]+sh.x,(j+.5f)/NG+c0[1]+sh.y,(k+.5f)/NG+c0[2]+sh.z);float z=dot(q,F);if(z<-.03f||z>FOG1)continue;float x=dot(q,R),y=dot(q,U),mg=.035f+(TE>0?z*.25f:0);if(fabsf(x)>tx*fabsf(z)+mg||fabsf(y)>ty*fabsf(z)+mg)continue;
   int i1=(i+1)&(NG-1),j1=(j+1)&(NG-1),k1=(k+1)&(NG-1);float*C[8]={c0,CP+((k*NG+j)*NG+i1)*4,CP+((k*NG+j1)*NG+i)*4,CP+((k*NG+j1)*NG+i1)*4,CP+((k1*NG+j)*NG+i)*4,CP+((k1*NG+j)*NG+i1)*4,CP+((k1*NG+j1)*NG+i)*4,CP+((k1*NG+j1)*NG+i1)*4};
   int sp=z>.75f?1:z<.16f?3:2;float is=1.f/sp;
   for(int s=0;s<sp*sp*sp;s++){float u=((s%sp)+.5f)*is,w=((s/sp%sp)+.5f)*is,h=((s/sp/sp)+.5f)*is;{unsigned hh=hs(o,s,77);u+=((hh&1023)/1023.f-.5f)*is;w+=((hh>>10&1023)/1023.f-.5f)*is;h+=((hh>>20&1023)/1023.f-.5f)*is;}float g[4]={0,0,0,0};for(int e=0;e<8;e++){float t=(e&1?u:1-u)*(e&2?w:1-w)*(e&4?h:1-h);for(int c=0;c<4;c++)g[c]+=C[e][c]*t;}
    V r=v((i+u)/NG+g[0]+sh.x,(j+w)/NG+g[1]+sh.y,(k+h)/NG+g[2]+sh.z);float zz=dot(r,F);if(zz<.006f||zz>FOG1)continue;float X=dot(r,R)/zz,Y=dot(r,U)/zz,wt=m0/(zz*zz)*is*is*is*(1-ss(FOG0,FOG1,zz))*ss(PT*.2f,PT,zz);
    if(CUT>0)wt*=corte(v(r.x+P.x,r.y+P.y,r.z+P.z));if(wt<=0)continue;
    int im2=1;float X2=0,Y2=0,w2=0;if(TE>0&&zz>.12f){float bx=X-LX,by=Y-LY,b=sqrtf(bx*bx+by*by)+1e-6f,s4=sqrtf(b*b+4*TE*TE),t1=(b+s4)*.5f,t2=(s4-b)*.5f,u4=powf(t1/TE,4),mu=u4/(u4-1+1e-3f),mu2=mu-1;X=LX+bx/b*t1;Y=LY+by/b*t1;if(t2>TE*.42f){X2=LX-bx/b*t2;Y2=LY-by/b*t2;w2=wt*fminf(mu2,5);im2=2;}wt*=fminf(mu,5);}
    float d=g[3];float esp=powf(2,-d/3.f);V cr=corden(d);float sz=1.25f*esp*(1+.9f*ss(1.1f,.3f,d))*is/NG/(zz*px);
    for(int q2=0;q2<im2;q2++){if(q2){X=X2;Y=Y2;wt=w2;}float fx=W*.5f+X/px,fy=H*.5f-Y/px;int l=0;float z2=sz;while(z2>1.5f&&l<NL-1){z2*=.5f;l++;}int LW=W>>l,LH=H>>l;float f=1.f/(1<<l);fx=fx*f-.5f;fy=fy*f-.5f;int a0=floorf(fx),b0=floorf(fy);if(a0<0||b0<0||a0>=LW-1||b0>=LH-1)continue;fx-=a0;fy-=b0;float ww=wt*f*f;if(z2>1.5f){ww*=1;}
     float*o3=B[l]+(b0*LW+a0)*3;float w00=(1-fx)*(1-fy)*ww,w10=fx*(1-fy)*ww,w01=(1-fx)*fy*ww,w11=fx*fy*ww;o3[0]+=w00*cr.x;o3[1]+=w00*cr.y;o3[2]+=w00*cr.z;o3[3]+=w10*cr.x;o3[4]+=w10*cr.y;o3[5]+=w10*cr.z;o3+=LW*3;o3[0]+=w01*cr.x;o3[1]+=w01*cr.y;o3[2]+=w01*cr.z;o3[3]+=w11*cr.x;o3[4]+=w11*cr.y;o3[5]+=w11*cr.z;}}}}
 for(int l=NL-1;l>=0;l--){int LW=W>>l,LH=H>>l;float*D=LB[0][l];
  #pragma omp parallel for
  for(int y=0;y<LH;y++){for(int t=1;t<nt;t++){float*S=LB[t][l]+y*LW*3,*d=D+y*LW*3;for(int x=0;x<LW*3;x++)d[x]+=S[x];}
   if(l<NL-1){int w2=W>>(l+1),h2=H>>(l+1);float*S=LB[0][l+1];float gy=cl((y+.5f)*.5f-.5f,0,h2-1.001f);int j=gy;gy-=j;for(int x=0;x<LW;x++){float g=cl((x+.5f)*.5f-.5f,0,w2-1.001f);int i=g;g-=i;for(int c=0;c<3;c++)D[(y*LW+x)*3+c]+=L(L(S[(j*w2+i)*3+c],S[(j*w2+i+1)*3+c],g),L(S[((j+1)*w2+i)*3+c],S[((j+1)*w2+i+1)*3+c],g),gy);}}}}
 // brilho comprimido: fios visíveis sem estourar os nós
 #pragma omp parallel for
 for(int i=0;i<W*H;i++){float*s=LB[0][0]+i*3,y=.3f*s[0]+.6f*s[1]+.1f*s[2],k=y>1e-9f?powf(y,.72f)/y/(1+.10f*powf(y,.72f)):0;for(int c=0;c<3;c++)im[i*3+c]+=s[c]*k;}
 if(gals)for(int rp=0;rp<n;rp++)for(int g=0;g<NGA;g++){Gal*G=GA+g;int o=G->id;float*c=CP+o*4;V q=v((o%NG+.5f)/NG+c[0]+I[rp][0]-.5f,(o/NG%NG+.5f)/NG+c[1]+I[rp][1]-.5f,(o/NG/NG+.5f)/NG+c[2]+I[rp][2]-.5f);V r=sub(q,P);float z=dot(r,F);if(z<.012f||z>FOG1)continue;float X=dot(r,R)/z,Y=dot(r,U)/z;if(fabsf(X)>tx*1.2f+.02f||fabsf(Y)>ty*1.2f+.02f)continue;float br=G->br,I0=(1-ss(FOG0,FOG1,z))*corte(q)*ss(PT*.24f,PT,z);if(I0<=0)continue;
   if(TE>0&&z>.12f){float bx=X-LX,by=Y-LY,b=sqrtf(bx*bx+by*by)+1e-6f,t=(b+sqrtf(b*b+4*TE*TE))*.5f;X=LX+bx/b*t;Y=LY+by/b*t;}
   float jv=ss(.30f,.62f,a),wd=1-ss(.26f,.48f,a);if(wd>.01f){float zz=cl(.0008f/(z*px),.55f,2.2f);ponto(W*.5f+X/px,H*.5f-Y/px,zz*fmaxf(W/1080.f,.6f),mul(v(1.1f,.80f,.60f),wd*I0*(.16f+.30f*ss(.05f,.3f,a))*cl(.25f/z,.3f,1.6f)));}if(wd>.99f)continue;I0*=1-wd;float rp2=(.25f+.75f*jv)*gsz*.0030f*(.5f+.6f*br)/(z*px);V nn=norm(v(h01(o,1,9)-.5f,h01(o,2,9)-.5f,h01(o,3,9)-.5f)),nc=v(dot(nn,R),dot(nn,U),dot(nn,F));V cr=G->tipo?v(1.25f,1.0f,.80f):h01(o,8,9)<.5f?v(.85f,.95f,1.25f):v(1.05f,1,1);float far=cl(.22f/z,.18f,1.5f);
   spr(W*.5f+X/px,H*.5f-Y/px,rp2,nc,G->tipo,h01(o,4,9)*6.28f,mul(cr,GB*I0*br*(rp2<1.3f?.85f*far+.09f:.90f)));}}
// ---------- mapa 3D em fatia (levantamento de 1981): Terra na ponta, vazio no meio
static void mapa(){momento(1);
 #pragma omp parallel for
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){float u=(x-W*.5f)/W,w=(y-H*.52f)/H,g=expf(-(u*u*2.2f+w*w*5));float*z=im+(y*W+x)*3;z[0]+=.004f+.010f*g;z[1]+=.009f+.030f*g;z[2]+=.022f+.062f*g;}
V S=v(0,-.78f,0);float vr=F_;static float seno=0;(void)seno;
 for(int k=1;k<=5;k++){float r=k*.222f;if(r>vr*1.02f)continue;V l=v(0,0,0);for(int i=0;i<=40;i++){float t=(-34+68*i/40.f)*M_PI/180;V q=v(S.x+r*sinf(t),S.y+r*cosf(t),-.035f);if(i)linha3(l,q,.9f*W/1080,mul(v(.10f,.32f,.55f),.75f));l=q;}}
 for(int i=0;i<=4;i++){float t=(-34+17*i)*M_PI/180,r=fminf(1.11f,vr);linha3(v(S.x,S.y,-.035f),v(S.x+r*sinf(t),S.y+r*cosf(t),-.035f),.8f*W/1080,mul(v(.08f,.28f,.50f),.6f));}
 for(int rp=0;rp<9;rp++)for(int g=0;g<NGA*3;g++){int o=GA[g%NGA].id,cp_=g/NGA;float*c=CP+o*4;V q=v((o%NG+.5f)/NG+c[0]+rp%3-1.5f,(o/NG%NG+.5f)/NG+c[1]+rp/3-1.5f,(o/NG/NG+.5f)/NG+c[2]-.5f);if(fabsf(q.z)>.045f)continue;if(cp_)q=add(q,v(.075f*(h01(o,cp_,61)-.5f),.075f*(h01(o,cp_,62)-.5f),.02f*(h01(o,cp_,63)-.5f)));o+=cp_*7919;V e=sub(q,S);float r=hypotf(e.x,e.y),t=atan2f(e.x,e.y);if(fabsf(t)>.593f||r>vr||r<.02f||r>1.11f)continue;if(rp%3==1&&rp/3==1){}
  float x,y,z;if(!proj(q,&x,&y,&z))continue;float nw=expf(-(vr-r)*16),K=W/1080.f;V cor=mixv(v(.35f,.85f,1.3f),v(1.35f,.80f,.35f),ss(.25f,1.05f,r));float sz=cl(.0021f/(z*px),1.0f,3.4f)*(1+nw*.8f);ponto(x,y,sz*fmaxf(K,.6f),mul(cor,.62f+2.0f*nw));if(nw>.5f&&h01(o,3,3)<.015f)linha3(mixv(S,q,.35f),q,.7f*K,mul(cor,.30f*nw));}
 {float x,y;if(proj(S,&x,&y,0)){ponto(x,y,7.f*W/1080,v(.7f,1.3f,2.0f));ponto(x,y,18.f*W/1080,v(.10f,.25f,.45f));}}}
static void aneis(V c,float r,float I,V cor){ // círculo tracejado de frente para a câmera
 for(int i=0;i<120;i++){if((i/2)&1)continue;float a=(i+TS*2)*2*M_PI/120,b=(i+1+TS*2)*2*M_PI/120;linha3(add(c,add(mul(R,r*cosf(a)),mul(U,r*sinf(a)))),add(c,add(mul(R,r*cosf(b)),mul(U,r*sinf(b)))),1.5f*W/1080,mul(cor,I));}}
// ---------- 2000 galáxias que se apagam até 60
static void contagem(){for(int i=0;i<2000;i++){V q;int fica=i<60;if(fica){float t=(h01(i,1,71)-.5f)*1.8f,r=.20f*sqrtf(h01(i,2,71)),a=6.283f*h01(i,3,71);q=v(t,r*cosf(a)+.10f*sinf(t*3),r*sinf(a));}else{float z=2*h01(i,1,72)-1,a=6.283f*h01(i,2,72),r=cbrtf(h01(i,3,72)),s=sqrtf(1-z*z);q=v(r*s*cosf(a),r*s*sinf(a),r*z);}
  float x,y,z;if(!proj(q,&x,&y,&z)||z<.15f)continue;float I=1,tt=F_+.10f*(q.x+1);(void)tt;if(!fica){float ap=.10f+.80f*h01(i,4,72);float u=(F_-ap)/.07f;I=u<0?1:u<1?(1-u)*(1+2.5f*expf(-u*9)):0;}else I=1+.9f*ss(.75f,1,F_);if(I<=.01f)continue;V n=norm(v(h01(i,5,73)-.5f,h01(i,6,73)-.5f,h01(i,7,73)-.5f));n=v(dot(n,R),dot(n,U),dot(n,F));int tp=h01(i,8,73)<.3f;float r=.042f*(.6f+.8f*h01(i,9,73))/(z*px)*(fica?1.25f:1);spr(x,y,r,n,tp,6.28f*h01(i,3,74)+TS*.15f,mul(tp?v(1.3f,1.0f,.75f):h01(i,2,74)<.5f?v(.8f,.95f,1.3f):v(1.1f,1,.95f),I*cl(2.6f/z,.3f,1.5f)));}
 for(int k=0;k<3;k++)for(int i=0;i<90;i++){float a=i*2*M_PI/90,b=(i+1)*2*M_PI/90;V p=k==0?v(cosf(a),sinf(a),0):k==1?v(cosf(a),0,sinf(a)):v(0,cosf(a),sinf(a)),q=k==0?v(cosf(b),sinf(b),0):k==1?v(cosf(b),0,sinf(b)):v(0,cosf(b),sinf(b));linha3(mul(p,1.06f),mul(q,1.06f),.9f*W/1080,v(.05f,.14f,.24f));}}
// ---------- prédio de 33 apartamentos
static V predio(V p,V d){ // frente em z=0, x -4.5..4.5, y 0..33, fundo z=9 (câmera em z<0)
 V sky=mixv(v(.060f,.050f,.075f),v(.006f,.010f,.030f),ss(-.05f,.5f,d.y));V c=add(sky,mul(stars(d,1),ss(.05f,.4f,d.y)*.8f));
 {float a=atan2f(d.x,d.z),e=d.y;for(int l=0;l<2;l++){float s=l?16:9,bh=.05f+.13f*h01((int)floorf(a*s+90),l,3)*(l?.7f:1);if(e<bh&&e>-.5f){c=mul(v(.020f,.022f,.036f),l?.6f:1.f);float u=a*s*7,w=e*(l?170:110);int i=floorf(u),j=floorf(w);u-=i;w-=j;if(h01(i,j,l+31)<.30f&&u>.2f&&u<.8f&&w>.25f&&w<.75f)c=mul(h01(i,j,l+41)<.7f?v(1.f,.62f,.28f):v(.6f,.75f,1.f),.20f+.3f*h01(i,j,51));}}}
 float t=1e9;int f=0;if(d.z>0){float s=-p.z/d.z;V q=mad(p,d,s);if(fabsf(q.x)<4.6f&&q.y>-1&&q.y<34.2f){t=s;f=1;}}
 if(!f&&fabsf(d.x)>1e-4f){float s=((d.x>0?-4.6f:4.6f)-p.x)/d.x;V q=mad(p,d,s);if(s>0&&q.z>0&&q.z<9&&q.y>-1&&q.y<34.2f){t=s;f=2;}}
 if(d.y<0){float s=(-1-p.y)/d.y;if(s>0&&s<t){V q=mad(p,d,s);float n=fbm(mul(q,.8f),4);c=mul(v(.030f,.030f,.040f),.4f+n);float w=fbm(v(q.x*.25f,3,q.z*.25f),3);c=add(c,mul(v(.55f,.33f,.13f),.16f*ss(.45f,.7f,w)*expf(-fabsf(q.z+4)*.12f)));return c;}}
 if(!f)return c;V q=mad(p,d,t);if(f==2){float n=fbm(mul(q,1.3f),3);c=mul(v(.030f,.034f,.052f),.6f+.6f*n);float w=q.y/3-floorf(q.y/3);if(w<.05f)c=mul(c,1.7f);return c;}
 float n=fbm(mul(q,2.1f),4);V par=mul(v(.075f,.080f,.115f),.65f+.7f*n);float yy=q.y/3,xx=(q.x+4.5f)/3;int j=floorf(yy),i=floorf(xx);yy-=j;xx-=i;if(j<0||j>10||i<0||i>2)return par;if(yy<.045f)return mul(par,1.9f);
 float mxv=.13f;if(xx<mxv||xx>1-mxv||yy<.20f||yy>.88f){int id=j*3+i;(void)id;float g=0;if(yy<.20f&&yy>.14f)return mul(par,1.6f);return mul(par,1+g);}
 int id=j*3+i;int fic=id==19;float off=.10f+.72f*h01(id,3,8),li=fic?1:1-ss(off,off+.02f,F_);if(!fic&&h01(id,3,9)<.4f&&F_>off&&F_<off+.03f)li=fmodf(F_*900,2)>1?.7f:.1f;
 float fr=fabsf(xx-.5f)<.012f||fabsf(yy-.62f)<.010f||xx<mxv+.018f||xx>1-mxv-.018f||yy<.22f||yy>.863f;if(fr)return mul(v(.10f,.10f,.12f),.6f+li*.5f);
 // quarto por dentro (caixa 3 x 3 x 3.4)
 V o=v(q.x-(-4.5f+i*3),q.y-j*3,0);float tx=(d.x>0?3-o.x:-o.x)/(fabsf(d.x)<1e-5f?1e-5f:d.x),ty=(d.y>0?2.85f-o.y:-o.y+.1f)/(fabsf(d.y)<1e-5f?1e-5f:d.y),tz=3.4f/d.z;float s=fminf(tz,fminf(fabsf(tx),fabsf(ty)));V h=mad(o,d,s);float h1=h01(id,1,5);V tin=h1<.6f?v(1.f,.66f,.34f):h1<.8f?v(1.f,.80f,.55f):v(.70f,.85f,1.0f);
 V al=s==tz?v(.8f,.72f,.62f):s==fabsf(ty)?(d.y>0?v(.9f,.9f,.9f):v(.35f,.22f,.13f)):v(.62f,.55f,.48f);V lp=v(1.5f,2.45f,1.7f);V dl=sub(lp,h);float D2=dot(dl,dl);V in=mul(had(al,tin),1.9f/(D2+.7f)+.16f);{V e=sub(lp,o);float b=dot(e,d),q2=dot(e,e)-b*b;in=add(in,mul(tin,b<s?3.0f*expf(-q2*30)+.25f*expf(-q2*3):0));}
 if(s==tz){float a=(h.x-.5f-1.3f*h01(id,2,5))/.42f,b=(h.y-1.55f)/.32f;if(fabsf(a)<1&&fabsf(b)<1)in=mul(mixv(v(.5f,.2f,.15f),v(.15f,.3f,.45f),h01(id,4,5)),.7f);if(h.y<.85f&&h.x>.6f&&h.x<2.2f)in=mul(v(.24f,.12f,.08f),1.1f);}
 {float cu=ss(.02f,.0f,fabsf(xx-(.13f+.13f))-.09f*h01(id,6,5)-.01f)+ss(.02f,.0f,fabsf(xx-.86f)-.07f*h01(id,7,5)-.01f);if(cu>0)in=mixv(in,mul(tin,.34f+.12f*sinf(xx*190)),cl(cu,0,1)*.9f);}
 if(fic){float z0=1.1f/d.z;V g=mad(o,d,z0);float sw=.03f*sinf(TS*1.3f);float hx=g.x-1.35f-sw,hd=hypotf(hx,(g.y-1.78f)*.88f)-.17f,bd=fmaxf(fabsf(hx)-.30f*ss(1.62f,1.40f,g.y)-.03f,g.y-1.60f),nk=fmaxf(fabsf(hx)-.07f,fabsf(g.y-1.58f)-.09f);float sd=fminf(hd,fminf(bd,nk));in=mul(in,1-.96f*ss(.015f,-.015f,sd));}
 V dark=add(v(.012f,.016f,.030f),mul(v(.05f,.06f,.09f),.35f*powf(cl(.5f+.5f*sinf(q.x*.7f+q.y*.45f),0,1),6)));return mixv(dark,mul(in,fic?1.25f+.35f*ss(.8f,1,F_):1.0f),li);}
// ---------- paisagens: D_ = 0 constelação, 1 dinossauros ao entardecer, 2 Via Láctea no lago, 3 observatório
static int VAR;static V SOL;
static V norte(float az,float al){return v(sinf(az)*cosf(al),sinf(al),cosf(az)*cosf(al));}
// Boieiro visto do Brasil, olhando para o norte: Arcturo em cima, a "pipa" para baixo (ascensão reta e declinação reais)
static const float BO[8][3]={{213.92f,19.18f,3.2f},{221.25f,27.07f,1.5f},{228.88f,33.31f,1.1f},{225.49f,40.39f,1.1f},{218.02f,38.31f,1.3f},{217.96f,30.37f,1.1f},{208.67f,18.40f,1.4f},{220.29f,13.73f,1.1f}};
static const int BL[9][2]={{0,1},{1,2},{2,3},{3,4},{4,5},{5,0},{0,6},{0,7},{0,0}};
static V boo(int i){float ra=(BO[i][0]-219.f)*M_PI/180,de=(28.5f-BO[i][1])*M_PI/180;return norte(ra*cosf(de)*.80f,.50f+de*.88f);}
static V banda(V d){V n=norm(v(.80f,.42f,-.38f));float s=dot(d,n);V a=norm(cross(n,v(0,1,0))),b=cross(n,a);float l=atan2f(dot(d,a),dot(d,b));V q=v(cosf(l)*2.2f+5,sinf(l)*2.2f+5,s*5);float w1=fbm(mul(q,2.1f),5),w2=fbm(v(q.x*5,q.y*5,q.z*4+3),5);float c0=cosf(l-1.9f),wd=.13f+.09f*ss(.2f,1,c0);float e=expf(-s*s/(2*wd*wd)),dk=ss(.42f,.66f,w1*.55f+w2*.45f+.10f*expf(-s*s/.003f))*expf(-s*s/(wd*wd*.55f));
 V c=mul(mixv(v(.13f,.16f,.28f),v(.44f,.36f,.31f),ss(.3f,1,c0)),e*(.35f+.75f*w2)*(.65f+.9f*ss(-.2f,1,c0)));c=mul(c,1-.88f*dk);{V g=v(l*330,s*330,1);int i=floorf(g.x),j=floorf(g.y);if(h01(i,j,4)<.55f*e*(1-dk)){float x=g.x-i-.3f-.4f*h01(i,j,6),y=g.y-j-.3f-.4f*h01(i,j,7),m=h01(i,j,5);c=add(c,mul(v(.8f,.85f,1.f),1.5f*expf(-(x*x+y*y)*8)*m*m*m*m));}}return c;}
static V ceu(V d,int est){float up=d.y;V c;if(VAR==1){c=mixv(v(.62f,.20f,.055f),v(.13f,.050f,.11f),ss(-.02f,.30f,up));c=mixv(c,v(.018f,.022f,.075f),ss(.18f,.85f,up));float s=cl(dot(d,SOL),0,1);c=add(c,mul(v(1.6f,.62f,.16f),.22f*powf(s,12)));c=add(c,mul(v(2.5f,1.5f,.7f),1.8f*powf(s,900)));float n=fbm(v(d.x*3/(up+.18f)+TS*.02f,1/(up+.18f)*2.4f,3),5);float k=ss(.50f,.74f,n)*ss(.0f,.10f,up)*ss(.75f,.2f,up);c=mixv(c,add(mul(v(.95f,.28f,.11f),.22f+.8f*powf(s,3)),v(.05f,.02f,.05f)),k*.75f);if(est)c=add(c,mul(stars(d,1),ss(.18f,.6f,up)*.8f));return c;}
 V z=VAR==0?v(.005f,.010f,.034f):VAR==3?v(.008f,.013f,.040f):v(.006f,.009f,.026f),h=VAR==0?v(.060f,.095f,.17f):VAR==3?v(.13f,.10f,.13f):v(.085f,.11f,.13f);c=mixv(h,z,ss(-.02f,.42f,up));
 if(VAR==2)c=add(c,mul(banda(d),.44f*ss(-.02f,.20f,up)));if(VAR==3)c=add(c,mul(banda(norm(v(d.x,d.y*.9f,d.z+.35f))),.17f*ss(.02f,.3f,up)));
 if(est){float g=TS*(VAR==3?.020f:0);V q=v(d.x*cosf(g)-d.y*sinf(g),d.x*sinf(g)+d.y*cosf(g),d.z);c=add(c,mul(stars(q,VAR==0?.42f:1),ss(-.01f,.16f,up)));}
 return c;}
static float serra(float x,float z,int o){float s=0,a=1,f=.021f,xx=x+31.7f*VAR,zz=z+11.3f*VAR;for(int i=0;i<o;i++){float n=noise(v(xx*f+i*13.1f,i*3.7f,zz*f+i*7.7f));n=1-fabsf(2*n-1);s+=a*n*n*(i?1:1);a*=.46f;f*=2.07f;}return s;}
static float alt_(float x,float z,int o){float d=ss(VAR==1?46:VAR==0?16:VAR==2?55:30,VAR==0?120:150,z),e=serra(x,z,o);float h=(VAR==1||VAR==2?-1.75f:-1.2f)+d*(VAR==0?26:VAR==1?15:VAR==2?20:9)*(e-.35f)+ss(38,9,fabsf(x)<1e9?z:z)*0;
 if(VAR==0){h=mx(h,-.3f+2.6f*(e-.30f),1-d);} // colinas perto da câmera
 if(VAR==3){float r=hypotf(x-1.0f,z-27);h=fmaxf(h,3.6f*expf(-r*r/190)+.8f*(e-.6f)*ss(4,14,r)-.35f);}
 if(VAR==1||VAR==2){float b=ss(9,26,fabsf(x+2)-z*.16f)*ss(70,20,z);h=fmaxf(h,-1.75f+b*(2.9f*e));}
 return h;}
static float smin(float a,float b,float k){float h=cl(.5f+.5f*(b-a)/k,0,1);return mx(b,a,h)-k*h*(1-h);}
static float cone(V p,V a,V b,float r0,float r1){V q=sub(p,a),e=sub(b,a);float h=cl(dot(q,e)/dot(e,e),0,1);return len(mad(q,e,-h))-mx(r0,r1,h);}
// pescoçudo genérico: x para a frente, altura ~7
static float dino(V p,float f){float s=sinf(f),c2=sinf(f*.5f);float b=cone(p,v(-1.5f,3.0f,0),v(1.3f,3.25f,0),1.02f,.95f);b=smin(b,cone(p,v(1.3f,3.4f,0),v(3.2f,5.2f+.05f*c2,0),.72f,.42f),.6f);b=smin(b,cone(p,v(3.2f,5.2f+.05f*c2,0),v(4.5f,7.4f+.10f*c2,.1f*s),.42f,.27f),.3f);b=smin(b,cone(p,v(4.5f,7.45f+.10f*c2,.1f*s),v(5.35f,7.30f+.12f*c2,.12f*s),.27f,.15f),.12f);
 b=smin(b,cone(p,v(-1.9f,3.1f,0),v(-4.2f,2.5f,.25f*c2),.80f,.34f),.5f);b=smin(b,cone(p,v(-4.2f,2.5f,.25f*c2),v(-7.4f,2.2f+.15f*c2,.9f*c2),.34f,.05f),.2f);
 for(int i=0;i<4;i++){float ph=f+(i==0?0:i==1?M_PI:i==2?M_PI*.5f:M_PI*1.5f),sw=.42f*sinf(ph),lf=.30f*fmaxf(cosf(ph),0),x=i<2?1.15f:-1.45f,z=(i&1)?.55f:-.55f;V k=v(x+sw*.5f+(i<2?.05f:.12f),1.55f+lf,z),g=v(x+sw,.12f+lf,z);b=smin(b,cone(p,v(x,2.9f,z*.9f),k,.55f,.36f),.35f);b=smin(b,cone(p,k,g,.34f,.29f),.12f);}
 return b;}
static const float DN[3][4]={{-6.5f,33,1.0f,0},{5.2f,43,1.12f,1.7f},{-1.2f,29.5f,.42f,.9f}};
static float dinos(V p,int*q){float m=1e9;for(int i=0;i<3;i++){V r=v((p.x-DN[i][0]-TS*.62f)/DN[i][2],(p.y+1.32f)/DN[i][2],(p.z-DN[i][1])/DN[i][2]);float b=len(v(r.x*.75f,r.y-3.6f,r.z))-5.6f;float d=b>1.2f?b:dino(r,TS*(i==2?3.0f:1.9f)+DN[i][3]);d*=DN[i][2];if(d<m){m=d;if(q)*q=i;}}return m;}
// cúpula: abertura F_ 0..1
static const V DC={1.0f,3.0f,27};
static float cupula(V p,int*mt){V q=sub(p,DC);float g=.35f-.10f*TS;float x=q.x*cosf(g)-q.z*sinf(g),z=q.x*sinf(g)+q.z*cosf(g);q.x=x;q.z=z; // gira devagar
 float r=hypotf(q.x,q.z);float w=fmaxf(fabsf(r-3.9f)-.12f,fmaxf(q.y-1.9f,-q.y-1));*mt=0;V h=v(q.x,q.y-2.0f,q.z);float R0=len(h);float s=fmaxf(fabsf(R0-4.05f)-.08f,-h.y-.12f);float ab=.10f+.95f*F_;float cut=fmaxf(fabsf(q.x)-ab,fmaxf(-(h.y-.35f),q.z-.6f));s=fmaxf(s,-cut);
 float m=w;if(s<m){m=s;*mt=1;}{float b=fmaxf(fabsf(r-4.15f)-.10f,fabsf(q.y-1.95f)-.13f);if(b<m){m=b;*mt=0;}}
 V a=v(0,1.2f,.8f),dr=norm(v(0,.72f,-.69f));float tl=cone(q,mad(a,dr,-.9f),mad(a,dr,3.6f),.62f,.62f);if(tl<m){m=tl;*mt=2;}{float t2=cone(q,mad(a,dr,3.6f),mad(a,dr,3.75f),.72f,.72f);if(t2<m){m=t2;*mt=2;}}return m;}
static V cena_(V p,V d,int refl,float*td){ // terreno + objetos; devolve cor
 float t=refl?.02f:.6f,tm=VAR==3?160:330;int hit=0;float to=1e9;int mo=0;V c;
 float te=1e9;{float u=t;for(int i=0;i<150&&u<tm;i++){V q=mad(p,d,u);if(q.y>24&&d.y>0)break;float h=q.y-alt_(q.x,q.z,u<40?6:5);if(h<.0025f*u){te=u;break;}u+=fmaxf(h*.55f,.012f*u+.01f);}}
 if(VAR==1){float bt=dot(sub(v(0,3,36),p),d);V cc=mad(p,d,bt);(void)cc;float u=20;for(int i=0;i<90&&u<62;i++){V q=mad(p,d,u);if(q.y>11&&d.y>0)break;int k;float h=dinos(q,&k);if(h<.012f){to=u;mo=k;hit=1;break;}u+=h*.85f;}}
 if(VAR==3){float u=raioesf(p,d,v(DC.x,DC.y+1.8f,DC.z),6.2f,0);if(u>0){float e=u+13;for(int i=0;i<130&&u<e;i++){V q=mad(p,d,u);int k;float h=cupula(q,&k);if(h<.004f){to=u;mo=k;hit=2;break;}u+=h*.8f;}}}
 *td=fminf(te,to);if(te>=tm&&!hit){*td=1e9;return ceu(d,1);}
 V hz=ceu(norm(v(d.x,.015f,d.z)),0);
 if(to<te){V q=mad(p,d,to);int k;float e=.01f;V n;if(hit==1){float a=dinos(q,&k);n=norm(v(dinos(add(q,v(e,0,0)),&k)-a,dinos(add(q,v(0,e,0)),&k)-a,dinos(add(q,v(0,0,e)),&k)-a));float w=fbm(mul(q,3.2f),4);float l=cl(dot(n,SOL),0,1),rim=powf(1-cl(-dot(n,d),0,1),2.6f);V alb=v(.20f,.13f,.095f);c=add(mul(alb,.10f+.22f*w+.18f*cl(n.y*.5f+.5f,0,1)),mul(v(1.5f,.60f,.20f),(l*.38f+rim*.42f*ss(-.3f,.4f,dot(n,v(SOL.x,.2f,SOL.z))))));c=mul(c,.75f+.5f*w);return mixv(c,hz,.75f*(1-expf(-to*.0035f)));}
  float a=cupula(q,&k);n=norm(v(cupula(add(q,v(e,0,0)),&k)-a,cupula(add(q,v(0,e,0)),&k)-a,cupula(add(q,v(0,0,e)),&k)-a));V l=norm(v(-.6f,.55f,-.5f));V al=mo==1?v(.62f,.66f,.75f):mo==2?v(.30f,.31f,.34f):v(.52f,.50f,.50f);V rq=sub(q,DC);float R0=len(v(rq.x,rq.y-2,rq.z)),rr=hypotf(rq.x,rq.z);int den=mo==1?R0<4.04f:mo==0?rr<3.88f:0;if(mo==1&&!den){float an=atan2f(rq.z,rq.x)*9;al=mul(al,1-.25f*ss(.44f,.5f,fabsf(an-floorf(an)-.5f)));}
  c=mul(al,.050f+.24f*cl(dot(n,l),0,1)+.06f*cl(n.y,0,1));if(den)c=mul(v(1.6f,.52f,.20f),.55f*(.6f+.4f*n.y)+.3f);else if(mo==2){float in=expf(-fmaxf(rq.y-2.2f,0)*.8f);c=add(c,mul(v(1.2f,.42f,.16f),.42f*in));}
  if(mo==0&&!den&&fabsf(rq.x+1.2f)<.55f&&rq.y<.95f&&rq.z<0)c=v(1.3f,.70f,.28f);
  return c;}
 V q=mad(p,d,te);float e=.02f*te*.15f+.02f;float a=alt_(q.x,q.z,7);V n=norm(v(a-alt_(q.x+e,q.z,7),e,a-alt_(q.x,q.z+e,7)));float g=fbm(v(q.x*1.7f,q.y,q.z*1.7f),4);V l=VAR==1?SOL:norm(v(-.55f,.62f,-.35f));float li=cl(dot(n,l),0,1);
 V al=VAR==1?v(.17f,.10f,.07f):v(.030f,.040f,.052f);c=mul(al,(.12f+.50f*g)*(.35f+.5f*n.y));c=add(c,mul(VAR==1?v(.95f,.38f,.13f):v(.042f,.056f,.085f),li*(.4f+.6f*g)*(VAR==1?.55f:.75f)));
 if(VAR==3){V r=sub(q,DC);c=add(c,mul(v(.9f,.42f,.15f),.55f*expf(-(r.x*r.x+(r.z+5)*(r.z+5))*.05f)*(.4f+g)));}
 return mixv(c,hz,1-expf(-te*(VAR==1?.0075f:VAR==0?.0036f:.0050f)));}
static V paisagem(V p,V d){float td;V c=cena_(p,d,0,&td);float lv=-1.22f;if(VAR==1||VAR==2){if(d.y<0){float s=(lv-p.y)/d.y;if(s<td){V q=mad(p,d,s);float f=1/(1+s*.035f);float a=fbm(v(q.x*1.1f+TS*.30f,TS*.35f,q.z*2.3f),4)-.5f,b=fbm(v(q.x*1.3f+7,TS*.4f,q.z*2.1f+TS*.25f),4)-.5f;V n=norm(v(a*.075f*f,1,b*.11f*f));if(VAR==1)for(int i=0;i<3;i++){float X=q.x-DN[i][0]-TS*.62f,Z=q.z-DN[i][1],r=hypotf(X*.8f,Z);n.z+=.05f*sinf(r*4-TS*5)*expf(-r*.42f)*DN[i][2];}n=norm(n);
   V r=sub(d,mul(n,2*dot(d,n)));if(r.y<.004f)r.y=.004f;r=norm(r);float t2;V w=cena_(mad(q,r,.03f),r,1,&t2);float fr=.10f+.90f*powf(1-cl(-dot(d,n),0,1),4);V fu=VAR==1?v(.040f,.018f,.022f):v(.004f,.008f,.014f);return add(mul(w,fr*.92f),mul(fu,1-fr));}}}
 return c;}
// ---------- bolhas de sabão que se juntam
static float bolha(V p,float k){static const float C[6][4]={{-.62f,.52f,.05f,.40f},{.50f,.62f,.25f,.34f},{.62f,-.30f,-.10f,.42f},{-.45f,-.55f,.20f,.36f},{.02f,.05f,-.35f,.38f},{.05f,-.98f,-.1f,.26f}};float m=1e9;float j=ss(.12f,.92f,k);for(int i=0;i<6;i++){V c=v(C[i][0]*mx(1.30f,.16f,j)+.03f*sinf(TS+i),C[i][1]*mx(1.30f,.16f,j)+.03f*cosf(TS*.8f+i*2),C[i][2]*mx(1.2f,.2f,j));float r=C[i][3]*mx(1,1.72f,j)+.012f*sinf(TS*2+i*1.7f);m=smin(m,len(sub(p,c))-r,.05f+.22f*j);}return m+.010f*(noise(mul(p,3.f))-.5f);}
static V filme(V n,V d,V q,float*al){float c=fabsf(dot(n,d)),f=powf(1-c,2.6f);float th=2.2f+1.6f*fbm(v(q.x*1.8f,q.y*1.8f-TS*.15f,q.z*1.8f),4)+q.y*.6f,ph=th*(.6f+.6f*c)*5.5f;V i=v(.5f+.5f*cosf(ph),.5f+.5f*cosf(ph*1.18f+2.1f),.5f+.5f*cosf(ph*1.42f+4.0f));V col=add(mul(i,.10f+1.15f*f),mul(v(.35f,.55f,1.3f),f*.8f));V h=norm(sub(norm(v(-.5f,.7f,.4f)),d));(void)h;V r=sub(d,mul(n,2*dot(d,n)));col=add(col,mul(v(1,1,1),2.6f*powf(cl(dot(r,norm(v(-.45f,.75f,-.5f))),0,1),160)+.5f*powf(cl(dot(r,norm(v(.7f,-.3f,-.6f))),0,1),40)));*al=.10f+.42f*f;return col;}
static V bolhas(V p,V d,V bg,float k){float t=fmaxf(dot(mul(p,-1),d)-2.2f,.05f),e=t+4.6f;V col=v(0,0,0);float T=1;int dentro=0;for(int i=0,s=0;i<110&&t<e&&s<5;i++){V q=mad(p,d,t);float h=bolha(q,k);if(fabsf(h)<.0016f){float z=.004f,a=h;V n=norm(v(bolha(add(q,v(z,0,0)),k)-a,bolha(add(q,v(0,z,0)),k)-a,bolha(add(q,v(0,0,z)),k)-a));float al;V c=filme(n,d,q,&al);col=add(col,mul(c,T*al*(s?.55f:1)));T*=1-al*.65f;s++;t+=.03f;dentro=!dentro;continue;}t+=fmaxf(fabsf(h)*.85f,.0018f);}
 return add(col,mul(bg,T));}
// ---------- pós
static void blur(float*a,float*tmp,int w,int h,float sg){int Q=(int)(4.4f*sg);float k[256],s=0;for(int i=0;i<=Q;i++){k[i]=expf(-.5f*i*i/(sg*sg));s+=i?2*k[i]:k[i];}for(int i=0;i<=Q;i++)k[i]/=s;
 #pragma omp parallel for
 for(int y=0;y<h;y++)for(int x=0;x<w;x++)for(int c=0;c<3;c++){float t=a[(y*w+x)*3+c]*k[0];for(int i=1;i<=Q;i++){int l=x-i<0?0:x-i,r=x+i>=w?w-1:x+i;t+=k[i]*(a[(y*w+l)*3+c]+a[(y*w+r)*3+c]);}tmp[(y*w+x)*3+c]=t;}
 #pragma omp parallel for
 for(int y=0;y<h;y++)for(int x=0;x<w;x++)for(int c=0;c<3;c++){float t=tmp[(y*w+x)*3+c]*k[0];for(int i=1;i<=Q;i++){int l=y-i<0?0:y-i,r=y+i>=h?h-1:y+i;t+=k[i]*(tmp[(l*w+x)*3+c]+tmp[(r*w+x)*3+c]);}a[(y*w+x)*3+c]=t;}}
static void olhar(float ro,float pi){V f=add(mul(F,cosf(pi)),mul(U,sinf(pi))),u=add(mul(U,cosf(pi)),mul(F,-sinf(pi)));F=f;U=u;V r=add(mul(R,cosf(ro)),mul(U,sinf(ro)));U=add(mul(U,cosf(ro)),mul(R,-sinf(ro)));R=r;}
static V orbita(float r,float la,float lo){return v(r*cosf(la)*cosf(lo),r*cosf(la)*sinf(lo),r*sinf(la));}
// modos: 0 teia livre · 1 teia em fatia, vista de fora · 2 galáxia · 3 mapa · 4 contagem · 5 prédio · 6 paisagem · 7 fila de galáxias · 8 bolhas · 9 teia com régua · 10 teia com pulso de luz · 11 teia com buraco negro · 12 galáxia sozinha no vazio
int main(int ac,char**av){W=atoi(av[1]);H=atoi(av[2]);int f0=atoi(av[3]),f1=atoi(av[4]),stp=atoi(av[5]);
 static Shot S[64];int ns=0;{FILE*g=fopen(av[6],"r");char ln[512];while(fgets(ln,512,g)){if(ln[0]=='#')continue;float*z=(float*)&S[ns];int k=0;char*tk=strtok(ln," \t\n");while(tk&&k<16){z[k++]=atof(tk);tk=strtok(0," \t\n");}if(k==16)ns++;}fclose(g);}
 galtex();simula();galaxias();
 im=malloc(W*H*12);unsigned char*o=malloc(W*H*3);int w=W/4,h=H/4;float*q=malloc(w*h*12),*q1=malloc(w*h*12),*q2=malloc(w*h*12),*tm=malloc(w*h*12);
 for(int fr=f0;fr<f1;fr+=stp){float s=fr/30.f;int k=0;while(k<ns-1&&s>=S[k+1].t0-1e-4f)k++;Shot*Q=&S[k];MODE=(int)Q->mode;float D=Q->t1-Q->t0;TS=s-Q->t0;PROG=cl(TS/D,0,1);float e=EE=PROG*PROG*(3-2*PROG)*.45f+PROG*.55f;
  #define I_(a) mx(Q->a##0,Q->a##1,e)
  A=I_(a);B_=I_(b);C_=I_(c)*M_PI/180;D_=I_(d);E_=I_(e)*M_PI/180;F_=I_(f);px=2*tanf(Q->fov*.5f*M_PI/180)/H;TE=0;CUT=0;FOG0=.34f;FOG1=.72f;EXPO=1;GB=1;PT=.05f;memset(im,0,W*H*12);float rg=M_PI/180,ex=1;
  if(MODE==0&&Q->f1>1.5f){EXPO=.62f;GB=.70f;PT=.17f;}if(MODE==13){FOG0=mx(.34f,.17f,e);FOG1=mx(.74f,.42f,e);}int tei=MODE==0||MODE==1||MODE==8||MODE>=9,gal=MODE==2||MODE==12;
  if(MODE==5){P=v(B_,C_*180/M_PI,A);V al=v(0,D_,0);F=norm(sub(al,P));R=norm(cross(v(0,1,0),F));U=cross(F,R);olhar(0,E_);}
  else if(MODE==6){VAR=(int)(Q->d0+.5f);SOL=norm(v(.30f,.085f,1));P=v(A,B_,0);F=v(sinf(C_),0,cosf(C_));R=norm(cross(v(0,1,0),F));U=cross(F,R);olhar(0,E_);}
  else if(MODE==7){P=v(A,B_,D_);F=v(sinf(C_),cosf(C_),0);U=v(0,0,1);R=norm(cross(F,U));olhar(0,E_);}
  else{ // câmera em volta do centro (0,0,0); a distância pode passar de zero (atravessa)
   P=orbita(1,B_*rg,C_);F=mul(P,-1);P=mul(P,MODE==2?Q->a0*powf(Q->a1/Q->a0,e):A);R=norm(cross(F,v(0,0,1)));U=cross(R,F);olhar(D_*rg,E_);}
  if(tei){float a=MODE==8||MODE==11||MODE==12||MODE==9||MODE==10?1:F_;V Pg=P;
   if(MODE==1||MODE==9){CUT=.13f;FOG0=1.6f;FOG1=2.3f;if(MODE==1&&A>1){FOG0=3;FOG1=4;}}
   if(MODE==12){P=mul(P,.02f);EXPO=.40f;GB=.42f;FOG0=.16f;FOG1=.40f;}if(MODE==11){FOG0=.5f;FOG1=1.0f;}if(MODE==8){P=orbita(.10f,.2f,C_*.3f);EXPO=.55f;}
   if(MODE==11){TE=.17f*ss(0,.16f,PROG)*(1-ss(.86f,1.f,PROG));LX=.02f*sinf(TS*.7f);LY=.10f;}
   if(a<.4f)EXPO*=mx(3.2f,1,a/.4f);
   teia(a,1,MODE==1?.8f:1);P=Pg;
   if(a<.5f){float k2=ss(.30f,.03f,a);
    #pragma omp parallel for
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){V d=norm(add(F,add(mul(R,(x+.5f-W*.5f)*px),mul(U,(H*.5f-y-.5f)*px))));float n=fbm(add(mul(d,3.4f),v(TS*.06f,9,TS*.04f)),5);float*z=im+(y*W+x)*3;V g=mixv(v(.42f,.13f,.06f),v(1.0f,.50f,.19f),ss(.35f,.65f,n));z[0]=z[0]*(1-.3f*k2)+g.x*k2*.27f;z[1]=z[1]*(1-.3f*k2)+g.y*k2*.27f;z[2]=z[2]*(1-.3f*k2)+g.z*k2*.27f;}}}
  float K=W/1080.f;
  if(MODE==3)mapa(),aneis(v(0,0,0),.185f,ss(.86f,1.02f,F_)*(.8f+.4f*sinf(TS*4)),v(1.6f,.55f,.25f));
  if(MODE==4){
   #pragma omp parallel for
   for(int y=0;y<H;y++)for(int x=0;x<W;x++){V d=norm(add(F,add(mul(R,(x+.5f-W*.5f)*px),mul(U,(H*.5f-y-.5f)*px))));V c=add(mul(stars(d,1),.30f),v(.004f,.007f,.018f));float*z=im+(y*W+x)*3;z[0]+=c.x;z[1]+=c.y;z[2]+=c.z;}contagem();}
  if(MODE==9){float g=ss(.05f,.55f,PROG),r=.172f;V a=mul(R,-r),b=mul(R,-r+2*r*g);linha3(a,b,1.7f*K,v(1.3f,1.5f,1.9f));for(int i=0;i<=10;i++){float u=i/10.f;if(u>g+.001f)break;V z=mul(R,-r+2*r*u);float hh=i%5==0?.013f:.007f;linha3(mad(z,U,-hh),mad(z,U,hh),1.5f*K,v(1.3f,1.5f,1.9f));}aneis(v(0,0,0),r,.45f*g,v(.6f,1.0f,1.9f));}
  if(MODE==10){V dr=norm(v(.25f,1,.12f));float u=F_;for(int i=0;i<700;i++){float b=u-i*.0007f;V z=mul(dr,b);float X,Y,zz;if(!proj(z,&X,&Y,&zz))continue;float I=expf(-i*.0065f);ponto(X,Y,cl(.0022f/(zz*px)*(1-.0011f*i),.8f,9)*fmaxf(K,.4f),mul(v(1.1f,1.4f,2.1f),.13f*I));if(!i){ponto(X,Y,cl(.0032f/(zz*px),1.5f,16),v(3,3,3.2f));ponto(X,Y,cl(.017f/(zz*px),4,60),v(.16f,.24f,.42f));}}}
  if(gal||MODE==5||MODE==6||MODE==7||MODE==8||MODE==11){V e1=v(1,0,0),e2=v(0,1,0),nz=v(0,0,1);float gi=.10f*TS*(MODE==12?.5f:.3f);e1=v(cosf(gi),sinf(gi),0);e2=v(-sinf(gi),cosf(gi),0);float gr=MODE==12?1:1;
   #pragma omp parallel for schedule(dynamic,4)
   for(int y=0;y<H;y++)for(int x=0;x<W;x++){float*z=im+(y*W+x)*3;V c=v(0,0,0);V bg=v(z[0],z[1],z[2]);int n=MODE==5||MODE==6?2:1;for(int j=0;j<n;j++){float jx=n>1?(j?.75f:.25f):.5f,jy=n>1?(j?.25f:.75f):.5f;float X=(x+jx-W*.5f)*px,Y=(H*.5f-y-jy)*px;V d=norm(add(F,add(mul(R,X),mul(U,Y)))),r;
     if(MODE==5)r=predio(P,d);else if(MODE==6)r=paisagem(P,d);
     else if(MODE==8)r=bolhas(P,d,bg,PROG);
     else if(MODE==11){float bx=X-LX,by=Y-LY,b=sqrtf(bx*bx+by*by),rs=TE*.60f;float an=atan2f(by,bx);r=mixv(bg,mul(bg,ss(rs*.97f,rs*1.03f,b)),ss(.004f,.03f,TE));if(TE>.002f){float u=(b-rs*1.05f)/(rs*.045f),u2=(b-rs*1.25f)/(rs*.22f);float g0=ss(.012f,.06f,TE);r=add(r,mul(v(2.0f,1.35f,.80f),g0*expf(-u*u)*(.55f+.45f*sinf(an+TS*.8f))));r=add(r,mul(v(.60f,.26f,.12f),g0*expf(-u2*u2)*ss(rs,rs*1.06f,b)*(.4f+.6f*fbm(v(cosf(an+TS*.5f)*3,sinf(an+TS*.5f)*3,b/rs*5),4))));}}
     else if(MODE==7){float T=1;V g=galvol(P,d,v(0,0,0),v(1,0,0),v(0,1,0),nz,1,h01(x,y,fr),1,&T);r=add(mul(g,.95f),mul(add(mul(stars(d,1),.45f),v(.004f,.006f,.016f)),T));}
     else{float T=1;V g=galvol(P,d,v(0,0,0),e1,e2,nz,gr,h01(x,y,fr),0,&T);V f=MODE==2?add(mul(stars(d,1),.55f*F_),v(.0008f,.0012f,.004f)):bg;r=add(g,mul(f,T));}
     c=add(c,mul(r,1.f/n));}z[0]=c.x;z[1]=c.y;z[2]=c.z;}}
  if(MODE==2&&Q->f1<.5f){V sl=v(.47f,-.27f,.004f);float X,Y;if(proj(sl,&X,&Y,0)){float g=ss(.35f,.6f,PROG);ponto(X,Y,4*K,mul(v(2.4f,2.2f,1.4f),g));for(int i=0;i<60;i++){float a=i*2*M_PI/60;ponto(X+26*K*cosf(a),Y+26*K*sinf(a),1.5f*K,mul(v(1.3f,1.2f,.9f),g*.7f));}}}
  if(MODE==6&&VAR==0){float g=F_;for(int i=0;i<8;i++){V r=boo(i);float X,Y;if(proj(add(P,mul(r,100)),&X,&Y,0)){float tw=1+.18f*sinf(TS*7+i*2.3f);V cr=i==0?v(1.7f,.95f,.50f):v(1.1f,1.25f,1.6f);ponto(X,Y,(1.7f+1.1f*BO[i][2])*K,mul(cr,1.6f*tw));ponto(X,Y,(7+5*BO[i][2])*K,mul(cr,.10f*tw));}}
   for(int i=0;i<8;i++){float t0=i/8.f,u=cl((g-t0)*8,0,1);if(u<=0)continue;V a=mul(boo(BL[i][0]),100),b=mul(boo(BL[i][1]),100);linha3(add(P,mixv(a,b,.04f)),add(P,mixv(a,b,.04f+.92f*u)),1.25f*K,v(.34f,.60f,1.05f));}}
  if(MODE==6&&VAR==1){V r=norte(mx(-.42f,.16f,PROG),mx(.80f,.60f,PROG)),r2=norte(mx(-.42f,.16f,PROG)-.10f,mx(.80f,.60f,PROG)+.036f);for(int i=0;i<60;i++){float X,Y;V z=mixv(r,r2,i/60.f);if(proj(add(P,mul(z,100)),&X,&Y,0))ponto(X,Y,(3.4f-.04f*i)*K,mul(v(1.3f,1.45f,1.9f),i?.20f*expf(-i*.05f):1.7f));}}
  for(int i=0;i<W*H*3;i++){union{float f;unsigned u;}b;b.f=im[i];if((b.u&0x7f800000u)==0x7f800000u||(b.u>>31))im[i]=i>2?im[i-3]:0;}
  #pragma omp parallel for
  for(int y=0;y<h;y++)for(int x=0;x<w;x++)for(int c=0;c<3;c++){float a=0;for(int j=0;j<4;j++)for(int i=0;i<4;i++){float z=im[((y*4+j)*W+x*4+i)*3+c];a+=z>8?8:z;}q[(y*w+x)*3+c]=a/16;}
  memcpy(q1,q,w*h*12);memcpy(q2,q,w*h*12);blur(q,tm,w,h,W/540.f);blur(q1,tm,w,h,W/120.f);blur(q2,tm,w,h,W/34.f);
  #pragma omp parallel for
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){float gx=cl((x+.5f)/4-.5f,0,w-1.001f),gy=cl((y+.5f)/4-.5f,0,h-1.001f);int i=gx,j=gy;gx-=i;gy-=j;float vx=(x-W*.5f)/W,vy=(y-H*.5f)/H,vg=1-.5f*(vx*vx+vy*vy);
   #define BB(Z,c) ((Z[(j*w+i)*3+c]*(1-gx)+Z[(j*w+i+1)*3+c]*gx)*(1-gy)+(Z[((j+1)*w+i)*3+c]*(1-gx)+Z[((j+1)*w+i+1)*3+c]*gx)*gy)
   for(int c=0;c<3;c++){float a=im[(y*W+x)*3+c]*.84f+BB(q,c)*.10f+BB(q1,c)*.07f+BB(q2,c)*.06f;a*=vg*ex;a=a*(2.51f*a+.03f)/(a*(2.43f*a+.59f)+.14f);a=powf(cl(a,0,1),1/2.2f);a+=(h01(x,y,fr*3+7)-.5f)*.011f;o[(y*W+x)*3+c]=(unsigned char)(cl(a,0,1)*255+.5f);}}
  fwrite(o,1,W*H*3,stdout);fflush(stdout);}
 return 0;}
