// Modelo de fogo, luz, folhagem e câmera: cone de lava à noite, com a lava chegando na água.
// Usa ferramentas/materiais.h + formas.h + luz.h + camera.h + fogo.h. Só exemplo, não é vídeo publicado.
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
#include "../../ferramentas/luz.h"
#include "../../ferramentas/camera.h"
#include "../../ferramentas/fogo.h"
typedef struct{float t0,t1,mode,a0,a1,b0,b1,c0,c1,d0,d1,e0,e1,f0,f1,fov;}Shot;
static float TS;static V CAM;
#define CONE_Z .9f
// ---------- terreno: costa de basalto que desce para a água (y = 0, margem perto de z = -1.7)
static inline float canal(float z){return .10f+.26f*sinf(z*1.25f+.4f)*ss(1.1f,-.2f,z);}
static inline float lava_m(float x,float z,float*c){float w=mx(.13f,.27f,ss(.6f,-1.6f,z))+.05f*(noise(v(x*3,2,z*4))-.5f),d=fabsf(x-canal(z));if(c)*c=d/w;return ss(w,w*.72f,d)*ss(-2.05f,-1.86f,z)*ss(.95f,.55f,z);}
static float chao(float x,float z){float s=z+1.75f+.25f*sinf(x*1.7f+1)+.30f*(noise(v(x*.9f,3,z*.9f))-.5f);float h=(s>0?.105f*s:.28f*s);
 float r=sqrtf(x*x*.92f+(z-CONE_Z)*(z-CONE_Z)),rr=r*(1+.16f*(noise(v(x*2.4f,7,z*2.4f))-.5f));h+=1.02f*expf(-powf(rr/.66f,1.7f))-.62f*expf(-(r*r)/(.20f*.20f));
 h+=.14f*(noise(v(x*1.9f,9,z*1.9f))-.5f)*ss(-2.4f,-1,z)+fm_cordas(x,z,.35f+.5f*noise(v(x*.5f,1,z*.5f)),.042f)*ss(-.02f,.05f,h);
 float c,m=lava_m(x,z,&c);h-=m*.055f;h+=.050f*expf(-(c-1.18f)*(c-1.18f)*26)*ss(-2,-1.5f,z)*ss(.9f,.4f,z);return h;}
static float mapa(V p){float h=p.y-chao(p.x,p.z),r=h*.62f;if(h<.40f&&p.y>-.25f){float id,c=9;lava_m(p.x,p.z,&c);if(c>1.35f){float a=mt_pedras(v(p.x,h,p.z),.34f,.42f,23,&id);r=fminf(r,a*.72f);float b=mt_pedras(v(p.x+.1f,h,p.z+.05f),.115f,.55f,57,&id);r=fminf(r,b*.72f);}}return r;}
static float marcha(V p,V d,float t,float tm,int n){for(int i=0;i<n&&t<tm;i++){float s=mapa(mad(p,d,t));if(s<.0006f*t+.0003f)return t;t+=s;}return -1;}
static V normal(V p,float e){V a=v(1,-1,-1),b=v(-1,-1,1),c=v(-1,1,-1),f=v(1,1,1);return norm(add(add(mul(a,mapa(mad(p,a,e))),mul(b,mapa(mad(p,b,e)))),add(mul(c,mapa(mad(p,c,e))),mul(f,mapa(mad(p,f,e))))));}
// ---------- calor: a lava corre pelo canal; placas de crosta esfriam primeiro nas bordas finas
static float temperatura(V p){float x=p.x,z=p.z,c,m=lava_m(x,z,&c),T=0;if(m>.01f){float u=z-p.y*1.05f+TS*.11f; // comprimento ao longo da descida: não estica na parte íngreme. Velocidade igual em toda a largura: se o meio correr mais, o desenho vira listra com o tempo
  V q=v(x*8.5f,0,u*6.8f);q=add(q,mul(v(noise(v(x*5,1,u*5))-.5f,0,noise(v(x*5,5,u*5))-.5f),.9f));float d2,id,d=mt_celula(q,&d2,&id),e2,g=mt_celula(mul(q,2.7f),&e2,0),jov=ss(.75f,-.3f,z),fenda=fmaxf(ss(.17f,.02f,d2-d),.62f*ss(.10f,.0f,e2-g));
  float placa=fg_esfria(1500,740,1.1f+4.5f*id*(1.25f-jov)+2.2f*(1-jov),.034f+.10f*(d2-d));placa+=70*(noise(v(x*30,2,u*24))-.5f);T=mx(placa,1500-90*(1-jov),fenda*.95f);T-=260*ss(.60f,1.02f,c);T*=ss(0,.35f,m);}
 float r=sqrtf(x*x+(z-CONE_Z)*(z-CONE_Z));if(r<.34f){float n=fbm(v(x*7,TS*.7f,z*7),3);T=fmaxf(T,(1560+190*(n-.5f))*ss(.27f,.13f,r+.05f*n));}
 if(c<2.1f&&z<.8f&&z>-1.9f)T=fmaxf(T,(fg_brasa(mul(p,1.6f),TS)-60)*ss(2.1f,1.15f,c)*ss(.50f,.60f,noise(mul(p,23))));return T;}
