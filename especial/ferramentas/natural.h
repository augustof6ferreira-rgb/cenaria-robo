// natural.h — borrão de movimento de câmera real, luz que rebate entre as superfícies e bordas sem serrilhado.
// Inclua DEPOIS de materiais.h. Tudo começa com nt_. Trabalha no quadro pronto (im = cor linear, z = t*dot(d,F)), por isso serve em qualquer cena.c.
// Ordem no fim do quadro: bordas (nt_borda) -> nt_luz -> mt_foco -> nt_movimento -> mt_final. Exemplo: videos/modelo-nasa/cena.c
#ifndef NATURAL_H
#define NATURAL_H
// ---------------------------------------------------------------- 1. BORDAS: quantos raios extras o pixel pede (0, 3 ou 7), pela diferença de cor e de distância com os vizinhos
static inline int nt_borda(const float*im,const float*z,int W,int H,int x,int y){if(x<1||y<1||x>=W-1||y>=H-1)return 0;int i=y*W+x,vz[4]={i-1,i+1,i-W,i+W};float a=0,p=0;
 #define NT_L(j) (.30f*im[(j)*3]+.59f*im[(j)*3+1]+.11f*im[(j)*3+2])
 float c=NT_L(i);c=c/(.35f+c);for(int q=0;q<4;q++){float k=NT_L(vz[q]);k=k/(.35f+k);a=fmaxf(a,fabsf(c-k));p=fmaxf(p,fabsf(z[i]-z[vz[q]])/fmaxf(fminf(z[i],z[vz[q]]),.01f));}
 return a>.22f||(p>.08f&&a>.05f)?7:a>.12f?3:0;}
/** posição do raio extra q (0..6) dentro do pixel, espalhada por igual com a do centro */
static inline float nt_sx(int q){static const float s[7]={.19f,.81f,.36f,.64f,.07f,.93f,.55f};return s[q];}
static inline float nt_sy(int q){static const float s[7]={.68f,.32f,.10f,.90f,.27f,.73f,.02f};return s[q];}

// ---------------------------------------------------------------- 2. LUZ QUE REBATE: a parte iluminada clareia e tinge a sombra ao lado; o canto fechado escurece
/** px = tamanho do pixel a 1 m (o mesmo do RAIO). raio = alcance em unidades da cena (metros: .6 a 1.5 perto do chão). longe = distância em que some.
    rebate = força da luz devolvida (1 = natural); canto = força do escuro nos cantos (.35 se a cena já tem oclusão, .7 se não tem) */
