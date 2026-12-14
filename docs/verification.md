# How the arcade was made and tested

## Thirteen-game arcade, 15 December 2026

The [genre review](genre-review.md) explains the new library and author tests. [Original prompts](../briefs/README.md), [test commands](../tests/README.md) and [selected output](checks.txt) are included. The earlier release records below retain their original scope.

| Check | Observed result |
| --- | --- |
| Rendering and packaging | Compiled 13 Apple Silicon apps and 13 WebGL 2 sites. Verified the combined Mac ZIP by extracting every app, checking arm64 and the ad hoc signature, and running the actual bundle executable through its scripted ending. The runner had no attached display. |
| Browser campaigns | All twelve cartridges won and restarted through WebKit keyboard and Chromium emulated touch events. Wick & Weir passed the separate Chromium suite with 225 campaign waypoints. The full campaigns use a controlled clock. |
| Recovery | Chromium lost and retried every new game, then won. The ten losses include both exposure and a cold hearth in Frostwatch. |
| Controls | Four diagonal board targets and a two-drum layout replace the stick in fixed views. Checked 12,996 arrow positions, including the rims. The platformer passed 225 combinations of joystick strength, takeoff timing and platform phase. |
| Library and generation | All five C++ suites, 30 offline Python cases and skill metadata validation passed. The adventure tests checked 297 connected floors and played 99 dungeon seeds. Live author tests are in the [review](genre-review.md). |
| Art | The new sprite sets passed the palette and cluster checks. [Neon Tides](../games/neon-tides) shows the original and revised otter. A reviewer also flagged the repeated scenery, bright hearth and racing shoulder. Each was revised. |
| Limits | No physical iPhone Safari or Android Chrome sign-off. Human playtime and speaker output remain unmeasured. No Intel binary or notarization. |

### Public deployment

