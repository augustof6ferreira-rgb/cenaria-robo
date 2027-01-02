// As luzes de Phoenix, 13/03/1997: relevo real do Arizona (USGS), vale iluminado, cidade 3D, sinalizadores e o V. Duas ocorrências separadas.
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
#include "../../ferramentas/texturas.h"
#include "../../ferramentas/malha.h"
#include "../../ferramentas/luz.h"
#include "../../ferramentas/natural.h"
#include "../../ferramentas/camera.h"
#include "../../ferramentas/ritmo.h"
#include "../../ferramentas/lente.h"
#include "../../ferramentas/vivo.h"
#include "../../ferramentas/cidade.h"
#include "../../ferramentas/ceu.h"
#include "../../ferramentas/relevo.h"
#include "az.h"
typedef struct{float t0,t1,modo;}Shot;
enum{ABRE,DOIS,CASAS,PROMESSA,MAPA,CINCO,FAMILIA,ROTA,MOTOR,TELESCOPIO,OCULAR,ALTO,JATOS,DEZ,FILA,SOMEM,BASE,LONGE,SOLTA,TOCHA,PERTO,SERRA,MESES,ENORME,FIM,ADEUS,PANO,ASAS};
static int MODO=-1;static float PIX,TEMPO,DUR;
static Rl RLP,RLA;static Tx ASF,CAL,CON,ARE,SER,PEN;static TxImg FOL;static Cidade C;static int CID,REL,CHAO;static float CR=1400; // CID = tem cidade 3D; REL = tem relevo; CHAO = piso plano de concreto
static V SOL,LUZ,CIMA,BAIXO,HOR;static float HAZE=1/52000.f;
static Vivo HOM,MUL,AND;static Malha JAT,TEL,CAC,AR2,AR3,ROC,RO2,PAR,TOR,POS,CAS;
typedef struct{const Malha*m;MlPos T;int tipo;V c;float R;}Ob;static Ob O_[40];static int NO; // tipo 1 gente, 2 pano (paraquedas), 4 jato, 0 resto
typedef struct{V p,cor;int sombra;}Foco;static Foco FL[12];static int NF;          // luzes que iluminam: cor = intensidade (radiância a 1 m)
typedef struct{V p,cor;float I,r,halo;}Br;static Br B_[200];static int NB;          // pontos de luz que se veem
static VgGrade VEG;static int TEMVEG;
static inline V ml_lampada(const Ob*o,int k){return add(o->T.o,ml_fora(&o->T,v(k*3.1f*o->T.e,1.75f*o->T.e,-1.6f*o->T.e)));}
static V OCO[5];                                                                   // posição das cinco luzes do V
// ---------- tapete de luzes do vale: 300 mil lâmpadas presas na malha de ruas de uma milha de Phoenix, em cima do relevo real
typedef struct{V p;unsigned char k;}Lamp_;static Lamp_*TAP;static int NT;static double ORX,ORZ;
static V lugar(double lon,double lat){double g=RLP.raio*.017453292519943;return v((float)((lon-RLP.lon)*g*cos(RLP.lat*.0174532925)-ORX),0,(float)((lat-RLP.lat)*g-ORZ));}
static float povo(double X,double Z){ // quanto de cidade há no ponto (metros a partir do centro do mapa)
 float cx=(float)(X-25700),cz=(float)(Z-27600),r=hypotf(cx*.80f,cz);float d=ss(36000,15000,r);float se=(float)((X-6430)*.72+(Z-8130)*.69);d*=ss(2500,6500,se);return d*(.30f+.70f*ss(.34f,.60f,noise(v((float)X/2600,3,(float)Z/2600))));}
static void tapete(void){if(!TAP)TAP=malloc(sizeof(Lamp_)*420000);NT=0;for(int i=0;i<1400000&&NT<400000;i++){float a=h01(i,1,5),b=h01(i,2,5),c=h01(i,3,5);double X=25700+(a-.5)*84000,Z=27600+(b-.5)*72000;int big=c<.42f,ew=h01(i,4,5)<.5f;double P=big?1609.34:201.17;if(ew)X=floor(X/P+.5)*P+(h01(i,6,5)<.5?-9:9);else Z=floor(Z/P+.5)*P+(h01(i,6,5)<.5?-9:9);float w=povo(X,Z);if(h01(i,7,5)>w*(big?1.f:.62f))continue;float x=(float)(X-ORX),z=(float)(Z-ORZ);float h=rl_alt(x,z,200),e=70,inc=fabsf(rl_alt(x+e,z,200)-h)+fabsf(rl_alt(x,z+e,200)-h);if(inc>e*.07f)continue;if(CID&&hypotf(x-C.cx,z-C.cz)<CR+60)continue;
 float k=h01(i,8,5);TAP[NT++]=(Lamp_){v(x,h+7,z),(unsigned char)(k<.70f?0:k<.90f?1:k<.95f?2:k<.975f?3:4)};}}
// ---------- luz na tela: miolo que não estoura, brilho em volta, encoberto pelo que estiver na frente
static void brilha(float*im,const float*z,int W,int H,const NtCam*K,V p,V cor,float I,float r,float halo){V e=sub(p,K->P);float D=dot(e,K->F);if(D<=.05f||I<=0)return;float kk=W/1080.f,x=W*.5f+dot(e,K->R)/(D*K->px)-.5f,y=H*.5f-dot(e,K->U)/(D*K->px)-.5f,rc=fmaxf(r/(D*K->px),1.25f*kk),rh=fmaxf(halo*rc,2*kk);float ext=rh*9;if(x<-ext||y<-ext||x>W+ext||y>H+ext)return;
 int n=0,s=0;for(int j=-3;j<=3;j++)for(int i=-3;i<=3;i++){int X=(int)(x+i*rc*.33f+.5f),Y=(int)(y+j*rc*.33f+.5f);if(X<0||Y<0||X>=W||Y>=H)continue;n++;if(z[Y*W+X]>=D*.996f)s++;}float vis=n?(float)s/n:1;int R=(int)(ext)+1;if(R>W)R=W;
 for(int Y=(int)y-R;Y<=(int)y+R;Y++){if(Y<0||Y>=H)continue;for(int X=(int)x-R;X<=(int)x+R;X++){if(X<0||X>=W)continue;float q=(X-x)*(X-x)+(Y-y)*(Y-y),m=0;int i=Y*W+X;if(z[i]>=D*.996f)m=expf(-q/(rc*rc)*1.1f);float g=q/(rh*rh);m+=vis*.050f/(1+g*sqrtf(g)*1.0f)*ss(ext*ext,ext*ext*.2f,q);if(m<1e-5f)continue;im[i*3]+=cor.x*I*m;im[i*3+1]+=cor.y*I*m;im[i*3+2]+=cor.z*I*m;}}}
static void ve_tapete(float*im,const float*z,int W,int H,const NtCam*K){static const V CR_[5]={{1,.52f,.17f},{1,.80f,.52f},{.72f,.88f,1},{1,.10f,.05f},{.25f,1,.55f}};float kk=W/1080.f;for(int i=0;i<NT;i++){V e=sub(TAP[i].p,K->P);float D=dot(e,K->F);if(D<40)continue;float h2=e.x*e.x+e.z*e.z;e.y-=h2/(2*6371000.f);D=dot(e,K->F);float x=W*.5f+dot(e,K->R)/(D*K->px)-.5f,y=H*.5f-dot(e,K->U)/(D*K->px)-.5f;if(x<2||y<2||x>W-3||y>H-3)continue;if(z[(int)(y-.5f*kk)*W+(int)x]<D*.985f-25)continue;
  float a=(.30f+1.1f*h01(i,1,9)*h01(i,1,9))*(1+.5f*(noise(v(TEMPO*5,i*.37f,1))-.5f)),I=a*cl(powf(2600/D,1.15f),.035f,2.6f)*kk*kk*(PIX<2.5e-4f?4.0f:2.2f),rc=fmaxf(.9f*kk,1.1f/(D*K->px)),s=1/(rc*rc);int R=(int)(rc*2.6f)+1;V c=mul(CR_[TAP[i].k],I*expf(-D*HAZE*.6f)*s/(kk*kk));if(TAP[i].k==0&&D<5000)c=mul(c,1.1f);
  for(int Y=(int)y-R;Y<=(int)y+R+1;Y++)for(int X=(int)x-R;X<=(int)x+R+1;X++){if(X<0||Y<0||X>=W||Y>=H)continue;float m=expf(-((X-x)*(X-x)+(Y-y)*(Y-y))*s);float*q=im+(size_t)(Y*W+X)*3;q[0]+=c.x*m;q[1]+=c.y*m;q[2]+=c.z*m;}}}
