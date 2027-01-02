# faz letras.jpg: cinco folhas de calendário de 1997 (março a julho)
import calendar,cairocffi as C
M=['MARÇO','ABRIL','MAIO','JUNHO','JULHO'];w,h=880,1200;s=C.ImageSurface(C.FORMAT_RGB24,w*5,h);c=C.Context(s)
def tx(t,x,y,z,cor,b=True):
    c.select_font_face('Inter',C.FONT_SLANT_NORMAL,C.FONT_WEIGHT_BOLD if b else C.FONT_WEIGHT_NORMAL);c.set_font_size(z);c.set_source_rgb(*cor);e=c.text_extents(t);c.move_to(x-e[4]/2,y);c.show_text(t)
for k,m in enumerate(M):
    X=k*w;c.rectangle(X,0,w,h);c.set_source_rgb(.90,.88,.81);c.fill();c.rectangle(X,0,w,250);c.set_source_rgb(.56,.11,.08);c.fill()
    for i in range(9):c.arc(X+80+i*90,34,13,0,7);c.set_source_rgb(.13,.06,.05);c.fill()
    tx(m,X+w/2,178,126,(.97,.94,.88));tx('1997',X+w/2,350,80,(.30,.27,.24))
    for i,d in enumerate('DSTQQSS'):tx(d,X+95+i*115,470,50,(.56,.11,.08) if i==0 else (.35,.32,.29))
    for r,sem in enumerate(calendar.Calendar(6).monthdayscalendar(1997,3+k)):
        for i,d in enumerate(sem):
            if d:tx(str(d),X+95+i*115,590+r*112,60,(.56,.11,.08) if i==0 else (.16,.15,.14),False)
            if d==13 and k==0:c.arc(X+95+i*115,569+r*112,54,0,7);c.set_source_rgb(.80,.10,.06);c.set_line_width(9);c.stroke()
s.write_to_png('/tmp/letras.png');from PIL import Image;Image.open('/tmp/letras.png').convert('RGB').save('letras.jpg',quality=88)
