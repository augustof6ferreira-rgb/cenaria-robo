// malha.h — modelos 3D prontos (sondas do acervo grátis da NASA; plantas e rochas escaneadas do Poly Haven, CC0) dentro das cenas do Cenaria. Tudo começa com ml_.
// Inclua DEPOIS de materiais.h e texturas.h. Só soma: não muda nada do que já existe. Exemplo: videos/modelo-nasa/cena.c
// Modelos em especial/modelos/<nome>/ (feitos por malha.py). O render.sh abre os arquivos quando a cena.c usa este módulo.
// Medidas em metros, y para cima, z para a frente, centrado em x e z e apoiado em y = 0.
#ifndef MALHA_H
#define MALHA_H
#define ML_PASTA "../../modelos/"
typedef struct{float mn[3];int a;float mx[3];int n;}MlNo;                 // caixa; n > 0 = folha com n triângulos a partir de a; senão a = filho da direita
typedef struct{int nv,nt,nm,ni,nn;V*p,*n;float*uv,*mat,*dens;int*ix,*mt;TxImg*im,*nr,*al;int corta;MlNo*no;V mn,mx;int vivo;}Malha;
typedef struct{V o,x,y,z;float e;}MlPos;                                  // onde o modelo está: base, eixos e escala
typedef struct{int tri;float u,v;int id;}MlToque; // id = número do objeto, quando vem de uma grade (vivo.h, cidade.h)
static inline float ml_c(V a,int k){return k==0?a.x:k==1?a.y:a.z;}
static void ml_caixa(MlNo*q,const float*c,const int*o,int a,int n){for(int k=0;k<3;k++){q->mn[k]=1e9f;q->mx[k]=-1e9f;}for(int i=a;i<a+n;i++)for(int k=0;k<3;k++){q->mn[k]=fminf(q->mn[k],c[o[i]*6+k]);q->mx[k]=fmaxf(q->mx[k],c[o[i]*6+3+k]);}}
static float ml_area(const float*a,const float*b){float x=b[0]-a[0],y=b[1]-a[1],z=b[2]-a[2];return x<0?0:x*y+y*z+z*x;}
/** árvore de caixas: é o que deixa 200 mil triângulos leves */
static int ml_divide(Malha*M,const float*c,int*o,int a,int n){int id=M->nn++;ml_caixa(&M->no[id],c,o,a,n);M->no[id].a=a;M->no[id].n=n;if(n<=3)return id;
 float mc=1e30f,ma=ml_area(M->no[id].mn,M->no[id].mx)*n;int me=-1,mb=0;float lo[3],hi[3];for(int k=0;k<3;k++){lo[k]=1e9f;hi[k]=-1e9f;}for(int i=a;i<a+n;i++)for(int k=0;k<3;k++){float q=(c[o[i]*6+k]+c[o[i]*6+3+k])*.5f;lo[k]=fminf(lo[k],q);hi[k]=fmaxf(hi[k],q);}
 #define MLB 12
 for(int k=0;k<3;k++){if(hi[k]-lo[k]<1e-6f)continue;float bn[MLB][3],bx[MLB][3];int bc[MLB]={0};for(int b=0;b<MLB;b++)for(int j=0;j<3;j++){bn[b][j]=1e9f;bx[b][j]=-1e9f;}float f=MLB*.9999f/(hi[k]-lo[k]);
  for(int i=a;i<a+n;i++){const float*q=c+o[i]*6;int b=(int)(((q[k]+q[k+3])*.5f-lo[k])*f);bc[b]++;for(int j=0;j<3;j++){bn[b][j]=fminf(bn[b][j],q[j]);bx[b][j]=fmaxf(bx[b][j],q[j+3]);}}
  for(int s=1;s<MLB;s++){float an[3]={1e9f,1e9f,1e9f},ax[3]={-1e9f,-1e9f,-1e9f},dn[3]={1e9f,1e9f,1e9f},dx[3]={-1e9f,-1e9f,-1e9f};int na=0,nd=0;for(int b=0;b<MLB;b++){float*u=b<s?an:dn,*w=b<s?ax:dx;if(b<s)na+=bc[b];else nd+=bc[b];for(int j=0;j<3;j++){u[j]=fminf(u[j],bn[b][j]);w[j]=fmaxf(w[j],bx[b][j]);}}
   if(!na||!nd)continue;float cu=ml_area(an,ax)*na+ml_area(dn,dx)*nd;if(cu<mc){mc=cu;me=k;mb=s;}}}
 if(me<0||(mc>=ma&&n<=12))return id;float f=MLB*.9999f/(hi[me]-lo[me]);int i=a,j=a+n-1;while(i<=j){const float*q=c+o[i]*6;int b=(int)(((q[me]+q[me+3])*.5f-lo[me])*f);if(b<mb)i++;else{int t=o[i];o[i]=o[j];o[j]=t;j--;}}
 int na=i-a;if(na==0||na==n)return id;ml_divide(M,c,o,a,na);int d=ml_divide(M,c,o,a+na,n-na);M->no[id].a=d;M->no[id].n=0;return id;}
