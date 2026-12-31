// relevo.h — terreno medido por satélite (Marte e Lua), em escala real. Inclua DEPOIS de materiais.h e texturas.h. Tudo começa com rl_.
// Unidade: metro. x = leste, z = norte, y = altura. A origem (0,0) é onde rl_origem mandar: ponha perto da câmera, para não perder precisão.
// Arquivos em especial/relevo: <nome>.rl (o render.sh abre) e <nome>_cor.ppm. Exemplo: videos/modelo-relevo/cena.c
#ifndef RELEVO_H
#define RELEVO_H
#include <stdint.h>
#define RL_PASTA "../../relevo/"
typedef struct{int W,H,n;float res,lon,lat,raio,hmin,passo,dx,dz;uint16_t*h;uint8_t*ceu,*peso;uint16_t*mx[13];TxImg cor;int temcor;}Rl;
static Rl RL_G,RL_F;static int RL_FINO;static double RL_X,RL_Z;static float RL_EX=1,RL_DET=1,RL_Y0; // grande, recorte fino (opcional), origem, exagero, força do detalhe
static void rl_le(Rl*M,const char*nome,int cor){char b[256];snprintf(b,256,RL_PASTA"%s.rl",nome);FILE*f=fopen(b,"rb");char mg[4];int q[2];float g[8];if(!f||fread(mg,1,4,f)!=4||memcmp(mg,"RLV1",4)||fread(q,4,2,f)!=2||fread(g,4,8,f)!=8){fprintf(stderr,"relevo ausente: %s\n",b);exit(3);}
 M->W=q[0];M->H=q[1];M->res=g[0];M->lon=g[1];M->lat=g[2];M->raio=g[3];M->hmin=g[4];M->passo=g[5];M->dx=g[6];M->dz=g[7];size_t n=(size_t)q[0]*q[1];uint8_t*a=malloc(n*2);M->h=malloc(n*2);M->ceu=malloc(n);M->peso=malloc(n);if(fread(a,1,n*2,f)!=n*2||fread(M->ceu,1,n,f)!=n||fread(M->peso,1,n,f)!=n)exit(3);fclose(f);
 for(int y=0;y<M->H;y++){uint16_t s=0;for(int x=0;x<M->W;x++){size_t i=(size_t)y*M->W+x;s+=(uint16_t)(a[i]|a[i+n]<<8);M->h[i]=s;}}free(a);
 M->temcor=cor;if(cor){snprintf(b,256,RL_PASTA"%s_cor.ppm",nome);tx_img(&M->cor,b);}}
// pirâmide do ponto mais alto de cada bloco: o raio pula o ar vazio de uma vez. Nível l = blocos de 2^l pontos, com 1 ponto de folga em volta
static void rl_piramide(Rl*M,const Rl*F){int w=M->W,h=M->H;size_t n=(size_t)w*h;M->mx[0]=malloc(n*2);
 #pragma omp parallel for
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){int m=0;for(int b=-1;b<=2;b++)for(int c=-1;c<=2;c++){int X=x+c,Y=y+b;X=X<0?0:X>=w?w-1:X;Y=Y<0?0:Y>=h?h-1:Y;int k=M->h[(size_t)Y*w+X];if(k>m)m=k;}M->mx[0][(size_t)y*w+x]=m;}
 if(F)for(int y=0;y<F->H;y++)for(int x=0;x<F->W;x++){size_t i=(size_t)y*F->W+x;if(!F->peso[i])continue;int k=(int)ceilf((F->h[i]*F->passo+F->hmin-M->hmin)/M->passo)+1;int a=(int)((F->dx+(x+.5f-F->W*.5f)*F->res)/M->res+M->W*.5f-.5f),b=(int)(M->H*.5f-.5f-(F->dz+(F->H*.5f-y-.5f)*F->res)/M->res);if(a<0||b<0||a>=w||b>=h)continue;uint16_t*q=&M->mx[0][(size_t)b*w+a];if(k>*q)*q=k>65535?65535:k;}
 M->n=1;while(M->n<12&&(w>1||h>1)){int A=(w+1)/2,B=(h+1)/2;uint16_t*s=M->mx[M->n-1],*d=malloc((size_t)A*B*2);for(int y=0;y<B;y++)for(int x=0;x<A;x++){int m=0;for(int k=0;k<4;k++){int X=x*2+(k&1),Y=y*2+(k>>1);if(X<w&&Y<h&&s[(size_t)Y*w+X]>m)m=s[(size_t)Y*w+X];}d[(size_t)y*A+x]=m;}M->mx[M->n++]=d;w=A;h=B;}}
