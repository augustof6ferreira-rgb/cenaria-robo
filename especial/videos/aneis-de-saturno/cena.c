// Anéis de Saturno: planeta e anéis calculados (sombra, luz por trás), campo de blocos de gelo em 3 tamanhos, borda com picos, lua com ondas, nave, Cassini, astronauta. Mapa da Terra: NASA (Blue Marble).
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
#define L(a,b,t) ((a)+((b)-(a))*(t))
static inline float noise(V p){int i=(int)floorf(p.x),j=(int)floorf(p.y),k=(int)floorf(p.z);float x=p.x-i,y=p.y-j,z=p.z-k;x=x*x*(3-2*x);y=y*y*(3-2*y);z=z*z*(3-2*z);
 return L(L(L(h01(i,j,k),h01(i+1,j,k),x),L(h01(i,j+1,k),h01(i+1,j+1,k),x),y),L(L(h01(i,j,k+1),h01(i+1,j,k+1),x),L(h01(i,j+1,k+1),h01(i+1,j+1,k+1),x),y),z);}
static inline float fbm(V p,int o){float a=.5f,s=0,n=0;for(int i=0;i<o;i++){s+=a*noise(p);n+=a;p=v(p.x*2.03f+17,p.y*2.03f+5,p.z*2.03f+9);a*=.5f;}return s/n;}
static inline float crista(V p,int o){float a=.5f,s=0,n=0;for(int i=0;i<o;i++){float r=1-fabsf(2*noise(p)-1);s+=a*r*r;n+=a;p=v(p.x*2.1f+7,p.y*2.1f+15,p.z*2.1f+3);a*=.5f;}return s/n;}
typedef struct{unsigned char*d;int w,h;}Mapa;static Mapa TER;
static Mapa carrega(const char*n){Mapa m={0,0,0};FILE*f=fopen(n,"rb");int q;if(!f||fscanf(f,"P6 %d %d %d",&m.w,&m.h,&q)!=3){fprintf(stderr,"%s?\n",n);exit(2);}fgetc(f);m.d=malloc(m.w*m.h*3);if(fread(m.d,3,m.w*m.h,f)!=(size_t)m.w*m.h)exit(3);fclose(f);return m;}
static V tex(Mapa*m,V n){float lat=asinf(cl(n.y,-1,1)),lon=atan2f(n.x,n.z),u=lon/(2*M_PI)+.5f;u-=floorf(u);float y=cl((.5f-lat/M_PI)*m->h-.5f,0,m->h-1.001f),x=u*m->w-.5f;if(x<0)x+=m->w;int i=x,j=y;float a=x-i,b=y-j;i%=m->w;int i2=(i+1)%m->w;V c;float*o=&c.x;
 for(int k=0;k<3;k++){float t=L(L(m->d[(j*m->w+i)*3+k],m->d[(j*m->w+i2)*3+k],a),L(m->d[((j+1)*m->w+i)*3+k],m->d[((j+1)*m->w+i2)*3+k],a),b)/255.f;o[k]=powf(t,2.2f);}return c;}
typedef struct{float t0,t1,mode,a0,a1,b0,b1,c0,c1,d0,d1,e0,e1,f0,f1,fov;}Shot;
static Mapa TER;static Shot*Q;static int MODE,OBJ;static float A,B_,C_,D_,E_,F_,PROG,TS,S_,DUR;static V P,F,R,U;static float px;
static inline V rx(V p,float a){float c=cosf(a),s=sinf(a);return v(p.x,p.y*c-p.z*s,p.y*s+p.z*c);} static inline V ry(V p,float a){float c=cosf(a),s=sinf(a);return v(p.x*c+p.z*s,p.y,-p.x*s+p.z*c);} static inline V rz(V p,float a){float c=cosf(a),s=sinf(a);return v(p.x*c-p.y*s,p.x*s+p.y*c,p.z);}
static float esfera(V p,V d,V c,float r,float*t2){V o=sub(p,c);float b=dot(o,d),q=b*b-dot(o,o)+r*r;if(q<0)return -1;q=sqrtf(q);if(t2)*t2=-b+q;return -b-q;}
static V stars(V d,float br){V c=v(0,0,0);for(int l=0;l<3;l++){float n=l==0?55:l==1?120:230,ax=fabsf(d.x),ay=fabsf(d.y),az=fabsf(d.z),u,w;int f;
  if(ax>=ay&&ax>=az){f=d.x>0?0:1;u=d.y/ax;w=d.z/ax;}else if(ay>=az){f=d.y>0?2:3;u=d.x/ay;w=d.z/ay;}else{f=d.z>0?4:5;u=d.x/az;w=d.y/az;}
  int i=(int)((u+1)*.5f*n),j=(int)((w+1)*.5f*n),k=f*7+l*61;if(h01(i,j,k)>(l==2?.16f:.09f))continue;float U1=(i+.25f+.5f*h01(i,j,k+1))/n*2-1,Q1=(j+.25f+.5f*h01(i,j,k+2))/n*2-1,m=h01(i,j,k+3);
  V s=norm(f==0?v(1,U1,Q1):f==1?v(-1,U1,Q1):f==2?v(U1,1,Q1):f==3?v(U1,-1,Q1):f==4?v(U1,Q1,1):v(U1,Q1,-1));V e=sub(d,s);float g=px*(l==0?1.25f:.95f),I=(l==0?2.0f:l==1?.6f:.22f)*(.10f+m*m*m*m)*expf(-dot(e,e)/(2*g*g)),t=h01(i,j,k+4);
  c=add(c,v(I*(.75f+.4f*t),I*.92f,I*(1.25f-.45f*t)));}
 float q=dot(d,v(.36f,.80f,.48f)),b=expf(-q*q*11);if(b>.02f){float n=fbm(mul(d,3.1f),4),k=fbm(add(mul(d,6.3f),v(9,2,4)),4);float du=ss(.40f,.66f,k+.18f*expf(-q*q*160));float g=b*(.25f+1.3f*n*n)*(1-.82f*du);c=add(c,v(g*.062f,g*.058f,g*.085f));c=add(c,mul(v(.09f,.018f,.05f),b*powf(cl(n-.45f,0,1)*2,2)*.7f));}
 return mul(c,br);}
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
static float ZMIN=.4f;static void riscos(float*im,int W,int H,float vel,float I0,V cor,V foco,int sent){float fx,fy;if(!proj(add(P,mul(foco,50)),W,H,&fx,&fy)){fx=W*.5f;fy=H*.5f;}float g=1/px;for(int k=0;k<620;k++){float X=(h01(k,1,1)-.5f)*22,Y=(h01(k,2,1)-.5f)*36,z=fmodf(h01(k,3,1)*50+sent*TS*vel+5000,50)+ZMIN,l=vel*.030f;if(fabsf(X)<.7f&&fabsf(Y)<.9f)continue;float ax=fx+X/z*g,ay=fy+Y/z*g,bx=fx+X/(z+l)*g,by=fy+Y/(z+l)*g;float I=I0*(.2f+1.4f*powf(h01(k,4,1),4))*cl(6/z,.08f,1.5f)*ss(50,40,z);linha(im,W,H,ax,ay,bx,by,cl(1.7f/z,.6f,1.6f)*W/1080.f+.1f,mul(cor,I));}}
static void olhar(V p,V t,float ro,V up){P=p;F=norm(sub(t,p));R=norm(cross(F,up));U=cross(R,F);V r=add(mul(R,cosf(ro)),mul(U,sinf(ro)));U=add(mul(U,cosf(ro)),mul(R,-sinf(ro)));R=r;}
static inline float p2(float x){return x*x;} static inline float smin(float a,float b,float k){float h=cl(.5f+.5f*(b-a)/k,0,1);return mx(b,a,h)-k*h*(1-h);} static inline float smax(float a,float b,float k){return -smin(-a,-b,k);}
static float n1(float x,int s){int i=(int)floorf(x);float f=x-i;f=f*f*(3-2*f);return L(h01(i,s,7),h01(i+1,s,7),f);}
static float f1(float x,int s,int o){float a=.5f,r=0,n=0;for(int i=0;i<o;i++){r+=a*n1(x,s+i);n+=a;x=x*2.17f+3;a*=.6f;}return r/n;}
// ---------- anéis: perfil por raio (1 = raio de Saturno), em 6 níveis de detalhe
#define NA 16384
static const float R0A=1.10f,R1A=2.36f;static float TAU[6][NA],ALB[6][NA];static V SUN;static float SOME=0; // SOME: 0 inteiros .. 1 sem anéis
static void tabela(){for(int i=0;i<NA;i++){float r=R0A+(R1A-R0A)*(i+.5f)/NA,t,a;
  if(r<1.239f){t=.035f*ss(1.11f,1.22f,r)*(.4f+n1(r*160,1));a=.30f;}
  else if(r<1.527f){t=.05f+.10f*f1(r*55,2,5)+.20f*ss(.66f,.72f,n1(r*85,9))+.10f*ss(1.44f,1.52f,r);a=.30f+.12f*f1(r*120,3,3);}
  else if(r<1.951f){float x=(r-1.527f)/.424f;t=.75f+1.9f*f1(r*48,4,6)*ss(0,.35f,x)+.5f*f1(r*210,5,4);a=.36f+.78f*ss(.12f,.9f,f1(r*58,6,6))-.12f*ss(.30f,0,x);}
  else if(r<2.027f){t=.05f+.10f*f1(r*140,7,4);if(r<1.957f)t=.004f;a=.34f;}
  else {t=.48f+.34f*f1(r*75,8,6)+.25f*ss(2.045f,2.028f,r);a=.46f+.22f*f1(r*110,11,5);if(fabsf(r-2.214f)<.0030f||fabsf(r-2.2646f)<.0010f)t=.002f;if(r>2.2695f){t=fabsf(r-2.326f)<.0022f?.16f:.0f;a=.6f;}}
  TAU[0][i]=t;ALB[0][i]=a;}
 for(int m=1;m<6;m++){int w=1;for(int k=0;k<m;k++)w*=4;for(int i=0;i<NA;i++){float t=0,a=0;int n=0;for(int j=-2;j<=2;j++){int k=i+j*w/4;k=k<0?0:k>=NA?NA-1:k;t+=TAU[m-1][k];a+=ALB[m-1][k];n++;}TAU[m][i]=t/n;ALB[m][i]=a/n;}}}
