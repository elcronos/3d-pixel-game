# Cloudbound

![Cloudbound gameplay](docs/play.png)

Run a scarlet-scarfed cloud hare over seven suspended gardens to a blue windmill.

[Play guide and design](DESIGN.md) · [Creative brief](../../briefs/cloudbound.txt) · [Shared physics](../../lib/iso/motion.hpp)

Codex wrote this game using the 3d-pixel-game world contract. Its C++ simulation is shared by the Mac and browser builds.

From the repository root run

```sh
./arcade build cloudbound --target both
./arcade play cloudbound --target web
```

Use `./arcade play cloudbound --target mac` on Apple Silicon. Edit [the game](game.hpp), [indexed sprites](art.json) and [metadata and winning replay](meta.json) together. Run `./arcade test cloudbound` to verify the route after changes.
