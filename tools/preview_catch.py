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
title_font = ImageFont.truetype(str(font_path), 29)
caption_font = ImageFont.truetype(str(font_path), 23)
rows = list(csv.DictReader((BUILD / "timeline.csv").open()))
assert rows and rows[-1]["over"] == "1"
assert int(rows[-1]["sets"]) >= 2 and int(rows[-1]["duplicates"]) > 0

duplicate_at = next(int(row["frame"]) for row in rows if int(row["duplicates"]) > 0)
first_set = next(int(row["frame"]) for row in rows if int(row["sets"]) == 1)
second_set = next(int(row["frame"]) for row in rows if int(row["sets"]) == 2)
ended_at = next(int(row["frame"]) for row in rows if row["over"] == "1")
for row in rows:
    index = int(row["frame"])
    with Image.open(BUILD / f"{index:03}.ppm") as source:
        screen = source.resize((960, 720), Image.Resampling.NEAREST)
    image = Image.new("RGB", (960, 816), "#eefaff")
    draw = ImageDraw.Draw(image)
    draw.text((18, 4), "GOPHER キャッチ", fill="#274254", font=title_font)
    if row["over"] == "1":
        caption = "GOPHER いがいを ひろうと おしまい"
    elif second_set <= index < second_set + 20 or first_set <= index < first_set + 20:
        caption = "6しゅるいで つぎの GOPHER"
    elif duplicate_at <= index < duplicate_at + 24:
        caption = "おなじ もじは セーフ"
    elif float(row["time"]) > 10:
        caption = "だんだん スピードアップ"
    else:
        caption = "じゅんばんは じゆう"
    draw.text((942, 10), caption, anchor="ra", fill="#39799c", font=caption_font)
    image.paste(screen, (0, 48))
    draw.text((18, 780), "かたむける イメージ", fill="#39799c", font=caption_font)
    tilt = float(row["tilt"])
    draw.text((350, 779), "ひだり", fill="#39799c", font=caption_font)
    draw.text((588, 779), "みぎ", fill="#39799c", font=caption_font)
    device = Image.new("RGBA", (144, 44))
    pen = ImageDraw.Draw(device)
    pen.rounded_rectangle((24, 9, 120, 35), radius=6, fill="#a8dbf2", outline="#39799c", width=2)
    pen.rounded_rectangle((34, 13, 104, 31), radius=2, fill="#eefaff")
    for x in (37, 48, 59):
        pen.rectangle((x, 6, x+7, 9), fill="#39799c")
    rotated = device.rotate(-tilt * 30, Image.Resampling.BICUBIC)
    image.paste(rotated, (425, 770), rotated)
    draw.ellipse((488+tilt*100, 806, 496+tilt*100, 814), fill="#39799c")
    image.save(FRAMES / f"{index:03}.png")
    if index == first_set + 5:
        image.save(OUTPUT / "poster.png")

overview = Image.new("RGB", (1280, 1572), "#eefaff")
draw = ImageDraw.Draw(overview)
panels = [(85, "じゅんばんは じゆう"), (duplicate_at+5, "おなじ もじは セーフ"),
          (first_set+5, "GOPHER が そろった"), (first_set+35, "つぎの 6もじへ"),
          (second_set+22, "スピードアップ"), (ended_at+12, "まちがえたら おしまい")]
for position, (index, label) in enumerate(panels):
    x, y = (position % 2)*640, (position // 2)*524
    with Image.open(BUILD / f"{index:03}.ppm") as screen:
        overview.paste(screen.resize((640, 480), Image.Resampling.NEAREST), (x, y+36))
    draw.text((x+14, y+3), label, fill="#274254", font=caption_font)
overview.save(OUTPUT / "overview.png")

encoder = ROOT / "build/encode-preview"
encoder_source = ROOT / "tools/encode_preview.swift"
if not encoder.exists() or encoder.stat().st_mtime < encoder_source.stat().st_mtime:
    subprocess.run(["xcrun", "swiftc", "-swift-version", "5", "-module-cache-path",
                    str(ROOT / "build/swift-module-cache"), str(encoder_source), "-o", str(encoder)], check=True)
subprocess.run([str(encoder), str(FRAMES), str(OUTPUT / "preview.mp4"),
                "960", "816", "20", str(len(rows)), "0"], check=True)
print(f"Review video: {len(rows)/20:.2f} seconds; production firmware and device unchanged", flush=True)
