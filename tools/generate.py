"""Run one skill-driven author, keep plain source, never give the model shell access."""
from pathlib import Path
import hashlib
import json
import re
import subprocess
import tempfile
from critic import unique_keys

ROOT = Path(__file__).resolve().parents[1]
SKILL = ROOT / '.agents/skills/3d-pixel-game'
FILES = ['meta.json', 'art.json', 'game.hpp', 'DESIGN.md']
OPUS = 'claude-opus-5-5'


def invoke(engine, prompt):
    with tempfile.TemporaryDirectory(prefix='iso-author-') as tmp:
        args = dict(input=prompt, capture_output=True, text=True, cwd=tmp, timeout=1200)
        if engine == 'claude':
            result = subprocess.run(['claude', '-p', '--model', OPUS, '--output-format', 'json',
                                     '--tools', '', '--no-session-persistence', '--setting-sources', ''], **args)
            try:
                row = json.loads(result.stdout)
            except ValueError:
                raise RuntimeError(result.stderr[-800:] or 'No Claude response')
            models = list(row.get('modelUsage', {}))
            if result.returncode or row.get('is_error') or OPUS not in models:
                raise RuntimeError(f'Opus 5.5 unavailable. {models} '+str(row.get('result'))[:450])
            return row['result'], OPUS
        out = Path(tmp) / 'game.txt'
        result = subprocess.run(['codex', 'exec', '--ephemeral', '--skip-git-repo-check',
                                 '--ignore-user-config', '-s', 'read-only', '--color', 'never',
                                 '-o', str(out), '-'], **args)
        if result.returncode or not out.exists():
            raise RuntimeError('Codex generation failed. '+result.stderr[-700:])
        name = re.search(r'^model:\s+(\S+)', result.stderr, re.M)
        return out.read_text(), name.group(1) if name else 'codex-cli default'


def unpack(raw, dest):
    sections = re.split(r'(?m)^@@ (meta\.json|art\.json|game\.hpp|DESIGN\.md)\s*$', raw.strip())
    if sections[1::2] != FILES:
        raise ValueError('Expected the four @@ sections in contract order')
    for name, body in zip(FILES, sections[2::2]):
        body = re.sub(r'^' + chr(96)*3 + r'\w*\s*\n|\n' + chr(96)*3 + r'$', '', body.strip())
        if name.endswith('.json'):
            parsed = json.loads(body, object_pairs_hook=unique_keys)
            if not isinstance(parsed, dict):
                raise ValueError(f'{name} needs a JSON object')
            if name == 'art.json':
                # Ragged right margins are transparent. Keep left anchors intact.
                if not isinstance(parsed.get('sprites'), dict):
                    raise ValueError('art.json needs a sprites object')
                for rows in parsed['sprites'].values():
                    if not isinstance(rows,list) or not rows or not all(isinstance(row,str) for row in rows):
                        raise ValueError('Each sprite needs an array of rows')
                    width = max(map(len, rows))
                    rows[:] = [row.replace(' ','.').upper().ljust(width,'.') for row in rows]
                hero, walk = (parsed['sprites'][k] for k in ('hero','walk'))
                if len(hero)==len(walk):
                    width=max(len(hero[0]),len(walk[0]))
                    for rows in (hero,walk):
                        rows[:]=[row.ljust(width,'.') for row in rows]
            body = json.dumps(parsed, indent=2)
        (dest / name).write_text(body.rstrip()+'\n')


def author(engine, concept, dest, repair='', renderer='isometric'):
    if renderer not in ('isometric','2.5d'):
        raise ValueError('Unknown renderer')
    contract = 'contract-25d.md' if renderer=='2.5d' else 'contract.md'
    recipe = [SKILL/'SKILL.md', SKILL/'references'/contract, SKILL/'references/critique.md', SKILL/'references/genres.md']
    rules = '\n\n'.join(p.read_text() for p in recipe)
    prompt = ('Embedded generation request. You are the cartridge author. Do not use tools, inspect files, '
              'execute commands or ask questions. Return only the four file sections.\n'+rules+
              '\n\nGame concept from the user:\n'+concept)
    if repair:
        prompt += '\nRevise this complete prior output minimally to repair the checks. Return all four sections.\n'+repair
    raw, model = invoke(engine, prompt)
    dest.mkdir(exist_ok=True,parents=True)
    # Keep private request/response evidence in ignored drafts. Copy only a
    # separately reviewed public example to the repository's briefs folder.
    (dest/'request.txt').write_text(prompt)
    (dest/'response.txt').write_text(raw)
    record = {'engine':engine, 'model':model, 'concept_sha256':hashlib.sha256(concept.encode()).hexdigest(), 'renderer':renderer,
              'contract':2 if renderer=='2.5d' else 1, 'repair':bool(repair),
              'request_sha256':hashlib.sha256(prompt.encode()).hexdigest(),
              'skill_sha256':hashlib.sha256(rules.encode()).hexdigest(),
              'response_sha256':hashlib.sha256(raw.encode()).hexdigest()}
    (dest/'creation.json').write_text(json.dumps(record,indent=2)+'\n')
    print('Received', model, 'draft at',dest,flush=True)
    unpack(raw,dest)
    meta_path=dest/'meta.json'
    meta=json.loads(meta_path.read_text())
    if renderer=='2.5d' or 'renderer' in meta:
        meta['renderer']=renderer
        meta_path.write_text(json.dumps(meta,indent=2)+'\n')
