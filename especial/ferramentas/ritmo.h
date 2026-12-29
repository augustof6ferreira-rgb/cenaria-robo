// ritmo.h — câmera lenta, corte por forma e final que emenda no começo. Inclua DEPOIS de camera.h. Tudo começa com rt_.
#ifndef RITMO_H
#define RITMO_H
/** CÂMERA LENTA: converte o tempo do vídeo (t) em tempo da cena. Começa a frear em ini, anda a "lento" (.05 a .25) e volta ao normal em ini + dur; rampa = segundos para frear e para soltar.
    *vel = velocidade no instante (use no rastro das faíscas e no som). Fora do trecho a cena anda normal. Uma vez por vídeo, no momento mais forte. */
static inline float rt_tempo(float t,float ini,float dur,float lento,float rampa,float*vel){float x=t-ini,k=1-lento,s;
 #define RT_I(u) ((u)*(u)*(u)-(u)*(u)*(u)*(u)*.5f)
 if(x<=0){if(vel)*vel=1;return t;}
 float a=cl(x/rampa,0,1),b=cl((x-(dur-rampa))/rampa,0,1);s=ss(0,1,a)-ss(0,1,b);if(vel)*vel=1-k*s;
 float area=rampa*RT_I(a)+fmaxf(0,x-rampa)-(rampa*RT_I(b)+fmaxf(0,x-dur));return t-k*area;}
/** ENCAIXE: câmera que mostra uma bola (gota, planeta, visor, lente, roda) sempre no mesmo lugar e tamanho da tela. Use nos dois lados do corte: uma forma vira a outra.
    F = direção do olhar; x, y = centro na tela (0..1); r = raio como fração da LARGURA; asp = largura/altura */
static inline Cam rt_encaixa(V centro,float raio,V F,float fov,float x,float y,float r,float asp){F=norm(F);V R_=norm(cross(v(0,1,0),F)),U=cross(F,R_);float th=tanf(fov*.00872665f),k=r*2*th*asp,D=raio*sqrtf(1/(k*k)+1);
 V P=mad(centro,add(F,add(mul(R_,(x-.5f)*2*th*asp),mul(U,(.5f-y)*2*th))),-D);Cam c=cm_faz(P,mad(P,F,D),fov);return c;}
/** mistura de duas câmeras (de um enquadramento livre para o encaixe) */
static inline Cam rt_mistura(Cam a,Cam b,float e){Cam c={mixv(a.P,b.P,e),mixv(a.al,b.al,e),mx(a.fov,b.fov,e),mx(a.foco,b.foco,e),mx(a.giro,b.giro,e)};return c;}
/** PASSAGEM de 8 a 12 quadros entre as duas cenas encaixadas: troca primeiro dentro da bola, depois em volta. a recebe o resultado (imagens rgb24 já prontas), k = 0..1.
    FINAL QUE EMENDA: faça a última passagem com a cena do começo, no tempo dela t - duração total (negativo): o último quadro encosta no primeiro. */
static void rt_passa(unsigned char*a,const unsigned char*b,int W,int H,float x,float y,float r,float k){float cx=x*W,cy=y*H,R_=r*W;
 #pragma omp parallel for
 for(int j=0;j<H;j++)for(int i=0;i<W;i++){float q=sqrtf((i-cx)*(i-cx)+(j-cy)*(j-cy))/R_,m=mx(ss(.0f,.62f,k),ss(.38f,1,k),ss(.96f,1.06f,q));for(int c=0;c<3;c++){int p=(j*W+i)*3+c;a[p]=(unsigned char)(a[p]+(b[p]-a[p])*m+.5f);}}}
#endif
