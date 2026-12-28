// materiais.h — materiais, luz e lente de cinema para as cenas 3D do Cenaria.
// Como usar: na cena.c, DEPOIS de definir V, v, add, sub, mul, mad, had, dot, cross, len, norm, cl, ss, mx, mixv, h01, noise e fbm:
//   #include "../../ferramentas/materiais.h"
// Tudo começa com mt_. Cores em luz linear. Exemplo completo: videos/modelo-materiais/cena.c
#ifndef MATERIAIS_H
#define MATERIAIS_H
#define MT_PI 3.14159265f

// ---------------------------------------------------------------- 1. RUÍDO PROCEDURAL (além de noise e fbm)
/** células (Worley): devolve a distância ao ponto mais perto; *d2 = segundo mais perto; *id = número 0..1 da célula */
static inline float mt_celula(V p,float*d2,float*id){int i=(int)floorf(p.x),j=(int)floorf(p.y),k=(int)floorf(p.z);float a=9,b=9,n=0;
 for(int z=-1;z<=1;z++)for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){int X=i+x,Y=j+y,Z=k+z;float dx=X+h01(X,Y,Z)-p.x,dy=Y+h01(X,Y,Z+911)-p.y,dz=Z+h01(X,Y,Z+1823)-p.z,d=dx*dx+dy*dy+dz*dz;if(d<a){b=a;a=d;n=h01(X,Y,Z+77);}else if(d<b)b=d;}
 if(d2)*d2=sqrtf(b);if(id)*id=n;return sqrtf(a);}
/** cristas: bom para rocha, dobra e rachadura (0..1) */
static inline float mt_crista(V p,int o){float a=.5f,s=0,t=0;for(int i=0;i<o;i++){float n=1-fabsf(2*noise(p)-1);s+=a*n*n;t+=a;p=v(p.x*2.07f+11,p.y*2.07f+3,p.z*2.07f+7);a*=.5f;}return s/t;}

// ---------------------------------------------------------------- 3 e 5. MATERIAIS: cor, relevo fino (bump) e brilho que varia (roughness)
enum{MT_ROCHA,MT_OURO,MT_ALUMINIO,MT_TINTA,MT_GELO,MT_AREIA,MT_BORRACHA,MT_ROCHA_MOLHADA,MT_LAVA};
typedef struct{V cor;float rug,metal,forca;V emis;}Mat; // rug = 0 espelho .. 1 fosco; forca = força do relevo

/** altura do relevo em cada ponto (unidade: a mesma da cena; 1 = 1 metro nos exemplos) */
static inline float mt_altura(int m,V p){
 switch(m){
  case MT_ROCHA:case MT_ROCHA_MOLHADA:return .55f*fbm(mul(p,9),4)+.30f*mt_crista(mul(p,21),3)+.10f*noise(mul(p,120));
  case MT_OURO:{float id,d2,h=0;V w=mul(v(noise(mul(p,5)),noise(add(mul(p,5),v(9,4,2))),noise(add(mul(p,5),v(3,8,5)))),1.5f); // folha amassada: pedaços com inclinação própria, sem sulco entre eles
   for(int k=0;k<2;k++){V q=add(mul(v(p.x,p.y*1.35f,p.z),k?26.f:11.f),mul(w,k?1.7f:1));mt_celula(q,&d2,&id);float a=id*47,b=id*91;h+=(sinf(a)*p.x+cosf(b)*p.y+cosf(a)*p.z)*(k?4.5f:7.5f);}return h+.42f*mt_crista(mul(p,13),3)+.05f*noise(mul(p,60));}
  case MT_ALUMINIO:return .12f*noise(v(p.x*260,p.y*7,p.z*260)); // escovado
  case MT_TINTA:return .10f*noise(mul(p,190))+.10f*noise(mul(p,31)); // casca de laranja bem leve
  case MT_GELO:{float d2,d=mt_celula(mul(p,5),&d2,0);return .35f*fbm(mul(p,7),3)-.55f*ss(.09f,0,d2-d);}
  case MT_AREIA:return .5f*noise(mul(p,240))+.5f*noise(mul(p,110));
  case MT_LAVA:{float d2,d=mt_celula(add(mul(p,3.4f),mul(v(noise(mul(p,6)),0,noise(mul(p,6.4f))),.5f)),&d2,0);return .9f*ss(0,.28f,d2-d)+.35f*fbm(mul(p,14),3);}
  default:return .2f*noise(mul(p,60));}}

