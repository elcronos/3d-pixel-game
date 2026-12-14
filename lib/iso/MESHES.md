# 3D terrain and prop kit

Use the scene API from a 2.5D cartridge. It keeps game logic independent of the GPU. Both the horizontal coordinate and the depth coordinate are in cells. Heights are integer thirty-seconds of a cell. A prop on a raised cell uses the same lift as its tile.

```cpp
s.tile(7, 4, 6, 0, 8);          // Grass, palette slot 6, height 0.25.
s.prop(3, 7, 4, 11, 8);         // Lantern on that grass.
s.glow(7, 4, 11, 60, 1.3f);     // Light centered inside the lantern.
s.prop(4, 10, 5, 9, 0, 1, 1);  // Cottage rotated a quarter-turn.
```

The renderer converts the palette index to a color and the lift to world units. The two helpers in [meshes.hpp](meshes.hpp) emit opaque triangles with vertex colors into raylib’s current batch. They use a right-handed world with Y up. Fronts face +Z. Positive quarter-turns rotate local +X toward +Z. Quarter-turns also rotate the normals under a world-fixed key light.

## Ground

Pattern IDs are shared with the [flat board renderer](ART.md). Use 0 for grass, 1 water, 2 stone, 3 metal, 4 sand, 5 timber, 6 ice and 7 brick. Give each tile a stable seed from its cell position. One tile spans exactly one cell, centered on the given coordinates. Its walls run from the supplied top down to −0.68 world units. Place floor markers slightly above the material details, which rise 0.004 units above the surface.

## Props

The tint controls the main material or a selected accent. The sizes below are approximate at scale 1. Keep space around large silhouettes so a rotating camera can reveal the route.

| Kind | Form | Tint | Layout advice |
| --- | --- | --- | --- |
| 0 | Pine | Foliage | Height 2.56. Allow a canopy radius of 0.7. |
| 1 | Boulder | Rock | Fits one cell. |
| 2 | Cross-braced crate | Planks | Width 0.81, height 0.83. |
| 3 | Lantern | Glass | Center the glow 1.62 above the base. |
| 4 | Cottage | Roof | Reserve three by three cells. Door faces +Z. |
| 5 | Fence | Planks | One cell along X. Rotate once to run along Z. |
| 6 | Windmill | Roof and sail bands | Reserve three by three cells. Allow 3.3 units above the ground. |
| 7 | Stone arch | Masonry | Width 2.38 along X. Keep the central passage open. |
| 8 | Orchard tree | Foliage | Narrow trunk with a canopy radius near 0.9. |
| 9 | Crystals | Facets | Fits one cell. |
| 10 | Pillar | Masonry | Height 1.39, width 0.46. |
| 11 | Flower clump | Blooms | Low enough for path edges. |

Game code owns collision. Use the same layout data to place props and define blocked cells. Leave walkable spaces under canopies and archways when appropriate.

## Renderer integration

Use depth testing, opaque color, and disabled back-face culling for these meshes. The render pass owns camera placement, shadows, color effects, sprites and outlines. The mesh functions neither allocate GPU objects nor force a draw flush. The optional ninth argument to `iso::geo::prop` is elapsed play time in seconds. It turns windmill sails and can be held constant during pause. All remaining geometry is deterministic for a given seed.