// ---------- luzes, céu e folhas
static Lamp LP[6];static Ceu CE;static Folha FO[26];static int NF;static V LUA;
static void monta(void){float T0=fg_tremula(TS,1),T1=fg_tremula(TS,2);LP[0]=fg_luz(v(0,1.12f,CONE_Z-.02f),1500,3.4f*T0);float zz[4]={.42f,-.25f,-.95f,-1.6f};for(int i=0;i<4;i++){float x=canal(zz[i]);LP[1+i]=fg_luz(v(x,chao(x,zz[i])+.17f,zz[i]),1420-40*i,(.62f-.05f*i)*(i&1?T0:T1));}
 LUA=norm(v(.62f,.50f,.60f));CE.zenite=v(.0045f,.0085f,.021f);CE.horizonte=v(.020f,.030f,.058f);CE.chao=v(.004f,.005f,.009f);CE.sol=mul(lz_kelvin(9000),.16f);CE.dsol=LUA;CE.disco=0;
 NF=0;for(int g=0;g<4;g++){V b=g==0?v(-.52f,0,-2.02f):g==1?v(.74f,0,-1.72f):g==2?v(-1.05f,0,-1.05f):v(1.30f,0,-.55f);b.y=chao(b.x,b.z)-.01f;int n=g<2?7:5;for(int i=0;i<n;i++){float a=6.283f*(i+.6f*h01(i,g,3))/n,inc=.55f+.35f*h01(i,g,5),vento=.045f*sinf(TS*1.5f+i*1.9f+g*2)+.03f*sinf(TS*3.7f+i);V d=norm(v(cosf(a)*.75f+vento,inc+.35f,sinf(a)*.75f));V l=norm(cross(d,norm(v(-sinf(a)*.25f,1,cosf(a)*.25f))));Folha f={b,d,l,(.42f+.24f*h01(i,g,7))*(g<2?1.0f:.9f),.125f,.16f*(h01(i,g,9)-.5f)*2,0,h01(i,g,11)};FO[NF++]=f;}}}
static V estrelas(V d){float r=0;if(d.y>.02f){float s=190;int a=(int)floorf(d.x*s),b=(int)floorf(d.y*s),c=(int)floorf(d.z*s);float h=h01(a,b,c);if(h>.9972f){V q=v(d.x*s-a-.5f,d.y*s-b-.5f,d.z*s-c-.5f);r=(.25f+1.2f*h01(a,b,c+9))*expf(-dot(q,q)*9);}}float n=fbm(v(d.x*2.2f+4,d.y*2.2f,d.z*2.2f),4);return add(mul(v(.9f,.95f,1.1f),r*.85f),mul(v(.020f,.024f,.044f),ss(.45f,.80f,n)*ss(0,.3f,d.y)));}
static V fundo(V d){return add(lz_ceu(&CE,d),estrelas(d));}
static float dens(V q){V b=v(0,.95f,CONE_Z);float r=.85f*fg_fumaca(q,b,2.9f,.17f,.55f,TS);V m=v(canal(-1.8f),0,-1.86f);float s,vp;s=fmodf(TS+1.6f,3.4f);fg_tempera(s,&vp);r+=(1.0f+1.5f*vp)*fg_fumaca(q,m,.95f,.17f,.40f,TS+7);if(q.y<.4f)r+=.10f*cl((fbm(v(q.x*1.3f+TS*.08f,q.y*3,q.z*1.3f),3)-.44f)*4,0,1)*expf(-fmaxf(q.y,0)*8);return r;}
static V luz_ponto(Mat a,V p,V n,V d,float t,int nivel){float oc=lz_oclusao(mapa,p,n,.16f),sl[5];V o=mad(p,n,.004f+.0005f*t);for(int i=0;i<5;i++){V l=sub(LP[i].p,p);float r=len(l);l=mul(l,1/r);float s=1;if(dot(n,l)<=0)s=0;else if(i==0||(r<1.6f&&!nivel))s=lz_sombra(mapa,o,l,r-.12f,.12f,i==0?22:12);else s=.55f+.45f*oc;sl[i]=s;}
 V cima=mul(CE.zenite,2.6f),baixo=v(.010f,.006f,.005f);V c=mt_ilumina(a,p,n,d,0,0,0,LP,5,sl,cima,baixo,oc);
 float sm=nivel?1:lz_sombra(mapa,o,LUA,3,.10f,16);V lua=mul(lz_kelvin(9500),.115f*sm);c=add(c,mul(had(add(mul(a.cor,cl(dot(n,LUA),0,1)),v(.30f*mt_ggx(n,LUA,mul(d,-1),a.rug)*cl(dot(n,LUA),0,1),.30f*mt_ggx(n,LUA,mul(d,-1),a.rug)*cl(dot(n,LUA),0,1),.30f*mt_ggx(n,LUA,mul(d,-1),a.rug)*cl(dot(n,LUA),0,1))),lua),1));
 c=add(c,mul(lz_kelvin(9500),.055f*lz_contorno(n,d,LUA,3)*oc*sm));return c;}