static void ml_abre(Malha*M,const char*nome){char b[256];M->vivo=0;snprintf(b,256,ML_PASTA"%s/modelo.malha",nome);FILE*f=fopen(b,"rb");if(!f){fprintf(stderr,"modelo ausente: %s\n",b);exit(3);}char mg[4];int h[4];float q[10];
 if(fread(mg,1,4,f)!=4||memcmp(mg,"MLH1",4)||fread(h,4,4,f)!=4||fread(q,4,10,f)!=10)exit(3);M->nv=h[0];M->nt=h[1];M->nm=h[2];M->ni=h[3];M->mn=v(q[0],q[1],q[2]);M->mx=v(q[3],q[4],q[5]);
 M->mat=malloc(M->nm*24);unsigned short*w=malloc((size_t)M->nv*16);M->ix=malloc((size_t)M->nt*12);M->mt=malloc((size_t)M->nt*4);if(fread(M->mat,24,M->nm,f)!=(size_t)M->nm||fread(w,16,M->nv,f)!=(size_t)M->nv||fread(M->ix,12,M->nt,f)!=(size_t)M->nt||fread(M->mt,4,M->nt,f)!=(size_t)M->nt)exit(3);fclose(f);
 M->p=malloc(M->nv*sizeof(V));M->n=malloc(M->nv*sizeof(V));M->uv=malloc((size_t)M->nv*8);const float K=1/65535.f;for(int i=0;i<M->nv;i++){unsigned short*s=w+i*8;M->p[i]=v(mx(q[0],q[3],s[0]*K),mx(q[1],q[4],s[1]*K),mx(q[2],q[5],s[2]*K));M->uv[i*2]=mx(q[6],q[8],s[3]*K);M->uv[i*2+1]=mx(q[7],q[9],s[4]*K);M->n[i]=norm(v(s[5]-127.f,s[6]-127.f,s[7]-127.f));}free(w);
 M->im=calloc(M->ni+1,sizeof(TxImg));for(int i=0;i<M->ni;i++){snprintf(b,256,ML_PASTA"%s/cor_%d.ppm",nome,i);tx_img(&M->im[i],b);}
 M->nr=calloc(M->ni+1,sizeof(TxImg));M->al=calloc(M->ni+1,sizeof(TxImg));M->corta=0;for(int i=0;i<M->ni;i++)for(int k=0;k<2;k++){snprintf(b,256,ML_PASTA"%s/%s_%d.ppm",nome,k?"alfa":"nor",i);FILE*e=fopen(b,"rb");if(!e)continue;fclose(e);tx_img(k?&M->al[i]:&M->nr[i],b);if(k)M->corta=1;} // relevo fino e recorte de folha, quando existem

 float*c=malloc((size_t)M->nt*24);int*o=malloc((size_t)M->nt*4);for(int i=0;i<M->nt;i++){o[i]=i;for(int k=0;k<3;k++){float a=ml_c(M->p[M->ix[i*3]],k),b_=ml_c(M->p[M->ix[i*3+1]],k),d=ml_c(M->p[M->ix[i*3+2]],k);c[i*6+k]=fminf(a,fminf(b_,d));c[i*6+3+k]=fmaxf(a,fmaxf(b_,d));}}
 M->no=malloc((size_t)M->nt*2*sizeof(MlNo));M->nn=0;ml_divide(M,c,o,0,M->nt);int*ix=malloc((size_t)M->nt*12),*mt=malloc((size_t)M->nt*4);for(int i=0;i<M->nt;i++){memcpy(ix+i*3,M->ix+o[i]*3,12);mt[i]=M->mt[o[i]];}free(M->ix);free(M->mt);free(c);free(o);M->ix=ix;M->mt=mt;
 M->dens=malloc((size_t)M->nt*4);for(int i=0;i<M->nt;i++){int*t=ix+i*3,g=(int)M->mat[mt[i]*6+5];float*A=M->uv+t[0]*2,*B=M->uv+t[1]*2,*C=M->uv+t[2]*2;float au=fabsf((B[0]-A[0])*(C[1]-A[1])-(C[0]-A[0])*(B[1]-A[1])),ap=len(cross(sub(M->p[t[1]],M->p[t[0]]),sub(M->p[t[2]],M->p[t[0]])));M->dens[i]=g<0?0:sqrtf(au/(ap+1e-12f))*sqrtf((float)M->im[g].w*M->im[g].h);}} // pontos de textura por metro
