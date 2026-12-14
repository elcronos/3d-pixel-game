# Neon Tides

![Otter at the drums](docs/play.png)

Play 36 beats in three phrases. Press Space or J for Sun and E or K for Moon. On a touchscreen tap the left or right drum as the matching glyph arrives. Watch the starfish. Missing four consecutive beats at the start ends the song.

[Original brief](../../briefs/neon-tides.txt) · [Full Claude request](../../briefs/archive/neon-tides/request.txt) · [Design, controls and walkthrough](DESIGN.md) · [Creation record](creation.json)

From the arcade root run `./arcade build neon-tides --target both`, then `./arcade play neon-tides --target web` or `./arcade play neon-tides --target mac`.

Claude Opus 5.5 generated the chart, first sprite set, C++ game and solution. The first solution passed at tick 1,705. The first app build used stale generated controls during the library upgrade. Rebuilding with the current metadata enabled duet controls and the moonlit shoreline. A separate art review enlarged the otter and gave it a visible scarf, headphones and striking poses. Compare the [first composition](docs/draft.png) and [new pose sheet](docs/poses.png).

Edit game.hpp for rules, art.json for sprites and meta.json for colors, labels and the proof. Run `./arcade test neon-tides` after edits. See the [kit guide](../../README.md).
