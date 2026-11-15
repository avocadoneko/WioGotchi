"""Pack the reviewed transparent sprite atlases into the LCD's 50px cells.

This is the build-time format conversion. The game draws pupil placement and
expressions separately, so reducing the artwork cannot introduce a crossed gaze.
Requires Pillow. Sources and direction: docs/character-design.md.
"""
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
SIZE = 50
COLORS = [
    (0, 0, 0), (8, 37, 61), (100, 180, 211), (145, 202, 221),
    (67, 142, 176), (255, 255, 255), (224, 205, 190), (155, 169, 162),
    (241, 127, 159), (244, 216, 99), (244, 67, 66), (242, 157, 57),
    (157, 111, 57), (81, 60, 44), (23, 62, 101), (222, 235, 240),
]


def alpha(image):
    return image.getchannel("A").point(lambda value: 255 if value >= 192 else 0)


def rows(image, expected):
    mask = alpha(image)
    spans, start = [], None
    for y in range(image.height):
        occupied = sum(mask.getpixel((x, y)) != 0 for x in range(image.width)) >= 12
        if occupied and start is None:
            start = y
        elif not occupied and start is not None:
            spans.append((start, y))
            start = None
    if start is not None:
        spans.append((start, image.height))
    assert len(spans) == expected, spans
    return spans


def cells(image, top, bottom):
    return [image.crop((i * image.width // 4, top, (i + 1) * image.width // 4, bottom)) for i in range(4)]


def indexed(image):
    values = []
    for r, g, b, a in image.getdata():
        if a < 192:
            values.append(0)
        else:
            values.append(min(range(1, 16), key=lambda i: sum((a - b) ** 2 for a, b in zip((r, g, b), COLORS[i]))))
    return values


def white_eyes(pixels):
    seen, components = set(), []
    for at, value in enumerate(pixels):
        if value not in (5, 15) or at in seen:
            continue
        todo, points = [at], []
        seen.add(at)
        while todo:
            n = todo.pop()
            points.append(n)
            x, y = n % SIZE, n // SIZE
            for xx, yy in ((x-1,y),(x+1,y),(x,y-1),(x,y+1)):
                near = yy * SIZE + xx
                if 0 <= xx < SIZE and 0 <= yy < SIZE and near not in seen and pixels[near] in (5, 15):
                    seen.add(near)
                    todo.append(near)
        if len(points) >= 8:
            components.append(points)
    eyes = sorted(components, key=len, reverse=True)[:2]
    result = []
    for points in eyes:
        xs, ys = [p % SIZE for p in points], [p // SIZE for p in points]
        x, y, right, bottom = min(xs), min(ys), max(xs), max(ys)
        if right - x < 3 or bottom - y < 3:
            continue
        # The inset of each white is a separate eye layer. This also removes
        # antialiased remnants of the source pupil before the game positions it.
        cx, cy = (x + right) / 2, (y + bottom) / 2
        rx, ry = max(1, (right - x) / 2 - .6), max(1, (bottom - y) / 2 - .6)
        for yy in range(y+1, bottom):
            for xx in range(x+1, right):
                if ((xx-cx)/rx)**2 + ((yy-cy)/ry)**2 < .9:
                    pixels[yy*SIZE+xx] = 16
        result.append((x,y,right-x+1,bottom-y+1))
    return sorted(result) if len(result) == 2 else [(0,0,0,0)] * 2


atlas = Image.open(ROOT / "assets/gopher/poses.png").convert("RGBA")
happy = Image.open(ROOT / "assets/gopher/happy-poses.png").convert("RGBA")
angel = Image.open(ROOT / "assets/gopher/angel-poses.png").convert("RGBA")
bands = rows(atlas, 9) + [(0, angel.height)]
frames, metadata = [], []
heights = [28, 49, 42, 42, 42, 43, 43, 43, 42, 44]
lines = ["// Generated from assets/gopher; see docs/character-design.md.",
         "// Go Gopher original: Renee French, CC BY 4.0; game: avocadoneko.",
         "#pragma once", "#include <stdint.h>", "namespace gopher {",
         "struct SpriteEye { uint8_t x,y,w,h; };",
         "struct GopherSprite { const uint16_t* runs; unsigned count; SpriteEye eyes[2]; };" ]
for row, (top, bottom) in enumerate(bands):
    source = cells(angel if row == 9 else atlas, top, bottom)
    if row == 3:
        source = cells(happy, 0, happy.height)
    if row == 0:
        source[2] = source[0]  # keep the two-hand baby pose for affection
    bounds = [alpha(cell).getbbox() for cell in source]
    assert all(bounds)
    factor = min(heights[row] / (bounds[0][3] - bounds[0][1]),
                 49 / max(b[2] - b[0] for b in bounds),
                 49 / max(b[3] - b[1] for b in bounds))
    baseline = max(b[3] for b in bounds)
    for pose, (cell, box) in enumerate(zip(source, bounds)):
        crop = cell.crop(box)
        crop = crop.resize((max(1, round(crop.width * factor)), max(1, round(crop.height * factor))), Image.Resampling.NEAREST)
        target = Image.new("RGBA", (SIZE, SIZE))
        target.paste(crop, ((SIZE-crop.width)//2, SIZE-round((baseline-box[1])*factor)))
        pixels = indexed(target)
        dynamic = pose < 3 and row < 9 and row != 5 and not (row == 2 and pose < 2) and not (row == 6 and pose < 2)
        eyes = white_eyes(pixels) if dynamic else [(0,0,0,0)] * 2
        runs = []
        for y in range(SIZE):
            x = 0
            while x < SIZE:
                value, end = pixels[y*SIZE+x], x+1
                while end < SIZE and pixels[y*SIZE+end] == value:
                    end += 1
                if value:
                    runs.extend((y*SIZE+x, ((end-x)<<5)|value))
                x = end
        number = len(frames)
        lines.append("static const uint16_t gopherFrame%d[]={%s};" % (number, ",".join(hex(v) for v in runs)))
        metadata.append("  {gopherFrame%d,%d,{{%s},{%s}}}," % (number, len(runs)//2, ",".join(map(str,eyes[0])), ",".join(map(str,eyes[1]))))
        frames.append(pixels)
lines += ["static const GopherSprite gopherSprites[]={"] + metadata + ["};", "}"]
(ROOT / "Gopher/GopherSprites.generated.h").write_text("\n".join(lines)+"\n")
print("Packed", len(frames), "50x50 sprite frames into", sum(len(line) for line in lines), "source bytes")
