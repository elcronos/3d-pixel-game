# Wick & Weir

Bring one lantern through a drowned village. Restore the three beacons and ring the bell. Every gilded leaf is optional.

![Cottage Green](docs/play.png)

## In the arcade

From the repository root, use `./arcade build wick-weir --target both` and `./arcade play wick-weir`. The collection packages this game as `dist/wick-weir/mac.zip` and `dist/wick-weir/web.zip`. This directory links to the root vendor and shared library folders. Keep those links intact. The commands below run inside this game directory and refer to its own build outputs.

## Play

**Mac** — Unzip `dist/Wick-and-Weir-arm64.zip` and open **Wick and Weir.app**. This is an ad hoc signed Apple Silicon build. It has no Developer ID or notarization. See [release notes](RELEASE.md) for tested systems and limitations.

**Browser** — From this directory run `bash build.sh preview` and visit [localhost](http://127.0.0.1:8765/). Python 3 serves only `dist/web/`. The web archive extracts directly to a static site root. Serve over HTTP or HTTPS with the `.wasm` MIME type `application/wasm`. No network resources are needed after loading. For phones on a trusted local network, run `HOST=0.0.0.0 PORT=8766 bash build.sh preview` and open the Mac's LAN address on port 8766.

| Action | Desktop | Touch in landscape |
|---|---|---|
| Move | WASD or arrows | Press the ring or drag from the lower left |
| Aim and throw | Click, or face the target and press J | Tap Lantern for facing, or drag off it and release |
| Recall | J or another click | Tap Recall |
| Dash | Space | Dash |
| Beacon, sign or bell | E | Interact |
| Rotate | Q / R | Top arrows |
| Pause | Escape | Pause |
| Menus | Up/down, Enter, Escape, click | Tap a row |

Use the dotted arc to check the landing. A mint ring means a bronze cup is ready. At a red cup, throw onto dry land away from it and wait for the moths to settle. Recall, then cast into the cup. The new crossing stays open. Carry the lamp over shallow water to see the stones. A red ripple gives you time to dash.

A new checkpoint stores opened gates, beacons, leaves and a safe return position. Continue reads the last checkpoint. Settings are saved independently of progress. The Mac file is `~/Library/Application Support/Wick and Weir/v1.save`. The browser uses the origin's `localStorage` key `wick.weir.v1`. If access fails, checkpoints still work until the page closes.

## Rebuild

Use CMake 3.22 or newer with C++20. The tested setup used CMake 3.26.4, Apple Clang 21.0.0, raylib 5.5 and Emscripten 4.0.23. The project includes the raylib sources and all game assets. No asset generation is needed.

On Apple Silicon with Apple's Command Line Tools or Xcode installed, run the following from this directory.

```sh
bash build.sh native
ctest --test-dir build/native --output-on-failure
open "build/native/Wick and Weir.app"
```

The script packages resources, signs locally, verifies the signature and writes the Mac archive. To run its offline scripted campaign with isolated saves and screenshots, use the following command.

```sh
"build/native/Wick and Weir.app/Contents/MacOS/Wick and Weir" --verify build/check
```

For the web toolchain, use an already activated 4.0.23 SDK or install it locally once.

```sh
mkdir -p build
curl -fsSL https://codeload.github.com/emscripten-core/emsdk/tar.gz/refs/tags/4.0.23 -o build/emsdk.tgz
tar -xzf build/emsdk.tgz -C build
(cd build/emsdk-4.0.23 && ./emsdk install 4.0.23 && ./emsdk activate 4.0.23)
bash build.sh web
bash build.sh preview
```

## Rendering and tests

The renderer uses desktop OpenGL 3.3 with GLSL 330 and WebGL 2 with GLSL ES 300. The scene uses depth-tested meshes and foot-anchored sprites in a 640×360 framebuffer. The compositor samples the depth texture one source pixel away for contours and highlights. It scales to the largest whole-pixel multiple and centers the result. Menus and controls draw at display density.

Below 640×360 physical pixels the scene automatically uses 320×180. Select **Settings → Scene** to force that smaller buffer. Extra space is letterboxed. Below 320×180 the emergency fit uses nearest sampling at a fractional scale. Portrait suspends play. The native minimum is 480×270 window points.

F1 switches the live scene between raw and finished rendering. F2 toggles the low-resolution target, F3 contours, F4 snapping, F5 highlights and F6 HUD visibility. A Mac keyboard may require Fn. See [matched captures, motion and test results](RELEASE.md) and [automated browser tests](tests/README.md).

`src/game.cpp` contains the authored maps, collision, puzzles, enemies and guidance with no graphics dependency. `src/main.cpp` shares a bounded 60 Hz simulation and input path across platforms. `src/platform.cpp` handles audio, storage and browser integration. `src/scenery.cpp`, `src/render.cpp` and `src/ui.cpp` produce the world, pixel pass and interface. The scripts in `tools/` recreate the original tiles, sprites and synthesized audio with Pillow and NumPy.

## Credits

The visual direction follows the supplied description of the DrunkyFrogGames reel. The character, scenery, materials, maps, sound effects and score were made for Wick & Weir. [raylib 5.5](https://github.com/raysan5/raylib/releases/tag/5.5) is vendored under [its license](vendor/raylib-5.5/LICENSE). The GLFW desktop backend includes a marked local change that keeps a valid window context when no monitor is reported. See the bundled [GLFW license](vendor/raylib-5.5/src/external/glfw/LICENSE.md). [Bree Serif](assets/fonts/BreeSerif-LICENSE.txt) and [Lato](assets/fonts/Lato-LICENSE.txt) are distributed with their Open Font Licenses.
