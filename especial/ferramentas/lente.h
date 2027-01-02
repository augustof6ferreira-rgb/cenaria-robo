// lente.h — direção e lente de cinema: câmera com peso, tremor de impacto, filtros de cor prontos, clarão de lente, halo de filme, prisma, maquete, poeira na frente da lente e exposição que se adapta.
// Inclua DEPOIS de materiais.h, camera.h e natural.h. Tudo começa com le_. Exemplo de tudo: videos/modelo-lente/cena.c
// Ordem no fim do quadro: bordas -> nt_luz -> mt_foco -> nt_movimento -> le_poeira -> le_maquete -> le_clarao -> le_halo -> le_prisma -> mt_final(filtro)
#ifndef LENTE_H
#define LENTE_H
// ---------------------------------------------------------------- 1. CÂMERA COM PESO
/** arranca e freia como câmera pesada em trilho, sem parar de vez nas pontas (o corte fica vivo). sai e chega = parte do plano gasta acelerando e freando (.25 e .40 é o comum; .05 e .5 = corte que já entra andando). Use no lugar do e dos movimentos cm_ */
static inline float le_rampa_(float e,float sai,float chega){sai=fmaxf(sai,.001f);chega=fmaxf(chega,.001f);float s=sai+chega;if(s>1){sai/=s;chega/=s;}float vm=1/(1-.5f*(sai+chega)); // velocidade em rampa cosseno: sobe, mantém, desce
 if(e<sai)return vm*.5f*(e-sai/MT_PI*sinf(MT_PI*e/sai));if(e<=1-chega)return vm*(e-.5f*sai);float x=1-e;return 1-vm*.5f*(x-chega/MT_PI*sinf(MT_PI*x/chega));}