// ---------- céu de verdade daquela noite: gira para a hora local de Phoenix (L = hora sideral em graus)
static void ceu_da_hora(float L){float l=L*.0174533f,a=33.45f*.0174533f;V b=v(0,cosf(a),-sinf(a)),o=v(-1,0,0);CE_Y=v(0,sinf(a),cosf(a));CE_X=add(mul(b,-sinf(l)),mul(o,cosf(l)));CE_Z=add(mul(b,cosf(l)),mul(o,sinf(l)));}
static float VIA=.55f;
static V fundo(V d){float y=fmaxf(d.y,0);V c=mixv(HOR,v(.0042f,.0070f,.0175f),1-expf(-y*5.0f));c=add(c,mul(HOR,.55f*expf(-y*22)));return add(c,mul(ce_via(d,PIX,VIA),ss(.02f,.35f,y)));}
static V ar(V c,V d,float t){float k=1-expf(-t*HAZE);(void)d;return mixv(c,mul(HOR,MODO==LONGE?1.5f:.95f),k);}
// ---------- corpo escuro do relato: um V fino e fosco. Só nos planos que contam o que uma testemunha descreveu
static int CORPO;static V VO,VF,VR,VU={0,1,0};static float VL;
static float d_corpo(V p){V q=sub(p,VO);float a=-dot(q,VF),x=fabsf(dot(q,VR)),y=fabsf(dot(q,VU)-.015f*VL);float X=x*.875f-a*.484f*1.0f,Zs=x*.484f+a*.875f;float L=VL*1.14f;float dx=fabsf(X)-VL*.085f*(1-.35f*cl(Zs/L,0,1)),dz=fabsf(Zs-L*.48f)-L*.53f,dy=y-VL*.016f;return fminf(fmaxf(dx,fmaxf(dz,dy)),0)+len(v(fmaxf(dx,0),fmaxf(dy,0),fmaxf(dz,0)))-VL*.006f;}
static float bate_corpo(V p,V d,float tm){V c=mad(VO,VF,-VL*.5f);float b=dot(sub(c,p),d),R=VL*1.0f;V o=sub(c,p);if(dot(o,o)-b*b>R*R)return -1;float t=fmaxf(b-R,0);for(int i=0;i<110&&t<fminf(tm,b+R);i++){float h=d_corpo(mad(p,d,t));if(h<.0006f*t+.004f)return t;t+=h*.9f;}return -1;}
// ---------- folhas de calendário
typedef struct{V o,x,y,n;float b;int k;}Folha_;static Folha_ FO[9];static int NFO;
static float bate_folha(const Folha_*f,V p,V d,float tm,float*u,float*w,V*n){float dn=dot(d,f->n);if(fabsf(dn)<1e-3f)return -1;float t=dot(sub(f->o,p),f->n)/dn;for(int i=0;i<6;i++){V q=sub(mad(p,d,t),f->o);float a=dot(q,f->x),b=dot(q,f->y),h=f->b*(a*a*1.6f+.7f*a*b+.5f*sinf(b*6+f->k)*.12f);t+=(h-dot(q,f->n))/dn*.9f;}V q=sub(mad(p,d,t),f->o);*u=dot(q,f->x)/.44f+.5f;*w=.5f-dot(q,f->y)/.60f;if(t<.02f||t>tm||*u<0||*u>1||*w<0||*w>1)return -1;float a=dot(q,f->x),b=dot(q,f->y);*n=norm(sub(sub(f->n,mul(f->x,f->b*(3.2f*a+.7f*b))),mul(f->y,f->b*.7f*a)));return t;}
// ---------- raio contra os objetos soltos
static float bate(V p,V d,float tm,int*qual,MlToque*h,int qualquer){float t=-1;for(int i=0;i<NO;i++){V o=sub(O_[i].c,p);float b=dot(o,d),R=O_[i].R;if(b<-R||dot(o,o)-b*b>R*R)continue;MlToque g;float r=ml_anda(O_[i].m,&O_[i].T,p,d,t>0?t:tm,&g,qualquer);if(r>0){if(qualquer)return r;t=r;*qual=i;*h=g;}}return t;}
static int tapado(V q,V l,float tm){int k;MlToque h;if(bate(q,l,tm,&k,&h,1)>0)return 1;if(TEMVEG){MlPos T;const Malha*M;if(vg_camada(&VEG,q,l,fminf(tm,140),&T,&M,0,1)>0)return 1;}return 0;}
static V focos(Mat a,V n,V d,V q,int som,V*passa){V s=v(0,0,0);for(int i=0;i<NF;i++){if(passa&&FL[i].cor.x>900)continue;V l=sub(FL[i].p,q);float r=len(l);l=mul(l,1/r);V L=mul(FL[i].cor,1/(r*r+.05f));if(L.x<.0008f)continue;float nl=dot(n,l);if(passa)*passa=add(*passa,mul(L,ss(-.2f,-.9f,nl)));if(nl<=0)continue;float sb=1;if(som&&FL[i].sombra){V l2=ml_torto(l,.006f,0,1,h01((int)(q.x*731),(int)(q.y*977),(int)(q.z*613)));sb=!tapado(mad(q,n,.02f),l2,r*.96f);}if(sb>0)s=add(s,ml_ilumina(a,n,d,l,L,1,v(0,0,0),v(0,0,0),v(0,0,0),1));}return s;}
// ---------- terreno do Arizona: areia e pedra fotografadas, arbusto miúdo ao longe, luz dos sinalizadores
static V terreno(V p,V d,float t,V q){float pix=t*PIX;V n=rl_normal(q.x,q.z,fmaxf(pix*1.3f,.25f),pix*2);V r;float inc=1-n.y,pd=ss(.05f,.20f,inc+.05f*(noise(v(q.x*.02f,q.y*.02f,q.z*.02f))-.5f));V c=v(.30f,.225f,.155f);float l=tx_lod(&ARE,pix);V a_=tx_chao(&ARE,q.x,q.z,l,&r);c=mixv(had(a_,v(1.0f,.86f,.72f)),c,ss(.02f,.5f,pix));float g=fbm(v(q.x*.012f,2,q.z*.012f),4);c=mul(c,.62f+.76f*g);
 if(pd>.01f){V b=tx_pedra(&PEN,q,n,tx_lod(&PEN,pix),&r),b2=tx_pedra(&SER,q,n,tx_lod(&SER,pix),&r);V m=mixv(b,b2,.45f);{float y=.3f*m.x+.59f*m.y+.11f*m.z;y=.10f+.42f*fminf(y,.5f);m=mixv(mul(m,.8f),v(y*1.12f,y*.90f,y*.72f),.85f);}c=mixv(c,m,pd);}
 if(pix<.5f){float f=ss(.5f,.05f,pix);n=norm(mixv(tx_chao_normal(&ARE,q.x,q.z,n,l,f),tx_pedra_normal(&PEN,q,n,tx_lod(&PEN,pix),f),pd));}
 if(pix>.10f){float m=ss(.56f,.70f,noise(v(q.x*.23f,1,q.z*.23f)))*ss(4,1,pix)+ss(.50f,.66f,noise(v(q.x*.05f,7,q.z*.05f)))*.5f*ss(18,6,pix);c=mixv(c,v(.055f,.065f,.040f),cl(m,0,1)*.34f*ss(.08f,.3f,pix));}
 Mat a={c,.93f,0,0,{0,0,0}};float som=1;V s=ml_ilumina(a,n,d,SOL,LUZ,som,CIMA,BAIXO,CIMA,rl_ceu(q.x,q.z));s=add(s,focos(a,n,d,q,t<400,0));double X=RL_X+q.x,Z=RL_Z+q.z;float w=povo(X,Z)*ss(.06f,.02f,inc);if(w>0&&t>600)s=add(s,mul(had(c,v(1,.55f,.24f)),.050f*w*ss(600,3000,t)));{float bx=fminf(69000-fabsf((float)X),64000-fabsf((float)Z));if(bx<16000)s=mixv(mul(HOR,1.55f),s,ss(800,16000,bx));}return s;}
