# Pixel scenery

Include `iso/art.hpp` from a C++20 target linked to raylib 5.5. All art is drawn directly into the active 480 × 270 scene. Present that scene with point sampling at an integer scale. The header uses the raylib shapes batch and owns no textures, files or graphics state.

## Building an isometric view

Call `iso::backdrop(sky, horizon, seconds)` once. Blue and aqua horizons select the polar bay. Other palettes select the orchard. Call `iso::scenicBackdrop(sky, horizon, seconds, polar)` to choose directly. Pass game time in seconds and hold it constant while paused.

Place the center of a cell at `x = originX + 16 * (col - row)` and `y = originY + 8 * (col + row) - elevation`. Sort tiles from back to front by increasing `col + row`. Keep the seed tied to the board position so moving the camera never repaints a tile.

```cpp
int seed = row * 113 + col;
iso::tile(x, y, 9, Color{168, 227, 242, 255}, 6, seed);
if (selected) iso::rim(x, y, Color{255, 216, 87, 255});
iso::shadow(x, y, 8);
iso::sprite(x, y, pixels, width, height, palette, 1, facingLeft);
```

Each `tile(x, y, height, top, pattern, seed)` has a 32 × 16 face centered on `(x, y)`. Height extends down from that face. Use an opaque `top` color. Adjacent faces share their stair-step rim. Draw selection rims after surrounding terrain, then shadows and foot-anchored objects.

| Pattern | Surface |
| --- | --- |
| 0 | Meadow turf with buttercups and exposed soil |
| 1 | Water with horizontal ripples |
| 2 | Split stone paving |
| 3 | Riveted metal key |
| 4 | Windblown sand |
| 5 | Timber planks |
| 6 | Frosted ice with violet fracture faces |
| 7 | Bonded brick |

## Characters and details

`sprite(x, y, pixels, w, h, palette, scale = 1, flip = false)` reads exactly `w` characters per row, top first. Concatenate string literals or separate rows with newlines. Use `.` for transparency and `0` through `F` for palette indices. Slot zero is always opaque. Other slots preserve alpha. Provide a color for every referenced slot. Positive integer scales and horizontal flips keep the foot centered at the same point. The last row ends at `y - 1`.

Use `shadow(x, y, radius = 8)` beneath characters, `tuft(x, y, color, seed)` for small grass details and `sparkle(x, y, color, phase)` for a pulsing glint. Phase is in radians. `shade(color, factor)` multiplies RGB, clamps the result and preserves alpha.