/** abre o mapa grande e, se houver, o recorte fino que fica dentro dele ("" = sem recorte). exagero = 1 é a altura real */
static void rl_abre(const char*grande,const char*fino,int tem_cor,float exagero){rl_le(&RL_G,grande,tem_cor);RL_EX=exagero;RL_FINO=fino&&*fino;if(RL_FINO)rl_le(&RL_F,fino,1);rl_piramide(&RL_G,RL_FINO?&RL_F:0);}
/** põe a origem da cena num ponto do mapa: metros a leste e a norte do centro. Use rl_lugar para sair de longitude e latitude, ou RL_F.dx, RL_F.dz para o centro do recorte fino */
static void rl_origem(double leste,double norte){RL_X=leste;RL_Z=norte;}
static void rl_lugar(double lon,double lat){double g=RL_G.raio*.017453292519943;rl_origem((lon-RL_G.lon)*g*cos(RL_G.lat*.0174532925),(lat-RL_G.lat)*g);}
static inline float rl_c4(float a,float b,float c,float d,float t){return b+.5f*t*(c-a+t*(2*a-5*b+4*c-d+t*(3*(b-c)+d-a)));}
static inline float rl_grade(const Rl*M,double X,double Z,int fino){float a=(float)((X-M->dx)/M->res+M->W*.5-.5),b=(float)(M->H*.5-.5-(Z-M->dz)/M->res);a=cl(a,1,M->W-2.01f);b=cl(b,1,M->H-2.01f);int i=(int)a,j=(int)b;a-=i;b-=j;const uint16_t*q=M->h+(size_t)(j-1)*M->W+i-1;int W=M->W;float r[4];(void)fino;for(int k=0;k<4;k++,q+=W)r[k]=rl_c4(q[0],q[1],q[2],q[3],a);return rl_c4(r[0],r[1],r[2],r[3],b)*M->passo+M->hmin;}
static inline float rl_byte(const Rl*M,const uint8_t*t,double X,double Z){float a=(float)((X-M->dx)/M->res+M->W*.5-.5),b=(float)(M->H*.5-.5-(Z-M->dz)/M->res);if(a<0||b<0||a>=M->W-1||b>=M->H-1)return -1;int i=(int)a,j=(int)b;a-=i;b-=j;const uint8_t*q=t+(size_t)j*M->W+i;return((q[0]*(1-a)+q[1]*a)*(1-b)+(q[M->W]*(1-a)+q[M->W+1]*a)*b)/255;}
/** quanto do recorte fino vale neste ponto (0..1) */
static inline float rl_peso(float x,float z){if(!RL_FINO)return 0;float p=rl_byte(&RL_F,RL_F.peso,RL_X+x,RL_Z+z);return p<0?0:p;}
// detalhe menor que o satélite viu: ravinas e degraus nas encostas, ondulação leve no plano. Cresce com a inclinação e some no que já foi medido de perto
// cada camada de detalhe entra devagar (peso por px): nada pula quando a câmera chega perto
static inline float rl_fb(float x,float y,float z,float px){float s=0,a=.5f;for(int o=0;o<4;o++){float w=ss(.50f,.20f,px);if(w<=0)break;s+=a*w*(noise(v(x,y,z))-.5f);px*=2.03f;x=x*2.03f+17;y+=5;z=z*2.03f+9;a*=.5f;}return s*1.07f;}
static inline float rl_rav(float x,float z,float px){float s=0,a=.5f;for(int o=0;o<5;o++){float w=ss(.46f,.18f,px);if(w<=0){s+=a*.36f*1.85f;break;}px*=2.09f;float n=1-fabsf(2*noise(v(x,o*7.3f,z))-1);s+=a*mx(.36f,n*n,w);float X=x*1.72f+z*1.18f+11,Z=z*1.72f-x*1.18f+3;x=X;z=Z;a*=.47f;}return s;}
static int RL_LUA;
/** crateras menores que o mapa: uma por quadrado, tamanhos bem diferentes, algumas gastas */
static inline float rl_crat(float x,float z,float c,int sem){float X=x/c-.5f,Z=z/c-.5f,s=0;int i=(int)floorf(X),j=(int)floorf(Z);for(int a=0;a<2;a++)for(int b=0;b<2;b++){int I=i+a,J=j+b;float u=h01(I,J,sem);if(u>.72f)continue;float r=c*(.07f+.36f*powf(h01(I,J,sem+1),2.6f)),dx=x-(I+.5f+.5f*(h01(I,J,sem+2)-.5f))*c,dz=z-(J+.5f+.5f*(h01(I,J,sem+3)-.5f))*c,d=sqrtf(dx*dx+dz*dz)/r;if(d>2.1f)continue;float g=.35f+.65f*h01(I,J,sem+4),f=d<1?-(1-d*d)*.36f:0;s+=r*g*(f+.085f*expf(-(d-1)*(d-1)*(d<1?26:6)));}return s;}
/** altura do terreno em metros. pix = metros cobertos por um pixel ali (o detalhe menor que isso não é calculado) */
static float rl_alt(float x,float z,float pix){double X=RL_X+x,Z=RL_Z+z;float h=rl_grade(&RL_G,X,Z,0),w=rl_peso(x,z),r=RL_G.res;if(w<1&&RL_DET>0&&pix<r){float ap=ss(r,r*.45f,pix);float e=r*.75f,ix=rl_grade(&RL_G,X+e,Z,0)-h,iz=rl_grade(&RL_G,X,Z+e,0)-h,inc=sqrtf(ix*ix+iz*iz)/e,k=ss(.04f,.55f,inc);float fx=(float)X,fz=(float)Z;
  float d=(rl_rav(fx/(r*1.9f),fz/(r*1.9f),pix/(r*1.9f))-.42f)*r*.34f*k;d+=rl_fb(fx/(r*.16f),2,fz/(r*.16f),pix/(r*.16f))*r*.055f*(.12f+k);if(RL_LUA){d*=.45f;float c=430;for(int o=0;o<6&&pix<c*.05f;o++,c*=.36f)d+=rl_crat((float)X,(float)Z,c,60+o*7)*ss(c*.05f,c*.022f,pix);}h+=d*RL_DET*(1-w)*ap;}
 if(w>0)h=mx(h,rl_grade(&RL_F,X,Z,1),w);if(w>0&&pix<RL_F.res){float fx=(float)(X-RL_F.dx),fz=(float)(Z-RL_F.dz);h+=rl_fb(fx/7.3f,3,fz/7.3f,pix/7.3f)*1.1f*w*RL_DET*ss(RL_F.res,RL_F.res*.5f,pix);}
 return(h-RL_Y0)*RL_EX;}
