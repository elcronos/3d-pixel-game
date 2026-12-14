# Sound effects

Include `iso/audio.hpp` in a C++20 game linked to raylib 5.5 with its audio module enabled. Keep one `iso::Audio` object for the session. Construction is silent. No sample files, background update function or global initialization are needed.

```cpp
iso::Audio sound;
// Inside the first pointer or key gesture, and again after returning to a tab
sound.start();
sound.play(6);

// When the player changes preferences
sound.mute(true);
sound.mute(false);

// Before closing the window or any shared device
sound.close();
```

| Value passed to play | Cue |
| --- | --- |
| 0 or outside 1–29 | Silence |
| 1–24 | Rising plucks in C major pentatonic, C3 through G7 |
| 25 | Short wooden step |
| 26 | Four-note victory cadence |
| 27 | Falling defeat phrase |
| 28 | Upward action sweep |
| 29 | Two-strike chime |

Each cue is synthesized once on first use as 22,050 Hz mono floating-point PCM. Raylib copies the samples into its device format and the temporary buffer is released. Different cues can overlap. Repeating a cue retriggers it from the start.

Call `start()` directly from user input. Repeated calls reuse the device. On the web, later gestures can also resume suspended Web Audio. For raylib 5.5 and Emscripten 4.0.23 add `-sEXPORTED_RUNTIME_METHODS=HEAPF32` at link time so miniaudio can access its mix buffer. If exporting other runtime methods, include `HEAPF32` in that list.

Playback before startup or without a ready device is silent. Muting stops this bank's sounds and suppresses new cues. Unmuting permits subsequent calls. Call `close()` explicitly, including before closing a device opened elsewhere. It releases the bank and closes only a device this object opened. It is safe to close twice or start again after closing. The mute preference persists across restarts.
