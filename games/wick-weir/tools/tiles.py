"""Bake the Wick & Weir material palette. Run from project root with Python/Pillow."""
from PIL import Image, ImageDraw
from random import Random
r=Random(41)
atlas=Image.new('RGBA',(144,144))
def tile(base):
    global t,p
    t=Image.new('RGBA',(32,32),base)
    p=ImageDraw.Draw(t)
def stamp(i):
    # Duplicate both outside texels so no sample ever bleeds to the next material.
    for u in range(-2,34):
        for v in range(-2,34):
            atlas.load()[i%4*36+2+u,i//4*36+2+v]=t.load()[max(0,min(u,31)),max(0,min(v,31))]
def box(x,y,w,h,c):
    p.rectangle((x,y,x+w-1,y+h-1),c)
def glint(x,y,c):
    box(x-1,y,3,1,c)
    box(x,y-1,1,3,c)
def knot(x,y,a,b):
    box(x-3,y,8,2,a)
    box(x-1,y-1,4,4,a)
    box(x,y,2,2,b)
def cluster(x,y,w,c):
    box(x,y,w,2,c)
    box(x+2,y-1,w-3,4,c)
    box(x+w//3,y-2,w//2,3,c)

tile('#ffffff')
stamp(0)
# These first three relief maps take the local ground palette at bake time.
tile('#ececcc')
for x,y,w in [(3,2,8),(12,13,12),(25,24,7),(-5,25,9)]:
    cluster(x,y,w,'#e5ebca')
for x,y in [(6,9),(20,5),(14,23),(26,16),(3,30),(1,20)]:
    c=r.choice(['#d8e4ca','#fdfad7'])
    box(x,y,3,1,c)
    box(x+2,y-1,2,1,c)
    if x%4:
        box(x-1,y-1,1,1,c)
        box(x,y-2,1,1,c)
stamp(1)
tile('#fff7dd')
for x,y,w in [(8,6,10),(1,28,10),(18,17,12),(-3,11,7)]:
    cluster(x,y,w,'#f6eecd')
for x,y in [(10,9),(21,2),(24,20),(14,16),(3,23)]:
    box(x,y,4,1,'#cdba9d')
    box(x+1,y-1,3,1,'#fffef0')
    box(x+5,y-2,1,1,'#e9cfaa')
stamp(2)
tile('#f2f6f8')
for x,y,w in [(2,12,15),(12,13,10),(15,29,14),(5,26,6),(11,2,13),(2,18,4)]:
    box(x,y,w,1,'#eaeef1')
    box(x+2,y-1,w//2,1,'#ffffff')
stamp(3)
tile('#eee4cd')
p.polygon([(7,0),(20,0),(13,7),(11,7),(9,9),(2,9)],'#fff6e0')
p.polygon([(0,15),(9,11),(12,11),(22,5),(29,7),(28,11),(19,14),(5,19),(0,18)],'#e6dcc5')
p.polygon([(0,28),(12,21),(16,21),(22,17),(26,17),(32,11),(32,32),(0,32)],'#d6cdbb')
p.line([(3,30),(9,25),(13,25),(17,21)],'#c1b7ae',1)
box(23,3,3,1,'#cdc8bb')
stamp(4)
tile('#977570')
for j in range(4):
    for i in range(-1,3):
        x=16*i+8*(j%2)
        y=8*j
        fill=r.choice(['#efcc9b','#e8c89e','#ffdfb8','#f8d3a5'])
        box(x,y,15,7,fill)
        box(x+1,y-1,13,9,fill)
        box(x,y,1,5,'#fff0c8')
        box(x+1,y,8,1,'#fff5cd')
        box(x+2,y+6,12,2,'#c39a80')
        box(x+8,y+5,4,1,'#dab591')
stamp(5)
tile('#fff4ce')
for x,y in [(7,12),(21,6),(25,27),(2,23),(18,1)]:
    box(x,y,5,2,'#f0dfba')
    box(x+4,y-2,3,1,'#ebd7ab')
    box(x+5,y,2,1,'#fff4ce')
stamp(6)
tile('#c7895d')
for y in [0,7,15,24]:
    p.line([(0,y),(12,y+1),(16,y+1),(21,y+3),(32,y+3)],'#975440',2)
    p.line([(0,y+2),(12,y+3),(16,y+3),(21,y+5),(32,y+5)],'#e3a66d',1)
knot(9,10,'#7c4335','#b77142')
knot(24,27,'#a8654e','#d99750')
stamp(7)
tile('#784034')
for x in [0,8,16,24]:
    box(x,0,7,32,r.choice(['#cb8452','#dd9f6c','#be714f']))
    p.line([(x+2,0),(x+2,8),(x+4,15),(x+4,21),(x+2,25),(x+2,32)],'#ad6a49',1)
    box(x,0,1,26,'#efb476')
    box(x+6,7,1,26,'#975440')
stamp(8)
# Four staggered courses of hand-cut curved pantiles.
tile('#913b32')
for j in range(3,-1,-1):
    for i in range(-1,5):
        x=8*i+4*(j%2)
        y=8*j
        fill=r.choice(['#cb4d36','#dc5939','#ec6940','#da5232','#e7633f'])
        box(x+1,y-1,7,7,fill)
        box(x+2,y+6,5,1,fill)
        box(x+1,y,1,5,'#b04230')
        box(x+3,y-1,3,5,'#f58047')
        box(x+3,y+4,2,2,'#ffaa5e')
        box(x+7,y+3,1,3,'#aa3d30')
        box(x+2,y+7,5,1,'#953833')
stamp(9)
tile('#7fa779')
for j in range(4,-1,-1):
    for i in range(-1,4):
        x=12*i+5*(j%2)
        y=8*j
        h=r.randrange(4)
        fill=r.choice(['#b9d293','#e0e7a7','#b6d895','#99c48d'])
        def bough(y,c):
            p.polygon([(x,y+4),(x+5,y-1),(x+8,y),(x+14,y+5),(x+11,y+4),
                       (x+11,y+6),(x+8,y+5),(x+7,y+8+h),(x+4,y+5),(x+1,y+6),
                       (x+3,y+3)],c)
        bough(y+3,'#517e71')
        bough(y,fill)
        box(x+3,y+2,4,1,'#f1efac')
stamp(10)
tile(None)
for x,y in [(3,15),(10,5),(15,13),(26,9),(22,19)]:
    p.line([(16,35),(x,y+4),(x,y)],'#648038',2)
    p.line([(16,35),(x-1,y+4)],'#bcd751',1)
    glint(x,y+2,'#e37534')
    glint(x,y,'#fff9c3')
    box(x,y,1,1,'#ffcd47')
stamp(11)
tile(None)
for x,h,c in [(9,11,'#68733b'),(6,5,'#e1d371'),(1,13,'#b2bc4a'),(29,12,'#fff590'),
             (23,3,'#e9c065'),(15,8,'#948c31'),(20,19,'#e7d047')]:
    p.polygon([(14,31),(x,h),(19,31)],c)
    if h<=8:
        box(x-1,h-3,3,9,'#823a2b')
        box(x-1,h-3,2,5,'#bb5e31')
        box(x-1,h-3,1,2,'#efaa57')
stamp(12)
tile(None)
for x,h,c in [(7,1,'#e3e398'),(27,4,'#f2e87d'),(17,0,'#95b750'),(3,11,'#788d34'),
             (26,20,'#cad343'),(10,15,'#eecd54'),(22,10,'#fff795')]:
    p.polygon([(13,31),(x,h),(20,31)],c)
stamp(13)
tile(None)
for x,y in [(1,19),(6,15),(25,14),(13,7),(15,20),(19,12),(8,21),(23,22)]:
    cluster(x-4,y,12,'#385c44')
    cluster(x-3,y-2,10,'#698d42')
    cluster(x-1,y-4,7,'#a8c640')
    box(x+1,y-6,4,1,'#dfdb60')
    if x%3:
        glint(x+4,y,'#d95138')
        box(x+4,y-1,1,1,'#ffaf63')
box(12,24,5,8,'#486a3d')
stamp(14)
tile('#b6cc5f')
for x,y in [(1,19),(6,15),(25,14),(13,7),(15,20),(19,12),(8,21),(23,22)]:
    cluster(x-4,y,12,'#91a754')
    cluster(x-1,y-4,7,'#c7d651')
stamp(15)
atlas.save('assets/tiles.png')