static V mapa_cena(V p,V d,float*zz);
static V cena(V p,V d,float*zz,int nivel){if(MODO==MAPA||MODO==ROTA)return mapa_cena(p,d,zz);float tm=1e6f,t=tm;int q_=0,tp=0,tc=0,kp=0;MlToque h,hc,hv;MlPos T,Tv;const Malha*M=0,*Mv=0;float fu=0,fw=0;V fn=v(0,1,0);int fk=0;
 if(CID||CHAO){float a=cd_piso(p,d,&kp);if(CHAO){a=d.y<-1e-5f?-p.y/d.y:-1;kp=3;}if(a>0&&hypotf(p.x+d.x*a-C.cx,p.z+d.z*a-C.cz)<CR){t=a;tp=1;}if(CID){float r;int k=cd_raio(&C,p,d,fminf(t,4000),&r,&T,&M,&hc);if(k){t=r;tp=2;tc=k;}}}
 if(TEMVEG){float a=vg_camada(&VEG,p,d,fminf(t,600),&Tv,&Mv,&hv,0);if(a>0){t=a;tp=5;}}
 {float a=bate(p,d,t,&q_,&h,0);if(a>0){t=a;tp=3;}}
 if(CORPO){float a=bate_corpo(p,d,t);if(a>0){t=a;tp=6;}}
 for(int i=0;i<NFO;i++){float u,w;V n;float a=bate_folha(&FO[i],p,d,t,&u,&w,&n);if(a>0){t=a;tp=8;fu=u;fw=w;fn=n;fk=i;}}
 if(REL&&(tp==0||tp==5||tp==3)){V p2=p;if(CID||CHAO)p2.y+=5;float a=rl_raio(p2,d,fminf(t,190000),PIX<2.5e-4f?PIX*2.4f:PIX);if(a>0&&a<t){t=a;tp=7;}}
 *zz=t;if(!tp){*zz=tm;return fundo(d);}V q=mad(p,d,t),n=v(0,1,0),c,em=v(0,0,0);float pix=t*PIX;
 if(tp==7){if(CID||CHAO)q.y+=5;return ar(terreno(p,d,t,q),d,t);}
 if(tp==6){float e=.02f*VL*.2f;n=norm(v(d_corpo(add(q,v(e,0,0)))-d_corpo(add(q,v(-e,0,0))),d_corpo(add(q,v(0,e,0)))-d_corpo(add(q,v(0,-e,0))),d_corpo(add(q,v(0,0,e)))-d_corpo(add(q,v(0,0,-e)))));float g=fbm(mul(q,9/VL),4);Mat a={mul(v(.032f,.034f,.040f),.6f+.8f*g),.48f,.2f,0,{0,0,0}};V s=ml_ilumina(a,n,d,SOL,LUZ,1,CIMA,mul(BAIXO,1.0f),mul(HOR,.5f),1);for(int i=0;i<5;i++){V l=sub(OCO[i],q);float r=len(l)/VL;s=add(s,mul(v(1,.5f,.18f),.0052f/(r*r+.0035f)*.05f));}return ar(s,d,t);}
 if(tp==8){V c=tx_le(&FOL,(FO[fk].k+cl(fu,.004f,.996f))/5.f,cl(fw,.002f,.998f),log2f(fmaxf(pix/.44f*FOL.w/5,1e-3f)),1);if(dot(fn,d)>0){fn=mul(fn,-1);float y=noise(v(fu*9,fw*9,fk));c=v(.62f+.05f*y,.60f+.05f*y,.54f+.05f*y);}c=mul(c,.94f+.06f*noise(v(fu*190,fw*190,3)));Mat a={c,.85f,0,0,{0,0,0}};V pa=v(0,0,0);V s=ml_ilumina(a,fn,d,SOL,LUZ,1,mul(CIMA,2.2f),BAIXO,CIMA,1);s=add(s,focos(a,fn,d,q,0,&pa));return add(s,mul(had(pa,c),.10f));}
 Mat a={{0,0,0},.9f,0,0,{0,0,0}};float oc=1,refl=0;
 if(tp==1){V r;if(kp==1){float l=tx_lod(&ASF,pix);c=tx_chao(&ASF,q.x,q.z,l,&r);a.rug=cl(.60f+.35f*r.y,.4f,1);c=cd_asfalto(c,q.x,q.z,&a.rug);n=tx_chao_normal(&ASF,q.x,q.z,n,l,1);float g=fmaxf(CD_ASF-fabsf(cd_f(q.x)),CD_ASF-fabsf(cd_f(q.z)));c=mul(c,mx(.55f,1,ss(0,.45f,g)));}
  else if(kp==4){V f=fabsf(cd_f(q.x))<CD_ASF+.02f?v(0,0,1):v(1,0,0);c=v(.34f,.33f,.31f);n=norm(add(v(0,.3f,0),mul(f,dot(f,d)>0?-1:1)));r=v(.5f,.5f,1);}
  else{const Tx*X=kp==2?&CAL:CHAO?&CON:&ARE;float l=tx_lod(X,pix);c=mul(tx_chao(X,q.x,q.z,l,&r),.85f);a.rug=cl(.5f+.4f*r.y,.4f,1);n=tx_chao_normal(X,q.x,q.z,n,l,1);if(CHAO){float u=fminf(fabsf(q.x/7.5f-floorf(q.x/7.5f+.5f)),fabsf(q.z/7.5f-floorf(q.z/7.5f+.5f)))*7.5f;c=mul(c,mx(.45f,1,ss(.02f,.07f,u)));c=mul(c,.65f+.6f*fbm(v(q.x*.09f,4,q.z*.09f),4));float w=fabsf(q.z-CHAO*1.f+0)<.11f?1:0;if(w>0&&0)c=v(.5f,.4f,.05f);float y=fabsf(q.x+3.2f);if(y<.09f)c=mixv(c,v(.52f,.38f,.05f),.8f*ss(.35f,.5f,noise(v(q.x*3,1,q.z*3))));}}
  a.cor=c;oc=.5f+.5f*r.z;if(CID)for(int i=0;i<C.ncar&&t<60;i++){const CdCarro*k=&C.car[i];V e=sub(q,k->o);float x=fabsf(e.x*k->f.z-e.z*k->f.x)-.92f,z=fabsf(e.x*k->f.x+e.z*k->f.z)-k->l;float w=hypotf(fmaxf(x,0),fmaxf(z,0));if(w<.5f)oc*=mx(.16f,1,ss(-.25f,.45f,w>0?w:fmaxf(x,z)));}
  for(int i=0;i<NO&&t<80;i++)if(O_[i].tipo==1){float w=hypotf(q.x-O_[i].T.o.x,q.z-O_[i].T.o.z);oc*=mx(.35f,1,ss(.05f,.5f,w));}}
 else if(tp==2){a=ml_material(M,&T,&hc,q,d,pix,0,v(0,0,0),&n);V l=ml_dentro(&T,q),nl=ml_dir(&T,n);
  if(tc==1){a.metal=0;float y=.3f*a.cor.x+.59f*a.cor.y+.11f*a.cor.z,id=h01(hc.id,3,9);em=mul(cd_janela(q,n,a.cor,hc.id,.44f),MODO==ABRE||MODO==ADEUS?1.5f:1);if(fabsf(n.y)<.3f&&(y<.06f||a.cor.z>a.cor.x*1.18f)){a.rug=.07f;refl=.9f;}a.cor=had(a.cor,mixv(v(.96f,.88f,.78f),v(1.10f,1.02f,.92f),id));oc=mx(.45f,1,ss(0,9,q.y));}
  else if(tc==2){int vd=(int)M->mat[M->mt[hc.tri]*6+5]<0;a.cor=cd_tinta(a.cor,hc.id);a.metal=0;a.rug=vd?.05f:.22f;refl=vd?1:.75f;em=cd_farol(M,l,nl,.95f,a.cor,0);oc=mx(.25f,1,ss(.05f,.9f,l.y));}
  else if(tc==3){a.metal=.3f;if(l.y>M->mx.y*.86f&&(M->mt[hc.tri]>0))em=mul(v(1,.68f,.34f),9);}
  else{if(ml_folha(M,&hc)){a.rug=.6f;a.cor=mul(a.cor,1.1f);}oc=cl(.4f+.2f*(q.y-1.5f),.35f,1);}}
 else if(tp==5){a=ml_material(Mv,&Tv,&hv,q,d,pix,.18f,v(.30f,.22f,.15f),&n);a.metal=0;V l=ml_dentro(&Tv,q);oc=mx(.35f,1,ss(0,.5f,l.y));}
 else{const Ob*o=&O_[q_];a=ml_material(o->m,&o->T,&h,q,d,pix,0,v(0,0,0),&n);a.metal=fminf(a.metal,.6f);V l=ml_dentro(&o->T,q);if(o->tipo==4){a.cor=mixv(a.cor,v(.20f,.21f,.22f),.35f);refl=.35f;a.rug=fminf(a.rug,.42f);oc=.9f;for(int k=-1;k<=1;k+=2){V L=sub(ml_lampada(o,k),q);float r2=dot(L,L);em=add(em,mul(had(a.cor,v(1,.60f,.26f)),.95f*(.25f+.75f*fmaxf(dot(n,norm(L)),0))/(r2+.25f)));}}
  if(o->tipo==2){a.metal=0;a.rug=.9f;a.cor=v(.42f,.43f,.36f);}if(o->tipo==0||o->tipo==1)oc=mx(.45f,1,ss(0,.8f,l.y));if(o->tipo==3){a.metal=0;em=cd_janela(q,n,a.cor,77,.42f);oc=mx(.45f,1,ss(0,9,q.y));}}
 V rf=CIMA;if(refl>0&&a.rug<.45f){V r=norm(mad(d,n,-2*dot(d,n)));float z2;rf=nivel<1&&t<160&&tp==2?cena(mad(q,n,.03f),r,&z2,1):fundo(r);}
 c=ml_ilumina(a,n,d,SOL,LUZ,1,CIMA,BAIXO,rf,oc);if(tp==2&&tc==2&&refl<1){float f=.04f+.96f*powf(1-cl(-dot(n,d),0,1),5);c=add(c,mul(rf,f*.8f));}
 V pa=v(0,0,0);c=add(c,focos(a,n,d,q,1,tp==3&&O_[q_].tipo==2?&pa:0));if(tp==3&&O_[q_].tipo==2)c=add(c,mul(had(pa,v(.40f,.36f,.25f)),.42f));
 if(CID&&q.y<16){V L=cd_postes(q,n,MODO==ABRE||MODO==ADEUS||MODO==DEZ?170:62);if(tp==1)L=add(L,cd_fachos(&C,q,n,.85f));c=add(c,mul(had(a.cor,L),oc*.32f));}
 return ar(add(c,em),d,t);}
