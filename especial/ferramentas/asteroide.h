// asteroide.h — superfície de asteroide e de núcleo de cometa sobre o formato medido pela NASA (modelos asteroide-bennu e asteroide-toutatis). Tudo começa com ad_
// Inclua DEPOIS de texturas.h e malha.h. Exemplo: videos/modelo-mundo/cena.c, modo PEDRA.
#ifndef ASTEROIDE_H
#define ASTEROIDE_H
/** altura em metros de um campo de blocos e cascalho em 4 tamanhos; some sozinho quando fica menor que o pixel */
static inline float ad_blocos(V p,float maior,float pix){float a=0;float e=maior;for(int k=0;k<4;k++,e*=.38f){float vis=ss(e*.30f,e*.10f,pix);if(vis<=0)break;float d2,id,d=mt_celula(add(mul(p,1/e),v(k*7.1f,k*3.3f,k*5.7f)),&d2,&id);a+=vis*e*.26f*(id>.42f?ss(.52f,.12f,d*(.8f+.5f*id)):0);}return a;}
/** depois de ml_material: t = textura de rocha aberta com tamanho grande (ex.: tx_abre("lua_rocha",45,3)); maior = metros do maior bloco solto (Bennu: 40); cor = tom (Bennu .045 cinza-escuro azulado, cometa .03, asteroide rochoso .16 pardo) */
static inline void ad_rocha(const MlPos*T,const Tx*t,V q,float maior,float pix,V cor,Mat*m,V*n){V p=ml_dentro(T,q),l=ml_dir(T,*n),r,r2;pix/=T->e;V c=tx_pedra(t,p,l,tx_lod(t,pix),&r),c2=tx_pedra(t,mul(p,.13f),l,tx_lod(t,pix*.13f),&r2);float y=(.3f*c.x+.6f*c.y+.1f*c.z)*2.2f,y2=(.3f*c2.x+.6f*c2.y+.1f*c2.z)*2.2f,man=fbm(mul(p,.9f/maior),5);
 l=tx_pedra_normal(t,p,l,tx_lod(t,pix),.9f);float e=fmaxf(pix*1.6f,maior*.004f),o=ad_blocos(p,maior,pix);V g=mul(v(ad_blocos(add(p,v(e,0,0)),maior,pix)-o,ad_blocos(add(p,v(0,e,0)),maior,pix)-o,ad_blocos(add(p,v(0,0,e)),maior,pix)-o),1/e);g=sub(g,mul(l,dot(g,l)));l=norm(sub(l,mul(g,.95f)));
 float k=(.35f+.65f*y)*(.55f+.45f*y2)*(.70f+.60f*man)*(1+.35f*ss(0,maior*.10f,o));m->cor=mul(cor,cl(k,.25f,2.4f));m->rug=.95f;m->metal=0;*n=ml_fora(T,l);}
#endif
