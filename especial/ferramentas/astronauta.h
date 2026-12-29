// astronauta.h — pessoa de capacete para dar escala (sem rosto, sem marca, sem bandeira). Inclua DEPOIS de formas.h e tecido.h. Tudo começa com as_.
// Espaço próprio: metros, pés em y = 0, 1,90 m de altura, olhando para +z. Use as_leva/as_traz para pôr na cena.
#ifndef ASTRONAUTA_H
#define ASTRONAUTA_H
enum{AS_PANO,AS_CASCO,AS_VISOR,AS_METAL,AS_MOCHILA,AS_BORRACHA,AS_PAINEL};
#define AS_VISOR_Y 1.665f
#define AS_VISOR_R .137f   // raio da abertura redonda do visor
typedef struct{V pos;float cs,sn;V om[2],co[2],pu[2],qu[2],jo[2],to[2];}Astro;
static inline V as_traz(const Astro*a,V p){p=sub(p,a->pos);return v(p.x*a->cs-p.z*a->sn,p.y,p.x*a->sn+p.z*a->cs);} // cena -> astronauta
static inline V as_gira(const Astro*a,V d){return v(d.x*a->cs-d.z*a->sn,d.y,d.x*a->sn+d.z*a->cs);}
static inline V as_solta(const Astro*a,V d){return v(d.x*a->cs+d.z*a->sn,d.y,-d.x*a->sn+d.z*a->cs);} // direção: astronauta -> cena
static inline V as_leva(const Astro*a,V p){return add(as_solta(a,p),a->pos);}
/** olha = direção no chão para onde ele olha; braco = 0 parado .. 1 braço direito erguido protegendo o visor; t = tempo (respira e se ajeita) */
static inline Astro as_pose(V pos,V olha,float braco,float t){Astro a;float l=sqrtf(olha.x*olha.x+olha.z*olha.z);a.pos=pos;a.cs=olha.z/l;a.sn=olha.x/l;float r=.006f*sinf(t*1.5f);
 for(int i=0;i<2;i++){float s=i?1:-1;a.om[i]=v(s*.262f,1.375f+r,-.005f);a.co[i]=v(s*(.345f+.01f*sinf(t*.8f+i)),1.115f,-.02f);a.pu[i]=v(s*.330f,.885f,.10f);a.qu[i]=v(s*.105f,.90f,0);a.jo[i]=v(s*.125f,.50f,.03f);a.to[i]=v(s*.135f,.14f,-.01f);}
 if(braco>0){a.co[0]=mixv(a.co[0],v(-.44f,1.30f,.16f),braco);a.pu[0]=mixv(a.pu[0],v(-.21f,1.55f,.28f),braco);}return a;}
