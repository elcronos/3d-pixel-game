# Tide Cup

![Tide Cup gameplay](docs/play.png)

Play a first-to-three pier tennis match as a headband-wearing otter against a coral crab.

[Play guide and design](DESIGN.md) · [Creative brief](../../briefs/tide-cup.txt) · [Shared physics](../../lib/iso/motion.hpp)

Codex wrote this game using the 3d-pixel-game world contract. Its C++ simulation is shared by the Mac and browser builds.

From the repository root run

```sh
./arcade build tide-cup --target both
./arcade play tide-cup --target web
```

Use `./arcade play tide-cup --target mac` on Apple Silicon. Edit [the game](game.hpp), [indexed sprites](art.json) and [metadata and winning replay](meta.json) together. Run `./arcade test tide-cup` to verify the route after changes.