// ---------- mapa: relevo real do estado, altura aumentada 6 vezes, contorno aceso e a rota do V
static V RO_[5];static int NR;static float ANDOU;static V PHX,PRE,TUC,LVG;
static int dentro(float x,float z){int c=0;for(int i=0,j=AZ_N-1;i<AZ_N;j=i++)if((AZ[i][1]>z)!=(AZ[j][1]>z)&&x<(AZ[j][0]-AZ[i][0])*(z-AZ[i][1])/(AZ[j][1]-AZ[i][1])+AZ[i][0])c=!c;return c;}
static float d_seg(float x,float z,float ax,float az,float bx,float bz,float*k){float ux=bx-ax,uz=bz-az,t=cl(((x-ax)*ux+(z-az)*uz)/(ux*ux+uz*uz+1e-6f),0,1);if(k)*k=t;return hypotf(x-ax-ux*t,z-az-uz*t);}
static V mapa_cena(V p,V d,float*zz){float t=rl_raio(p,d,4e6f,PIX);if(t<0){*zz=3e6f;return v(.0035f,.0050f,.0095f);}*zz=t;V q=mad(p,d,t);float pix=t*PIX;V n=rl_normal(q.x,q.z,fmaxf(pix*1.2f,420),pix*2);float h=(q.y/RL_EX+RL_Y0);
 V c=mixv(v(.40f,.235f,.125f),v(.46f,.270f,.145f),ss(200,900,h));c=mixv(c,v(.095f,.135f,.062f),ss(1300,2000,h)*.85f);c=mixv(c,v(.50f,.49f,.47f),ss(2800,3500,h));c=mul(c,.72f+.5f*fbm(v(q.x/9000,1,q.z/9000),5));
 Mat a={c,.9f,0,0,{0,0,0}};V s=ml_ilumina(a,n,d,SOL,LUZ,1,CIMA,BAIXO,CIMA,rl_ceu(q.x,q.z));float m=1e9f;for(int i=0,j=AZ_N-1;i<AZ_N;j=i++){if(fminf(AZ[i][0],AZ[j][0])-60000>q.x||fmaxf(AZ[i][0],AZ[j][0])+60000<q.x)continue;float u=d_seg(q.x,q.z,AZ[j][0],AZ[j][1],AZ[i][0],AZ[i][1],0);if(u<m)m=u;}
 int in=dentro(q.x,q.z);float bx=fminf(280000-fabsf(q.x),300000-fabsf(q.z));if(!in)s=mul(s,.20f*ss(0,70000,bx)+.02f);float w=fmaxf(1500,pix*1.3f);s=add(s,mul(v(1,.56f,.22f),1.0f*expf(-m*m/(w*w))+.10f*expf(-m/9000)*(in?1:.35f)));
 if(NR){float ac=0,tot=0,b=1e9f;for(int i=0;i<NR-1;i++)tot+=len(sub(RO_[i+1],RO_[i]));for(int i=0;i<NR-1;i++){float k,L=len(sub(RO_[i+1],RO_[i])),u=d_seg(q.x,q.z,RO_[i].x,RO_[i].z,RO_[i+1].x,RO_[i+1].z,&k);if(ac+k*L<=ANDOU*tot&&u<b)b=u;ac+=L;}float r=fmaxf(1700,pix*1.5f);s=add(s,mul(v(1,.66f,.28f),.95f*expf(-b*b/(r*r))+.16f*expf(-b/11000)));}
 return s;}
// ---------- montagem de cada plano
static void poe(const Malha*m,V o,float giro,V cima,float e,int tipo){Ob*b=&O_[NO++];b->m=m;b->T=ml_pos(o,giro,cima,e);b->tipo=tipo;V c=mul(add(m->mn,m->mx),.5f);b->R=len(sub(m->mx,c))*e*1.02f;b->c=add(o,mul(ml_fora(&b->T,c),e));}
static void luz(V p,V cor,float I,float r,float halo){B_[NB++]=(Br){p,cor,I,r,halo};}
static const V AMB={1,.50f,.17f},TOC={1,.63f,.31f};
/** as cinco luzes: bico em o, rumo f (pode estar inclinado), braços de comprimento L */
static void ve(V o,V f,float L,float I,float r,float halo,const float*on){VO=o;VF=norm(f);VR=norm(cross(v(0,1,0),VF));VU=cross(VF,VR);VL=L;static const float A[5]={0,.5f,.5f,1,1},S_[5]={0,1,-1,1,-1};for(int i=0;i<5;i++){OCO[i]=add(add(VO,mul(VF,-A[i]*L)),add(mul(VR,A[i]*L*.5533f*S_[i]),mul(VU,-.004f*L)));float k=on?on[i]:1;if(k>0)luz(OCO[i],AMB,I*k*(1+.10f*(noise(v(TEMPO*3,i*7,1))-.5f)),r,halo);}}
static int limpa_(float x,float z){if(MODO==FAMILIA)return !(x<0&&x>-84&&z>0&&z<84);if(MODO==TELESCOPIO)return !(x>0&&x<84&&z>0&&z<84);return 1;}
#define NT_ 8
static V TO[NT_];static float CRI[NT_],AZI[NT_];static V OLHO;
static V dir_(float az,float el){az*=.0174533f;el*=.0174533f;return v(sinf(az)*cosf(el),sinf(el),cosf(az)*cosf(el));}
/** ângulo (graus) em que a serra termina e o céu começa, visto de P no rumo az: é medido no relevo real */
static float crista(V P,float az){float a=-2,b=14;for(int i=0;i<15;i++){float m=.5f*(a+b);if(rl_raio(P,dir_(az,m),60000,.0001f)>0)a=m;else b=m;}return .5f*(a+b);}
static void fila(V P,float az,float vao){OLHO=P;for(int i=0;i<NT_;i++){AZI[i]=az+(i-(NT_-1)*.5f)*vao+vao*.35f*(h01(i,3,8)-.5f);CRI[i]=crista(P,AZI[i]);}}
static V tocha(int i,float el){return mad(OLHO,dir_(AZI[i],el+.10f*(h01(i,1,4)-.5f)),42000);}
static V PIC;static float YP; // pico da Sierra Estrella
static const V UNE={.7071f,0,.7071f};
static void origem(double lon,double lat){RL_G=RLP;RL_EX=1;rl_lugar(lon,lat);ORX=RL_X;ORZ=RL_Z;rl_zero(0,0);}
static void prepara(int modo){CID=CHAO=0;REL=1;TEMVEG=0;NT=0;static int cid_=-1;int tipo=-1,sem=0;float cx=0,cz=0;CR=1400;
 switch(modo){case(ABRE):tipo=CD_CENTRO;sem=21;cz=300;break;case(CASAS):case(CINCO):case(MOTOR):case(TELESCOPIO):case(FAMILIA):tipo=CD_BAIRRO;sem=modo==CINCO?4:modo==MOTOR?9:modo==FAMILIA?6:12;CR=900;break;case(DEZ):tipo=CD_CENTRO;sem=33;cz=-400;break;case(ADEUS):tipo=CD_CENTRO;sem=21;cz=-500;break;default:;}
 (void)cid_;switch(modo){case(DOIS):case(PROMESSA):case(FILA):case(SOMEM):case(PERTO):case(FIM):origem(-112.152,33.381);break;case(BASE):origem(-112.40,33.53);CHAO=1;CR=1500;break;case(LONGE):origem(-112.074,33.448);break;case(SOLTA):case(PANO):case(TOCHA):origem(-112.66,32.93);break;case(SERRA):{double g=RLP.raio*.017453292519943;origem(-112.2807+1131/(g*cos(33.2*.0174533)),33.2731+1131/g);break;}case(ENORME):case(MESES):origem(-112.0585,33.3452);break;case(MAPA):case(ROTA):RL_G=RLA;RL_EX=6;rl_origem(0,0);RL_Y0=0;break;default:origem(-112.06,33.50);}
 if(modo==MAPA||modo==ROTA){double g=RLA.raio*.017453292519943,k=g*cos(34.2*.0174533);
  #define LG(a,b) ({V u=v((float)((a+112.0)*k),0,(float)((b-34.2)*g));u.y=rl_alt(u.x,u.z,500)+2000;u;})
  PHX=LG(-112.07,33.45);PRE=LG(-112.47,34.60);TUC=LG(-110.97,32.10);LVG=LG(-113.2,35.4);return;}
 if(tipo>=0){CID=1;cd_constroi(&C,tipo,cx,cz,CR,sem,limpa_);C.noite=1;}else{C.cx=C.cz=0;C.ncar=0;}
 if(modo!=SOLTA&&modo!=PANO&&modo!=TOCHA&&modo!=SERRA)tapete();
 if(modo==DOIS||modo==PROMESSA||modo==FILA||modo==SOMEM||modo==FIM||modo==PERTO){V P=v(0,modo==PROMESSA?900:120,0);if(modo==PERTO)P=v(-3500,150,-3500);fila(P,modo==PERTO?228.6f:modo==PROMESSA?226:228.2f,modo==PROMESSA?1.1f:modo==PERTO?.50f:.66f);}
 if(modo==SERRA){PIC=v(-1131,0,-1131);YP=-1e9;for(int i=-6;i<=6;i++)for(int j=-6;j<=6;j++){float h=rl_alt(-1131+i*60,-1131+j*60,60);if(h>YP)YP=h;}}
 if(modo==TOCHA||modo==PANO||modo==SOLTA){TEMVEG=modo==TOCHA;if(TEMVEG){free(VEG.pe);VEG.pe=malloc(sizeof(VgPe)*9000);VEG.n=0;static const Malha*K[6];K[0]=&CAC;K[1]=&AR2;K[2]=&AR3;K[3]=&ROC;K[4]=&RO2;K[5]=&AR2;for(int i=0;i<5200;i++){float r=3+190*sqrtf(h01(i,1,3)),a=6.2832f*h01(i,2,3),x=r*sinf(a),z=40+r*cosf(a);float s=h01(i,3,3);float e_=i>4100?.45f:1;int k=s<.022f?0:s<.42f?1:s<.72f?2:s<.84f?3:4;if(i>4100){r=2.2f+24*h01(i,1,3);a=1.1f*(h01(i,2,3)-.5f);x=1.5f+r*sinf(a);z=-2.5f+r*cosf(a);k=1+(int)(h01(i,8,3)*3.99f);}if(hypotf(x-1.5f,z+2.5f)<(k==0?9:2.0f)||(k==0&&fabsf(x)<3&&z<30))continue;if(fabsf(x-.25f*z)<1.3f&&k>0&&z<26)continue;float e=k==0?.55f+.50f*h01(i,4,3):k<3?.55f+.8f*h01(i,4,3)*h01(i,5,3):(.18f+.55f*h01(i,4,3)*h01(i,5,3))*e_;if(k&&k<3)e*=mx(1,.62f,e_<1);float y=rl_alt(x,z,.05f);vg_poe(&VEG.pe[VEG.n++],K[k],ml_pos(v(x,y-(k==0?.42f*e:k>2?.16f*e:.03f),z),360*h01(i,6,3),v(0,1,0),e),i);}
   static const float S5[4][4]={{-4.2f,11,0,.92f},{5.4f,19,130,.80f},{-9.5f,31,220,1.0f},{2.2f,44,60,.9f}};for(int i=0;i<4;i++){float x=S5[i][0],z=S5[i][1];vg_poe(&VEG.pe[VEG.n++],&CAC,ml_pos(v(x,rl_alt(x,z,.05f)-.40f,z),S5[i][2],v(0,1,0),S5[i][3]),9000+i);}vg_grade(&VEG,4,0,40,215);}}}
