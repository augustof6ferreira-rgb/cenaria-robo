import math
def extra(im,t,L):
    P,ss=L['P'],L['ss']
    if P[13]<=t<P[14]: # nomes das camadas no corte
        s=L['planos'][13];x=min((t-s[0])/(s[1]-s[0]),1);e=x*x*(3-2*x)*.5+x*.5;R=s[3]*(s[4]/s[3])**e;la=math.radians(s[5]+(s[6]-s[5])*e);k=960/math.tan(math.radians(s[15]/2))
        for i,(r,an,tx) in enumerate(((.965,58,'nuvens e gás'),(.87,33,'hidrogênio líquido'),(.62,6,'hidrogênio metálico'),(.17,-38,'núcleo difuso'))):
            y=r*math.cos(math.radians(an));z=r*math.sin(math.radians(an))
            dz=R-z*math.sin(la);X=540+y/dz*k;Y=960-(z*math.cos(la))/dz*k
            L['rotulo'](im,X,Y,tx,ss(s[0]+.5+i*.55,s[0]+.9+i*.55,t),-1)
    return im
