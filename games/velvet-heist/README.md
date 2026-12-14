# Velvet Heist

![Velvet Heist gameplay](docs/play.png)

A turn-based stealth adventure on three lunar rooftops. Save the gold stars from patrolling moon owls and escape aboard the crescent skiff.

Run `./arcade play velvet-heist` from the arcade root. Use `./arcade play velvet-heist --target mac` for the Apple Silicon edition.

* Move with WASD, arrows or the left thumb control. Rose tiles mark moonlight that will catch you on your next move.
* **Cloak** with Space or J protects four turns. A gold star recharges it.
* **Wait** with E or K advances the owls by one step while you stand still.
* Q and R or the touch arrows turn the camera. Escape or the pause button opens the menu.

[How to cross the gardens](DESIGN.md) · [Creative brief](../../briefs/velvet-heist.txt) · [Shared patrol helpers](../../lib/iso/strategy.hpp)

## Development

Codex built the game with the rotating 2.5D contract. The cat's blue eyes and trailing rose scarf separate it from the moonlit roof. The native replay finished with three lives after 89 ticks and checked Play Again. All seven sprites passed the art checks.

Edit [game.hpp](game.hpp) to change gardens or patrols. Run `./arcade test velvet-heist`, then `./arcade build velvet-heist --target both`. The [strategy tests](../../tests/strategy.cpp) cover sight, catching, losing and a route with no injuries.
