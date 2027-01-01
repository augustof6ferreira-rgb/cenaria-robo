// cidade.h — cidade de verdade: quarteirões com prédios prontos, rua de asfalto fotografado, calçada, postes, árvores, trânsito e janelas que acendem. Tudo começa com cd_.
// Inclua DEPOIS de vivo.h. Só soma. Exemplo: videos/modelo-cidade/cena.c. Unidade: metro; y = 0 é o asfalto; ruas em x e z múltiplos de CD_P.
#ifndef CIDADE_H
#define CIDADE_H
#define CD_P 84.f      // de uma rua à outra
#define CD_ASF 5.5f    // meia largura do asfalto
#define CD_CAL 9.f     // até onde vai a calçada
#define CD_GUIA .15f   // altura da calçada
#define CD_POSTE 28.f
enum{CD_ALTO,CD_ALTO2,CD_VIDRO,CD_COND,CD_MORA,CD_VELHO,CD_TORRE,CD_NP};
enum{CD_HATCH,CD_SEDAN,CD_SUV,CD_PICAPE,CD_VAN,CD_PERUA,CD_COMPACTO,CD_ONIBUS,CD_CAMINHAO,CD_NC};
enum{CD_CENTRO,CD_BAIRRO}; // torres misturadas com prédio baixo · só prédio baixo
typedef struct{V o,f;float l;int id,anda;}CdCarro; // o = lugar, f = para onde aponta, l = meio comprimento
typedef struct{Malha p[CD_NP],c[CD_NC],poste,arv;VgGrade gp,gm,gc;CdCarro*car;int ncar,sem,noite;float cx,cz,raio;int(*tem)(float,float);}Cidade;
static inline float cd_f(float x){x/=CD_P;return (x-floorf(x+.5f))*CD_P;} // distância (com sinal) até o meio da rua mais perto
/** 1 asfalto, 2 calçada, 0 lote */
static inline int cd_chao(float x,float z){float a=fabsf(cd_f(x)),b=fabsf(cd_f(z));return a<CD_ASF||b<CD_ASF?1:a<CD_CAL||b<CD_CAL?2:0;}
static inline float cd_alt(float x,float z){return cd_chao(x,z)==1?0:CD_GUIA;}
static void cd_abre(Cidade*C){memset(C,0,sizeof*C);static const char*P[]={"predio-alto","predio-alto-2","predio-vidro","predio-condominio","predio-moradia","predio-velho","predio-torre"},*K[]={"carro-hatch","carro-sedan","carro-suv","carro-picape","carro-van","carro-perua","carro-compacto","onibus","caminhao"};for(int i=0;i<CD_NP;i++)ml_abre(&C->p[i],P[i]);for(int i=0;i<CD_NC;i++){ml_abre(&C->c[i],K[i]);C->c[i].vivo=1;}ml_abre(&C->poste,"poste");ml_abre(&C->arv,"arvore-copa");}
/** constrói em volta de (cx,cz). tem(x,z) = 0 onde não há cidade (água, campo); 0 no lugar da função = cidade em tudo. Chame uma vez por plano */
static void cd_constroi(Cidade*C,int tipo,float cx,float cz,float raio,int sem,int(*tem)(float,float)){C->cx=cx;C->cz=cz;C->raio=raio;C->sem=sem;C->tem=tem;int q=(int)(raio/CD_P)+1,I0=(int)floorf(cx/CD_P),J0=(int)floorf(cz/CD_P),nb=(2*q+1)*(2*q+1);free(C->gp.pe);free(C->gm.pe);C->gp.pe=malloc(nb*4*sizeof(VgPe));C->gm.pe=malloc(nb*40*sizeof(VgPe));C->gp.n=C->gm.n=0;
 #define CD_H(k) h01(I,J,sem+(k))
 for(int J=J0-q;J<=J0+q;J++)for(int I=I0-q;I<=I0+q;I++){float x=(I+.5f)*CD_P,z=(J+.5f)*CD_P;if(hypotf(x-cx,z-cz)>raio||(tem&&!tem(x,z)))continue;float r=CD_H(1),torre=tipo==CD_CENTRO?.30f+.55f*noise(v(I*.37f+3,1,J*.37f+7)):0;int giro=(int)(CD_H(2)*4)*90;
  #define CD_PRE(m,X,Z,g,e) vg_poe(&C->gp.pe[C->gp.n],&C->p[m],ml_pos(v(X,CD_GUIA,Z),g,v(0,1,0),e),C->gp.n),C->gp.n++
  if(r<torre){float k=CD_H(3),e=.86f+.28f*CD_H(4);if(k<.36f)CD_PRE(CD_ALTO,x,z,giro,fminf(e,1.16f));else if(k<.66f)CD_PRE(CD_ALTO2,x,z,giro,fminf(e,1.16f));else if(k<.86f)CD_PRE(CD_VIDRO,x,z,(giro/180)*180,fminf(e,1.08f));else{CD_PRE(CD_COND,x,z-16,0,.76f);CD_PRE(CD_COND,x,z+16,180,.76f);}}
  else if(r<.95f)for(int k=0;k<4;k++){float a=k&1?16.4f:-16.4f,b=k&2?16.4f:-16.4f,h=h01(I*2+(k&1),J*2+(k>>1),sem+5),e=.94f+.12f*h01(I*2+(k&1),J*2+(k>>1),sem+6);int g=b>0?0:180;if(h<.40f)CD_PRE(CD_MORA,x+a,z+b*1.15f,g+90*(int)(h*9),e);else if(h<.80f)CD_PRE(CD_VELHO,x+a,z+b*1.32f,g,e*1.08f);else CD_PRE(CD_TORRE,x+a,z+b*1.34f,90,.84f*e);}
  else for(int k=0;k<9;k++)vg_poe(&C->gm.pe[C->gm.n++],&C->arv,ml_pos(v(x+(k%3-1)*17+6*h01(I,J,sem+40+k),CD_GUIA,z+(k/3-1)*17+6*h01(I,J,sem+60+k)),360*h01(I,J,sem+80+k),v(0,1,0),1.6f),1); // praça
  for(int k=0;k<12;k++){float s=k%3*CD_POSTE-CD_POSTE,w=CD_P*.5f-6.3f;int l=k/3;V o=l==0?v(x-w,CD_GUIA,z+s):l==1?v(x+w,CD_GUIA,z+s):l==2?v(x+s,CD_GUIA,z-w):v(x+s,CD_GUIA,z+w);vg_poe(&C->gm.pe[C->gm.n++],&C->poste,ml_pos(o,l==0?0:l==1?180:l==2?90:270,v(0,1,0),1),0);
   if(h01(I*13+k,J,sem+9)<.62f){float s2=s+(s>0?-11:12),w2=w-.9f;V t=l==0?v(x-w2,CD_GUIA,z+s2):l==1?v(x+w2,CD_GUIA,z+s2):l==2?v(x+s2,CD_GUIA,z-w2):v(x+s2,CD_GUIA,z+w2);vg_poe(&C->gm.pe[C->gm.n++],&C->arv,ml_pos(t,360*h01(I,J*13+k,sem),v(0,1,0),1.05f+.5f*h01(I,J*13+k,sem+1)),1);}}}
 vg_grade(&C->gp,CD_P*.5f,cx,cz,raio+CD_P);vg_grade(&C->gm,9,cx,cz,raio+CD_P);}
