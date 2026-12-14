"""Compose local narrated gameplay, chapter titles and WebVTT captions."""
from pathlib import Path
import html
import json
import math
import subprocess
import textwrap
import wave

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT/'build/tutorial'
DOCS = ROOT/'docs'
STORY = json.loads((DOCS/'tutorial.json').read_text())
CREAM, GOLD, MINT, MUTED = '#fff6da','#ffca68','#8be6cf','#bccde0'
FPS = 30


def run(*args, data=None):
    subprocess.run(args, input=data, check=True, cwd=OUT)


def ff(*args):
    run('ffmpeg','-nostdin','-v','error','-y',*args)


def plate(i, scene):
    slug, section, title, body, command, _ = scene
    game = 'Wick & Weir' if slug=='wick-weir' else json.loads((ROOT/'games'/slug/'meta.json').read_text())['title']
    items = ['<svg xmlns="http://www.w3.org/2000/svg" width="1280" height="720">']
    def rect(x,y,w,h,c,r=0):
        items.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{c}"/>')
    def label(x,y,text,size,color=CREAM,font='Arial',weight='bold',anchor='start'):
        items.append(f'<text x="{x}" y="{y}" font-family="{font}" font-weight="{weight}" font-size="{size}" fill="{color}" text-anchor="{anchor}">{html.escape(text)}</text>')
    rect(0,0,1280,720,'#101725')
    rect(0,0,1280,78,'#19253a')
    for x,y,w,h in [(0,1,7,4),(1,0,5,6),(3,2,1,2)]:
        rect(42+6*x,20+6*y,6*w,6*h,MINT)
    for x,y,w,h in [(1,2,1,3),(0,3,3,1),(4,3,1,1),(5,2,1,1)]:
        rect(45+6*x,18+6*y,6*w,6*h,'#172233')
    label(104,51,'3D Pixel Game',31,CREAM,'Georgia')
    label(1236,49,game,26,MINT,'Georgia',anchor='end')
    rect(420,111,824,474,'#293950',12)
    label(42,183,section,19,MINT)
    for j,line in enumerate(title.split('|')):
        size=min(51, int(515/max(1,len(line))))
        label(40,266+66*j,line,size,CREAM if j==0 else GOLD,'Georgia')
    for j,line in enumerate(body.split('|')):
        label(43,410+39*j,line,25,MUTED,'Arial','normal')
    for n in range(len(STORY)):
        rect(44+23*n,544,16,6,GOLD if n==i else MINT if n<i else '#33445c')
    rect(37,612,1206,75,'#20314b',10)
    label(64,660,command,min(26,int(1800/max(len(command),1))),CREAM,'Menlo')
    items.append('</svg>')
    run('rsvg-convert','-o',f'plate-{i}.png',data=''.join(items).encode())


def stamp(sec):
    ms=round(1000*sec)
    return f'{ms//3600000:02d}:{ms//60000%60:02d}:{ms//1000%60:02d}.{ms%1000:03d}'


def main():
    cues, total = ['WEBVTT',''], 0
    for i, scene in enumerate(STORY):
        slug = scene[0]
        plate(i,scene)
        voice = OUT/f'voice-{i}.wav'
        with wave.open(str(voice),'rb') as audio:
            speech = audio.getnframes()/audio.getframerate()
        duration=math.ceil((speech+.95)*FPS)/FPS
        parts=textwrap.wrap(scene[-1],70,break_long_words=False)
        start=total+.30
        for part in parts:
            stop=start+speech*len(part)/sum(map(len,parts))
            cues.extend([stamp(start)+' --> '+stamp(stop),'\n'.join(textwrap.wrap(part,38)),''])
            start=stop
        total+=duration
        if slug=='wick-weir':
            film=ROOT/'games/wick-weir/docs/occlusion.mp4'
        elif slug=='gust-and-gable':
            film=ROOT/'games/gust-and-gable/docs/rotation.mp4'
        else:
            film=OUT/f'{slug}.mp4'
        graph=('[1:v]fps=30,scale=800:450:flags=lanczos,setsar=1[v];'
               '[0:v][v]overlay=432:123,format=yuv420p,fade=in:d=0.16:color=0x101725,'
               f'fade=out:st={duration-.18:.4f}:d=0.18:color=0x101725[video];'
               '[2:a]aresample=48000,adelay=300:all=1,apad[voice]')
        ff('-loop','1','-framerate','30','-i',f'plate-{i}.png','-stream_loop','-1','-i',film,
           '-i',voice,'-filter_complex',graph,'-map','[video]','-map','[voice]','-t',str(duration),
           '-c:v','libx264','-crf','18','-preset','veryfast','-threads','4','-pix_fmt','yuv420p',
           '-c:a','pcm_s16le',f'part-{i}.mkv')
        print(i,slug,stamp(total),flush=True)
    (DOCS/'tutorial.vtt').write_text('\n'.join(cues).rstrip()+'\n')
    (OUT/'join.txt').write_text(''.join(f"file 'part-{i}.mkv'\n" for i in range(len(STORY))))
    ff('-f','concat','-safe','0','-i','join.txt','-c:v','copy','-af','loudnorm=I=-16:TP=-1.5:LRA=9',
       '-c:a','aac','-b:a','128k','-ar','48000','-movflags','+faststart','-metadata',
       'title=Make your own pixel game',DOCS/'tutorial.mp4')
    ff('-ss','2','-i',DOCS/'tutorial.mp4','-frames:v','1',DOCS/'poster.png')


if __name__=='__main__':
    main()
