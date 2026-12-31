// planeta.h — planeta inteiro com mapa real, relevo medido, nuvens com sombra, luzes da noite, reflexo do mar e atmosfera calculada. Inclua DEPOIS de materiais.h e texturas.h. Tudo começa com pl_.
// Mapas em especial/mapas: terra (cor, noite, nuvens), lua (cor, rel), marte (cor, rel), jupiter e europa (cor). Exemplo: videos/modelo-ceu/cena.c
#ifndef PLANETA_H
#define PLANETA_H
#define PL_PASTA "../../mapas/"
enum{PL_TERRA,PL_LUA,PL_MARTE,PL_JUPITER,PL_EUROPA};
typedef struct{int tipo;V c;float r,lon,lonn,forca;V eixo,ex,ez;TxImg cor,rel,noite,nuv;}Planeta; // lon = longitude (graus) virada para quem olha do lado -z; lonn = giro extra das nuvens; forca = exagero do relevo
static void pl_img(TxImg*t,const char*n){char b[200];snprintf(b,200,PL_PASTA"%s.ppm",n);tx_img(t,b);}
static Planeta pl_abre(int tipo){static const char*N[]={"terra","lua","marte","jupiter","europa"};Planeta P;memset(&P,0,sizeof P);P.tipo=tipo;P.r=1;P.forca=tipo==PL_MARTE?1.4f:1.15f;char b[64];snprintf(b,64,"%s_cor",N[tipo]);pl_img(&P.cor,b);if(tipo==PL_LUA||tipo==PL_MARTE){snprintf(b,64,"%s_rel",N[tipo]);pl_img(&P.rel,b);}if(tipo==PL_TERRA){pl_img(&P.noite,"terra_noite");pl_img(&P.nuv,"terra_nuvens");}P.eixo=v(0,1,0);return P;}
/** lugar, tamanho e giro. lon = longitude no meio do disco; incl = inclinação do eixo em graus (Terra 23.4, Marte 25.2) */
static void pl_poe(Planeta*P,V c,float r,float lon,float incl){P->c=c;P->r=r;P->lon=lon;float a=incl*.0174533f;P->eixo=v(sinf(a),cosf(a),0);P->ex=v(cosf(a),-sinf(a),0);P->ez=v(0,0,1);}
static inline float pl_bola(V p,V d,V c,float r,float*t2){V o=sub(p,c);float b=dot(o,d);V q=mad(o,d,-b);float h=r*r-dot(q,q);if(h<0)return -1;h=sqrtf(h);if(t2)*t2=-b+h;return -b-h;}
static inline void pl_uv(const Planeta*P,V n,float giro,float*u,float*w,float*lat){float x=dot(n,P->ex),y=dot(n,P->eixo),z=dot(n,P->ez);float lo=atan2f(x,-z)*57.29578f+P->lon+giro;*lat=asinf(cl(y,-1,1));*u=lo/360+.5f;*w=.5f-*lat/MT_PI;}
/** luz espalhada pelo ar da Terra ou pela poeira de Marte. Devolve a luz somada; *passa = quanto do fundo ainda aparece */
static V pl_ar(const Planeta*P,V p,V d,float t0,float t1,V sol,V*passa){int mt=P->tipo==PL_MARTE;float R=P->r,Hr=(mt?.0033f:.00126f)*R,Hm=(mt?.0033f:.00020f)*R;V br=mul(mt?v(9.0f,5.6f,3.1f):v(37,86,211),1/R);float bm=(mt?3.f:14.f)/R;V s=v(0,0,0),sm=s;float or_=0,om=0;int N=16;float dt=(t1-t0)/N,mu=dot(d,sol),fr=.0597f*(1+mu*mu),g=mt?.62f:.76f,fm=.1194f*(1-g*g)*(1+mu*mu)/((2+g*g)*powf(fmaxf(1+g*g-2*g*mu,1e-3f),1.5f));
 for(int i=0;i<N;i++){V q=mad(p,d,t0+(i+.5f)*dt);float h=len(sub(q,P->c))-R,a=expf(-fmaxf(h,0)/Hr)*dt,b=expf(-fmaxf(h,0)/Hm)*dt;or_+=a;om+=b;float t2;if(pl_bola(q,sol,P->c,R*.9995f,&t2)>0&&t2>0)continue;pl_bola(q,sol,P->c,R*1.012f,&t2);float lr=0,lm=0,e=t2/6;for(int j=0;j<6;j++){float k=fmaxf(len(sub(mad(q,sol,(j+.5f)*e),P->c))-R,0);lr+=expf(-k/Hr)*e;lm+=expf(-k/Hm)*e;}V x=v(expf(-br.x*(lr+or_)-bm*1.1f*(lm+om)),expf(-br.y*(lr+or_)-bm*1.1f*(lm+om)),expf(-br.z*(lr+or_)-bm*1.1f*(lm+om)));s=mad(s,x,a);sm=mad(sm,x,b);}
 *passa=v(expf(-br.x*or_-bm*1.1f*om),expf(-br.y*or_-bm*1.1f*om),expf(-br.z*or_-bm*1.1f*om));return mul(add(mul(had(s,br),fr),mul(sm,bm*fm)),mt?9.f:15.f);}