static V RUMO={.4539f,0,-.8910f}; // noroeste para sudeste, como contaram
static V TOF,JAF;static float LIGA;
static void monta(int modo){NO=NB=NF=NFO=NR=0;CORPO=0;V y=v(0,1,0);float t=TEMPO;int desp=modo==SOLTA||modo==PANO||modo==TOCHA||modo==SERRA;
 SOL=norm(v(-.62f,.50f,-.35f));LUZ=v(.030f,.036f,.052f);CIMA=v(.014f,.0165f,.025f);BAIXO=v(.030f,.021f,.014f);if(modo==TOCHA){CIMA=v(.040f,.042f,.055f);BAIXO=v(.055f,.043f,.030f);}HOR=modo==TOCHA?v(.036f,.031f,.034f):desp?v(.0125f,.0135f,.021f):v(.023f,.0195f,.024f);VIA=desp?.55f:.28f;HAZE=1/52000.f;ceu_da_hora(modo==DEZ||modo>=FILA?137:110);
 if(CID){LUZ=v(.020f,.024f,.034f);CIMA=v(.026f,.023f,.026f);HOR=v(.050f,.036f,.031f);}
 switch(modo){
 case(ABRE):ve(v(-70+t*10,760-t*6,1010-t*55),v(.16f,.42f,-.90f),330,11,3.0f,2.6f,0);break;
 case(DOIS):case(PROMESSA):for(int i=0;i<NT_;i++)luz(tocha(i,(modo==PROMESSA?3.3f:3.35f)-.02f*t),TOC,8,modo==PROMESSA?34:22,2.4f);if(modo==PROMESSA){V f=norm(v(-.7071f,0,-.7071f));ve(add(mul(f,2500+t*150),v(0,1560,0)),norm(v(.50f,.38f,.62f)),560,9,5,2.4f,0);}break;
 case(CASAS):ve(v(-14,212,330-t*34),v(.06f,-.34f,-.94f),104,12,1.0f,2.5f,0);break;
 case(CINCO):{float on[5];for(int i=0;i<5;i++){int o=i==0?2:i==1?3:i==2?1:i==3?4:0;on[i]=ss(1.75f+.30f*o,2.05f+.30f*o,t);}ve(v(-5+t*6,900,1650-t*26),v(.12f,.40f,-.90f),470,10,4,2.5f,on);poe(&CAS,v(-31,.1f,9),90,y,1.25f,0);break;}
 case(FAMILIA):CORPO=1;ve(v(1,45-t*.3f,76-t*8.2f),v(.0f,-.10f,-1),40,8,.40f,2.4f,0);poe(&TOR,v(-19.5f,CD_GUIA,40),0,y,.87f,3);poe(&HOM.m,v(6.7f,CD_GUIA,8.6f),-8,y,1,1);poe(&MUL.m,v(7.9f,CD_GUIA,8.2f),-14,y,1,1);poe(&HOM.m,v(7.35f,CD_GUIA,7.6f),-4,y,.66f,1);break;
 case(MOTOR):ve(v(-318+t*3,470,900-t*14),v(.10f,.40f,-.90f),170,10,2.0f,2.5f,0);poe(&MUL.m,v(7.25f,CD_GUIA,3.4f),-24,y,1,1);break;
 case(TELESCOPIO):ve(v(400+t*6,1420,3600-t*20),v(.12f,.40f,-.88f),760,8,6,2.3f,0);poe(&TEL,v(42,CD_GUIA,36),200,y,1,0);poe(&HOM.m,v(43.05f,CD_GUIA,36.9f),-30,y,1,1);poe(&CAS,v(52,.1f,52),215,y,1.3f,0);FL[NF++]=(Foco){v(38.6f,3.3f,32.5f),v(5.2f,3.0f,1.35f),1};FL[NF++]=(Foco){v(49.5f,3.0f,45),v(3.0f,1.7f,.7f),0};break;
 case(OCULAR):{V c=v(0,690,579),h=norm(v(-.80f,0,-.60f)),r=norm(cross(y,h));float g=atan2f(h.x,h.z)*57.2958f;for(int i=0;i<3;i++){V o=add(c,add(mul(h,i?-19.f:5.f),mul(r,i==1?21.f:i==2?-21.f:0)));o=mad(o,h,.8f*sinf(t*.9f+i));poe(&JAT,o,g,norm(v(.03f*sinf(t+i),1,0)),1,4);}CIMA=v(.05f,.06f,.08f);BAIXO=v(.115f,.110f,.115f);float f=ss(.9f,2.5f,t);for(int i=0;i<3;i++)for(int k=-1;k<=1;k+=2){V p=ml_lampada(&O_[i],k),m=ml_lampada(&O_[i],-k);p=mixv(mul(add(p,m),.5f),p,mx(.25f,1,f));luz(p,AMB,mx(1.3f,7,f),mx(3.1f,.42f,f),mx(1.2f,2.2f,f));}break;}
 case(ALTO):case(JATOS):case(ASAS):{float Y=modo==ALTO?4600:modo==ASAS?900:2600;V b=add(v(-2600,Y,5200),mul(RUMO,t*(modo==ALTO?175:modo==ASAS?5:120)));V r=norm(cross(y,RUMO));float g=atan2f(RUMO.x,RUMO.z)*57.2958f,e=modo==ALTO?27:modo==ASAS?24:30;static const float A[5][2]={{0,0},{1,1},{1,-1},{2,2},{2,-2}};for(int i=0;i<5;i++){V o=add(b,add(mul(RUMO,-A[i][0]*e*.95f),mul(r,A[i][1]*e*.80f)));o.y+=1.2f*sinf(t*.8f+i*2);poe(&JAT,o,g,norm(v(.02f*sinf(t*.7f+i),1,.02f*cosf(t*.6f+i))),1,4);}for(int i=0;i<5;i++){for(int k=-1;k<=1;k+=2)luz(ml_lampada(&O_[i],k),AMB,8,.20f,2.3f);}LUZ=v(.20f,.235f,.33f);SOL=norm(v(.55f,.55f,-.25f));CIMA=v(.030f,.036f,.055f);BAIXO=v(.060f,.038f,.022f);HAZE=1/70000.f;JAF=b;if(modo==ALTO)LUZ=v(.42f,.48f,.64f);if(modo==ASAS){CIMA=v(.04f,.05f,.075f);BAIXO=v(.085f,.078f,.080f);HAZE=1/9000.f;}break;}
 case(FILA):for(int i=0;i<NT_;i++){float k=ss(.15f+.36f*i,.40f+.36f*i,t);if(k>0)luz(tocha(i,3.45f-.03f*t),TOC,8*k*(1+.5f*ss(.5f,0,t-.25f-.36f*i)),20,2.3f);}break;
 case(SOMEM):for(int i=0;i<NT_;i++)luz(tocha(i,3.02f-.56f*t),TOC,9,22,2.4f);break;
 case(PERTO):for(int i=0;i<NT_;i++)luz(tocha(i,4.10f-.05f*t),TOC,10,24,2.4f);break;
 case(BASE):HOR=v(.040f,.032f,.032f);CIMA=v(.030f,.032f,.042f);for(int i=0;i<5;i++)poe(&JAT,v(6.5f,0,13+i*21.f),-90,y,1,0);for(int i=0;i<5;i++){V p=v(20.5f,0,4+i*21.f);poe(&POS,p,90,y,1.3f,0);luz(v(p.x-.6f,10.0f,p.z),v(1,.72f,.42f),9,.30f,2.4f);FL[NF++]=(Foco){v(p.x-4,10.2f,p.z),v(85,58,33),1};}vv_anda(&AND,t*1.3f);poe(&AND.m,v(-5.2f,0,13.5f+t*1.3f),0,y,1,1);FL[NF++]=(Foco){v(-16,9,16),v(55,42,29),1};luz(v(-16,9,60),v(1,.72f,.42f),6,.3f,2.2f);break;
 case(LONGE):{V g=lugar(-112.716,32.948);g.y=3600;LIGA=ss(.9f,2.6f,t);V a=v(0,700,0);for(int i=0;i<64;i++){float k=(i+.5f)/64;if(k>LIGA)break;V p=mixv(a,g,k);p.y+=2600*sinf(k*3.14159f);luz(p,v(.55f,.80f,1),1.5f,120,1.2f);}V r=norm(cross(y,sub(g,a)));for(int i=0;i<NT_;i++)luz(add(g,add(mul(r,(i-3.5f)*1500),v(0,300*(h01(i,1,4)-.5f),0))),TOC,7,170,2.2f);for(int i=0;i<NT_;i+=3)FL[NF++]=(Foco){add(g,add(mul(r,(i-3.5f)*1500),v(0,-2000,0))),v(4e5f,2.5e5f,1.25e5f),0};LUZ=v(.46f,.52f,.70f);CIMA=v(.022f,.026f,.038f);HAZE=1/78000.f;break;}
 case(SOLTA):{float x=-34+62*t;JAF=v(x,902+t*1.5f,92-t*2);poe(&JAT,JAF,92,norm(v(.02f,1,-.20f)),1,4);luz(ml_lampada(&O_[0],1),AMB,5,.2f,2.2f);luz(ml_lampada(&O_[0],-1),AMB,5,.2f,2.2f);LUZ=v(.20f,.235f,.33f);SOL=norm(v(.3f,.6f,-.75f));for(int i=0;i<3;i++){float t0=.35f+.55f*i,u=t-t0;if(u<0)continue;float vx=62*(1-expf(-u*1.5f))/1.5f;V p=v(-34+62*t0+vx,901-2.4f*u-3.2f*u*u*.6f,92-t0*2);float k=ss(.18f,.42f,u);if(k<=0)continue;luz(p,TOC,12*k,.55f,3.2f);FL[NF++]=(Foco){p,mul(v(2600,1750,950),k),0};for(int j=1;j<40;j++){float q=j*.016f;if(u-q<.15f)break;float vq=62*(1-expf(-(u-q)*1.5f))/1.5f;luz(v(-34+62*t0+vq,901-2.4f*(u-q)-3.2f*(u-q)*(u-q)*.6f+.08f*j,92-t0*2),v(1,.72f,.48f),.040f*k*expf(-j*.03f),.35f+.045f*j,1.1f);}}break;}
 case(PANO):{float a=ss(.05f,.75f,t),e=mx(.34f,1,a)*(1+.05f*sinf(t*5)*(1-ss(.7f,2.2f,t)));TOF=v(.5f*sinf(t*.7f),420-t*2.5f,18);V c=norm(v(.07f*sinf(t*1.1f),1,.05f*cosf(t*.9f)));poe(&PAR,mad(TOF,c,.55f),t*9,c,e,2);luz(TOF,TOC,15,.26f,3.4f);FL[NF++]=(Foco){TOF,v(56,41,27),0};for(int j=1;j<26;j++){float q=j*.12f;luz(add(TOF,v(.9f*q+.35f*(noise(v(j*.7f-t*2,1,1))-.5f)*q,1.1f+q*3.4f,.25f*q)),v(1,.74f,.52f),.13f*expf(-q*.75f),.26f+.30f*q,1.1f);}for(int i=0;i<4;i++)luz(v(-210+i*125,425-18*i,640+60*i),TOC,6,.7f,2.4f);break;}
 case(TOCHA):{TOF=v(13-t*3.4f,84-t*4.5f,96-t*2);luz(TOF,TOC,16,.9f,3.2f);FL[NF++]=(Foco){TOF,v(6400,5300,4050),1};poe(&PAR,mad(TOF,y,.6f),t*9,norm(v(.06f*sinf(t),1,.04f)),1.5f,2);FL[NF++]=(Foco){mad(TOF,y,-1),v(9,6.5f,4.5f),0};for(int j=1;j<24;j++){float q=j*.16f;luz(add(TOF,v(1.6f*q,1.8f+q*4.5f,.4f*q)),v(1,.74f,.52f),.10f*expf(-q*.6f),.6f+.55f*q,1.1f);}V P2=v(-150,210,420);luz(P2,TOC,9,1.0f,2.6f);FL[NF++]=(Foco){P2,v(3600,2950,2200),0};break;}
 case(SERRA):{LUZ=v(.16f,.19f,.27f);SOL=norm(v(.5f,.45f,.6f));CIMA=v(.022f,.026f,.038f);V w=v(-.7071f,0,.7071f);for(int i=0;i<NT_;i++){float s=(i-3.5f)*300+90*(h01(i,2,4)-.5f);V p=add(mul(UNE,-(1600+2500+500*h01(i,3,4))),mul(w,s));p.y=YP+40-60*i*.5f-26*t+110*(h01(i,1,4)-.5f);luz(p,TOC,11,11,2.8f);if(1)FL[NF++]=(Foco){p,v(4.2e5f,2.9e5f,1.7e5f),0};}break;}
 case(MESES):{HOR=v(.05f,.036f,.03f);for(int i=0;i<5;i++){float u=(t-.02f)/(DUR-.2f)*4.6f-i+.35f;if(u<-1.2f||u>2.3f)continue;V o=v(-.16f+.10f*sinf(i*2.1f)+.34f*u*(i&1?-1:1)*ss(.2f,2,u),1.62f-.62f*ss(0,-1.1f,u)+.50f*ss(.45f,2.0f,u)*1.3f,1.36f+.55f*ss(.3f,-1,u)-.50f*ss(.5f,2.2f,u));float a=(.28f*sinf(i*1.9f)+.9f*ss(.5f,2,u)*(i&1?-1:1)),b=.14f*sinf(t*1.6f+i)-.5f*ss(.5f,2,u);Folha_*f=&FO[NFO++];V n=norm(v(sinf(a),sinf(b),-cosf(a)));f->n=n;f->x=norm(cross(n,y));f->x=mul(f->x,f->x.x<0?-1:1);f->y=norm(cross(f->x,n));if(f->y.y<0)f->y=mul(f->y,-1);float g=.10f*sinf(i*2.7f+t*.9f);V x=f->x;f->x=add(mul(x,cosf(g)),mul(f->y,sinf(g)));f->y=sub(mul(f->y,cosf(g)),mul(x,sinf(g)));f->o=add(o,v(0,OLHO.y,0));f->b=.55f*sinf(t*2.1f+i*1.3f)+.3f;f->k=i;}FL[NF++]=(Foco){add(v(-.9f,2.7f,.2f),v(0,OLHO.y,0)),v(3.9f,2.9f,1.8f),0};FL[NF++]=(Foco){add(v(1.3f,1.2f,2.4f),v(0,OLHO.y,0)),v(.9f,1.3f,2.2f),0};break;}
 case(ENORME):{CORPO=1;BAIXO=v(.05f,.033f,.02f);ve(v(-30,470-t*3,1500-t*14),v(.04f,.50f,-.84f),400,7,3.4f,2.4f,0);poe(&HOM.m,v(0,rl_alt(0,0,.05f)-.03f,0),4,y,1,1);FL[NF++]=(Foco){v(-5,3.6f,-7),v(1.1f,.72f,.40f),1};break;}
 case(FIM):{for(int i=0;i<NT_;i++)luz(tocha(i,3.0f-.34f*t),TOC,9,22,2.4f);V f=dir_(262,0);ve(add(mul(f,5200),v(0,920,0)),norm(add(mul(f,-.86f),v(.06f,.42f,.06f))),600,10,6,2.4f,0);break;}
 case(ADEUS):{V f=RUMO;ve(add(mul(f,1050+t*240),v(0,760+t*150,0)),norm(add(f,v(0,1.1f,0))),330,11,3.0f,2.5f,0);break;}
 case(MAPA):case(ROTA):LUZ=v(.74f,.70f,.66f);SOL=norm(v(-.70f,.36f,.45f));CIMA=v(.035f,.050f,.085f);BAIXO=v(0,0,0);HOR=v(.01f,.012f,.02f);luz(PHX,v(1,.72f,.42f),3.4f*(modo==MAPA?1:.8f),2600,2.6f);{static const float CI[9][3]={{-111.65f,35.20f,.7f},{-114.62f,32.69f,.7f},{-110.97f,32.22f,1.3f},{-112.47f,34.55f,.6f},{-111.75f,33.42f,1.5f},{-112.25f,33.60f,1.3f},{-114.05f,35.19f,.5f},{-110.3f,31.55f,.5f},{-111.75f,32.88f,.5f}};double g=RLA.raio*.017453292519943,k=g*cos(34.2*.0174533);for(int i=0;i<9;i++)luz(v((float)((CI[i][0]+112.0)*k),14000,(float)((CI[i][1]-34.2)*g)),v(1,.62f,.30f),1.1f*CI[i][2],1500,3.0f);}
  if(modo==ROTA){for(int i=0;i<3;i++)RO_[i]=i==0?PRE:i==1?PHX:TUC;NR=3;ANDOU=le_peso(cl(t/(DUR*.80f),0,1),.2f,.3f);float L1=len(sub(PHX,PRE)),L2=len(sub(TUC,PHX)),s=ANDOU*(L1+L2);V p=s<L1?mixv(PRE,PHX,s/L1):mixv(PHX,TUC,(s-L1)/L2),f=norm(mixv(norm(sub(PHX,PRE)),norm(sub(TUC,PHX)),ss(-.12f,.12f,(s-L1)/(L1+L2))));f.y=0;p.y+=9000;ve(p,norm(f),46000,9,1500,2.4f,0);luz(PRE,v(.8f,.9f,1),2,1900,2);luz(TUC,v(.8f,.9f,1),2,1900,2);}break;
 default:;}}
