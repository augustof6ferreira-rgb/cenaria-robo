// fogo.h — calor, lava, metal em brasa, faíscas, fumaça e vapor. Inclua DEPOIS de materiais.h. Tudo começa com fg_.
#ifndef FOGO_H
#define FOGO_H
// ---- COR DO CALOR (corpo negro): 800 K vermelho quase apagado · 1100 vermelho vivo · 1300 laranja · 1500 amarelo · 3000+ branco quente
/** brilho e cor de algo a T kelvin. A diferença real entre 900 e 1500 K é de dezenas de milhares de vezes; aqui foi comprimida para caber na tela */
static inline V fg_corpo_negro(float T){if(T<650)return v(0,0,0);float k=1/T-1/1500.f;V c=v(7.6f*expf(-9100*k),1.62f*expf(-11900*k),.20f*expf(-16500*k));c.z+=.020f*c.x*c.x/(1+.25f*c.x);c.y+=.010f*c.x*c.x/(1+.2f*c.x);float m=fmaxf(c.x,fmaxf(c.y,c.z));if(m>16)c=mul(c,16/m);return mul(c,ss(650,820,T));}
/** ESFRIA: temperatura depois de t segundos. fino = espessura (m): borda e lasca finas esfriam antes do miolo */
static inline float fg_esfria(float T0,float Tar,float t,float fino){return Tar+(T0-Tar)*expf(-t*.055f/fmaxf(fino,.004f));}
/** TREMULA: luz de fogo variando perto de 8 vezes por segundo. Fique entre 0,85 e 1,15: mais que isso cansa a vista e parece defeito */
static inline float fg_tremula(float t,int seed){return 1+.22f*(noise(v(t*8,seed*3.7f,1))-.5f)+.16f*(noise(v(t*2.3f,seed*5.1f,9))-.5f);}
/** lâmpada feita por algo quente: ilumina de verdade o que está em volta */
static inline Lamp fg_luz(V p,float T,float forca){V c=fg_corpo_negro(T);float m=fmaxf(c.x,1e-3f);Lamp l={p,v(0,1,0),-1,mul(v(1,c.y/m*1.15f+.03f,c.z/m+.01f),forca)};return l;}
/** BRASA: carvão que acende quando o ar passa. Devolve a temperatura */
static inline float fg_brasa(V p,float t){float a=noise(v(p.x*9,p.y*9,p.z*9)),r=.5f+.5f*sinf(t*1.7f+a*11)*noise(v(p.x*2+t*.4f,p.y*2,p.z*2));return 680+620*ss(.45f,.85f,a)*(.45f+.75f*r);}
// ---- TURBULÊNCIA: redemoinho sem buracos nem acúmulos (rotacional do ruído). Some à posição antes de ler a densidade
static inline V fg_giro(V p){float e=.09f;
 #define FG_N(q,k) noise(add(q,v(k*17.3f,k*5.1f,k*9.7f)))
 float a=(FG_N(v(p.x,p.y+e,p.z),3)-FG_N(v(p.x,p.y-e,p.z),3)-FG_N(v(p.x,p.y,p.z+e),2)+FG_N(v(p.x,p.y,p.z-e),2)),b=(FG_N(v(p.x,p.y,p.z+e),1)-FG_N(v(p.x,p.y,p.z-e),1)-FG_N(v(p.x+e,p.y,p.z),3)+FG_N(v(p.x-e,p.y,p.z),3)),c=(FG_N(v(p.x+e,p.y,p.z),2)-FG_N(v(p.x-e,p.y,p.z),2)-FG_N(v(p.x,p.y+e,p.z),1)+FG_N(v(p.x,p.y-e,p.z),1));return mul(v(a,b,c),.5f/e);}