/** põe a altura zero da cena no chão deste ponto */
static void rl_zero(float x,float z){RL_Y0=0;float e=RL_EX;RL_EX=1;float h=rl_alt(x,z,0);RL_EX=e;RL_Y0=h;}
static inline V rl_normal(float x,float z,float e,float pix){return norm(v(rl_alt(x-e,z,pix)-rl_alt(x+e,z,pix),2*e,rl_alt(x,z-e,pix)-rl_alt(x,z+e,pix)));}
/** céu visível no ponto (0..1): use para multiplicar a luz do céu */
static inline float rl_ceu(float x,float z){float a=rl_byte(&RL_G,RL_G.ceu,RL_X+x,RL_Z+z),w=rl_peso(x,z);if(a<0)a=1;if(w>0)a=mx(a,a*rl_byte(&RL_F,RL_F.ceu,RL_X+x,RL_Z+z),w);return a;}
/** cor do mapa (linear). No recorte fino, a foto HiRISE entra como claro e escuro */
static inline V rl_cor(float x,float z,float pix){double X=RL_X+x,Z=RL_Z+z;V c=v(.35f,.20f,.12f);if(RL_G.temcor){float s=RL_G.W*RL_G.res,t=RL_G.H*RL_G.res;c=tx_le(&RL_G.cor,cl((float)(X/s+.5),.002f,.998f),cl((float)(.5-Z/t),.002f,.998f),log2f(fmaxf(pix*RL_G.cor.w/s,1e-3f)),1);}
 float w=rl_peso(x,z);if(w>0){float s=RL_F.W*RL_F.res,t=RL_F.H*RL_F.res;float g=tx_le(&RL_F.cor,cl((float)((X-RL_F.dx)/s+.5),.002f,.998f),cl((float)(.5-(Z-RL_F.dz)/t),.002f,.998f),log2f(fmaxf(pix*RL_F.cor.w/s,1e-3f)),0).x*2;c=mul(c,mx(1,cl(.35f+.65f*g,.4f,1.7f),w));}return c;}
