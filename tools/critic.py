#!/usr/bin/env python3
"""Check indexed 3d-pixel-game art. Only the optional sheet needs Pillow."""
import argparse
import json
import re
import sys
from collections import Counter
from pathlib import Path


def unique_keys(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError(f"duplicate JSON key {key!r}")
        result[key] = value
    return result


def decode(document):
    """Resolve indices before measuring artwork, including aliased colours."""
    if not isinstance(document, dict):
        raise ValueError("expected an object with palette and sprites")
    palette = document.get("palette")
    if not isinstance(palette, list) or len(palette) != 16:
        raise ValueError("palette needs exactly 16 colours")
    colours = []
    for i, entry in enumerate(palette):
        if not isinstance(entry, str) or not re.fullmatch(r"#[0-9a-fA-F]{6}", entry):
            raise ValueError(f"palette index {i:X} must use #RRGGBB")
        colours.append(tuple(bytes.fromhex(entry[1:])))

    sprites = document.get("sprites")
    if not isinstance(sprites, dict) or not {"hero", "walk"} <= sprites.keys():
        raise ValueError("sprites must include hero and walk")
    frames = {}
    for name, rows in sprites.items():
        if not name.strip() or not isinstance(rows, list) or not 3 <= len(rows) <= 48:
            raise ValueError(f"{name!r} needs a name and 3 to 48 rows")
        pixels = {}
        for y, row in enumerate(rows):
            if not isinstance(row, str) or not re.fullmatch(r"[.0-9A-F]{3,48}", row):
                raise ValueError(f"{name} row {y+1} needs 3 to 48 characters from .0123456789ABCDEF")
            if len(row) != len(rows[0]):
                raise ValueError(f"{name} row {y+1} differs in width from the first row")
            for x, index in enumerate(row):
                if index != ".":
                    pixels[x, y] = colours[int(index, 16)]
        if not pixels:
            raise ValueError(f"{name} has no visible pixels")
        frames[name] = pixels
    hero, walk = sprites["hero"], sprites["walk"]
    if len(walk) != len(hero) or len(walk[0]) != len(hero[0]):
        raise ValueError("hero and walk must use equal canvas dimensions")
    return colours, frames


def bounds(pixels):
    xs, ys = zip(*pixels)
    return min(xs), min(ys), max(xs), max(ys)


def value(rgb):
    r, g, b = rgb
    return round(.299*r + .587*g + .114*b)


def critique_sprite(name, pixels, warnings):
    character = name in ("hero", "walk")
    count = len(pixels)
    if character and count < 3:
        raise ValueError(f"{name} has too few marks to read as a character")

    # Separate single-colour texture noise from marks detached from the silhouette.
    lonely = specks = 0
    for (x, y), colour in pixels.items():
        neighbours = [pixels.get((x+dx, y+dy)) for dx, dy in
                      ((-1, 0), (1, 0), (0, -1), (0, 1))]
        lonely += colour not in neighbours
        if not any(neighbours):
            specks += not any((x+dx, y+dy) in pixels for dx in (-1, 1) for dy in (-1, 1))
    if character and count >= 12 and specks/count >= .8:
        raise ValueError(f"{name} is scattered dots. Connect the main silhouette before adding details")
    if character and count >= 32 and lonely/count >= .95:
        raise ValueError(f"{name} has almost no connected colour clusters. Group the body into solid planes")
    if count >= 20 and lonely/count >= .32:
        warnings.append(f"{name} has {lonely}/{count} isolated colour marks. Merge noisy shading, keeping focal accents")
    if count >= 8 and specks/count >= .15:
        warnings.append(f"{name} has {specks} detached dots. Check for stray marks around the silhouette")
    if not character:
        return
    left, top, right, bottom = bounds(pixels)
    if count >= 16 and count/((right-left+1)*(bottom-top+1)) >= .94:
        warnings.append(f"{name} reads as a box. Check the silhouette for a distinguishing feature")
    values = sorted(map(value, pixels.values()))
    trim = count // 20
    if values[-trim-1] - values[trim] < 42:
        warnings.append(f"{name} has a narrow value range. Check separation of body and details in grayscale")


def pattern(pixels):
    """Ignore whole-frame offsets and palette swaps when comparing poses."""
    left, top, _, _ = bounds(pixels)
    ids = {}
    return {(x-left, y-top): ids.setdefault(colour, len(ids))
            for (x, y), colour in sorted(pixels.items())}


def critique(document):
    colours, frames = decode(document)
    warnings = []
    for rgb, repeats in Counter(colours).items():
        if repeats > 1:
            warnings.append(f"palette uses #{bytes(rgb).hex()} {repeats} times. Check redundant slots")
    for name, pixels in frames.items():
        critique_sprite(name, pixels, warnings)

    a, b = frames["hero"], frames["walk"]
    area = a.keys() | b.keys()
    changed = sum(p not in a or p not in b or
                  max(abs(u-v) for u, v in zip(a[p], b[p])) >= 12 for p in area)
    if pattern(a) == pattern(b) or not changed or (len(area) >= 24 and changed == 1):
        raise ValueError("walk needs a distinct pose. Move a foot, wheel, fin or other joint beyond a shift or recolour")
    if changed/len(area) < .07 or a.keys() == b.keys():
        warnings.append(f"walk changes {changed}/{len(area)} marks. Check stride and silhouette at 1x")
    if abs(bounds(a)[3] - bounds(b)[3]) > 1:
        warnings.append("walk shifts the ground contact by over one pixel. Check foot anchoring")
    return warnings


def sheet(document, path):
    """Show each sprite unfiltered on two backgrounds and without colour."""
    try:
        from PIL import Image, ImageDraw
    except ImportError as exc:
        raise ValueError("--sheet requires Pillow. Install it in a venv or omit --sheet") from exc
    if path.suffix.lower() != ".png":
        raise ValueError("--sheet needs a .png output path")
    _, frames = decode(document)
    rows = document["sprites"]
    order = ["hero", "walk"] + [name for name in frames if name not in ("hero", "walk")]
    columns = [("1x", 1), ("Dark", 6), ("Light", 6), ("Shape", 6), ("Values", 6)]
    width = max(100, max(len(rows[n][0]) for n in order)*6 + 12)
    height = max(80, max(len(rows[n]) for n in order)*6 + 28)
    out = Image.new("RGB", (width*len(columns), 22 + height*len(order)), "#121923")
    draw = ImageDraw.Draw(out)
    for i, (label, _) in enumerate(columns):
        draw.text((i*width+6, 4), label)
    for j, name in enumerate(order):
        y = 22 + j*height
        draw.text((6, y), name)
        for i, (label, scale) in enumerate(columns):
            x = i*width
            background = "#ede1cd" if label == "Light" else "#233041"
            draw.rectangle((x+2, y+16, x+width-3, y+height-3), fill=background)
            tile = Image.new("RGB", (len(rows[name][0]), len(rows[name])), background)
            for pos, colour in frames[name].items():
                if label == "Shape":
                    colour = (255, 255, 255)
                if label == "Values":
                    colour = (value(colour),)*3
                tile.putpixel(pos, colour)
            tile = tile.resize((tile.width*scale, tile.height*scale), Image.Resampling.NEAREST)
            out.paste(tile, (x+(width-tile.width)//2, y+height-tile.height-8))
    path.parent.mkdir(parents=True, exist_ok=True)
    out.save(path)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("art", type=Path)
    parser.add_argument("--sheet", type=Path, help="write a PNG contact sheet with Pillow")
    args = parser.parse_args()
    try:
        document = json.loads(args.art.read_text(encoding="utf-8"), object_pairs_hook=unique_keys)
        warnings = critique(document)
        if args.sheet:
            sheet(document, args.sheet)
    except (OSError, ValueError) as error:
        print(f"ERROR {args.art} — {error}", file=sys.stderr)
        return 1
    for warning in warnings:
        print("WARN", warning)
    print(f"PASS {args.art} — {len(document['sprites'])} sprites, {len(warnings)} warnings. Review in motion.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