static float anel(float r,float fp,float*alb){float x=(r-R0A)/(R1A-R0A)*NA-.5f;if(x<0||x>=NA-1){*alb=.3f;return 0;}float w=fp*NA/(R1A-R0A),m=w<1?0:log2f(w)*.5f;if(m>4.9f)m=4.9f;int k=(int)m,i=(int)x;float g=m-k,f=x-i;
 float t=L(L(TAU[k][i],TAU[k][i+1],f),L(TAU[k+1][i],TAU[k+1][i+1],f),g);*alb=L(L(ALB[k][i],ALB[k][i+1],f),L(ALB[k+1][i],ALB[k+1][i+1],f),g);
 if(fp<3e-4f){float q=ss(3e-4f,6e-5f,fp),z=f1(r*5200,21,3)-.5f;t*=1+q*z*1.1f;*alb*=1+q*z*.5f;}
 if(SOME>0){float z=(r-1.2f)/1.1f;t*=1-ss(z*.55f,z*.55f+.45f,SOME);}return t;}
static V gelo_cor(float a){return mixv(v(.20f,.135f,.085f),v(.86f,.70f,.50f),cl((a-.25f)/.68f,0,1.1f));}
// ---------- Saturno
#define ACH .902f
static int SEMSAT=0;static float saturno(V p,V d,V*h){if(SEMSAT)return -1;V o=v(p.x,p.y,p.z/ACH),e=v(d.x,d.y,d.z/ACH);float l=len(e);e=mul(e,1/l);float t=esfera(o,e,v(0,0,0),1,0);if(t<=0)return -1;*h=mad(o,e,t);return t/l;}
static V sat_cor(V n){float la=asinf(cl(n.z,-1,1));V q=v(n.x*5,n.y*5,n.z*26);float w=fbm(q,4)-.5f,w2=fbm(v(n.x*16+w*3,n.y*16,n.z*90),4)-.5f;la+=w*.030f+w2*.010f;float b=f1(la*8+40,31,3),c=f1(la*31+90,35,3);
 V k=mixv(v(.46f,.245f,.095f),v(.86f,.58f,.28f),ss(.28f,.66f,b));k=mixv(k,v(.95f,.74f,.44f),.65f*ss(.48f,.80f,c));k=mixv(k,v(.30f,.30f,.27f),.65f*ss(.85f,1.45f,fabsf(la)));k=mixv(k,v(.95f,.72f,.40f),.45f*expf(-p2(la/.13f)));return mul(k,.78f+.7f*w2+.6f*w);}
static V sat_luz(V hn,V d){V n=norm(v(hn.x,hn.y,hn.z/ACH)),h=v(hn.x,hn.y,hn.z*ACH);float mu=dot(n,SUN),nv=cl(-dot(n,d),0,1),l=ss(-.05f,.28f,mu)*powf(cl(mu,0,1),.65f)*(.55f+.45f*powf(nv,.5f));
 if(l>0&&h.z*SUN.z<0){float t=-h.z/SUN.z;V q=mad(h,SUN,t);float a,ta=anel(hypotf(q.x,q.y),.004f,&a);l*=expf(-ta/fmaxf(fabsf(SUN.z),.12f)*.8f)*.94f+.06f;}
 V c=mul(sat_cor(hn),1.12f*l);float cs=dot(d,SUN);c=add(c,mul(v(.9f,.72f,.45f),powf(1-nv,3.5f)*ss(-.25f,.30f,mu)*.22f));c=add(c,mul(v(1.6f,1.05f,.55f),powf(1-nv,9)*ss(.55f,1,cs)*1.1f)); // borda acesa contra a luz
 float nt=ss(.15f,-.1f,mu)*(1-SOME);return add(c,mul(sat_cor(hn),.020f*nt*(.35f+fabsf(n.z))));}
static int sombra_sat(V q){V h;return saturno(mad(q,SUN,.002f),SUN,&h)>0;}
typedef struct{V c;float r;int tipo;}Bola;static Bola BO[40];static int NBO;static float GTER=0;
static V bola_cor(Bola*b,V h,V d){V n=norm(sub(h,b->c));float mu=dot(n,SUN),l=ss(-.06f,.25f,mu)*powf(cl(mu,0,1),.7f),nv=cl(-dot(n,d),0,1);if(b->tipo==0){V m=ry(v(n.y,n.z,n.x),GTER);V c=tex(&TER,m);c=mul(c,2.1f*l);
   V cl_=mul(m,3.2f);float nu=ss(.52f,.72f,fbm(v(cl_.x,cl_.y*1.8f,cl_.z),5));c=mixv(c,mul(v(1,1,1),1.05f*l),nu*.75f);c=add(c,mul(v(.25f,.50f,1.1f),powf(1-nv,3)*ss(-.2f,.4f,mu)*.9f));return add(c,v(.002f,.004f,.010f));}
 float w=fbm(mul(n,6),4);return mul(v(.80f,.76f,.70f),(1.0f*l+.012f)*(.6f+.8f*w));}
static int HT;
#pragma omp threadprivate(HT)
static float VINIL=0;
static V espaco(V p,V d,int comanel,float est){V h;float ts=saturno(p,d,&h);float tb=1e9f;int ib=-1;for(int i=0;i<NBO;i++){float t=esfera(p,d,BO[i].c,BO[i].r,0);if(t>0&&t<tb){tb=t;ib=i;}}
 V c;float tf=1e9f;if(ib>=0&&(ts<0||tb<ts)){c=bola_cor(&BO[ib],mad(p,d,tb),d);tf=tb;HT=1;}else if(ts>0){c=sat_luz(h,d);tf=ts;HT=1;}else{c=stars(d,est*.62f);float cs=dot(d,SUN);if(cs>.9f)c=add(c,mul(v(1.2f,1.05f,.85f),.10f*powf(cs,60)+.5f*powf(cs,900)));}
 if(comanel&&fabsf(d.z)>1e-6f){float t=-p.z/d.z;if(t>1e-5f&&t<tf){V q=mad(p,d,t);float r=hypotf(q.x,q.y);if(r>R0A&&r<R1A){float mu=fmaxf(fabsf(d.z),.004f),a;V ra=v(q.x/r,q.y/r,0);float fp=px*t*(fabsf(dot(ra,R))+fabsf(dot(ra,U))/mu*.5f+.15f)*.7f;float ta=anel(r,fp,&a);
    float T=expf(-ta/mu),cs=dot(d,SUN),lado=d.z*SUN.z<0?1:0;V k=gelo_cor(a);float I;if(lado)I=1.10f*(1-expf(-ta*2.3f));else I=.95f*(expf(-ta*1.05f)-expf(-ta*3.4f))+.045f*(1-expf(-ta));
    I*=.55f+.45f*ss(0,.25f,fabsf(SUN.z)+.10f);I+=1.7f*powf(cl(cs,0,1),14)*(1-expf(-ta*2))*expf(-ta*.8f);
    if(VINIL>0){float an=dot(norm(v(d.x,d.y,0)),ra);I*=1+VINIL*(.9f*powf(fabsf(an),10)-.25f);}
    if(fp<2.5e-4f&&p.z*p.z<.01f)I*=1+.30f*ss(2.5e-4f,4e-5f,fp)*(noise(v(q.x*2600,q.y*2600,0))-.5f);
    if(sombra_sat(q))I*=.015f;c=add(mul(c,T),mul(k,I*fmaxf(1-T,ta*.6f<1?0:1)));if(T<.5f)HT=1;}}}
 return c;}
// ---------- blocos de gelo (metros; camada de z = -4,2 a 4,2; Saturno fica no rumo -x)
#define NF 8
static V PLN[64][NF];static float PLC[64][NF];static void facetas(){for(int i=0;i<64;i++)for(int k=0;k<NF;k++){float z=2*h01(i,k,61)-1,a=6.2832f*h01(i,k,62),s=sqrtf(1-z*z);PLN[i][k]=v(s*cosf(a),s*sinf(a),z);PLC[i][k]=.50f+.38f*h01(i,k,63);}}
static float chunk(V q,int id,int det){float m=len(q)-1;const V*n=PLN[id&63];const float*c=PLC[id&63];for(int k=0;k<NF;k++)m=smax(m,dot(q,n[k])-c[k],.10f);V o=v((id&15)*3.1f,(id>>4&15)*2.7f,(id>>8&15)*1.9f);m+=(noise(add(mul(q,2.1f),o))-.5f)*.34f;V z=v(q.x*.62f+q.y*.55f-q.z*.56f,-q.x*.70f+q.y*.70f-q.z*.09f,q.x*.34f+q.y*.45f+q.z*.82f);if(det){float g=noise(add(mul(z,4.7f),o));m+=(g-.5f)*.12f;if(det>1){V y=v(z.z*.8f+z.x*.6f,z.y*.8f-z.z*.6f+.3f*g,z.x*.8f-z.y*.6f);float r=fabsf(2*noise(add(mul(y,10.5f),o))-1);m-=(.4f-r)*.040f;if(det>2)m+=(fbm(add(mul(q,27),o),3)-.5f)*.034f;}}return m;}
typedef struct{float t;V n;int id;float ao;}Hit;typedef struct{V c;float r;int id;float w;}Bloco;static Bloco BG[12];static int NBG;
static V EXA,EXB;static float EXR,ZTOPO=4.2f,DENS=1,GIRO=1,TMAX0=230;
static int rocha(V p,V d,V c,float r,int id,float w,Hit*h,int det){float t2,t=esfera(p,d,c,r,&t2);if(t2<=0||(t<0&&t2<0)||t>h->t)return 0;V o=sub(p,c);if(dot(o,o)>r*r&&t<=0)return 0;t=fmaxf(t,.02f);float e=r*.80f,pix=r/(t*px);
 if(pix<3.2f){float u=esfera(p,d,c,e*.86f,0);if(u<=0||u>h->t)return 0;h->t=u;h->n=norm(add(norm(sub(mad(p,d,u),c)),mul(v(h01(id,1,1)-.5f,h01(id,2,1)-.5f,h01(id,3,1)-.5f),.7f)));h->id=id;h->ao=1;return 1;}
 int dt=pix>420?3:pix>90?2:pix>16?1:0;if(det<dt)dt=det;float a=(id%628)*.01f+S_*w*GIRO,b=(id/7%628)*.01f+S_*w*.6f*GIRO;V lo=mul(rz(rx(o,a),b),1/e),ld=rz(rx(d,a),b);float s=t/e,s2=fminf(t2,h->t)/e;
 for(int i=0;i<34&&s<s2;i++){V q=mad(lo,ld,s);float m=chunk(q,id,dt);if(m<.0012f+s*px*.6f){float g=dt>2?.0035f:dt>1?.010f:.03f,m0=chunk(q,id,dt);V n=norm(v(chunk(add(q,v(g,0,0)),id,dt)-m0,chunk(add(q,v(0,g,0)),id,dt)-m0,chunk(add(q,v(0,0,g)),id,dt)-m0));h->t=s*e;h->n=rx(rz(n,-b),-a);h->id=id;h->ao=cl(.55f+.45f*(len(q)-.45f)/.4f,.4f,1);return 1;}s+=m*.78f;}
 return 0;}
