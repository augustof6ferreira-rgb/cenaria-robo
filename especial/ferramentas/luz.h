// luz.h — céu, temperatura de cor, sombra, rebote, luz que atravessa, chão molhado e névoa. Inclua DEPOIS de materiais.h. Tudo começa com lz_.
#ifndef LUZ_H
#define LUZ_H
// ---- TEMPERATURA DE COR: 1800 vela · 2700 lâmpada quente · 4000 neutra · 5600 sol · 7500 sombra · 10000 céu azul e luar de cinema
static inline V lz_kelvin(float T){T=cl(T,1000,15000)/100;float r,g,b;if(T<=66){r=255;g=99.47f*logf(T)-161.12f;b=T<=19?0:138.52f*logf(T-10)-305.04f;}else{r=329.7f*powf(T-60,-.1332f);g=288.12f*powf(T-60,-.0755f);b=255;}
 r=cl(r,0,255)/255;g=cl(g,0,255)/255;b=cl(b,0,255)/255;return v(powf(r,2.2f),powf(g,2.2f),powf(b,2.2f));}
/** QUEDA DA LUZ com a distância, sem estourar de perto */
static inline float lz_queda(float d){return 1/(.145f+d*d);}
// ---- LUZ DO CÉU: cor que vem de cada direção; use como fundo e como ambiente (cima = lz_ceu(para cima), baixo = cor do chão)
typedef struct{V zenite,horizonte,chao,sol;V dsol;float disco;}Ceu;
static inline V lz_ceu(const Ceu*c,V d){float y=d.y;V r=y>0?mixv(c->horizonte,c->zenite,1-expf(-y*3.2f)):mixv(c->horizonte,c->chao,1-expf(y*9));float s=cl(dot(d,c->dsol),0,1);return add(r,mul(c->sol,.10f*powf(s,6)+.35f*powf(s,48)+(c->disco>0&&s>c->disco?9:0)));}
// ---- SOMBRA MACIA E SOMBRA DE CONTATO. f = distância até a cena
/** larg = tamanho aparente da luz: .02 dura (sol sem ar) .. .30 muito macia (nublado, painel) */
static inline float lz_sombra(float(*f)(V),V p,V l,float tmax,float larg,int passos){float r=1,t=.012f;for(int i=0;i<passos&&t<tmax;i++){float h=f(mad(p,l,t));r=fminf(r,h/(larg*t)*.5f+.5f);if(r<.005f)return 0;t+=cl(h*.8f,.010f,.30f);}return ss(0,1,r);}
/** escurece onde duas coisas se encostam: r = alcance do escuro, d = distância até o vizinho */
static inline float lz_contato(float r,float d){return .22f+.78f*ss(0,r,d);}
static inline float lz_oclusao(float(*f)(V),V p,V n,float alcance){float o=0,w=1;for(int i=1;i<=4;i++){float h=alcance*i*.25f;o+=(h-fminf(f(mad(p,n,h)),h))*w;w*=.68f;}return cl(1-1.9f*o/alcance,0,1);}
// ---- REBOTE: a cor do vizinho pinta o objeto. cor = cor do vizinho, luz = luz que bate nele, lado = direção até ele, perto = distância
static inline V lz_rebote(V alb,V n,V lado,V cor,V luz,float perto){return had(alb,mul(had(cor,luz),.72f*cl(.5f+.5f*dot(n,lado),0,1)*lz_queda(perto)*.145f));}
/** CONTORNO: fio de luz que separa o objeto do fundo. l = de onde vem (atrás do objeto) */
static inline float lz_contorno(V n,V d,V l,float fino){float c=1-cl(-dot(n,d),0,1);return powf(c,fino)*cl(.35f+dot(n,l),0,1);}
// ---- LUZ QUE ATRAVESSA: folha, tecido, asa, gelo fino (translúcido) e gelo, cera, pele, cristal leitoso (por dentro)
/** passa = quanto atravessa (.7 folha). Devolve a luz vinda de trás já tingida pela cor */
static inline V lz_translucida(V alb,V n,V d,V l,V luz,float passa){float atras=cl(-dot(n,l),0,1),olho=powf(cl(dot(d,l),0,1),3);V c=v(powf(alb.x,.7f),powf(alb.y,.7f),powf(alb.z,.7f));return had(had(c,luz),v(passa*(atras*.55f+olho*.9f),passa*(atras*.55f+olho*.9f),passa*(atras*.45f+olho*.6f)));}
/** espalhamento por dentro: mede a espessura na direção da luz. esp = distância que a luz atravessa (m); cor = cor de dentro */
static inline V lz_por_dentro(float(*f)(V),V p,V n,V l,V luz,V cor,float esp){float s=0;for(int i=1;i<=4;i++){float h=esp*i*.25f;s+=fmaxf(0,h+f(mad(mad(p,n,-.004f),l,h)))/h;}s*=.25f;return had(had(cor,luz),mul(v(1,.85f,.75f),cl(s,0,1.4f)*(.35f+.65f*cl(.5f+.5f*dot(n,l),0,1))));}
// ---- CHÃO MOLHADO E ESPELHO PLANO
/** poças: 0 seco, 1 água parada. alt = altura do chão no ponto (as poças ficam no baixo) */
static inline float lz_poca(float x,float z,float alt,float nivel){return ss(nivel+.030f,nivel-.004f,alt+.05f*(noise(v(x*2.1f,4,z*2.1f))-.5f));}
/** aplica o molhado no material: escurece, alisa e zera o relevo onde a água cobre */
static inline void lz_molha(Mat*m,float w){m->cor=mul(m->cor,mx(1,.45f,w));m->rug=mx(m->rug,.045f,w);m->forca*=1-w;}
static inline V lz_espelho(V d,V n){return norm(mad(d,n,-2*dot(d,n)));} // trace a cena de novo nessa direção e some com mt_fresnel_agua
// ---- NÉVOA DE ALTURA: densa embaixo, some em cima. Conta exata, sem passos: pode usar em todo pixel
/** a = densidade no chão (y = 0), b = quão rápido some com a altura. Devolve quanto da cena ainda aparece */
static inline float lz_nevoa(V p,V d,float t,float a,float b){float k=d.y*b;float i=fabsf(k)<1e-4f?t:(1-expf(-k*t))/k;return expf(-a*expf(-b*p.y)*i);}
#endif
