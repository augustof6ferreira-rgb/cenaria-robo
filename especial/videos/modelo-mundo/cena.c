// Modelo MUNDO: recife cheio, campo, lobo à noite, mamutes na neve, Estação Espacial por fora e por dentro, cúpula e asteroide medido. É exemplo, não é vídeo publicado.
// uso: ./esp largura altura quadro0 quadro1 passo planos.txt -> rgb24 no stdout. Compilar e rodar de dentro desta pasta, depois de abre.sh.
// planos.txt: t0 t1 | modo (0 recife, 1 campo, 2 noite, 3 neve, 4 estação, 5 dentro, 6 cúpula, 7 asteroide) | x0 y0 z0 | x1 y1 z1 | olhax olhay olhaz | foco0 foco1 fov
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
#include "../../ferramentas/lente.h"
#include "../../ferramentas/vivo.h"
#include "../../ferramentas/asteroide.h"
#include "../../ferramentas/planeta.h"
#include "../../ferramentas/ceu.h"
typedef struct{float t0,t1,modo,x0,y0,z0,x1,y1,z1,ox,oy,oz,f0,f1,fov;}Shot;
enum{RECIFE,CAMPO,NOITE,NEVE,ESTACAO,DENTRO,CUPULA,PEDRA};static int MODO=-1;
enum{BICHO,COURO,TRAJE,NAVE,GELA,ROCHA};
static Tx CHAO,FOLHAS,AREIA,GELO_,LUAR;static TxImg CEU;static Mata F;static V SOL,LUZ,CIMA,BAIXO,CAM0,CAM1;static float PIX,TEMPO;
typedef struct{Vivo*a;MlPos T;int tipo;float R;V c;}Ser;static Ser S_[260];static int NS;static V CARD;static float CARR;static int CA,CB; // CA..CB = cardume, testado de uma vez
static Vivo SAR[3],TAR,TUB,JUB,AGV,AGV2,CAV,CER,LOB,COR_,TOC,AGU,MAM[3],EST,AJA,DEN,CUP,BEN,OSI;
#define AGUA_Y 13.f
// ---------- terreno
static float alt(float x,float z){if(MODO==RECIFE)return .9f*(noise(v(x*.10f,3,z*.10f))-.5f)+.35f*(noise(v(x*.45f,7,z*.45f))-.5f)+1.5f*ss(2.2f,7,fabsf(x-.3f-.05f*z))*(.5f+noise(v(x*.2f,1,z*.2f)))+ss(24,48,z)*3;
 if(MODO==NEVE)return .55f*(noise(v(x*.07f,2,z*.07f))-.5f)+.10f*(noise(v(x*.5f,5,z*.5f))-.5f)+ss(70,230,z)*(18+46*fbm(v(x*.012f,3,z*.012f),5))*1.0f;
 float h=.9f*(noise(v(x*.06f,2,z*.06f))-.5f)+.16f*(noise(v(x*.5f,5,z*.5f))-.5f);if(MODO==NOITE)h+=1.1f*ss(9,0,hypotf(x-.2f,(z-6.5f)*.8f));return h+ss(45,160,z)*9*fbm(v(x*.02f,8,z*.02f),4);}