The [live arcade](https://elcronos.github.io/3d-pixel-game/) was checked against the `gh-pages` snapshot `b6e3c14`. All 13 game links opened, the prompt viewer matched the original input files, and the 12 cartridge campaigns and the separate 225-waypoint village route reached their endings. All ten loss scenarios reset on retry. Each of the nine games then reached a win. These runs used local browser automation pointed at the public URLs.

Chromium played the [tutorial](tutorial.md). Chromium and WebKit both read all 41 caption cues and opened the direct link. WebKit's playback clock stayed frozen on the displayless Mac, so continuous WebKit video playback remains unverified.

## 2.5D extension, 15 December 2026

The fourth game, [Gust & Gable](../games/gust-and-gable/README.md), tested the new renderer and authoring contract together. From a Mac with both compilers available the launcher ran

```sh
./arcade new gust-and-gable --renderer 2.5d --engine claude --target both "$(cat briefs/gust-and-gable.txt)"
```

Claude Code received the skill, world interface, critique and brief as a [single archived request](../briefs/archive/gust-and-gable/request.txt). Its usage report named `claude-opus-5-5`. The first response produced the four files, passed the 216-tick proof and built both platforms. The [creation record](../games/gust-and-gable/creation.json) matches the saved request and raw response. The [prompt index](../briefs/README.md) includes offline verification commands. This exercise used the launcher’s embedded request. Interactive slash-command discovery was not tested.

The [draft and final comparisons](../games/gust-and-gable/README.md#how-the-game-was-made) document manual art and gameplay changes. After the author call, the current world contract gained an optional projected facing helper. The launcher also strips project and home prefixes from compiler diagnostics sent for correction. The original request stays unchanged.

| Check | Observed result |
| --- | --- |
| Library and tools | The skill validator and all 27 offline Python tests passed. The C++ tests exercised four games, including 35,280 lantern landings, four village routes and the orchard hazard, Undo, gate, crate and simultaneous arrival checks. |
| Compatibility | An isolated copy of Floe Post using world mode, a camera focus and a prop still won with the same 38 commands in WebKit and Chromium. The committed copy keeps its isometric presentation. |
| Mac release | Built on Apple Silicon with raylib 5.5 and OpenGL 3.3. Extracted the combined ZIP, verified all four arm64 app signatures and launched their executables in scripted verification mode. Every game won. The generated games checked Play Again and the village checked checkpoint reload. |
| Browser campaigns | Emscripten 4.0.23 and WebGL 2. WebKit 27.2 keyboard and Chromium 160 emulated touch completed and restarted Gust & Gable (75 commands, 216 ticks), Floe Post (38, 88) and Chime Grove (67, 251). The timed game also passed timeout and retry. Chromium passed the village’s live, keyboard, blocked-storage, touch and 225-waypoint journey checks. |
| Real-time inputs and audio | At 852×393 CSS pixels and 3× density, a trusted start tap activated audio, the audio clock advanced and rendered samples were nonzero in each generated game. Chromium used silent output on the headless Mac. The orchard test walked to the first sail, used Gust, undid the seal, interrupted movement in portrait and resumed with no held controls. |
| 3D rendering | Four headings, reverse rotation and camera-relative movement worked in both browsers. WebKit checked the raw view, outlines, snap toggle, HUD, 320×180 fallback and recovery. The Mac probe measured 1,672 changed pixels in front of a tree and zero behind it. A subpixel camera move changed zero pixels. The highest terrace stayed framed at closest zoom. Profile direction passed at every heading. |
| Packaging | All ten ZIPs passed integrity checks. The four-game LAN gallery loaded every title at 1280×720 and 844×390. The [turn clip](../games/gust-and-gable/docs/rotation.mp4) is a silent 4.67-second WebKit capture. |

[Selected test output](checks.txt) and [reproduction steps](../tests/README.md) accompany this record. The full browser solutions used controlled clocks. Hardware touch, speakers, human playtime and long-session phone performance remain unverified. The Mac runner had no attached display. The apps are ad hoc signed for Apple Silicon. No hosted CI run, Intel build or notarization is claimed.

## From one village to two new genres

Wick & Weir began as a bespoke action puzzle with real 3D meshes, orthographic cameras, depth-tested 2D actors and the lantern simulation. Its shared controls were extracted after the mobile regression. The original [release record](../games/wick-weir/RELEASE.md) includes matched raw and pixel captures, a short occlusion clip, campaign logs and remaining hardware checks.

The second phase used the [skill](../.agents/skills/3d-pixel-game/SKILL.md), its four-section contract and the visual rubric as input to two independent CLI author calls. Each author returned C++ rules, an indexed sprite sheet, metadata including an input-only solution, and a design guide. The author runs used the same generator and verifier functions later exposed through the one-line launcher. Both original proposed replays worked on the first draft. Neither route teleports the player or edits game state.

| Author | Game and evidence | Follow-up changes |
| --- | --- | --- |
| Codex CLI, gpt-6.3-astra | [Floe Post record](../games/floe-post/creation.json) and [public brief](../briefs/floe-post.txt). Three ice puzzles, six deliveries and 14 sprites. | Lifted the letter clear of a mailbox, darkened the gold plus, clarified Undo and Reset and checked the repaired keyboard hold. |
| Claude Code, claude-opus-5-5 | [Chime Grove record](../games/chime-grove/creation.json) and [public brief](../briefs/chime-grove.txt). The CLI confirmed the requested model in modelUsage. Three timed phrases, 12 notes and eight sprites. | Reworked the lit flower and moth, strengthened Pip’s eyes and raised baton, separated the rear tree from a flower, clarified dew cost and matched hints to action names. |

The two public briefs are intentionally included. Creation records identify the author response before manual polish. The recorded hashes refer to the particular authoring invocation. The skill later gained clearer action naming, draft-only instructions and validation fixes. New records hash the concept and omit its plaintext. Responses stay in the ignored build directory.

### One-line workflow check

An isolated copy ran a real Codex generation with `./arcade new courier-check --engine codex --target both --repairs 0 "…"` on a small four-by-four courier exercise. The first attempt caught trailing whitespace in an authored sprite. The importer now maps blank pixels to transparency and pads the right margin. The original response then passed. A fresh run with automatic repairs disabled generated the exercise, passed the seven-tick replay, built both archives and launched the app through victory and Play Again. This exercise was a disposable test fixture. The first release included three games.

The offline tests in [test_generator.py](../tests/test_generator.py) use fixed CLI responses and a packaging boundary stub. They really compile and run the C++ proofs. They check the model identifier, rejected solutions, key collisions, type failures, no overwrite, correction, draft-only and hashes. Live model authorship was verified separately as described above.

## What changed on mobile

On the original LAN game, a complete swipe between animation frames displaced the player by zero. A left drag started about 125 CSS pixels right of the stick produced a rightward X component of +0.804. Both were reproduced before the fix. The canvas now chooses one touch event family, tracks contacts independently, and clears on interruption. The reusable stick gives a quick swipe a simulation tick and places a new center under an off-ring thumb. An ordinary area change cancels aim without discarding a held stick.

The normal browser clock retest at 3× density measured 0.051 world units for a quick swipe and an X component of −1 for the off-center left drag. Chromium used trusted CDP touch input. Playwright WebKit used browser taps with scripted drags. Both passed sustained movement, moving during aim, a second finger lifting, dash, cancellation and rotation checks. The original physical-phone report could have additional device-specific causes.

## Original three-game release results

The build machine was an Apple M1 Max running macOS 27.2. Tools included CMake 3.26.4, Apple Clang 21, raylib 5.5 and Emscripten 4.0.23. The static browser editions were served over HTTP. No server ran game logic.

| Verification | Result |
| --- | --- |
| Unpacked Apple Silicon archives | Three arm64 Mach-O binaries. All signatures verified. All three launched in scripted verification mode and won. Wick & Weir also checked checkpoint reload. The board games verified Play Again. |
| Wick & Weir | 35,280 landing previews and four simulation campaigns passed. Chromium touch and WebKit keyboard campaigns covered 225 waypoints. The original native app and the rebuilt collection both passed replay. See [release notes](../games/wick-weir/RELEASE.md). |
| Floe Post | WebKit 27.2 keyboard and Chromium 160 emulated touch reached the ending in 38 replay commands, 88 ticks. Play Again and initial held-key recovery passed. The real-time browser check obtained the red letter and used Undo. |
| Chime Grove | Both engines reached the ending in 67 replay commands, 251 ticks. The timeout, Retry and Play Again passed. The real-time check chimed the first flower and spent dew on Echo. |
| Normal browser clock | Chromium ran both board games with real browser frames, Web Audio contexts advancing, and rotation while moving. The menu loaded every game at 1280×720 and 844×390. The full routes use controlled clocks for reproducibility. |
| Art | 14 Floe sprites and eight Grove sprites passed the final checks. An independent review compared the poses and in-game frames. Earlier warnings and fixes are recorded above. |
| Tooling | The skill passed quick validation. All 21 Python tests passed with Pillow installed. The six individual game archives and combined site passed ZIP integrity checks. |

The proof tick counts measure automated replays. Human playtime is unmeasured. Wick & Weir targets a 15–25 minute exploration. A known route took 5:57 and a longer route with all leaves took 6:38 of simulated active time. The two generated games are compact arcade challenges.

**Unverified** — No physical iPhone Safari or Android Chrome campaign was available. Device safe areas, thumb reach, tab changes, real speakers, sustained performance and human pacing still need hardware playtests. Native replays used the Mac graphics stack without an attached display. See the [selected logs](checks.txt). The apps have local signatures only. No Intel binary, notarization, hosted CI run or remote repository publication is claimed.
