"""Render a screen proposal without changing the game or firmware."""
from pathlib import Path
import subprocess
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "build/souvenirs"
OUTPUT = ROOT / "docs/souvenir-concept"
BUILD.mkdir(parents=True, exist_ok=True)
OUTPUT.mkdir(parents=True, exist_ok=True)
subprocess.run(["clang++", "-std=c++11", "-Wall", "-Wextra", "-Werror", "-fsanitize=address,undefined",
                "tools/preview_souvenirs.cpp", "-o", str(BUILD / "preview")], cwd=ROOT, check=True)
subprocess.run([str(BUILD / "preview")], cwd=ROOT, check=True)
font = ImageFont.truetype(str(ROOT / "build/MPLUSRounded1c-Medium.ttf"), 24)
names = ["found", "inventory", "placement", "room"]
labels = ["みつけた とき", "もっている もの（同じものは個数で）", "まどべの 3かしょから えらぶ", "3つ かざった へや"]
sheet = Image.new("RGB", (1304, 1044), "#fff9e4")
draw = ImageDraw.Draw(sheet)
for index, (name, label) in enumerate(zip(names, labels)):
    with Image.open(BUILD / f"{index}.ppm") as source:
        source.resize((960, 720), Image.Resampling.NEAREST).save(OUTPUT / f"{name}.png")
        x, y = index % 2 * 652, index // 2 * 522
        draw.text((x+10, y+5), label, fill="#274254", font=font)
        sheet.paste(source.resize((640, 480), Image.Resampling.NEAREST), (x+6, y+34))
sheet.save(OUTPUT / "screens.png")
print("Rendered souvenir screen proposals; game and firmware unchanged")