static void nt_luz(float*im,const float*z,int W,int H,float px,float raio,float longe,float rebate,float canto){int w=W/2,h=H/2;size_t n=(size_t)w*h;float*c=(float*)malloc(n*12),*zz=(float*)malloc(n*4),*nn=(float*)malloc(n*12),*e=(float*)malloc(n*16);px*=2;
 #pragma omp parallel for
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){size_t o=(size_t)y*w+x;int i=y*2*W+x*2,q[4]={i,i+1,i+W,i+W+1};float s[3]={0,0,0};for(int k=0;k<4;k++)for(int a=0;a<3;a++){float t=im[q[k]*3+a];s[a]+=t>0&&t<6?t:t>=6?6:0;}for(int a=0;a<3;a++)c[o*3+a]=s[a]*.25f;float t=z[i];zz[o]=t>0?t:1e9f;}
 #define NT_P(x,y,d) v(((x)+.5f-w*.5f)*px*(d),(h*.5f-(y)-.5f)*px*(d),(d))
 #pragma omp parallel for
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){size_t o=(size_t)y*w+x;V N=v(0,0,-1);if(x>0&&y>0&&x<w-1&&y<h-1&&zz[o]<longe){float d=zz[o],l=zz[o-1],r=zz[o+1],u=zz[o-w],b=zz[o+w];V p=NT_P(x,y,d); // usa o vizinho da mesma superfície
   V gx=fabsf(l-d)<fabsf(r-d)?sub(p,NT_P(x-1,y,l)):sub(NT_P(x+1,y,r),p),gy=fabsf(u-d)<fabsf(b-d)?sub(NT_P(x,y-1,u),p):sub(p,NT_P(x,y+1,b));N=norm(cross(gy,gx));if(N.z>0)N=mul(N,-1);}
  nn[o*3]=N.x;nn[o*3+1]=N.y;nn[o*3+2]=N.z;}
 float mr=.16f*w;
 #pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){size_t o=(size_t)y*w+x;float*E=e+o*4;E[0]=E[1]=E[2]=E[3]=0;float d=zz[o];if(d>=longe)continue;float rp=fminf(raio/(d*px),mr);if(rp<2)continue;float R=rp*d*px;
  V p=NT_P(x,y,d),N=v(nn[o*3],nn[o*3+1],nn[o*3+2]);int b=((x&3)*4+(y&3)*7+((x>>1)&1)*((y&1)+2))&15;float g=b*.392699f,f=(b*5%16+.5f)/16;const int K=28;V s=v(0,0,0);float oc=0;
  for(int k=0;k<K;k++){float u=(k+f)/K,r=1+rp*u*u,a=g+k*2.3999632f;int X=x+(int)lrintf(r*cosf(a)),Y=y+(int)lrintf(r*sinf(a));if(X<0||Y<0||X>=w||Y>=h)continue;size_t j=(size_t)Y*w+X;float dj=zz[j];if(dj>=longe)continue;
   V D=sub(NT_P(X,Y,dj),p);float q2=dot(D,D)+1e-9f,q=sqrtf(q2);if(q>R*1.5f)continue;D=mul(D,1/q);float ci=dot(N,D)-.08f;if(ci<=0)continue;float cj=cl(-(nn[j*3]*D.x+nn[j*3+1]*D.y+nn[j*3+2]*D.z)+.15f,0,1),at=1-ss(R*.4f,R*1.5f,q);
   s=add(s,mul(v(c[j*3],c[j*3+1],c[j*3+2]),ci*cj*at));oc+=ci*at;}
  E[0]=s.x*3.2f/K;E[1]=s.y*3.2f/K;E[2]=s.z*3.2f/K;E[3]=fminf(oc*2.2f/K,1);}
 // junta as 16 direções do bloco 4x4, sem atravessar borda de objeto
 float*m=(float*)malloc(n*16);
 #pragma omp parallel for
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){size_t o=(size_t)y*w+x;float s[4]={0,0,0,0},t=1e-6f,d=zz[o];if(d<longe)for(int b=-4;b<4;b++)for(int a=-4;a<4;a++){int X=x+a,Y=y+b;if(X<0||Y<0||X>=w||Y>=h)continue;size_t j=(size_t)Y*w+X;if(zz[j]>=longe)continue;float nd=nn[o*3]*nn[j*3]+nn[o*3+1]*nn[j*3+1]+nn[o*3+2]*nn[j*3+2];float k=cl(1-fabsf(zz[j]-d)/(.03f*d+8*d*px),0,1)*(.15f+.85f*ss(.3f,.9f,nd));for(int q=0;q<4;q++)s[q]+=k*e[j*4+q];t+=k;}for(int q=0;q<4;q++)m[o*4+q]=s[q]/t;}
 #pragma omp parallel for
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){int i=y*W+x;float d=z[i];if(!(d>0&&d<longe))continue;float fx=cl((x+.5f)*.5f-.5f,0,w-1.001f),fy=cl((y+.5f)*.5f-.5f,0,h-1.001f);int X=fx,Y=fy;fx-=X;fy-=Y;float s[4]={0,0,0,0},t=1e-6f;
  for(int b=0;b<2;b++)for(int a=0;a<2;a++){size_t j=(size_t)(Y+b)*w+X+a;float k=((a?fx:1-fx)*(b?fy:1-fy)+.02f)/(1e-3f+fabsf(zz[j]-d)/d);for(int q=0;q<4;q++)s[q]+=k*m[j*4+q];t+=k;}
  float k=1-ss(longe*.6f,longe,d),r=im[i*3],g=im[i*3+1],b=im[i*3+2],l=fmaxf(.30f*r+.59f*g+.11f*b,1e-4f),al=.42f*rebate*k*ss(0,.02f,l)/l,es=1-canto*k*s[3]/t*(1-.65f*ss(.15f,1.2f,l)); // no sol direto o canto escurece menos
  im[i*3]=r*es+r*al*s[0]/t;im[i*3+1]=g*es+g*al*s[1]/t;im[i*3+2]=b*es+b*al*s[2]/t;}
 free(c);free(zz);free(nn);free(e);free(m);}

// ---------------------------------------------------------------- 3. BORRÃO DE MOVIMENTO: cada ponto borra pelo quanto andou na tela, como numa câmera de verdade
typedef struct{V P,F,R,U;float px;}NtCam; // a câmera de um instante: posição, eixos e tamanho do pixel a 1 m
static inline NtCam nt_cam(V P,V F,V R_,V U,float px){NtCam c={P,F,R_,U,px};return c;}
/** ag = câmera do quadro; an e de = a câmera 1/60 s antes e 1/60 s depois, no MESMO plano (nunca a do plano vizinho: o corte viraria um risco).
    obturador = .5 (180 graus, cinema). prop = NULL ou movimento próprio de cada pixel (2 números por pixel: quanto andou em x e y neste quadro) para objeto que gira, cai ou passa */
