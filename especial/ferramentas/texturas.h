// texturas.h — materiais e céu fotografados (Poly Haven, CC0) dentro das cenas 3D do Cenaria. Tudo começa com tx_.
// Inclua DEPOIS de materiais.h. Não muda nada do que já existe: só soma. Exemplo: videos/modelo-texturas/cena.c
// Arquivos em especial/texturas: <nome>_cor.jpg e <nome>_rel.jpg (solo em 2K, pedra em 1K). O render.sh converte em .ppm quando a cena.c usa este arquivo.
#ifndef TEXTURAS_H
#define TEXTURAS_H
#define TX_PASTA "../../texturas/"
typedef struct{int w,h,n;unsigned char*m[13];}TxImg;              // imagem com versões menores (evita chuvisco ao longe)
typedef struct{TxImg cor,rel;float tam,alto;}Tx;                  // tam = metros cobertos pela imagem; alto = metros do relevo
static float TX_LIN[256];
static int tx_img(TxImg*t,const char*arq){FILE*f=fopen(arq,"rb");if(!f){fprintf(stderr,"textura ausente: %s\n",arq);exit(3);}int w,h,mx_;if(fscanf(f,"P6 %d %d %d",&w,&h,&mx_)!=3)exit(3);fgetc(f);
 t->w=w;t->h=h;t->n=0;unsigned char*a=malloc((size_t)w*h*3);if(fread(a,3,(size_t)w*h,f)!=(size_t)w*h)exit(3);fclose(f);t->m[t->n++]=a;
 while(w>1&&h>1&&t->n<12){int W=w/2,H=h/2;unsigned char*b=malloc((size_t)W*H*3),*s=t->m[t->n-1];for(int y=0;y<H;y++)for(int x=0;x<W;x++)for(int c=0;c<3;c++)b[(y*W+x)*3+c]=(s[(2*y*w+2*x)*3+c]+s[(2*y*w+2*x+1)*3+c]+s[((2*y+1)*w+2*x)*3+c]+s[((2*y+1)*w+2*x+1)*3+c]+2)>>2;t->m[t->n++]=b;w=W;h=H;}
 for(int i=0;i<256;i++)TX_LIN[i]=powf(i/255.f,2.2f);return 1;}
static Tx tx_abre(const char*nome,float tam,float alto){Tx t;char b[256];snprintf(b,256,TX_PASTA"%s_cor.ppm",nome);tx_img(&t.cor,b);snprintf(b,256,TX_PASTA"%s_rel.ppm",nome);tx_img(&t.rel,b);t.tam=tam;t.alto=alto;return t;}
static inline V tx_n(const TxImg*t,float u,float w_,int l,int lin){int W=t->w>>l,H=t->h>>l;const unsigned char*m=t->m[l];u=(u-floorf(u))*W-.5f;w_=(w_-floorf(w_))*H-.5f;int i=(int)floorf(u),j=(int)floorf(w_);float a=u-i,b=w_-j;i=(i+W)%W;j=(j+H)%H;int I=(i+1)%W,J=(j+1)%H;
 const unsigned char*p=m+(j*W+i)*3,*q=m+(j*W+I)*3,*r=m+(J*W+i)*3,*s=m+(J*W+I)*3;float A=(1-a)*(1-b),B=a*(1-b),C=(1-a)*b,D=a*b;
 if(lin)return v(TX_LIN[p[0]]*A+TX_LIN[q[0]]*B+TX_LIN[r[0]]*C+TX_LIN[s[0]]*D,TX_LIN[p[1]]*A+TX_LIN[q[1]]*B+TX_LIN[r[1]]*C+TX_LIN[s[1]]*D,TX_LIN[p[2]]*A+TX_LIN[q[2]]*B+TX_LIN[r[2]]*C+TX_LIN[s[2]]*D);
 float k=1/255.f;return v((p[0]*A+q[0]*B+r[0]*C+s[0]*D)*k,(p[1]*A+q[1]*B+r[1]*C+s[1]*D)*k,(p[2]*A+q[2]*B+r[2]*C+s[2]*D)*k);}
