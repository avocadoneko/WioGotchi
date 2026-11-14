"""Compose screenshots rendered from the exact firmware drawing functions (Pillow)."""
import argparse
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--font")
args = parser.parse_args()
font = ImageFont.truetype(args.font, 22) if args.font else ImageFont.load_default()


def screenshot(name):
    return Image.open(ROOT / ("build/gopher-" + name + ".ppm")).convert("RGB")


def sheet(items, columns, scale, path):
    width, height = 320 * scale + 12, 240 * scale + 42
    result = Image.new("RGB", (columns * width, ((len(items) + columns - 1) // columns) * height), "#fff9e4")
    draw = ImageDraw.Draw(result)
    for index, (name, label) in enumerate(items):
        x, y = (index % columns) * width, (index // columns) * height
        draw.text((x + 10, y + 5), label, fill="#274254", font=font)
        result.paste(screenshot(name).resize((320 * scale, 240 * scale), Image.Resampling.NEAREST), (x + 6, y + 34))
    result.save(ROOT / path)


forms = ["まるゴーファー", "やるきゴーファー", "ハッピーゴーファー", "でれゴーファー",
         "おしゃゴーファー", "うとゴーファー", "ぼさゴーファー", "ドラゴーファー"]
sheet([(name, label) for name, label in [("room", "へや"), ("menu", "おせわ"), ("status", "じょうたい"),
       ("balance", "バランス"), ("debug", "なおす"), ("visit", "こうりゅう")]]
      if args.font else [(name, name) for name in ["room", "menu", "status", "balance", "debug", "visit"]],
      3, 2, "preview.png")
sheet([("form-" + str(i), forms[i] if args.font else "Form " + str(i + 1)) for i in range(8)],
      4, 1, "docs/gopher-forms.png")
screenshot("room").resize((960, 720), Image.Resampling.NEAREST).save(ROOT / "docs/gopher-room.png")
sheet([(name,label) for name,label in [("name-setup","なまえ"),("sleep-setting","ねるじかん"),
       ("menu","おせわ"),("menu-more","メニュー")]] if args.font else
      [(name,name) for name in ["name-setup","sleep-setting","menu","menu-more"]],
      2, 2, "docs/gopher-controls.png")
sheet([(name,label) for name,label in [("room","へや"),("snack","おやつ"),
       ("petting","なでる"),("debug","なおす")]] if args.font else
      [(name,name) for name in ["room","snack","petting","debug"]],
      2, 2, "docs/gopher-play.png")
sheet([(name,label) for name,label in [("prologue-0","ぷろろーぐ"),("prologue-1","たまご"),
       ("name-setup","おなまえは？"),("promise","いっしょに やくそく"),
       ("sleep-setting","ねるじかんの やくそく"),("status","じょうたい")]] if args.font else
      [(name,name) for name in ["prologue-0","prologue-1","name-setup","promise","sleep-setting","status"]],
      2, 2, "docs/gopher-onboarding.png")
sheet([(name,label) for name,label in [("prologue-1","たまご"),("menu","おせわ"),
       ("snack","おやつ"),("night","おやすみ")]] if args.font else
      [(name,name) for name in ["prologue-1","menu","snack","night"]],
      2, 2, "docs/gopher-updates.png")
print("Rendered preview.png and docs/gopher-{room,forms}.png")
