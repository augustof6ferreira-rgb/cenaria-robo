// camera.h — os 10 movimentos de câmera. Inclua DEPOIS de materiais.h. Tudo começa com cm_.
// e = 0..1 dentro do plano. Cada função devolve onde a câmera está (P), para onde olha (al), a lente (fov em graus), o foco e a inclinação.
#ifndef CAMERA_H
#define CAMERA_H
typedef struct{V P,al;float fov,foco,giro;}Cam;
static inline float cm_suave(float e){e=cl(e,0,1);return mx(e,e*e*(3-2*e),.65f);} // nunca para de vez nas pontas: o corte fica vivo
static inline Cam cm_faz(V P,V al,float fov){Cam c={P,al,fov,len(sub(al,P)),0};return c;}
/** 01 APROXIMA: tensão, atenção. perto = fração do caminho (.35 = anda 35%) */
static inline Cam cm_aproxima(V P,V al,float fov,float perto,float e){return cm_faz(mad(P,sub(al,P),perto*cm_suave(e)),al,fov);}
/** 02 REVELA: começa colado no assunto e abre até mostrar o lugar */
static inline Cam cm_revela(V P,V al,float fov,V fim,float e){e=cm_suave(e);return cm_faz(mixv(P,fim,e),al,fov);}
/** 03 LATERAL: anda de lado junto com o assunto; objetos na frente dão profundidade. dist negativa = esquerda */
static inline Cam cm_lateral(V P,V al,float fov,float dist,float e){V r=norm(cross(v(0,1,0),sub(al,P)));V m=mul(r,dist*(cm_suave(e)-.5f));return cm_faz(add(P,m),mad(al,m,.55f),fov);}
/** 04 GRUA: sobe e mostra a escala */
static inline Cam cm_grua(V P,V al,float fov,float altura,float e){return cm_faz(v(P.x,P.y+altura*cm_suave(e),P.z),al,fov);}
/** 05 ÓRBITA: gira em volta (ângulos em graus; 25 a 60 por plano basta) */
static inline Cam cm_orbita(V al,float raio,float alt,float g0,float g1,float fov,float e){float a=mx(g0,g1,cm_suave(e))*.0174533f;return cm_faz(v(al.x+raio*sinf(a),al.y+alt,al.z-raio*cosf(a)),al,fov);}
/** 06 VERTIGEM (dolly zoom): o assunto fica do mesmo tamanho e o fundo cresce ou foge. Só para medo ou escala, 1 por vídeo */
static inline Cam cm_vertigem(V P,V al,float fov,float fim,float e){V d=sub(P,al);float D=len(d),n=mx(D,fim,cm_suave(e));return cm_faz(mad(al,d,n/D),al,2*atanf(tanf(fov*.00872665f)*D/n)*57.29578f);}
/** 07 TROCA DE FOCO: use com mt_foco(...,c.foco,...) */
static inline Cam cm_troca_foco(Cam c,float f0,float f1,float e){e=ss(.28f,.72f,e);c.foco=1/mx(1/f0,1/f1,e);return c;}
/** 08 CHICOTE: vira de um assunto para outro em ~0,3 s no meio do plano. Passe o borrão de cm_varre em cm_borrao */
static inline float cm_golpe(float e){return ss(.36f,.64f,e);}
static inline Cam cm_chicote(V P,V a,V b,float fov,float e){V x=norm(sub(a,P)),y=norm(sub(b,P));V d=norm(mixv(x,y,cm_golpe(e)));return cm_faz(P,mad(P,d,mx(len(sub(a,P)),len(sub(b,P)),cm_golpe(e))),fov);}
/** 09 INCLINA PARA CIMA: do chão ao alto; dá grandeza */
static inline Cam cm_inclina(V P,V baixo,V alto,float fov,float e){return cm_faz(P,mixv(baixo,alto,cm_suave(e)),fov);}
/** 10 VOO (FPV): passa por pontos, olha para a frente e deita nas curvas. olha = ponto final do olhar, junta = quanto o olhar já mira nele no fim */
static inline V cm_curva(const V*p,int n,float e){float x=cl(e,0,1)*(n-1);int i=(int)x;if(i>n-2)i=n-2;float t=x-i;V a=p[i>0?i-1:0],b=p[i],c=p[i+1],d=p[i+2<n?i+2:n-1];float t2=t*t,t3=t2*t;return add(add(mul(a,-.5f*t3+t2-.5f*t),mul(b,1.5f*t3-2.5f*t2+1)),add(mul(c,-1.5f*t3+2*t2+.5f*t),mul(d,.5f*t3-.5f*t2)));}
static inline Cam cm_voo(const V*p,int n,V olha,float junta,float fov,float e){V P=cm_curva(p,n,e),a=sub(cm_curva(p,n,e+.06f),cm_curva(p,n,e-.02f)),b=sub(cm_curva(p,n,e+.14f),cm_curva(p,n,e+.06f));V f=norm(a),g=norm(sub(olha,P));Cam c=cm_faz(P,mad(P,norm(mixv(f,g,mx(.25f,junta,ss(0,.8f,e)))),1),fov);c.foco=len(sub(olha,P));c.giro=cl((a.x*b.z-a.z*b.x)/(dot(a,a)+1e-6f)*.9f,-.35f,.35f);return c;}
/** respiro de câmera na mão: .003 quase nada, .012 bem vivo */
static inline void cm_mao(Cam*c,float t,float f){float D=len(sub(c->al,c->P));c->al=add(c->al,mul(v(noise(v(t*1.3f,1,0))+.4f*noise(v(t*4.1f,2,0))-.7f,noise(v(t*1.5f,3,0))+.4f*noise(v(t*4.6f,4,0))-.7f,0),f*D));c->giro+=(noise(v(t*.9f,5,0))-.5f)*f*2;}
/** eixos da tela para montar os raios */
static inline void cm_eixos(const Cam*c,V*F,V*R_,V*U){*F=norm(sub(c->al,c->P));V r=norm(cross(v(0,1,0),*F)),u=cross(*F,r);float a=cosf(c->giro),b=sinf(c->giro);*R_=add(mul(r,a),mul(u,b));*U=sub(mul(u,a),mul(r,b));}
/** borrão do movimento rápido (chicote, voo): dx, dy = quantos pixels a imagem andou neste quadro. Use metade (obturador de 180 graus) */
static void cm_borrao(float*im,int W,int H,float dx,float dy){float L_=sqrtf(dx*dx+dy*dy);int n=(int)(L_/2)+1;if(n<2)return;if(n>48)n=48;float*o=(float*)malloc((size_t)W*H*12);
 #pragma omp parallel for
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){float s[3]={0,0,0};for(int i=0;i<n;i++){float t=(i+.5f)/n-.5f;int X=x+(int)lrintf(dx*t),Y=y+(int)lrintf(dy*t);X=X<0?0:X>=W?W-1:X;Y=Y<0?0:Y>=H?H-1:Y;for(int c=0;c<3;c++)s[c]+=fminf(im[(Y*W+X)*3+c],14);}for(int c=0;c<3;c++)o[(y*W+x)*3+c]=s[c]/n;}
 memcpy(im,o,(size_t)W*H*12);free(o);}
#endif