static int livre(float x,float z,float r){for(int i=0;i<NS;i++){V o=S_[i].T.o,c=sub(v(x,0,z),o);float a=dot(c,S_[i].T.z),b=dot(c,S_[i].T.x),L=(S_[i].a->m.mx.z-S_[i].a->m.mn.z)*.36f+r,W=(S_[i].a->m.mx.x-S_[i].a->m.mn.x)*.34f+r;if(a*a/(L*L)+b*b/(W*W)<1)return 0;}return 1;}
static float trilha(float x,float z){V a=CAM0,b=sub(CAM1,CAM0);float k=cl(((x-a.x)*b.x+(z-a.z)*b.z)/(b.x*b.x+b.z*b.z+1e-4f),0,1);return hypotf(x-a.x-b.x*k,z-a.z-b.z*k);}
static float altp(float x,float z){if(trilha(x,z)<(MODO==RECIFE?1.5f:.6f))return -99;if(MODO==CAMPO&&fabsf(x-.35f*sinf(z*.1f))<2.1f&&z>2&&z<30&&noise(v(x*2,3,z*2))<.45f)return -99;return alt(x,z);}
static float altg(float x,float z){if(trilha(x,z)<5.2f||(fabsf(x)<1.6f&&z<9))return -99;return alt(x,z);} // coral grande só ao longe
static float altb(float x,float z){if(z<16&&fabsf(x)<3.4f+.12f*z)return -99;return altp(x,z);}
static float alta(float x,float z){if(MODO==NOITE&&x>-4.5f-.02f*z&&x<5+.20f*z&&z<75)return -99;if(z<26&&fabsf(x)<9&&MODO!=NOITE)return -99;if(trilha(x,z)<9||fbm(v(x*.03f,2,z*.03f),3)<.46f)return -99;return alt(x,z)-.1f;}
// ---------- raios
static float bate_ser(V p,V d,float tm,int*qual,MlToque*h){float t=-1;int card=CB>CA;if(card){V o=sub(CARD,p);float b=dot(o,d);card=b>-CARR&&dot(o,o)-b*b<CARR*CARR;}for(int i=0;i<NS;i++){if(i>=CA&&i<CB&&!card){i=CB-1;continue;}V o=sub(S_[i].c,p);float b=dot(o,d),R=S_[i].R;if(b<-R||dot(o,o)-b*b>R*R)continue;MlToque g;float r=ml_raio(&S_[i].a->m,&S_[i].T,p,d,t>0?t:tm,&g);if(r>0){t=r;*qual=i;*h=g;}}return t;}
static float sombra(V q,float g,int n){if(MODO==DENTRO||MODO==CUPULA)return 1;V l=ml_torto(SOL,MODO>=ESTACAO?.004f:MODO==RECIFE?.05f:.006f,0,1,g);for(int i=0;i<NS;i++){if((i>=CA&&i<CB)||S_[i].tipo==GELA)continue;V o=sub(S_[i].c,q);float b=dot(o,l),R=S_[i].R;if(b<-R||dot(o,o)-b*b>R*R)continue;if(ml_anda(&S_[i].a->m,&S_[i].T,q,l,MODO==PEDRA?900:160,0,1)>0)return 0;}if(MODO<=NOITE&&!vg_sol(&F,q,l,n?2:6))return 0;return 1;}
static float terra(V p,V d,float tm){if(MODO>=ESTACAO||(d.y>0&&p.y>(MODO==NEVE?70:14)))return -1;float t=0,o=0;for(int i=0;i<300&&t<tm;i++){V q=mad(p,d,t);float s=q.y-alt(q.x,q.z);if(s<.0008f+.0006f*t){for(int k=0;k<6;k++){float m=(o+t)*.5f;V w=mad(p,d,m);if(w.y<alt(w.x,w.z)+.0005f*m)t=m;else o=m;}return t;}o=t;t+=fmaxf(s*(MODO==NEVE?.5f:.6f),.0006f+.0012f*t);}return -1;}
static V agua(V d){float u=d.y*.5f+.5f;V c=mixv(v(.004f,.045f,.085f),v(.050f,.270f,.360f),ss(.30f,.95f,u));float s=powf(cl(dot(d,SOL),0,1),5);return add(c,mul(v(.16f,.42f,.46f),s*.8f));}
static V fundo(V d){if(MODO==RECIFE)return agua(d);if(MODO==NOITE){float k=cl(d.y,0,1);V c=mixv(v(.030f,.042f,.070f),v(.006f,.010f,.024f),powf(k,.45f));float s=dot(d,SOL);return add(c,mul(v(.10f,.12f,.16f),.30f*powf(cl(s,0,1),60)+.05f*powf(cl(s,0,1),8)));}if(MODO>=ESTACAO)return v(0,0,0);V e=d;if(e.y<.015f)e.y=.015f;V c=tx_volta(&CEU,norm(e),MODO==CAMPO?.47f:.12f,0);if(MODO==NEVE){float y=.3f*c.x+.6f*c.y+.1f*c.z;return mixv(mixv(c,v(y*.95f,y,y*1.05f),.5f),v(.66f,.72f,.80f),.25f+.6f*expf(-fmaxf(d.y,0)*7));}return mixv(mul(c,.85f),v(.90f,.66f,.48f),.45f*expf(-fmaxf(d.y,0)*6));}
static V ar(V c,V d,float t){if(MODO>=ESTACAO)return c;if(MODO==RECIFE){V a=mt_absorve(v(.100f,.036f,.031f),t*.72f);return add(had(c,a),had(agua(d),sub(v(1,1,1),a)));}float k=MODO==NEVE?.0052f:MODO==NOITE?.0042f:.0034f,ne=1-expf(-powf(t*k,1.4f));V a=MODO==NEVE?v(.62f,.69f,.79f):MODO==NOITE?v(.022f,.030f,.050f):v(.72f,.55f,.43f);return mixv(c,add(a,mul(LUZ,.08f*powf(cl(dot(d,SOL),0,1),6))),ne*.94f);}
static V raios_agua(V p,V d,float t,float g){float s=0;int N=12;if(t>34)t=34;for(int i=0;i<N;i++){V q=mad(p,d,t*(i+g)/N);float u=q.x-SOL.x/SOL.y*q.y,w=q.z-SOL.z/SOL.y*q.y;float f=noise(v(u*.55f+TEMPO*.10f,w*.55f,TEMPO*.16f))*noise(v(u*1.5f,w*1.5f-TEMPO*.12f,3));s+=ss(.34f,.62f,f)*expf(-.06f*t*(i+g)/N)*ss(-2,AGUA_Y,q.y);}return mul(v(.10f,.27f,.29f),s/N*t*.05f);}
static V cena(V p,V d,float*zz,int nivel){float g=h01((int)(d.x*91731),(int)(d.y*77711),(int)(d.z*51713));int q_=0;MlToque h,hp;MlPos T;const Malha*M=0;float tm=MODO==PEDRA?3000:MODO>=ESTACAO?400:MODO==RECIFE?90:420;
 float tc=terra(p,d,tm),t=bate_ser(p,d,tc>0?tc:tm,&q_,&h);int tp=t>0?2:tc>0?1:0;if(!tp)t=tm;else if(tp==1)t=tc;if(MODO<=NOITE){float a=vg_raio(&F,p,d,t,&T,&M,&hp);if(a>0){t=a;tp=3;}}
 if(MODO==RECIFE&&d.y>0&&nivel<1){float ta=(AGUA_Y-p.y)/d.y;if(ta<t){V q=mad(p,d,ta),n=mt_ondas(q.x*.7f,q.z*.7f,TEMPO*.8f,.16f),f;n.y=-n.y;V c;if(mt_refrata(d,norm(n),1.33f,&f)){float s=powf(cl(dot(f,SOL),0,1),30);c=add(v(.34f,.62f,.72f),mul(v(3.2f,3.0f,2.6f),s));}else c=v(.020f,.14f,.19f);*zz=ta;return add(ar(c,d,ta*.72f),raios_agua(p,d,ta,g));}}
 if(!tp){*zz=tm;return MODO==RECIFE&&nivel<1?add(agua(d),raios_agua(p,d,40,g)):fundo(d);}
 *zz=t;V q=mad(p,d,t),n,c;float pix=t*PIX,caus=1;if(MODO==RECIFE)caus=.45f+1.5f*mt_causticas((q.x-SOL.x/SOL.y*q.y)*.22f,(q.z-SOL.z/SOL.y*q.y)*.22f,TEMPO*1.3f);V luz=mul(LUZ,caus);if(MODO==PEDRA&&tp==2&&S_[q_].tipo==NAVE)luz=mul(luz,.5f);
 if(tp==2){Ser*s=&S_[q_];Mat a=ml_material(&s->a->m,&s->T,&h,q,d,pix,0,v(0,0,0),&n);
  if(s->tipo==GELA){float z2;V at=nivel<3?cena(mad(q,d,.02f),d,&z2,nivel+2):agua(d);return vv_gelatina(at,n,d,v(.95f,.80f,.90f),add(luz,CIMA));}
  if(s->tipo==ROCHA)ad_rocha(&s->T,&LUAR,q,38,pix,v(.060f,.062f,.067f),&a,&n);if(s->tipo==TRAJE)vv_traje(s->a,&s->T,&h,pix,0,v(.3f,.3f,.3f),&a,&n);
  float esc=MODO==PEDRA&&s->tipo==ROCHA?30:MODO==DENTRO?.9f:MODO==CUPULA?.45f:s->tipo==NAVE?3:s->R*.45f;V o=mad(q,n,s->tipo==ROCHA?.35f:MODO==ESTACAO?.03f:.006f);float som=sombra(o,g,0),oc=ml_oclusao(&s->a->m,&s->T,o,n,esc,MODO==DENTRO||MODO==CUPULA?8:4,g);if(MODO>=CAMPO&&MODO<=NEVE&&s->tipo==BICHO)oc*=mx(.45f,1,ss(0,.5f,q.y-alt(q.x,q.z)));
  V r=norm(mad(d,n,-2*dot(d,n))),rf=MODO<=NEVE?fundo(r):r.y<-.15f?mul(v(.16f,.26f,.46f),1.1f):v(.004f,.004f,.006f);if(MODO==DENTRO)rf=v(.55f,.56f,.58f);if(MODO>=ESTACAO&&MODO!=DENTRO&&a.metal>.4f)rf=add(rf,mul(LUZ,powf(cl(dot(r,SOL),0,1),900)*7));
  if(a.cor.x>3){*zz=t;return mul(a.cor,.42f);}if(MODO==DENTRO||MODO==CUPULA){a.metal=fminf(a.metal,.15f);a.rug=fmaxf(a.rug,.42f);}
  c=ml_ilumina(a,n,d,SOL,luz,som,CIMA,BAIXO,rf,oc);if(s->tipo==BICHO&&MODO!=RECIFE)c=add(c,mul(had(a.cor,LUZ),.35f*som*powf(cl(1-fabsf(dot(n,d)),0,1),3)*(.3f+.7f*cl(dot(d,SOL),0,1))));} // pelo: a contraluz acende a borda
 else if(tp==3){Mat a=ml_material(M,&T,&hp,q,d,pix,0,v(0,0,0),&n);int fo=ml_folha(M,&hp);if(MODO==RECIFE){a.cor=vg_coral(a.cor,T.o,1);a.rug=.7f;a.metal=0;}else{if(fo)a.rug=.62f;float k=h01((int)(T.o.x*7),(int)(T.o.z*7),3);a.cor=had(a.cor,MODO==CAMPO?mixv(v(1.15f,1.12f,.66f),v(1.7f,1.35f,.72f),k):v(.9f,1,.9f));}
  V o=mad(q,n,fo?(dot(n,SOL)<0?-.004f:.004f):.006f);if(!fo&&(M->mx.y-M->mn.y)*T.e>3)o=mad(o,SOL,.7f);float som=sombra(o,g,nivel),base=alt(T.o.x,T.o.z),oc=cl(.32f+.60f*(q.y-base)/fmaxf((M->mx.y-M->mn.y)*T.e*.6f,.12f),.28f,1);c=ml_ilumina(a,n,d,SOL,luz,som,CIMA,BAIXO,CIMA,oc);if(fo)c=add(c,ml_passa(a,n,d,SOL,mul(LUZ,.9f),som));}
 else{float e=.03f+t*PIX;n=norm(v(alt(q.x-e,q.z)-alt(q.x+e,q.z),2*e,alt(q.x,q.z-e)-alt(q.x,q.z+e)));V r;Mat a={{0,0,0},.9f,0,0,{0,0,0}};float oc=1;const Tx*X=MODO==RECIFE?&AREIA:MODO==NEVE?&GELO_:&CHAO;float l=tx_lod(X,pix);a.cor=tx_chao(X,q.x,q.z,l,&r);V n0=n;n=tx_chao_normal(X,q.x,q.z,n,l,1);oc=.5f+.5f*r.z;
  if(MODO==RECIFE)a.cor=mul(a.cor,1.05f);else if(MODO==NEVE){float pe=ss(.74f,.60f,n0.y+.10f*(fbm(v(q.x*.08f,2,q.z*.08f),4)-.5f));a.cor=mixv(v(.80f,.83f,.88f),v(.13f,.125f,.13f),pe);a.cor=mul(a.cor,.86f+.2f*r.x);a.rug=.75f;}else a.cor=vg_longe(mul(a.cor,.8f),q.x,q.z,t);if(MODO==CAMPO)a.cor=had(a.cor,v(1.35f,1.12f,.75f));
  V o=mad(q,n,.006f);float som=sombra(o,g,nivel);for(int i=0;i<NS;i++){if(i>=CA&&i<CB)continue;V k=sub(q,S_[i].T.o);float R=S_[i].R;if(dot(k,k)<R*R)oc*=mx(.35f,1,ml_oclusao(&S_[i].a->m,&S_[i].T,o,n,R*.35f,4,g));}
  c=ml_ilumina(a,n,d,SOL,luz,som,CIMA,BAIXO,CIMA,oc);}
 c=ar(c,d,t);if(MODO==RECIFE&&nivel<1)c=add(c,raios_agua(p,d,t,g));return c;}