static inline float rl_teto(const Rl*M,int l,double X,double Z){float a=(float)((X-M->dx)/M->res+M->W*.5-.5),b=(float)(M->H*.5-.5-(Z-M->dz)/M->res);int i=(int)cl(a,0,M->W-1)>>l,j=(int)cl(b,0,M->H-1)>>l;int w=(M->W+(1<<l)-1)>>l;return M->mx[l][(size_t)j*w+i]*M->passo+M->hmin;}
/** onde o raio bate no terreno (metros), ou -1. pix1 = tamanho do pixel a 1 m. A curvatura do planeta já entra: o horizonte cai como na realidade */
static float rl_raio(V p,V d,float tmax,float pix1){const Rl*M=&RL_G;float hz=sqrtf(d.x*d.x+d.z*d.z),k=hz*hz/(2*M->raio),t=0;int l=4;float topo=(rl_teto(M,M->n-1,0,0)-RL_Y0)*RL_EX+M->res*.30f*RL_DET*RL_EX+60;if(p.y>topo){if(d.y>=0)return -1;t=(topo-p.y)/d.y*.98f;if(t<0)t=0;}
 float folga=(M->res*(RL_LUA?.26f:.22f)*RL_DET+(RL_FINO?2:0))*RL_EX;float ix=fabsf(d.x)<1e-7f?1e-7f:d.x,iz=fabsf(d.z)<1e-7f?1e-7f:d.z;
 for(int i=0;i<900&&t<tmax;i++){float y=p.y+d.y*t+k*t*t;if(y>topo&&d.y+2*k*t>=0)return -1;double X=RL_X+p.x+d.x*(double)t,Z=RL_Z+p.z+d.z*(double)t;float a=(float)(X/M->res+M->W*.5-.5),b=(float)(M->H*.5-.5-Z/M->res);if(a<1||b<1||a>M->W-2||b>M->H-2)return -1;
  float c=(float)(1<<l),fa=floorf(a/c)*c,fb=floorf(b/c)*c;float ta=((d.x>0?fa+c:fa)-a)*M->res/ix,tb=-((d.z>0?fb:fb+c)-b)*M->res/iz;float dt=fminf(ta,tb)+M->res*.004f,t2=t+fmaxf(dt,M->res*.004f);
  float y2=p.y+d.y*t2+k*t2*t2,ym=fminf(y,y2),tv=-d.y/(2*k+1e-20f);if(tv>t&&tv<t2)ym=p.y+d.y*tv+k*tv*tv;float te=(rl_teto(M,l,X,Z)-RL_Y0)*RL_EX+folga;
  if(ym>te){t=t2;if(l<M->n-1)l++;continue;}if(l>0){l--;continue;}
  // dentro de um quadrado do mapa: anda de verdade, com passo do tamanho da folga até o chão
  float s=t;for(int j=0;j<220&&s<t2;j++){float px=fmaxf(s*pix1,.002f),q=p.y+d.y*s+k*s*s-rl_alt(p.x+d.x*s,p.z+d.z*s,px*2);if(q<px*.35f){if(s>1&&q<0){float u=s-fmaxf(px,.02f)*3>t?s-fmaxf(px,.02f)*3:t,w=s;for(int m=0;m<7;m++){float n=.5f*(u+w);if(p.y+d.y*n+k*n*n<rl_alt(p.x+d.x*n,p.z+d.z*n,px*2))w=n;else u=n;}s=w;}return s;}s+=fmaxf(q*.50f,px*.75f);}
  t=t2;l=1;}
 return -1;}
