# Ember Vale

![Ember Vale gameplay](docs/play.png)

As a fennec sorcerer, free three mountain shrines from a crown of restless spirits. The pink curses remember where you were standing. Step away before they burst.

## Play

Run `./arcade play ember-vale` at the repository root to start the local web edition. Use `./arcade play ember-vale --target mac` on Apple Silicon. Move with arrows or WASD. On a phone in landscape, use the left movement control and the labeled action buttons.

Hold Space or J to cast Pulse. Tap E or K to raise Veil. After clearing a grove, release both actions and tap Pulse to raise power or Veil to add two maximum hearts. Q and R turn the camera. Escape pauses the game. Use Retry after a loss.

## How it was made

Codex authored this 2.5D action RPG directly in the shared C++20 kit from the [creative brief](../../briefs/ember-vale.txt). The [rules](game.hpp) use [adventure.hpp](../../lib/iso/adventure.hpp). The [pixel art](art.json) uses a local 16-color palette. The [metadata](meta.json) records the winning replay.

Run `./arcade test ember-vale` to check the route, then `./arcade build ember-vale --target both` to refresh both builds. See the [mechanics, walkthrough and art review](DESIGN.md) and the [shared adventure tests](../../tests/adventure.cpp).