/** posição na cena: o = onde encosta no chão; giro em volta do eixo vertical; cima = para onde o topo aponta (use a normal do chão); esc = 1 é tamanho real */
static MlPos ml_pos(V o,float giro,V cima,float esc){MlPos T;T.o=o;T.e=esc;float a=giro*.0174533f;V fr=v(sinf(a),0,cosf(a));T.y=norm(cima);T.x=norm(cross(T.y,fr));T.z=cross(T.x,T.y);return T;}
static inline V ml_dentro(const MlPos*T,V p){V q=sub(p,T->o);float k=1/T->e;return v(dot(q,T->x)*k,dot(q,T->y)*k,dot(q,T->z)*k);}
static inline V ml_dir(const MlPos*T,V d){return v(dot(d,T->x),dot(d,T->y),dot(d,T->z));}
static inline V ml_fora(const MlPos*T,V d){return add(add(mul(T->x,d.x),mul(T->y,d.y)),mul(T->z,d.z));}
static inline float ml_bate(const MlNo*q,V p,V i,float tm){float a=(q->mn[0]-p.x)*i.x,b=(q->mx[0]-p.x)*i.x,c=(q->mn[1]-p.y)*i.y,d=(q->mx[1]-p.y)*i.y,e=(q->mn[2]-p.z)*i.z,f=(q->mx[2]-p.z)*i.z;float t0=fmaxf(fmaxf(fminf(a,b),fminf(c,d)),fmaxf(fminf(e,f),0)),t1=fminf(fminf(fmaxf(a,b),fmaxf(c,d)),fminf(fmaxf(e,f),tm));return t0<=t1*1.00001f?t0:1e30f;}
static float ml_anda(const Malha*M,const MlPos*T,V P,V D,float tmax,MlToque*h,int qualquer){V p=ml_dentro(T,P),d=mul(ml_dir(T,D),1/T->e);
 #define ML_I(a) (1/(fabsf(a)<1e-9f?(a<0?-1e-9f:1e-9f):(a)))
 V in=v(ML_I(d.x),ML_I(d.y),ML_I(d.z));int pi[64],s=0,id=0;float ps[64],t=tmax;int ok=0;if(ml_bate(&M->no[0],p,in,t)>1e29f)return -1;
 for(;;){const MlNo*q=&M->no[id];if(q->n){for(int i=q->a;i<q->a+q->n;i++){const int*x=M->ix+i*3;V a=M->p[x[0]],e1=sub(M->p[x[1]],a),e2=sub(M->p[x[2]],a),pv=cross(d,e2);float dt=dot(e1,pv);if(fabsf(dt)<1e-14f)continue;float iv=1/dt;V tv=sub(p,a);float u=dot(tv,pv)*iv;if(u<0||u>1)continue;V qv=cross(tv,e1);float w=dot(d,qv)*iv;if(w<0||u+w>1)continue;float k=dot(e2,qv)*iv;if(k>1e-5f&&k<t){if(M->corta){int g=(int)M->mat[M->mt[i]*6+5];if(g>=0&&M->al[g].n){float r=1-u-w;if(tx_n(&M->al[g],M->uv[x[0]*2]*r+M->uv[x[1]*2]*u+M->uv[x[2]*2]*w,1-(M->uv[x[0]*2+1]*r+M->uv[x[1]*2+1]*u+M->uv[x[2]*2+1]*w),0,0).x<.45f)continue;}}t=k;ok=1;if(h){h->tri=i;h->u=u;h->v=w;}if(qualquer)return t;}}}
  else{int l=id+1,r=q->a;float a=ml_bate(&M->no[l],p,in,t),b=ml_bate(&M->no[r],p,in,t);if(a>b){float f=a;a=b;b=f;int g=l;l=r;r=g;}if(a<1e29f){if(b<1e29f&&s<63){pi[s]=r;ps[s++]=b;}id=l;continue;}}
  for(;;){if(!s)return ok?t:-1;s--;if(ps[s]<t){id=pi[s];break;}}}}
