# Reproduce the checks

Run these commands at the repository root with the [build tools](../README.md) installed. The 13 games comprise 12 cartridges and Wick & Weir, which has its own campaign runner. None of the checks below sends a live authoring prompt.

## Quick checks without a GPU

```sh
./arcade test all
bash tests/kit.sh
python3 -m unittest discover -s tests
```

To check one campaign, run `./arcade test frostwatch`. A cartridge run validates sprites, compiles the C++ rules and follows the stored winning input sequence. Inspect `build/frostwatch/check/route.log` for the last successful step. Wick & Weir tests shoreline predictions, threats, retries and routes instead.

The [kit runner](kit.sh) builds five separate C++ programs. A failed assertion stops the script.

| Program | What it exercises |
| --- | --- |
| [controls.cpp](controls.cpp) | Diagonal touch targets, finger ownership, simultaneous movement and action, beat windows, hints and spark lifetime |
| [motion.cpp](motion.cpp) | Driving, rebounds, jumps, moving platforms and game-specific cases |
| [adventure.cpp](adventure.cpp) | Progression, resources, loss conditions, 297 connected floors and a winning controller route on each of 99 dungeon seeds |
| [strategy.cpp](strategy.cpp) | Kitchen production, orders, patrols and sight lines |
| [orchard.cpp](orchard.cpp) | Water, wind, gates, Undo and arriving at the mill |

The Python suite uses local provider fixtures and a packaging stub. It compiles the actual C++ proofs. Pillow enables the contact-sheet test and the optional review below.

```sh
python3 -m venv build/venv
build/venv/bin/python -m pip install Pillow
build/venv/bin/python -m unittest discover -s tests
build/venv/bin/python tools/critic.py games/neon-tides/art.json --sheet build/neon-poses.png
```

Inspect the sheet against the [visual rubric](../.agents/skills/3d-pixel-game/references/critique.md), then compare a busy gameplay frame with the opening. Check the smallest phone layout, the action silhouette and a scene with muted audio.

## Apple Silicon

Build once, then replay the packaged applications. The loops below stop on the first failed run.

```sh
./arcade build all --target mac
"dist/wick-weir/wick-weir.app/Contents/MacOS/Wick and Weir" --verify build/village
for file in games/*/meta.json; do
  slug=$(basename "$(dirname "$file")")
  "dist/$slug/$slug.app/Contents/MacOS/game" --verify "build/$slug/native-qa" || break
done
cmake --build build/gust-and-gable/mac --target world_probe
build/gust-and-gable/mac/world_probe build/orchard-depth
```

Each application captures frames in its supplied directory. The rotating cartridges also record matched raw and pixel views and four camera headings. The GPU probe compares a hero in front of and behind a pine, checks a tiny camera movement, and verifies raised ground and projected facing. A Mac without an accelerated OpenGL format returns exit code 77 from the probe. The workflow reports that skip explicitly and still checks the archives. All other probe errors fail the build. Run the probe on a Mac with graphics support before claiming rendering coverage. For a release check, extract `dist/all/mac.zip` into a fresh folder with `ditto -x -k`, run `codesign --verify --deep --strict` on each app and repeat the launches from those copies.

## Browser

```sh
./arcade build all --target web
npm install --prefix build/browser-tests playwright@1.66.0
build/browser-tests/node_modules/.bin/playwright install chromium webkit
export NODE_PATH="$PWD/build/browser-tests/node_modules"
node tests/browser.cjs neon-tides
node tests/genre_failures.cjs
node tests/world.cjs gust-and-gable
node tests/live.cjs
```

To run every cartridge through its ending and restart in WebKit with keyboard and Chromium with emulated touch, use the following loop in the same terminal.

```sh
for file in games/*/meta.json; do
  slug=$(basename "$(dirname "$file")")
  node tests/browser.cjs "$slug" || break
done
```

The scripts serve the built sites over temporary loopback HTTP servers. Screenshots go to `build/<slug>/qa`.

* [browser.cjs](browser.cjs) sends normal input events, uses a controlled clock at `?test=1` and checks pause, interruption, win and Play Again. For duet controls, it releases one thumb while checking the other remains down.
* [genre_failures.cjs](genre_failures.cjs) exercises all nine additional games in Chromium. It checks the displayed loss reason, freezes the defeated state, retries from the opening and then follows the winning route. To target one game use `node tests/genre_failures.cjs frostwatch`.
* [world.cjs](world.cjs) tests turns in both directions, camera-relative input and visual differences between rendering modes, including recovery from 320×180. Add `--clip` after the slug to export a rotation video with FFmpeg.
* [live.cjs](live.cjs) uses normal browser time and read-only observation at `?observe=1` for Floe Post, Chime Grove and Gust & Gable. It checks a trusted Start tap, an advancing Web Audio clock, nonzero samples through silent output and rotation during movement. The ordinary play URL omits test interfaces.

With `./arcade play all` running, use `node tests/gallery.cjs http://127.0.0.1:8787/` to check all the prompts, filters, game launches, the video and English captions. The same test accepts a published URL ending with a slash. To publish, use the contents of `dist/all/web.zip` at the root of the `gh-pages` branch, including `.nojekyll`. The Mac and web workflows build downloadable artifacts separately.

## Village and device checks

Wick & Weir has a separate [campaign suite and real-device checklist](../games/wick-weir/tests/README.md). With the above NODE_PATH, launch `./arcade play wick-weir --port 8765` in a separate terminal and run the following.

```sh
node games/wick-weir/tests/live-touch.cjs
node games/wick-weir/tests/browser.cjs
node games/wick-weir/tests/keys.cjs
node games/wick-weir/tests/webkit.cjs
```

A physical phone pass is still required for hardware sign-off. Check each thumb position, screen rotation with the stick held, releasing just one finger, loss and recovery of focus, restarting, and sound. In the village also test aiming through a rotate event and Continue after a page reload.