static void nt_movimento(float*im,const float*z,int W,int H,NtCam ag,NtCam an,NtCam de,float obturador,const float*prop){size_t n=(size_t)W*H;float*vel=(float*)malloc(n*8);const int G=16;float teto=W*.055f;int gw=W/G+1,gh=H/G+1;float*g0=(float*)calloc((size_t)gw*gh*2,4),*g1=(float*)calloc((size_t)gw*gh*2,4);float mx_=0;
 #pragma omp parallel for reduction(max:mx_)
 for(int gy=0;gy<gh;gy++)for(int y=gy*G;y<(gy+1)*G&&y<H;y++)for(int x=0;x<W;x++){size_t i=(size_t)y*W+x;float d=z[i]>0?z[i]:1e7f;V p=mad(ag.P,add(ag.F,add(mul(ag.R,(x+.5f-W*.5f)*ag.px),mul(ag.U,(H*.5f-y-.5f)*ag.px))),d);
  V a=sub(p,an.P),b=sub(p,de.P);float az=dot(a,an.F),bz=dot(b,de.F),vx=0,vy=0;if(az>d*.05f&&bz>d*.05f){vx=dot(b,de.R)/(bz*de.px)-dot(a,an.R)/(az*an.px);vy=-(dot(b,de.U)/(bz*de.px)-dot(a,an.U)/(az*an.px));}
  if(prop){vx+=prop[i*2];vy+=prop[i*2+1];}vx*=obturador;vy*=obturador;float l=sqrtf(vx*vx+vy*vy);if(!(l<1e6f)){vx=vy=l=0;}if(l>teto){vx*=teto/l;vy*=teto/l;l=teto;}vel[i*2]=vx;vel[i*2+1]=vy;mx_=fmaxf(mx_,l);
  float*q=g0+((size_t)gy*gw+x/G)*2;if(l*l>q[0]*q[0]+q[1]*q[1]){q[0]=vx;q[1]=vy;}}
 if(mx_<.35f){free(vel);free(g0);free(g1);return;}
 int al=(int)(teto*.5f/G)+1;for(int y=0;y<gh;y++)for(int x=0;x<gw;x++){float m=0,*o=g1+((size_t)y*gw+x)*2;for(int b=-al;b<=al;b++)for(int a=-al;a<=al;a++){int X=x+a,Y=y+b;if(X<0||Y<0||X>=gw||Y>=gh)continue;float*q=g0+((size_t)Y*gw+X)*2,l=sqrtf(q[0]*q[0]+q[1]*q[1]),dd=(fmaxf(abs(a),abs(b))-1)*G;if(l*.5f>=dd&&l>m){m=l;o[0]=q[0];o[1]=q[1];}}}
 float*o=(float*)malloc(n*12);
 #pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){size_t i=(size_t)y*W+x;float*q=g1+((size_t)(y/G)*gw+x/G)*2,vx=q[0],vy=q[1],l=sqrtf(vx*vx+vy*vy),cx=vel[i*2],cy=vel[i*2+1],lc=sqrtf(cx*cx+cy*cy);if(l<.35f){memcpy(o+i*3,im+i*3,12);continue;}
  if(lc>l*.75f){vx=cx;vy=cy;l=lc;} // vizinhança com o mesmo movimento: segue o próprio ponto
  float hc=fmaxf(lc*.5f,.25f),zc=z[i]>0?z[i]:1e7f,w=0,s[3]={0,0,0};int N=(int)(l*1.1f)+3;if(N>40)N=40;float jt=l>N?h01(x,y,71)-.5f:0;
  for(int k=0;k<N;k++){float t=(k+.5f+jt)/N-.5f,X=cl(x+vx*t,0,W-1.001f),Y=cl(y+vy*t,0,H-1.001f),D=fabsf(t)*l;int a=X,b=Y;float fx=X-a,fy=Y-b;size_t j=(size_t)(int)(Y+.5f)*W+(int)(X+.5f);float zs=z[j]>0?z[j]:1e7f,hs=fmaxf(sqrtf(vel[j*2]*vel[j*2]+vel[j*2+1]*vel[j*2+1])*.5f,.25f);
   float dz=(zs-zc)/(.04f*fminf(zs,zc)),fr=cl(.5f-dz,0,1),tr=cl(.5f+dz,0,1),as=ss(hs*1.15f+.5f,hs*.85f+.2f,D),ac=ss(hc*1.15f+.5f,hc*.85f+.2f,D),p=fr*as+tr*ac; // na frente vale o borrão dele; atrás, o meu
   if(p<1e-4f)continue;const float*A=im+((size_t)b*W+a)*3,*B=A+W*3;for(int u=0;u<3;u++){float c=(fminf(A[u],30)*(1-fx)+fminf(A[u+3],30)*fx)*(1-fy)+(fminf(B[u],30)*(1-fx)+fminf(B[u+3],30)*fx)*fy;s[u]+=p*c;}w+=p;}
  if(w<1e-3f)memcpy(o+i*3,im+i*3,12);else for(int u=0;u<3;u++)o[i*3+u]=s[u]/w;}
 memcpy(im,o,n*12);free(o);free(vel);free(g0);free(g1);}
#endif