static inline float as_membro(V p,V a,V b,float ra,float rb,float amp,V*loc){V q=sub(p,a),e=sub(b,a);float L_=len(e);e=mul(e,1/L_);float y=dot(q,e),h=cl(y/L_,0,1),d=len(mad(q,e,-h*L_))-mx(ra,rb,h);V x=norm(cross(e,v(.1f,.2f,1))),z=cross(x,e);V l=v(dot(q,x),y,dot(q,z));if(loc)*loc=l;if(d<.05f)d-=tc_dobras(l,fmaxf(ss(.32f,0,h),ss(.68f,1,h)),amp);return d;}
/** distância até o astronauta (p já no espaço dele). *id = peça; *loc = ponto no espaço da peça, para o pano acompanhar o braço e a perna */
static float as_mapa(const Astro*A,V p,int*id,V*loc){float fora=fm_barra(p,v(0,.25f,-.05f),v(0,1.62f,-.05f),.52f,.55f);if(fora>.25f)return fora;V l=p,l2;float d,m;int k=AS_PANO;
 #define AS_MIN(x,n,q) {float x_=(x);if(x_<m){m=x_;k=n;l=q;}}
 V t=sub(p,v(0,1.20f,0));d=fm_caixa(t,v(.215f,.255f,.150f),.135f);d=fm_une(d,fm_caixa(sub(p,v(0,.93f,0)),v(.190f,.13f,.140f),.115f),.09f);if(d<.05f)d-=tc_dobras(p,ss(.12f,0,fabsf(p.y-1.02f)),.010f);m=d;
 for(int i=0;i<2;i++){float a=as_membro(p,A->om[i],A->co[i],.092f,.077f,.007f,&l2);V q=l2;float b=as_membro(p,A->co[i],A->pu[i],.078f,.060f,.006f,&l2);if(b<a)q=v(l2.x,l2.y+.40f,l2.z);float c=fm_une(a,b,.035f);if(c<m)l=q;m=fm_une(m,c,.03f);
  if(p.y>1.22f){m=fminf(m,p.y-1.03f);continue;}
  a=as_membro(p,A->qu[i],A->jo[i],.118f,.094f,.009f,&l2);q=v(l2.x,l2.y+1,l2.z);b=as_membro(p,A->jo[i],A->to[i],.096f,.086f,.009f,&l2);if(b<a)q=v(l2.x,l2.y+1.45f,l2.z);c=fm_une(a,b,.05f);if(c<m)l=q;m=fm_une(m,c,.03f);}
 if(p.y<1.28f)m=fminf(m,1.46f-p.y);else{V q=sub(p,v(0,AS_VISOR_Y,.01f));float r=len(q),e=sqrtf(q.x*q.x+q.y*q.y),casca=fm_corta(r-.190f,fmaxf(e-AS_VISOR_R,-q.z),.008f);AS_MIN(casca,AS_CASCO,p);AS_MIN(r-.172f,AS_VISOR,p);float z=q.z-.133f;e-=AS_VISOR_R+.006f;AS_MIN(sqrtf(e*e+z*z)-.0105f,AS_METAL,p);}
 {V q=sub(p,v(0,1.478f,0));q.y*=.8f;AS_MIN(fm_anel(q,.138f,.021f),AS_METAL,p);}
 AS_MIN(fm_caixa(sub(p,v(0,1.30f,-.275f)),v(.205f,.37f,.120f),.05f)+.0015f*sinf(p.y*46),AS_MOCHILA,p);
 AS_MIN(fm_caixa(sub(p,v(0,.985f,0)),v(.206f,.020f,.158f),.019f),AS_PAINEL,p);
 if(p.z<-.05f)m=fminf(m,.10f-p.z);else{V q=sub(p,v(0,1.175f,.172f));AS_MIN(fm_caixa(q,v(.118f,.078f,.046f),.016f),AS_PAINEL,p);if(q.z>-.05f&&q.z<.12f)for(int i=0;i<3;i++){V w=v(q.x-(i-1)*.070f,q.z-.048f,q.y+.032f);AS_MIN(fm_cilindro(w,.017f,.013f,.004f)+.0009f*sinf(atan2f(w.z,w.x)*14),AS_METAL,p);}}
 for(int i=0;i<2;i++){float s=i?1:-1;V a=v(s*.080f,1.262f,.165f),b=v(s*.178f,1.350f,.185f),c=v(s*.238f,1.330f,.02f);float q=p.y<1.05f?1.23f-p.y:fm_une(fm_barra(p,a,b,.0135f,.0135f),fm_barra(p,b,c,.0135f,.0135f),.05f)+.0009f*sinf((p.x*s+p.y-p.z)*330);AS_MIN(q,AS_BORRACHA,p);
  V e=norm(sub(A->pu[i],A->co[i])),w=A->pu[i];{V q2=sub(p,w);float y=dot(q2,e),r=len(mad(q2,e,-y))-.063f;AS_MIN(sqrtf(r*r+y*y*.45f)-.010f,AS_METAL,p);}
  V x=norm(cross(e,v(.1f,1,.3f))),z=cross(x,e),pal=mad(w,e,.085f);float g=fm_barra(p,mad(w,e,.02f),pal,.052f,.046f);if(g<.12f){for(int f=0;f<4;f++){V r=mad(pal,x,(f-1.5f)*.024f),u=mad(mad(r,e,.045f),z,.018f);g=fm_une(g,fm_une(fm_barra(p,r,u,.0155f,.0145f),fm_barra(p,u,mad(mad(u,e,.028f),z,.030f),.0145f,.0125f),.008f),.012f);}g=fm_une(g,fm_barra(p,mad(mad(w,e,.045f),x,-s*.03f),mad(mad(mad(w,e,.10f),x,-s*.062f),z,.03f),.017f,.014f),.015f);}AS_MIN(g,AS_BORRACHA,p);
  if(p.y>.42f){m=fminf(m,p.y-.30f);continue;}
  V o=v(s*.135f,0,.045f);float bt=fm_une(fm_caixa(sub(p,add(o,v(0,.075f,0))),v(.066f,.060f,.145f),.055f),fm_barra(p,v(s*.135f,.10f,-.01f),v(s*.134f,.19f,-.008f),.094f,.090f),.03f);AS_MIN(bt,AS_MOCHILA,p);AS_MIN(fm_caixa(sub(p,add(o,v(0,.018f,0))),v(.070f,.019f,.152f),.012f)+.003f*ss(0,.4f,sinf(p.z*180)),AS_BORRACHA,p);}
 if(id)*id=k;if(loc)*loc=l;return m;
 #undef AS_MIN
}
static const Astro*AS_ATUAL;static inline float as_dist(V p){return as_mapa(AS_ATUAL,p,0,0);} // no espaço do astronauta
static inline V as_normal(V p,float e){V a=v(1,-1,-1),b=v(-1,-1,1),c=v(-1,1,-1),f=v(1,1,1);return norm(add(add(mul(a,as_dist(mad(p,a,e))),mul(b,as_dist(mad(p,b,e)))),add(mul(c,as_dist(mad(p,c,e))),mul(f,as_dist(mad(p,f,e))))));}
/** material de cada peça (o visor é espelho dourado: a cena traça o reflexo). faixa = cor da listra no braço; po = cor da poeira do lugar; pix = tamanho do pixel no ponto. Devolve a normal com a trama e as costuras */
static V as_material(int id,V p,V l,V n,float pix,V faixa,V po,Mat*m){float suja=.10f+.75f*ss(.62f,.05f,p.y)+.45f*ss(.52f,.74f,fbm(mul(p,7),4));Mat r={v(.5f,.5f,.5f),.5f,0,0,v(0,0,0)};
 if(id==AS_PANO||id==AS_MOCHILA){V a=v(.70f,.69f,.655f),b=v(.60f,.59f,.565f);int braco=id==AS_PANO&&fabsf(p.x)>.20f&&p.y>1.0f&&l.y>.02f&&l.y<.30f;if(braco&&l.y>.135f&&l.y<.185f){a=faixa;b=mul(faixa,.8f);}
  n=tc_veste(TC_LONA,l,n,a,b,id==AS_MOCHILA?.0021f:.0016f,pix,&r);
  float s=1,lin=0,g=0,al=0;if(braco){s=fminf(fabsf(l.y-.131f),fabsf(l.y-.189f));al=atan2f(l.z,l.x)*.09f;}else if(id==AS_PANO&&p.y>.85f&&p.y<1.45f&&fabsf(p.x)<.21f){s=fabsf(fabsf(p.x)-.150f);al=p.y;}else if(id==AS_PANO&&l.y>1){s=fabsf(l.x);al=l.y;}else if(id==AS_MOCHILA){s=fminf(fabsf(fabsf(p.x)-.165f),fabsf(p.y-1.46f));al=p.y+p.x;}
  float vis=ss(.0016f,.0004f,pix);g=tc_costura(s,al,.0052f,&lin);r.cor=mul(r.cor,1+.42f*g*vis);r.cor=mixv(r.cor,v(.55f,.54f,.50f),lin*vis*.8f);
 
  if(id==AS_MOCHILA&&p.z<-.33f){float x=fabsf(p.x),y=p.y,q=fmaxf(x-.118f,fabsf(y-1.245f)-.085f),vis2=ss(.006f,.0015f,pix);if(q<0){float f=(y-1.16f)/.0285f;f-=floorf(f);r.cor=mul(v(.27f,.28f,.30f),.35f+.65f*ss(.16f,.34f,fabsf(f-.5f)));r.rug=.45f;}else if(q<.010f)r.cor=mul(r.cor,.45f+.4f*(1-vis2));
   if(fabsf(y-1.42f)<.016f&&x<.118f)r.cor=mul(faixa,.95f);if(fabsf(x-.158f)<.010f)r.cor=mul(r.cor,.62f);if(len(v(p.x-.075f,y-1.55f,0))<.011f)r.emis=v(2.6f,.25f,.12f);}
 }else if(id==AS_CASCO){r.cor=v(.82f,.82f,.80f);r.rug=.16f+.25f*fbm(mul(p,14),3);n=mt_relevo(MT_TINTA,p,n,.0018f,fmaxf(.0008f,pix));}
 else if(id==AS_METAL){r=mt_material(MT_ALUMINIO,mul(p,3));r.rug=.22f+.2f*noise(mul(p,60));}
 else if(id==AS_PAINEL){r.cor=v(.30f,.31f,.33f);r.rug=.42f;float x=p.x,y=p.y-1.175f;if(p.z>.20f){for(int i=0;i<3;i++){float d=len(v(x-(i-1)*.070f,y-.036f,0));if(d<.0075f)r.emis=i==0?v(.2f,2.6f,.7f):i==1?v(2.8f,1.5f,.2f):v(.2f,1.3f,2.8f);}if(fabsf(y-.012f)<.0016f||fabsf(fabsf(x)-.108f)<.0012f)r.cor=v(.75f,.75f,.72f);}}
 else if(id==AS_BORRACHA){r.cor=v(.21f,.215f,.225f);r.rug=.66f;n=mt_relevo(MT_BORRACHA,mul(p,5),n,.01f,.004f);}
 r.cor=mixv(r.cor,mul(po,1.25f),cl(suja,0,.88f)*(id==AS_METAL||id==AS_PAINEL?.35f:id==AS_CASCO?.25f:.62f)*(r.emis.x+r.emis.y>0?0:1));*m=r;return n;}
#endif