// ---------- plano de câmera: movimento, motivo e lente
static Cam camera(int modo,float e,float t){float p=le_peso(e,.22f,.35f);Cam c;V sw=v(-.7071f,0,-.7071f);switch(modo){
 case ABRE:{V K[4]={v(190,262,-640),v(120,280,-470),v(50,300,-300),v(10,318,-150)};c=cm_voo(K,4,v(-40,330,760),.95f,64,p);break;}           /* CAMERA: voo, a fala joga a pessoa em cima da cidade */
 case DOIS:c=cm_lateral(v(0,120,0),add(v(0,120,0),mul(dir_(227.6f,1.9f),17000)),13,-150,p);break;                                                     /* CAMERA: lateral de teleobjetiva, mostra o segundo mistério */
 case CASAS:c=cm_inclina(v(7.4f,1.7f,-16),v(1,7,30),v(-6,62,82),62,p);break;                                                                   /* CAMERA: inclina, da rua quieta para o alto */
 case PROMESSA:{V P=mad(v(0,900,0),sw,150*t);c=cm_faz(P,add(P,add(mul(sw,10000),v(-900*(p-.5f),800,900*(p-.5f)))),40);c.giro=.05f*sinf(t*.7f);break;} /* CAMERA: voo para a frente, rumo à resposta */
 case MAPA:{V a=v(0,1420000,-830000),b=add(PHX,v(-50000,300000,-215000));c=cm_faz(mixv(a,b,p),mixv(v(0,0,-20000),PHX,ss(0,.8f,p)),38);break;}    /* CAMERA: grua que desce do estado até a cidade */
 case CINCO:c=cm_lateral(v(-4,5.2f,-22),v(-16,84,150),54,7,p);break;                                                                          /* CAMERA: lateral baixa, telhado na frente, luzes acendendo */
 case FAMILIA:c=cm_faz(v(8.6f-1.1f*p,1.25f+.25f*p,-1.5f+1.2f*p),v(.8f,17.5f,34),68);break;     /* CAMERA: aproxima por trás da família, de baixo para cima */
 case ROTA:{V a=v(-250000,300000,-390000),b=v(-60000,330000,-470000);c=cm_faz(mixv(a,b,p),v(16000,0,-104000),58);break;}                      /* CAMERA: lateral longa ao lado da rota */
 case MOTOR:c=cm_troca_foco(cm_lateral(v(8.35f,1.52f,.55f),v(4.9f,3.55f,8.6f),44,.35f,p),3.1f,700,e);break;                                    /* CAMERA: troca de foco, dela para as luzes sem som */
 case TELESCOPIO:c=cm_orbita(v(42.45f,1.75f,36.2f),3.9f,-.45f,-25,-5,52,p);break;                                                                  /* CAMERA: órbita, apresenta o telescópio */
 case OCULAR:{V P=v(0,0,0),d=norm(v(0,690,579));d=norm(add(d,mul(v(.55f*(noise(v(t*1.7f,1,0))-.5f),.4f*(noise(v(t*2.1f,2,0))-.5f),.3f*(noise(v(t*1.9f,3,0))-.5f)),.012f)));c=cm_faz(P,mul(d,900),mx(8.6f,5.0f,ss(.35f,.9f,e)));break;} /* CAMERA: aproxima pela ocular, a luz vira duas */
 case ALTO:{V b=JAF;c=cm_grua(add(b,add(mul(RUMO,-176),v(0,44,0))),add(b,add(mul(RUMO,-14),v(0,-20,0))),54,34,p);break;}                                                       /* CAMERA: grua, a cidade pequena lá embaixo */
 case JATOS:{V b=JAF;c=cm_orbita(add(b,mul(RUMO,-14)),68,-10,146,112,47,p);break;}                                                            /* CAMERA: órbita por baixo da asa */
 case ASAS:{V b=v(-2600,900,5200);V f=RUMO;c=cm_revela(add(b,add(mul(f,38),v(8,-66,0))),add(b,add(mul(f,-22),v(0,0,0))),50,add(b,add(mul(f,46),v(14,-98,0))),p);break;}                                  /* CAMERA: revela por baixo, as asas e a formação */
 case DEZ:c=cm_grua(v(60,38,180),v(-260,135,-700),50,72,p);break;                                                                             /* CAMERA: grua, o horizonte vazio */
 case FILA:c=cm_faz(v(0,120,0),add(v(0,120,0),mul(dir_(228.2f,2.1f),17000)),mx(13.0f,11.0f,p));cm_mao(&c,t*1.3f,.0035f);break;                         /* CAMERA: aproxima na mão, como quem filma de casa */
 case SOMEM:c=cm_lateral(v(0,120,0),add(v(0,120,0),mul(dir_(228.2f,1.75f),17000)),10.4f,60,p);break;                                                  /* CAMERA: lateral curta, conta uma por uma */
 case BASE:c=cm_grua(v(-10.5f,1.5f,-3),v(1.0f,5.2f,34),54,2.2f,p);break;                                                                   /* CAMERA: grua no pátio, jatos parados */
 case LONGE:{V a=v(30000,15000,36000),b=v(24000,31000,40000);c=cm_faz(mixv(a,b,p),v(-13000,0,-13000),45);break;}                              /* CAMERA: revela a distância, subindo */
 case SOLTA:c=cm_faz(v(0,900,0),v(0,900,92),50);{float x=-34+62*t,k=ss(.25f,1,e);c.al=v(mx(x,-34+62*.6f+30,k),mx(902,896,k),92);}c.fov=mx(44,58,ss(.2f,1,e));break;        /* CAMERA: inclina, acompanha o jato e fica com a tocha */
 case PANO:c=cm_orbita(add(v(0,420-t*2.3f,18),v(0,3.5f,0)),14.5f,-2.2f,24,-22,50,p);break;                                                    /* CAMERA: órbita em volta do paraquedas */
 case TOCHA:{float h=rl_alt(1.2f,-1,.3f);c=cm_aproxima(v(1.5f,h+1.35f,-2.5f),v(1.2f,h+10.5f,26),64,.16f,p);break;}                                 /* CAMERA: aproxima no chão, a sombra anda */
 case PERTO:c=cm_lateral(v(-3500,150,-3500),add(OLHO,mul(dir_(228.4f,3.2f),13000)),8.0f,-70,p);break;                                          /* CAMERA: lateral bem lenta, é a pergunta */
 case SERRA:{V a=mul(UNE,900),b=mul(UNE,-560);V P=mixv(a,b,p);P.y=mx(YP-330,YP+395,ss(0,.92f,p));c=cm_faz(P,mixv(add(mul(UNE,-1600),v(0,YP+30,0)),add(mul(UNE,-4300),v(0,YP-260,0)),ss(.15f,.95f,p)),54);break;} /* CAMERA: grua por cima da serra, a resposta atrás dela */
 case MESES:c=cm_aproxima(v(.02f,OLHO.y+1.60f,0),v(-.05f,OLHO.y+1.66f,1.4f),50,.10f,p);break;                                                  /* CAMERA: aproxima, folhas passando na frente */
 case ENORME:{float h=rl_alt(0,0,.05f);c=cm_vertigem(v(.50f,h+1.50f,-3.4f),v(.44f,h+1.95f,0),64,8.2f,p);break;}                               /* CAMERA: vertigem, ele igual e a coisa crescendo */
 case FIM:c=cm_chicote(v(0,120,0),add(v(0,120,0),mul(dir_(228.2f,1.9f),5200)),add(mul(dir_(262,0),5200),v(0,780,0)),15,cl((t-1.0f)/(DUR-1.6f)*1.0f,0,1));break; /* CAMERA: chicote, da fila explicada para o V sem prova */
 default:{V a=mul(RUMO,900);c=cm_inclina(v(-120,250,240),add(a,v(0,330,0)),add(mul(RUMO,1700),v(0,1150,0)),58,p);}}                            /* CAMERA: inclina, o V some entre as estrelas */
 if(modo!=FILA&&modo!=OCULAR&&modo!=MAPA&&modo!=ROTA)cm_mao(&c,t,c.fov<20?.0004f:.0022f);return c;}