static void poe(Vivo*a,MlPos T,int tipo){Ser*s=&S_[NS++];s->a=a;s->T=T;s->tipo=tipo;V c=mul(add(a->m.mn,a->m.mx),.5f);s->R=len(sub(a->m.mx,c))*T.e;s->c=add(T.o,mul(ml_fora(&T,c),T.e));}
static void ser(Vivo*a,float x,float z,float giro,float afunda,int tipo){V n=norm(v(alt(x-.5f,z)-alt(x+.5f,z),2.4f,alt(x,z-.5f)-alt(x,z+.5f)));poe(a,ml_pos(v(x,alt(x,z)-afunda,z),giro,n,1),tipo);}
static V frente(float giro){float a=giro*.0174533f;return v(sinf(a),0,cosf(a));}
/** bicho que anda em linha reta: sai de (x,z), na direção giro, a vel metros por segundo, com o pé firme */
static void caminha(Vivo*a,float x,float z,float giro,float vel,float afunda){float m=vel*TEMPO;vv_anda(a,m+x*.37f);V f=frente(giro);ser(a,x+f.x*m,z+f.z*m,giro,afunda,BICHO);}
static void monta(int modo){MODO=modo;NS=0;CA=CB=0;
 if(modo==RECIFE){SOL=norm(v(.28f,.86f,.34f));LUZ=v(2.7f,2.8f,2.5f);CIMA=v(.27f,.47f,.52f);BAIXO=v(.09f,.12f,.10f);vv_nada(&TAR,TEMPO*.35f,VV_ASA,.75f);vv_nada(&TUB,TEMPO*.55f,VV_PEIXE,1);vv_pose(&JUB,TEMPO*.13f);vv_nada(&AGV,TEMPO*.4f,VV_SINO,1);vv_nada(&AGV2,TEMPO*.4f+.45f,VV_SINO,1);for(int i=0;i<3;i++)vv_pose(&SAR[i],TEMPO*2.2f+i*.33f);
  poe(&TAR,ml_pos(v(-.85f+TEMPO*.16f,2.15f+.05f*sinf(TEMPO),4.6f-TEMPO*.10f),118,norm(v(.22f,1,.30f)),1),BICHO);poe(&TUB,ml_pos(v(4.2f-TEMPO*.85f,4.1f,13.5f),-82,v(0,1,0),1),BICHO);poe(&JUB,ml_pos(v(-6.5f+TEMPO*.7f,6.6f,27),70,norm(v(.1f,1,-.1f)),1),BICHO);poe(&AGV,ml_pos(v(1.25f,2.35f+TEMPO*.03f,4.2f),0,norm(v(.12f,1,.05f)),.62f),GELA);poe(&AGV2,ml_pos(v(2.2f,3.9f+TEMPO*.03f,7.4f),40,norm(v(-.15f,1,.1f)),.8f),GELA);
  CA=NS;CARD=v(-.4f+.1f*TEMPO,5.0f,10.5f);CARR=3.4f;for(int i=0;i<210;i++){float a=i*2.39996f+TEMPO*.42f,r=.35f+2.5f*sqrtf(h01(i,1,9)),y=(h01(i,2,9)-.5f)*2.3f*(1-.25f*r/2.8f);float gi=-a*57.29578f+(h01(i,3,9)-.5f)*26;poe(&SAR[i%3],ml_pos(add(CARD,v(r*cosf(a),y+.10f*sinf(TEMPO*1.3f+i),r*sinf(a)*.8f)),gi,norm(v(.25f*(h01(i,4,9)-.5f),1,.2f*(h01(i,5,9)-.5f))),1.15f+.5f*h01(i,6,9)),BICHO);}CB=NS;}
 if(modo==CAMPO){SOL=norm(v(-.74f,.36f,.42f));LUZ=v(4.7f,3.5f,2.3f);CIMA=v(.40f,.42f,.46f);BAIXO=v(.11f,.085f,.045f);caminha(&CAV,-1.2f,6.4f,62,1.25f,.02f);caminha(&CER,2.4f,12.5f,-112,.8f,.02f);vv_nada(&AGU,TEMPO*1.3f,VV_ASA,.75f);poe(&AGU,ml_pos(v(1.5f-TEMPO*.75f,3.75f,6.2f+TEMPO*.3f),-66,norm(v(-.25f,1,.25f)),1.15f),BICHO);}
 if(modo==NOITE){SOL=norm(v(.42f,.50f,.76f));LUZ=v(.95f,1.08f,1.38f);CIMA=v(.060f,.076f,.115f);BAIXO=v(.010f,.013f,.016f);caminha(&LOB,1.20f,5.2f,-124,.55f,.01f);ser(&TOC,-.50f,3.25f,30,.06f,BICHO);{float y=alt(-.50f,3.25f)+.49f;poe(&COR_,ml_pos(v(-.40f,y,3.22f),138,v(0,1,0),1),BICHO);}}
 if(modo==NEVE){SOL=norm(v(.72f,.34f,.30f));LUZ=v(3.5f,3.1f,2.7f);CIMA=v(.44f,.52f,.66f);BAIXO=v(.34f,.37f,.42f);static const float X[3][3]={{.9f,11.5f,-142},{-4.6f,19,-150},{5.2f,27,-146}};for(int i=0;i<3;i++)caminha(&MAM[i],X[i][0],X[i][1],X[i][2],.95f,.09f);}
 if(modo==ESTACAO){SOL=norm(v(.62f,.52f,-.58f));LUZ=v(2.1f,2.06f,1.99f);CIMA=v(.012f,.013f,.017f);BAIXO=v(.12f,.20f,.34f);poe(&EST,ml_pos(v(4,-6,118),58+TEMPO*.35f,norm(v(.20f,.94f,-.28f)),1),NAVE);float a=TEMPO*.12f;poe(&AJA,ml_pos(v(-.42f+.05f*TEMPO,-1.55f,5.0f),158+TEMPO*4,norm(v(-.22f+.05f*sinf(a),.95f,.10f)),1),TRAJE);}
 if(modo==DENTRO){SOL=norm(v(.1f,1,-.2f));LUZ=v(.75f,.76f,.78f);CIMA=v(.60f,.61f,.63f);BAIXO=v(.34f,.34f,.35f);poe(&DEN,ml_pos(v(0,0,0),0,v(0,1,0),1),NAVE);}
 if(modo==CUPULA){SOL=norm(v(.3f,-.9f,.3f));LUZ=v(.34f,.44f,.60f);CIMA=v(.17f,.17f,.17f);BAIXO=v(.34f,.44f,.60f);poe(&CUP,ml_pos(v(0,0,0),0,v(0,1,0),1),NAVE);}
 if(modo==PEDRA){SOL=norm(v(-.72f,.32f,-.45f));LUZ=v(4.4f,4.3f,4.1f);CIMA=v(.006f,.006f,.008f);BAIXO=v(.02f,.02f,.02f);poe(&BEN,ml_pos(v(40,-265,900),TEMPO*1.2f,norm(v(.15f,1,-.1f)),1),ROCHA);poe(&OSI,ml_pos(v(-1.6f+.08f*TEMPO,-1.2f,15),-38,norm(v(.25f,1,-.15f)),1),NAVE);}}
