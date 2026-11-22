"""Preview the firmware's rotation mapper without uploading to a Wio Terminal."""
from pathlib import Path
import os
import subprocess
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT / "build" / "rotation"
OUTPUT.mkdir(parents=True, exist_ok=True)
binary = OUTPUT / "preview"
subprocess.run([os.environ.get("CXX", "clang++"), "-std=c++11", "-Wall", "-Wextra", "-Werror",
                str(ROOT / "tools/preview_rotation.cpp"), "-o", str(binary)], check=True)
subprocess.run([str(binary), str(OUTPUT / "frame")], check=True)
frames = []
for step in range(21):
    with Image.open(OUTPUT / ("frame-" + str(step) + ".ppm")) as frame:
        frames.append(frame.resize((640, 480), Image.Resampling.NEAREST))
sequence = frames + list(reversed(frames[:-1]))
durations = [30] * len(sequence)
durations[0] = durations[20] = durations[-1] = 800
destination = ROOT / "docs" / "gopher-rotation.gif"
sequence[0].save(destination, save_all=True, append_images=sequence[1:], duration=durations, loop=0)
print(destination)