static const float CS[3]={4.2f,1.4f,.42f},RA[3]={.42f,.075f,.018f},RB[3]={1.95f,.50f,.10f},PB[3]={.34f,.30f,.26f};
static int nivel(V p,V d,int lv,float tm,Hit*h,int sombra){float s=CS[lv],t0=0,t1=fminf(tm,h->t);if(fabsf(d.z)>1e-6f){float a=(-ZTOPO-p.z)/d.z,b=(ZTOPO-p.z)/d.z;if(a>b){float x=a;a=b;b=x;}if(a>t0)t0=a;if(b<t1)t1=b;}else if(fabsf(p.z)>ZTOPO)return 0;if(t0>=t1)return 0;
 V q=mad(p,d,t0+1e-4f*s);int i=(int)floorf(q.x/s),j=(int)floorf(q.y/s),k=(int)floorf(q.z/s),si=d.x>0?1:-1,sj=d.y>0?1:-1,sk=d.z>0?1:-1;float dx=s/fmaxf(fabsf(d.x),1e-6f),dy=s/fmaxf(fabsf(d.y),1e-6f),dz=s/fmaxf(fabsf(d.z),1e-6f);
 float tx=t0+(d.x>0?(i+1)*s-q.x:q.x-i*s)/fmaxf(fabsf(d.x),1e-6f),ty=t0+(d.y>0?(j+1)*s-q.y:q.y-j*s)/fmaxf(fabsf(d.y),1e-6f),tz=t0+(d.z>0?(k+1)*s-q.z:q.z-k*s)/fmaxf(fabsf(d.z),1e-6f);float t=t0;int zk=(int)floorf((ZTOPO-.01f)/s);
 while(t<t1){int H_=lv*101+13;if(k>=-zk-1&&k<=zk&&h01(i,j,k*7+H_)<PB[lv]*DENS){float u=h01(i,j,k*7+H_+1),r=RA[lv]+(RB[lv]-RA[lv])*u*u*u,f=s-2*r;V c=v((i+.5f)*s+(h01(i,j,k*7+H_+2)-.5f)*f,(j+.5f)*s+(h01(i,j,k*7+H_+3)-.5f)*f,(k+.5f)*s+(h01(i,j,k*7+H_+4)-.5f)*f);int ok=1;
   if(EXR>0){V ab=sub(EXB,EXA),ac=sub(c,EXA);float g=cl(dot(ac,ab)/(dot(ab,ab)+1e-6f),0,1);if(len(mad(ac,ab,-g))<EXR+r)ok=0;}for(int b=0;ok&&b<NBG;b++)if(len(sub(c,BG[b].c))<BG[b].r+r)ok=0;
   if(ok){int id=(int)(hs(i,j,k*7+H_+5)&0xfffff);if(sombra){float g=esfera(p,d,c,r*.72f,0);if(g>.02f&&g<t1)return 1;}else if(rocha(p,d,c,r,id,.10f+.35f*h01(id,3,3),h,2))return 1;}}
  if(tx<ty&&tx<tz){t=tx;tx+=dx;i+=si;}else if(ty<tz){t=ty;ty+=dy;j+=sj;}else{t=tz;tz+=dz;k+=sk;}}return 0;}
static float CEU=.42f,RIM=1;static V PSAT;static V LUZG;static float AMBG=1,NEVOA=1; // posição em raios de Saturno, para desenhar o planeta no céu
static float na_sombra(V q){Hit h={60,v(0,0,0),0,1};for(int b=0;b<NBG;b++){V o=sub(BG[b].c,q);float pr=dot(o,SUN);if(pr>0){float di=len(mad(o,SUN,-pr));if(pr>BG[b].r*.5f&&di<BG[b].r*.70f)return 0;}}if(nivel(q,SUN,0,40,&h,1))return 0;h.t=60;return nivel(q,SUN,1,4.5f,&h,1)?0:1;}
static V folha(V q,V d){float lit=(SUN.z*(d.z<0?1:-1))>0?1:0;float ds=len(sub(q,P)),b=.56f+1.25f*(f1(q.x*.021f,51,6)-.45f)+.8f*(fbm(v(q.x*.035f,q.y*.004f,3),4)-.5f);b*=1+.9f*ss(900,150,ds)*(noise(v(q.x*.42f,q.y*.42f,2))-.5f)+.6f*ss(300,60,ds)*(noise(v(q.x*1.3f,q.y*1.3f,5))-.5f);b=fmaxf(b,.06f);V k=lit?v(.80f,.67f,.50f):v(.24f,.18f,.12f);return had(mul(k,b*1.0f),LUZG);}
static V gelo(V q,V n,V d,float t,int id,float ao){float sh=na_sombra(mad(q,n,.03f)),df=cl(dot(n,SUN),0,1)*sh;float a=h01(id,5,5),w=noise(mul(q,3.1f));V al=mixv(v(.84f,.86f,.90f),v(.70f,.58f,.45f),cl(a*.55f+(w-.4f)*.6f,0,1));V c=mul(had(al,LUZG),1.22f*df);
 V am=add(v(.060f,.075f,.110f),mul(v(.26f,.185f,.10f),.5f-.5f*n.x));am=add(am,mul(v(.10f,.09f,.08f),.5f+.5f*n.z));c=add(c,had(al,mul(am,ao*AMBG)));float cs=cl(dot(d,SUN),0,1),nv=cl(-dot(n,d),0,1);c=add(c,mul(LUZG,(.10f+.90f*cs*cs*cs)*powf(1-nv,3)*(.25f+.75f*sh)*.8f*RIM));
 V hh=norm(sub(SUN,d));c=add(c,mul(LUZG,.55f*powf(cl(dot(n,hh),0,1),50)*sh));return c;}
static V campo(V p,V d,float*tt){Hit h={1e9f,v(0,0,1),0,1};int hit=0;for(int b=0;b<NBG;b++)hit|=rocha(p,d,BG[b].c,BG[b].r,BG[b].id,BG[b].w,&h,3);hit|=nivel(p,d,0,TMAX0,&h,0);hit|=nivel(p,d,1,75,&h,0);hit|=nivel(p,d,2,17,&h,0);
 V fo;float tp=fabsf(d.z)>1e-5f?-p.z/d.z:1e9f;int den=fabsf(p.z+d.z*TMAX0)<ZTOPO;float cob=0;if((tp>0&&tp<1e9f)||den){V q=mad(p,d,fminf(fmaxf(tp,0),4e4f));if(tp<0)q=mad(p,d,TMAX0);fo=folha(q,d);cob=den&&tp<0?ss(ZTOPO,ZTOPO*.3f,fabsf(p.z+d.z*TMAX0)):1;}
 float dist=(tp>0&&tp<1e9f)?tp:TMAX0;cob*=ss(60,TMAX0*.95f,dist);
 *tt=hit?h.t:1e9f;V c;if(hit){HT=1;V q=mad(p,d,h.t);c=gelo(q,h.n,d,h.t,h.id,h.ao);float f=ss(60,TMAX0,h.t)*NEVOA;if(f>0)c=mixv(c,folha(q,d),f);return c;}
 HT=0;c=espaco(PSAT,d,0,.9f);if(HT)c=mul(c,CEU);if(cob>0){c=mixv(c,fo,cob);if(cob>.5f)HT=1;}return c;}
// ---------- relevo do anel (km): 1 = borda com picos, 2 = vão com lua e ondas
static int REL=1;static float HMAX=3.2f;static V LUAP;static float LUAR_=6;
static float cobre(float x,float y,float*u){if(REL==1){float e=.5f*(n1(y*.13f,71)-.5f);*u=e-x;return ss(0,.35f,*u);}
 float s=x<0?-1:1,yy=s*y,am=yy>0?expf(-yy/210.f)*ss(0,14,yy):0,e=21+6.5f*am*sinf(yy*2*M_PI/46-.6f);*u=fabsf(x)-e;return ss(0,.9f,*u);}
