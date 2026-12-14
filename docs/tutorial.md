# Make your own pixel game

[Watch with English captions](https://elcronos.github.io/3d-pixel-game/#tutorial) · [Download the film](tutorial.mp4) · [Read the script](tutorial.json)

This 2 minute 28 second walkthrough uses actual gameplay recorded from the arcade. It moves from a simple design choice in Sprout Cafe to local preview, camera selection, generation, editing, a jump timing example and testing. The last chapters show the two-thumb drum layout, character critique and static export.

| Start | Chapter |
| --- | --- |
| 0:00 | The idea behind Wick & Weir |
| 0:18 | Describe a decision, then play a local example |
| 0:41 | Choose the view, install the skill and generate a game |
| 1:14 | Edit files, tune a jump and replay a match |
| 1:47 | Test both thumbs and review a character in motion |
| 2:08 | Export and share the games |

## Production

The tutorial uses WebKit gameplay, two earlier in-game camera captures, a narrated script and a separate WebVTT caption track. The video was composed locally with FFmpeg and SVG chapter cards. Narration was synthesized locally using [Kokoro](https://huggingface.co/hexgrad/Kokoro-82M) with the af_heart voice via [kokoro-onnx](https://github.com/thewh1teagle/kokoro-onnx). No voice model is needed to play the video or games.

To recreate it on a Mac, build the browser collection, install Playwright as in the [test guide](../tests/README.md), and make sure FFmpeg and rsvg-convert are on the path. The title cards use Georgia, Arial and Menlo. The recording driver sends ordinary key presses on the test clock. It provides longer pauses between turns in some games so the animations can finish.

```sh
export NODE_PATH="$PWD/build/browser-tests/node_modules"
node tools/capture.cjs comet-rally sprout-cafe floe-post velvet-heist ember-vale moss-vault cloudbound tide-cup neon-tides frostwatch chime-grove
python3.12 -m venv build/voice/env
build/voice/env/bin/python -m pip install kokoro-onnx==0.4.9 soundfile
curl -fL https://github.com/thewh1teagle/kokoro-onnx/releases/download/model-files-v1.0/voices-v1.0.bin -o build/voice/voices.bin
curl -fL https://github.com/thewh1teagle/kokoro-onnx/releases/download/model-files-v1.0/kokoro-v1.0.onnx -o build/voice/model.onnx
build/voice/env/bin/python tools/narrate.py
python3 tools/lesson.py
```

Rebuild the web collection to include the updated video, poster and caption track. The published game folders remain independent of the tutorial.
