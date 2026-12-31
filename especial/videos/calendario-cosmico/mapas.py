import numpy as np,cairocffi as C,math
from PIL import Image
M=[('JANEIRO',31),('FEVEREIRO',28),('MARÇO',31),('ABRIL',30),('MAIO',31),('JUNHO',30),('JULHO',31),('AGOSTO',31),('SETEMBRO',30),('OUTUBRO',31),('NOVEMBRO',30),('DEZEMBRO',31)]
W,H=16384,576;s=C.ImageSurface(C.FORMAT_A8,W,H);c=C.Context(s);dw=W/365
def f(z): c.select_font_face('Exo 2',C.FONT_SLANT_NORMAL,C.FONT_WEIGHT_BOLD);c.set_font_size(z)
d=0;c.set_source_rgba(1,1,1,1)
for n,k in M:
    x0=d*dw;z=200;f(z);w=sum(c.text_extents(a)[4]+22 for a in n)-22;z*=min(1,k*dw*.84/w);f(z);w=sum(c.text_extents(a)[4]+22 for a in n)-22;x=x0+k*dw/2-w/2
    for a in n: c.move_to(x,318);c.show_text(a);x+=c.text_extents(a)[4]+22
    c.rectangle(x0-3,40,6,500);c.fill()
    for j in range(k):
        f(27);t=str(j+1);e=c.text_extents(t);c.move_to(x0+(j+.5)*dw-e[4]/2,430);c.show_text(t)
        c.rectangle(x0+j*dw-1.5,470,3,70 if j%5 else 92);c.fill()
        for h in range(1,4): c.rectangle(x0+(j+h/4)*dw-.8,500,1.6,26);c.fill()
    d+=k
s.flush();a=np.frombuffer(s.get_data(),np.uint8).reshape(H,s.get_stride())[:,:W];Image.fromarray(a).convert('RGB').save('anel.jpg',quality=88)
N=2048;s=C.ImageSurface(C.FORMAT_A8,N,N);c=C.Context(s);c.set_source_rgba(1,1,1,1);r=N/2/1.05
for i in range(60):
    a=i*math.pi/30;c.save();c.translate(N/2,N/2);c.rotate(a);b=i%5==0;c.rectangle(-(9 if b else 3),-r*.97,18 if b else 6,r*(.11 if b else .055));c.fill();c.restore()
for i in range(240):
    a=i*math.pi/120;c.save();c.translate(N/2,N/2);c.rotate(a);c.rectangle(-1,-r*.97,2,r*.022);c.fill();c.restore()
for i in range(1,13):
    a=i*math.pi/6;f(170);t=str(i);e=c.text_extents(t);x=N/2+math.sin(a)*r*.72;y=N/2-math.cos(a)*r*.72;c.move_to(x-e[4]/2,y+62);c.show_text(t)
c.new_path();c.set_line_width(3);c.arc(N/2,N/2,r*.55,0,7);c.stroke();c.new_path();c.set_line_width(2);c.arc(N/2,N/2,r*.985,0,7);c.stroke()
s.flush();a=np.frombuffer(s.get_data(),np.uint8).reshape(N,s.get_stride())[:,:N];Image.fromarray(a).convert('RGB').save('relogio.jpg',quality=90)
