# Chime Grove

![Garden opening](docs/play.png)

Listen for each phrase and watch for glowing flowers. Walk Pip next to a flower and press Space or J to chime. E or K spends one dewdrop on Echo. The touch buttons use the same action names. Three mistakes or timeouts end a concert.

Claude Opus 5.5 generated the initial C++ state machine, phrase tables, art and replay from the [brief](../../briefs/chime-grove.txt). The final pass improved the baton, flowers, tree position and hint wording. The release checks include a timeout and a clean retry. See the [review evidence](../../docs/verification.md).

[Second phrase](docs/midpoint.png) · [Touch](docs/touch.png) · [Character and foliage](docs/poses.png) · [Ending](docs/ending.png)

[Design, controls and walkthrough](DESIGN.md) · [Creation record](creation.json)

From the arcade root run `./arcade build chime-grove --target both`, then `./arcade play chime-grove --target web` or `./arcade play chime-grove --target mac`.

Edit game.hpp for rules, art.json for sprites and meta.json for colors, labels and the proof. Run `./arcade test chime-grove` after edits. See the [kit guide](../../README.md).