/** normal com relevo: n = normal lisa, e = tamanho do detalhe (use ~ metade do pixel na distância do ponto, no mínimo .0008) */
static inline V mt_relevo(int m,V p,V n,float forca,float e){float h=mt_altura(m,p);V g=v(mt_altura(m,v(p.x+e,p.y,p.z))-h,mt_altura(m,v(p.x,p.y+e,p.z))-h,mt_altura(m,v(p.x,p.y,p.z+e))-h);
 g=mul(g,forca/e);g=mad(g,n,-dot(g,n));float l=len(g);if(l>1.6f)g=mul(g,1.6f/l);return norm(sub(n,g));}

static inline Mat mt_material(int m,V p){Mat r={v(.5f,.5f,.5f),.6f,0,.02f,v(0,0,0)};float g=fbm(mul(p,3.1f),3),f=fbm(mul(p,26),3);
 switch(m){
  case MT_ROCHA:case MT_ROCHA_MOLHADA:r.cor=mixv(v(.17f,.13f,.10f),v(.42f,.33f,.25f),ss(.30f,.70f,g));r.cor=mul(r.cor,.65f+.7f*f);r.rug=.72f+.25f*f;r.forca=.030f;
   if(m==MT_ROCHA_MOLHADA){r.cor=mul(r.cor,.55f);r.rug=mx(.10f,.42f,ss(.35f,.70f,f));r.forca=.018f;}break;
  case MT_OURO:r.cor=mixv(v(1.0f,.66f,.24f),v(.98f,.56f,.17f),g);r.metal=1;r.rug=.10f+.16f*f+.16f*ss(.55f,.75f,g);r.forca=.036f;break;
  case MT_ALUMINIO:r.cor=v(.80f,.81f,.83f);r.metal=1;r.rug=.24f+.26f*f+.20f*ss(.55f,.70f,g);r.forca=.0022f;break;
  case MT_TINTA:{float risco=ss(.80f,.90f,mt_crista(v(p.x*5,p.y*23,p.z*5),2));r.cor=mixv(v(.80f,.79f,.76f),v(.55f,.47f,.38f),ss(.42f,.85f,g)*.75f+.20f*risco);r.rug=.30f+.38f*f+.15f*ss(.5f,.8f,g);r.forca=.004f;break;} // pintura com poeira e riscos
  case MT_GELO:r.cor=mixv(v(.55f,.72f,.85f),v(.90f,.95f,1),ss(.3f,.7f,f));r.rug=.08f+.45f*ss(.42f,.70f,g);r.forca=.020f;break;
  case MT_AREIA:r.cor=mul(mixv(v(.40f,.27f,.16f),v(.58f,.42f,.27f),g),.75f+.5f*noise(mul(p,170)));r.rug=.93f;r.forca=.0040f;break;
  case MT_BORRACHA:r.cor=v(.030f,.030f,.034f);r.rug=.50f+.3f*f;r.forca=.004f;break;
  case MT_LAVA:{float h=mt_altura(m,p),q=ss(.42f,.05f,h);r.cor=v(.05f,.040f,.038f);r.rug=.55f+.4f*f;r.forca=.05f;r.emis=v(7*q*q,1.5f*q*q*q,.12f*q*q*q*q);break;}}
 return r;}