/** distância até o modelo, ou -1 */
static inline float ml_raio(const Malha*M,const MlPos*T,V p,V d,float tmax,MlToque*h){return ml_anda(M,T,p,d,tmax,h,0);}
static inline V ml_torto(V l,float larg,int k,int n,float g){float r=larg*sqrtf((k+.5f)/n),a=k*2.39996f+g*6.2832f;V x=norm(cross(fabsf(l.y)>.9f?v(1,0,0):v(0,1,0),l));return norm(add(l,add(mul(x,r*cosf(a)),mul(cross(l,x),r*sinf(a)))));}
/** sombra do modelo em qualquer ponto da cena: 1 = no sol, 0 = na sombra. larg = tamanho do sol (.005 vácuo, .02 a .04 com poeira no ar); n = 1 a 8 amostras; g = h01(x,y,quadro) */
static inline float ml_sombra(const Malha*M,const MlPos*T,V p,V l,float larg,int n,float g){int s=0;for(int k=0;k<n;k++)s+=ml_anda(M,T,p,ml_torto(l,larg,k,n,g),200,0,1)<0;return(float)s/n;}
/** quanto do ambiente chega no ponto (1 = aberto): escurece embaixo e entre as peças. raio = alcance em metros */
static inline float ml_oclusao(const Malha*M,const MlPos*T,V p,V n,float raio,int N,float g){float s=0;V x=norm(cross(fabsf(n.y)>.9f?v(1,0,0):v(0,1,0),n)),y=cross(n,x);for(int k=0;k<N;k++){float r=sqrtf((k+.5f)/N),a=k*2.39996f+g*6.2832f;V d=add(add(mul(x,r*cosf(a)),mul(y,r*sinf(a))),mul(n,sqrtf(1-r*r)));float t=ml_anda(M,T,p,d,raio,0,0);s+=t<0?1:t/raio*.6f;}return s/N;}
/** 1 se o ponto tocado é folha ou pétala */
static inline int ml_folha(const Malha*M,const MlToque*h){int g=(int)M->mat[M->mt[h->tri]*6+5];return M->corta&&g>=0&&M->al[g].n>0;}
/** luz do sol que atravessa a folha; some ao resultado de ml_ilumina */
static inline V ml_passa(Mat a,V n,V d,V sol,V luz,float som){float t=cl(-dot(n,sol),0,1),o=powf(cl(dot(d,sol),0,1),3);V c=v(powf(a.cor.x,.72f),powf(a.cor.y,.66f),powf(a.cor.z,.80f));return mul(had(c,luz),som*(.42f*t+.45f*o*(.3f+t)));}
/** cor, brilho e normal no ponto tocado. pix = metros por pixel ali; po = poeira 0..1 na cor cpo: assenta em cima, embaixo e nos cantos */
static Mat ml_material(const Malha*M,const MlPos*T,const MlToque*h,V p,V d,float pix,float po,V cpo,V*n){const int*x=M->ix+h->tri*3;const float*m=M->mat+M->mt[h->tri]*6;float w=1-h->u-h->v;Mat r;V nl=add(add(mul(M->n[x[0]],w),mul(M->n[x[1]],h->u)),mul(M->n[x[2]],h->v));V ng=cross(sub(M->p[x[1]],M->p[x[0]]),sub(M->p[x[2]],M->p[x[0]]));if(dot(nl,nl)<.05f)nl=ng;
 *n=norm(ml_fora(T,nl));if(dot(*n,d)>0)*n=mul(*n,-1);V q=ml_dentro(T,p);r.cor=v(m[0],m[1],m[2]);r.metal=m[3];r.rug=cl(m[4],.12f,1);r.forca=0;r.emis=v(0,0,0);int g=(int)m[5];
 if(g>=0){float a=M->uv[x[0]*2]*w+M->uv[x[1]*2]*h->u+M->uv[x[2]*2]*h->v,b=M->uv[x[0]*2+1]*w+M->uv[x[1]*2+1]*h->u+M->uv[x[2]*2+1]*h->v;float c=fmaxf(-dot(*n,d),.2f),l=log2f(fmaxf(pix/T->e*M->dens[h->tri]/sqrtf(c),1e-3f));r.cor=tx_le(&M->im[g],a,1-b,l,1);
  if(M->nr[g].n){V e1=sub(M->p[x[1]],M->p[x[0]]),e2=sub(M->p[x[2]],M->p[x[0]]);const float*A=M->uv+x[0]*2,*B=M->uv+x[1]*2,*C=M->uv+x[2]*2;float u1=B[0]-A[0],w1=B[1]-A[1],u2=C[0]-A[0],w2=C[1]-A[1],q=u1*w2-u2*w1;if(fabsf(q)>1e-14f){V tt=ml_fora(T,mul(sub(mul(e1,w2),mul(e2,w1)),1/q)),bb=ml_fora(T,mul(sub(mul(e2,u1),mul(e1,u2)),1/q)),N=*n;tt=norm(sub(tt,mul(N,dot(tt,N))));bb=norm(sub(bb,mul(N,dot(bb,N))));V k=tx_le(&M->nr[g],a,1-b,l,0);*n=norm(add(add(mul(tt,k.x*2-1),mul(bb,k.y*2-1)),mul(N,fmaxf(k.z*2-1,.15f))));if(dot(*n,d)>0)*n=norm(mad(*n,d,-1.02f*dot(*n,d)));}}}
 {float y=fmaxf(r.cor.x,fmaxf(r.cor.y,r.cor.z));if(y>.42f&&r.metal<.5f)r.cor=mul(r.cor,(.42f+.26f*(1-expf(-(y-.42f)/.26f)))/y);} // tinta branca de verdade devolve no máximo uns 65% da luz: acima disso estoura no sol
 float k=1/T->e;(void)k;if((M->vivo||(M->nr&&g>=0&&M->nr[g].n))&&po<=0){r.rug=cl(r.rug+.18f*(fbm(mul(q,9),3)-.5f),.12f,1);return r;} // objeto escaneado já traz o próprio desgaste
 float suj=fbm(mul(q,2.3f),4),fino=noise(mul(q,37)),ris=M->vivo?0:ss(.80f,.92f,mt_crista(v(q.x*9,q.y*31,q.z*9),2));r.rug=cl(r.rug+.22f*(suj-.5f)+.10f*(fino-.5f)+.12f*ris,.10f,1);r.cor=mul(r.cor,.86f+.20f*suj+.08f*fino);r.cor=mixv(r.cor,mul(r.cor,1.35f),ris*.35f); // uso: manchas, grão e risco fino
 if(pix<.004f)*n=norm(add(*n,mul(v(noise(mul(q,210))-.5f,noise(add(mul(q,210),v(7,3,1)))-.5f,noise(add(mul(q,210),v(2,9,5)))-.5f),.05f*ss(.004f,.001f,pix))));
 if(po>0){float alt=(q.y-M->mn.y)/fmaxf(M->mx.y-M->mn.y,1e-3f),c=ss(.25f,.95f,n->y)*.80f+ss(.42f,.02f,alt)*.55f+.22f;c*=ss(.18f,.72f,suj*.7f+fino*.3f)*1.25f;c=cl(c*po,0,.96f);r.cor=mixv(r.cor,cpo,c);r.rug=mx(r.rug,.92f,c);r.metal*=1-c;}
 return r;}
