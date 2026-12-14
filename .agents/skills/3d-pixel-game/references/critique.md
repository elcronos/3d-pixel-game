# Reviewing isometric pixel art

Start with the playable build and the intended player action. Ask a reviewer who did not paint the art to identify the player, the immediate objective and the risk from the opening frame. Let them try the first action before explaining the controls. A beautiful frame still needs work if the player misreads a blocked path or loses their character.

## Check the sprite data

From the kit root, substitute the game's directory name for `<slug>`.

```sh
python3 tools/critic.py games/<slug>/art.json
python3 tools/critic.py games/<slug>/art.json --sheet build/poses.png
python3 -m unittest discover -s tests -p test_critic.py
```

Only the sheet needs Pillow. If installed in the kit environment, use `build/venv/bin/python` for the second command. It shows the original size and four nearest-neighbor enlargements on dark and light grounds, in silhouette and in grayscale. For a project with a different asset pipeline, such as Wick & Weir, inspect its actual sprite atlas and rendered poses directly.

* **Errors** return a nonzero exit code. Fix malformed rows, missing or empty sprites, mismatched frame sizes and extreme character fragmentation. A pose that only shifts the whole drawing, remaps colors or makes an imperceptible change needs a more distinct gesture.
* **Warnings** keep exit code zero. Review isolated colors, stray dots, a rectangular silhouette, a compressed value range, reused palette entries, limited motion and baseline shifts. A single bright eye, a boxy robot or a floating spirit can be deliberate. Preserve details that help the player read the action.
* **Limits** matter. The tool counts like-colored edge neighbors and checks disconnected marks including diagonals. It compares visible RGB values and shape patterns. It cannot judge intent, anatomy, timing, background contrast, depth order, HUD legibility or a level's composition.

## Pass 1 — character

1. **Identity.** View both poses at game size. Hide color and name one identifying feature visible from the outline alone. Give a courier a projecting satchel, a beetle a divided shell or a tugboat a distinct bow. Avoid relying on one accent pixel or a familiar humanoid costume.
2. **Readability.** Put the character on the brightest floor, the darkest shadow and the busiest crossing. In grayscale, check that the leading edge and action cue survive all three. Adjust the broad body value or a selective rim before adding detail. Preserve a clear focal accent for facing or intent.
3. **Motion.** Alternate the poses at playback speed. Look for a planted foot, wheel or hull, a stable pivot and a meaningful shift of weight. Check both directions, idle to movement, action and recovery. Fix a sliding contact point or a mirrored tool that jumps hands. For airborne movement, keep altitude clear with a stable shadow.
4. **Depth.** Pass behind and then in front of one tall prop. Watch the head, active tool and shadow. Check that occlusion matches collision and the player becomes legible again immediately.

## Pass 2 — whole scene

Capture the opening view and the busiest playable moment on the actual target. Include a touch HUD if supported. Compare the scene buffer at 1× with the displayed frame at integer zoom. Review a slow pan or a sequence of adjacent frames for motion defects.

| Check | Visible fault | Repair to try |
| --- | --- | --- |
| Composition | Floor and trim compete with the objective | Group scenery into quiet masses, reserve the strongest contrast for decisions |
| Pixel clusters | Confetti shading, accidental pinholes or staircase bumps | Join fragments into lit and shaded planes, redraw broken edge rhythms |
| Projection | Floating feet, tile cracks or mismatched slopes | Align contact points and shared corners to the same projection and grid |
| Depth and light | Tangents, inconsistent shadows or unreadable walls | Separate overlapping outlines and choose one key light direction |
| Repetition | A signature crack or highlight repeats on every tile | Keep a quiet base and place a few purposeful variants near landmarks |
| Motion and scale | Crawl on stationary edges, blurred cells or flickering outlines | Check camera snapping, point sampling and integer presentation before repainting |
| Interaction | A thumb covers the destination or a hazard reads as decoration | Reframe the view, move the control or add a distinct shape cue |

Record each issue with a frame or timestamp, its effect on play, a proposed change and the result after inspecting the same view again. Mark unobserved targets as unverified. Keep unresolved issues visible in the game's release notes. A clean console run alone cannot establish visual quality.
