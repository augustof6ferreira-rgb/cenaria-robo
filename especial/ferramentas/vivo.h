// vivo.h — bichos, pessoas e astronautas de verdade (modelos prontos) que se mexem, e mata cheia em camadas. Tudo começa com vv_ (ser vivo) ou vg_ (vegetação).
// Inclua DEPOIS de malha.h. Só soma. Exemplo: videos/modelo-vida/cena.c
// Modelos olham para +z, pés em y = 0, em metros reais. Com passo (vv_anda): tiranossauro, lobo, cavalo, cervo, mamute, astronauta-andando, homem-andando, mulher-andando, sauropode. Com ciclo de voo ou nado (vv_pose): quetzalcoatlus, baleia-jubarte, golfinho, sardinha, atum, astronauta-flutuando. Nado e voo calculados (vv_nada): tubarao, baleia-azul, tartaruga, aguia, agua-viva.
#ifndef VIVO_H
#define VIVO_H
typedef struct{Malha m;int k;V*p0,*n0;unsigned short*pp;signed char*pn;V a,b;float passo;}Vivo; // m = o modelo na pose de agora; use como qualquer Malha. passo = metros que ele anda em um ciclo
/** refaz as caixas da árvore depois que os pontos mudaram de lugar */
static void vv_caixas(Malha*M){for(int i=M->nn-1;i>=0;i--){MlNo*q=&M->no[i];if(q->n){for(int k=0;k<3;k++){q->mn[k]=1e9f;q->mx[k]=-1e9f;}for(int t=q->a*3;t<(q->a+q->n)*3;t++)for(int k=0;k<3;k++){float c=ml_c(M->p[M->ix[t]],k);q->mn[k]=fminf(q->mn[k],c);q->mx[k]=fmaxf(q->mx[k],c);}}
  else{const MlNo*l=&M->no[i+1],*r=&M->no[q->a];for(int k=0;k<3;k++){q->mn[k]=fminf(l->mn[k],r->mn[k]);q->mx[k]=fmaxf(l->mx[k],r->mx[k]);}}}
 M->mn=v(M->no[0].mn[0],M->no[0].mn[1],M->no[0].mn[2]);M->mx=v(M->no[0].mx[0],M->no[0].mx[1],M->no[0].mx[2]);}
static void vv_abre(Vivo*A,const char*nome){ml_abre(&A->m,nome);A->m.vivo=1;size_t n=A->m.nv;A->p0=malloc(n*sizeof(V));A->n0=malloc(n*sizeof(V));memcpy(A->p0,A->m.p,n*sizeof(V));memcpy(A->n0,A->m.n,n*sizeof(V));A->k=0;char b[256];snprintf(b,256,ML_PASTA"%s/poses.bin",nome);FILE*f=fopen(b,"rb");if(!f)return;
 char mg[4];int h[2];float q[6];if(fread(mg,1,4,f)!=4||memcmp(mg,"MLP1",4)||fread(h,4,2,f)!=2||h[1]!=A->m.nv||fread(q,4,6,f)!=6)exit(3);A->k=h[0];A->a=v(q[0],q[1],q[2]);A->b=v(q[3],q[4],q[5]);A->pp=malloc(n*6*h[0]);A->pn=malloc(n*3*h[0]);for(int i=0;i<h[0];i++)if(fread(A->pp+n*3*i,6,n,f)!=n||fread(A->pn+n*3*i,3,n,f)!=n)exit(3);if(fread(&A->passo,4,1,f)!=1)A->passo=strstr(nome,"uropod")?3.6f:1.35f;fclose(f);}
