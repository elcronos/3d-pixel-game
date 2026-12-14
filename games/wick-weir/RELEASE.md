# Wick & Weir · 1.0

Cottage Green teaches the lantern at the doorstep. Reedmill adds moths, the millrace shortcut and a water creature. Bell Weir ends with a two-swarm sluice and the return of the village lights. There are 14 required sluices, one shortcut and three optional gilded leaves.

**Playtime.** The design target is 15–25 minutes for a first exploration. Automated runs knew the route. The direct simulation reached the bell in 5:57 of active game time and the longer route with all three leaves took 6:38. First-time human pacing is unmeasured.

**Controls.** Use WASD or arrows to move, J or click to throw and recall, Space to dash, E to interact, Q/R to rotate and Escape to pause. On touch, use the left stick and right buttons. Tap Lantern to throw forward or drag to aim. Tap again to recall.

## Mobile input update

The collection version and the updated standalone export use the shared canvas input and C++ stick. Quick gestures between frames register once. An off-ring thumb gets a local origin. Lifting an action finger leaves movement engaged. Area changes preserve a held stick. Interruptions still cancel the lantern and clear movement. The [normal-frame phone viewport checks](../../docs/verification.md) passed in Chromium and WebKit. A physical device pass remains open.

## Release checks

| System | Evidence |
|---|---|
| Apple M1 Max, macOS 27.2, arm64 | Unzipped the app, verified its local signature, launched through macOS Launch Services from outside the project. A hidden Cocoa window rendered the automated 225-waypoint campaign on Apple OpenGL 4.1 Metal. All three beacons, final bell, ending and isolated save readback passed. |
| Chromium 160.0.8195.19, macOS | The normal HTTP build passed startup, menu input, playback with nonzero Web Audio samples, save and reload. Keyboard, mouse, blocked storage, 544×306 fallback, resizing and debug controls passed. |
| Chromium, 844×390 CSS pixels at 2× | Emulated multitouch completed the campaign with 25 throws and no leaves. Checked concurrent movement and aim, tap threshold, preview, dash, interrupt, rotation, simulated safe insets, focus loss, settings, checkpoint reload, defeat, retry, ending and Play Again. |
| Playwright WebKit 27.2, macOS | Keyboard-only campaign and Play Again passed. A separate 3× touch-enabled viewport test covered boot, audio context, save, reload and portrait switching. |
| GPU-free C++ tests | Four playthroughs covered normal aim, eight-way aim, all leaves without the shortcut and checkpoint reloads. Checked 35,280 shoreline and ford previews, mid-flight recall, both final guards, route guidance, dim recovery, warning timing, dash and camera immunity. [Test output](docs/simulation.log) |

Browser campaigns use real browser input events with a manually advanced simulation clock. The normal browser loop was tested separately. The Mac campaign used scripted actions, with no active physical monitor and no audible output check.

## Visual evidence

| View | Before | After |
|---|---|---|
| Apple Silicon | [Raw 3D](docs/native-raw.png) | [Pixel pass](docs/native-pixel.png) |
| Chromium | [Raw 3D](docs/web-raw.png) | [Pixel pass](docs/web-pixel.png) |

[Motion and tree occlusion](docs/occlusion.mp4) · [Touch aiming](docs/touch.png) · [Revealed ford](docs/ford.png) · [Moths](docs/moths.png) · [The bell terrace](docs/lights.png) · [Ending](docs/ending.png)

The silent 4.9-second clip captures the browser at 30 fps. The finished frame has exact 2× pixel blocks. At the matched opening camera, 98.85% of finished Mac and browser pixels agreed within four levels per RGB channel. Tracking a roof patch for 90 fixed-heading pan frames using integer translations gave 99.99% agreement at the same tolerance.

## Outstanding checks

- Physical iPhone Safari and Android Chrome sign-off remains open. No real phone was connected for this run. Actual thumb reach, browser chrome, orientation interruption, tab switching, thermal performance and full touch campaigns on both phones need verification. [Device checklist](tests/README.md)
- Apple Silicon only. The minimum deployment target is macOS 11. Older macOS releases were not tested. The archive is ad hoc signed and unnotarized, so Gatekeeper may ask for approval. No Intel or universal binary is included.
- Checkpoints are local. Browser storage restrictions can limit Continue to the current session. Desktop WebKit and Chromium emulation do not establish phone performance or compatibility.