// ---------------------------------------------------------------- 2 e 7. LUZES: painel de estúdio (softbox) e lâmpadas de cena (practical)
typedef struct{V c,u,w;float hu,hw;V cor;}Painel;   // centro, eixos unitários, meia largura e meia altura; cor = brilho
typedef struct{V p,dir;float cone;V cor;}Lamp;      // cone = cosseno do meio ângulo (use -1 para lâmpada que ilumina tudo)
/** painel virado para o ponto alvo */
static inline Painel mt_painel(V c,V alvo,float hu,float hw,V cor){V n=norm(sub(alvo,c)),u=norm(cross(fabsf(n.y)>.95f?v(1,0,0):v(0,1,0),n));Painel r={c,u,cross(n,u),hu,hw,cor};return r;}
static inline V mt_luz_difusa(const Painel*L,V p,V n){V s=v(0,0,0);for(int i=0;i<4;i++){V q=mad(mad(L->c,L->u,L->hu*(i&1?.55f:-.55f)),L->w,L->hw*(i&2?.55f:-.55f));V d=sub(q,p);float r2=dot(d,d),r=sqrtf(r2);d=mul(d,1/r);float ca=cl(dot(n,d),0,1),cb=fabsf(dot(cross(L->u,L->w),d));s=mad(s,L->cor,ca*cb/(MT_PI*r2+4*L->hu*L->hw));}return mul(s,L->hu*L->hw);}
/** reflexo do painel na superfície: nítido no metal polido, espalhado no fosco */
static inline float mt_reflexo(const Painel*L,V p,V r,float rug){V n=cross(L->u,L->w);float b=dot(r,n);if(fabsf(b)<1e-4f)return 0;float t=dot(sub(L->c,p),n)/b;if(t<=0)return 0;V q=sub(mad(p,r,t),L->c);float w=.03f*L->hu+rug*rug*t*1.5f,a=fabsf(dot(q,L->u))-L->hu,c=fabsf(dot(q,L->w))-L->hw;
 return ss(w,-w,a)*ss(w,-w,c)*(L->hu*L->hw)/((L->hu+w*.5f)*(L->hw+w*.5f));}
static inline V mt_fresnel(V f0,float c,float rug){float k=1-cl(c,0,1);k=k*k*k*k*k;float m=1-rug;return v(f0.x+(fmaxf(m,f0.x)-f0.x)*k,f0.y+(fmaxf(m,f0.y)-f0.y)*k,f0.z+(fmaxf(m,f0.z)-f0.z)*k);}
/** brilho de lâmpada pontual (GGX) */
static inline float mt_ggx(V n,V l,V vv,float rug){V h=norm(add(l,vv));float a=fmaxf(rug*rug,.012f),a2=a*a,nh=cl(dot(n,h),0,1),nl=cl(dot(n,l),0,1),nv=cl(dot(n,vv),.02f,1),d=nh*nh*(a2-1)+1,k=(rug+1)*(rug+1)/8;return fminf(a2/(MT_PI*d*d),60)*.25f/((nv*(1-k)+k)*(nl*(1-k)+k));}
/** luz completa de um ponto. amb = cor do ambiente vindo de cima e de baixo; oc = oclusão 0..1; sp/sl = sombra de cada painel e lâmpada (0..1; 0 = NULL) */
static inline V mt_ilumina(Mat m,V p,V n,V d,const Painel*L,int nl,const float*sp,const Lamp*K,int nk,const float*sl,V cima,V baixo,float oc){V vv=mul(d,-1);float nv=cl(dot(n,vv),.02f,1);V r=mad(d,n,-2*dot(d,n));V f0=mixv(v(.04f,.04f,.04f),m.cor,m.metal),F_=mt_fresnel(f0,nv,m.rug),cd=mul(m.cor,1-m.metal),o=m.emis;
 float so=cl(powf(nv+oc,2)-1+oc,0,1);o=add(o,mul(had(cd,mixv(baixo,cima,.5f+.5f*n.y)),oc));o=add(o,mul(had(F_,mixv(baixo,cima,ss(-.25f-m.rug*.5f,.35f+m.rug*.5f,r.y))),so));
 for(int i=0;i<nl;i++){float s=sp?sp[i]:1;o=add(o,mul(had(cd,mt_luz_difusa(&L[i],p,n)),s*3));o=add(o,mul(had(F_,L[i].cor),mt_reflexo(&L[i],p,r,m.rug)*(.25f+.75f*s)*so));}
 for(int i=0;i<nk;i++){V l=sub(K[i].p,p);float r2=dot(l,l);l=mul(l,1/sqrtf(r2+1e-9f));float a=cl(dot(n,l),0,1);if(a<=0)continue;float c=K[i].cone<=-1?1:ss(K[i].cone,mx(K[i].cone,1,.45f),-dot(l,K[i].dir));if(c<=0)continue;float s=(sl?sl[i]:1)*c*a/(r2+.02f);V h=norm(add(l,vv));o=add(o,had(K[i].cor,mul(add(mul(cd,1/MT_PI),mul(mt_fresnel(f0,dot(h,vv),0),mt_ggx(n,l,vv,m.rug))),s)));}
 return o;}