/** outro indivíduo igual, com pose própria (não gasta textura de novo) */
static Vivo vv_copia(const Vivo*A){Vivo B=*A;B.m.p=malloc(A->m.nv*sizeof(V));B.m.n=malloc(A->m.nv*sizeof(V));B.m.no=malloc(A->m.nn*sizeof(MlNo));memcpy(B.m.p,A->m.p,A->m.nv*sizeof(V));memcpy(B.m.n,A->m.n,A->m.nv*sizeof(V));memcpy(B.m.no,A->m.no,A->m.nn*sizeof(MlNo));return B;}
/** pose do ciclo: fase 0..1 (dá a volta). Chame UMA vez por quadro, fora do laço paralelo. Passo de gente: 1 ciclo por segundo e 1,35 m por ciclo; astronauta na Lua: 1 ciclo a cada 2 s; sauropode: 1 ciclo a cada 3,2 s e 3,6 m */
static void vv_pose(Vivo*A,float fase){if(!A->k)return;fase=(fase-floorf(fase))*A->k;int i=(int)fase%A->k,j=(i+1)%A->k;float f=fase-floorf(fase);size_t n=A->m.nv;const unsigned short*a=A->pp+n*3*i,*b=A->pp+n*3*j;const signed char*c=A->pn+n*3*i,*d=A->pn+n*3*j;V s=mul(sub(A->b,A->a),1/65535.f);
 #pragma omp parallel for
 for(size_t t=0;t<n;t++){A->m.p[t]=v(A->a.x+s.x*mx(a[t*3],b[t*3],f),A->a.y+s.y*mx(a[t*3+1],b[t*3+1],f),A->a.z+s.z*mx(a[t*3+2],b[t*3+2],f));A->m.n[t]=norm(v(mx(c[t*3],d[t*3],f),mx(c[t*3+1],d[t*3+1],f),mx(c[t*3+2],d[t*3+2],f)));}
 vv_caixas(&A->m);}
/** andar sem escorregar: diga quantos metros ele já andou desde o começo do plano (o mesmo número que move o modelo) e o pé fica firme no chão. Ex.: float m=TEMPO*.9f; vv_anda(&A,m); ser(&A,x,z+m,...) */
static void vv_anda(Vivo*A,float metros){vv_pose(A,A->passo>0?metros/A->passo:metros);}
/** nado e voo de modelo sem poses. fase em ciclos (tempo x batidas por segundo), forca 1 = calmo. VV_PEIXE: tubarão (.6 por segundo) · VV_BALEIA: baleia-azul (.12) · VV_ASA: aguia (planando .25 com forca .3; batendo 1.6 com forca 1) e tartaruga (.35) · VV_SINO: agua-viva (.4). Chame como vv_pose */
enum{VV_PEIXE,VV_BALEIA,VV_ASA,VV_SINO};
static void vv_nada(Vivo*A,float fase,int modo,float forca){V a=v(1e9f,1e9f,1e9f),b=mul(a,-1);for(int i=0;i<A->m.nv;i++){V q=A->p0[i];a=v(fminf(a.x,q.x),fminf(a.y,q.y),fminf(a.z,q.z));b=v(fmaxf(b.x,q.x),fmaxf(b.y,q.y),fmaxf(b.z,q.z));}float L=b.z-a.z,zc=(a.z+b.z)*.5f,W=(b.x-a.x)*.5f,xc=(a.x+b.x)*.5f,H=b.y-a.y,w=fase*6.2831853f;
 #pragma omp parallel for
 for(int i=0;i<A->m.nv;i++){V q=A->p0[i],n=A->n0[i];float s=(q.z-zc)/(L*.5f);
  if(modo==VV_PEIXE||modo==VV_BALEIA){float e=(1-s)*.5f,am=L*forca*(.006f+.060f*e*e),f=w+2.4f*s,y=am*sinf(f),dd=(am*2.4f*cosf(f)-L*forca*.060f*e*sinf(f))/(L*.5f);if(modo==VV_PEIXE){q.x+=y;n=norm(v(n.x,n.y,n.z-dd*n.x));}else{q.y+=y*.85f;n=norm(v(n.x,n.y,n.z-dd*n.y));}}
  else if(modo==VV_ASA){float x=(q.x-xc)/W,lado=x<0?-1:1,u=fabsf(x),y0=(a.y+b.y)*.5f;for(int j=0;j<2;j++){float ini=j?.46f:.10f,g=forca*(j?.38f*sinf(w-1.0f):.52f*sinf(w))*ss(ini-.05f,ini+.07f,u)*lado,c=cosf(g),z=sinf(g),px=xc+lado*ini*W,X=q.x-px,Y=q.y-y0;if(u>ini-.05f){q.x=px+X*c-Y*z;q.y=y0+X*z+Y*c;n=v(n.x*c-n.y*z,n.x*z+n.y*c,n.z);}}q.y-=.07f*W*forca*sinf(w);}
  else{float h=(q.y-a.y)/H,si=ss(.74f,.84f,h),p_=.5f+.5f*sinf(w),ba=1-.16f*forca*p_*si;q.x=xc+(q.x-xc)*ba;q.z=zc+(q.z-zc)*ba;q.y+=H*.035f*forca*p_*si;float k=(1-h)*(1-h);q.x+=H*.07f*forca*k*sinf(w*.5f-h*5);q.z+=H*.05f*forca*k*cosf(w*.4f-h*4);}
  A->m.p[i]=q;A->m.n[i]=n;}
 vv_caixas(&A->m);}