/** luz completa: um sol, o ambiente (cima e baixo) e o que o metal reflete. refl = cor da cena na direção do reflexo */
static V ml_ilumina(Mat a,V n,V d,V sol,V luz,float som,V cima,V baixo,V refl,float oc){V vv=mul(d,-1);float nl=cl(dot(n,sol),0,1),nv=cl(dot(n,vv),.02f,1);V f0=mixv(v(.04f,.04f,.04f),a.cor,a.metal),cd=mul(a.cor,1-a.metal);V h=norm(add(sol,vv));V c=mul(had(add(cd,mul(mt_fresnel(f0,dot(h,vv),0),mt_ggx(n,sol,vv,a.rug)*MT_PI)),luz),nl*som);
 V am=mixv(baixo,cima,.5f+.5f*n.y);c=add(c,mul(had(cd,am),oc));V F_=mt_fresnel(f0,nv,a.rug);return add(add(c,mul(had(F_,mixv(refl,am,ss(.15f,.75f,a.rug))),oc)),a.emis);}
// ---- CAMPO: espalha modelos pelo chão (mata, capim, pedras), cada um com giro, tamanho e espécie próprios. Milhares deles pesam pouco: o raio só testa os que cruza
typedef struct{const Malha*m[8];float chance[8];int nm;float cel,cheio,e0,e1,longe;int sem;float(*alt)(float,float);}MlCampo; // cel = metros entre um e outro; cheio = 0..1; e0..e1 = escala; alt = altura do chão; longe = até onde existe
static inline int ml_planta(const MlCampo*C,int I,int J,MlPos*T,const Malha**M){float h=h01(I,J,C->sem);if(h>C->cheio)return 0;float s=h01(I,J,C->sem+1),a=0;int k=0;for(;k<C->nm-1;k++){a+=C->chance[k];if(s<a)break;}*M=C->m[k];float x=(I+.5f+.8f*(h01(I,J,C->sem+2)-.5f))*C->cel,z=(J+.5f+.8f*(h01(I,J,C->sem+3)-.5f))*C->cel,e=mx(C->e0,C->e1,h01(I,J,C->sem+4)*h01(I,J,C->sem+5));
 *T=ml_pos(v(x,C->alt(x,z)-.004f*e,z),360*h01(I,J,C->sem+6),v(.22f*(h01(I,J,C->sem+7)-.5f),1,.22f*(h01(I,J,C->sem+8)-.5f)),e);return 1;}
