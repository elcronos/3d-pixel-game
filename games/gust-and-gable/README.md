# Gust & Gable

![The floating orchard](docs/play.png)

Guide a red panda aviator across a floating orchard. Send each feather sail sliding onto a brass seal, then walk to the windmill door. The last sail needs a movable wind crate to stop it. You have unlimited Undo and no timer.

From the arcade root run `./arcade play gust-and-gable`. For Apple Silicon use `./arcade play gust-and-gable --target mac`. Rebuild changes with `./arcade build gust-and-gable --target both`.

| Action | Keyboard | Touch |
| --- | --- | --- |
| Move or face a blocked tile | WASD or arrows | Push the left stick |
| Send wind up to six cells | Space or J | Gust |
| Undo one move or gust | E or K | Undo |
| Turn the view | Q or R | Turn arrows |
| Start or pause | Enter or Escape | Start or pause button |

The pale square in the [opening view](docs/controls.png) marks where your next gust begins. Line up just south of the first sail, press toward it, then use Gust. The sail slides until something stops it. A splash sends it home. [Full walkthrough and mechanics](DESIGN.md) · [Ending](docs/ending.png).

## How the game was made

Claude Code returned `claude-opus-5-5` on the [first request](../../briefs/archive/gust-and-gable/request.txt). The C++ replay won without requesting a repair. [Creation hashes](creation.json) refer to the original response before review. To ask the current skill for a different take with the [same brief](../../briefs/gust-and-gable.txt), run this command from the arcade root.

```sh
./arcade new orchard-remix --engine claude --renderer 2.5d --target both "$(cat briefs/gust-and-gable.txt)"
```

| First review | Change and evidence |
| --- | --- |
| [Draft poses](docs/draft-poses.png) showed a small eye and goggle. The lit seal had 35 isolated color marks among 51 pixels. | [Final poses](docs/poses.png) have brass goggles, a split stride, a curved tail and larger, distinct teal and gold seals. The eight sprites passed the color-cluster checks. |
| [First view](docs/draft.png) clipped the pump mill. Yellow grass read as isolated board squares. | [Final view](docs/play.png) frames both landmarks. Larger connected meadows, grouped trees and a shorter status panel keep the first seal visible. |
| The character could look the wrong way after a camera turn. | The library projects the facing direction before mirroring the side profile. Inspect the [four-way turn](docs/rotation.mp4) and [touch view](docs/touch.png). |
| Entering the mill and pressing Undo in the same tick could let the game end outside the door. | Arrival now takes priority. Undo clears the old gust and splash. The [regression test](../../tests/orchard.cpp) exercises both hazards, Undo, the crate and the ending. |

## Maintenance

Edit [game.hpp](game.hpp) for the 24×20 map, movement, wind and win rules. Keep the peg, crate, seal and door coordinates aligned with the map. Edit [art.json](art.json) for the 16-color palette and [meta.json](meta.json) for the labels and replay. Run `./arcade test gust-and-gable` after changes and repeat the [platform tests](../../tests/README.md). The [library](../../lib/README.md) owns the camera, meshes, input, shaders, audio and menus.

Compare the same WebKit frame in [raw 3D](docs/raw.png), [pixel mode without lines](docs/no-outlines.png) and [finished pixel mode](docs/play.png). F1, F3, F4 and F6 switch the rendering path, contours, camera snapping and HUD. The [depth test](../../tests/world_probe.cpp) compares the sprite [in front of a tree](docs/front.png) and [behind it](docs/behind.png). [Release checks and limits](../../docs/verification.md).