// ---------------------------------------------------------------- 6. ÁGUA E VIDRO: refração, reflexo e luz dançando no fundo
/** raio que entra no líquido. eta = 1/1.33 para água, 1/1.27 metano, 1/1.5 vidro (ao sair, o inverso). Devolve 0 se só reflete */
static inline int mt_refrata(V d,V n,float eta,V*o){float c=-dot(n,d),k=1-eta*eta*(1-c*c);if(k<0)return 0;*o=norm(add(mul(d,eta),mul(n,eta*c-sqrtf(k))));return 1;}
static inline float mt_fresnel_agua(float c,float ior){float r=(1-ior)/(1+ior);r*=r;float k=1-cl(c,0,1);return r+(1-r)*k*k*k*k*k;}
/** normal da superfície com ondinhas; f = força (.02 calmo, .12 agitado) */
static inline V mt_ondas(float x,float z,float t,float f){
 #define MT_H(a,b) (noise(v((a)*2.3f+t*.35f,(b)*2.3f,t*.30f))*.60f+noise(v((a)*6.1f-t*.5f,(b)*5.3f+t*.4f,t*.6f+9))*.24f+noise(v((a)*15.f,(b)*13.f-t*1.1f,t*.9f+4))*.08f)
 float e=.02f,h=MT_H(x,z);return norm(v(-(MT_H(x+e,z)-h)/e*f,1,-(MT_H(x,z+e)-h)/e*f));}
/** rede de luz no fundo da água (some com a profundidade) */
static inline float mt_causticas(float x,float z,float t){float a=1-fabsf(2*noise(v(x*3.1f+t*.30f,z*3.1f,t*.35f))-1),b=1-fabsf(2*noise(v(x*3.7f+5,z*3.7f-t*.28f,t*.31f+7))-1);float c=fminf(a,b);return powf(c,5)*2.4f;}
static inline V mt_absorve(V cor,float dist){return v(expf(-cor.x*dist),expf(-cor.y*dist),expf(-cor.z*dist));} // cor = quanto cada cor some por metro