/** cor do planeta na direção d sobre o fundo já calculado. *t recebe a distância quando bate no planeta (senão não muda). luz = cor e força do sol (perto de 3) */
static V pl_cena(const Planeta*P,V p,V d,V sol,V luz,float pix1,V fundo,float*t){float t2,h=pl_bola(p,d,P->c,P->r,&t2);int ar=P->tipo==PL_TERRA||P->tipo==PL_MARTE;V c=fundo;if(h>0&&h<*t){*t=h;V q=mad(p,d,h),n0=norm(sub(q,P->c)),n=n0;float u,w,la,pix=h*pix1/P->r,nv=fmaxf(-dot(n0,d),.06f);pl_uv(P,n0,0,&u,&w,&la);float lod=log2f(fmaxf(pix*P->cor.w/(6.2832f*sqrtf(nv)),1e-3f));V m=tx_le(&P->cor,u,cl(w,.001f,.999f),lod,1);
  V N=norm(sub(P->eixo,mul(n0,dot(P->eixo,n0)))),E=cross(N,n0);if(dot(cross(P->eixo,n0),E)*1>0)E=mul(E,1);{float a,b,cc;pl_uv(P,norm(mad(n0,E,.01f)),0,&a,&b,&cc);a-=u;a-=floorf(a+.5f);if(a<0)E=mul(E,-1);}
  if(P->rel.n){V r=tx_le(&P->rel,u,cl(w,.001f,.999f),log2f(fmaxf(pix*P->rel.w/(6.2832f*sqrtf(nv)),1e-3f)),0);
   #define PL_I(x) (atanhf(cl(((x)*255-127.5f)/127,-.985f,.985f))/6)
   n=norm(sub(n0,add(mul(E,PL_I(r.x)*P->forca),mul(N,PL_I(r.y)*P->forca))));}
  float nl0=dot(n0,sol),nl=cl(dot(n,sol),0,1)*ss(-.03f,.04f,nl0);V vv=mul(d,-1);
  if(P->tipo==PL_LUA||P->tipo==PL_EUROPA){float f=nl/(nl+nv+.05f)*1.45f*(1+.35f*powf(cl(dot(vv,sol),0,1),6));c=mul(had(m,luz),f*(P->tipo==PL_LUA?.62f:.8f));}
  else if(P->tipo==PL_TERRA){float mar=ss(1.15f,1.9f,m.z/fmaxf(m.x,.004f))*ss(.30f,.12f,m.x);float nu=tx_le(&P->nuv,u+P->lonn/360,cl(w,.001f,.999f),log2f(fmaxf(pix*P->nuv.w/6.2832f,1e-3f)),0).x;if(pix<.0012f){V g=mul(n0,260);nu=cl(nu+(fbm(g,5)-.5f)*.55f*ss(.03f,.30f,nu)*ss(.0012f,.0003f,pix),0,1);}
   V s2=norm(mad(n0,sub(sol,mul(n0,nl0)),-.0035f/fmaxf(nl0,.12f)));float a,b,l2;pl_uv(P,s2,0,&a,&b,&l2);float so=tx_le(&P->nuv,a+P->lonn/360,cl(b,.001f,.999f),2,0).x;c=mul(had(had(m,v(.92f,.88f,.80f)),luz),nl*(1-.62f*so));float es=mt_ggx(n0,sol,vv,.24f);c=add(c,mul(luz,mar*nl*es*.030f*(1-so)));
   V co=mul(luz,.74f*(nl*.92f+.06f*ss(-.12f,.1f,nl0)));c=mixv(c,co,ss(.02f,.85f,nu)*.94f);float no=ss(.06f,-.10f,nl0);if(no>0){V k=tx_le(&P->noite,u,cl(w,.001f,.999f),lod,1);float l=.3f*k.x+.59f*k.y+.11f*k.z;c=add(c,mul(v(1.0f,.62f,.27f),no*ss(.045f,.36f,l)*2.2f*(1-.85f*nu)));}}
  else c=mul(had(P->tipo==PL_MARTE?had(m,v(1.10f,.92f,.74f)):m,luz),nl*.95f);
  if(P->tipo==PL_JUPITER)c=mul(c,.25f+.75f*powf(nv,.45f));}
 if(ar){float a1,a0=pl_bola(p,d,P->c,P->r*1.012f,&a1);if(a1>0&&a1>a0&&(a0>-1e8f)&&(a0>0||len(sub(p,P->c))<P->r*1.012f)){V T;float fim=h>0?fminf(h,a1):a1;V s=pl_ar(P,p,d,fmaxf(a0,0),fim,sol,&T);c=add(had(c,T),had(s,mul(luz,P->tipo==PL_MARTE?.30f:.23f)));}}
 return c;}
#endif