/** FUMAÇA subindo de um ponto: densidade em q. alt = até onde sobe, larg = largura na base, vel = m/s. Passe o resultado para mt_vapor (já faz 1 - exp(-d)) */
static inline float fg_fumaca(V q,V base,float alt,float larg,float vel,float t){float h=(q.y-base.y)/alt;if(h<-.03f||h>1)return 0;float w=larg*(1+3.2f*h),y=q.y-base.y;float x=q.x-base.x-.35f*alt*h*h-.10f*w*sinf(y*3-t*1.3f),z=q.z-base.z-.10f*w*cosf(y*2.6f-t*1.1f),g=(x*x+z*z)/(w*w);if(g>4.5f)return 0;V p=v(q.x/larg*.55f,(q.y-t*vel)/larg*.42f,q.z/larg*.55f);p=mad(p,fg_giro(mul(p,.7f)),.42f);float n=fbm(p,4);return expf(-g*1.1f)*cl((n-.36f-.10f*h)*4.6f,0,1)*ss(-.03f,.06f,h)*ss(1,.55f,h);}
/** TÊMPERA: algo quente que toca a água. s = segundos desde o toque; devolve a temperatura (800 a 40 graus C) e em *vapor quanto vapor sai (0..1) */
static inline float fg_tempera(float s,float*vapor){float T=s<0?1073:313+760*expf(-s*1.15f);if(vapor)*vapor=s<0?0:ss(0,.25f,s)*expf(-s*.55f);return T;}
// ---- AR TREMENDO em cima do quente. Cada foco: x, y = centro na tela, r = raio, f = força (pixels; 3 a 7 em 1080 de largura)
typedef struct{float x,y,r,f;}Foco;
static void fg_ar_quente(float*im,int W,int H,const Foco*F,int n,float t){float*o=(float*)malloc((size_t)W*H*12);
 #pragma omp parallel for schedule(dynamic,16)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){float a=0;for(int i=0;i<n;i++){float dx=(x-F[i].x)/F[i].r,dy=(y-F[i].y)/(F[i].r*(y<F[i].y?2.1f:.55f));float g=1-dx*dx-dy*dy;if(g>0)a=fmaxf(a,F[i].f*g*g);}
  int j=(y*W+x)*3;if(a<.05f){o[j]=im[j];o[j+1]=im[j+1];o[j+2]=im[j+2];continue;}
  float k=W/1080.f,u=x/(k*46),w=y/(k*62)+t*5.2f,X=cl(x+a*(noise(v(u,w,t*1.1f))-.5f)*2+a*.6f*(noise(v(u*2.7f,w*2.2f,t*1.9f))-.5f),0,W-1.01f),Y=cl(y+a*.7f*(noise(v(u+31,w,t*1.1f))-.5f)*2,0,H-1.01f);int i=X,l=Y;X-=i;Y-=l;for(int c=0;c<3;c++)o[j+c]=(im[(l*W+i)*3+c]*(1-X)+im[(l*W+i+1)*3+c]*X)*(1-Y)+(im[((l+1)*W+i)*3+c]*(1-X)+im[((l+1)*W+i+1)*3+c]*X)*Y;}
 memcpy(im,o,(size_t)W*H*12);free(o);}
