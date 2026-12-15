# Browser playtests

Run the static preview on 127.0.0.1 port 8765 in another terminal. From the project root, install Playwright in a scratch folder and run the checks with Node.js.

```sh
npm install --prefix build/browser-tests playwright@1.66.0
build/browser-tests/node_modules/.bin/playwright install chromium webkit
export NODE_PATH=build/browser-tests/node_modules
node tests/live-touch.cjs
node tests/browser.cjs
node tests/browser.cjs clip
node tests/keys.cjs
node tests/webkit.cjs
```

`tests/live-touch.cjs` uses the regular browser loop at 3× density on `?observe=1`. It covers a sub-frame swipe, an off-center origin, simultaneous fingers, lifting one thumb, orientation and cancellation. Optionally pass the server origin as the first argument.

For `tests/browser.cjs`, pass one or several case names to run a subset. Set TRACE=1 to log each simulation step batch. Screenshots go to build/qa. The tests create isolated profiles and use no external game resources.

* **live** uses the normal URL, first-interaction Web Audio, the browser frame loop, keyboard menus, storage and Continue.
* **keyboard** covers first-interaction Web Audio, walking, throwing, recalling, the first sluice, a page reload, camera turns, dash, clicks, pause, and both framebuffer modes.
* **porch** replays the Cottage Green walk and samples the visible hat in three frames. The lamplighter should stay visible in front of the cottage, disappear behind the foreground pine, then reappear.
* **blocked** denies access to localStorage and checks that play still works.
* **touch** uses a 2× landscape viewport and Chrome DevTools Protocol touch events. It exercises simultaneous movement and aiming, preview accuracy, tap tolerance, dash, simulated 44 px side insets and a 21 px bottom inset, cancellation, rotation, browser focus loss, camera buttons, pause, instructions and persistent settings.
* **journey** drives the movement stick, aimed throws, recall and Interact through the route in path.txt, including a deliberate defeat in Reedmill, retry, the final bell, the lights returning and Play Again. **green** is the shorter Cottage Green smoke test.
* **clip** runs separately and requires FFmpeg on PATH. It checks the debug controls, captures matched raw and finished frames, then records a 30 fps Cottage Green walk and turn from the browser. The silent clip uses exactly two fixed ticks per video frame. This case refreshes docs/web-raw.png, docs/web-pixel.png and docs/occlusion.mp4.

The keyboard campaign in `tests/keys.cjs` uses desktop Playwright WebKit. It navigates the entire route with WASD, J, E and Enter. `tests/webkit.cjs` checks the normal loop with a 3× touch-enabled WebKit viewport. Both use the same local server.

The keyboard campaign and all Chromium cases except live use the development URL `/?test=1`. The observer exposes a read-only-by-convention snapshot at `window.__GAME__.state`. The clock command `window.__GAME__.tick(n)` advances up to 300 fixed simulation ticks and renders once. Tests never write gameplay state, teleport or inject game actions. Inputs are browser events. Playwright forces tabs to stay focused, so a nested browsing context triggers a trusted browser blur instead. A real tab switch still needs a separate check. The accelerated clock cannot measure playing time, frame rate or music streaming quality. CDP verifies that Web Audio reports a running context. The live test also checks for nonzero PCM samples in the miniaudio mix buffer. It cannot confirm audible speaker output.

## Native and visual checks

Run `bash build.sh native` and `ctest --test-dir build/native --output-on-failure`. The bundled native verification mode uses a separate save folder. To recreate the visual comparison, use a 2× macOS display with the native 640×360 point verification window. Run the browser clip test first and install Pillow and NumPy in your Python environment.

```sh
"build/native/Wick and Weir.app/Contents/MacOS/Wick and Weir" --verify build/check
cp build/check/pixel.png docs/native-pixel.png
cp build/check/raw.png docs/native-raw.png
python3 tests/compare.py
```

`tests/path.txt` stores the hand-authored playthrough. Rebuild its C++ header with `python3 tests/path.py` after changing it. The shared simulation tests include an alternative route that collects all three leaves and skips the shortcut.

## Physical device checks

Repeat on an actual iPhone in Safari and on an actual Android phone in Chrome. These checks remain separate from emulation.

- [ ] Open in portrait, rotate to landscape, and check both notch positions and browser chrome changes.
- [ ] Start with touch. Check audio after first contact. Move while aiming, releasing, dashing and interacting.
- [ ] Rotate during aim. Verify no throw, residual movement or attacks while interrupted.
- [ ] Open a different tab while aiming. Return, resume, check sound and inputs.
- [ ] Latch a gate, reload, Continue and confirm progression and settings.
- [ ] Complete the full touch route, trigger a defeat, retry, ring the bell and play again.
- [ ] Verify HUD readability, control reach and pacing in both scene sizes.
