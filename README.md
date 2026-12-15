# 3D Pixel Game

**[Play all 13 games](https://elcronos.github.io/3d-pixel-game/) · [Watch the 2:28 tutorial](https://elcronos.github.io/3d-pixel-game/#tutorial) · [Read the prompts](briefs/README.md)**

Make your first pixel game with **Claude Code or Codex**. Start with a playable example, change one thing and try it again. The 13 games are working references with [original prompts](briefs/README.md), editable code and a shared [C++20 library](lib/README.md).

## Try your first remix

1. [Play Cloudbound](https://elcronos.github.io/3d-pixel-game/cloudbound/) in your browser. Try the first jump. No installation needed.
2. [Read the original prompt](briefs/cloudbound.txt). What would you change?
3. To make your own version, clone this project using the [setup guide](#setup) and open its folder in Claude Code or Codex. Try asking your agent in plain English.

> Help me set up this project for the web. Make a copy of Cloudbound called high-hop. Give the rabbit a higher jump and keep the controls the same. Update the winning replay if the jump timing changes. Build and test both versions, then show me how to play them side by side.

Want to make something new? Pick a [genre](#pick-a-genre) and rewrite a prompt, or describe your own game. Choose a fixed isometric board or a 2.5D world with a rotating camera. The same game code runs on Apple Silicon and in a WebGL 2 browser.

You can also edit [the skill](.agents/skills/3d-pixel-game/SKILL.md). It gives your agent instructions for designing, building and testing games. Try adding a rule such as “Teach the first move by letting the player try it.” The next `./arcade new` request uses your updated instructions.

[![Pixel Arcade with racing, role-playing and simulation examples](docs/arcade.png)](https://elcronos.github.io/3d-pixel-game/)

## Build a new game

After [setup](#setup), run either example at the repository root. Use a fresh lowercase game name.

**Browser with Codex**

```sh
./arcade new moon-diner --engine codex --renderer isometric --target web "Run a tiny ramen shop on the moon. Choose between serving customers or growing new ingredients before the ferry departs."
```

To play, run `./arcade play moon-diner` and open [http://127.0.0.1:8787/](http://127.0.0.1:8787/). Press Ctrl+C in the terminal to stop the server.

**Mac with Claude Opus 5.5**

```sh
./arcade new sky-sprint --engine claude --renderer 2.5d --target mac "A fox races across floating orchards. Drift to charge a boost. Beat three rivals before sunset."
```

Launch the Mac game with `./arcade play sky-sprint --target mac`. Swap the engine or target freely. Use `--target both` for both builds on a configured Mac. To remix an existing brief, replace the quoted concept with `"$(cat briefs/frostwatch.txt)"`.

The launcher sends the skill and concept to the signed-in provider, imports the four source files, checks sprite data, compiles C++, replays a winning route and builds the game. It can request one correction. Use `--repairs 0` for one response. Failed drafts stay in `build/drafts/`. Inspect and playtest before shipping. Quality and playability vary.

**Trust model** — Generation uses your provider quota and runs model-written C++ on your computer, including for browser targets. Use trusted inputs. The source checks are not a sandbox. With `--draft-only` you can review the code before compiling or running it. Keep secrets out of prompts.

## Setup

The [online arcade](https://elcronos.github.io/3d-pixel-game/) works without installing anything. Local builds require Python 3.10+, CMake 3.22+, a C++20 compiler and Bash. On macOS install Apple Command Line Tools or Xcode. Raylib 5.5 is bundled. Preserve the repository’s symlinks.

```sh
git clone https://github.com/elcronos/3d-pixel-game.git
cd 3d-pixel-game
```

For browser builds use an active Emscripten **4.0.23** installation or install the pinned SDK locally.

```sh
git clone --depth 1 --branch 4.0.23 https://github.com/emscripten-core/emsdk.git build/emsdk
build/emsdk/emsdk install 4.0.23
build/emsdk/emsdk activate 4.0.23
```

Only new generation requires signing in to [Codex CLI](https://developers.openai.com/codex/noninteractive/) or [Claude Code](https://code.claude.com/docs/en/cli-reference). To use the skill directly in either client run `./arcade install-skill` and restart it. Try `$3d-pixel-game Build a surfing game for the web` in Codex or `/3d-pixel-game Build a surfing game for the web` in Claude Code.

After editing a game, rebuild it before playing. For example, run `./arcade build cloudbound --target web` and then `./arcade play cloudbound`. The play command reuses existing builds.

| Task | Command |
| --- | --- |
| Play the collection locally | `./arcade play all` then open [localhost](http://127.0.0.1:8787/) |
| Launch one game | `./arcade play cloudbound --target mac` or `./arcade play cloudbound --target web` |
| Test all solutions | `./arcade test all` |
| Check shared mechanics | `bash tests/kit.sh` |
| Export all browser games and prompts | `./arcade build all --target web` |
| Package the Apple Silicon apps | `./arcade build all --target mac` |

Outputs are in `dist/<slug>/` and `dist/all/`. Serve the browser folder over HTTP. Mac apps are ad hoc signed and unnotarized. See the [Mac](.github/workflows/mac.yml) and [browser](.github/workflows/web.yml) workflows.

## Pick a genre

| Example and game guide | What to try |
| --- | --- |
| [Comet Rally](games/comet-rally) · racing | Steer through bends and charge a boost to pass Violet. |
| [Ember Vale](games/ember-vale) · action RPG | Dodge spirit curses and choose a power after each shrine. |
| [Sprout Cafe](games/sprout-cafe) · simulation | Run two kitchens and decide when to hire a runner. |
| [Cloudbound](games/cloudbound) · platformer | Buffer a jump and ride a moving platform. |
| [Tide Cup](games/tide-cup) · sports | Meet the ring and return it across a seaside court. |
| [Moss Vault](games/moss-vault) · roguelike | Escape three floors or roll another of 99 seeds. |
| [Frostwatch](games/frostwatch) · survival | Trade warmth against fuel on a freezing night. |
| [Neon Tides](games/neon-tides) · rhythm | Play 36 beats with a sun drum and a moon drum. |
| [Velvet Heist](games/velvet-heist) · stealth | Time your cloak between owl patrols. |
| [Wick & Weir](games/wick-weir) · action puzzle | Throw a lantern to lure moths and open floodgates. |
| [Gust & Gable](games/gust-and-gable) · wind puzzle | Turn the camera and blow sails onto brass seals. |
| [Floe Post](games/floe-post) · ice puzzle | Deliver letters while sliding over ice. |
| [Chime Grove](games/chime-grove) · musical memory | Remember and conduct a melody. |

Move with WASD or arrows. Space and E trigger the two labeled actions. Escape pauses. Q and R rotate 2.5D worlds. On phones, turn sideways. The four arrows on a fixed board point along the tile edges. Tap or hold the direction you want. Rotating worlds use an analog stick. Neon Tides puts one drum under each thumb. Wick & Weir has [its own controls](games/wick-weir/README.md).

## How it works

[**The skill**](.agents/skills/3d-pixel-game/SKILL.md) describes level design, the [genre APIs](.agents/skills/3d-pixel-game/references/genres.md), [character and scene critique](.agents/skills/3d-pixel-game/references/critique.md) and replay checks. [**The library**](lib/README.md) provides camera tracking, pixel rendering, movement, collision helpers, progression, audio and touch controls.

Wick & Weir came first. Its camera and input handling informed the kit. We tested the generator with both Codex and Claude Code. Claude Opus 5.5 also critiqued the skill. The [prompt archive](briefs/README.md) distinguishes CLI generations from examples built directly by Codex. See [lessons from the review](docs/genre-review.md), [release evidence](docs/verification.md), [reproduction steps](tests/README.md) and [tutorial production notes](docs/tutorial.md).

The browser runs locally after loading. Phone tests used desktop emulation. Real iPhone Safari and Android Chrome playthroughs remain outstanding.

## Credits

[raylib 5.5](vendor/raylib-5.5/LICENSE) and its bundled dependencies · [Local GLFW adjustment](games/wick-weir/README.md#credits) · [Bree Serif](games/wick-weir/assets/fonts/BreeSerif-LICENSE.txt) · [Lato](games/wick-weir/assets/fonts/Lato-LICENSE.txt). The artwork and game concepts were made for this collection.