// ---------------------------------------------------------------- 8. VAPOR COM VOLUME: soma luz e devolve quanto do fundo ainda aparece
/** dens(q) = densidade por metro; jit = h01(x,y,quadro) para tirar as faixas; as lâmpadas acendem o vapor (facho visível) */
static inline V mt_vapor(V p,V d,float t0,float t1,int passos,float jit,float(*dens)(V),V luz,const Lamp*K,int nk,float*T){V c=v(0,0,0);float tr=1,s=(t1-t0)/passos;if(s<=0){*T=1;return c;}
 for(int i=0;i<passos&&tr>.02f;i++){V q=mad(p,d,t0+(i+jit)*s);float a=dens(q);if(a<1e-4f)continue;V L_=luz;for(int k=0;k<nk;k++){V l=sub(K[k].p,q);float r2=dot(l,l);l=mul(l,1/sqrtf(r2+1e-9f));float cn=K[k].cone<=-1?1:ss(K[k].cone,mx(K[k].cone,1,.35f),-dot(l,K[k].dir));float g=dot(l,d),ph=.05f+.10f*(.5f+.5f*g)*(.5f+.5f*g);L_=mad(L_,K[k].cor,cn*ph/(r2+.03f));}
  float e=expf(-a*s);c=mad(c,L_,tr*(1-e));tr*=e;}
 *T=tr;return c;}

// ---------------------------------------------------------------- 4. OBJETOS ESPALHADOS: cada um com tamanho, giro e forma próprios
/** pedras arredondadas espalhadas no chão (y = 0 no centro delas): p relativo ao chão, esc = distância média, cheio = 0..1. *id = número da pedra */
static inline float mt_pedras(V p,float esc,float cheio,int seed,float*id){float X=p.x/esc-.5f,Z=p.z/esc-.5f;int i=(int)floorf(X),j=(int)floorf(Z);float m=.30f*esc;if(p.y>.62f*esc)return fmaxf(p.y-.45f*esc,m*.5f);
 for(int a=0;a<2;a++)for(int b=0;b<2;b++){int I=i+a,J=j+b;float h=h01(I,J,seed);if(h>cheio)continue;float r=esc*(.16f+.27f*h01(I,J,seed+1)*h01(I,J,seed+6)+.04f),cx=(I+.5f+.36f*(h01(I,J,seed+2)-.5f))*esc,cz=(J+.5f+.36f*(h01(I,J,seed+3)-.5f))*esc,g=6.283f*h01(I,J,seed+4),cs=cosf(g),sn=sinf(g);
  V q=v(p.x-cx,p.y-r*.18f,p.z-cz);q=v(q.x*cs-q.z*sn,q.y,q.x*sn+q.z*cs);V R_=v(r,r*(.52f+.30f*h01(I,J,seed+5)),r*(.68f+.3f*h01(I,J,seed+7)));V k=v(q.x/R_.x,q.y/R_.y,q.z/R_.z);float k0=len(k),k1=len(v(k.x/R_.x,k.y/R_.y,k.z/R_.z));float d=k0*(k0-1)/k1;if(d<.3f*r){V w=mul(q,1.7f/r);d+=(noise(v(w.x+I*3.1f,w.y,w.z+J*1.7f))-.5f)*.20f*r;}if(d<m){m=d;if(id)*id=h01(I,J,seed+8);}}
 return m;}

