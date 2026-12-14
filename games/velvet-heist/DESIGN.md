# Steal the stars back

Each successful move or Wait advances all four owls. Before taking a turn, look at the rose squares. Landing on one costs a life. Waiting on one also costs a life. After a hit, two grace turns let you get away. Losing all three lives ends the run. A blocked step costs no time.

Cloak gives four protected turns, shown by mint sparkles. Activating it is free. A star restores one charge, so try to use the last charge before collecting the next star. Charges do not stack. The central bridge unlocks when you reach that garden's star.

The first owl sweeps down the tiled roofs, the second shines across the garden, and the last two cast crossing beams. Violet moonstones cast safe shadows. The rose beam is a forecast. A newly rose square under your feet leaves time to step away.

## Crossing with three lives

Use the starting camera angle for this walkthrough. Directions refer to individual keyboard presses.

1. Activate Cloak. Move right four and up three to take the first star.
2. Move down two and right two to cross the first bridge. Activate Cloak, go right four and down two for the second star.
3. Go up two and right five. Wait three times on the second bridge to let the two owls pass.
4. Move right three, activate Cloak, then go right twice and up three to take the last star.
5. Activate Cloak, go down three and right three to board the golden moon.

## Level editing

The roof bounds, star positions, moonstones and boat are in [game.hpp](game.hpp). Keep every star accessible on foot. The shared [shuttle and ray helpers](../../lib/iso/strategy.hpp) define patrol positions and the rose light forecast. Rendering and detection query the same forecast for a turn. To add a new patrol, update the owl array and cast its ray before the player moves. Recheck the default view, the overlapping beams and the [winning route](meta.json) after changing a patrol phase.