/** lê a imagem; lod = nível (0 = inteira, +1 = metade) */
static inline V tx_le(const TxImg*t,float u,float w,float lod,int lin){lod=cl(lod,0,t->n-1.01f);int l=(int)lod;float f=lod-l;V a=tx_n(t,u,w,l,lin);return f<.05f?a:mixv(a,tx_n(t,u,w,l+1,lin),f);}
/** nível certo para um pixel que cobre "pix" metros */
static inline float tx_lod(const Tx*t,float pix){return log2f(fmaxf(pix*t->cor.w/t->tam,1e-3f));}
// ---- CHÃO: duas cópias giradas, misturadas por manchas e pela altura, para a repetição não aparecer
static inline float tx_mancha(float x,float z,float tam){return noise(v(x/tam*.83f+3,7.7f,z/tam*.83f))*.72f+noise(v(x/tam*2.3f,1.7f,z/tam*2.3f))*.28f;}
#define TX_UV2(x,z,T) (((x)*.7986f-(z)*.6018f)/((T)*1.31f)+.37f),(((x)*.6018f+(z)*.7986f)/((T)*1.31f)+.61f)
/** cor linear, *rel = (altura 0..1, brilho 0..1, sombra de contato 0..1) */
static inline V tx_chao(const Tx*t,float x,float z,float lod,V*rel){float T=t->tam,k=ss(.42f,.58f,tx_mancha(x,z,T));V c=v(0,0,0),r=c;
 if(k<.99f){c=tx_le(&t->cor,x/T,z/T,lod,1);r=tx_le(&t->rel,x/T,z/T,lod,0);}
 if(k>.01f){V C=tx_le(&t->cor,TX_UV2(x,z,T),lod-.4f,1),R=tx_le(&t->rel,TX_UV2(x,z,T),lod-.4f,0);if(k<.99f){float q=ss(.35f,.65f,k+(R.x-r.x)*.5f);c=mixv(c,C,q);r=mixv(r,R,q);}else{c=C;r=R;}}
 *rel=r;return c;}
/** só a altura, em metros, com média zero: some ao terreno para o relevo ser de verdade (sombra e contorno) */
static inline float tx_chao_alt(const Tx*t,float x,float z,float lod){float T=t->tam,k=ss(.42f,.58f,tx_mancha(x,z,T));int l=(int)cl(lod+.5f,0,t->rel.n-1);float a=0,b=0;if(k<.99f)a=tx_n(&t->rel,x/T,z/T,l,0).x;if(k>.01f)b=tx_n(&t->rel,TX_UV2(x,z,T),l,0).x;if(k<=.01f)b=a;else if(k>=.99f)a=b;float q=ss(.35f,.65f,k+(b-a)*.5f);return(a+(b-a)*q-.5f)*t->alto;}
/** normal do chão com o relevo da foto */
static inline V tx_chao_normal(const Tx*t,float x,float z,V n,float lod,float forca){float e=t->tam/t->cor.w*powf(2,fmaxf(lod,0))*1.2f,a=tx_chao_alt(t,x+e,z,lod)-tx_chao_alt(t,x-e,z,lod),b=tx_chao_alt(t,x,z+e,lod)-tx_chao_alt(t,x,z-e,lod);return norm(v(n.x-a/(2*e)*forca,n.y,n.z-b/(2*e)*forca));}
// ---- PEDRA E PAREDÃO: a foto entra pelos três lados (não estica em superfície curva)
static inline V tx_pesos(V n){V w=v(fabsf(n.x),fabsf(n.y),fabsf(n.z));w=v(w.x*w.x*w.x*w.x,w.y*w.y*w.y*w.y,w.z*w.z*w.z*w.z);float s=w.x+w.y+w.z+1e-6f;return mul(w,1/s);}
static inline V tx_pedra(const Tx*t,V p,V n,float lod,V*rel){V w=tx_pesos(n),c=v(0,0,0),r=c;float k=1/t->tam;
 if(w.x>.02f){c=mad(c,tx_le(&t->cor,p.z*k,-p.y*k,lod,1),w.x);r=mad(r,tx_le(&t->rel,p.z*k,-p.y*k,lod,0),w.x);}
 if(w.y>.02f){c=mad(c,tx_le(&t->cor,p.x*k,p.z*k,lod,1),w.y);r=mad(r,tx_le(&t->rel,p.x*k,p.z*k,lod,0),w.y);}
 if(w.z>.02f){c=mad(c,tx_le(&t->cor,p.x*k,-p.y*k,lod,1),w.z);r=mad(r,tx_le(&t->rel,p.x*k,-p.y*k,lod,0),w.z);}*rel=r;return c;}
