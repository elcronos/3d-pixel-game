---
name: iso-pixel-game
description: Design, generate, build, playtest and critique original isometric pixel art games in C++20 with raylib for macOS or the browser. Use for any genre, including new mechanics, touch controls, sprite critique, art cleanup and cross-platform release.
---

# Isometric pixel games

Resolve the kit root from the real path of this SKILL.md, three directories above its containing folder. Run commands there. Keep the requested genre, aesthetic and character identity. Invent a distinct setting and silhouettes when unspecified. Preserve work in existing games.

## Start with a playable decision

Write a one-sentence loop with a player verb, a visible consequence, a risk or constraint, and a satisfying goal. Pick real time or turn-based. Give the first input a useful result. Introduce one rule at a time, vary it, then test the player's understanding. Include a clear recovery and a winning state. Keep the shortest solution reproducible. Never import the village plot, mechanics or palette by default.

## Generate

From the kit root run `./arcade new <slug> --target both --engine codex "original concept and constraints"`. Choose mac or web for a single platform. Use `--engine claude` when asked for Opus 5.5. This is a single unattended workflow. A failed check leaves the draft in build for inspection. During an embedded generation request with the output contract below, return just the four requested file sections. Do not invoke another agent or run this command recursively.

Read [the contract](references/contract.md) when writing or editing a game. Put custom rules in game.hpp. Keep the fixed-step simulation independent of drawing and host services. Use the shared controls, scene queue, audio, palette and proof driver. For larger true-3D worlds read [engineering notes](references/engineering.md) and adapt the Wick & Weir mesh and camera path instead of flattening the design. Share a utility only when its inputs and behavior are explicit.

## Critique separately from creation

Read [the two critiques](references/critique.md). Run `python3 tools/critic.py games/<slug>/art.json`, add `--sheet build/poses.png` with Pillow, then inspect the hero against the lightest and darkest terrain, standing and moving. Check the whole screen at 1x and integer zoom. Fix weak silhouettes, muddy value groupings, stray pixels, repetitive tiling, tangents and illegible HUDs. Give an independent reviewer the visuals and intended verb. Record concrete issues, changes and any unresolved problems. Automated findings do not establish visual quality.

## Verify and deliver

Run `./arcade build <slug> --target both` and `./arcade play <slug> --target web`. Verify the proof, a failed attempt or recovery, fresh start, pause and restart with actual events. Test simultaneous fingers, release order, cancellation, focus loss, portrait interruption, high-density resizing and sound activation. Distinguish browser emulation from real mobile testing. Inspect an actual Mac launch. Ship source, short instructions, controls, creation evidence, screenshots and tested artifacts. Report what was actually played. Keep private prompts, identifiers and credentials out of evidence.
