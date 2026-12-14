"""Render 'A Lamp for Three Hills' and Wick & Weir sound cues with NumPy.

No samples. All pitches below are MIDI note numbers unless stated in Hz.
The two ambience stems wrap exactly, including their reflections.
"""
from pathlib import Path
import wave
import numpy as np
from numpy import sin, pi, exp, cos

dst=Path(__file__).resolve().parents[1]/'assets/audio'
R=22050
tau=2*pi
rng=np.random.default_rng(139)
def axis(s): return np.arange(round(s*R))/R
def hz(m): return 440*2**((m-69)/12)
def env(t,a=.006,d=.3,r=.03):
    return (1-exp(-t/a))*exp(-t/d)*np.clip((t[-1]-t)/r,0,1)
def glide(t,f,g,phase=0):
    return sin(tau*(f*t+.5*(g-f)*t*t/t[-1])+phase)
def noise(t,low,high):
    f=np.fft.rfftfreq(len(t),1/R)
    a=np.fft.rfft(rng.normal(size=len(t)))
    a*=np.where((f>=low)&(f<=high),1.,0.)
    y=np.fft.irfft(a,n=len(t))
    return y/max(.1,np.std(y))
def put(track,delay,tone,level=1,wrap=False):
    start=round(delay*R)
    if wrap: start%=len(track)
    if start>=len(track):return
    n=min(len(track)-start,len(tone))
    track[start:start+n]+=tone[:n]*level
    if wrap and n<len(tone): track[:len(tone)-n]+=level*tone[n:]
def hall(track,depth=1,wrap=False):
    out=track.copy()
    for ms,a in ((41,.072),(68,.106),(101,.072),(189,.062),(257,.081),(349,.039),(426,.023),(583,.014)):
        put(out,ms*.001,track,a*depth,wrap)
    return out
def save(name,y,peak=.8,loop=False):
    y-=y.mean()
    if not loop:
        y[-200:]*=np.linspace(1,0,200)
        y[:15]*=np.linspace(0,1,15)
    y=np.tanh(y/max(.00001,abs(y).max())*1.7)*peak
    with wave.open(str(dst/(name+'.wav')),'wb') as out:
        out.setnchannels(1);out.setsampwidth(2);out.setframerate(R)
        out.writeframes((32767*y).astype('<i2').tobytes())
    print(f'{name:<12} {len(y)/R:5.2f}s {20*np.log10(np.std(y)):4.1f} dB')
def chime(f,d,power=1):
    t=axis(4.5*d)
    y=np.zeros_like(t)
    for ratio,a in ((1,.88),(2.01,.28),(3.04,.14),(4.17,.18),(5.51,.08)):
        y+=a*sin(tau*f*ratio*t)*env(t,.003,d/ratio**power)
    return y
def pluck(m,d):
    t=axis(d);f=hz(m)
    # Nylon string with a softly detuned second course.
    y=np.zeros_like(t)
    for i,a in enumerate((.92,.48,.19,.14,.075,.03),1):
        w=tau*f*i*(1+.00011*i*i)
        y+=a*env(t,.004,d/(2.8+i*.7),.1)*(.75*sin(w*t)+.25*sin(w*1.003*t))
    y+=noise(t,1000,4400)*.067*env(t,.001,.016)
    return y
def flute(m,d):
    t=axis(d);f=hz(m)
    # Slow scoop into the air column, then vibrato.
    w=tau*f*(t+.00018*exp(-55*t)+.000069*sin(tau*5.35*t)*np.clip(t*2.2,0,1))
    y=sin(w)+.18*sin(2*w+.3)+.082*sin(3*w)+.038*sin(4*w)
    y+=noise(t,990,3610)*(.029+.075*exp(-30*t))
    return y*env(t,.062,d*1.45,.13)
def bow(m,d):
    t=axis(d); f=hz(m)
    w=tau*f*(t+.00011*sin(tau*4.8*t))
    return (sin(w)+.48*sin(2*w)+.21*sin(3*w)+.09*sin(5*w))*env(t,.38,d*1.35,.56)
