# Two kitchens and one rabbit

Sprout's strawberry stand opens for a single 76-turn shift. Earn 20 coins with jam and pie orders. Each step, successful job and Runner call costs one turn. Looking around or trying a job in the wrong place costs nothing. A failed shift restarts with fresh crops.

The cream rabbit wears a striped scarf and long ears poking through a toque. A red pot and gold oven mark the kitchen diamonds. The matching colors near the seated bear and fox mark the tables. Steam means a batch is cooking. A floating jar or pie over a stove means it is ready. The guest icons stay up because both guests keep ordering.

## Recipe book

| Station | Ingredients | Time | Serve personally | Send Runner |
| --- | --- | --- | --- | --- |
| Gold oven | 2 fruit | 4 turns | 5 coins | 4 coins |
| Red pot | 1 fruit | 2 turns | 3 coins | 2 coins |

Work on the green diamond to gather three berries. Your basket holds six and the patch regrows in six turns. The two stoves can cook at the same time. A finished batch stays on its stove until you take it with Work or send it with Runner. You can carry one tray. Take it to the matching guest and use Work to serve it.

Runner collects the first ready stove order, choosing pie if both are ready. If neither is ready, Runner advances time by one turn. A tray already in your hands stays there.

## A profitable shift

1. Work on the starting patch. Press Up and Left to reach gold. Work to bake a pie.
2. Press Right three times. Work at the red pot. Your pie has now had four turns to bake.
3. Use Runner twice. The first trip sells the pie for four coins and the second waits while the jam finishes.
4. Work to collect jam. Press Up twice and Work to serve the bear for three coins.
5. Press Down three times and Left twice to return to the patch. Repeat the cycle twice more to finish with 21 coins.

The directions above use keyboard controls. On the projected board each Up step travels toward the upper right and a Left step toward the upper left.

## Extending the simulation

Edit the `menu` recipes in [game.hpp](game.hpp) for prices, colors and cooking times. The crop and both stoves use [Batch](../../lib/iso/strategy.hpp). Advance each timer only on completed turns, skipping a batch created during that turn. Keep costs, directions and quantities synchronized with the hints, art and [solution](meta.json).
