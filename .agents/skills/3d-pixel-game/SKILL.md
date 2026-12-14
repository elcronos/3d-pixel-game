---
name: 3d-pixel-game
description: Design, generate, build, playtest and critique original isometric and 2.5D pixel art games with real 3D terrain, rotating cameras and sprite characters in C++20 with raylib for macOS or the browser. Use for any genre, including new mechanics, touch controls, sprite critique, art cleanup and cross-platform release.
---

# 3D Pixel Game

Resolve the kit root from the real path of this SKILL.md, three directories above its containing folder. Run commands there. Keep the requested genre, aesthetic and character identity. Invent a distinct setting and silhouettes when unspecified. Preserve work in existing games.

## Start with a playable decision

Write a one-sentence loop with a player verb, a visible consequence, a risk or constraint, and a satisfying goal. Pick real time or turn-based. Give the first input a useful result. Introduce one rule at a time, vary it, then test the player's understanding. Include a clear recovery and a winning state. Keep the shortest solution reproducible. Never import the village plot, mechanics or palette by default.

## Generate

For a 2.5D world use `./arcade new <slug> --renderer 2.5d --target both --engine claude "original concept and constraints"`. Choose this renderer for Wick & Weir-style adventures, real elevation, a following camera, parallax or occlusion. For a fixed pixel board, use `--renderer isometric` (the default). Choose mac or web for a single platform. Use `--engine claude` when asked for Opus 5.5. The default workflow compiles and runs the generated C++ proof on the host. Use only trusted briefs and providers. For external material pass `--draft-only` and inspect the source before any build. A failed check leaves the draft in build for inspection. During an embedded generation request with the output contract below, return just the four requested file sections. Do not invoke another agent or run this command recursively.

Read [genre mechanics and replay timing](references/genres.md) before designing gameplay. Match the loop to the genre. For action, racing, sports, survival, platformers, stealth, management, roguelikes and rhythm use the tested rule modules when they fit. The generator includes these notes automatically. Specify the control layout, first ten seconds and failure recovery in the design guide. Require a meaningful change in challenge across the run.

Use the selected [world contract](references/contract-25d.md) or [board contract](references/contract.md). The embedded request supplies the correct one. Keep the renderer in meta.json. Put custom rules in game.hpp. Keep the fixed-step simulation independent of drawing and host services. Use the shared controls, scene queue, audio, palette and proof driver. For larger worlds check [engineering notes](references/engineering.md). Verify Q/R and touch rotation, depth-tested occlusion, stable slow pans, ground heights and the character at each heading. Record a frame before and after rotation. Share a utility only when its inputs and behavior are explicit.

## Critique separately from creation

Read [the two critiques](references/critique.md). Run `python3 tools/critic.py games/<slug>/art.json`, add `--sheet build/poses.png` with Pillow, then inspect the hero against the lightest and darkest terrain, standing and moving. Check the whole screen at 1x and integer zoom. Fix weak silhouettes, muddy value groupings, stray pixels, repetitive tiling, tangents and illegible HUDs. Give an independent reviewer the visuals and intended verb. Record concrete issues, changes and any unresolved problems. Check one missed input, simultaneous action and motion, and a fresh retry. For boards test all four diagonal arrows on touch. In duet mode, test independent taps and releases on both sides instead. Verify that silhouettes, timing cues and status text survive a phone-sized frame and muted audio. Automated findings do not establish visual quality.

## Verify and deliver

Run `./arcade build <slug> --target both` and `./arcade play <slug> --target web`. Verify the proof, a failed attempt or recovery, fresh start, pause and restart with actual events. Test simultaneous fingers, release order, cancellation, focus loss, portrait interruption, high-density resizing and sound activation. Distinguish browser emulation from real mobile testing. Inspect an actual Mac launch. Ship source, short instructions, controls, creation evidence, screenshots and tested artifacts. Report what was actually played. Keep private prompts, identifiers and credentials out of evidence.