/** dá vida a bicho sem poses: cauda balança, cabeça vira devagar, corpo respira; as patas ficam no chão. t = tempo em segundos, forca 1 = calmo, 2 = alerta. Chame como vv_pose */
static void vv_respira(Vivo*A,float t,float forca){float L=A->m.mx.z-A->m.mn.z;static V mn,mx_;mn=v(1e9f,1e9f,1e9f);mx_=mul(mn,-1);for(int i=0;i<A->m.nv;i++){V q=A->p0[i];mn=v(fminf(mn.x,q.x),fminf(mn.y,q.y),fminf(mn.z,q.z));mx_=v(fmaxf(mx_.x,q.x),fmaxf(mx_.y,q.y),fmaxf(mx_.z,q.z));}L=mx_.z-mn.z;float H=mx_.y-mn.y,zc=(mx_.z+mn.z)*.5f,r=sinf(t*1.3f);
 #pragma omp parallel for
 for(int i=0;i<A->m.nv;i++){V q=A->p0[i];float s=(q.z-zc)/(L*.5f),alto=ss(.25f,.50f,q.y/H),cau=ss(-.22f,-1,s)*ss(.18f,.40f,q.y/H),cab=ss(.35f,1,s)*ss(.30f,.5f,q.y/H),cor=(1-ss(.35f,.6f,fabsf(s)))*alto;
  q.x+=L*forca*(.050f*cau*cau*sinf(t*1.1f+s*3)+.022f*cab*sinf(t*.47f));q.y+=L*forca*(.010f*cau*sinf(t*.83f+s*2)+.008f*cab*sinf(t*.61f+1));q.x*=1+.010f*forca*cor*r;q.y*=1+.004f*forca*cor*r;A->m.p[i]=q;}
 vv_caixas(&A->m);}
/** ponto tocado, na pose de descanso: escama, trama e mancha presas ao corpo, sem escorregar quando ele anda */
static inline V vv_repouso(const Vivo*A,const MlToque*h){const int*x=A->m.ix+h->tri*3;return add(add(mul(A->p0[x[0]],1-h->u-h->v),mul(A->p0[x[1]],h->u)),mul(A->p0[x[2]],h->v));}
/** couro de dinossauro de perto: escamas em 2 tamanhos com sulco escuro, mancha larga e barro nas patas. Chame depois de ml_material. esc = metros da escama (.035 grande, .012 cabeça); pix = metros por pixel; barro 0..1 */
static inline void vv_couro(const Vivo*A,const MlPos*T,const MlToque*h,float esc,float pix,float barro,V cbarro,Mat*m,V*n){V q=vv_repouso(A,h);float vis=ss(esc*.36f,esc*.08f,pix),d2,id,e=esc*.16f;float man=fbm(mul(q,1.1f),4);m->cor=mul(m->cor,.72f+.56f*man);
 if(vis>0){V s=mul(q,1/esc);float a=mt_celula(s,&d2,&id),b=ss(0,.42f,d2-a);m->cor=mul(m->cor,mx(1,(.58f+.50f*b)*(.88f+.24f*id),vis));m->rug=cl(m->rug+vis*(.10f-.16f*b),.25f,1);
  #define VV_A(p) ({float u_,a_=mt_celula(mul(p,1/esc),&u_,0);ss(0,.5f,u_-a_);})
  float o=ss(0,.5f,d2-a);V g=v(VV_A(add(q,v(e,0,0)))-o,VV_A(add(q,v(0,e,0)))-o,VV_A(add(q,v(0,0,e)))-o);g=ml_fora(T,g);g=sub(g,mul(*n,dot(g,*n)));*n=norm(mad(*n,g,-.62f*vis));}
 if(barro>0){float y=q.y/(A->m.mx.y-A->m.mn.y),k=barro*ss(.30f,.02f,y+.16f*(fbm(mul(q,4),3)-.5f));m->cor=mixv(m->cor,cbarro,k*.85f);m->rug=mx(m->rug,.9f,k);}}