// ---------------------------------------------------------------- 9. FOCO DE CINEMA (profundidade de campo)
/** im = cor linear, z = distância de cada pixel. foco = distância nítida; abertura = desfoque em pixels para algo muito longe; maxr = teto em pixels */
static void mt_foco(float*im,const float*z,int W,int H,float foco,float abertura,float maxr){float*o=(float*)malloc((size_t)W*H*12),*cc=(float*)malloc((size_t)W*H*4);
 #pragma omp parallel for
 for(int i=0;i<W*H;i++)cc[i]=cl(fabsf(1-foco/fmaxf(z[i],.01f))*abertura,0,maxr);
 int G=12,gw=W/G+1,gh=H/G+1,al=(int)(maxr/G)+1;float*g0=(float*)calloc((size_t)gw*gh,4),*g1=(float*)calloc((size_t)gw*gh,4); // maior desfoque da vizinhança: as amostras ficam juntas onde o foco é quase nítido
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){float*q=&g0[(y/G)*gw+x/G];if(cc[y*W+x]>*q)*q=cc[y*W+x];}
 for(int y=0;y<gh;y++)for(int x=0;x<gw;x++){float m=0;for(int b=-al;b<=al;b++)for(int a=-al;a<=al;a++){int X=x+a,Y=y+b;if(X<0||Y<0||X>=gw||Y>=gh)continue;float q=g0[Y*gw+X],d=(fmaxf(abs(a),abs(b))-1)*G;if(q>d&&q>m)m=q;}g1[y*gw+x]=m;}
 #pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){int i=y*W+x;float c0=cc[i],z0=z[i],rm=fmaxf(g1[(y/G)*gw+x/G],1),s[3]={im[i*3],im[i*3+1],im[i*3+2]},w=1;float rot=6.283f*h01(x,y,5);
  int N=rm<1.2f?0:rm<6?28:64;for(int k=0;k<N;k++){float r=rm*sqrtf((k+.5f)/N),a=k*2.3999632f+rot;int X=x+(int)lrintf(r*cosf(a)),Y=y+(int)lrintf(r*sinf(a));if(X<0||Y<0||X>=W||Y>=H)continue;int j=Y*W+X;float c=cc[j];if(z[j]>z0)c=fminf(c,c0*2);float g=ss(r-1.5f,r+1.5f,c)*(c0>.8f||c>1?1:0);g/=fmaxf(c*c,1)/fmaxf(c0*c0,1)>1?fmaxf(c*c,1)/fmaxf(c0*c0,1):1;s[0]+=g*im[j*3];s[1]+=g*im[j*3+1];s[2]+=g*im[j*3+2];w+=g;}
  o[i*3]=s[0]/w;o[i*3+1]=s[1]/w;o[i*3+2]=s[2]/w;}
 // alisa o pontilhado das amostras só onde há desfoque
 #pragma omp parallel for
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){int i=y*W+x;int q=cc[i]>1.5f||(x>2&&y>2&&x<W-3&&y<H-3&&(cc[i-3]>2.5f||cc[i+3]>2.5f||cc[i-3*W]>2.5f||cc[i+3*W]>2.5f));if(!q||x<1||y<1||x>=W-1||y>=H-1){for(int k=0;k<3;k++)im[i*3+k]=o[i*3+k];continue;}
  for(int k=0;k<3;k++){float s=0;for(int b=-1;b<=1;b++)for(int a=-1;a<=1;a++)s+=fminf(o[(i+b*W+a)*3+k],20)*(a?1:2)*(b?1:2);im[i*3+k]=s/16;}}
 free(o);free(cc);free(g0);free(g1);}

// ---------------------------------------------------------------- 10. BRILHO DA LENTE + COR DE CINEMA
static void mt_borra(float*a,float*t,int w,int h,float sg){int Q=(int)(3*sg)+1;if(Q>90)Q=90;float k[96],s=0;for(int i=0;i<=Q;i++){k[i]=expf(-.5f*i*i/(sg*sg));s+=i?2*k[i]:k[i];}for(int i=0;i<=Q;i++)k[i]/=s;
 #pragma omp parallel for
 for(int y=0;y<h;y++)for(int x=0;x<w;x++)for(int c=0;c<3;c++){float r=a[(y*w+x)*3+c]*k[0];for(int i=1;i<=Q;i++)r+=k[i]*(a[(y*w+(x-i<0?0:x-i))*3+c]+a[(y*w+(x+i>=w?w-1:x+i))*3+c]);t[(y*w+x)*3+c]=r;}
 #pragma omp parallel for
 for(int y=0;y<h;y++)for(int x=0;x<w;x++)for(int c=0;c<3;c++){float r=t[(y*w+x)*3+c]*k[0];for(int i=1;i<=Q;i++)r+=k[i]*(t[((y-i<0?0:y-i)*w+x)*3+c]+t[((y+i>=h?h-1:y+i)*w+x)*3+c]);a[(y*w+x)*3+c]=r;}}