/** sombra do sol no terreno: 1 = no sol. Sai um pouco acima do chão */
static float rl_sombra(V p,V n,V sol,float pix){if(sol.y<-.05f)return 0;float e=fmaxf(pix*2.2f,.05f);V q=mad(mad(p,n,e),sol,e);return rl_raio(q,sol,120000,fmaxf(pix*.0012f,.0011f))<0?1:0;}
// ---------------------------------------------------------------- MARTE E LUA PRONTOS: céu, ar com poeira, material em várias escalas
typedef struct{V sol,luz;float ar;int lua;}RlDia; // sol = direção; ar = poeira no ar (.35 limpo, .7 comum, 1.5 tempestade); lua = 1 sem atmosfera
/** o dia de Marte pela altura do sol: baixo = pôr do sol frio, com clarão azul em volta do sol */
static RlDia rl_dia(V sol,float ar,int lua){RlDia D;D.sol=norm(sol);D.ar=ar;D.lua=lua;float y=fmaxf(D.sol.y,.012f);if(lua)D.luz=v(3.0f,2.95f,2.85f);else{float m=fminf(1/y,18)*ar*.16f;D.luz=v(3.1f*expf(-m*1.05f),2.75f*expf(-m*1.0f),2.45f*expf(-m*.92f));}return D;}
static V rl_ceu_cor(const RlDia*D,V d){if(D->lua)return v(0,0,0);float s=cl(dot(d,D->sol),-1,1),y=fmaxf(d.y,0),dia=ss(-.02f,.45f,D->sol.y),f=.10f+.90f*ss(-.12f,.30f,D->sol.y);
 V hz=mixv(v(.38f,.27f,.20f),v(.60f,.435f,.300f),dia),zn=mixv(v(.10f,.078f,.070f),v(.235f,.160f,.112f),dia);V c=mul(mixv(hz,zn,1-expf(-y*(3.2f-1.2f*fminf(D->ar,1.5f)*.5f))),f);
 float a=acosf(cl(s,-1,1)),az=1-dia*.85f;c=add(c,mul(mixv(v(.55f,.44f,.32f),v(.34f,.50f,.74f),az),(.62f*expf(-a*5.0f)+1.1f*expf(-a*17))*(.35f+.65f*f))); // a poeira fina de Marte espalha o azul para a frente
 return c;}
/** disco do sol (visto de Marte é 2/3 do que se vê da Terra). Some ao fundo do céu só onde o raio não bate em nada */
static V rl_sol(const RlDia*D,V d){float a=acosf(cl(dot(d,D->sol),-1,1)),r=D->lua?.00465f:.0031f;return mul(D->luz,ss(r*1.12f,r*.88f,a)*(D->lua?14:9));}
/** poeira do ar entre a câmera e o ponto: devolve quanto da cena ainda aparece */
static inline float rl_ar(const RlDia*D,V p,V d,float t){if(D->lua)return 1;float b=1/(11000.f*RL_EX),k=d.y*b,i=fabsf(k*t)<1e-3f?t:(1-expf(-k*t))/k;return expf(-D->ar*3.6e-5f*expf(-b*p.y)*i);}
static Tx RL_T[4];static int RL_TOK;
static void rl_prepara(int lua){RL_LUA=lua;if(lua){RL_T[0]=tx_abre("lua_solo",3.1f,.105f);RL_T[1]=tx_abre("lua_rocha",.95f,.04f);}else{RL_T[0]=tx_abre("marte_solo",2.0f,.055f);RL_T[1]=tx_abre("paredao",1.83f,.16f);}RL_T[2]=tx_abre("planalto",90,3.2f);RL_T[3]=tx_abre("serra",50,3.0f);RL_TOK=1;}
/** cor e normal finas do chão. pix = metros por pixel no ponto; *n entra com a normal do relevo e sai com o detalhe */
static Mat rl_material(const RlDia*D,V p,float pix,V*n){Mat m;m.metal=0;m.rug=.92f;m.forca=0;m.emis=v(0,0,0);V n0=*n,r,mapa=rl_cor(p.x,p.z,pix);float inc=1-n0.y,pared=ss(.10f,.32f,inc+.06f*(noise(v(p.x*.013f,p.y*.013f,p.z*.013f))-.5f)),g=0,w=0;V q=p;
 // três escalas de foto (2 m, 90 m, 1,4 km): a que cabe no pixel manda, as outras completam
 for(int k=0;k<3;k++){float T=k==0?RL_T[0].tam:k==1?90:1400,a=ss(T*.10f,T*.012f,pix);if(k==0)a*=ss(.05f,.012f,pix);if(a<=.01f)continue;const Tx*c=k==0?&RL_T[0]:&RL_T[2],*b=k==0?&RL_T[1]:&RL_T[3];float e=c->tam/T,eb=k==0?1:b->tam/(T*.8f);float l=tx_lod(c,pix*e),lb=tx_lod(b,pix*eb);V x=v(0,0,0),y=x;
  if(pared<.99f)x=tx_chao(c,p.x*e,p.z*e,l,&r);if(pared>.01f)y=tx_pedra(b,mul(q,eb),n0,lb,&r);float mc=k==0?(D->lua?.105f:.21f):.17f,mb=k==0?.20f:.16f;float gx=(.30f*x.x+.59f*x.y+.11f*x.z)/mc,gy=(.30f*y.x+.59f*y.y+.11f*y.z)/mb;float gg=mx(gx,gy,pared);g+=(gg-1)*(k==2?.55f:.75f)*a;w+=a;
  float f=(k==0?1.f:k==1?.85f:.65f)*a;if(pared<.99f)*n=norm(mixv(tx_chao_normal(c,p.x*e,p.z*e,*n,l,f),*n,pared));if(pared>.01f)*n=norm(mixv(*n,tx_pedra_normal(b,mul(q,eb),*n,lb,f),pared));}
 g=cl(1+g,.38f,1.75f);
 float faixa=0;{float y=p.y/RL_EX+38*(noise(v(p.x*.0021f,1,p.z*.0021f))-.5f)+9*(noise(v(p.x*.017f,4,p.z*.017f))-.5f);float a=noise(v(y*.011f,3,1)),b=noise(v(y*.047f,8,2)),c=noise(v(y*.19f,2,7));faixa=(a-.5f)*.75f*ss(60,20,pix)+(b-.5f)*.60f*ss(16,5,pix)+(c-.5f)*.45f*ss(4,1.2f,pix);} // camadas de rocha empilhadas
 if(D->lua){float y=.30f*mapa.x+.59f*mapa.y+.11f*mapa.z;(void)y;m.cor=mul(mixv(v(.115f,.110f,.103f),v(.20f,.192f,.180f),pared*.7f+.3f*fbm(v(p.x*.0009f,2,p.z*.0009f),4)),g);return m;}
 float y=.30f*mapa.x+.59f*mapa.y+.11f*mapa.z;V po=mixv(v(.45f,.235f,.118f),v(.27f,.145f,.088f),ss(.55f,.35f,fbm(v(p.x*.00031f,5,p.z*.00031f),4))),ro=mixv(v(.135f,.088f,.070f),v(.30f,.200f,.142f),.45f+faixa*1.0f);ro=mul(ro,1+faixa*.65f);
 float mm=cl(y/.13f,.55f,1.6f);V c=mul(mixv(po,ro,pared),mx(1,mm,.55f));c=mixv(c,mul(mapa,1.55f),.18f);
 float areia=ss(.10f,.02f,inc)*ss(.60f,.75f,noise(v(p.x*.00052f,9,p.z*.00052f)));c=mixv(c,v(.105f,.078f,.070f),areia*.65f); // areia escura de basalto no fundo
 m.cor=mul(c,g);return m;}
