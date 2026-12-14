# Comet Rally

![Comet Rally gameplay](docs/play.png)

Race a scarlet comet bike across three airborne mountain roads against Violet, a ghost rider.

[Play guide and design](DESIGN.md) · [Creative brief](../../briefs/comet-rally.txt) · [Shared physics](../../lib/iso/motion.hpp)

Codex wrote this game using the 3d-pixel-game world contract. Its C++ simulation is shared by the Mac and browser builds.

From the repository root run

```sh
./arcade build comet-rally --target both
./arcade play comet-rally --target web
```

Use `./arcade play comet-rally --target mac` on Apple Silicon. Edit [the game](game.hpp), [indexed sprites](art.json) and [metadata and winning replay](meta.json) together. Run `./arcade test comet-rally` to verify the route after changes.
