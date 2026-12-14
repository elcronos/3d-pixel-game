"""Validate a cartridge and turn its data into an embedded, relocatable C++ header."""
import json
import os
from pathlib import Path
import re
import subprocess
from critic import critique, unique_keys
from generate import ROOT


def read(game, filename):
    return json.loads((game / filename).read_text(), object_pairs_hook=unique_keys)


def embed(game, out):
    out.mkdir(parents=True, exist_ok=True)
    meta = read(game, 'meta.json')
    art = read(game, 'art.json')
    for warning in critique(art):
        print('Art review:', warning)
    renderer = meta.get('renderer','isometric')
    if renderer not in ('isometric','2.5d'):
        raise ValueError('Unknown renderer. Choose isometric or 2.5d.')
    controls = meta.get('controls','move')
    if renderer=='2.5d' and controls=='duet':
        raise ValueError('Duet controls require the fixed board.')
    if controls not in ('move','duet'):
        raise ValueError('Unknown controls. Choose move or duet.')
    if controls == 'duet' and isinstance(meta.get('solution'),str) and re.search('[UDLR]',meta['solution']):
        raise ValueError('Duet controls only support A, B and wait in the solution')
    backdrops = ['auto','cavern','moonsea']
    bg = meta.get('background','auto')
    if bg not in backdrops or (renderer=='2.5d' and bg!='auto'):
        raise ValueError('Use auto, cavern or moonsea on boards. World backgrounds use auto.')
    text = ['#pragma once', '#define ISO_WORLD_3D '+str(int(renderer=='2.5d')),
            '#define ISO_DUET '+str(int(controls=='duet')), 'namespace cart {',
            'inline constexpr int background='+str(backdrops.index(bg))+';']
    for name,limit in [('title',22),('tagline',56),('a',7),('b',7),('solution',12000)]:
        value = meta[name]
        if not isinstance(value,str) or not value or len(value)>limit or not value.isascii() or not value.isprintable():
            raise ValueError(f'Invalid {name}. Use 1 to {limit} printable ASCII characters.')
        text.append(f'inline constexpr char {name}[]={json.dumps(value)};')
    if not re.fullmatch(r'(?:(?:[UDLR](?:\+[AB])?|[AB.])[0-9]* *)+', meta['solution'].strip()):
        raise ValueError('Unknown proof input')
    for name in ['sky','horizon','accent']:
        if not isinstance(meta[name],str) or not re.fullmatch('#[0-9a-fA-F]{6}',meta[name]):
            raise ValueError(f'Invalid RGB {name}')
        text.append(f'inline constexpr unsigned {name}=0x{meta[name][1:]};')
    text.append('inline constexpr unsigned palette[]={'+','.join('0x'+c[1:] for c in art['palette'])+'};')
    text.append('inline constexpr iso::Frame frames[]={')
    for name, rows in art['sprites'].items():
        if not re.fullmatch('[a-z][a-z0-9_]*', name):
            raise ValueError(f'Invalid sprite name {name}')
        text.append('{"%s","%s",%d,%d},' % (name, ''.join(rows),len(rows[0]),len(rows)))
    text+=['};','}']
    header = out/'autogen.hpp'
    put(header,'\n'.join(text)+'\n')
    return meta


def put(path, data):
    if not path.exists() or path.read_text()!=data:
        path.write_text(data)


def font(out):
    data=(ROOT/'games/wick-weir/assets/fonts/BreeSerif.ttf').read_bytes()
    put(out/'typeface.hpp','inline constexpr unsigned char bree[]={\n'+
        '\n'.join(','.join(map(str,data[i:i+32]))+',' for i in range(0,len(data),32))+'\n};\n')


def preflight(game):
    # Catch accidental platform dependencies. This check is not a sandbox.
    raw=(game/'game.hpp').read_text()
    code=re.sub(r'//[^\n]*|/\*.*?\*/|"(?:[^"\\]|\\.)*"|\'(?:[^\'\\]|\\.)*\'',' ', raw,flags=re.S)
    bad=re.search(r'#|\\|__|\b(?:asm|extern|volatile|reinterpret_cast|_Pragma|system|exec\w*|popen|fopen|open|remove|rename|write|read|socket|fork|spawn\w*|exit|abort|getenv|putenv|atexit|signal|raise|malloc|free|memcpy|new|delete|main|include|using\s+namespace)\b',code)
    if bad:
        raise ValueError('Cartridge requires a source review. Disallowed token '+bad.group())


def verify(game,out):
    out.mkdir(parents=True,exist_ok=True)
    preflight(game)
    meta=embed(game,out)
    exe=out/'proof'
    commands=[
        [os.environ.get('CXX','c++'),'-std=c++20','-O1','-Wall','-Wextra','-I'+str(ROOT/'lib'),
         '-I'+str(out),'-I'+str(game),str(ROOT/'lib/proof.cpp'),'-o',str(exe)],
        [str(exe)]
    ]
    for cmd in commands:
        environment = {'PATH':os.defpath, 'HOME':str(out)} if cmd[0]==str(exe) else None
        result=subprocess.run(cmd,text=True,capture_output=True,timeout=40,cwd=out,env=environment)
        log=result.stdout+result.stderr
        if result.returncode:
            raise ValueError(log[-2200:])
        if result.stderr:print(result.stderr[:600])
    (out/'route.log').write_text(log)
    print(log.strip().splitlines()[-1],flush=True)
    return meta
