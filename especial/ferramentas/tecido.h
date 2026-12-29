// tecido.h — roupa e pano: trama, dobras, costura e penugem. Inclua DEPOIS de materiais.h. Tudo começa com tc_. Medidas em metros.
#ifndef TECIDO_H
#define TECIDO_H
enum{TC_LONA,TC_JEANS,TC_MALHA,TC_SEDA,TC_LA}; // lona reforçada (traje, barraca, vela) · jeans · malha de tricô · seda · lã
/** altura da trama (0..1) no plano do pano. a, b = posição medida em fios; *cor = 0 fio de um lado, 1 fio do outro; *tom = variação própria de cada fio */
static inline float tc_trama(int tipo,float a,float b,float*cor,float*tom){
 if(tipo==TC_MALHA){float A=a*.42f,B=b*.46f;int i=(int)floorf(A);float u=A-i-.5f,s=fabsf(u),q=B+s*1.15f;int j=(int)floorf(q);float w=q-j-.5f,x=(s-.25f)/.25f;*cor=0;*tom=h01(i,j,3);return fmaxf(0,1-x*x*.95f)*(.35f+.65f*sqrtf(fmaxf(0,1-3.4f*w*w)))+.10f*noise(v(a*5,b*5,2));}
 if(tipo==TC_LA){*cor=noise(v(a*.4f,b*.4f,1));*tom=noise(v(a*1.7f,b*1.7f,4));return .55f*mt_crista(v(a*.55f+noise(v(a*.3f,b*.3f,7))*2,b*.55f,3),3)+.45f*mt_crista(v(a*1.5f,b*1.5f,9),2);}
 int i=(int)floorf(a),j=(int)floorf(b),k=((i+j)%4+4)%4,cima=tipo==TC_LONA?((i+j)&1):tipo==TC_JEANS?k!=0:((((i+j*3)%5)+5)%5)!=0;float u=a-i-.5f,w=b-j-.5f,s=cima?1:-1;
 float grossa=tipo==TC_LONA&&(((i%9)+9)%9==0),grossb=tipo==TC_LONA&&(((j%9)+9)%9==0); // a cada 9 fios um mais grosso: é o quadriculado que impede o rasgo de correr
 float h1=sqrtf(fmaxf(0,1-3.7f*u*u))*.62f+.34f*s*cosf(MT_PI*w)+.16f*grossa,h2=sqrtf(fmaxf(0,1-3.7f*w*w))*.62f-.34f*s*cosf(MT_PI*u)+.16f*grossb;
 int um=h1>h2;*cor=um?0:1;*tom=um?h01(i,7,1)*.6f+.4f*noise(v(i*3.1f,b*.35f,1)):h01(7,j,2)*.6f+.4f*noise(v(a*.35f,j*3.1f,2));return cl((um?h1:h2)+.05f*noise(v(a*(um?6:1.2f),b*(um?1.2f:6),5)),0,1.2f)/1.1f;}
/** veste a superfície. p = ponto no espaço da peça (o fio acompanha o braço, a perna...), n = normal lisa no mesmo espaço, fio = largura do fio (.0004 seda, .0009 jeans, .0016 lona grossa, .004 tricô),
    pix = tamanho de um pixel naquele ponto (a trama some sozinha ao longe, sem chuvisco). Preenche o material e devolve a normal nova */
static inline V tc_veste(int tipo,V p,V n,V corA,V corB,float fio,float pix,Mat*m){float perto=ss(.62f,.22f,pix/fio);V w=v(fabsf(n.x),fabsf(n.y),fabsf(n.z));w=v(powf(w.x,5),powf(w.y,5),powf(w.z,5));w=mul(w,1/(w.x+w.y+w.z+1e-6f));V g=v(0,0,0);float h=0,c=0,tm=0;
 if(perto>0){float e=.10f;for(int k=0;k<3;k++){float W_=k==0?w.x:k==1?w.y:w.z;if(W_<.06f)continue;float a=(k==0?p.z:p.x)/fio,b=(k==1?p.z:p.y)/fio,q,r,q2,r2,H0=tc_trama(tipo,a,b,&q,&r),Ha=tc_trama(tipo,a+e,b,&q2,&r2),Hb=tc_trama(tipo,a,b+e,&q2,&r2);
   V A=k==0?v(0,0,1):v(1,0,0),B=k==1?v(0,0,1):v(0,1,0);g=add(g,mul(add(mul(A,cl((Ha-H0)/e,-2.2f,2.2f)),mul(B,cl((Hb-H0)/e,-2.2f,2.2f))),W_));h+=H0*W_;c+=q*W_;tm+=r*W_;}}
 float media=tipo==TC_JEANS?.27f:tipo==TC_LONA?.5f:.2f;h=mx(.62f,h,perto);c=mx(media,c,perto);tm=mx(.5f,tm,perto);
 float f=tipo==TC_SEDA?.16f:tipo==TC_LA?.55f:tipo==TC_MALHA?.62f:.46f;m->cor=mul(mixv(corA,corB,c),(.80f+.40f*tm)*(.52f+.62f*h));m->rug=tipo==TC_SEDA?.30f:tipo==TC_LONA?.62f:.92f;m->metal=0;m->forca=0;m->emis=v(0,0,0);
 g=mad(g,n,-dot(g,n));return norm(mad(n,g,-f*perto));}
/** DOBRAS: some à distância da forma. eixo y = comprimento da peça; junta = 0..1 perto do cotovelo, joelho ou cintura (mais dobra); amp ~ .004 a .012 */
static inline float tc_dobras(V p,float junta,float amp){float a=noise(v(p.x*5+3,p.y*23+4*noise(v(p.x*7,p.y*5,p.z*7)),p.z*5)),b=noise(v(p.x*9,p.y*9+7,p.z*9)),c=1-fabsf(2*a-1);return amp*((c*c*c-.35f)*(.30f+.95f*junta)+(b-.5f)*.9f);}
/** COSTURA: d = distância até a linha, s = posição ao longo dela, passo = tamanho do ponto (.004). Devolve o sulco (some à altura/normal) e *linha = 1 onde aparece o fio da costura */
static inline float tc_costura(float d,float s,float passo,float*linha){float q=s/passo;q-=floorf(q);float a=fabsf(q-.5f)/.36f;*linha=a<1?ss(.00095f,.00055f,fabsf(d))*ss(1,.80f,a):0;return -ss(.0048f,0,fabsf(d))*(1-.55f**linha);}
/** PENUGEM: brilho macio na borda de pano, veludo, lã e pêssego. Some à cor: had(luz, tc_penugem(...)) */
static inline V tc_penugem(V cor,V n,V d,float forca){float c=1-cl(-dot(n,d),0,1);return mul(mixv(cor,v(1,1,1),.35f),forca*c*c*c);}
#endif
