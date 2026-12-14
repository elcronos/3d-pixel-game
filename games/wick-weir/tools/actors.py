"""Wick & Weir • draw the original actor atlas and app mark.

Run with Pillow. Directions turn counterclockwise from down on screen.
Animation columns 0–1 rest, 2–7 step, 8–10 toss, 11–13 dash, 14–16 catch.
The second set includes the lit hurricane lamp. Bottom row contains props.
"""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter, ImageOps
from math import sin,cos,pi

assets=Path(__file__).resolve().parents[1]/'assets'

# Mulberry ink, madder wool, fennel and brass.
ink='#261c30'; line='#422239'; plum='#641d39'; burg='#982139'
red='#d92c31'; coral='#ff5940'; peach='#ff9260'; clay='#ac4b39'
gold='#fda63b'; yellow='#ffdc65'; pale='#fff399'; white='#fffde4'
cream='#ffdc92'; skin='#ffb16b'; blush='#e66c4c'; hair='#623037'
copper='#b85130'; tawny='#d37838'; wood='#844035'
blue='#244451'; teal='#24716c'; jade='#4ca878'; fennel='#a9d660'
blackberry='#101e34'; denim='#364167'; heather='#675370'

def new(w=48,h=48):
    return Image.new('RGBA',(w,h))

def bordered(im,color=ink,n=1):
    a=im.getchannel('A').filter(ImageFilter.MaxFilter(1+2*n))
    result=Image.new('RGBA',im.size,color)
    result.putalpha(a)
    result.alpha_composite(im)
    return result

class Pen:
    def __init__(self,im,x=0,y=0):
        self.d=ImageDraw.Draw(im); self.x=x; self.y=y
    def points(self,p):
        return [(self.x+x,self.y+y) for x,y in zip(p[::2],p[1::2])]
    def poly(self,c,*a): self.d.polygon(self.points(a),fill=c)
    def box(self,c,*a): self.d.rectangle(self.points(a),fill=c)
    def round(self,c,*a): self.d.ellipse(self.points(a),fill=c)
    def stroke(self,c,*a,w=1): self.d.line(self.points(a),fill=c,width=w)
    def dot(self,c,x,y): self.d.point((self.x+x,self.y+y),fill=c)
    def spark(self,c,x,y,s=2):
        self.stroke(c,x-s+1,y,x+s-1,y)
        self.stroke(c,x,y-s,x,y+s)
        if s>2: self.round(c,x-1,y-1,x+1,y+1)

def lamp(im,x,y,t):
    # Top of the handle is the grip point.
    p=Pen(im,x,y)
    b=p.box; l=p.stroke; f=p.poly
    l(ink,-3,5,-3,2,-1,0,1,0,3,2,3,5)
    l(gold,-2,2,-1,1,1,1,2,2)
    f(ink,-4,6,-2,4,-2,3,2,3,2,4,4,6,4,7,3,7,3,11,4,12,4,13,-4,13,-4,12,-3,11,-3,7,-4,7)
    b(tawny,-2,4,2,5); b(pale,-2,4,0,4);b(gold,-3,5,-1,5)
    b(tawny,-3,12,3,12);b(pale,-3,12,0,12)
    b(gold,-2,7,2,10);b(yellow,-1,7,1,10)
    b(white,-1,9,1,10);b(white,0,[8,7,8,8][t],0,9)
    p.dot(white,[-1,1,0,-1][t],8)
    b('#ffac42',-3,7,-3,10)
    p.dot(pale,-3,10)
    if t%2==0:p.dot(gold,4,9)

