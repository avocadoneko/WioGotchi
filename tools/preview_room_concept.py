"""Render the review-only room proposal without building or uploading firmware."""
import argparse
import os
from pathlib import Path
import subprocess
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--font")
args = parser.parse_args()
build = ROOT / "build"
build.mkdir(exist_ok=True)
binary = build / "room-concept-preview"
subprocess.run([os.environ.get("CXX", "clang++"), "-std=c++11", "-Wall", "-Wextra", "-Werror",
                "-fsanitize=address,undefined", "tools/preview_room_concept.cpp", "-o", str(binary)], cwd=ROOT, check=True)
subprocess.run([str(binary)], cwd=ROOT, check=True)
font = ImageFont.truetype(args.font, 22) if args.font else ImageFont.load_default()
for key, name in [("12", "day"), ("18", "sunset"), ("23", "night"), ("empty", "empty"), ("adult", "adult"), ("adult-sleep", "adult-sleep")]:
    Image.open(build / f"room-concept-{key}.ppm").resize((960, 720), Image.Resampling.NEAREST).save(ROOT / f"docs/room-concept-{name}.png")
sheet = Image.new("RGB", (1956, 522), "#f4faff")
draw = ImageDraw.Draw(sheet)
labels = ["ひる", "ゆうがた", "よる"] if args.font else ["Day", "Sunset", "Night"]
for i, (key, label) in enumerate(zip(["12", "18", "23"], labels)):
    draw.text((i * 652 + 10, 6), label, font=font, fill="#274254")
    picture = Image.open(build / f"room-concept-{key}.ppm").resize((640, 480), Image.Resampling.NEAREST)
    sheet.paste(picture, (i * 652 + 6, 34))
sheet.save(ROOT / "docs/room-concept-times.png")
print("Rendered review-only room concept; firmware was not built or uploaded")
