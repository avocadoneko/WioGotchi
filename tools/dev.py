"""Reproducible host tests, screen previews and Wio Terminal builds. Never uploads."""
import argparse
import hashlib
import io
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import urllib.request
import zipfile
from rpcble import prepare as prepare_rpcble

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "build"
LIBRARIES = ROOT / ".arduino" / "libraries"
FQBN = "Seeeduino:samd:seeed_wio_terminal"


def run(arguments, **kwargs):
    subprocess.run([str(a) for a in arguments], cwd=ROOT, check=True, **kwargs)


def dependencies():
    LIBRARIES.mkdir(parents=True, exist_ok=True)
    for item in json.loads((ROOT / "tools/libraries.json").read_text()):
        folder = LIBRARIES / item["archive"][:-4]
        stamp = folder / ".verified-sha256"
        if stamp.exists() and stamp.read_text().strip() == item["sha256"]:
            continue
        url = "https://downloads.arduino.cc/libraries/github.com/Seeed-Studio/" + item["archive"]
        print("Downloading", item["archive"], flush=True)
        with urllib.request.urlopen(url, timeout=60) as response:
            data = response.read()
        if hashlib.sha256(data).hexdigest() != item["sha256"]:
            raise RuntimeError("Library checksum mismatch: " + item["archive"])
        with zipfile.ZipFile(io.BytesIO(data)) as archive:
            for member in archive.infolist():
                target = (LIBRARIES / member.filename).resolve()
                if not target.is_relative_to(LIBRARIES.resolve()):
                    raise RuntimeError("Unsafe archive path")
                # Official Arduino library archives contain files/directories only.
                if (member.external_attr >> 16) & 0o170000 == 0o120000:
                    raise RuntimeError("Archive contains a symlink")
            archive.extractall(LIBRARIES)
        if not (folder / "library.properties").is_file():
            raise RuntimeError("Unexpected library folder: " + str(folder))
        stamp.write_text(item["sha256"] + "\n")

    prepare_rpcble()


def test(compiler):
    for name in ("orientation", "navigation", "gopher"):
        binary = BUILD / (name + "-test")
        run([compiler, "-std=c++11", "-Wall", "-Wextra", "-Werror",
             "-fsanitize=address,undefined", "tests/" + name + "_test.cpp", "-o", binary])
        run([binary])
    run([sys.executable, ROOT / "tests/package_ble_trial_test.py"])
    if (LIBRARIES / "Seeed_Arduino_rpcBLE-1.0.0").is_dir():
        prepare_rpcble()
        run([sys.executable, ROOT / "tests/rpcble_client_test.py"])


def preview(compiler, font):
    require_icons()
    binary = BUILD / "gopher-preview"
    run([compiler, "-std=c++11", "-Wall", "-Wextra", "-Werror",
         "tests/preview.cpp", "-o", binary])
    run([binary, BUILD / "gopher"])
    command = [sys.executable, ROOT / "tools/preview.py"]
    if font:
        command += ["--font", font]
    run(command)


def build(cli, config):
    prepare_rpcble()
    require_icons()
    command = [cli]
    if config:
        command += ["--config-file", Path(config).resolve()]
    environment = dict(os.environ, TZ="Asia/Tokyo")
    # The RTC initial value includes __DATE__/__TIME__; cached objects would
    # otherwise keep an older build time even when rebuilding before upload.
    run(command + ["compile", "--clean", "--fqbn", FQBN, "--libraries", LIBRARIES,
                   "--build-property", "compiler.cpp.extra_flags=-fstack-usage",
                   "--build-path", BUILD / "gopher", "--output-dir", BUILD / "gopher-firmware",
                   ROOT / "Gopher"], env=environment)
    # rpcUnified runs setup/loop on a 20 KB task stack. Leave room for callees
    # by rejecting any individual sketch function that reserves over 4 KB.
    report = BUILD / "gopher/sketch/Gopher.ino.cpp.su"
    frames = []
    for line in report.read_text().splitlines():
        name, size, kind = line.rsplit("\t", 2)
        if kind != "static" or int(size) > 4096:
            raise RuntimeError("Sketch stack budget exceeded: " + line)
        frames.append(int(size))
    if not frames:
        raise RuntimeError("Missing sketch stack usage data")
    print("Stack frame check passed; largest frame:", max(frames), "bytes")
    destination = ROOT / "firmware/Gopher.ino.bin"
    destination.parent.mkdir(exist_ok=True)
    shutil.copy2(BUILD / "gopher-firmware/Gopher.ino.bin", destination)
    print("Built", destination)


def require_icons():
    if not (ROOT / "Gopher/DotIcons.generated.h").is_file():
        raise SystemExit("Prepare the licensed menu icons first: python3 tools/make_icons.py --source-dir /path/to/downloads (see docs/assets.md)")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=["deps", "test", "preview", "build"])
    parser.add_argument("--compiler", default=os.environ.get("CXX", "clang++"))
    parser.add_argument("--cli", default=os.environ.get("ARDUINO_CLI", "arduino-cli"))
    parser.add_argument("--config", default=os.environ.get("ARDUINO_CONFIG"))
    parser.add_argument("--font", help="Noto Sans CJK JP font for preview labels")
    args = parser.parse_args()
    BUILD.mkdir(exist_ok=True)
    if args.action == "deps":
        dependencies()
    elif args.action == "test":
        test(args.compiler)
    elif args.action == "preview":
        preview(args.compiler, args.font)
    else:
        missing = [item["archive"] for item in json.loads((ROOT / "tools/libraries.json").read_text())
                   if not (LIBRARIES / item["archive"][:-4] / "library.properties").exists()]
        if missing:
            parser.error("Run 'python3 tools/dev.py deps' first")
        build(args.cli, args.config)


if __name__ == "__main__":
    main()
