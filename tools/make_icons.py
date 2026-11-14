"""Convert the licensed DOT ILLUST PNGs to local firmware drawing data.

Original PNGs and generated drawing data stay outside Git. Download the PNGs
listed in icons.json from their official pages, then pass --source-dir if needed.
Requires Pillow. This script never publishes or redistributes the source assets.
"""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--source-dir", type=Path, help="Folder containing the official PNG downloads")
args = parser.parse_args()
manifest = json.loads((ROOT / "tools/icons.json").read_text())
folder = ROOT / "assets/dot-illust"
folder.mkdir(parents=True, exist_ok=True)
lines = ["// Local DOT ILLUST drawing data; copyright nko. Do not redistribute as assets.",
         "// Sources and checksums: ../tools/icons.json; terms: https://dot-illust.net/terms/",
         "#pragma once", "#include <stdint.h>", "namespace gopher {",
         "struct DotIcon { const uint16_t* runs; unsigned count; };" ]
items=manifest["icons"]+manifest.get("extras",[])
lines.append("enum class Illustration : unsigned {" + ",".join(item["key"] for item in items) + "};")
counts = []
for index, item in enumerate(items):
    if item.get("source") == "project":
        counts.append(0)
        lines.append("static const uint16_t dotIcon%d[]={0};" % index)
        continue
    source = (args.source_dir or folder) / item["file"]
    if not source.is_file():
        raise SystemExit("Download " + item["page"] + " (PNG) to " + str(source))
    if hashlib.sha256(source.read_bytes()).hexdigest() != item["sha256"]:
        raise SystemExit("Asset changed; review the source before updating icons.json: " + str(source))
    destination = folder / item["file"]
    if source.resolve() != destination.resolve():
        shutil.copy2(source, destination)
    image = Image.open(source).convert("RGBA")
    # Format conversion for the LCD: preserve transparency and use nearest
    # neighbour sampling, with a two-pixel margin inside each 32-pixel icon.
    image.thumbnail((28, 28), Image.Resampling.NEAREST)
    canvas = Image.new("RGBA", (32, 32))
    canvas.paste(image, ((32 - image.width) // 2, (32 - image.height) // 2))
    data = []
    for y in range(32):
        x = 0
        while x < 32:
            r, g, b, alpha = canvas.getpixel((x, y))
            if alpha < 128:
                x += 1
                continue
            color = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)
            end = x + 1
            while end < 32:
                red, green, blue, opacity = canvas.getpixel((end, y))
                packed = ((red >> 3) << 11) | ((green >> 2) << 5) | (blue >> 3)
                if opacity < 128 or packed != color:
                    break
                end += 1
            data.extend([(y << 5) | x, end - x, color])
            x = end
    counts.append(len(data) // 3)
    lines.append("static const uint16_t dotIcon%d[]={%s};" % (index, ",".join(hex(n) for n in data)))
lines.append("static const DotIcon dotIcons[]={")
for index, count in enumerate(counts):
    lines.append("  {dotIcon%d,%d}," % (index, count))
lines.extend(["};", "}"])
(ROOT / "Gopher/DotIcons.generated.h").write_text("\n".join(lines) + "\n")
print("Prepared", sum(n > 0 for n in counts), "DOT ILLUST illustrations (local drawing data; not tracked)")