/** põe o trânsito no lugar para o tempo t (segundos). Chame uma vez por quadro. cheio 0..1; raio = até onde há carro (200 basta na rua, 500 no alto) */
static void cd_transito(Cidade*C,float t,float cheio,float raio){int q=(int)(raio/CD_P)+1,I0=(int)floorf(C->cx/CD_P+.5f),J0=(int)floorf(C->cz/CD_P+.5f),cap=(2*q+1)*(2*q+1)*60;if(!C->car){C->car=malloc(cap*sizeof(CdCarro));C->gc.pe=malloc(cap*sizeof(VgPe));}else{C->car=realloc(C->car,cap*sizeof(CdCarro));C->gc.pe=realloc(C->gc.pe,cap*sizeof(VgPe));}C->ncar=0;
 for(int J=J0-q;J<=J0+q;J++)for(int I=I0-q;I<=I0+q;I++)for(int l=0;l<4;l++){int z_=l<2,m=l&1?-1:1; // l: rua em z (ida, volta) e rua em x (ida, volta)
  // estacionados: um de cada lado, com vãos
  for(int k=0;k<9;k++){int id=(I*9+k)*977+J*131+l*17;if(h01(id,C->sem,3)>.62f*(.5f+.5f*cheio))continue;float s=13+k*6.4f+.5f*h01(id,C->sem,4);int tp=(int)(h01(id,C->sem,5)*7);float w=(CD_ASF-1.15f)*m;V o=z_?v(I*CD_P+w,0,J*CD_P+s):v(I*CD_P+s,0,J*CD_P-w),f=z_?v(0,0,m):v(m,0,0);if(C->tem&&!(C->tem(o.x,o.z)&&C->tem(o.x+f.z*40,o.z+f.x*40)))continue;CdCarro*c=&C->car[C->ncar];*c=(CdCarro){o,f,C->c[tp].mx.z,id*16+tp,0};vg_poe(&C->gc.pe[C->ncar++],&C->c[tp],ml_pos(o,z_?(m>0?0:180):(m>0?90:270),v(0,1,0),1),c->id);}
  // em movimento: ruas em z andam; ruas em x esperam no cruzamento (senão batem)
  for(int k=0;k<4;k++){int fila=(z_?I:J)*57+l*7,n=k+4*(z_?J:I);if(h01(fila,n,C->sem+6)>cheio)continue;float s,vel=8.5f+2*h01(fila,0,C->sem+7);int sk=n;float h=h01(fila,sk,C->sem+8);if(z_){s=n*21.f+7*h01(fila,n,C->sem+9)+m*vel*t;}else{if(k>2)continue;s=(m>0?(I+1)*CD_P-12.5f-k*7.6f:I*CD_P+12.5f+k*7.6f);}
   int tp=h<.07f?CD_ONIBUS:h<.13f?CD_CAMINHAO:(int)((h-.13f)/.87f*6.99f);if(!z_&&tp>=CD_ONIBUS)tp=CD_SUV;float w=1.95f*m;V o=z_?v(I*CD_P+w,0,s):v(s,0,J*CD_P-w),f=z_?v(0,0,m):v(m,0,0);if(C->tem&&!(C->tem(o.x,o.z)&&C->tem(o.x+f.z*40,o.z+f.x*40)))continue;if(hypotf(o.x-C->cx,o.z-C->cz)>raio+CD_P)continue;CdCarro*c=&C->car[C->ncar];*c=(CdCarro){o,f,C->c[tp].mx.z,(fila*91+sk)*16+tp,1+z_};vg_poe(&C->gc.pe[C->ncar++],&C->c[tp],ml_pos(o,z_?(m>0?0:180):(m>0?90:270),v(0,1,0),1),c->id);}}
 C->gc.n=C->ncar;vg_grade(&C->gc,8,C->cx,C->cz,raio+CD_P*2);}
