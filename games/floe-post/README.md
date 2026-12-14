# Floe Post

![First floe](docs/play.png)

A courier penguin crosses three boards for six deliveries. Press an arrow to slide until the next water channel or iceberg. Stop on an envelope to pick it up, then stop on its box. Space or J undoes a glide. E or K resets the current board. On a phone tap Undo or Reset.

Codex generated the initial rules, proof, level coordinates and sprites from the [brief](../../briefs/floe-post.txt). The final pass separated the mail and box silhouettes, improved seal contrast and aligned hints with the input labels. The replay and both browser campaigns reached the ending. See the [review evidence](../../docs/verification.md).

[Later board](docs/midpoint.png) · [Touch](docs/touch.png) · [Poses and symbols](docs/poses.png) · [Ending](docs/ending.png)

[Design, controls and walkthrough](DESIGN.md) · [Creation record](creation.json)

From the arcade root run `./arcade build floe-post --target both`, then `./arcade play floe-post --target web` or `./arcade play floe-post --target mac`.

Edit game.hpp for rules, art.json for sprites and meta.json for colors, labels and the proof. Run `./arcade test floe-post` after edits. See the [kit guide](../../README.md).
