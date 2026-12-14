# What changed after the genre review

The arcade grew from four games to thirteen. The test for the [skill](../.agents/skills/3d-pixel-game/SKILL.md) was whether the same C++20 runtime could support nine different decisions, from timing a tennis return to choosing when to burn fuel.

## One round of critique

Claude Opus 5.5 reviewed the public skill instructions for game feel, replay validation, art direction, mobile input and accessibility. This was a text review. The team then used code, screenshots and input tests to check the changes. One particularly useful observation was that a replay could hold a direction or an action yet could never prove that a player could jump while running.

| Observation | Change and check |
| --- | --- |
| Replays could not express movement and an action at once. | [Playback](../lib/iso/kit.hpp) now supports one direction plus one action. `R+A30` holds both for 30 ticks, then releases for one. The [controller tests](../tests/controls.cpp) check the resulting edges. |
| A winning sequence says little about recovery. | The [retry runner](../tests/genre_failures.cjs) drives the nine new games into losses, checks their visible reasons, retries and plays to victory. Frostwatch covers exposure and a dead fire separately. |
| Players had to guess how a straight joystick direction mapped onto a diamond. | The board now shows four diagonal directions. For example, tap the lower-right arrow to move down-right. The [input adapter](../lib/iso/stick.hpp) maps it to grid Right. A [separate layout](../games/neon-tides/meta.json) gives rhythm players two drums with no stick. |
| Active genres need feedback and rules for timing. | The [shared headers](../lib/README.md) supply buffered jumps, rebounds, damage protection, pursuit, production, sight lines, beat windows and a short spark burst. [Neon Tides](../games/neon-tides/game.hpp) pairs moving glyphs with two drum sounds. Its first note is centered at tick 90 and accepts offsets of up to 13 ticks in either direction. |
| Passing a sprite data check cannot tell us whether a player disappears into a bright effect. | The [critique procedure](../.agents/skills/3d-pixel-game/references/critique.md) calls for pose and scene review. In [Frostwatch](../games/frostwatch/DESIGN.md), moving the hearth, tightening its halo and adding a dark stone ring separated the keeper from the fire. |
| A seeded dungeon needs more than a lucky map. | [Moss Vault](../games/moss-vault/DESIGN.md) offers 99 seeds. The [headless tests](../tests/adventure.cpp) verified connectivity across all 297 floors and found an input-only winning route on each seed. |

The review also proposed arbitrary analog replay values, named state checkpoints, tap-to-cell navigation, a left-handed layout, remapping, color-vision simulation and audio latency calibration. These remain outside this version. The rhythm clock uses simulation ticks. Speaker and Bluetooth latency still need device testing.

## What ran through each author

**Claude Code** generated [Neon Tides](../games/neon-tides/README.md) from a [full public request](../briefs/archive/neon-tides/request.txt). The [creation record](../games/neon-tides/creation.json) identifies Opus 5.5 and the initial response. The first draft passed a 1,705-tick C++ replay without a correction request. The released game includes subsequent presentation and control refinements.

**Codex CLI** generated a small exercise called Sunberry Sprint to test simultaneous controls. Its route was `U+A R+A U U R+A D D D D`. A five-berry run won in 17 simulation ticks, with a sprite warning still requiring visual review. This was a temporary verification exercise, excluded from the 13-game gallery.

**Direct implementation** covered the other eight new games. The Codex team worked from their [public briefs](../briefs/README.md#nine-more-genres), sharing the same kit, art checks and input replay format. These titles have design notes and code. Separate CLI response hashes apply only to recorded model calls.

The original four games have a separate [build history](verification.md). Wick & Weir predates the generator. It informed the runtime used by [Floe Post](../games/floe-post/creation.json) from Codex, and [Chime Grove](../games/chime-grove/creation.json) and [Gust & Gable](../games/gust-and-gable/creation.json) from Claude.

## Reproduce the checks

From the repository root, `bash tests/kit.sh` runs the shared C++ checks and `./arcade test all` runs the campaign proofs. The [test guide](../tests/README.md) covers the Mac apps, browser campaigns and touch checks. Local WebKit keyboard and Chromium emulated touch runs reached the endings of the nine new games and restarted them. These are controlled-clock replays. Human pacing, physical iPhone and Android controls and speaker playback remain unverified.