/** o que o raio acha: 1 prédio, 2 carro, 3 poste, 4 árvore (0 = nada) */
static int cd_raio(const Cidade*C,V p,V d,float tm,float*t,MlPos*T,const Malha**M,MlToque*h){int q=0;float r=vg_camada(&C->gp,p,d,tm,T,M,h,0);if(r>0){tm=r;q=1;}r=vg_camada(&C->gc,p,d,tm,T,M,h,0);if(r>0){tm=r;q=2;}r=vg_camada(&C->gm,p,d,tm,T,M,h,0);if(r>0){tm=r;q=h->id?4:3;}*t=tm;return q;}
static int cd_sol(const Cidade*C,V p,V l){MlPos T;const Malha*M;return !(vg_camada(&C->gp,p,l,600,&T,&M,0,1)>0||vg_camada(&C->gc,p,l,14,&T,&M,0,1)>0||vg_camada(&C->gm,p,l,30,&T,&M,0,1)>0);}
/** chão da cidade: devolve a distância e o tipo (1 asfalto, 2 calçada, 3 lote, 4 guia) */
static float cd_piso(V p,V d,int*tp){if(d.y>-1e-5f)return -1;float t=(CD_GUIA-p.y)/d.y;if(t<0)t=0;V q=mad(p,d,t);int k=cd_chao(q.x,q.z);if(k!=1&&t>0){*tp=k==2?2:3;return t;}t=-p.y/d.y;if(t<=0)return -1;q=mad(p,d,t);k=cd_chao(q.x,q.z);*tp=k==1?1:4;return t;}
/** pinta o asfalto: faixas, faixa de pedestre, remendo, óleo no meio da pista. c = cor da foto */
static inline V cd_asfalto(V c,float x,float z,float*rug){float a=cd_f(x),b=cd_f(z),fa=fabsf(a),fb=fabsf(b);int z_=fa<CD_ASF,x_=fb<CD_ASF;float man=fbm(v(x*.35f,3,z*.35f),4),gas=ss(.52f,.40f,fbm(v(x*2.3f,1,z*2.3f),4));c=mul(c,.62f+.35f*man);float w=0,l=0;
 if(z_!=x_){float s=z_?a:b,u=z_?z:x,o=z_?fb:fa;float tr=fabsf(fabsf(s)-1.95f);c=mul(c,1-.22f*ss(.8f,.2f,fabsf(tr-.75f)*1.4f)-.16f*ss(.5f,0,tr)); // marca dos pneus e do óleo
  if(o>14){float d=u/7;d-=floorf(d);l=ss(.085f,.065f,fabsf(s))*ss(.52f,.50f,d);}if(o>12.2f)w=ss(.07f,.05f,fabsf(fabsf(s)-3.25f));if(o>11.4f&&o<11.8f&&fabsf(s)<3.2f)w=1;if(o>7.2f&&o<10.4f){float d=s/1.0f;d-=floorf(d);w=fmaxf(w,ss(.28f,.25f,fabsf(d-.5f))*(fabsf(s)<5));}}
 float g=.45f+.55f*gas;c=mixv(c,v(.62f,.61f,.58f),w*g*.85f);c=mixv(c,v(.60f,.42f,.06f),l*g*.85f);*rug=mx(*rug,.55f,fmaxf(w,l)*g);return c;}
