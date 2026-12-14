# Frostwatch

![Frostwatch gameplay](docs/play.png)

A puffin keeper, one signal fire, and 65 seconds until dawn. Run short supply trips and keep both your warmth and the fire above zero.

## Play

Run `./arcade play frostwatch` at the repository root to start the local web edition. Use `./arcade play frostwatch --target mac` on Apple Silicon. Move with arrows or WASD. On a phone in landscape, use the left movement control and the labeled action buttons.

Walk over an orange-marked log pile to gather wood. By the fire, tap Space or J to Feed one log. Tap E or K for Warm when you need heat away from camp. Q and R turn the view. Escape pauses the game. Use Retry after a loss.

## How it was made

Codex authored this 2.5D survival directly in the shared C++20 kit from the [creative brief](../../briefs/frostwatch.txt). The [rules](game.hpp) use [adventure.hpp](../../lib/iso/adventure.hpp). The [pixel art](art.json) uses a local 16-color palette. The [metadata](meta.json) records the winning replay.

Run `./arcade test frostwatch` to check the route, then `./arcade build frostwatch --target both` to refresh both builds. See the [mechanics, walkthrough and art review](DESIGN.md) and the [shared adventure tests](../../tests/adventure.cpp).
