"""Compose and encode twelve monthly room proposals without changing firmware."""
from pathlib import Path
import subprocess
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "build/seasons"
OUTPUT = ROOT / "docs/seasons"
OUTPUT.mkdir(parents=True, exist_ok=True)
FONT = ImageFont.truetype(str(ROOT / "build/MPLUSRounded1c-Medium.ttf"), 26)
SMALL_FONT = ImageFont.truetype(str(ROOT / "build/MPLUSRounded1c-Medium.ttf"), 22)
LABELS = ["ちいさな かがみもち", "いつもの へや", "ちいさな おひなさま", "さくら と はなふぶき", "かぶと", "あめ と たなの カエル",
          "いつもの へや", "まどの よこの ふうりん", "おつきみもち（よるは まんげつ）", "めが ひかる カボチャ", "こうようした はっぱ", "ツリーと くつした（25にちまで）"]
encoder = ROOT / "build/encode-preview"
subprocess.run(["xcrun", "swiftc", "-swift-version", "5", "-module-cache-path", str(ROOT / "build/swift-module-cache"),
                str(ROOT / "tools/encode_preview.swift"), "-o", str(encoder)], cwd=ROOT, check=True)
overview_dir = BUILD / "overview"
overview_dir.mkdir(exist_ok=True)
for month in range(1, 13):
    folder = BUILD / f"month-{month:02}"
    folder.mkdir(exist_ok=True)
    for frame in range(96):
        with Image.open(BUILD / f"{month:02}-{frame:03}.ppm") as image:
            picture = image.resize((960, 720), Image.Resampling.NEAREST)
        canvas = Image.new("RGB", (960, 768), "#f4faff")
        ImageDraw.Draw(canvas).text((16, 8), f"{month}がつ　{LABELS[month-1]}", font=FONT, fill="#274254")
        canvas.paste(picture, (0, 48))
        canvas.save(folder / f"{frame:03}.png")
        if frame == 24:
            canvas.save(OUTPUT / f"month-{month:02}.png")
        if month == 9 and frame == 72:
            canvas.save(OUTPUT / "month-09-night.png")
    subprocess.run([str(encoder), str(folder), str(OUTPUT / f"month-{month:02}.mp4"), "960", "768", "12", "96", "0"], check=True)
    print(f"Finished month {month}", flush=True)

for frame in range(96):
    overview = Image.new("RGB", (1920, 2080), "#f4faff")
    draw = ImageDraw.Draw(overview)
    for month in range(1, 13):
        x, y = ((month-1) % 3)*640, ((month-1)//3)*520
        draw.text((x+12, y+7), f"{month}がつ　{LABELS[month-1]}", font=SMALL_FONT, fill="#274254")
        with Image.open(BUILD / f"{month:02}-{frame:03}.ppm") as picture:
            overview.paste(picture.resize((640, 480), Image.Resampling.NEAREST), (x, y+36))
    overview.save(overview_dir / f"{frame:03}.png")
    if frame == 24:
        overview.save(OUTPUT / "all-months.png")
subprocess.run([str(encoder), str(overview_dir), str(OUTPUT / "all-months.mp4"), "1920", "2080", "12", "96", "0"], check=True)

sequence_dir = BUILD / "sequence"
sequence_dir.mkdir(exist_ok=True)
for month in range(1, 13):
    for frame in range(96):
        source = BUILD / f"month-{month:02}" / f"{frame:03}.png"
        target = sequence_dir / f"{(month-1)*96+frame:03}.png"
        if not target.exists():
            target.symlink_to(source)
subprocess.run([str(encoder), str(sequence_dir), str(OUTPUT / "monthly-tour.mp4"), "960", "768", "12", "1152", "0"], check=True)
(OUTPUT / "monthly-tour-revised.mp4").write_bytes((OUTPUT / "monthly-tour.mp4").read_bytes())
for temporary in OUTPUT.glob("*.mp4.sb-*"):
    temporary.unlink()
print("Rendered all 12 seasonal review videos; firmware was not changed", flush=True)