def score():
    # 6/8, dotted quarter = 80. Six phrases follow the flooding and return.
    pulse=.25
    harmony={
        'G': (43,55,62,67,71,74), 'C': (36,55,60,64,67,74),
        'Bm':(35,54,59,62,66,71),'D': (38,57,62,66,69,76),
        'Em':(40,55,59,64,67,71),'Am':(33,52,60,64,69,72),
        'A':(33,52,61,64,69,76),'F':(41,53,60,65,69,76),
        'G/B':(35,55,62,67,71,74),'Ds':(38,57,62,67,69,74)
    }
    changes=('G C G D Em C G Ds '
             'G C Bm Em Am G/B C D '
             'Em Bm C G Am Em F D '
             'C D G/B Em C Am Ds D '
             'G C G D Em C G Ds '
             'Am G/B C D Em Am C Ds').split()
    y=np.zeros(round(len(changes)*6*pulse*R))
    for i,key in enumerate(changes):
        m=harmony[key]; base=i*6*pulse
        def note(beat,sound,level):
            put(y,base+beat*pulse,sound,level,True)
        note(0,pluck(m[0],2.2),.68)
        if i%8!=7:note(3,pluck(m[0]+12,1.4),.32)
        if i>=4 and i<=43:
            note(0,bow(m[1],2.2),.18)
            note(.04,bow(m[3],2.1),.106)
        pattern=([1,2,4,3,5,4],[1,3,4,2,3,4],[2,1,3,4,3,2],[1,2,3,4,5,3])[i%4]
        for j,index in enumerate(pattern):
            if (i%8==7 and j>2) or (i<4 and j==4) or (i>39 and j in (1,4)):continue
            delay=[.04,.0,.07,.02,.04,.11][j]+rng.uniform(-.016,.016)
            note(j+delay,pluck(m[index],1.55),[.55,.34,.4,.46,.38,.35][j])
        if i in (0,4,7,12,15,19,23,28,31,35,40,45,46):
            note(.1,chime(hz(m[4]+12),.73),.146)
        if 8<=i<40:
            t=axis(.18);sh=noise(t,3300,6900)*env(t,.012,.025)
            note(3.04,sh,.066)
            if i%4!=3: note(5.13,sh,.04)
    # (bar, eighth note, pitch, duration in eighths).
    melody=[
        (3,4,69,1),(3,5,71,1),(4,0,76,3),(4,3,74,2),(4,5,71,1),
        (5,0,67,5),(6,1,69,1.8),(6,3,71,1),(6,4,74,2),(7,0,69,4),
        (8,0,71,3),(8,3,74,3),(9,0,79,4),(9,4,76,1),(9,5,74,1),
        (10,0,71,3),(10,3,69,2),(11,0,67,5),(12,1,64,1),(12,2,67,1),
        (12,3,69,3),(13,0,71,4),(13,4,74,2),(14,0,76,3),(14,3,72,3),(15,0,69,4),
        (17,3,66,2),(17,5,67,1),(18,0,72,3),(18,3,71,2),(19,0,67,4),
        (20,2,64,1),(20,3,69,3),(21,0,67,4),(21,4,64,2),
        (22,0,65,3),(22,3,69,2),(23,0,66,4),(23,4,69,2),
        (24,0,76,2.5),(24,3,74,2),(24,5,72,1),(25,0,74,4),
        (25,4,71,2),(26,0,67,4),(26,4,69,1),(26,5,71,1),(27,0,76,5),
        (28,0,79,3),(28,3,76,3),(29,0,72,3),(29,3,69,3),(30,0,67,6),(31,0,66,4),
        (32,0,67,5),(33,1,72,2),(33,3,71,2),(34,0,67,2),(34,2,71,1),
        (34,3,74,3),(35,0,69,4),(35,4,69,1),(35,5,71,1),(36,0,76,3),
        (36,3,74,2),(36,5,71,1),(37,0,67,5),(38,1,69,2),(38,3,71,1),
        (38,4,74,2),(39,0,69,4),(40,0,72,4),(41,0,71,4),
        (42,1,67,2),(42,3,69,3),(43,0,66,4),(44,0,64,6)]
    for bar,beat,m,length in melody:
        put(y,pulse*(bar*6+beat+.04),flute(m,pulse*length+.09),.355,True)
    save('music',hall(y,1.56,True),.57,True)
def brook():
    t=axis(10)
    # Integer oscillation frequencies relative to loop length avoid an audible seam.
    y=noise(t,95,367)*.16+noise(t,580,1300)*.113+noise(t,1900,5500)*.046
    y*=.83+.085*sin(tau*t*.4)+.11*cos(tau*t*.7)
    for i in range(186):
        a=axis(rng.uniform(.055,.16));f=rng.uniform(350,1120)
        put(y,rng.uniform(0,10),glide(a,f*.8,f*1.3)*env(a,.009,.028),rng.uniform(.07,.26),True)
    save('water',hall(y,.7,True),.33,True)