int main(int ac,char**av){int W=atoi(av[1]),H=atoi(av[2]),f0=atoi(av[3]),f1=atoi(av[4]),stp=atoi(av[5]);(void)ac;
 static Shot S[64];int ns=0;{FILE*g=fopen(av[6],"r");char ln[512];while(fgets(ln,512,g)){if(ln[0]=='#')continue;float*z=(float*)&S[ns];int k=0;char*tk=strtok(ln," \t\n");while(tk&&k<15){z[k++]=atof(tk);tk=strtok(0," \t\n");}if(k==15)ns++;}fclose(g);}
 CHAO=tx_abre("floresta",3.15f,.06f);AREIA=tx_abre("areia",2.4f,.05f);GELO_=tx_abre("neve",3.0f,.05f);LUAR=tx_abre("lua_rocha",45,3);
 vv_abre(&SAR[0],"sardinha");SAR[1]=vv_copia(&SAR[0]);SAR[2]=vv_copia(&SAR[0]);vv_abre(&TAR,"tartaruga");vv_abre(&TUB,"tubarao");vv_abre(&JUB,"baleia-jubarte");vv_abre(&AGV,"agua-viva");AGV2=vv_copia(&AGV);vv_abre(&CAV,"cavalo");vv_abre(&CER,"cervo");vv_abre(&LOB,"lobo");vv_abre(&COR_,"coruja");vv_abre(&TOC,"toco");vv_abre(&AGU,"aguia");vv_abre(&MAM[0],"mamute");MAM[1]=vv_copia(&MAM[0]);MAM[2]=vv_copia(&MAM[0]);vv_abre(&EST,"estacao");vv_abre(&AJA,"astronauta-jato");vv_abre(&DEN,"estacao-dentro");vv_abre(&CUP,"estacao-cupula");vv_abre(&BEN,"asteroide-bennu");vv_abre(&OSI,"osiris-rex");EST.m.vivo=DEN.m.vivo=CUP.m.vivo=0;
 static Planeta TER,LUA_;TER=pl_abre(PL_TERRA);LUA_=pl_abre(PL_LUA);ce_abre();int mata=-1,ceu=-1,plano=-1;
 size_t n_=(size_t)W*H;float*im=malloc(n_*12),*z=malloc(n_*4),*z2=malloc(n_*4),*im2=malloc(n_*12);unsigned char*o=malloc(n_*3);
 for(int fr=f0;fr<f1;fr+=stp){float s=fr/30.f;int k=0;while(k<ns-1&&s>=S[k+1].t0-1e-4f)k++;Shot*Q=&S[k];double t0_=omp_get_wtime();float e0=cl((s-Q->t0)/(Q->t1-Q->t0),0,1);int modo=(int)Q->modo;TEMPO=s-Q->t0;CAM0=v(Q->x0,0,Q->z0);CAM1=v(Q->x1,0,Q->z1);MODO=modo;
  if(modo<=NOITE&&mata!=modo){if(modo==RECIFE){F=vg_recife(altp,1,5);F.c[2].alt=altg;F.c[1].e1=1.3f;}else{F=vg_mata(modo==CAMPO?VG_BEIRA:VG_MATA,altp,alta,modo==CAMPO?.9f:1,7);F.c[2].alt=altb;if(modo==NOITE)F.c[1].e1=1.0f;if(modo==CAMPO){F.c[1].cheio=.45f;F.c[1].e1=1.0f;}}mata=modo;plano=-1;}int ce=modo==CAMPO?1:0;if((modo==CAMPO||modo==NEVE)&&ce!=ceu){tx_img(&CEU,ce?TX_PASTA"ceu_tarde_volta.ppm":TX_PASTA"ceu_nuvens_volta.ppm");ceu=ce;}
  if(modo<=NOITE&&plano!=k){float t_=TEMPO;TEMPO=0;monta(modo);vg_planta(&F,Q->x0,Q->z0);TEMPO=t_;plano=k;}monta(modo);int esp=modo>=ESTACAO||modo==NOITE;
  NtCam K3[3];for(int q=0;q<3;q++){float e=(s+(q==1?-1:q==2?1:0)/60.f-Q->t0)/(Q->t1-Q->t0);V P=v(mx(Q->x0,Q->x1,e),mx(Q->y0,Q->y1,e),mx(Q->z0,Q->z1,e)),F_=norm(sub(v(Q->ox,Q->oy,Q->oz),P)),R=norm(cross(modo==CUPULA?v(0,0,1):v(0,1,0),F_));K3[q]=nt_cam(P,F_,R,cross(F_,R),2*tanf(Q->fov*.5f*M_PI/180)/H);}
  V P=K3[0].P,FF=K3[0].F,R=K3[0].R,U=K3[0].U;float px=K3[0].px;PIX=px;if(modo==ESTACAO)pl_poe(&TER,v(40,-150,105),150,-48+TEMPO*.25f,23.4f);if(modo==CUPULA)pl_poe(&TER,v(10,-172,6),150,-72+TEMPO*.25f,23.4f);if(modo==NOITE)pl_poe(&LUA_,mul(norm(v(.13f,.315f,1)),400),400*.0046f*1.6f,0,0);if(modo==PEDRA)pl_poe(&TER,mul(norm(v(-.13f,.36f,1)),900),11,-60,23.4f);if(esp)ce_vira(83.8f,-1,v(.1f,.35f,1),20);
  #define RAIO(X,Y) norm(add(FF,add(mul(R,((X)-W*.5f)*px),mul(U,(H*.5f-(Y))*px))))
  #define COR(D,T) ({V d_=(D);float t_;V c_=cena(P,d_,&t_,0);if(esp&&t_>=(modo==PEDRA?2999:modo==NOITE?419:399)){float w_=1e6f;V fu=add(c_,ce_via(d_,px,modo==NOITE?.35f:.12f));c_=modo==NOITE?pl_cena(&LUA_,P,d_,norm(v(.05f,.1f,-1)),v(2.6f,2.55f,2.4f),px,fu,&w_):modo==DENTRO?c_:pl_cena(&TER,P,d_,modo==CUPULA?norm(v(.5f,.8f,.1f)):SOL,v(3.0f,2.95f,2.85f),px,fu,&w_);t_=w_<1e6f?5000:1e5f;}T=t_;c_;})
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){V d=RAIO(x+.5f,y+.5f);float t;V c=COR(d,t);int i=y*W+x;im[i*3]=c.x;im[i*3+1]=c.y;im[i*3+2]=c.z;z[i]=t*dot(d,FF);}
  memcpy(im2,im,n_*12);memcpy(z2,z,n_*4);double t1_=omp_get_wtime();int lim=getenv("BORDA")?atoi(getenv("BORDA")):3;
  #pragma omp parallel for schedule(dynamic,4)
  for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){int i=y*W+x,q=nt_borda(im2,z2,W,H,x,y);if(q>lim)q=lim;if(!q)continue;
   #define TT(c) mul(c,1/(1+fmaxf((c).x,fmaxf((c).y,(c).z))))
   V m=v(im2[i*3],im2[i*3+1],im2[i*3+2]);m=TT(m);for(int a=0;a<q;a++){float t;V c=COR(RAIO(x+nt_sx(a),y+nt_sy(a)),t);m=add(m,TT(c));}m=mul(m,1.f/(q+1));m=mul(m,1/(1-fminf(fmaxf(m.x,fmaxf(m.y,m.z)),.98f)));im[i*3]=m.x;im[i*3+1]=m.y;im[i*3+2]=m.z;}
  if(esp&&modo!=DENTRO)ce_estrelas(im,z,W,H,FF,R,U,px,2e4f,modo==NOITE?.55f:.10f,modo==NOITE?6:5,modo==NOITE?TEMPO:0);for(size_t i=0;i<n_;i++)z[i]=fminf(z[i],modo==PEDRA?3000:420);
  if(modo<=NEVE||modo==DENTRO)nt_luz(im,z,W,H,px,modo==DENTRO?.5f:.9f,45,1,.45f);if(modo!=ESTACAO&&modo!=PEDRA)mt_foco(im,z,W,H,mx(Q->f0,Q->f1,e0),(modo==DENTRO?2:5)*W/1080.f,13*W/1080.f);nt_movimento(im,z,W,H,K3[0],K3[1],K3[2],.5f,0);
  if(modo==RECIFE)le_poeira(im,z,W,H,&K3[0],TEMPO,2.6f,700,v(.50f,.90f,.95f),v(.03f,-.05f,.01f));if(modo==NEVE)le_poeira(im,z,W,H,&K3[0],TEMPO,3.2f,2200,v(1.7f,1.75f,1.85f),v(-.9f,-.55f,.2f)); // neve marinha e neve no vento
  Cor cg=modo==CAMPO?MT_COR_QUENTE:modo==NOITE||modo==NEVE?MT_COR_FRIA:MT_COR_NEUTRA;static const float EX[]={1.30f,.95f,2.0f,.66f,.92f,.95f,.62f,1.05f};cg.expo=EX[modo];cg.brilho*=.7f;mt_final(im,o,W,H,cg,fr);
  if(getenv("CONTA"))fprintf(stderr,"%d: raios %.1f s, bordas %.1f s\n",fr,t1_-t0_,omp_get_wtime()-t1_);fwrite(o,1,n_*3,stdout);fflush(stdout);}
 return 0;}
