"""Read captured frames from the desktop verification and browser clip tests."""
from pathlib import Path
import numpy as np
from PIL import Image

root = Path(__file__).resolve().parents[1]

def read(path):
    with Image.open(path) as image:
        return np.array(image.convert("RGB"), dtype=np.int16)

for mode in ["pixel", "raw"]:
    reference = read(root / "docs" / ("native-" + mode + ".png"))
    browser = read(root / "docs" / ("web-" + mode + ".png"))
    assert browser.shape == reference.shape == (720,1280,3)
    delta = np.abs(reference - browser)
    agreement = (delta.max(axis=2) <= 4).mean()
    print(f"{mode} agreement within 4 levels per RGB channel {agreement:.2%}")
    assert agreement > .96
    if mode == "pixel":
        assert np.all(browser.reshape(360,2,640,2,3) == browser[::2,None,::2,None,:])
        print("Verified exact 2x point sampling")

# Track an unlit patch of roof during a fixed-yaw pan. Integer translations
# alone should align the tile pattern. Pixels may differ slightly from vignette.
def frame(i):
    return read(root / "build" / "qa" / "pan" / f"{i:03}.png")[::2,::2,:]
x,y = 243,73
pattern = frame(8)[y:y+32,x:x+51]
diffs = []
for i in range(9,99):
    image = frame(i)
    def cost(dx,dy):
        crop = image[dy:dy+32,dx:dx+51]
        return np.abs(crop[::3,::3]-pattern[::3,::3]).mean()
    _,x,y = min((cost(a,b),a,b) for b in range(y-4,y+5) for a in range(x-5,x+6))
    diffs.append(np.abs(image[y:y+32,x:x+51]-pattern).max(axis=2))
agreement = (np.stack(diffs)<=4).mean()
print(f"Roof pan agreement across 90 frames {agreement:.2%}")
assert agreement > .97
