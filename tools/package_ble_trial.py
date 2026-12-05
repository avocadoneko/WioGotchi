"""Package the hardware-checked WioGotchi firmware using existing build data."""
import argparse
import hashlib
import io
import json
from pathlib import Path
import struct
import subprocess
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]
DOCS = ROOT / "docs/ble-trial"
APP_BASE, FLASH_END = 0x4000, 0x80000
UF2_START, UF2_SECOND, UF2_END = 0x0A324655, 0x9E5D5157, 0x0AB16F30
SAMD51_FAMILY = 0x55114460


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def make_uf2(data):
    if len(data) < 8 or len(data) > FLASH_END - APP_BASE:
        raise ValueError("Invalid Wio Terminal application size")
    stack, reset = struct.unpack_from("<II", data)
    if not (0x20000000 <= stack <= 0x20040000 and reset & 1
            and APP_BASE <= (reset & ~1) < APP_BASE + len(data)):
        raise ValueError("Invalid application vectors; expected a SAMD51 app at 0x4000")
    count = (len(data) + 255) // 256
    blocks = []
    for index in range(count):
        header = struct.pack("<8I", UF2_START, UF2_SECOND, 0x2000,
                             APP_BASE + index * 256, 256, index, count, SAMD51_FAMILY)
        payload = data[index * 256:(index + 1) * 256].ljust(256, b"\x00")
        blocks.append(header + payload + bytes(220) + struct.pack("<I", UF2_END))
    result = b"".join(blocks)
    verify_uf2(data, result)
    return result


def verify_uf2(data, uf2):
    count = (len(data) + 255) // 256
    if len(uf2) != count * 512:
        raise ValueError("Invalid UF2 length")
    restored = bytearray()
    for index in range(count):
        block = uf2[index * 512:(index + 1) * 512]
        expected = (UF2_START, UF2_SECOND, 0x2000, APP_BASE + index * 256,
                    256, index, count, SAMD51_FAMILY)
        if struct.unpack_from("<8I", block) != expected or struct.unpack_from("<I", block, 508)[0] != UF2_END:
            raise ValueError("Invalid UF2 header, address or family")
        restored.extend(block[32:288])
    if bytes(restored) != data.ljust(count * 256, b"\x00"):
        raise ValueError("UF2 payload differs from the checked firmware")


def archive_bytes(files):
    buffer = io.BytesIO()
    with zipfile.ZipFile(buffer, "w", compression=zipfile.ZIP_DEFLATED) as archive:
        for name, data in sorted(files.items()):
            # Fixed metadata makes repeated packaging byte-for-byte reproducible.
            entry = zipfile.ZipInfo(name, date_time=(2026, 11, 24, 0, 0, 0))
            entry.compress_type = zipfile.ZIP_DEFLATED
            entry.external_attr = 0o100644 << 16
            archive.writestr(entry, data)
    return buffer.getvalue()


def add_tree(files, folder, prefix):
    if not folder.is_dir():
        raise ValueError("Missing source directory: " + str(folder))
    for path in sorted(folder.rglob("*")):
        if path.is_file() and not path.name.startswith("."):
            files[prefix + "/" + path.relative_to(folder).as_posix()] = path.read_bytes()