/** distância até a planta mais perto, ou -1. qualquer = 1 para sombra */
static float ml_campo(const MlCampo*C,V p,V d,float tmax,MlPos*T,const Malha**M,MlToque*h,int qualquer){if(tmax<0||tmax>C->longe)tmax=C->longe;float t=0,m=-1;int vi[16],vj[16],nv=0;for(int q=0;q<16;q++)vi[q]=1<<30;float hz=sqrtf(d.x*d.x+d.z*d.z),passo=C->cel*.95f/fmaxf(hz,.05f);
 for(int i=0;i<400&&t<=tmax+passo;i++,t+=passo){V q=mad(p,d,t);if(m>0&&t>m+passo)break;int I=(int)floorf(q.x/C->cel),J=(int)floorf(q.z/C->cel);for(int b=-1;b<=1;b++)for(int a=-1;a<=1;a++){int X=I+a,Y=J+b,ja=0;for(int k=0;k<16;k++)if(vi[k]==X&&vj[k]==Y){ja=1;break;}if(ja)continue;vi[nv&15]=X;vj[nv&15]=Y;nv++;MlPos P;const Malha*A;if(!ml_planta(C,X,Y,&P,&A))continue;
   V c=v((A->mn.x+A->mx.x)*.5f,(A->mn.y+A->mx.y)*.5f,(A->mn.z+A->mx.z)*.5f);float R=len(sub(A->mx,c))*P.e;c=add(P.o,mul(ml_fora(&P,c),P.e));V o=sub(c,p);float k=dot(o,d);if(k<-R||dot(o,o)-k*k>R*R)continue;MlToque g;float r=ml_anda(A,&P,p,d,m>0?m:tmax,&g,qualquer);if(r>0){m=r;*T=P;*M=A;if(h)*h=g;if(qualquer)return r;}}}
 return m;}
#endif