/** pele de gente e de bicho: um pouco de luz passa por dentro e avermelha a borda da sombra. Some ao resultado de ml_ilumina */
static inline V vv_pele(V cor,V n,V sol,V luz,float som){float c=dot(n,sol);return mul(had(had(cor,v(1,.42f,.26f)),luz),.16f*ss(-.45f,.05f,c)*ss(.55f,0,c)*(.35f+.65f*som));}

/** tecido de traje espacial de perto: dobras macias, trama e sujeira do uso. Só nas partes de pano (rug alta e sem metal). suja 0..1 escurece botas e joelhos; csuja = cor da poeira do lugar. Chame depois de ml_material */
static inline void vv_traje(const Vivo*A,const MlPos*T,const MlToque*h,float pix,float suja,V csuja,Mat*m,V*n){if(m->metal>.3f||m->rug<.6f)return;V q=vv_repouso(A,h);float H=A->m.mx.y-A->m.mn.y;
 #define VV_D(p) (.0075f*fbm(v((p).x*9,(p).y*26,(p).z*9),3)+.0022f*fbm(v((p).x*70,(p).y*70,(p).z*70),2)*ss(.008f,.002f,pix))
 float e=fmaxf(.0025f,pix*1.5f),o=VV_D(q);V g=v(VV_D(add(q,v(e,0,0)))-o,VV_D(add(q,v(0,e,0)))-o,VV_D(add(q,v(0,0,e)))-o);g=ml_fora(T,mul(g,1/e));g=sub(g,mul(*n,dot(g,*n)));*n=norm(sub(*n,mul(g,.9f)));
 float t=ss(.0016f,.0004f,pix);if(t>0)m->cor=mul(m->cor,1+t*.10f*(sinf(q.y*5200)*sinf((q.x+q.z)*5200)));float man=fbm(mul(q,5),4);m->cor=mul(m->cor,.84f+.26f*man);float y=(q.y-A->m.mn.y)/H,k=suja*(.85f*ss(.34f,.02f,y+.14f*(man-.5f))+.18f*ss(.45f,.7f,man));m->cor=mixv(m->cor,csuja,cl(k,0,.9f));}
/** água-viva: corpo de gelatina. atras = cor do que está atrás dela (calcule com o raio seguindo em frente). Mais opaca na borda, com brilho próprio leve */
static inline V vv_gelatina(V atras,V n,V d,V cor,V luz){float f=1-fabsf(dot(n,d)),a=cl(.10f+.75f*f*f*f,0,.9f);return add(mul(atras,1-a),mul(had(cor,luz),a*(.55f+.45f*fmaxf(n.y,0))));}

/** ao longe a forração pronta acaba; esta cor no chão faz a mata continuar até o fundo. Use na cor do chão: a.cor=vg_longe(a.cor,x,z,distância) */
static inline V vg_longe(V c,float x,float z,float t){float k=.30f+.70f*ss(7,20,t),m=fbm(v(x*.9f,2,z*.9f),4),f=noise(v(x*7,5,z*7));return mixv(c,mul(mixv(v(.050f,.085f,.022f),v(.110f,.135f,.040f),m),.65f+.7f*f),k*.9f);}