static V sombreia(V p,V d,float t,int nivel){V n=normal(p,fmaxf(.0010f,t*.0008f));float dist=len(sub(p,CAM)),T=temperatura(p);Mat a=mt_material(MT_ROCHA,p);float tom=fbm(mul(p,2.3f),3);a.cor=mul(mixv(v(.032f,.031f,.034f),v(.085f,.074f,.068f),tom),.7f+.7f*noise(mul(p,33)));a.rug=.34f+.40f*noise(mul(p,12));a.forca=.026f;
 float ferro=fm_ferrugem(mul(p,.7f));a.cor=mixv(a.cor,v(.115f,.050f,.024f),ferro*.40f);float alt=p.y,w=lz_poca(p.x,p.z,alt,.055f)*(T<700?1:0);if(n.y<.80f)w*=.35f;float umid=ss(.32f,.06f,alt)*.55f;lz_molha(&a,fmaxf(w,umid*(T<700)));
 if(a.forca>0&&dist<9)n=mt_relevo(MT_ROCHA,p,n,a.forca*(1-.7f*ss(2,9,dist)),fmaxf(.0012f,dist*.0008f));if(w>.3f)n=norm(mixv(n,mt_ondas(p.x*2,p.z*2,TS,.012f),w));if(dot(n,d)>0)n=norm(mad(n,d,-1.05f*dot(n,d)));
 V c=luz_ponto(a,p,n,d,t,nivel);if(T>650)c=add(c,mul(fg_corpo_negro(T),.92f+.16f*noise(mul(p,60))));
 if(w>.45f&&!nivel){V r=lz_espelho(d,n);if(r.y<.03f){r.y=.03f;r=norm(r);}float t2=marcha(mad(p,n,.01f),r,.02f,6,46);V e=t2>0?sombreia(mad(p,r,t2),r,t+t2,1):fundo(r);c=add(c,mul(e,mt_fresnel_agua(-dot(d,n),1.33f)*w));}
 return c;}
static V cena(V p,V d,float*zz){float tw=(d.y<-1e-4f&&p.y>0)?-p.y/d.y:1e9f,ts=marcha(p,d,.02f,14,150),t=14;V c;
 if(ts>0&&ts<tw){c=sombreia(mad(p,d,ts),d,ts,0);t=ts;}
 else if(tw<14){t=tw;V q=mad(p,d,tw);float ag=.075f*(1-.75f*ss(2,10,tw));V n=mt_ondas(q.x*1.3f,q.z*1.3f,TS,ag),r=lz_espelho(d,n);if(r.y<.02f){r.y=.02f;r=norm(r);}float f=mt_fresnel_agua(-dot(d,n),1.33f),t2=marcha(mad(q,n,.01f),r,.02f,8,70);V e=t2>0?sombreia(mad(q,r,t2),r,tw+t2,1):fundo(r);V fd=v(.0016f,.0030f,.0045f),u;
  if(mt_refrata(d,n,1/1.33f,&u)){float t3=marcha(q,u,.01f,1.4f,34);if(t3>0)fd=add(fd,had(sombreia(mad(q,u,t3),u,tw+t3,1),mt_absorve(v(3.2f,1.5f,1.2f),t3)));}
  c=add(mul(fd,1-f),mul(e,f));}
 else c=fundo(d);
 {float T=lz_nevoa(p,d,t<13.9f?t:9,.030f,1.1f);c=add(mul(c,T),mul(v(.030f,.026f,.034f),1-T));}
 V n;float nv;int k;float tf=fm_folhas(p,d,FO,NF,t,&n,&nv,&k);if(tf>0){V q=mad(p,d,tf);V alb=mixv(mixv(v(.016f,.110f,.020f),v(.034f,.150f,.024f),FO[k].tom),v(.07f,.16f,.05f),nv*.6f);Mat a={alb,.42f,0,0,v(0,0,0)};float sl[5]={1,1,1,1,1};c=mt_ilumina(a,q,n,d,0,0,0,LP,5,sl,mul(CE.zenite,3),v(.006f,.005f,.004f),.8f);
  for(int i=0;i<5;i++){V l=sub(LP[i].p,q);float r=len(l);l=mul(l,1/r);c=add(c,lz_translucida(alb,n,d,l,mul(LP[i].cor,lz_queda(r)*.42f),.70f));}c=add(c,lz_translucida(alb,n,d,LUA,mul(lz_kelvin(9500),.34f),.6f));c=add(c,mul(lz_kelvin(9500),.05f*lz_contorno(n,d,LUA,2)));t=tf;}
 *zz=t;return c;}