static inline float le_peso(float e,float sai,float chega){e=cl(e,0,1);return mx(e,le_rampa_(e,sai,chega),.86f);}
/** tremor de impacto: some sozinho em dur segundos. t = segundos desde a pancada; forca .004 leve, .015 forte. Chame depois de cm_mao */
static inline void le_treme(Cam*c,float t,float dur,float forca){if(t<0||t>dur)return;float a=forca*(1-t/dur)*(1-t/dur),D=len(sub(c->al,c->P));c->al=add(c->al,mul(v(noise(v(t*17,1,3))-.5f,noise(v(t*19,7,3))-.5f,0),2*a*D));c->giro+=(noise(v(t*13,9,3))-.5f)*a*1.6f;}
// ---------------------------------------------------------------- 2. FILTROS: entram no último número do mt_final. A emoção da fala escolhe; 2 ou 3 por vídeo, um deles dominante
//                               expo  brilho contr. satura  sombra (tinge)       luz (tinge)        vinheta grão
static const Cor LE_EPICO  ={1,.11f,1.12f,1.08f,{.84f,1.00f,1.14f},{1.10f,1.00f,.88f},.28f,.010f}; // sombra azul-petróleo e luz laranja: o visual de cinema de aventura
static const Cor LE_DOURADO={1,.14f,1.02f,1.12f,{1.02f,.97f,.92f},{1.12f,1.01f,.84f},.24f,.010f};   // fim de tarde, origem da vida, esperança
static const Cor LE_NOITE  ={1,.10f,1.10f,.82f,{.78f,.94f,1.22f},{.92f,1.00f,1.10f},.34f,.013f};    // luar, silêncio, solidão
static const Cor LE_TENSAO ={1,.08f,1.18f,.62f,{.94f,1.02f,1.02f},{1.03f,1.01f,.95f},.38f,.014f};   // cor lavada e contraste duro: perigo, catástrofe
static const Cor LE_GELO   ={1,.13f,1.04f,.80f,{.90f,1.00f,1.10f},{.96f,1.01f,1.06f},.20f,.008f};   // Europa, Encélado, era do gelo
static const Cor LE_CALOR  ={1,.16f,1.10f,1.12f,{1.10f,.94f,.84f},{1.12f,.98f,.80f},.30f,.011f};    // Vênus, lava, perto do Sol
static const Cor LE_ARQUIVO={1,.10f,.94f,.58f,{1.06f,1.00f,.90f},{1.05f,1.01f,.90f},.36f,.022f};    // imagem antiga: recriação de caso ou de missão dos anos 60 e 70
static const Cor LE_SONHO  ={1,.24f,.94f,1.02f,{1.02f,.98f,1.08f},{1.05f,1.00f,.98f},.18f,.008f};   // macio e luminoso: imaginação, "e se"
/** passa de um filtro para outro sem corte (ex.: LE_DOURADO para LE_TENSAO quando a ameaça aparece). k = 0..1 */
static inline Cor le_entre(Cor a,Cor b,float k){k=ss(0,1,k);Cor c={mx(a.expo,b.expo,k),mx(a.brilho,b.brilho,k),mx(a.contraste,b.contraste,k),mx(a.satura,b.satura,k),mixv(a.sombra,b.sombra,k),mixv(a.luz,b.luz,k),mx(a.vinheta,b.vinheta,k),mx(a.grao,b.grao,k)};return c;}
/** o olho da câmera se acostuma: sai do claro para o escuro (ou o contrário) em dur segundos. Devolve o número que multiplica c.expo. de = exposição no começo (.5 estourado, 1.6 escuro demais) */
static inline float le_adapta(float t,float dur,float de){return mx(de,1,1-expf(-3.2f*fmaxf(t,0)/dur));}
// ---------------------------------------------------------------- 3. LENTE
/** onde um ponto da cena cai na tela (pixels). Devolve 0 se está atrás da câmera. Use com o sol: le_tela(cam, mad(cam.P,SOL,1e5), ...) */
static inline int le_tela(const NtCam*c,V p,int W,int H,float*x,float*y){V d=sub(p,c->P);float z=dot(d,c->F);if(z<=0)return 0;*x=W*.5f+dot(d,c->R)/(z*c->px);*y=H*.5f-dot(d,c->U)/(z*c->px);return 1;}
/** quanto da fonte de luz está descoberta (0 a 1): olha a profundidade em volta do ponto. longe = distância que conta como céu */
static inline float le_visivel(const float*z,int W,int H,float x,float y,float raio,float longe){int n=0,s=0;for(int k=0;k<48;k++){float r=raio*sqrtf((k+.5f)/48),a=k*2.3999632f;int X=x+r*cosf(a),Y=y+r*sinf(a);if(X<0||Y<0||X>=W||Y>=H)continue;n++;if(!(z[Y*W+X]>0)||z[Y*W+X]>=longe)s++;}return n?(float)s/n*fminf(1,n/24.f):0;}
/** CLARÃO DE LENTE: risco horizontal azulado de lente anamórfica, brilho em volta e reflexos que atravessam o centro. x, y = a luz na tela; forca .4 discreto, 1 forte; vis = le_visivel. Só com sol, estrela ou farol de verdade no quadro ou na beira dele. Suma aos poucos, nunca pisque */
static void le_clarao(float*im,int W,int H,float x,float y,V cor,float forca,float vis){float fora=fmaxf(fmaxf(-x,x-W),fmaxf(-y,y-H))/W;forca*=vis*(1-ss(0,.22f,fora));if(forca<.004f)return;float cx=W*.5f,cy=H*.5f,vx=cx-x,vy=cy-y;static const float G[6][3]={{.45f,.030f,.55f},{.72f,.058f,.35f},{1.28f,.040f,.50f},{1.55f,.105f,.22f},{1.85f,.024f,.70f},{2.15f,.150f,.14f}};static const V GC[6]={{.5f,.9f,1},{.4f,1,.7f},{1,.7f,.4f},{.5f,.7f,1},{1,.5f,.6f},{.6f,.8f,1}};
 #pragma omp parallel for
 for(int j=0;j<H;j++)for(int i=0;i<W;i++){float dx=(i-x)/W,dy=(j-y)/W,r2=dx*dx+dy*dy;V s=mul(cor,5.f/(1+r2*r2*3e7f)+.075f/(1+r2*260)+.018f*expf(-r2*9));float ri=expf(-fabsf(dy)*260)*expf(-fabsf(dx)*2.6f)+.35f*expf(-fabsf(dy)*60)*expf(-fabsf(dx)*4.5f);s=add(s,mul(v(.30f,.55f,1),.13f*ri));
  for(int k=0;k<6;k++){float gx=(i-(x+vx*G[k][0]))/W,gy=(j-(y+vy*G[k][0]))/W,d=sqrtf(gx*gx+gy*gy)/G[k][1];if(d<1.1f)s=add(s,mul(GC[k],.020f*G[k][2]*ss(1.08f,.90f,d)*(.45f+.55f*d*d)));}
  float*p=im+(size_t)(j*W+i)*3;p[0]+=s.x*forca;p[1]+=s.y*forca;p[2]+=s.z*forca;}}