// ---- MATA CHEIA: o segredo é a soma de camadas. Chão sem buraco, planta baixa encostando uma na outra, arbusto, árvore e, no fundo, foto de mata
enum{VG_MATA,VG_ANTIGA,VG_BEIRA}; // mata de hoje · tempo dos dinossauros (samambaia, pinheiro e folha larga; sem capim nem flor) · beira de lago ou rio
typedef struct{MlPos P;const Malha*M;V c;float R;int id;}VgPe;typedef struct{int nx,nz,n;float x0,z0,cel;int*ini,*it;float*alto;VgPe*pe;}VgGrade;
typedef struct{Malha*m;MlCampo c[4];int n;VgGrade g[4];}Mata; // c[0] forração, c[1] planta baixa, c[2] arbusto, c[3] árvore
static const char*VG_N[]={"samambaia","samambaia-2","trevo","urtiga","grama","grama-2","mato","moita","arbusto-2","arbusto-3","pachira","pinheiro","arvore-copa","arvore-grande","calateia"};
enum{VG_SAM,VG_SAM2,VG_TRE,VG_URT,VG_GR,VG_GR2,VG_MAT,VG_MOI,VG_AR2,VG_AR3,VG_PAC,VG_PIN,VG_COP,VG_GRA,VG_CAL,VG_Q};
/** alt(x,z) = altura do chão; devolva -9 onde nada deve nascer (água, trilha, lugar da câmera, embaixo do bicho). arv(x,z) = a mesma coisa só para as árvores (0 = usa alt). cheio 1 = mata fechada */
static Mata vg_mata(int tipo,float(*alt)(float,float),float(*arv)(float,float),float cheio,int sem){Mata M;memset(&M,0,sizeof M);M.m=calloc(VG_Q,sizeof(Malha));if(!arv)arv=alt;int us=tipo==VG_ANTIGA?((1<<VG_SAM)|(1<<VG_SAM2)|(1<<VG_MAT)|(1<<VG_MOI)|(1<<VG_AR2)|(1<<VG_AR3)|(1<<VG_PAC)|(1<<VG_PIN)|(1<<VG_COP)|(1<<VG_GRA)|(1<<VG_CAL)):(1<<VG_Q)-1;for(int i=0;i<VG_Q;i++)if(us>>i&1)ml_abre(&M.m[i],VG_N[i]);
 #define VG(i) &M.m[VG_##i]
 if(tipo==VG_ANTIGA){M.c[0]=(MlCampo){{VG(MAT),VG(MOI),VG(SAM)},{.50f,.30f,.20f},3,.42f,.95f*cheio,.8f,1.6f,13,sem+11,alt};M.c[1]=(MlCampo){{VG(SAM),VG(SAM2),VG(CAL),VG(AR3)},{.46f,.34f,.10f,.10f},4,.85f,.95f*cheio,1.1f,2.6f,30,sem+23,alt};M.c[2]=(MlCampo){{VG(AR2),VG(AR3),VG(PAC),VG(SAM2)},{.32f,.30f,.18f,.20f},4,2.1f,.86f*cheio,1.2f,2.7f,70,sem+37,alt};M.c[3]=(MlCampo){{VG(PIN),VG(COP),VG(GRA)},{.56f,.24f,.20f},3,8.5f,.90f*cheio,1.1f,2.2f,170,sem+53,arv};}
 else if(tipo==VG_MATA){M.c[0]=(MlCampo){{VG(TRE),VG(MAT),VG(GR),VG(MOI)},{.34f,.26f,.22f,.18f},4,.36f,.95f*cheio,.8f,1.6f,12,sem+11,alt};M.c[1]=(MlCampo){{VG(SAM),VG(SAM2),VG(URT),VG(GR2)},{.36f,.28f,.18f,.18f},4,.60f,.92f*cheio,.8f,1.9f,26,sem+23,alt};M.c[2]=(MlCampo){{VG(AR2),VG(AR3),VG(PAC)},{.42f,.36f,.22f},3,1.9f,.84f*cheio,1.1f,2.4f,70,sem+37,alt};M.c[3]=(MlCampo){{VG(GRA),VG(COP),VG(PIN)},{.38f,.42f,.20f},3,9,.90f*cheio,.9f,1.6f,170,sem+53,arv};}
 else{M.c[0]=(MlCampo){{VG(GR),VG(GR2),VG(MAT),VG(TRE)},{.38f,.30f,.18f,.14f},4,.30f,.95f*cheio,.7f,1.5f,15,sem+11,alt};M.c[1]=(MlCampo){{VG(GR2),VG(SAM),VG(URT),VG(MOI)},{.40f,.22f,.20f,.18f},4,.70f,.85f*cheio,.8f,1.7f,32,sem+23,alt};M.c[2]=(MlCampo){{VG(AR2),VG(AR3),VG(SAM2)},{.44f,.40f,.16f},3,1.8f,.86f*cheio,1.0f,2.5f,80,sem+37,alt};M.c[3]=(MlCampo){{VG(GRA),VG(COP),VG(PIN)},{.36f,.50f,.14f},3,8,.94f*cheio,.8f,1.5f,190,sem+53,arv};}
 M.n=4;return M;}