def head(im,x,y,d,t,run):
    # Broad felt brim, copper curls, upright feather, brass sun clasp.
    p=Pen(im,x,y)
    b=p.box; o=p.round; f=p.poly; l=p.stroke; q=p.dot
    o(ink,-9,-6,9,7); b(ink,-9,-1,9,4)
    o(hair,-8,-5,8,6); b(hair,-8,0,8,4)
    if d<3:
        dx=[0,2,4][d]
        p.x+=dx
        o(blush,-7,-4,7,6)
        b(skin,-6,0,6,4); b(skin,-4,4,4,5)
        b(cream,-3,2,5,4);b(cream,-1,5,3,5)
        if d==2:
            b(skin,5,1,7,3); b(cream,5,2,7,3)
            b(blush,-4,3,0,4)
        else:
            b(blush,-6,3,-4,4);b(blush,4,3,6,4)
        for ex in [[-4,3],[-2,4],[2]][d]:
            if run:
                l(ink,ex-1,0,ex+1,1,ex+1,2);b(ink,ex,1,ex,2)
            else:
                b(ink,ex,0,ex+1,2);q(white,ex,0);q(ink,ex-1,-1)
        q(clay,[0,2,4][d],4)
        f(hair,-8,-5,7,-4,6,-1,4,-2,2,0,1,-1,-2,-2,-5,1,-6,4,-8,3)
        f(copper,-7,-3,-1,-3,-4,0,-4,-1,-6,1,-6,3,-7,2)
        q(gold,-6,0)
        if d==0:
            b(hair,6,-1,7,3);b(copper,6,0,6,2)
        p.x-=dx
    else:
        f(copper,-7,0,-3,2,1,0,5,2,8,0,7,4,5,3,4,5,2,4,0,5,-5,4)
        if d==3:
            b(skin,8,2,9,3);b(blush,7,4,8,4); b(hair,6,1,7,3)
        l(tawny,-6,1,-4,2,-2,2); q(tawny,2,2)
        b(ink,-4,5,2,7); b(copper,-3,5,1,6); b(gold,-2,5,0,5)
    f(hair,-9,-2,-6,0,-7,3,-5,4,-8,5,-10,4,-9,2)
    l(copper,-9,0,-8,1,-9,3,-8,3);q(tawny,-9,3)
    # Felt hat and ochre grosgrain ribbon.
    f(ink,-12,-4,-10,-6,-8,-6,-6,-11,-3,-13,3,-13,7,-10,9,-6,12,-4,12,-2,8,-1,3,-2,-3,-2,-9,-1,-12,-2)
    f(blue,-10,-4,-7,-6,-5,-10,-3,-12,3,-12,7,-9,8,-6,11,-4,11,-3,9,-2,4,-3,-4,-3,-8,-2,-11,-3)
    f(teal,-7,-6,-5,-10,-3,-12,3,-12,6,-9,3,-8,2,-7,-2,-6)
    f(jade,-6,-8,-4,-11,2,-11,-1,-10,-3,-8)
    l(fennel,-4,-11,-2,-11)
    l(wood,-7,-6,-1,-7,7,-6)
    l(gold,-7,-5,-1,-6,7,-5); l(yellow,-6,-5,-1,-6)
    l(jade,-11,-4,-7,-4,-3,-4,0,-4)
    q(fennel,-10,-4)
    # One flicking firetail feather.
    delta=1 if t in (1,2,4,6) else 0
    if run: delta=3
    f(ink,-6,-6,-10,-7,-13,-15+delta,-10,-15+delta,-6,-11)
    f(gold,-6,-7,-10,-9,-12,-14+delta,-10,-14+delta,-7,-11)
    l(pale,-11,-13+delta,-9,-10,-9,-9)
    b(ink,-7,-8,-4,-5);b(gold,-6,-7,-5,-6);q(white,-6,-7)