/** HALO DE FILME: borda avermelhada e macia em volta do que é muito claro, como em película. forca .15 a .35 */
static void le_halo(float*im,int W,int H,float forca){int w=W/4,h=H/4;size_t n=(size_t)w*h*3;float*q=(float*)calloc(n,4),*t=(float*)malloc(n*4);
 #pragma omp parallel for
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){float m=0;for(int j=0;j<4;j++)for(int i=0;i<4;i++){float*p=im+(size_t)((y*4+j)*W+x*4+i)*3,l=.3f*p[0]+.59f*p[1]+.11f*p[2];if(l>0&&l<1e5f)m+=fminf(l,6)*ss(.9f,2.2f,l);}m/=16;float*o=q+(size_t)(y*w+x)*3;o[0]=m;o[1]=m*.30f;o[2]=m*.10f;}
 mt_borra(q,t,w,h,W/540.f*2.4f);
 #pragma omp parallel for
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){float fx=cl((x+.5f)/4-.5f,0,w-1.001f),fy=cl((y+.5f)/4-.5f,0,h-1.001f);int a=fx,b=fy;fx-=a;fy-=b;for(int k=0;k<3;k++){const float*A=q+(size_t)(b*w+a)*3+k,*B=A+w*3;im[(size_t)(y*W+x)*3+k]+=forca*((A[0]*(1-fx)+A[3]*fx)*(1-fy)+(B[0]*(1-fx)+B[3]*fx)*fy);}}
 free(q);free(t);}
/** PRISMA: as cores se separam só perto da borda do quadro, como em lente de verdade. forca .0012 discreto (comum), .004 impacto ou tontura; curva = .02 deixa a borda levemente abaulada (0 = reta) */
static void le_prisma(float*im,int W,int H,float forca,float curva){size_t n=(size_t)W*H*3;float*o=(float*)malloc(n*4);memcpy(o,im,n*4);
 #pragma omp parallel for
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){float dx=(x+.5f-W*.5f)/H,dy=(y+.5f-H*.5f)/H,r2=(dx*dx+dy*dy)*3.1f;for(int k=0;k<3;k++){float e=(1+curva*(r2-1))*(1+(k-1)*forca*r2),X=cl(W*.5f+dx*e*H-.5f,0,W-1.001f),Y=cl(H*.5f+dy*e*H-.5f,0,H-1.001f);int a=X,b=Y;float fx=X-a,fy=Y-b;const float*A=o+(size_t)(b*W+a)*3+k,*B=A+(size_t)W*3;im[(size_t)(y*W+x)*3+k]=(A[0]*(1-fx)+A[3]*fx)*(1-fy)+(B[0]*(1-fx)+B[3]*fx)*fy;}}
 free(o);}