static const char*VG_R[]={"coral-vermelho","coral-galhos","coral-mesa","coral-leque","coral-dedos","coral-couve","coral-cerebro"}; // recife
/** recife de coral cheio, para o fundo do mar: use como a mata (vg_planta, vg_raio, vg_sol). alt = altura do fundo, -99 onde nada nasce. A cor de cada coral muda com vg_coral */
static Mata vg_recife(float(*alt)(float,float),float cheio,int sem){Mata M;memset(&M,0,sizeof M);M.m=calloc(7,sizeof(Malha));for(int i=0;i<7;i++)ml_abre(&M.m[i],VG_R[i]);Malha*m=M.m;
 M.c[0]=(MlCampo){{m+1,m+5,m+4,m+6},{.37f,.30f,.27f,.06f},4,.52f,.85f*cheio,.5f,1.3f,16,sem+11,alt};M.c[1]=(MlCampo){{m+2,m+3,m+0,m+6},{.40f,.27f,.26f,.07f},4,1.25f,.80f*cheio,.7f,1.8f,34,sem+23,alt};M.c[2]=(MlCampo){{m+2,m+6,m+4},{.50f,.18f,.32f},3,3.1f,.62f*cheio,1.6f,3.2f,60,sem+37,alt};M.n=3;return M;}
/** tinge cada coral com uma cor viva sorteada pelo lugar dele. vivo 1 = saudável, 0 = branqueado */
static inline V vg_coral(V c,V lugar,float vivo){static const V P_[6]={{1.35f,.62f,.42f},{1.25f,.95f,.40f},{.95f,.52f,1.10f},{.62f,1.05f,.62f},{1.30f,.55f,.72f},{.60f,.82f,1.15f}};float k=h01((int)floorf(lugar.x*31),(int)floorf(lugar.z*31),7);V t=P_[(int)(k*5.999f)];float y=.3f*c.x+.55f*c.y+.15f*c.z;return mixv(v(y*1.5f+.20f,y*1.5f+.20f,y*1.5f+.19f),had(mixv(v(y,y,y),c,.55f),t),vivo);}
/** põe um modelo na lista da grade */
static inline void vg_poe(VgPe*e,const Malha*M,MlPos P,int id){e->M=M;e->P=P;e->id=id;V c=mul(add(M->mn,M->mx),.5f);e->R=len(sub(M->mx,c))*P.e;e->c=add(P.o,mul(ml_fora(&P,c),P.e));}
/** organiza G->pe[0..n] em casas de tamanho cel, de (cx,cz) até m metros para cada lado */
static void vg_grade(VgGrade*G,float cel,float cx,float cz,float m){free(G->ini);free(G->it);free(G->alto);G->cel=cel;G->x0=cx-m;G->z0=cz-m;G->nx=G->nz=(int)(2*m/G->cel)+1;int N=G->nx*G->nz;G->ini=calloc(N+1,4);G->it=0;G->alto=malloc(N*4);for(int i=0;i<N;i++)G->alto[i]=-1e9f;
 for(int v_=0;v_<2;v_++){if(v_){int s=0;for(int i=0;i<=N;i++){int t=G->ini[i];G->ini[i]=s;s+=t;}G->it=malloc((s+1)*4);}int*w=v_?malloc(N*4):0;if(v_)memcpy(w,G->ini,N*4);
  for(int e=0;e<G->n;e++){const VgPe*E=&G->pe[e];float r=E->R*.92f;if(E->M->mx.y-E->M->mn.y>12){V h=mul(sub(E->M->mx,E->M->mn),.5f*E->P.e);r=hypotf(h.x,h.z);}int a=(int)((E->c.x-r-G->x0)/G->cel),b=(int)((E->c.x+r-G->x0)/G->cel),c=(int)((E->c.z-r-G->z0)/G->cel),d=(int)((E->c.z+r-G->z0)/G->cel);a=a<0?0:a;c=c<0?0:c;b=b>=G->nx?G->nx-1:b;d=d>=G->nz?G->nz-1:d;for(int j=c;j<=d;j++)for(int i=a;i<=b;i++){int o=j*G->nx+i;if(v_)G->it[w[o]++]=e;else{G->ini[o]++;G->alto[o]=fmaxf(G->alto[o],E->P.o.y+E->M->mx.y*E->P.e*1.06f);}}}
  free(w);}}
