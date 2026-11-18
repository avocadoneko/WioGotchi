"""Encode the review-only GOPHER catch prototype; never uploads firmware."""
import csv
from pathlib import Path
import subprocess
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "build/catch-concept"
OUTPUT = ROOT / "docs/catch-concept"
FRAMES = BUILD / "video"
OUTPUT.mkdir(parents=True, exist_ok=True)
FRAMES.mkdir(parents=True, exist_ok=True)
font_path = ROOT / "build/MPLUSRounded1c-Medium.ttf"
caption_font = ImageFont.truetype(str(font_path), 23)
rows = list(csv.DictReader((BUILD / "timeline.csv").open()))
assert rows and rows[-1]["over"] == "1"
assert int(rows[-1]["sets"]) >= 2 and int(rows[-1]["duplicates"]) > 0

duplicate_at = next(int(row["frame"]) for row in rows if int(row["duplicates"]) > 0)
first_set = next(int(row["frame"]) for row in rows if int(row["sets"]) == 1)
ended_at = next(int(row["frame"]) for row in rows if row["over"] == "1")
game_at = next(int(row["frame"]) for row in rows if float(row["time"]) > 0)
for row in rows:
    index = int(row["frame"])
    with Image.open(BUILD / f"{index:03}.ppm") as source:
        screen = source.resize((960, 720), Image.Resampling.NEAREST)
    screen.save(FRAMES / f"{index:03}.png")
    if index == 30:
        screen.save(OUTPUT / "poster.png")

overview = Image.new("RGB", (1280, 1572), "#eefaff")
draw = ImageDraw.Draw(overview)
panels = [(30, "GOPHERもじあつめ"), (game_at+24, "もじは しろぬりと ふちどり"),
          (duplicate_at+5, "おなじ もじは セーフ"), (first_set+5, "GOPHER が そろった"),
          (ended_at+5, "クラッカーが パン！"), (ended_at+28, "しんきろくを おいわい")]
for position, (index, label) in enumerate(panels):
    x, y = (position % 2)*640, (position // 2)*524
    with Image.open(BUILD / f"{index:03}.ppm") as screen:
        overview.paste(screen.resize((640, 480), Image.Resampling.NEAREST), (x, y+36))
    draw.text((x+14, y+3), label, fill="#274254", font=caption_font)
overview.save(OUTPUT / "overview.png")

forms = Image.new("RGB", (960, 792), "#eefaff")
names = ["ベビー", "まる", "やるき", "ハッピー", "でれ", "おしゃ", "うと", "ぼさ", "ドラゴーファー"]
for index, name in enumerate(names):
    x, y = (index % 3)*320, (index // 3)*264
    ImageDraw.Draw(forms).text((x+10, y), name, fill="#274254", font=caption_font)
    with Image.open(BUILD / f"head-{index}.ppm") as screen:
        forms.paste(screen, (x, y+24))
forms.save(OUTPUT / "forms.png")

for selected, name in enumerate(["play-menu", "play-menu-catch"]):
    with Image.open(BUILD / f"play-menu-{selected}.ppm") as screen:
        screen.resize((960, 720), Image.Resampling.NEAREST).save(OUTPUT / f"{name}.png")

encoder = ROOT / "build/encode-preview"
encoder_source = ROOT / "tools/encode_preview.swift"
if not encoder.exists() or encoder.stat().st_mtime < encoder_source.stat().st_mtime:
    subprocess.run(["xcrun", "swiftc", "-swift-version", "5", "-module-cache-path",
                    str(ROOT / "build/swift-module-cache"), str(encoder_source), "-o", str(encoder)], check=True)
subprocess.run([str(encoder), str(FRAMES), str(OUTPUT / "gopher-mojiatsume.mp4"),
                "960", "720", "20", str(len(rows)), "0"], check=True)
print(f"Review video: {len(rows)/20:.2f} seconds; production firmware and device unchanged", flush=True)