/** MAQUETE (tilt-shift): só uma faixa horizontal fica nítida; cidade, planeta ou cratera viram miniatura. meio = altura da faixa na tela (0 em cima, 1 embaixo), faixa = metade da altura nítida, maxr = desfoque em pixels (9*W/1080). No máximo 1 plano por vídeo, sem legenda importante na parte borrada */
static void le_maquete(float*im,int W,int H,float meio,float faixa,float maxr){float*z=(float*)malloc((size_t)W*H*4);
 #pragma omp parallel for
 for(int y=0;y<H;y++){float d=fabsf((y+.5f)/H-meio),k=ss(faixa,faixa+.38f,d);for(int x=0;x<W;x++)z[(size_t)y*W+x]=1/fmaxf(1-k*.98f,.02f);}
 mt_foco(im,z,W,H,1,maxr*1.02f,maxr);free(z);}
/** POEIRA NA FRENTE DA LENTE: grãos grandes e desfocados que passam perto da câmera e dão profundidade. Presos no mundo: a câmera anda e eles correm. caixa = metros em volta da câmera (2 a 4), n = 400 (discreto) a 2500 (neve), cor = luz deles, deriva = vento em metros por segundo.
    Onde usar: ar com pó ou neve, mata, fundo do mar (neve marinha), perto de cometa. No vácuo limpo, NÃO */
static void le_poeira(float*im,const float*z,int W,int H,const NtCam*c,float t,float caixa,int n,V cor,V deriva){for(int k=0;k<n;k++){V q=v(h01(k,1,77),h01(k,2,77),h01(k,3,77));q=add(mul(q,caixa),mul(deriva,t*(.7f+.6f*h01(k,4,77))));q=add(q,mul(v(sinf(t*.6f+k),sinf(t*.5f+k*1.7f),cosf(t*.4f+k)),.02f*caixa));V r=sub(q,c->P);r=v(r.x-caixa*floorf(r.x/caixa+.5f),r.y-caixa*floorf(r.y/caixa+.5f),r.z-caixa*floorf(r.z/caixa+.5f));
  float d=dot(r,c->F);if(d<caixa*.07f)continue;float x=W*.5f+dot(r,c->R)/(d*c->px),y=H*.5f-dot(r,c->U)/(d*c->px),sorte=h01(k,5,77),tam=.0007f+.0030f*sorte*sorte*sorte,R=tam/(d*c->px)+W*.0042f*(.35f/d),a=.62f*ss(caixa*.5f,caixa*.36f,d)*ss(caixa*.07f,caixa*.13f,d)/(1+R*R*1e-3f*(1080.f/W)*(1080.f/W));if(R>W*.05f)R=W*.05f;if(R<W*.0011f)R=W*.0011f;if(a<.002f)continue;
  float vv=(.7f+.6f*h01(k,4,77))/(120*d*c->px),mxx=dot(deriva,c->R)*vv,myy=-dot(deriva,c->U)*vv,L2=mxx*mxx+myy*myy+1e-6f,L=sqrtf(L2);a*=(.55f+.45f*h01(k,6,77))/(1+.35f*L/R);int bx=fabsf(mxx)+1,by=fabsf(myy)+1; // risco de meio quadro, como no obturador
  int x0=x-R-bx,x1=x+R+bx+1,y0=y-R-by,y1=y+R+by+1;for(int j=y0<0?0:y0;j<y1&&j<H;j++)for(int i=x0<0?0:x0;i<x1&&i<W;i++){size_t o=(size_t)j*W+i;if(z[o]>0&&z[o]<d)continue;float g=cl(((i-x)*mxx+(j-y)*myy)/L2,-.5f,.5f),e=hypotf(i-x-g*mxx,j-y-g*myy)/R,m=a*ss(1,.12f,e);for(int u=0;u<3;u++)im[o*3+u]+=m*(u==0?cor.x:u==1?cor.y:cor.z);}}}
#endif