static float altr(float x,float y){float u,c=cobre(x,y,&u);if(c<=0)return 0;if(REL==1){float en=ss(0,.5f,u)*expf(-fmaxf(u-1.0f,0)*.42f);float base=.05f*(noise(v(x*3,y*3,1))-.5f);if(en<.01f||u>9)return base;float xw=x+.22f*(noise(v(x*2.3f,y*2.3f,8))-.5f),yw=y+.30f*(noise(v(x*2.1f,y*2.1f,4))-.5f),m=0;for(int l=0;l<2;l++){float s=l?.46f:1.05f;int i0=(int)floorf(xw/s),j0=(int)floorf(yw/s);for(int i=i0-1;i<=i0+1;i++)for(int j=j0-1;j<=j0+1;j++){float hx=h01(i,j,81+l),px_=(i+.2f+.6f*h01(i,j,83+l))*s,py_=(j+.2f+.6f*h01(i,j,85+l))*s;if(px_>-.25f*s)continue;float g=ss(.25f,.65f,n1(py_*.21f+.3f,73)),pe=expf(-fmaxf(-px_-1.3f,0)*.42f),hh=(l?.85f:2.55f)*(.22f+.78f*powf(hx,1.3f))*(.72f+.28f*g)*pe,wd=s*(.50f+.40f*h01(i,j,87+l)),r=hypotf(xw-px_,yw-py_)/wd;if(r<1){float z=hh*powf(1-r,1.7f);m=smax(m,z,.05f);}}}if(m<.012f)return base+m;{float rg=fbm(v(x*3.4f,y*3.4f,5),4)-.5f,rf=fabsf(2*noise(v(x*5.1f+rg*2,y*5.1f,9))-1);return base+m*(1+.42f*rg-.10f*rf)+.10f*en*(rg+.2f)*ss(.012f,.10f,m);}}
 float s=x<0?-1:1,yy=s*y,am=yy>0?expf(-yy/230.f)*ss(0,14,yy):0;return 3.6f*am*(.5f+.5f*sinf(yy*2*M_PI/46+.5f))*expf(-u/13)+.12f*(noise(v(x*1.1f,y*1.1f,1))-.5f);}
static V relevo(V p,V d,float*tt){*tt=1e9f;V c;HT=0;float t=0;if(REL==2){Hit h={1e9f,v(0,0,1),0,1};V q=v(LUAP.x,LUAP.y,LUAP.z);if(rocha(p,d,q,LUAR_,37,.12f,&h,3)){V n=h.n;float l=cl(dot(n,SUN),0,1);*tt=h.t;HT=1;return add(mul(v(.92f,.85f,.76f),1.7f*l),v(.06f,.05f,.04f));}}
 if(p.z>HMAX){if(d.z>=-1e-5f)return espaco(PSAT,d,0,.8f);t=(HMAX-p.z)/d.z;}int ok=0;float tz=d.z<-1e-5f?-p.z/d.z:1e9f;
 for(int i=0;i<260&&t<900;i++){V q=mad(p,d,t);if(q.z>HMAX&&d.z>0)break;float h=altr(q.x,q.y),m=q.z-h;if(m<.0012f*t){float u;if(cobre(q.x,q.y,&u)>.3f){ok=1;break;}if(q.z<-.2f)break;t+=.05f+.004f*t;continue;}t+=fmaxf(m*(REL==1?.30f:.7f),.0010f*t+.01f);}
 if(!ok&&tz<1e9f){V q=mad(p,d,tz);float u;if(tz>=t*.9f&&cobre(q.x,q.y,&u)>.5f){HT=1;*tt=tz;float b=REL==1?.62f+.55f*(f1(q.x*.55f,75,5)-.3f):.55f+1.1f*(f1(q.x*.16f+20,75,5)-.42f);return mul(gelo_cor(cl(b,.2f,.95f)),.42f);}}
 c=espaco(PSAT,d,0,.8f);if(HT)c=mul(c,.55f);if(!ok){HT=0; // no vão: poeira rala
  if(tz<1e9f){V q=mad(p,d,tz);float f=REL==1?.10f+.10f*f1(q.x*.7f,77,4):.012f;c=add(mul(c,1-f),mul(v(.62f,.50f,.38f),f*.8f*ss(900,300,tz)));}return c;}
 HT=1;V q=mad(p,d,t);*tt=t;float e=.02f+.0012f*t;float h0=altr(q.x,q.y);V n=norm(v(h0-altr(q.x+e,q.y),h0-altr(q.x,q.y+e),e));float sh=1,s=.04f+.002f*t;V q9=mad(q,n,.03f+.0015f*t);for(int i=0;i<64;i++){V z=mad(q9,SUN,s);if(z.z>HMAX||(REL==1&&z.x>1.2f))break;float h=z.z-altr(z.x,z.y);sh=fminf(sh,cl(.5f+h/(.03f+s*.10f),0,1));if(sh<=0)break;s+=(REL==1?.035f:.25f)+s*.075f;}
 float b=REL==1?.62f+.55f*(f1(q.x*.55f,75,5)-.3f):.55f+1.1f*(f1(q.x*.16f+20,75,5)-.42f);float gr=1+.35f*ss(160,20,t)*(noise(v(q.x*9,q.y*9,q.z*9))-.5f);V k=mul(gelo_cor(cl(b,.2f,.95f)),gr);float l=cl(dot(n,SUN),0,1);l=(REL==1?.25f*ss(0,.05f,SUN.z)+.95f*l:.30f+.95f*l);
 c=mul(k,(REL==1?1.08f:1.0f)*l*sh);c=add(c,had(k,mul(v(.13f,.10f,.075f),.6f+.4f*n.z)));float f=ss(250,900,t);return mixv(c,mul(k,.42f),f);}
// ---------- objetos: 1 nave, 2 Cassini, 3 astronauta
typedef struct{int tipo;V o,x,y,z;float s,br;}Obj;static Obj OB[4];static int NOB;static float MOT=1,POSE=0;static V AMBO,LUZO;static int MAT;
#pragma omp threadprivate(MAT)
static inline float caps(V p,V a,V b,float ra,float rb){V q=sub(p,a),e=sub(b,a);float h=cl(dot(q,e)/dot(e,e),0,1);return len(mad(q,e,-h))-mx(ra,rb,h);}
static inline float cx(V p,V b,float r){V q=v(fabsf(p.x)-b.x+r,fabsf(p.y)-b.y+r,fabsf(p.z)-b.z+r);return len(v(fmaxf(q.x,0),fmaxf(q.y,0),fmaxf(q.z,0)))+fminf(fmaxf(q.x,fmaxf(q.y,q.z)),0)-r;}
static inline float cil(V p,float r,float h){float a=hypotf(p.x,p.y)-r,b=fabsf(p.z)-h;return fminf(fmaxf(a,b),0)+hypotf(fmaxf(a,0),fmaxf(b,0));}
#define ME(D,M) {float _d=(D);if(_d<m){m=_d;MAT=M;}}
static float s_nave(V p){float ax=fabsf(p.x),w=ss(-.1f,1.35f,p.z),r=mx(.36f,.07f,w*w*.6f+w*.4f);V q=v(p.x,p.y*1.22f,p.z);float m;MAT=0;{float zc=cl(p.z,-.95f,1.25f);m=(len(v(q.x,q.y,(p.z-zc)))-r)*.80f;}
 {V c=v(p.x,p.y-.17f,p.z-.42f);float g=(len(v(c.x/.17f,c.y/.12f,c.z/.36f))-1)*.12f;ME(g,1)}
 V a=v(ax,p.y,p.z);ME(cx(sub(a,v(.42f,-.05f,-.55f)),v(.22f,.025f,.28f),.02f),2) ME(caps(a,v(.64f,-.05f,-1.0f),v(.64f,-.05f,-.12f),.150f,.10f),0) ME(cil(sub(a,v(.64f,-.05f,-1.12f)),.135f,.10f),3) ME(cil(sub(a,v(.64f,-.05f,-1.19f)),.105f,.045f),4)
 ME(cx(v(p.x,p.y-.36f,p.z+.72f),v(.018f,.17f,.20f),.012f),2) ME(cil(v(p.x,p.y,p.z+1.22f),.16f,.10f),3) ME(cil(v(p.x,p.y,p.z+1.30f),.125f,.04f),4)return m;}
static float s_cass(V p){float r=hypotf(p.x,p.y),m;MAT=0;{float z=.24f*r*r;m=fmaxf(fabsf(p.z-z)-.014f,r-.95f)*.75f;} ME(cil(v(p.x,p.y,p.z-.50f),.06f,.05f),2) for(int i=0;i<3;i++){float a=i*2.0944f+.5f;ME(caps(p,v(.60f*cosf(a),.60f*sinf(a),.10f),v(.05f*cosf(a),.05f*sinf(a),.50f),.012f,.012f),2)}
 ME(cil(v(p.x,p.y,p.z+.36f),.40f,.32f),1) ME(cil(v(p.x,p.y,p.z+1.05f),.28f,.40f),1) ME(cx(sub(p,v(.0f,.50f,-.75f)),v(.24f,.18f,.26f),.03f),1) ME(cx(sub(p,v(.44f,-.15f,-.62f)),v(.16f,.16f,.20f),.03f),2)
 for(int i=0;i<3;i++){float a=i*2.0944f+1.2f;V k=v(cosf(a),sinf(a),0);ME(caps(p,add(mul(k,.36f),v(0,0,-1.18f)),add(mul(k,.80f),v(0,0,-1.32f)),.085f,.085f),2)} ME(caps(p,v(-.35f,0,-.95f),v(-3.1f,.05f,-.95f),.018f,.014f),2) ME(cil(v(p.x-.10f,p.y,p.z+1.55f),.10f-.10f*(p.z+1.55f),.11f)*.8f,3)
 ME(caps(p,v(.2f,-.3f,-.4f),v(.9f,-1.9f,-.5f),.009f,.006f),2) ME(caps(p,v(-.1f,-.35f,-.4f),v(-.5f,-2.0f,-.2f),.009f,.006f),2) return m;}