def cues():
    t=axis(.22)
    y=.64*glide(t,166,46)*env(t,.005,.038)+.48*noise(t,160,540)*env(t,.001,.022)
    y+=.185*noise(t,1250,4100)*env(t,.009,.035)
    put(y,.045,noise(t,300,640)*env(t,.002,.019),.26)
    save('step',y,.45)
    t=axis(.49); y=noise(t,320,2300)*env(t,.007,.084)*.22
    for _ in range(9):
        a=axis(.17);f=rng.uniform(235,1040)
        put(y,rng.uniform(0,.132),glide(a,f*.8,f*1.58)*env(a,.004,.023),.34)
    save('splash',y,.54)
    t=axis(.5);y=noise(t,230,3800)*env(t,.033,.082)*.23
    y+=glide(t,488,131)*env(t,.023,.103)*.31
    put(y,.014,chime(hz(86),.092),.32)
    put(y,.046,chime(hz(78),.083),.22)
    save('throw',hall(y,.48))
    t=axis(.69);y=noise(t,1100,6300)*env(t,.08,.125)*.11
    y+=glide(t,382,1945)*env(t,.036,.148)*.21
    for i,n in enumerate((71,78,83,90)):
        put(y,.067*i,chime(hz(n),.145),.42)
    save('recall',hall(y,.68))
    t=axis(.39);y=noise(t,90,600)*env(t,.002,.024)*.59
    put(y,.015,chime(740,.105),.88); put(y,.036,chime(1109,.132),.36)
    save('land',y,.69)
    t=axis(.38);y=noise(t,290,1820)*env(t,.03,.05)+.27*noise(t,1400,5100)*env(t,.044,.074)
    y+=glide(t,223,31)*env(t,.031,.085)
    save('dash',y,.72)
    t=axis(1.8)
    y=noise(t,48,320)*env(t,.003,.091)*.42
    for i in range(6):
        a=axis(.19)
        click=glide(a,222-i*13,41)*env(a,.002,.046)+noise(a,190,870)*env(a,.002,.023)*.44
        put(y,.099+i*.105,click,.6)
    put(y,.06,noise(t,180,1400)*env(t,.265,.34),.32)
    put(y,.729,glide(t,126,14)*env(t,.007,.125),.72)
    put(y,.793,chime(hz(67),.27),.59)
    put(y,.88,chime(hz(74),.24),.45)
    save('gate',hall(y,.85))
    t=axis(.74)
    y=(noise(t,200,810)*.4+glide(t,327,70)*.47)*env(t,.036,.18)
    y+=noise(t,850,2100)*.39*env(t,.08,.24)*(.55+.45*cos(tau*23*t))
    save('smother',y,.8)
    t=axis(.72);y=t*0
    for i in range(3):
        croak=glide(t,162+48*i,820)*env(t,.014,.056)
        croak+=glide(t,324+96*i,1640)*env(t,.012,.044)*.53
        put(y,i*.164,croak)
    save('warn',hall(y,.58))
    t=axis(.72)
    y=noise(t,157,1450)*env(t,.005,.104)*.38
    y+=glide(t,208,17)*env(t,.001,.13)
    put(y,.11,glide(t,159,40)*env(t,.009,.17),.52)
    save('hit',y)
    for name,notes,gap,d,peak in [
        ('beacon',(55,62,67,71,74,79,86),.115,.7,.8),
        ('collect',(74,79,83,90),.076,.28,.78),
        ('checkpoint',(67,74),.099,.23,.51)]:
        y=axis(len(notes)*gap+3.6*d)*0
        for i,n in enumerate(notes):
            put(y,i*gap,chime(hz(n),d),.86**i)
        save(name,hall(y,1.4),peak)
    # Cast bronze bell at G3. Strike partials decay as the hum and prime linger.
    t=axis(7.44);y=t*0
    for i,(ratio,a,d) in enumerate(((.5,.45,1.94),(1,1,1.38),(1.2,.36,1.23),(1.5,.25,.87),(2,.61,1.1),
            (2.58,.27,.64),(3.02,.18,.45),(3.9,.11,.33),(5.15,.09,.28),(7.22,.07,.15))):
        w=tau*hz(55)*ratio*t
        y+=a*(.77*sin(w)+.23*sin(w*1.004))*env(t,.002,d)
    y+=noise(t,315,2800)*env(t,.001,.021)*.29
    for i,n in enumerate((67,71,74,79,83,86,91)):
        put(y,1.7+i*.29,chime(hz(n),.87),.28)
    save('bell',hall(y,2.2),.96)

if __name__=='__main__':
    dst.mkdir(exist_ok=True)
    cues();brook();score()
