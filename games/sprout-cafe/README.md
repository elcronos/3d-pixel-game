# Sprout Cafe

![Sprout Cafe gameplay](docs/play.png)

A turn-based restaurant simulation on a floating orchard patio. Run both kitchens, choose between tips and faster delivery, and earn 20 coins within 76 turns.

From the arcade root run `./arcade play sprout-cafe` for the browser or `./arcade play sprout-cafe --target mac` for Apple Silicon.

* Move with the arrow keys, WASD or the touch control. The light wood in the middle is the work area.
* Use **Work** with Space or J to pick fruit on green, cook at a stove or handle a tray.
* Use **Runner** with E or K to deliver a ready batch for one coin less. Runner waits one turn when no dish is ready.
* Tap the named buttons on touch. Escape or the pause button stops play.

[Recipe book and walkthrough](DESIGN.md) · [Creative brief](../../briefs/sprout-cafe.txt) · [Shared production timer](../../lib/iso/strategy.hpp)

## Development

Codex authored the C++ rules, indexed sprites and solution using the fixed board contract. The first visual pass showed a fruit tree behind the jam icon. We moved the tree to separate the guest order from the canopy. The app's 103-tick input replay and Play Again passed, and all 16 sprites passed the art check.

Run `./arcade test sprout-cafe` after changing the recipes. Rebuild with `./arcade build sprout-cafe --target both`. The [strategy tests](../../tests/strategy.cpp) cover production and closing time.