static float s_astro(V p){float m;MAT=0;float s=sinf(S_*.9f)*.06f*MOT,k=POSE;float ax=fabsf(p.x);V a=v(ax,p.y,p.z);float t=smin(caps(p,v(0,.02f,0),v(0,.36f,0),.200f,.225f),caps(a,v(0,.42f,0),v(.17f,.40f,0),.13f,.125f),.08f);
 V sh=v(.25f,.41f,0),el=v(.43f+.14f*k,.20f+.20f*k,.10f),ha=v(.47f+.30f*k,-.02f+.42f*k+(p.x>0?s:-s),.27f);t=smin(t,caps(a,sh,el,.095f,.080f),.05f);t=smin(t,caps(a,el,ha,.080f,.066f),.03f);
 V hp=v(.115f,-.08f,0),kn=v(.17f+.05f*k,-.46f+(p.x>0?s:-s),.13f+(p.x>0?.05f:0)),fo=v(.18f+.05f*k,-.86f+.03f*k,-.03f);t=smin(t,caps(a,hp,kn,.125f,.098f),.06f);t=smin(t,caps(a,kn,fo,.098f,.085f),.04f);m=t;
 ME(cx(sub(a,v(.18f+.05f*k,-.93f,.04f)),v(.075f,.055f,.135f),.04f),2) ME(len(sub(a,mad(ha,norm(sub(ha,el)),.07f)))-.072f,2) ME(cx(sub(p,v(0,.27f,-.28f)),v(.235f,.31f,.12f),.05f),3) ME(cx(sub(p,v(0,.20f,.21f)),v(.12f,.085f,.05f),.02f),2)
 ME(len(sub(p,v(0,.70f,0)))-.185f,0) ME(len(v((p.x)/1.0f,(p.y-.705f)/.86f,(p.z-.062f)/1.0f))-.152f,1) return m;}
static float s_torre(V p){MAT=0;float y=p.y,r=y<.18f?.075f:y<.36f?.060f:y<.52f?.046f:y<.66f?.032f:y<.80f?.020f:.009f;float d=hypotf(p.x,p.z)-r;return fmaxf(fmaxf(d,y-1),-y-.3f)*.7f;}
static float sdf(int k,V p){return k==1?s_nave(p):k==2?s_cass(p):k==4?s_torre(p):s_astro(p);}
static int obj1(Obj*o,V p,V d,float tm,float*tt,V*out){V r=sub(p,o->o);float t2,t=esfera(p,d,o->o,o->br*o->s,&t2);if(t2<=0||t>tm||t2<0)return 0;if(dot(r,r)>p2(o->br*o->s)&&t<0)return 0;t=fmaxf(t,0);V lo=mul(v(dot(r,o->x),dot(r,o->y),dot(r,o->z)),1/o->s),ld=v(dot(d,o->x),dot(d,o->y),dot(d,o->z));float s=t/o->s,s2=fminf(t2,tm)/o->s;
 for(int i=0;i<100&&s<s2;i++){V q=mad(lo,ld,s);float m=sdf(o->tipo,q);if(m<.0006f+s*px*.35f){int ma=MAT;float e=.0022f,m0=m;V n=norm(v(sdf(o->tipo,add(q,v(e,0,0)))-m0,sdf(o->tipo,add(q,v(0,e,0)))-m0,sdf(o->tipo,add(q,v(0,0,e)))-m0));V l=v(dot(SUN,o->x),dot(SUN,o->y),dot(SUN,o->z));
   float sh=1,u=.03f;for(int j=0;j<26;j++){float g=sdf(o->tipo,mad(mad(q,n,.012f),l,u));if(g<.002f){sh=0;break;}sh=fminf(sh,cl(g/u*9,0,1));u+=fmaxf(g,.015f);if(u>2.2f)break;}
   V al=v(.80f,.80f,.80f),em=v(0,0,0);float sp=.35f,ex=40;if(o->tipo==1){if(ma==0){al=v(.80f,.81f,.83f);float gz=q.z*5.5f;if(fabsf(gz-floorf(gz)-.5f)>.475f)al=mul(al,.55f);if(q.z>.70f&&q.z<.80f)al=v(.95f,.34f,.05f);if(fabsf(q.x)>.5f&&q.z>-.5f&&q.z<-.4f)al=v(.95f,.34f,.05f);}if(ma==1){al=v(.02f,.03f,.05f);sp=2.6f;ex=140;}if(ma==2)al=v(.22f,.24f,.28f);if(ma==3){al=v(.16f,.15f,.15f);sp=.6f;}if(ma==4)em=mul(v(1.1f,2.6f,6.5f),MOT);}
   if(o->tipo==2){if(ma==0){al=mul(v(.80f,.80f,.79f),.72f+.30f*ss(.0f,.95f,hypotf(q.x,q.y)));if(fabsf(hypotf(q.x,q.y)-.62f)<.006f)al=mul(al,.7f);if(dot(ld,n)>0)n=mul(n,-1);}if(ma==1){float w=noise(mul(q,19))+.5f*noise(mul(q,41));n=norm(add(n,mul(v(noise(mul(q,23))-.5f,noise(add(mul(q,23),v(7,0,0)))-.5f,noise(add(mul(q,23),v(0,9,0)))-.5f),.9f)));al=mul(v(.86f,.55f,.16f),.55f+.5f*w);sp=1.6f;ex=18;}if(ma==2)al=v(.20f,.20f,.21f);if(ma==3)al=v(.32f,.29f,.27f);}
   if(o->tipo==4){al=v(.045f,.10f,.17f);float gy=q.y*30;em=mul(v(1.5f,.80f,.22f),(gy-floorf(gy)<.42f)?.85f:.0f);if(q.y>.985f)em=v(6,.5f,.3f);}
   if(o->tipo==3){if(ma==0){al=v(.86f,.86f,.86f);float yy=q.y;if((yy<-.38f&&yy>-.42f)||(fabsf(q.x)>.27f&&yy>.26f&&yy<.31f&&yy<.5f))al=v(.90f,.30f,.05f);al=mul(al,.90f+.20f*noise(mul(q,24)));}if(ma==1){al=v(.10f,.06f,.02f);sp=2.2f;ex=90;}if(ma==2)al=v(.42f,.44f,.47f);if(ma==3)al=v(.70f,.71f,.73f);}
   float df=cl(dot(n,l),0,1)*sh;V h=norm(sub(l,ld));V nw=add(add(mul(o->x,n.x),mul(o->y,n.y)),mul(o->z,n.z));V c=add(had(al,mul(LUZO,df)),mul(LUZO,sp*powf(cl(dot(n,h),0,1),ex)*sh));float hz=.5f+.5f*nw.z,sx=.5f-.5f*nw.x;c=add(c,had(al,had(AMBO,add(v(.55f,.55f,.55f),mul(v(1,.72f,.42f),sx*.8f+hz*.2f)))));
   if((o->tipo==1||o->tipo==3)&&ma==1){V rf=mad(ld,n,-2*dot(ld,n));float up=rf.y;c=add(c,mul(o->tipo==3?v(1.0f,.62f,.20f):v(.35f,.5f,.8f),(.10f+.55f*ss(-.25f,-.05f,up)*ss(.35f,.0f,up))));}
   c=add(c,em);*tt=s*o->s;*out=c;return 1;}s+=m*.85f;}return 0;}
static Obj faz(int tipo,V o,V fr,V up,float s){Obj b;b.tipo=tipo;b.o=o;b.s=s;V z=norm(fr),x=norm(cross(up,z)),y=cross(z,x);b.x=x;b.y=y;b.z=z;b.br=tipo==1?1.5f:tipo==2?3.2f:1.15f;return b;}
static V na_tela(float x,float y,float z){return add(P,add(mul(F,z),add(mul(R,x),mul(U,y))));}
// ---------- escolha da cena
static int CN;static V VEL; // VEL: quanto a câmera anda em um quadro (rastro)
static V cor(float X,float Y,float jt){V d=norm(add(F,add(mul(R,X),mul(U,Y))));HT=0;float t=1e9f;V c;if(CN==0)c=espaco(P,d,1,1);else if(CN==1)c=campo(mad(P,VEL,-jt),d,&t);else c=relevo(P,d,&t);
 for(int i=0;i<NOB;i++){V k;float u;if(obj1(&OB[i],P,d,CN==0?1e9f:t,&u,&k)){c=k;t=u;HT=9;}}return c;}
static void curva(float*im,int W,int H,V a,V b,float sg,V c){float x,y,X,Y;if(proj(a,W,H,&x,&y)&&proj(b,W,H,&X,&Y))linha(im,W,H,x,y,X,Y,sg,c);}
static int tapas(V z){V dd=sub(z,P),h;float dl=len(dd);float t=saturno(P,mul(dd,1/dl),&h);return t>0&&t<dl;}
// gelo miúdo solto em volta da câmera
static void purpurina(float*im,int W,int H,float K,int N,float cx_,float I0,V q0){float g=1/px;for(int i=0;i<N;i++){V z=v(h01(i,1,9)*cx_-q0.x,h01(i,2,9)*cx_-q0.y,h01(i,3,9)*cx_-q0.z);z.x-=cx_*floorf(z.x/cx_)+cx_/2;z.y-=cx_*floorf(z.y/cx_)+cx_/2;z.z-=cx_*floorf(z.z/cx_)+cx_/2;float w=dot(z,F);if(w<.35f)continue;float x=W*.5f+dot(z,R)/w*g,y=H*.5f-dot(z,U)/w*g;if(x<-20||y<-20||x>W+20||y>H+20)continue;
  float ci=.35f+.65f*powf(.5f+.5f*sinf(S_*(1.5f+3*h01(i,5,9))+i),4),r=(.006f+.010f*h01(i,6,9))/w*g;float I=I0*ci*cl(r/(.7f*K),0,1)*ss(cx_*.5f,cx_*.3f,w);ponto(im,W,H,x,y,cl(r,.75f*K,7*K),mul(v(1.0f,.98f,.94f),I));}}