static Cam camera(const Shot*Q,float e,V*ant){Cam c;V cone=v(0,.80f,CONE_Z),lav=v(canal(-.7f),.34f,-.7f);int m=(int)Q->mode;
 static const V VOO[5]={{-1.55f,.34f,-4.6f},{-.95f,.27f,-3.3f},{-.10f,.36f,-2.25f},{.62f,.62f,-1.05f},{.95f,1.30f,-.10f}};
 if(m==10)c=cm_voo(VOO,5,v(0,.80f,CONE_Z),.92f,Q->fov,mx(Q->a0,Q->a1,cm_suave(e)));
 else if(m==7){c=cm_lateral(v(Q->a0,Q->b0,Q->c0),v(.06f,Q->d0,.4f),Q->fov,.22f,e);c=cm_troca_foco(c,Q->e0,Q->e1,e);}
 else if(m==5)c=cm_orbita(v(.05f,Q->d0,.10f),Q->a0,Q->b0,Q->c0,Q->c1,Q->fov,e);
 else if(m==6)c=cm_vertigem(v(Q->a0,Q->b0,Q->c0),cone,Q->fov,Q->e1,e);
 else if(m==8){c=cm_chicote(v(Q->a0,Q->b0,Q->c0),lav,v(-1.9f,1.3f,3),Q->fov,e);}
 else {c=cm_revela(v(Q->a0,Q->b0,Q->c0),v(.05f,mx(Q->d0,Q->d1,cm_suave(e)),.3f),Q->fov,v(Q->a1,Q->b1,Q->c1),e);}
 (void)ant;return c;}