/** pintura do carro: troca a cor viva do modelo por cores que se veem na rua (branco, prata, cinza, preto, vermelho, azul) */
static inline V cd_tinta(V c,int id){float M_=fmaxf(c.x,fmaxf(c.y,c.z)),m=fminf(c.x,fminf(c.y,c.z));if((id&15)>=CD_ONIBUS||M_<.03f||(M_-m)/M_<.28f)return c;static const float P[8][3]={{.62f,.62f,.60f},{.60f,.60f,.59f},{.34f,.35f,.36f},{.36f,.36f,.36f},{.10f,.105f,.11f},{.018f,.018f,.020f},{.30f,.018f,.016f},{.025f,.065f,.17f}};int k=(int)(h01(id,7,1)*8);return mul(v(P[k][0],P[k][1],P[k][2]),.55f+.65f*fminf(M_/.45f,1));}
/** farol e lanterna. q = ponto no espaço do modelo; devolve a luz própria. freia = 1 acende mais a traseira */
static inline V cd_farol(const Malha*M,V q,V n,float noite,V cor,int freia){float L=M->mx.z,H=M->mx.y,W=M->mx.x,x=fabsf(q.x)/W,y=q.y;int alto=H>2.2f;float lx=ss(.54f,.62f,x)*ss(.95f,.88f,x),a=ss(.42f,.50f,y)*ss(alto?1.05f:.86f,alto?.98f:.78f,y)*lx;if(q.z>L-.55f&&n.z>.25f)return mul(v(1.0f,.95f,.84f),a*noite*13);if(q.z<M->mn.z+.40f&&n.z<-.25f)return mul(v(1,.030f,.016f),ss(.56f,.62f,y)*ss(.98f,.90f,y)*ss(.62f,.72f,x)*ss(1,.95f,x)*(.25f+1.4f*fminf(cor.x,.6f))*noite*(freia?6:2.3f));return v(0,0,0);}
/** janelas acesas: prédio à noite. p = ponto do mundo; n = normal; c = cor da textura ali; id = número do prédio. cheio = quantas acesas (.35 comum, 0 = apagão) */
static inline V cd_janela(V p,V n,V c,int id,float cheio){if(fabsf(n.y)>.35f||cheio<=0||p.y<1.2f)return v(0,0,0);float y=.3f*c.x+.59f*c.y+.11f*c.z,vid=fmaxf(ss(.085f,.045f,y),ss(1.10f,1.35f,c.z/fmaxf(c.x,.01f)));if(vid<=0)return v(0,0,0);V u=norm(v(n.z,0,-n.x));float s=dot(p,u)/2.4f,a=(p.y-CD_GUIA)/3.05f;int i=(int)floorf(s),j=(int)floorf(a);s-=i;a-=j;int f=id*7+(fabsf(n.x)>fabsf(n.z)?(n.x>0):2+(n.z>0));float h=h01(i,j,f),and_=h01(j,f,5);if(h>cheio*(.55f+.9f*and_))return v(0,0,0);float q=h01(i,j,f+99),dentro=ss(0,.07f,s)*ss(1,.93f,s)*ss(.10f,.16f,a)*ss(.95f,.88f,a),cort=.45f+.55f*ss(.2f,.9f,noise(v(s*5+i*3,a*1.5f,j*3+f)));V k=q<.66f?v(1.0f,.66f,.34f):q<.90f?v(1.0f,.84f,.62f):v(.66f,.82f,1.0f);return mul(k,vid*dentro*cort*(.35f+1.3f*h01(i,j,f+7)));}
/** luz dos postes num ponto (sem sombra): os 8 mais perto. Some a mul(cor,...)/pi da superfície */
static inline V cd_postes(V p,V n,float forca){V s=v(0,0,0);for(int e=0;e<2;e++){float a=e?p.x:p.z,b=e?p.z:p.x,r=floorf(b/CD_P+.5f)*CD_P,k=floorf((a-14)/CD_POSTE);for(int i=0;i<2;i++)for(int l=-1;l<=1;l+=2){float u=(k+i)*CD_POSTE+14,c=r+l*6.05f;V o=e?v(u,4.75f,c):v(c,4.75f,u),d=sub(o,p);float q=dot(d,d),z=sqrtf(q);d=mul(d,1/z);s=mad(s,v(1.0f,.70f,.38f),forca*fmaxf(dot(n,d),0)*(.35f+.65f*fmaxf(d.y,0))/(q+1.2f)*ss(46,26,z));}}return s;}
/** facho dos faróis no asfalto, só dos carros que andam */
static inline V cd_fachos(const Cidade*C,V p,V n,float forca){V s=v(0,0,0);if(p.y>2)return s;for(int i=0;i<C->ncar;i++){const CdCarro*c=&C->car[i];if(!c->anda)continue;V d=sub(p,mad(c->o,c->f,c->l));float a=d.x*c->f.x+d.z*c->f.z;if(a<.1f||a>24)continue;float b=fabsf(d.x*c->f.z-d.z*c->f.x);if(b>1+a*.35f)continue;s=mad(s,v(1,.94f,.82f),forca*ss(1+a*.35f,.3f+a*.08f,b)*ss(0,3,a)*ss(24,7,a)/(1+a*a*.05f)*(.35f+.65f*fabsf(n.y)));}return s;}
#endif