static float NUV0=3850,NUV1=4130;
static V nuvem(V p,V d,float*t,V c,float j){if(d.y>-.02f)return c;float a=(NUV1-p.y)/d.y,b=(NUV0-p.y)/d.y;if(a<0)a=0;if(b>*t)return c;float s=(b-a)/7,tr=1;V o=v(0,0,0);for(int i=0;i<7;i++){V q=mad(p,d,a+(i+j)*s);float h=(q.y-NUV0)/(NUV1-NUV0),f=ss(.50f,.68f,fbm(v(q.x/820,q.y/420,q.z/820),5)+.10f*noise(v(q.x/90,q.y/90,q.z/90)))*ss(0,.25f,h)*ss(1,.5f,h);if(f<=0)continue;float k=1-expf(-f*s*.011f);V l=add(mul(v(1,.56f,.28f),.050f*(1-h)),mul(v(.55f,.68f,1),.060f*h));o=mad(o,l,tr*k);tr*=1-k;}return add(o,mul(c,tr));}
int main(int ac,char**av){int W=atoi(av[1]),H=atoi(av[2]),f0=atoi(av[3]),f1=atoi(av[4]),stp=atoi(av[5]);(void)ac;
 static Shot S[64];int ns=0;{FILE*g=fopen(av[6],"r");char ln[512];while(fgets(ln,512,g)){if(ln[0]=='#')continue;float*z=(float*)&S[ns];int k=0;char*tk=strtok(ln," \t\n");while(tk&&k<3){z[k++]=atof(tk);tk=strtok(0," \t\n");}if(k==3)ns++;}fclose(g);}
 ASF=tx_abre("asfalto",3,.02f);CAL=tx_abre("calcada",1.92f,.012f);CON=tx_abre("concreto",3,.02f);ARE=tx_abre("areia",1.5f,.02f);SER=tx_abre("serra",50,3);PEN=tx_abre("penhasco",1.83f,.15f);tx_img(&FOL,"letras.ppm");
 cd_abre(&C);vv_abre(&HOM,"homem-olhando");vv_abre(&MUL,"mulher-apontando");vv_abre(&AND,"homem-andando");ml_abre(&JAT,"jato");ml_abre(&TEL,"telescopio");ml_abre(&CAC,"cacto-saguaro");ml_abre(&AR2,"arbusto-2");ml_abre(&AR3,"arbusto-3");ml_abre(&ROC,"rochedo");ml_abre(&RO2,"rochedo-2");ml_abre(&PAR,"paraquedas");ml_abre(&TOR,"predio-torre");ml_abre(&POS,"poste-energia");ml_abre(&CAS,"casa-madeira");ce_abre();
 rl_abre("arizona","",0,1);RLA=RL_G;rl_abre("phoenix","",0,1);RLP=RL_G;
 size_t n_=(size_t)W*H;float*im=malloc(n_*12),*z=malloc(n_*4),*z2=malloc(n_*4),*im2=malloc(n_*12);unsigned char*o=malloc(n_*3);int plano=-1;int so=getenv("ROTULO")!=0;
 int lista[512],nl=0;if(getenv("QUADROS")){char b[4096];snprintf(b,4096,"%s",getenv("QUADROS"));for(char*k=strtok(b,",");k&&nl<512;k=strtok(0,","))lista[nl++]=atoi(k);f0=0;f1=nl;stp=1;}
 for(int fi=f0;fi<f1;fi+=stp){int fr=nl?lista[fi]:fi;float s=fr/30.f;int k=0;while(k<ns-1&&s>=S[k+1].t0-1e-4f)k++;Shot*Q=&S[k];double t0_=omp_get_wtime();MODO=(int)Q->modo;DUR=Q->t1-Q->t0;if(so&&!(MODO==ROTA||MODO==MAPA||MODO==LONGE||MODO==FAMILIA))continue;if(plano!=k){OLHO=v(0,0,0);prepara(MODO);plano=k;}
  float t=s-Q->t0,e=t/DUR,vel=1;TEMPO=MODO==PANO?rt_tempo(t,.25f,1.9f,.22f,.35f,&vel):t;NtCam K3[3];Cam CA;float tq=TEMPO;V jq[3];for(int q=2;q>=0;q--){float d=(q==1?-1:q==2?1:0)/60.f;TEMPO=tq+d*vel;monta(MODO);Cam c_=camera(MODO,cl(e+d/DUR,0,1),MODO==PANO?TEMPO:t+d);V F_,R_,U_;cm_eixos(&c_,&F_,&R_,&U_);K3[q]=nt_cam(c_.P,F_,R_,U_,2*tanf(c_.fov*.00872665f)/H);CA=c_;jq[q]=JAF;}
  if(MODO==ALTO||MODO==JATOS)for(int q=1;q<3;q++)K3[q].P=sub(K3[q].P,sub(jq[q],jq[0]));
  V P=K3[0].P,FF=K3[0].F,R=K3[0].R,U=K3[0].U;float px=K3[0].px;PIX=px;if(CID)cd_transito(&C,t+30,.75f,MODO==ABRE||MODO==DEZ||MODO==ADEUS?900:300);
  if(so){float x,y;
   #define DIZ(n,p) if(le_tela(&K3[0],p,W,H,&x,&y))fprintf(stderr,"[%d,\"%s\",%.1f,%.1f],\n",fr,n,x*1080/W,y*1080/W);
   if(MODO==ROTA){DIZ("pre",PRE)DIZ("phx",PHX)DIZ("tuc",TUC)}if(MODO==MAPA)DIZ("phx",PHX)if(MODO==LONGE){DIZ("phx",v(0,700,0))V g=lugar(-112.716,32.948);g.y=3600;DIZ("jat",g)}if(MODO==FAMILIA){DIZ("v",OCO[1])DIZ("pre",v(-19.5f,45,40))}continue;}
  #define RAIO(X,Y) norm(add(FF,add(mul(R,((X)-W*.5f)*px),mul(U,(H*.5f-(Y))*px))))
  #define COR(D,T) ({V d_=(D);float t_;V c_=cena(P,d_,&t_,0);if(MODO==ALTO)c_=nuvem(P,d_,&t_,c_,h01((int)(d_.x*91731),(int)(d_.y*77711),fr));T=t_;c_;})
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){V d=RAIO(x+.5f,y+.5f);float t;V c=COR(d,t);int i=y*W+x;im[i*3]=c.x;im[i*3+1]=c.y;im[i*3+2]=c.z;z[i]=t*dot(d,FF);}
  memcpy(im2,im,n_*12);memcpy(z2,z,n_*4);double t1_=omp_get_wtime();int lim=getenv("BORDA")?atoi(getenv("BORDA")):5;
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){int i=y*W+x,q=nt_borda(im2,z2,W,H,x,y);if(q>(MODO==TOCHA?3:lim))q=MODO==TOCHA?3:lim;if(!q)continue;
   #define TT(c) mul(c,1/(1+fmaxf((c).x,fmaxf((c).y,(c).z))))
   V m=v(im2[i*3],im2[i*3+1],im2[i*3+2]);m=TT(m);for(int a=0;a<q;a++){float t;V c=COR(RAIO(x+nt_sx(a),y+nt_sy(a)),t);m=add(m,TT(c));}m=mul(m,1.f/(q+1));m=mul(m,1/(1-fminf(fmaxf(m.x,fmaxf(m.y,m.z)),.98f)));im[i*3]=m.x;im[i*3+1]=m.y;im[i*3+2]=m.z;}
  double t2_=omp_get_wtime();int mapa=MODO==MAPA||MODO==ROTA;if(!mapa){ve_tapete(im,z,W,H,&K3[0]);if(!CORPO||1)ce_estrelas(im,z,W,H,FF,R,U,px,9e5f,CID?.050f:MODO==OCULAR?.05f:VIA>.4f?.10f:.055f,MODO==OCULAR?9:6.5f,fr/30.f);}
  for(int i=0;i<NB;i++)brilha(im,z,W,H,&K3[0],B_[i].p,B_[i].cor,B_[i].I,B_[i].r,B_[i].halo);
  float vis=0,sx=0,sy=0;if(MODO==PANO||MODO==TOCHA){if(le_tela(&K3[0],TOF,W,H,&sx,&sy))vis=le_visivel(z,W,H,sx,sy,W*.012f,len(sub(TOF,P))*.97f);}
  if(MODO==CASAS||MODO==MOTOR||MODO==TELESCOPIO||MODO==BASE||MODO==FAMILIA)nt_luz(im,z,W,H,px,1.2f,45,1,.45f);
  float foco=MODO==MOTOR?CA.foco:MODO==TELESCOPIO?3.4f:MODO==MESES?1.40f:MODO==JATOS?30:MODO==PANO?15:MODO==ENORME?60:0;for(size_t i=0;i<n_;i++)if(foco>0&&z[i]>3000)z[i]=3000;if(foco>0)mt_foco(im,z,W,H,foco,(MODO==MESES?11:MODO==JATOS||MODO==PANO?3.5f:MODO==ENORME?4:6.5f)*W/1080.f,(MODO==MESES?20:13)*W/1080.f);
  if(MODO==FIM&&fabsf((t-1.0f)/(DUR-1.6f)-.5f)<.15f){V D=sub(K3[2].F,K3[1].F);cm_borrao(im,W,H,-dot(D,R)/px*.5f,dot(D,U)/px*.5f);}else nt_movimento(im,z,W,H,K3[0],K3[1],K3[2],.5f,0);
  if(vis>0)le_clarao(im,W,H,sx,sy,v(1,.70f,.40f),MODO==PANO?.55f:.65f,vis);le_halo(im,W,H,.20f);le_prisma(im,W,H,MODO==OCULAR?.0032f:.0012f,.012f);
  if(MODO==OCULAR){
   #pragma omp parallel for
   for(int y=0;y<H;y++)for(int x=0;x<W;x++){float r=hypotf(x-W*.5f,y-H*.43f)/(W*.60f),k=ss(1.0f,.965f,r)*(1-.45f*r*r*ss(.4f,1,r)),b=.0035f+.010f*expf(-fabsf(r-1.01f)*60);for(int c=0;c<3;c++){float*q=&im[(y*W+x)*3+c];*q=*q*k+b*(1-k)*(c==0?1.1f:c==1?.95f:.9f);}}}
  Cor cg=MODO==FILA?LE_ARQUIVO:MODO==SOLTA||MODO==PANO||MODO==TOCHA||MODO==SERRA||mapa?LE_EPICO:LE_NOITE;cg.expo=mapa?1.35f:MODO==TOCHA?1.45f:MODO==PANO?1.25f:MODO==BASE?1.35f:MODO==MESES?1.05f:MODO==OCULAR?1.6f:CID?1.65f:2.0f;if(MODO==FILA)cg.expo=2.1f;cg.brilho*=.9f;if(getenv("EXPO"))cg.expo*=atof(getenv("EXPO"));mt_final(im,o,W,H,cg,fr);
  if(getenv("CONTA"))fprintf(stderr,"%d modo %d: raios %.1f s, bordas %.1f s, resto %.1f s, tapete %d\n",fr,MODO,t1_-t0_,t2_-t1_,omp_get_wtime()-t2_,NT);fwrite(o,1,n_*3,stdout);fflush(stdout);}
 return 0;}
