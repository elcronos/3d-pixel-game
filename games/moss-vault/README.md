# Moss Vault

![Moss Vault gameplay](docs/play.png)

Carry a spore colony through three seeded mazes. Pick up a key on every floor, dodge thorns, then descend at the gold stairs.

## Play

Run `./arcade play moss-vault` at the repository root to start the local web edition. Use `./arcade play moss-vault --target mac` on Apple Silicon. Move with arrows or WASD. On a phone in landscape, use the left movement control and the labeled action buttons.

Before moving, press E or K for Seed to change the layout. After starting, Seed spends a pod to heal. Space or J triggers Stun. Move onto beetles to squash them. Every successful step advances one turn. Escape pauses the game. Use Retry after a loss.

## How it was made

Codex authored this Isometric roguelike directly in the shared C++20 kit from the [creative brief](../../briefs/moss-vault.txt). The [rules](game.hpp) use [adventure.hpp](../../lib/iso/adventure.hpp). The [pixel art](art.json) uses a local 16-color palette. The [metadata](meta.json) records the winning replay.

Run `./arcade test moss-vault` to check the route, then `./arcade build moss-vault --target both` to refresh both builds. See the [mechanics, walkthrough and art review](DESIGN.md) and the [shared adventure tests](../../tests/adventure.cpp).
