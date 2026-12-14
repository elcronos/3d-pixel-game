"""Assemble playable sites and only their explicitly public companion files."""
from html import escape
import json
from pathlib import Path
import shutil
import zipfile

ROOT = Path(__file__).resolve().parents[1]
REPO = 'https://github.com/elcronos/3d-pixel-game'
# Insertion order is the curated shelf. Other cartridges appear automatically.
SHELF = {
    'comet-rally': ('Racing', 'Thread the gates and beat Violet across three skyways.'),
    'ember-vale': ('Action RPG', 'Time a pulse, dodge the curses and choose your next power.'),
    'sprout-cafe': ('Simulation', 'Bake pies, stir jam and keep the cafe profitable until closing.'),
    'cloudbound': ('Platformer', 'Jump and dash across the clouds before you lose your footing.'),
    'tide-cup': ('Sports', 'Dive for the ring and smash it past the crab. First to three wins.'),
    'moss-vault': ('Roguelike', 'Find a key and escape three shifting floors of the vault.'),
    'frostwatch': ('Survival', 'Gather fuel and keep the signal fire alive until dawn.'),
    'neon-tides': ('Rhythm', 'Play the sun and moon drums at a midnight concert.'),
    'velvet-heist': ('Stealth', 'Slip past moon owls and bring three stolen stars home.'),
    'wick-weir': ('Action puzzle', 'Distract the moths, open the sluices and ring the hilltop bell.'),
    'gust-and-gable': ('Wind puzzle', 'Steer sails through the orchard and wake the windmill.'),
    'floe-post': ('Ice puzzle', 'Slide between icebergs to deliver six letters across three floes.'),
    'chime-grove': ('Musical memory', 'Follow the flowers and conduct three melodies before dusk.'),
}


def assemble(slugs):
    web = ROOT / 'dist/all/web'
    web.mkdir(parents=True, exist_ok=True)
    links = []
    public = {'index.html', '.nojekyll', 'BreeSerif.ttf', 'BreeSerif-LICENSE.txt'}
    for slug in sorted(slugs, key=lambda s:list(SHELF).index(s) if s in SHELF else len(SHELF)):
        source = ROOT / 'games' / slug
        game = ROOT / 'dist' / slug / 'web'
        target = web / slug
        target.mkdir(exist_ok=True)
        if slug == 'wick-weir':
            title, mode = 'Wick & Weir', '2.5D'
            names = ('index.html', 'wick.js', 'wick.wasm', 'wick.data', 'touch.js', 'icon.png')
            fallback = ''
        else:
            meta = json.loads((source/'meta.json').read_text())
            title = meta['title']
            mode = '2.5D' if meta.get('renderer') == '2.5d' else 'Isometric'
            fallback = meta['tagline']
            names = ('index.html', 'game.js', 'game.wasm', 'touch.js', 'BreeSerif-LICENSE.txt')
        for name in names:
            shutil.copyfile(game/name, target/name)
            public.add(slug+'/'+name)
        genre, tag = SHELF.get(slug, ('Arcade',fallback))
        cover = source / 'docs/play.png'
        picture = '<span class="cover"></span>'
        if cover.is_file():
            shutil.copyfile(cover, web/(slug+'.png'))
            public.add(slug+'.png')
            picture = f'<img src="{slug}.png" alt="" width="640" height="360">'
        prompt = ROOT / 'briefs' / (slug+'.txt')
        button = ''
        if prompt.is_file():
            (web/'prompts').mkdir(exist_ok=True)
            file = 'prompts/'+slug+'.txt'
            shutil.copyfile(prompt,web/file)
            public.add(file)
            button = f'<a class="prompt" href="{file}" data-title="{escape(title)}" aria-label="Read the prompt for {escape(title)}">Prompt</a>'
        links.append(f'<article data-mode="{mode}"><a class="game" href="{slug}/">{picture}'
                     f'<div class="body"><span class="tag">{escape(genre)}</span>'
                     f'<span class="mode">{mode}</span><h2>{escape(title)}</h2>'
                     f'<p>{escape(tag)}</p><strong>Play &nbsp; ▶</strong></div></a>{button}</article>')
    for name in ('BreeSerif.ttf','BreeSerif-LICENSE.txt'):
        shutil.copyfile(ROOT/'games/wick-weir/assets/fonts'/name, web/name)
    (web/'.nojekyll').touch()
    lesson = (ROOT/'docs/tutorial.mp4').exists()
    if lesson:
        for name in ('tutorial.mp4','tutorial.vtt','poster.png'):
            shutil.copyfile(ROOT/'docs'/name, web/name)
            public.add(name)
    template = (ROOT/'tools/gallery.html').read_text()
    page = template.replace('<!-- GAMES -->','\n'.join(links)).replace('GAME_COUNT', str(len(links)))
    (web/'index.html').write_text(page.replace('REPO_URL',REPO).replace('LESSON_VISIBILITY','' if lesson else 'hidden'))
    with zipfile.ZipFile(web.with_suffix('.zip'),'w',compression=zipfile.ZIP_DEFLATED) as archive:
        for name in sorted(public):
            archive.write(web/name,name)
    print(f'Browser collection in dist/all/web with {len(links)} games')