static inline float mt_aces(float x){x=fmaxf(x,0);return cl(x*(2.51f*x+.03f)/(x*(2.43f*x+.59f)+.14f),0,1);}
typedef struct{float expo,brilho,contraste,satura;V sombra,luz;float vinheta,grao;}Cor; // sombra e luz = tingimento (1,1,1 = neutro)
static const Cor MT_COR_QUENTE={1,.10f,1.06f,1.10f,{.90f,1.00f,1.10f},{1.06f,1.00f,.93f},.26f,.010f}, // sombras azuladas, luzes douradas
 MT_COR_FRIA={1,.10f,1.08f,1.02f,{.90f,.98f,1.12f},{.98f,1.00f,1.04f},.28f,.010f}, MT_COR_NEUTRA={1,.08f,1.03f,1.05f,{1,1,1},{1,1,1},.20f,.008f};
/** última etapa: tira número inválido, soma o brilho, aplica cor, vinheta e grão e grava em o (rgb24) */
static void mt_final(float*im,unsigned char*o,int W,int H,Cor c,int quadro){int w=W/4,h=H/4;size_t n=(size_t)w*h*3;float*q=(float*)calloc(n,4),*a=(float*)malloc(n*4),*b=(float*)malloc(n*4),*t=(float*)malloc(n*4);
 #pragma omp parallel for
 for(int i=0;i<W*H*3;i++){union{float f;unsigned u;}z;z.f=im[i];if((z.u&0x7f800000u)==0x7f800000u||(z.u>>31))im[i]=0;else if(im[i]>60)im[i]=60;}
 #pragma omp parallel for
 for(int y=0;y<h;y++)for(int x=0;x<w;x++)for(int k=0;k<3;k++){float s=0;for(int j=0;j<4;j++)for(int i=0;i<4;i++)s+=fminf(im[((y*4+j)*W+x*4+i)*3+k],14);s/=16;q[(y*w+x)*3+k]=s*ss(.35f,1.5f,s);}
 mt_borra(q,t,w,h,W/540.f*1.0f);memcpy(a,q,n*4);mt_borra(a,t,w,h,W/540.f*3.6f);memcpy(b,a,n*4);mt_borra(b,t,w,h,W/540.f*11);
 #pragma omp parallel for
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){float gx=cl((x+.5f)/4-.5f,0,w-1.001f),gy=cl((y+.5f)/4-.5f,0,h-1.001f);int i=gx,j=gy;gx-=i;gy-=j;float p[3];float dx=(x-W*.5f)/W,dy=(y-H*.5f)/H,vg=1-c.vinheta*ss(.10f,.62f,dx*dx*1.1f+dy*dy*1.5f)*1.6f,gr=(h01(x,y,quadro*3+1)+h01(x,y,quadro*3+2)-1)*c.grao;
  for(int k=0;k<3;k++){
   #define MT_B(z) (((z)[(j*w+i)*3+k]*(1-gx)+(z)[(j*w+i+1)*3+k]*gx)*(1-gy)+((z)[((j+1)*w+i)*3+k]*(1-gx)+(z)[((j+1)*w+i+1)*3+k]*gx)*gy)
   p[k]=(im[(y*W+x)*3+k]+c.brilho*(MT_B(q)*.9f+MT_B(a)*1.1f+MT_B(b)*1.5f))*c.expo*fmaxf(vg,0);}
  float Y=.2126f*p[0]+.7152f*p[1]+.0722f*p[2],m=ss(.02f,.55f,Y);p[0]*=mx(c.sombra.x,c.luz.x,m);p[1]*=mx(c.sombra.y,c.luz.y,m);p[2]*=mx(c.sombra.z,c.luz.z,m);
  for(int k=0;k<3;k++){float s=mt_aces(Y+(p[k]-Y)*c.satura);s=powf(s,1/2.2f);s=.5f+(s-.5f)*c.contraste+gr;o[(y*W+x)*3+k]=(unsigned char)(cl(s,0,1)*255+.5f);}}
 free(q);free(a);free(b);free(t);}
#endif