/** luz completa num ponto do terreno: sol com sombra, céu que o ponto enxerga e a luz devolvida pelas encostas */
static V rl_luz(const RlDia*D,Mat m,V p,V n,V nb,V d,float som){float nl=cl(dot(n,D->sol),0,1)*ss(-.05f,.08f,dot(nb,D->sol)),nv=cl(-dot(n,d),.05f,1),ce=rl_ceu(p.x,p.z);V vv=mul(d,-1);float dif=D->lua?nl/(nl+nv+.05f)*1.5f*(1+.45f*powf(cl(dot(vv,D->sol),0,1),8)):nl*(1+.30f*powf(1-nv,2));
 V c=mul(had(m.cor,D->luz),dif*som);V cima=D->lua?v(.004f,.0042f,.005f):mul(add(rl_ceu_cor(D,v(0,1,0)),rl_ceu_cor(D,norm(v(n.x,.35f,n.z)))),.62f);c=add(c,mul(had(m.cor,cima),ce*(.55f+.45f*n.y)));
 V reb=mul(had(D->lua?v(.13f,.125f,.118f):v(.34f,.20f,.125f),D->luz),fmaxf(D->sol.y,.05f)*(1-ce*.80f)*(D->lua?.20f:.34f));return add(c,had(m.cor,reb));}
/** tudo junto: cor vista na direção d. *t recebe a distância (4e5 no céu) */
static V rl_cena(const RlDia*D,V p,V d,float pix1,float*t){float h=rl_raio(p,d,400000,pix1);if(h<0){*t=4e5f;return add(rl_ceu_cor(D,d),rl_sol(D,d));}*t=h;V q=mad(p,d,h);q.y=rl_alt(q.x,q.z,h*pix1);float pix=h*pix1;V nb=rl_normal(q.x,q.z,fmaxf(pix*1.1f,.04f),pix),n=nb;Mat m=rl_material(D,q,pix,&n);float s=dot(nb,D->sol)>-.04f?rl_sombra(q,nb,D->sol,pix):0;V c=rl_luz(D,m,q,n,nb,d,s);
 float a=rl_ar(D,p,d,h);if(a<.999f){V hz=rl_ceu_cor(D,norm(v(d.x,fmaxf(d.y,.015f),d.z)));c=mixv(hz,c,a);}return c;}
#endif