static void faisca(float*im,int W,int H,float K,float x,float y,float idade,int id,float g){float I=expf(-idade*13)*g;if(I<.02f)return;ponto(im,W,H,x,y,(7+22*idade*6)*K,mul(v(5,4.2f,3.2f),I));for(int j=0;j<11;j++){float a=6.283f*h01(id,j,41),l=(30+150*h01(id,j,42))*K,r0=l*(1-expf(-idade*16)),r1=l*(1-expf(-idade*11))*.6f;linha(im,W,H,x+cosf(a)*r1,y+sinf(a)*r1,x+cosf(a)*r0,y+sinf(a)*r0,1.4f*K,mul(v(4.6f,3.1f,1.6f),I));}}
int main(int ac,char**av){int W=atoi(av[1]),H=atoi(av[2]),f0=atoi(av[3]),f1=atoi(av[4]),stp=atoi(av[5]);TER=carrega("terra.ppm");tabela();facetas();
 static Shot S[64];int ns=0;{FILE*g=fopen(av[6],"r");char ln[512];while(fgets(ln,512,g)){if(ln[0]=='#')continue;float*z=(float*)&S[ns];int k=0;char*tk=strtok(ln," \t\n");while(tk&&k<16){z[k++]=atof(tk);tk=strtok(0," \t\n");}if(k==16)ns++;}fclose(g);}
 float*im=malloc(W*H*12);unsigned char*o=malloc(W*H*3),*mk=malloc(W*H);int w=W/4,h=H/4;float*q=malloc(w*h*12),*q1=malloc(w*h*12),*q2=malloc(w*h*12),*tm=malloc(w*h*12);float K=W/1080.f;
 for(int fr=f0;fr<f1;fr+=stp){float s=fr/30.f;int k=0;while(k<ns-1&&s>=S[k+1].t0-1e-4f)k++;Q=&S[k];MODE=(int)Q->mode;float D=Q->t1-Q->t0;DUR=D;S_=s;TS=s-Q->t0;PROG=cl(TS/D,0,1);float e=PROG*PROG*(3-2*PROG)*.45f+PROG*.55f;
  #define I_(a) mx(Q->a##0,Q->a##1,e)
  A=I_(a);float b=I_(b),c=I_(c),d=I_(d),ee=I_(e),f=I_(f),rd=M_PI/180;px=2*tanf(Q->fov*.5f*rd)/H;V zz=v(0,0,1),z0=v(0,0,0);
  NBO=NBG=NOB=0;SOME=0;VINIL=0;EXR=0;VEL=z0;GIRO=1;DENS=1;MOT=1;POSE=.3f;LUZG=v(1.08f,1.0f,.90f);AMBG=1;RIM=1;NEVOA=1;SEMSAT=MODE==6;TMAX0=230;REL=1;HMAX=3.2f;PSAT=v(1.72f,0,2e-5f);AMBO=v(.20f,.18f,.16f);LUZO=v(1.55f,1.46f,1.34f);GTER=0;float RAIOS=0,expo=1,FL=0;int dia=0;V TR=z0;
  // planos vistos do espaço: a distância, b latitude, c longitude, d rolagem, e longitude do Sol (relativa), f altura do Sol
  if(MODE<20||MODE>=60){CN=0;float R0=Q->a0*powf(Q->a1/Q->a0,e),la=b*rd,lo=c*rd;P=v(R0*cosf(la)*cosf(lo),R0*cosf(la)*sinf(lo),R0*sinf(la));olhar(P,z0,d*rd,zz);float sl=(c+ee)*rd;if(MODE<60)sl=((Q->c0+Q->c1)*.5f+ee)*rd;SUN=norm(v(cosf(sl)*cosf(f*rd),sinf(sl)*cosf(f*rd),sinf(f*rd)));}
  if(MODE==1){ // 20 Terras lado a lado, na frente dos anéis
   V r=norm(v(R.x,R.y,0));V fr_=norm(v(P.x,P.y,0));r=norm(sub(r,mul(fr_,dot(r,fr_))));for(int i=0;i<21;i++){float ap=ss(0,.30f,TS-Q->b0*0-.75f-i*.075f);if(ap<=0)continue;BO[NBO].c=add(add(mul(r,-2.20f+i*.22f),mul(fr_,1.62f)),v(0,0,.16f+.35f*(1-ap)));BO[NBO].r=.106f*ap;BO[NBO++].tipo=0;}GTER=s*.35f+2;}
  if(MODE==3){V al=v(P.x*.12f,P.y*.12f,0);olhar(P,add(al,mul(R,.35f)),d*rd,zz);OB[NOB++]=faz(1,na_tela(-.020f+.03f*(e-.5f),-.062f+.02f*e,mx(.42f,.62f,e)),add(F,add(mul(R,.22f),mul(U,.14f))),add(U,mul(R,.25f*sinf(TS*.8f))),.034f);AMBO=v(.35f,.30f,.24f);}
  if(MODE==4)VINIL=.75f;
  if(MODE==5){V al=v(0,0,0);olhar(P,al,d*rd,zz);}
  if(MODE==6){ // pedaço de gelo dando a volta na Terra
   P=v(A*cosf(b*rd)*cosf(c*rd),A*cosf(b*rd)*sinf(c*rd),A*sinf(b*rd));BO[0].c=z0;BO[0].r=1;BO[0].tipo=0;NBO=1;GTER=1.2f;olhar(P,z0,d*rd,zz);float g=(c-100+390*ss(.10f,.92f,PROG)*1.0f)*rd;TR=v(1.22f*cosf(g),1.22f*sinf(g),.0f);SOME=1;}
  if(MODE==7){ // Cassini no vão entre Saturno e os anéis
   P=v(1.17f*cosf(c*rd),1.17f*sinf(c*rd),mx(.20f,-.02f,e));V ta=v(-sinf(c*rd),cosf(c*rd),0),ra=v(cosf(c*rd),sinf(c*rd),0);olhar(P,add(P,add(ta,add(mul(ra,b),v(0,0,-.30f)))),d*rd,add(zz,mul(ra,.25f)));float z=mx(.0085f,.0140f,e);OB[NOB++]=faz(2,na_tela(mx(-.05f,.10f,e)*z,mx(.10f,-.13f,e)*z,z),add(F,add(mul(U,-.42f),mul(R,.35f))),add(U,mul(R,.3f)),.00105f);AMBO=v(.28f,.23f,.17f);}
  if(MODE==8){ // de frente para a antena, poeira
   P=v(1.17f*cosf(c*rd),1.17f*sinf(c*rd),-.05f);V ta=v(-sinf(c*rd),cosf(c*rd),0),ra=v(cosf(c*rd),sinf(c*rd),0);olhar(P,add(P,add(mul(ta,-1),add(mul(ra,b),v(0,0,.16f)))),d*rd,zz);float z=mx(6.2f,4.6f,e)*1e-3f;OB[NOB++]=faz(2,na_tela(.0002f*sinf(TS),.0005f+.0002f*sinf(TS*.8f),z),norm(add(mul(F,-1),add(mul(R,mx(.75f,.25f,e)),mul(U,mx(.40f,.10f,e))))),U,.00118f);AMBO=v(.24f,.21f,.18f);LUZO=v(1.25f,1.20f,1.12f);}
  if(MODE==9)SOME=ss(.06f,.95f,PROG);
  if(MODE==10||MODE==60){OB[NOB++]=faz(1,na_tela(mx(.05f,-.06f,e),mx(-.055f,.03f,e),mx(.42f,1.5f,e*e)),add(F,add(mul(R,-.30f),mul(U,.22f))),add(U,mul(R,.2f)),.040f);AMBO=v(.30f,.24f,.18f);}
  // planos no meio do gelo (metros): a altura, b rumo, c inclinação, d rolagem, e/f posição
  if(MODE>=20&&MODE<40){CN=1;float hd=b*rd,in=c*rd;V fw=v(cosf(hd)*cosf(in),sinf(hd)*cosf(in),sinf(in));P=v(ee,f,A);V up=fabsf(fw.z)>.97f?v(cosf(hd),sinf(hd),0):zz;olhar(P,add(P,fw),d*rd,up);SUN=norm(v(.42f,-.62f,.40f));}
  if(MODE==20){float z=mx(5.6f,3.6f,e);V pa=na_tela(.15f*sinf(TS*.7f),mx(.55f,.05f,e),z);POSE=1;V fr_=norm(add(mul(F,.55f),add(mul(U,-.5f),mul(R,.5f*sinf(TS*.45f+.4f)))));OB[NOB++]=faz(3,pa,fr_,add(U,mul(R,.35f*sinf(TS*.5f))),1);AMBO=v(.45f,.40f,.34f);TMAX0=300;ZTOPO=4.2f;}
  if(MODE==21){float g=powf(PROG,1.0f);P.z=Q->a0*powf(Q->a1/Q->a0,g*(1.65f-.65f*g));TMAX0=330;}
  if(MODE==22){ // grãos perto do capacete
   OB[NOB++]=faz(3,na_tela(mx(-.16f,.10f,e),-.74f,mx(1.42f,1.18f,e)),add(mul(F,-.72f),add(mul(R,mx(.75f,.35f,e)),mul(U,.10f))),U,1);POSE=.75f;EXA=P;EXB=na_tela(0,0,2.2f);EXR=1.7f;AMBO=v(.30f,.27f,.23f);LUZO=v(1.10f,1.04f,.95f);dia=1;}
  if(MODE==23){BG[0].c=na_tela(1.6f,.6f,19);BG[0].c.z=.8f;BG[0].r=6.2f;BG[0].id=23;BG[0].w=.05f;NBG=1;V as=na_tela(mx(-2.05f,-1.75f,e),mx(-1.2f,-.6f,e),10.6f);OB[NOB++]=faz(3,as,add(mul(F,.7f),mul(R,.7f)),U,1);EXA=P;EXB=BG[0].c;EXR=3.2f;POSE=.6f;AMBO=v(.42f,.38f,.33f);dia=1;}
  if(MODE==24){BG[0].c=v(ee+430*cosf(-.02f+Q->b0*rd),f+430*sinf(-.02f+Q->b0*rd),20);BG[0].c=add(v(Q->e0,Q->f0,30),mul(v(cosf(Q->b0*rd),sinf(Q->b0*rd),0),430));BG[0].r=175;BG[0].id=44;BG[0].w=.012f;NBG=1;NEVOA=0;OB[NOB++]=faz(1,na_tela(mx(-2.0f,3.2f,e),mx(-2.6f,-.4f,e),mx(24,62,e)),add(F,add(mul(R,.45f),mul(U,.10f))),U,1.9f);AMBO=v(.42f,.38f,.33f);}
  if(MODE==25){ // nave a toda contra o plano dos anéis
   float g=PROG;P.z=mx(Q->a0,Q->a1,g*g*.75f+g*.25f);VEL=mul(F,mx(3,9,g));OB[NOB++]=faz(1,na_tela(.25f*sinf(TS*1.3f),-.66f+.12f*sinf(TS*2.1f),mx(6.6f,5.2f,g)),add(F,v(.02f*sinf(TS*3),0,0)),add(U,mul(R,.25f*sinf(TS*1.1f))),1.25f);AMBO=v(.62f,.56f,.46f);TMAX0=330;}
  if(MODE==26){ // grãos batendo na nave
   V tr=v(.012f*sinf(s*61)+.010f*sinf(s*83),0,.012f*sinf(s*71));P=add(P,tr);float z=mx(4.4f,3.5f,e);OB[NOB++]=faz(1,na_tela(.12f,.20f,z),add(mul(F,mx(-.75f,-.45f,e)),add(mul(R,-.75f),mul(U,.12f))),add(U,mul(R,.12f*sinf(TS*2))),1.15f);VEL=mul(norm(sub(OB[0].z,mul(zz,.3f))),2.2f);EXA=P;EXB=OB[0].o;EXR=3;AMBO=v(.50f,.46f,.40f);FL=1;}
  if(MODE==27||MODE==28){ // blocos passando depressa; depois a nave entra no ritmo e eles param
   float v0=MODE==27?1:1-ss(.18f,.80f,PROG);float vm=70;float x=MODE==27?TS*vm:({float a0=0;int N=60;for(int i=0;i<N;i++){float u=PROG*(i+.5f)/N;a0+=(1-ss(.18f,.80f,u))*vm*TS/N;}a0;});P=add(P,mul(v(cosf(b*rd),sinf(b*rd),0),x));VEL=mul(v(cosf(b*rd),sinf(b*rd),0),vm/30*v0*.85f);EXA=v(P.x-60*cosf(b*rd),P.y-60*sinf(b*rd),P.z);EXB=v(P.x+400*cosf(b*rd),P.y+400*sinf(b*rd),P.z);EXR=MODE==27?1.6f:2.1f;
   if(MODE==28){OB[NOB++]=faz(1,na_tela(.12f*sinf(TS*.9f),-.62f+.05f*sinf(TS*1.4f),mx(6.4f,5.4f,e)),add(F,mul(R,mx(0,.45f,e))),add(U,mul(R,.15f*sinf(TS*.8f))),1.05f);MOT=.25f+.9f*v0;}AMBO=v(.45f,.40f,.34f);}
  if(MODE==29){OB[NOB++]=faz(3,na_tela(mx(.25f,-.15f,e),mx(-.25f,.05f,e),mx(4.6f,3.7f,e)),add(mul(F,-.65f),add(mul(R,mx(-.8f,.5f,e)),mul(U,.1f))),add(U,mul(R,.30f*sinf(TS*.35f+.5f))),1);POSE=.9f;GIRO=.35f;EXA=P;EXB=OB[0].o;EXR=1.9f;AMBO=v(.42f,.38f,.33f);dia=1;}
  if(MODE==30){ // dois blocos se encostam
   float g=ss(0,.42f,PROG);float x=mx(1.25f,.0f,g)-.22f*ss(.44f,1,PROG);x=PROG<.42f?mx(.95f,0,PROG/.42f):.16f*(PROG-.42f)/.58f;BG[0].c=na_tela(-.83f-x,.02f,6.2f);BG[1].c=na_tela(.90f+x,.18f,6.3f);BG[0].r=1.42f;BG[1].r=1.30f;BG[0].id=71;BG[1].id=138;BG[0].w=.05f;BG[1].w=-.06f;NBG=2;EXA=P;EXB=na_tela(0,0,7);EXR=3.0f;GIRO=.4f;dia=1;}
  if(MODE==31){ // descida através da camada
   P.z=mx(Q->a0,Q->a1,PROG);float az=(b+0)*rd;P.x=-4.6f*cosf(az);P.y=-4.6f*sinf(az);V as=v(0,0,mx(Q->e0,Q->e1,PROG));olhar(P,add(as,v(0,0,.15f)),d*rd,zz);OB[NOB++]=faz(3,as,add(mul(F,mx(.8f,-.5f,e)),mul(R,.6f)),v(.08f*sinf(TS),0,1),1);POSE=.85f;EXA=v(0,0,-30);EXB=v(0,0,30);EXR=1.5f;V a2=P;(void)a2;NBG=0;AMBO=v(.42f,.38f,.33f);dia=1;DENS=.85f;SUN=norm(v(.42f,-.62f,.62f));}
  if(MODE==32){SUN=norm(v(cosf(b*rd)*.55f,sinf(b*rd)*.55f,.62f));RAIOS=1;AMBG=.50f;NEVOA=.15f;RIM=.30f;OB[NOB++]=faz(3,na_tela(mx(-.7f,-.35f,e),mx(-1.45f,-1.15f,e),5.4f),add(F,mul(U,.5f)),add(U,mul(F,-.6f)),1);POSE=1;AMBO=v(.20f,.18f,.17f);LUZO=v(1.2f,1.1f,1.0f);dia=1;DENS=1.25f;TMAX0=160;}
  if(MODE==33){float sp=TS*9;P.x+=sp*cosf(b*rd);P.y+=sp*sinf(b*rd);VEL=mul(v(cosf(b*rd),sinf(b*rd),0),.15f);TMAX0=330;SUN=norm(v(.35f,.80f,.34f));}
  // relevo (km): a altura, b rumo, c inclinação, d rolagem, e/f posição
  if(MODE>=40&&MODE<60){CN=2;float hd=b*rd,in=c*rd;V fw=v(cosf(hd)*cosf(in),sinf(hd)*cosf(in),sinf(in));P=v(ee,f,A);olhar(P,add(P,fw),d*rd,zz);}
  if(MODE==40){REL=1;HMAX=2.75f;SUN=norm(v(.62f,.62f,.27f));PSAT=v(1.95f,0,1e-4f);OB[NOB++]=faz(4,v(.55f,-2.2f,0),v(1,0,0),zz,.828f);AMBO=v(.5f,.5f,.6f);}
  if(MODE==41){REL=2;HMAX=4.2f;SUN=norm(v(-.62f,-.55f,.30f));PSAT=v(2.26f,0,1e-4f);LUAP=v(0,0,0);LUAR_=7.5f;}
  int n=CN==0?4:2;if(MODE==27||MODE==28||MODE==25)n=4;if(MODE==26)n=3;
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){V c=v(0,0,0);int ht=0;for(int j=0;j<n;j++){float jx=n==4?(j&1?.625f:.125f)+(j>1?.25f:0):n==3?(j+.5f)/3:(j&1?.75f:.25f),jy=n==4?(j>1?.75f:.25f)+(j&1?.125f:-.125f):n==3?(j==0?.5f:j==1?.17f:.83f):(j&1?.25f:.75f);float jt=(j+h01(x,y,(fr&15)*4))/n;V g=cor((x+jx-W*.5f)*px,(H*.5f-(y+jy))*px,jt);ht+=HT;c=add(c,mul(v(fminf(g.x,9),fminf(g.y,9),fminf(g.z,9)),1.f/n));}float*z=im+(y*W+x)*3;z[0]=c.x;z[1]=c.y;z[2]=c.z;mk[y*W+x]=ht>=9?2:ht*2<=n;}
  if(CN==1&&len(VEL)>.25f){ // rastro: tira o granulado do fundo borrado, sem mexer na nave
   float vl=cl(len(VEL)/1.2f,0,1);float*c1=malloc(W*H*12),*c2=malloc(W*H*12);memcpy(c1,im,W*H*12);blur(c1,c2,W,H,1.9f*K);
   #pragma omp parallel for
   for(int i=0;i<W*H;i++)if(mk[i]!=2)for(int c=0;c<3;c++)im[i*3+c]=mx(im[i*3+c],c1[i*3+c],vl);free(c1);free(c2);}
  float X,Y;
  if(RAIOS>0&&proj(add(P,mul(SUN,1000)),W,H,&X,&Y)){ // luz vazando pelas frestas: borrão radial a partir do Sol, só do que é céu aberto
   #pragma omp parallel for
   for(int y=0;y<h;y++)for(int x=0;x<w;x++){float a=0;for(int j=0;j<4;j++)for(int i=0;i<4;i++)a+=mk[(y*4+j)*W+x*4+i]==1;float dx=(x*4+2-X)/W,dy=(y*4+2-Y)/W,r=dx*dx+dy*dy;a=a/16*(1.0f*expf(-r*22)+.055f*expf(-r*3.0f));q[(y*w+x)*3]=a;}
   #pragma omp parallel for
   for(int y=0;y<h;y++)for(int x=0;x<w;x++){float a=0,wt=0,X4=X/4,Y4=Y/4;for(int i=0;i<70;i++){float u=(i+h01(x,y,5))/70*.92f,g=1-u*.75f;int xx=(int)(x+(X4-x)*u),yy=(int)(y+(Y4-y)*u);wt+=g;if(xx<0||yy<0||xx>=w||yy>=h)continue;a+=g*q[(yy*w+xx)*3];}q1[(y*w+x)*3]=a/wt;q1[(y*w+x)*3+1]=q1[(y*w+x)*3+2]=0;}
   blur(q1,tm,w,h,1.2f);
   #pragma omp parallel for
   for(int y=0;y<H;y++)for(int x=0;x<W;x++){float gx=cl((x+.5f)/4-.5f,0,w-1.001f),gy=cl((y+.5f)/4-.5f,0,h-1.001f);int i=gx,j=gy;gx-=i;gy-=j;float a=L(L(q1[(j*w+i)*3],q1[(j*w+i+1)*3],gx),L(q1[((j+1)*w+i)*3],q1[((j+1)*w+i+1)*3],gx),gy);float*z=im+(y*W+x)*3;float dx=(x-X)/W,dy=(y-Y)/W,r=dx*dx+dy*dy,sk=mk[y*W+x]==1?(2.4f*expf(-r*160)+.30f*expf(-r*6)):0;a=a*.95f+sk;z[0]+=a*1.0f;z[1]+=a*.86f;z[2]+=a*.64f;}}
  if(dia)purpurina(im,W,H,K,MODE==22?5200:1500,MODE==22?6:9,MODE==22?1.5f:.8f,v(P.x+TS*.10f,P.y-TS*.06f,P.z+TS*.05f));
  if(MODE==5){ // blocos em órbita: os de dentro giram mais depressa
   for(int i=0;i<34;i++){float r=1.29f+.96f*(i+.5f)/34+.012f*h01(i,2,31);if(r>1.945f&&r<2.03f)continue;float w_=1.15f*powf(r,-1.5f)*1.6f,a0=6.2832f*h01(i,1,31)+w_*TS+w_*3;int N=70;float ab=(.55f+.9f*h01(i,3,31));V an=z0;int ok=0;for(int j=0;j<=N;j++){float a=a0-ab*j/N;V z=v(r*cosf(a),r*sinf(a),.002f);int vis=!tapas(z);if(ok&&vis)curva(im,W,H,an,z,(2.1f-1.3f*j/N)*K,mul(v(1.0f,1.75f,2.5f),1.0f*p2(1-(float)j/N)));an=z;ok=vis;}V z=v(r*cosf(a0),r*sinf(a0),.002f);if(!tapas(z)&&proj(z,W,H,&X,&Y)){ponto(im,W,H,X,Y,4.2f*K,v(2.6f,3.0f,3.4f));}}}
  if(MODE==6){int N=150;float g=atan2f(TR.y,TR.x);float ab=390*rd*ss(.10f,.92f,PROG);if(ab>6.1f)ab=6.1f;V an=z0;int ok=0;for(int j=0;j<=N;j++){float a=g-ab*j/N;V z=v(1.22f*cosf(a),1.22f*sinf(a),0);V dd=sub(z,P);float dl=len(dd),t=esfera(P,mul(dd,1/dl),z0,1,0);int vis=!(t>0&&t<dl);if(ok&&vis)curva(im,W,H,an,z,(3.6f-2.3f*j/N)*K,mul(v(.9f,1.9f,3.0f),1.25f*(1-.85f*j/N)));an=z;ok=vis;}
   {V dd=sub(TR,P);float dl=len(dd),t=esfera(P,mul(dd,1/dl),z0,1,0);if(!(t>0&&t<dl)&&proj(TR,W,H,&X,&Y)){float re=.105f; // o próprio bloco
     V pz=P;int rr=(int)(re/(dot(sub(TR,P),F)*px))+3;for(int y=(int)Y-rr;y<=(int)Y+rr;y++)for(int x=(int)X-rr;x<=(int)X+rr;x++)if(x>=0&&y>=0&&x<W&&y<H){V dq=norm(add(F,add(mul(R,(x+.5f-W*.5f)*px),mul(U,(H*.5f-y-.5f)*px))));Hit ht={1e9f,z0,0,1};if(rocha(pz,dq,TR,re,23,1.2f,&ht,2)){float l=cl(dot(ht.n,SUN),0,1);float*z=im+(y*W+x)*3;z[0]=.10f+1.9f*l;z[1]=.12f+1.85f*l;z[2]=.16f+1.75f*l;}}}}}
  if(MODE==8||MODE==7){int N=MODE==8?34:0;for(int i=0;i<N;i++){float per=.9f+.5f*h01(i,1,45),u=s/per+h01(i,2,45);int sl=(int)floorf(u);float id=(u-sl)*per;float a=6.283f*h01(i,sl,46),r=sqrtf(h01(i,sl,47))*.88f;Obj*ob=&OB[0];V z=add(ob->o,mul(add(add(mul(ob->x,r*cosf(a)),mul(ob->y,r*sinf(a))),mul(ob->z,.24f*r*r+.03f)),ob->s));if(proj(z,W,H,&X,&Y)&&h01(i,sl,48)<.5f){float I=expf(-id*9);ponto(im,W,H,X,Y,(2.4f+12*id)*K,mul(v(3.6f,2.8f,1.8f),I));}}
   ZMIN=.6f;riscos(im,W,H,MODE==8?26:16,MODE==8?.55f:.30f,v(1.3f,1.05f,.75f),MODE==8?mul(F,1):norm(add(F,mul(U,-.5f))),MODE==8?1:-1);}
  if(FL>0){Obj*ob=&OB[0];ZMIN=.5f;for(int i=0;i<15;i++){float per=.42f+.30f*h01(i,1,45),u=TS/per+h01(i,2,45);int sl=(int)floorf(u);float id=(u-sl)*per;if(TS-id<.15f)continue;float zl=mx(-.9f,1.15f,h01(i,sl,46)),a=(h01(i,sl,47)-.5f)*2.4f+1.2f*0;float rr=mx(.36f,.12f,ss(-.1f,1.35f,zl));V lo=v(rr*sinf(a)*(dot(ob->x,F)>0?-1:1),rr*cosf(a)*.82f,zl);if(h01(i,sl,49)<.3f)lo=v((h01(i,sl,50)<.5f?-1:1)*.64f,.10f,mx(-1,-.1f,h01(i,sl,46)));V z=add(ob->o,mul(add(add(mul(ob->x,lo.x),mul(ob->y,lo.y)),mul(ob->z,lo.z)),ob->s));if(proj(z,W,H,&X,&Y))faisca(im,W,H,K,X,Y,id,i*31+sl,.55f+.6f*h01(i,sl,52));}
   V dr=mul(ob->z,-1);float g=1/px;for(int i=0;i<260;i++){float u=TS*(5.5f+3*h01(i,4,44))+h01(i,1,44);int sl=(int)floorf(u);u-=sl;V z=add(ob->o,add(mul(dr,mx(-9,7,u)),add(mul(ob->x,(h01(i,sl,42)-.5f)*7),mul(ob->y,(h01(i,sl,43)-.5f)*8))));V z2=mad(z,dr,-.9f);(void)g;if(dot(sub(z,P),F)>.8f&&dot(sub(z2,P),F)>.8f)curva(im,W,H,z,z2,1.1f*K,mul(v(1.2f,1.15f,1.05f),.42f));}}
  if(MODE==30){float z=(PROG-.42f)*D;if(z>0)for(int i=0;i<240;i++){V c0=na_tela(.04f,.10f,5.4f);V u=v(h01(i,1,53)-.5f,h01(i,2,53)-.5f,h01(i,3,53)-.5f);u=norm(add(mul(R,u.x*.6f),add(mul(U,u.y*1.7f),mul(F,u.z-.35f))));V g=mad(c0,u,.18f+.32f*z*(.3f+h01(i,4,53)));if(proj(g,W,H,&X,&Y))ponto(im,W,H,X,Y,(1.2f+1.8f*h01(i,5,53))*K,mul(v(1.25f,1.18f,1.05f),.9f*expf(-z*.45f)));}}
  if(MODE==11){ // gelo escorrendo dos anéis para o planeta
   for(int i=0;i<2600;i++){float r0=1.24f+.62f*powf(h01(i,1,55),1.5f),lo=6.2832f*h01(i,2,55)+TS*.10f,sg=h01(i,3,55)<.5f?-1:1,la1=(24+22*h01(i,4,55))*rd,per=2.0f+1.6f*h01(i,5,55),u=TS/per+h01(i,6,55);u-=floorf(u);V an=z0;int ok=0;for(int j=0;j<=12;j++){float x=cl(u*1.25f-j*.0095f,0,1);float la=sg*la1*powf(x,1.15f),r=mx(r0,.985f,x*x*.6f+x*.4f);V z=v(r*cosf(la)*cosf(lo),r*cosf(la)*sinf(lo),r*sinf(la)*.93f);int vis=!tapas(z);if(ok&&vis&&x<1&&x>0)curva(im,W,H,an,z,(1.35f-.05f*j)*K,mul(v(.85f,1.30f,1.9f),.62f*(.4f+h01(i,7,55))*(1-j/13.f)*ss(0,.10f,x)));an=z;ok=vis;}}}
  // Sol aparecendo por trás do planeta
  if((MODE==10||MODE==12||MODE==60)&&proj(add(P,mul(SUN,1000)),W,H,&X,&Y)){V hh;if(saturno(P,SUN,&hh)<0)brilho(im,W,H,X,Y,2.2f,K,v(1.5f,1.25f,.95f));}
  if(expo!=1)for(int i=0;i<W*H*3;i++)im[i]*=expo;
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