// ---- FAÍSCAS: saem, caem, batem no chão e pulam, esfriam no caminho e deixam rastro (obturador de 1/30 s)
typedef struct{V p,dir;float abre,vmin,vmax,vida,grav,T;int n,seed;}Jato; // abre = 0 reto .. 1 para todo lado; n = quantas no ar
/** posição e temperatura da faísca i no tempo t. chao(x,z) = altura do chão. Mesmo resultado em qualquer máquina e em qualquer quadro */
static inline int fg_faisca(const Jato*J,int i,float t,float(*chao)(float,float),V*P,float*T){float vida=J->vida*(.45f+.9f*h01(i,1,J->seed)),fase=h01(i,2,J->seed)*vida,x=t+fase;int k=(int)floorf(x/vida);float s=x-k*vida;int u=i*131+k*7;
 float a=6.2831853f*h01(u,3,J->seed),b=J->abre*sqrtf(h01(u,4,J->seed)),q=mx(J->vmin,J->vmax,h01(u,5,J->seed)*h01(u,6,J->seed)*.6f+.4f*h01(u,7,J->seed));V up=norm(J->dir),r=norm(cross(fabsf(up.y)>.9f?v(1,0,0):v(0,1,0),up)),w=cross(up,r);V vel=mul(norm(add(up,add(mul(r,b*cosf(a)*1.4f),mul(w,b*sinf(a)*1.4f)))),q),p=J->p;
 float dt=1/90.f;int pulos=0;for(float z=0;z<s;z+=dt){float h=fminf(dt,s-z);vel.y-=J->grav*h;vel=mul(vel,1-.35f*h);p=mad(p,vel,h);float g=chao(p.x,p.z)+.004f;if(p.y<g){p.y=g;if(++pulos>4||fabsf(vel.y)<.12f){vel=v(vel.x*.90f,0,vel.z*.90f);}else{vel.y*=-.4f;vel.x*=.72f;vel.z*=.72f;}}}
 *P=p;*T=650+(J->T-650)*expf(-1.5f*s/vida)*(pulos?.93f:1);return s<vida*.97f;}
/** desenha todas por cima da imagem. zb = distância de cada pixel (para ficarem atrás do que está na frente); px = tamanho do pixel a 1 m */
static void fg_faiscas(float*im,const float*zb,int W,int H,const Jato*J,float t,float(*chao)(float,float),V C,V F,V R_,V U,float px,float tam){for(int i=0;i<J->n;i++){V a,b;float T,T2;if(!fg_faisca(J,i,t,chao,&a,&T))continue;float ant=t-1/30.f*.9f;if(!fg_faisca(J,i,ant,chao,&b,&T2)||len(sub(a,b))>J->vmax*.08f)b=a;
  V q=sub(a,C),r=sub(b,C);float z0=dot(q,F),z1=dot(r,F);if(z0<.12f||z1<.12f)continue;float x0=W*.5f+dot(q,R_)/(z0*px),y0=H*.5f-dot(q,U)/(z0*px),x1=W*.5f+dot(r,R_)/(z1*px),y1=H*.5f-dot(r,U)/(z1*px);
  float g=tam*(.5f+1.1f*h01(i,9,J->seed)),R0=g/(z0*px),e=1;if(R0<.75f){e=R0/.75f;e*=e;R0=.75f;}if(R0>40)continue;V c=mul(fg_corpo_negro(T),e*1.15f);float L_=sqrtf((x1-x0)*(x1-x0)+(y1-y0)*(y1-y0));c=mul(c,1/(1+.10f*L_/R0));
  int X0=(int)(fminf(x0,x1)-R0*2-1),X1=(int)(fmaxf(x0,x1)+R0*2+2),Y0=(int)(fminf(y0,y1)-R0*2-1),Y1=(int)(fmaxf(y0,y1)+R0*2+2);if(X0<0)X0=0;if(Y0<0)Y0=0;if(X1>W)X1=W;if(Y1>H)Y1=H;float dx=x1-x0,dy=y1-y0,dd=dx*dx+dy*dy+1e-6f;
  for(int y=Y0;y<Y1;y++)for(int x=X0;x<X1;x++){int k=y*W+x;if(zb[k]<z0-.02f)continue;float h=cl(((x+.5f-x0)*dx+(y+.5f-y0)*dy)/dd,0,1),ex=x+.5f-x0-dx*h,ey=y+.5f-y0-dy*h,m=expf(-(ex*ex+ey*ey)/(R0*R0))*(1-.75f*h);if(m<.01f)continue;im[k*3]+=c.x*m;im[k*3+1]+=c.y*m;im[k*3+2]+=c.z*m;}}}
// ---- POUCA LUZ: exposição baixa deixa o fogo com cor (sem virar branco) e o resto em silhueta
static const Cor FG_COR_NOITE={.62f,.14f,1.10f,1.12f,{.86f,.97f,1.16f},{1.05f,1.00f,.94f},.30f,.012f};
#endif
