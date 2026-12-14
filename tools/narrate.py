"""Generate the lesson voice locally using the optional Kokoro v1 model."""
from pathlib import Path
import json, soundfile
from kokoro_onnx import Kokoro
root = Path(__file__).resolve().parents[1]
out = root / 'build/tutorial'
out.mkdir(parents=True, exist_ok=True)
model = root / 'build/voice'
voice = Kokoro(str(model/'model.onnx'), str(model/'voices.bin'))
for i, scene in enumerate(json.loads((root/'docs/tutorial.json').read_text())):
    line = scene[-1].replace('2.5D', 'two and a half D').replace('Opus 5.5','Opus five point five')
    samples, rate = voice.create(line, voice='af_heart', speed=1.04, lang='en-us')
    soundfile.write(out/f'voice-{i}.wav',samples,rate)
    print(i, scene[0], round(len(samples)/rate, 1), flush=True)