int main(int ac,char**av){int W=atoi(av[1]),H=atoi(av[2]),f0=atoi(av[3]),f1=atoi(av[4]),stp=atoi(av[5]);(void)ac;
 static Shot S[64];int ns=0;{FILE*g=fopen(av[6],"r");char ln[512];while(fgets(ln,512,g)){if(ln[0]=='#')continue;float*z=(float*)&S[ns];int k=0;char*tk=strtok(ln," \t\n");while(tk&&k<16){z[k++]=atof(tk);tk=strtok(0," \t\n");}if(k==16)ns++;}fclose(g);}
 size_t N=(size_t)W*H;float*im=malloc(N*12),*z=malloc(N*4),*z2=malloc(N*4),*im2=malloc(N*12);unsigned char*o=malloc(N*3);int w=W/2,h=H/2;float*vp=malloc((size_t)w*h*12),*vt=malloc((size_t)w*h*12),*tm=malloc((size_t)w*h*12);
 for(int fr=f0;fr<f1;fr+=stp){float s=fr/30.f;int k=0;while(k<ns-1&&s>=S[k+1].t0-1e-4f)k++;Shot*Q=&S[k];float e=cl((s-Q->t0)/(Q->t1-Q->t0),0,1);TS=s;monta();
  Cam c=camera(Q,e,0);cm_mao(&c,s,.0035f);CAM=c.P;V P=c.P,F,R,U;cm_eixos(&c,&F,&R,&U);float px=2*tanf(c.fov*.5f*M_PI/180)/H,ab=Q->f0;
  #define RAIO(X,Y) norm(add(F,add(mul(R,((X)-W*.5f)*px),mul(U,(H*.5f-(Y))*px))))
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){V d=RAIO(x+.5f,y+.5f);float t;V q=cena(P,d,&t);int i=y*W+x;im[i*3]=q.x;im[i*3+1]=q.y;im[i*3+2]=q.z;z[i]=t*dot(d,F);}
  memcpy(im2,im,N*12);memcpy(z2,z,N*4);
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){int i=y*W+x;float a=0;int vz[4]={i-1,i+1,i-W,i+W};
   #define TM(j) ((im2[(j)*3]+im2[(j)*3+1])/(.35f+im2[(j)*3]+im2[(j)*3+1]))
   for(int q=0;q<4;q++){a=fmaxf(a,fabsf(TM(i)-TM(vz[q])));if(fabsf(z2[i]-z2[vz[q]])>.06f*z2[i])a=1;}
   if(a>.075f){float sx[3]={.25f,.85f,.6f},sy[3]={.8f,.55f,.15f};V m=v(fminf(im2[i*3],9),fminf(im2[i*3+1],9),fminf(im2[i*3+2],9));for(int q=0;q<3;q++){float t;V b=cena(P,RAIO(x+sx[q],y+sy[q]),&t);m=add(m,v(fminf(b.x,9),fminf(b.y,9),fminf(b.z,9)));}im[i*3]=m.x*.25f;im[i*3+1]=m.y*.25f;im[i*3+2]=m.z*.25f;}}
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=0;y<h;y++)for(int x=0;x<w;x++){int X=x*2+1,Y=y*2+1;V d=RAIO(X,Y);float t=z[Y*W+X]/dot(d,F),T;V q=mt_vapor(P,d,.25f,fminf(t,7.5f),34,h01(x,y,fr),dens,v(.030f,.036f,.054f),LP,5,&T);int i=(y*w+x)*3;vp[i]=q.x;vp[i+1]=q.y;vp[i+2]=q.z;vt[i]=vt[i+1]=vt[i+2]=T;}
  mt_borra(vp,tm,w,h,W/1080.f*1.8f);mt_borra(vt,tm,w,h,W/1080.f*1.8f);
  #pragma omp parallel for
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){float gx=cl((x+.5f)*.5f-.5f,0,w-1.001f),gy=cl((y+.5f)*.5f-.5f,0,h-1.001f);int i=gx,j=gy;gx-=i;gy-=j;for(int q=0;q<3;q++){
    #define BL(a) L(L(a[(j*w+i)*3+q],a[(j*w+i+1)*3+q],gx),L(a[((j+1)*w+i)*3+q],a[((j+1)*w+i+1)*3+q],gx),gy)
    float*u=&im[(y*W+x)*3+q];*u=*u*BL(vt)+BL(vp);}}
  {Jato J={v(0,.98f,CONE_Z),v(.03f,1,-.10f),.34f,1.6f,3.9f,1.9f,4.2f,1540,430,17};fg_faiscas(im,z,W,H,&J,s,chao,P,F,R,U,px,.0062f);
   Jato B={v(canal(-1.8f),.05f,-1.84f),v(0,1,-.3f),.8f,.5f,1.5f,.9f,3.6f,1380,70,91};fg_faiscas(im,z,W,H,&B,s,chao,P,F,R,U,px,.0034f);}
  {Foco K[4];int n=0;V a[3]={{0,1.35f,CONE_Z},{canal(-.3f),.62f,-.3f},{canal(-1.3f),.42f,-1.3f}};for(int i=0;i<3;i++){V q=sub(a[i],P);float zz=dot(q,F);if(zz<.3f)continue;K[n].x=W*.5f+dot(q,R)/(zz*px);K[n].y=H*.5f-dot(q,U)/(zz*px);K[n].r=(i?.34f:.42f)/(zz*px);K[n].f=(i?4.f:5.5f)*W/1080.f;n++;}fg_ar_quente(im,W,H,K,n,s);}
  mt_foco(im,z,W,H,c.foco,ab*W/1080.f,28*W/1080.f);
  if((int)Q->mode==8||(int)Q->mode==10){float de=1/(30.f*(Q->t1-Q->t0));Cam g=camera(Q,cl(e+de,0,1),0),g0=camera(Q,cl(e,0,1),0);V a=mad(g0.P,norm(sub(g0.al,g0.P)),3),q=sub(a,g.P),F2,R2,U2;cm_eixos(&g,&F2,&R2,&U2);float zz=dot(q,F2);if(zz>.1f)cm_borrao(im,W,H,dot(q,R2)/(zz*px)*.5f,-dot(q,U2)/(zz*px)*.5f);}
  Cor cg=FG_COR_NOITE;cg.expo=1.35f;mt_final(im,o,W,H,cg,fr);fwrite(o,1,N*3,stdout);fflush(stdout);}
 return 0;}