/** planta a mata em volta de (cx,cz). Chame UMA vez por plano, no começo dele e fora do laço paralelo, com os bichos já no lugar: assim nenhuma planta some nem aparece no meio do plano */
static void vg_planta(Mata*F,float cx,float cz){for(int k=0;k<F->n;k++){const MlCampo*C=&F->c[k];VgGrade*G=&F->g[k];free(G->pe);int q=(int)(C->longe/C->cel)+1,I0=(int)floorf(cx/C->cel),J0=(int)floorf(cz/C->cel),cap=(2*q+1)*(2*q+1);G->pe=malloc(cap*sizeof(VgPe));G->n=0;
  for(int j=-q;j<=q;j++)for(int i=-q;i<=q;i++){if(i*i+j*j>q*q)continue;MlPos P;const Malha*M;if(!ml_planta(C,I0+i,J0+j,&P,&M)||P.o.y<-50)continue;vg_poe(&G->pe[G->n++],M,P,0);}
  vg_grade(G,C->cel*1.25f,cx,cz,C->longe+C->cel*2);}}
/** anda de casa em casa e só testa a planta que está no caminho, na altura do raio */
static float vg_camada(const VgGrade*G,V p,V d,float tm,MlPos*T,const Malha**M,MlToque*h,int qualquer){float X=(p.x-G->x0)/G->cel,Z=(p.z-G->z0)/G->cel,dx=d.x/G->cel,dz=d.z/G->cel,t0=0,t1=tm,m=-1;if(fabsf(dx)<1e-7f)dx=1e-7f;if(fabsf(dz)<1e-7f)dz=1e-7f;{float a=-X/dx,b=(G->nx-X)/dx,c=-Z/dz,e=(G->nz-Z)/dz;t0=fmaxf(t0,fmaxf(fminf(a,b),fminf(c,e)));t1=fminf(t1,fminf(fmaxf(a,b),fmaxf(c,e)));}if(t0>=t1)return -1;
 int i=(int)(X+dx*(t0+1e-4f)),j=(int)(Z+dz*(t0+1e-4f));i=i<0?0:i>=G->nx?G->nx-1:i;j=j<0?0:j>=G->nz?G->nz-1:j;int si=dx>0?1:-1,sj=dz>0?1:-1,ja[8],nj=0;for(int k=0;k<8;k++)ja[k]=-1;float ti=(i+(dx>0)-X)/dx,tj=(j+(dz>0)-Z)/dz,t=t0;
 for(;;){float tf=fminf(ti,tj),te=fminf(tf,t1);int o=j*G->nx+i;if(fminf(p.y+d.y*t,p.y+d.y*te)<G->alto[o])for(int k=G->ini[o];k<G->ini[o+1];k++){int e=G->it[k],v_=0;for(int u=0;u<8;u++)if(ja[u]==e){v_=1;break;}if(v_)continue;ja[nj++&7]=e;const VgPe*E=&G->pe[e];V q=sub(E->c,p);float b=dot(q,d);if(b<-E->R||dot(q,q)-b*b>E->R*E->R||(m>0&&b-E->R>m))continue;MlToque g;float r=ml_anda(E->M,&E->P,p,d,m>0?m:tm,&g,qualquer);if(r>0){m=r;if(qualquer)return r;*T=E->P;*M=E->M;g.id=E->id;if(h)*h=g;}}
  if((m>0&&m<=tf)||tf>=t1)return m;t=tf;if(ti<tj){i+=si;ti+=si/dx;if(i<0||i>=G->nx)return m;}else{j+=sj;tj+=sj/dz;if(j<0||j>=G->nz)return m;}}}
/** planta mais perto no raio, ou -1 */
static float vg_raio(const Mata*F,V p,V d,float tm,MlPos*T,const Malha**M,MlToque*h){float t=-1;for(int k=0;k<F->n;k++){float r=vg_camada(&F->g[k],p,d,t>0?t:tm,T,M,h,0);if(r>0)t=r;}return t;}
/** 1 = o sol chega, 0 = tapado. alcance em metros para a planta baixa; as árvores contam sempre */
static int vg_sol(const Mata*F,V p,V l,float alcance){MlPos T;const Malha*M;for(int k=F->n-1;k>=0;k--)if(vg_camada(&F->g[k],p,l,k==3?40:k==2?fminf(alcance,7):fminf(alcance,2.5f),&T,&M,0,1)>0)return 0;return 1;}
#endif
