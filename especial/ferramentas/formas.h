// formas.h — formas de verdade, deslocamento e folhagem recortada. Inclua DEPOIS de materiais.h. Tudo começa com fm_.
#ifndef FORMAS_H
#define FORMAS_H
// ---- FORMAS REAIS: nada de canto vivo; na vida toda quina tem um arredondado (b) que pega luz
static inline float fm_caixa(V p,V t,float b){V q=v(fabsf(p.x)-t.x+b,fabsf(p.y)-t.y+b,fabsf(p.z)-t.z+b);return len(v(fmaxf(q.x,0),fmaxf(q.y,0),fmaxf(q.z,0)))+fminf(fmaxf(q.x,fmaxf(q.y,q.z)),0)-b;}
static inline float fm_cilindro(V p,float r,float h,float b){float x=sqrtf(p.x*p.x+p.z*p.z)-r+b,y=fabsf(p.y)-h+b;return fminf(fmaxf(x,y),0)+sqrtf(fmaxf(x,0)*fmaxf(x,0)+fmaxf(y,0)*fmaxf(y,0))-b;}
static inline float fm_barra(V p,V a,V b,float ra,float rb){V q=sub(p,a),e=sub(b,a);float h=cl(dot(q,e)/dot(e,e),0,1);return len(mad(q,e,-h))-mx(ra,rb,h);}
static inline float fm_anel(V p,float R_,float r){float x=sqrtf(p.x*p.x+p.z*p.z)-R_;return sqrtf(x*x+p.y*p.y)-r;}
/** junta duas formas com solda macia de tamanho k (derretido, orgânico); fm_corta = tira b de a com borda macia */
static inline float fm_une(float a,float b,float k){float h=fmaxf(k-fabsf(a-b),0)/k;return fminf(a,b)-h*h*k*.25f;}
static inline float fm_corta(float a,float b,float k){float h=fmaxf(k-fabsf(a+b),0)/k;return fmaxf(a,-b)+h*h*k*.25f;}
/** repete n vezes em volta do eixo y (janelas, parafusos, pás): devolve o ponto na primeira cópia e o número dela em *id */
static inline V fm_roda(V p,int n,int*id){float s=6.2831853f/n,a=atan2f(p.z,p.x),k=floorf(a/s+.5f);if(id)*id=((int)k+n)%n;a-=k*s;float r=sqrtf(p.x*p.x+p.z*p.z);return v(r*cosf(a),p.y,r*sinf(a));}
// ---- DESLOCAMENTO: muda a forma de verdade (aparece na silhueta e na sombra). O relevo de materiais.h só engana a luz: use os dois juntos.
/** rocha lascada: some à distância da forma lisa. Multiplique o passo da marcha por ~0.6 depois de usar */
static inline float fm_rocha(V p,float amp){float d2,d=mt_celula(mul(p,1.7f),&d2,0);return amp*(1.1f*(fbm(mul(p,1.3f),4)-.5f)+.45f*(d2-d)-.35f*mt_crista(mul(p,2.9f),3));}
/** cordas de lava esfriada, dunas pequenas, dobras: (x,z) no chão, giro = direção */
static inline float fm_cordas(float x,float z,float giro,float amp){float c=cosf(giro),s=sinf(giro),a=x*c-z*s,b=x*s+z*c;float w=noise(v(a*1.1f,2,b*1.1f))*3.2f+noise(v(a*3.7f,5,b*3.7f))*.7f;float r=sinf((b+w*.45f)*17+a*1.5f);return amp*(1-fabsf(r))*(.35f+.65f*noise(v(a*.9f+7,1,b*.9f)));}
// ---- TEXTURAS PRONTAS (0..1) além de noise, fbm, mt_celula e mt_crista
static inline float fm_camadas(V p,float n){return noise(v(p.x*.7f,(p.y+.22f*fbm(mul(p,1.6f),4))*n,p.z*.7f));} // rocha sedimentar, casca de gelo
static inline float fm_ferrugem(V p){return ss(.50f,.66f,fbm(mul(p,4.2f),5)+.18f*noise(mul(p,31))-.09f);}
static inline float fm_risco(V p,float n){return ss(.86f,.97f,noise(v(p.x*n*.15f,p.y*n,p.z*n*.15f)));}
// ---- FOLHAGEM RECORTADA (alpha-cut): uma folha é um cartão plano com recorte; leve mesmo com muitas
typedef struct{V base,dir,lado;float comp,larg,curva;int tipo;float tom;}Folha; // dir e lado unitários e perpendiculares; tipo 0 = samambaia, 1 = lâmina de capim
/** u = 0 na base e 1 na ponta; w = -1..1 de lado a lado. Devolve 1 se o ponto é folha; *nerv = perto da nervura */
static inline int fm_recorte(int tipo,float u,float w,float*nerv){if(u<0||u>1)return 0;float a=fabsf(w);*nerv=ss(.05f,0,a);
 if(tipo==1)return a<.95f*sqrtf(u*.6f+.4f)*(1-u*u*u);
 if(a<.022f*(1.4f-u))return 1;if(u<.10f)return 0;float L_=.98f*powf(sinf(3.14159f*powf((u-.10f)/.90f,.62f)),.75f)*(1-.12f*u);if(a>L_)return 0;
 float N=23,q=u-.13f*a,k=floorf(q*N),c=(k+.5f)/N,s=a/fmaxf(L_,.01f),m=.47f/N*(1-s*s*.85f)*(.80f+.20f*sinf(a*95));*nerv=fmaxf(*nerv,ss(.10f/N,0,fabsf(q-c)));return fabsf(q-c)<m;}
/** raio contra um conjunto de folhas: devolve a distância (ou -1), a normal e o quanto é nervura */
static inline float fm_folhas(V p,V d,const Folha*F,int n,float tmax,V*nn,float*nerv,int*qual){float t=tmax;int achou=-1;for(int i=0;i<n;i++){const Folha*f=&F[i];V N=cross(f->dir,f->lado);float b=dot(d,N);if(fabsf(b)<1e-4f)continue;float s=dot(sub(f->base,p),N)/b;if(s<.02f||s>=t)continue;V q=sub(mad(p,d,s),f->base);float u=dot(q,f->dir)/f->comp;if(u<0||u>1)continue;float w=(dot(q,f->lado)-f->curva*u*u*f->comp)/f->larg,e;if(fabsf(w)>1||!fm_recorte(f->tipo,u,w,&e))continue;t=s;achou=i;*nerv=e;*nn=norm(mad(N,f->lado,.55f*w+.25f*sinf(u*140)));}
 if(achou<0)return -1;if(dot(*nn,d)>0)*nn=mul(*nn,-1);if(qual)*qual=achou;return t;}
#endif