def actor(d,t,lit):
    im=new()
    if d>4:
        return ImageOps.mirror(actor(8-d,t,lit))
    walk=2<=t<8; toss=8<=t<=10; run=11<=t<=13; catch=t>=14
    stride=([0,2,3,0,-2,-3][t-2] if walk else 0)
    bob=([0,-1,-1,0,-1,-1][t-2] if walk else [0,1][t] if t<2 else [1,-1,0,2,2,2,0,-1,0][t-8])
    side=[0,1,2,1,0][d]
    lean=[0,0,0,0,0,0,0,0,-1,1,1,1,2,1,1,0,0][t]*side
    x=22+lean; y=32+bob
    # Staggered boots with metal heels.
    for leg in (1,-1):
        lift=max(0,-leg*stride) if walk else 0
        px=22+leg*(4-side)+int(leg*stride*side*.73)
        if run:
            lift=[3,5,4][t-11] if leg==-1 else 1
            px=22+leg*(4+side)
        py=46-lift
        p=Pen(im,px,py)
        p.stroke(ink,22-px+leg*3,36-py,0,-2,w=6)
        p.box(blue,-2,-8,2,-2)
        p.box(jade,-2,-7,-2,-4)
        p.box(ink,-3,-4,3,0)
        p.box(hair,-2,-4,2,-1)
        p.box(wood,-2,-2,2+side,-1)
        p.box(gold,-2,-4,2,-4)
        p.box(tawny,-2+side,-2,0+side,-2)
    p=Pen(im,x,y)
    b=p.box; f=p.poly; l=p.stroke; q=p.dot
    swing=(-1 if stride<0 else 1) if walk else (1 if t==1 else 0)
    # Split coat and belt.
    f(ink,-6,-5,5,-6,9,7,4,9,-7,9,-9,7)
    b(blue,-6,-3,6,7); b(teal,-3,0,5,6); b(yellow,1,0,1,6)
    b(hair,-7,3,6,4);b(gold,0,3,2,4); q(cream,0,3)
    # Scarf tail and cape sweep away from the direction of travel.
    tx=-9-(3 if walk else 1)+swing-(6 if run else 0)
    if d and (run or walk or toss):
        f(ink,-3,-5,tx-1,-7+swing,tx-3,-5+swing,tx+1,-4+swing,tx-1,-2+swing,-4,-1)
        f(red,-3,-5,tx,-6+swing,tx-2,-5+swing,tx+2,-4+swing,tx,-3+swing,-4,-2)
        l(coral,-7,-5,tx,-6+swing)
    lx=tx-(2 if d>=2 else 0)
    hy=6-(4 if run else 0)+swing
    rx=7+(2 if d==0 else 0)
    f(ink,-6,-6,6,-6,rx,5,rx-1,7,-3,7,lx+3,hy+1,lx,hy,-8,0)
    f(plum,-6,-5,5,-5,rx-1,4,rx-2,6,-2,6,lx+2,hy,lx+1,hy,-7,0)
    f(burg,-6,-5,4,-5,rx-2,3,2,4,-4,5,lx+2,hy-1,-7,0)
    f(red,-6,-4,4,-5,3,2,-2,1,-5,3,-7,2,lx+4,hy-2,-7,-1)
    l(coral,-7,1,-9,hy-2,lx+3,hy-2)
    l(gold,lx+2,hy-1,-5,5,0,5)
    if d<3:
        edge=side*2
        f(ink,edge,-3,edge+1,0,edge+4,8,edge-4,8)
        f(teal,edge,0,edge+2,7,edge-3,7)
        l(yellow,edge,-1,edge-4,7)
        if d!=2: l(gold,edge+1,1,edge+4,7)
        b(hair,edge-2,5,edge+2,6); q(gold,edge,5)
    else:
        f(coral,-3,-1,4,-1,4,1,1,3,-3,1)
        p.spark(pale,1,2,2)
    # Free mitten, lit cuff.
    if d<2:
        mx=-8-(2 if run else 0)
        my=1+(stride//2)
        b(ink,mx-2,my-1,mx+2,my+4)
        b(gold,mx-1,my,mx+1,my+1);b(wood,mx-1,my+2,mx+1,my+3)
        q(cream,mx-1,my+2)
    # Scarf.
    b(ink,-6,-6,7,-2); b(coral,-6,-5,6,-3)
    b(peach,-4,-4,2,-4); b(gold,2,-3,4,-2); q(pale,3,-3)
    if d==2: b(plum,5,-4,8,-3)
    hx,gy=(12,0)
    if walk: hx+=stride//2; gy=0 if stride<0 else -1
    if toss: hx,gy=[(7,-3),(15,-8),(15,-4)][t-8]
    if run: hx,gy=(11,-3)
    if catch: hx,gy=[(16,-3),(13,-6),(9,-1)][t-14]
    if not lit and (t<8 or run):hx,gy=(8+int(-stride*0.9),3 if not run else -1)
    if d==0 and toss: hx-=4; gy+=5
    if d==4 and (toss or catch):hx-=3;gy-=4
    def arm():
        armx=5 if d==0 else 3
        l(ink,armx,-2,hx,gy,w=7)
        l(burg,armx,-2,hx,gy,w=5)
        l(coral,armx,-3,hx,gy-1,w=2)
        b(ink,hx-3,gy-2,hx+2,gy+2)
        b(gold,hx-2,gy-1,hx-1,gy+1)
        b(wood,hx,gy-1,hx+1,gy+1);q(cream,hx,gy-1)
        if lit: lamp(im,x+hx+1,y+gy,t%4)
    if d>=3: arm()
    head(im,x+(1 if run else 0),y-8,d,t,run)
    if d<3: arm()
    return bordered(im)

def moth(t):
    im=new();p=Pen(im,23,42)
    f=p.poly;b=p.box;l=p.stroke
    # Split luna wings, moon-white forewing, bruised violet beneath.
    a=[-9,-5,-1,-5][t]
    f('#634991',0,-1,-3,-6,-9,-7,-6,-2,-10,1,-6,3,-4,3,0,0)
    f('#d8a5ed',0,-2,-8,-5,-4,-2,-8,1,-5,1,-2,0)
    f('#8974cc',0,-2,-1,a,-7,a-3,-11,a-3,-10,a+1,-6,a+5,-3,a+5)
    f('#ffe6fb',-1,-2,-2,a+1,-9,a-2,-8,a+1,-6,a+3,-3,a+4)
    l('#c78beb',-7,a,-5,a+1,-3,a+1)
    p.dot('#8253aa',-6,a); b(ink,-3,-2,3,0); b('#46365e',0,-4,4,0)
    b('#fff9c3',2,-3,4,-2); b('#e88558',1,-1,4,-1)
    l(ink,2,-4,2,-5,4,-6);l(ink,3,-4,5,-5,6,-5)
    p.dot(pale,6,-5);p.dot(pale,4,-6)
    return bordered(im)

def newt(frame):
    im=new();t=frame%4;mode=frame//4
    p=Pen(im,24,43+[0,-1,-2,-1][t]-[0,4,7][mode])
    o=p.round;l=p.stroke;b=p.box;f=p.poly
    # Lagoon newt with pink cheek gills.
    deep='#202750'; shell='#4a4c8d'; aqua='#51c8b1'; sky='#ade4c9'
    if mode:
        o(deep,-10,-5,10,8);o(teal,-7,-4,7,6)
        o(aqua,-5,-3,5,5)
        for k in (-1,1):
            l(deep,k*8,-3,k*14,2,k*14,4,w=6)
            l(shell,k*9,-3,k*14,2,k*14,3,w=4)
            for i in (-1,0,1):
                l(sky,k*14,3,k*(14+i*3),5+i)
    for k in (-1,1):
        for i in range(3):
            x=12+i*2; y=-14+5*i-[0,4,7,4][t]//2
            if mode: y-=2
            l(plum,k*7,-6,k*x,y,w=4)
            l(coral,k*7,-6,k*x,y,w=2);p.dot(peach,k*x,y)
    o(deep,-13,-13,13,1);o(shell,-12,-13,12,-2)
    o('#5776a3',-8,-14,8,-6);o(aqua,-5,-14,5,-11)
    l(sky,-3,-13,1,-13)
    for k in (-1,1):
        x=k*7
        o(deep,x-4,-14,x+4,-5);o(ink,x-3,-13,x+3,-6)
        o(yellow if mode==0 else '#ff553c',x-2,-12,x+2,-7)
        b(ink,x-1,-12,x,-8);p.dot(white,x+1,-11)
        if mode: l(ink,k*11,-15,k*4,-11,w=3)
        l('#b995cc',k*11,-5,k*9,-5)
    o('#90cbc3',-8,-6,8,0)
    l(deep,-6,-4,0,-3,6,-4,w=2)
    if mode==2:
        o(plum,-7,-7,7,3);o(ink,-6,-6,6,0)
        o(coral,-4,-1,4,2)
        for x in (-4,3):f(white,x-1,-6,x,-3,x+1,-6)
    else:
        for x in (-3,2):p.dot(deep,x,-6)
    result=bordered(im)
    p=Pen(result,24,45)
    p.stroke('#65d7cc',-18,-1,-12,0,-5,0,0,1,8,0,18,-1)
    p.stroke('#ceffe0',-15,-1,-12,0,-8,0)
    p.stroke('#ceffe0',6,0,13,0)
    return result

def mark():
    # Tiny enamel sign, squared for the app switcher.
    im=new(64,64)
    p=Pen(im)
    for i,c in enumerate([ink,blue,teal]):
        p.d.rounded_rectangle((3+i,3+i,60-i,60-i),radius=13-i,fill=c)
    p.d.rounded_rectangle((6,6,57,57),radius=10,fill=blue)
    p.d.rounded_rectangle((8,8,55,55),radius=8,fill=blackberry)
    for j,c in [(22,blue),(18,teal),(14,tawny),(11,gold)]:
        p.round(c,32-j,35-j,32+j,35+j)
    for k in (-1,1):
        p.stroke(teal,32+k*4,54,32+k*15,49,32+k*21,36,w=2)
        for i in range(4):
            x=32+k*(10+i*3);y=53-4*i
            p.poly(jade,x,y,x-k*3,y-2,x-k*3,y-6,x,y-4)
            p.poly(fennel,x,y,x+k*4,y-1,x+k*6,y-4,x+k*3,y-4)
    a=new(20,20);lamp(a,10,3,1)
    a=bordered(a)
    im.alpha_composite(a.resize((60,60),Image.Resampling.NEAREST),(1,0))
    p.spark(white,15,22,3);p.spark(yellow,46,13,2)
    p.spark(pale,50,28,2);p.dot(white,12,30);p.dot(white,20,14)
    p.spark(white,33,36,4)
    return im.resize((1024,1024),Image.Resampling.NEAREST)

def build():
    out=new(34*48,9*48)
    for d in range(8):
        for t in range(34):
            out.paste(actor(d,t%17,t>=17),(48*t,48*d))
    for i in range(4):
        a=new();lamp(a,23,33,i)
        out.paste(bordered(a),(48*i,384))
        out.paste(moth(i),(48*(4+i),384))
    for i in range(12):
        out.paste(newt(i),(48*(8+i),384))
    out.save(assets/'actors.png',optimize=True)
    app=mark()
    app.save(assets/'icon.png')
    app.save(assets/'icon.icns',sizes=[(2**i,2**i) for i in range(4,11)])

if __name__=='__main__':build()
