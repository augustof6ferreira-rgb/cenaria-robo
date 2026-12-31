// ceu.h — céu de verdade: 66 mil estrelas do catálogo Hipparcos (posição, brilho e cor reais), Via Láctea da NASA e nebulosas do Hubble e do Webb com profundidade.
// Inclua DEPOIS de materiais.h e texturas.h. Tudo começa com ce_. Arquivos em especial/ceu. Exemplo: videos/modelo-ceu/cena.c
// Sentido: ascensão reta em GRAUS (hora x 15) e declinação em graus, época J2000. Olhando para fora com o norte em cima, a ascensão reta cresce para a esquerda, como no céu.
#ifndef CEU_H
#define CEU_H
#define CE_PASTA "../../ceu/"
typedef struct{float ra,dec;short m,c;}CeEst;
static CeEst*CE_E;static V*CE_D,*CE_C;static int CE_N;static TxImg CE_VIA;static V CE_X={1,0,0},CE_Y={0,1,0},CE_Z={0,0,1}; // eixos do céu dentro da cena
static inline V ce_dir0(float ra,float dec){ra*=.01745329f;dec*=.01745329f;return v(-sinf(ra)*cosf(dec),sinf(dec),cosf(ra)*cosf(dec));}
static inline V ce_fora(V d){return add(add(mul(CE_X,d.x),mul(CE_Y,d.y)),mul(CE_Z,d.z));}
/** direção, na cena, de um ponto do céu. Betelgeuse 88.79,7.41 · Rigel 78.63,-8.20 · Sirius 101.29,-16.72 · centro da Via Láctea 266.4,-29 · Andrômeda 10.68,41.27 · Polar 37.95,89.26 · Cruzeiro do Sul 187,-60 */
static inline V ce_dir(float ra,float dec){return ce_fora(ce_dir0(ra,dec));}
/** gira o céu para que (ra,dec) fique na direção "onde" da cena. giro = inclinação em graus (0 = norte em cima) */
static void ce_vira(float ra,float dec,V onde,float giro){V a=ce_dir0(ra,dec),n=fabsf(a.y)>.999f?v(0,0,1):v(0,1,0),r=norm(cross(n,a)),u=cross(a,r);V f=norm(onde),R_=norm(cross(fabsf(f.y)>.999f?v(0,0,-1):v(0,1,0),f)),U=cross(f,R_);float c=cosf(giro*.01745329f),s=sinf(giro*.01745329f);V R2=add(mul(R_,c),mul(U,s)),U2=sub(mul(U,c),mul(R_,s));
 V*E[3]={&CE_X,&CE_Y,&CE_Z};V b[3]={{1,0,0},{0,1,0},{0,0,1}};for(int k=0;k<3;k++)*E[k]=add(add(mul(R2,dot(r,b[k])),mul(U2,dot(u,b[k]))),mul(f,dot(a,b[k])));}
/** cor de uma estrela pelo índice B-V: azul (-.3), branca (.3), amarela (.65), laranja (1.2), vermelha (1.8) */
static inline V ce_cor(float bv){float T=4600*(1/(.92f*bv+1.7f)+1/(.92f*bv+.62f));T=cl(T,2300,28000)/100;float r,g,b;if(T<=66){r=255;g=99.47f*logf(T)-161.12f;b=138.52f*logf(T-10)-305.04f;}else{r=329.7f*powf(T-60,-.1332f);g=288.12f*powf(T-60,-.0755f);b=255;}V c=v(powf(cl(r,0,255)/255,2.2f),powf(cl(g,0,255)/255,2.2f),powf(cl(b,0,255)/255,2.2f));return mul(c,1/(.30f*c.x+.59f*c.y+.11f*c.z));}
static void ce_abre(void){FILE*f=fopen(CE_PASTA"estrelas.bin","rb");if(!f||fread(&CE_N,4,1,f)!=1){fprintf(stderr,"ceu ausente\n");exit(3);}CE_E=malloc(CE_N*sizeof(CeEst));if(fread(CE_E,sizeof(CeEst),CE_N,f)!=(size_t)CE_N)exit(3);fclose(f);CE_D=malloc(CE_N*sizeof(V));CE_C=malloc(CE_N*sizeof(V));
 for(int i=0;i<CE_N;i++){CE_D[i]=ce_dir0(CE_E[i].ra,CE_E[i].dec);CE_C[i]=mul(ce_cor(CE_E[i].c*.001f),powf(10,-.33f*CE_E[i].m*.001f));}tx_img(&CE_VIA,CE_PASTA"via_lactea.ppm");}
