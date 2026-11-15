"""Encode the supplied creator avatar for the LCD, preserving its transparency.

This is a build-time resize and RGB332 format conversion, not a redrawn image.
Requires Pillow. The original image stays in assets/creator.
"""
from pathlib import Path
import hashlib
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "assets/creator/Bjork-profile_v2_round.png"
SIZE = 136


def display_color(r, g, b):
    packed = (r & 0xe0) | ((g & 0xe0) >> 3) | (b >> 6)
    blue = (0, 11, 21, 31)
    return ((packed & 0xe0) << 8) | ((packed & 0xc0) << 5) | ((packed & 0x1c) << 6) | ((packed & 0x1c) << 3) | blue[packed & 3]


image = Image.open(SOURCE).convert("RGBA")
assert image.width == image.height
image = image.resize((SIZE, SIZE), Image.Resampling.LANCZOS)
data = []
for y in range(SIZE):
    x = 0
    while x < SIZE:
        r, g, b, opacity = image.getpixel((x, y))
        if opacity < 128:
            x += 1
            continue
        color = display_color(r, g, b)
        end = x + 1
        while end < SIZE:
            r, g, b, opacity = image.getpixel((end, y))
            if opacity < 128 or display_color(r, g, b) != color:
                break
            end += 1
        data.extend((y * SIZE + x, end - x, color))
        x = end

lines = [
    "// Generated from assets/creator/Bjork-profile_v2_round.png, supplied by avocadoneko.",
    "// SHA-256: " + hashlib.sha256(SOURCE.read_bytes()).hexdigest(),
    "#pragma once", "#include <stdint.h>", "namespace gopher {",
    "constexpr unsigned CreatorIconSize=%d;" % SIZE,
    "static const uint16_t creatorIconRuns[]={",
]
for i in range(0, len(data), 24):
    lines.append("  " + ",".join(hex(n) for n in data[i:i+24]) + ",")
lines.extend(["};", "constexpr unsigned CreatorIconRunCount=sizeof(creatorIconRuns)/sizeof(creatorIconRuns[0])/3;", "}"])
(ROOT / "Gopher/CreatorIcon.generated.h").write_text("\n".join(lines) + "\n")
print("Prepared creator icon:", SIZE, "px,", len(data) // 3, "runs,", len(data) * 2, "bytes")