def developer_materials(build, metadata):
    options = json.loads((build / "build.options.json").read_text())
    sdk = Path(options["hardwareFolders"].split(",")[0])
    if sdk.name != metadata["board_package"] or options["fqbn"] != metadata["board"]:
        raise ValueError("Build board/version differs from firmware metadata")
    commands = json.loads((build / "compile_commands.json").read_text())
    toolchain = Path(commands[0]["arguments"][0]).parent
    sources = {}
    for folder in ("cores/arduino", "variants/wio_terminal", "libraries/SPI", "libraries/Wire",
                   "libraries/Seeed_Arduino_LCD", "libraries/Seeed_Arduino_FreeRTOS",
                   "libraries/Adafruit_ZeroDMA", "libraries/Adafruit_TinyUSB_Arduino"):
        add_tree(sources, sdk / folder, "sdk/" + folder)
    for name in ("boards.txt", "platform.txt", "package.json"):
        sources["sdk/" + name] = (sdk / name).read_bytes()
    dependencies = json.loads((ROOT / "tools/libraries.json").read_text())
    for library in dependencies:
        folder = library["archive"][:-4]
        add_tree(sources, ROOT / ".arduino/libraries" / folder, "libraries/" + folder)
    sources["libraries.json"] = (ROOT / "tools/libraries.json").read_bytes()
    sources["relink_trial.py"] = (ROOT / "tools/relink_trial.py").read_bytes()
    sources["rpcble-1.0.0.patch"] = (ROOT / "tools/patches/rpcble-1.0.0.patch").read_bytes()
    math = sdk.parents[2] / "tools/CMSIS/5.7.0/CMSIS/DSP/Lib/GCC/libarm_cortexM4lf_math.a"
    sources[math.name] = math.read_bytes()
    sources["cmsis/LICENSE.txt"] = (sdk.parents[2] / "tools/CMSIS/5.7.0/LICENSE.txt").read_bytes()
    sources["cmsis-atmel/LICENSE"] = (sdk.parents[2] / "tools/CMSIS-Atmel/1.2.1/LICENSE").read_bytes()
    sources["toolchain/license.txt"] = (toolchain.parent / "share/doc/gcc-arm-none-eabi/license.txt").read_bytes()
    with tempfile.TemporaryDirectory(prefix="wiogotchi-trial-") as temporary:
        stripped = Path(temporary) / "object"
        inputs = {"core.a": build / "core/core.a",
                  "objects/core/variant.cpp.o": build / "core/variant.cpp.o"}
        for folder in ("sketch", "libraries"):
            for path in sorted((build / folder).rglob("*.o")):
                inputs["objects/" + path.relative_to(build).as_posix()] = path
        if "objects/sketch/Gopher.ino.cpp.o" not in inputs:
            raise ValueError("Missing sketch object for relinking")
        for name, path in inputs.items():
            subprocess.run([str(toolchain / "arm-none-eabi-objcopy"), "--strip-debug",
                            "--enable-deterministic-archives",
                            str(path), str(stripped)], check=True, capture_output=True)
            sources[name] = stripped.read_bytes()
    sources["BUILDING.txt"] = (
        f"Developer materials for WioGotchi {metadata['package']}\n\n"
        "Library/core sources and relinkable objects used by this release.\n"
        "rpcBLE includes the local fixes recorded in rpcble-1.0.0.patch.\n"
        "Licenses and copyright notices remain in the source files.\n"
        "See sdk/cores/arduino and sdk/libraries/{SPI,Wire} for LGPL-covered sources.\n"
        "GNU LGPL 2.1: ../licenses/LGPL-2.1.txt\n\n"
        "Toolchain: Seeeduino arm-none-eabi-gcc 7-2017q4, Cortex-M4F, hard float.\n"
        "Install Seeeduino:samd@1.8.6 with Arduino CLI to obtain that toolchain.\n"
        "Project build instructions: https://github.com/avocadoneko/WioGotchi\n"
        "Game source revision: " + metadata["source_commit"] + "\n\n"
        "To relink: python3 relink_trial.py --toolchain /path/to/toolchain/bin\n"
        "Replace library .o files under objects/libraries, or replace objects in core.a\n"
        "with arm-none-eabi-ar r, to link against a modified library. Keep the same ABI.\n"
        "The linker script reserves 0x0000-0x3fff for the existing bootloader.\n"
        "The script writes output/Gopher.ino.{elf,bin}; it never flashes a device.\n"
        "No game saves, device identifiers, raw DOT ILLUST PNGs or standalone image\n"
        "headers are included. Game objects contain artwork as part of the game.\n"
    ).encode("utf-8")
    licenses = {"licenses/LGPL-2.1.txt": (DOCS / "LGPL-2.1.txt").read_bytes()}
    for name, data in sources.items():
        if Path(name).name.lower() in ("license", "license.txt", "license.md", "copying", "copying.lesser"):
            licenses["licenses/" + name] = data
    return archive_bytes(sources), licenses


def package(output):
    metadata = json.loads((DOCS / "firmware.json").read_text())
    binary = (ROOT / "firmware/Gopher.ino.bin").read_bytes()
    if len(binary) != metadata["binary_bytes"] or sha256(binary) != metadata["binary_sha256"]:
        raise ValueError("Firmware differs from the hardware-checked build; review firmware.json first")
    build = ROOT / "build/gopher"
    if (build / "Gopher.ino.bin").read_bytes() != binary:
        raise ValueError("Build objects do not match the distribution binary")
    uf2 = make_uf2(binary)
    materials, licenses = developer_materials(build, metadata)
    files = dict(licenses)
    for name in ("README.txt", "TEST-REPORT.txt", "THIRD-PARTY-NOTICES.txt"):
        files[name] = (DOCS / name).read_bytes()
    files["FONT-LICENSE.txt"] = (ROOT / "FONT-LICENSE.txt").read_bytes()
    files["GOPHER.UF2"] = uf2
    files["developer-materials.zip"] = materials
    metadata["uf2_sha256"] = sha256(uf2)
    files["firmware.json"] = (json.dumps(metadata, indent=2, ensure_ascii=False) + "\n").encode("utf-8")
    files["SHA256SUMS.txt"] = "".join(sha256(data) + "  " + name + "\n"
                                        for name, data in sorted(files.items())).encode("utf-8")
    content = archive_bytes({"WioGotchi-" + metadata["package"] + "/" + name: data
                             for name, data in files.items()})
    output.mkdir(parents=True, exist_ok=True)
    destination = output / ("WioGotchi-" + metadata["package"] + ".zip")
    destination.write_bytes(content)
    destination.with_suffix(".zip.sha256").write_text(sha256(content) + "  " + destination.name + "\n")
    print("Packaged", destination, "(" + str(len(content)) + " bytes)")
    print("Verified all UF2 payloads against hardware-checked firmware:", sha256(binary))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=ROOT / "dist")
    args = parser.parse_args()
    package(args.output.resolve())


if __name__ == "__main__":
    main()