static inline float tx_pedra_alt(const Tx*t,V p,V w,float lod){float k=1/t->tam,h=0;int l=(int)cl(lod+.5f,0,t->rel.n-1);if(w.x>.02f)h+=w.x*tx_n(&t->rel,p.z*k,-p.y*k,l,0).x;if(w.y>.02f)h+=w.y*tx_n(&t->rel,p.x*k,p.z*k,l,0).x;if(w.z>.02f)h+=w.z*tx_n(&t->rel,p.x*k,-p.y*k,l,0).x;return(h-.5f)*t->alto;}
static inline V tx_pedra_normal(const Tx*t,V p,V n,float lod,float forca){V w=tx_pesos(n);float e=t->tam/t->cor.w*powf(2,fmaxf(lod,0))*1.2f,h=tx_pedra_alt(t,p,w,lod);V g=v(tx_pedra_alt(t,v(p.x+e,p.y,p.z),w,lod)-h,tx_pedra_alt(t,v(p.x,p.y+e,p.z),w,lod)-h,tx_pedra_alt(t,v(p.x,p.y,p.z+e),w,lod)-h);g=mul(g,forca/e);g=mad(g,n,-dot(g,n));float l=len(g);if(l>1.8f)g=mul(g,1.8f/l);return norm(sub(n,g));}
// ---- PEDRAS LASCADAS: igual a mt_pedras, mas cortadas em planos, com quina de verdade
static inline V tx_dir(int k){float a=h01(k,3,77)*6.2832f,y=h01(k,9,77)*2-1,r=sqrtf(1-y*y);return v(r*cosf(a),y,r*sinf(a));}
static V TX_DIR[128];static int TX_DOK;
static void tx_prepara(void){for(int i=0;i<128;i++)TX_DIR[i]=tx_dir(i);TX_DOK=1;} // chame uma vez no começo
static inline float tx_pedras(V p,float esc,float cheio,int seed,float*id){float X=p.x/esc-.5f,Z=p.z/esc-.5f;int i=(int)floorf(X),j=(int)floorf(Z);float m=.30f*esc;if(p.y>.62f*esc)return fmaxf(p.y-.45f*esc,m*.5f);
 for(int a=0;a<2;a++)for(int b=0;b<2;b++){int I=i+a,J=j+b;float h=h01(I,J,seed);if(h>cheio)continue;float r=esc*(.13f+.33f*h01(I,J,seed+1)*h01(I,J,seed+6)),cx=(I+.5f+.40f*(h01(I,J,seed+2)-.5f))*esc,cz=(J+.5f+.40f*(h01(I,J,seed+3)-.5f))*esc;
  V q=v(p.x-cx,p.y-r*(.02f+.26f*h01(I,J,seed+9)),p.z-cz);float R2=dot(q,q);if(R2>2.1f*r*r){m=fminf(m,sqrtf(R2)-r*1.06f);continue;}
  float g=6.283f*h01(I,J,seed+4),cs=cosf(g),sn=sinf(g);q=v(q.x*cs-q.z*sn,q.y,q.x*sn+q.z*cs);V R_=v(r*1.06f,r*(.55f+.32f*h01(I,J,seed+5)),r*(.66f+.32f*h01(I,J,seed+7)));V k=v(q.x/R_.x,q.y/R_.y,q.z/R_.z);float k0=len(k),k1=len(v(k.x/R_.x,k.y/R_.y,k.z/R_.z)),d=k0*(k0-1)/(k1+1e-6f);
  int s=(int)(hs(I,J,seed+11)&127);float mr=fminf(R_.y,R_.z),c=-9;for(int t=0;t<8;t++){V n=TX_DIR[(s+t*13)&127];float o=.56f+.30f*h01(s,t,5),e=(dot(k,n)-o)*mr;float w=.05f*r,f=cl(.5f+.5f*(c-e)/w,0,1);c=mx(e,c,f)+w*f*(1-f);}
  {float w=.07f*r,f=cl(.5f+.5f*(d-c)/w,0,1);d=mx(c,d,f)+w*f*(1-f);}
  if(d<m){m=d;if(id)*id=h01(I,J,seed+8);}}
 return m;}
// ---- CÉU FOTOGRAFADO (metade de cima, só onde existe atmosfera). giro em voltas (0..1). Devolve a luz real, sem tingir
static inline V tx_ceu(const TxImg*t,V d,float giro){float u=atan2f(d.x,d.z)/(2*MT_PI)+giro,w=1-asinf(cl(d.y,.002f,1))/(MT_PI*.5f);V c=tx_n(t,u,cl(w,.5f/t->h,1-1.f/t->h),0,1);return v(1.5f*c.x/(1.004f-fminf(c.x,1)),1.5f*c.y/(1.004f-fminf(c.y,1)),1.5f*c.z/(1.004f-fminf(c.z,1)));}
/** foto em 360 graus (mata_volta, ceu_nuvens_volta, ceu_tarde_volta, ceu_tempestade_volta): fundo e reflexo. giro em voltas; borra = 0 nítida .. 6 só a luz geral (use 5 ou 6 para a luz do ambiente) */
static inline V tx_volta(const TxImg*t,V d,float giro,float borra){float u=atan2f(d.x,d.z)/(2*MT_PI)+giro,w=.5f-asinf(cl(d.y,-1,1))/MT_PI;V c=tx_le(t,u,cl(w,.004f,.996f),borra,1);return v(1.5f*c.x/(1.06f-fminf(c.x,1)),1.5f*c.y/(1.06f-fminf(c.y,1)),1.5f*c.z/(1.06f-fminf(c.z,1)));}
/** tinge a foto: mantém o desenho das nuvens e troca a cor (Marte, Titã, planeta inventado) */
static inline V tx_tinge(V c,V cor,float quanto){float y=.30f*c.x+.59f*c.y+.11f*c.z;return mixv(c,mul(cor,y),quanto);}
#endif
