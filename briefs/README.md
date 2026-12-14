# Original game prompts

These are the creative inputs for each game. The [current skill](../.agents/skills/3d-pixel-game/SKILL.md) and [build instructions](../README.md) describe how to make a new game.

The skill was renamed to `3d-pixel-game`. Archived prompts keep the original skill name so their recorded hashes still match.

| Game | Creative brief | Authoring context |
| --- | --- | --- |
| Wick & Weir | [Original user prompt](wick-weir.txt) | The full game request from the conversation. The game predates the generator. |
| Floe Post | [Penguin courier](floe-post.txt) | [Codex creation record](../games/floe-post/creation.json) and the archived board instructions below |
| Chime Grove | [Mouse conductor](chime-grove.txt) | [Claude Opus 5.5 creation record](../games/chime-grove/creation.json) and the same board instructions |
| Gust & Gable | [Red panda wind puzzle](gust-and-gable.txt) | [Full 2.5D author request](archive/gust-and-gable/request.txt) |

## Nine more genres

The [genre review](../docs/genre-review.md) explains how the skill evolved. The eight direct Codex examples were designed and implemented in the shared project using these creative briefs. Each brief describes its game. Only Neon Tides used a separate model author call in this group.

| Game | Creative brief | Authoring context |
| --- | --- | --- |
| [Ember Vale](../games/ember-vale/README.md) | [Action RPG with expanding spells](ember-vale.txt) | Codex team |
| [Comet Rally](../games/comet-rally/README.md) | [Skyway bike race](comet-rally.txt) | Codex team |
| [Tide Cup](../games/tide-cup/README.md) | [Pier tennis](tide-cup.txt) | Codex team |
| [Frostwatch](../games/frostwatch/README.md) | [Alpine survival](frostwatch.txt) | Codex team |
| [Cloudbound](../games/cloudbound/README.md) | [Suspended garden platformer](cloudbound.txt) | Codex team |
| [Velvet Heist](../games/velvet-heist/README.md) | [Moonlit stealth](velvet-heist.txt) | Codex team |
| [Sprout Cafe](../games/sprout-cafe/README.md) | [Cafe management](sprout-cafe.txt) | Codex team |
| [Moss Vault](../games/moss-vault/README.md) | [Seeded roguelike](moss-vault.txt) | Codex team |
| [Neon Tides](../games/neon-tides/README.md) | [Two-drum rhythm concert](neon-tides.txt) | Claude Opus 5.5 · [Full request](archive/neon-tides/request.txt) · [Creation record](../games/neon-tides/creation.json) |

To request a new interpretation, choose a fresh game name. This example uses your signed-in Claude Code account and runs the generated C++ proof locally. See the [launcher guide](../README.md) for setup and draft-only review.

```sh
./arcade new seaside-remix --engine claude --renderer isometric --target web "$(cat briefs/neon-tides.txt)"
```

## Inspect the prompts offline

The two original board games shared a [skill](archive/board-v1/SKILL.md), a [C++ contract](archive/board-v1/contract.md) and a [visual critique](archive/board-v1/critique.md). Both creation records store the exact concept and the SHA-256 of the combined instructions. The original generator joined those three documents and wrapped them with a short request and the game concept.

From the repository root, print a complete request without contacting a model.

```sh
python3 briefs/archive/reconstruct.py floe-post
python3 briefs/archive/reconstruct.py chime-grove
python3 briefs/archive/reconstruct.py gust-and-gable
cat briefs/archive/neon-tides/request.txt
```

For the orchard the [script](archive/reconstruct.py) verifies the exact archived request, embedded instructions and concept against [Claude’s creation record](../games/gust-and-gable/creation.json). The first draft passed without a repair. The archive contains the public input sent by this launcher.

For the board games the script checks the saved concepts and rule hashes, then reproduces the user-level text passed to the CLI. Its final checksums were computed during reconstruction. The original records contain hashes of the rules and responses only. The archived instructions are historical inputs. Use the current launcher to generate a new game with the latest checks. Model responses can vary, and the shipped games include later playtesting and visual edits.
