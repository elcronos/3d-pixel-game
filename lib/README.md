# Shared C++20 library

The arcade contains 13 games. Twelve share the cartridge runtime, with seven rotating 2.5D worlds and five fixed isometric stages. Wick & Weir uses its own campaign and renderer and shares the touch utilities and depth target. Game rules, state and sound synthesis run locally. Python handles authoring, validation, packaging and the preview server.

## Pick a starting point

Each header below works without raylib or a GPU. The [cartridge interface](iso/kit.hpp) includes all four. Use the small pieces that fit your game. The [genre guide](../.agents/skills/3d-pixel-game/references/genres.md) gives the signatures available to authors.

| Mechanic | Library | See it in play |
| --- | --- | --- |
| Steering inertia and acceleration | [motion.hpp](iso/motion.hpp) · `Drive`, `approach` | [Comet Rally](../games/comet-rally/game.hpp) |
| Interception and rebounds | [motion.hpp](iso/motion.hpp) · `Vec`, `near`, `reflect` | [Tide Cup](../games/tide-cup/game.hpp) |
| Jump buffering, edge grace and moving landings | [motion.hpp](iso/motion.hpp) · `Jump` | [Cloudbound](../games/cloudbound/game.hpp) |
| Damage protection, experience and limited resources | [adventure.hpp](iso/adventure.hpp) · `Vitality`, `Progress`, `Meter` | [Ember Vale](../games/ember-vale/game.hpp), [Frostwatch](../games/frostwatch/game.hpp) |
| Seeded rooms, loops and shortest paths | [adventure.hpp](iso/adventure.hpp) · `Random`, `Maze<N>` | [Moss Vault](../games/moss-vault/game.hpp) |
| Patrols and sight lines | [strategy.hpp](iso/strategy.hpp) · `shuttle`, `ray` | [Velvet Heist](../games/velvet-heist/game.hpp) |
| Parallel production timers | [strategy.hpp](iso/strategy.hpp) · `Batch` | [Sprout Cafe](../games/sprout-cafe/game.hpp) |
| Hit windows and early or late feedback | [rhythm.hpp](iso/rhythm.hpp) · `Beat` | [Neon Tides](../games/neon-tides/game.hpp) |

For example, a survival game can apply the same bounded resource type to fire and wood. A failed payment leaves both meters unchanged.

```cpp
iso::adventure::Meter fire{22 * 60, 40 * 60};
iso::adventure::Meter wood{2, 3};
if (wood.spend(1)) fire.gain(9 * 60);
```

## Input and replay

Keyboard, touch and replays use the same logical actions. In a cartridge, read `dx,dy` for a new direction, `hx,hy` for held direction, `a,b` for action presses and `holdA,holdB` while buttons remain down. The 2.5D host also supplies continuous `moveX,moveY` axes. Space or J activates A. E or K activates B.

| Layout | On a phone in landscape | Game example |
| --- | --- | --- |
| Fixed isometric | Tap an arrow pointing along the diamond edge. Down-right maps to R, down-left to D, up-left to L and up-right to U. | [Floe Post](../games/floe-post/README.md) |
| Rotating 2.5D | Drag the left analog stick, use the right action buttons and turn with the two camera arrows. Q and R turn the desktop camera. | [Gust & Gable](../games/gust-and-gable/README.md) |
| Two stationary lanes | Set `"controls": "duet"` in board metadata. The left and right thumbs play A and B independently. | [Neon Tides](../games/neon-tides/README.md) |

In the `solution` string, `R+A30` holds Right and action A together for 30 ticks. Each token adds one neutral tick. A wait such as `.88` takes 89 ticks, so `.88 A` presses A on tick 90. Duet replays use actions and waits only. Use `s.hint(desktopText, touchText)` for device-specific cues and `s.burst(x,y,color,age)` for a timed spark effect. The game owns the effect timer.

## Runtime map