/** brilho difuso da Via Láctea na direção d. pix1 = pixel a 1 m; forca 1 = noite escura de verdade; 2 a 4 = exposição longa de cinema */
static inline V ce_via(V d,float pix1,float forca){V q=v(dot(d,CE_X),dot(d,CE_Y),dot(d,CE_Z));float u=.5f-atan2f(-q.x,q.z)/(2*MT_PI),w=.5f-asinf(cl(q.y,-1,1))/MT_PI;V c=tx_le(&CE_VIA,u,cl(w,.001f,.999f),log2f(fmaxf(pix1*CE_VIA.w/6.2832f,1)),1);float y=.3f*c.x+.59f*c.y+.11f*c.z;return mul(mixv(v(y,y,y*1.04f),c,.72f),.16f*forca);}
/** desenha as estrelas no quadro pronto, só onde z passa de longe (céu). Chame antes de nt_movimento. forca 1 = natural; lim = magnitude mais fraca (6 olho nu, 8.6 telescópio). Não pisca quando a câmera anda; no céu com ar, passe cintila = tempo em segundos; no vácuo, 0 */
static void ce_estrelas(float*im,const float*z,int W,int H,V F,V R_,V U,float pix1,float longe,float forca,float lim,float cintila){float K=W/1080.f,sg=.62f*fmaxf(K,.75f);
 for(int i=0;i<CE_N;i++){if(CE_E[i].m>lim*1000)break;V d=ce_fora(CE_D[i]);float a=dot(d,F);if(a<.05f)continue;float X=dot(d,R_)/(a*pix1)+W*.5f-.5f,Y=H*.5f-.5f-dot(d,U)/(a*pix1);if(X<-60||Y<-60||X>W+60||Y>H+60)continue;V c=mul(CE_C[i],forca*120*K*K);if(cintila>0)c=mul(c,1+.35f*(noise(v(cintila*7,i*.37f,2))-.5f)*2);float L_=c.x*.3f+c.y*.59f+c.z*.11f;if(L_<.0015f)continue;
  float g=fminf(L_,900),s0=sg*(1+.42f*log10f(1+L_*.5f));int r=g>3?(int)(4+7*powf(g,.30f)*K):4;float s2=1/(2*s0*s0),h=g>3?.010f:0;int x0=(int)floorf(X)-r,y0=(int)floorf(Y)-r;for(int y=y0;y<=y0+2*r+1;y++)for(int x=x0;x<=x0+2*r+1;x++){if(x<0||y<0||x>=W||y>=H)continue;int j=y*W+x;if(z[j]<longe)continue;float dx=x-X,dy=y-Y,q=dx*dx+dy*dy,w=expf(-q*s2)/(6.2832f*s0*s0)+h*.10f/(1+q/(K*K+.2f))*ss(r*r,r*r*.25f,q);im[j*3]+=c.x*w;im[j*3+1]+=c.y*w;im[j*3+2]+=c.z*w;}}}
// ---- NEBULOSA: a foto real ganha profundidade; ao andar com a câmera, as partes claras passam na frente das escuras
typedef struct{TxImg f;V c,n,x,y;float hw,hh,prof;}CeNeb;
/** nome = cabeca-de-cavalo, montanha-mistica, caranguejo, carina, lagoa ou orion. c = centro, olho = para onde ela está virada, larg = largura total, prof = profundidade (.04 a .08 da largura; mais que isso estica a foto) */
static CeNeb ce_nebulosa(const char*nome,V c,V olho,float larg,float prof){CeNeb N;char b[200];snprintf(b,200,CE_PASTA"%s.ppm",nome);tx_img(&N.f,b);N.c=c;N.n=norm(sub(olho,c));N.x=norm(cross(N.n,v(0,1,0)));N.y=cross(N.x,N.n);if(dot(N.y,v(0,1,0))<0)N.y=mul(N.y,-1);N.hw=larg*.5f;N.hh=N.hw*N.f.h/N.f.w;N.prof=prof;return N;}
/** luz da nebulosa na direção d (some ao fundo). borda = 0 corta reto; .15 desmancha a beirada da foto */
static V ce_neb(const CeNeb*N,V p,V d,float pix1,float borda,float forca){float dn=-dot(d,N->n);if(dn<.02f)return v(0,0,0);V s=v(0,0,0);float ws=1e-4f,t0=dot(sub(p,N->c),N->n)/dn;if(t0<=0)return s;float lod=log2f(fmaxf(t0*pix1*N->f.w/(2*N->hw),1e-3f)),lb=log2f(N->f.w/110.f);
 for(int k=0;k<26;k++){float h=(k+.5f)/26,t=t0-(h-.4f)*N->prof/dn;if(t<=0)continue;V q=sub(mad(p,d,t),N->c);float u=dot(q,N->x)/(2*N->hw)+.5f,w=.5f-dot(q,N->y)/(2*N->hh);if(u<0||w<0||u>1||w>1)continue;V b=tx_le(&N->f,u,w,lb,0);float a=.3f*b.x+.59f*b.y+.11f*b.z,g=(cl(a*1.25f,0,1)-h)/.085f;g=expf(-g*g);if(g<.01f)continue;float e=borda>0?ss(0,borda,u)*ss(0,borda,1-u)*ss(0,borda,w)*ss(0,borda,1-w):1;s=mad(s,tx_le(&N->f,u,w,lod,1),g*e);ws+=g;}
 s=mul(s,forca/ws);float m=fmaxf(s.x,fmaxf(s.y,s.z));return mul(s,1+1.6f*m*m);}
#endif