| Module | Responsibility |
| --- | --- |
| [stick.hpp](iso/stick.hpp) and [touch.js](touch.js) | Thumb ownership, quick taps, projected board directions, cancellation and focus events |
| [kit.hpp](iso/kit.hpp) and [proof.cpp](proof.cpp) | Shared inputs, draw commands, replay decoding and headless victory checks |
| [art.hpp](iso/art.hpp) and [scene.hpp](iso/scene.hpp) | [Pixel clusters](iso/ART.md), board projection, sorting, scenery and sprites |
| [depth.hpp](iso/depth.hpp) | Depth target shared by Wick & Weir and the rotating worlds |
| [world.hpp](iso/world.hpp), [orbit.hpp](iso/orbit.hpp), [world_shaders.hpp](iso/world_shaders.hpp) | Camera tracking, lighting, sprite cutouts, occlusion and contours |
| [meshes.hpp](iso/meshes.hpp) | Terrain and twelve [3D props](iso/MESHES.md) |
| [audio.hpp](iso/audio.hpp) | [Synthesized notes and effects](iso/AUDIO.md) |
| [hud.hpp](iso/hud.hpp) and [main.cpp](main.cpp) | Presentation, touch controls, desktop bindings and game screens |

## A cartridge is a directory

Write `game.hpp` as a default-constructible Game with a fixed-step update and a pure paint function. Return screen-independent commands. Actor positions use grid coordinates. A board lift uses scene pixels. A 2.5D lift uses thirty-seconds of a cell. Define colors, sprites and poses in `art.json`. Set labels, the backdrop, accent and deterministic solution in `meta.json`. Keep design and maintenance notes in `DESIGN.md`.

The launcher validates data and writes `autogen.hpp` and `typeface.hpp` into the build directory. Never hand-edit those headers. In isometric mode, scene commands are sorted first by pass and then by grid depth, preserving ties. Keep terrain contiguous, reserve accent colors for interactive objects, and use the sprite foot as the contact point. The host advances at 60 Hz, caps accumulated time at 120 ms, and draws menus in actual framebuffer pixels. Camera-independent board games use 480×270 and fit fractionally with nearest filtering only if the display cannot fit one complete source frame.

## 2.5D world path

The CLI selects the [world author contract](../.agents/skills/3d-pixel-game/references/contract-25d.md). The renderer is saved in meta.json and selects ISO_WORLD_3D in the generated header. Rendering and replay consume identical game commands. The GPU-free proof verifies map limits, focus, terrain, props and character visibility commands. It cannot tell whether an object blocks a particular camera angle.

At 60 Hz the controller resolves directional press edges in screen space, then maps both edges and holds into the current quarter-turn basis. Continuous movement has normalized moveX and moveY that follow the interpolated angle during a turn. The camera smoothly follows the requested horizontal position and the elevation of the hero’s feet, then snaps the final projection. The main color pass uses orthographic depth testing. A discarded billboard pixel leaves depth untouched. A second pass samples nearby depth values for one-pixel silhouettes and highlights, and adds a locator when the body and head are hidden. A 320×180 scene is used below a 640×360 framebuffer. HUD and touch coordinates stay in display pixels.

The cartridge owns collision policy. Use the same map for blocking and painting and keep the hero’s feet at the tile lift. Six visible glow commands can light nearby geometry. The [mesh catalog](iso/MESHES.md) describes sizing. The camera rotates the view of a single world and the caster’s footprint stays fixed. Use `s.facingActor(x, y, "hero", dx, dy, lift)` for a right-facing side profile. It projects the world direction to decide when to mirror the art. Supply distinct poses yourself if you need front and back views.

### Move an existing board into 2.5D

1. In a copy of the game, set the renderer in meta.json to `2.5d`. Keep the rules and the original replay.
2. Call `s.focus(playerX,playerY,15.f)` after `s.board(width,height)`. Follow the interpolated position for smooth glides. Give every frame a terrain tile, a modeled prop and a visible hero or walk pose.
3. Replace tall scenery sprites with `s.prop` calls using the same occupancy map. Recheck the ground lift and scale of every actor. Existing board sprites are measured in source pixels and the world gives each 24 pixels one cell of height.
4. Run `./arcade test <slug>` and rebuild both platforms. Verify all four headings, foreground occlusion and interaction prompts. Preserve the old game directory when the two layouts should coexist.

## Reuse decisions

Wick & Weir supplied the real-time contact, interruption and display lessons. Floe Post exposed the need for a direction edge per gesture, short glides which accept a new direction, and reversible state. Chime Grove needed held movement, memory prompts, visible note cues and time pressure. Controller exposes both edge and continuous state without imposing genre-specific mechanics.

Wick & Weir retains its own 640×360 3D renderer and optional 320×180 pass. Its `shared` link resolves to this directory. Its `vendor` link points at the root raylib tree. For a larger game copy its camera and scene approach selectively. The [engineering reference](../.agents/skills/3d-pixel-game/references/engineering.md) gives entry points.
