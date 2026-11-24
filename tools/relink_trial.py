"""Relink the trial with replacement library objects. Never uploads."""
import argparse
from pathlib import Path
import subprocess


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--toolchain", required=True, type=Path,
                        help="Directory containing arm-none-eabi-g++ and objcopy (GCC 7-2017q4)")
    args = parser.parse_args()
    root = Path(__file__).resolve().parent
    output = root / "output"
    output.mkdir(exist_ok=True)
    objects = sorted((root / "objects").rglob("*.o"))
    if not objects:
        parser.error("Missing objects directory")
    variant = root / "sdk/variants/wio_terminal"
    command = [args.toolchain / "arm-none-eabi-g++", "-Os", "-mcpu=cortex-m4", "-mthumb",
               "-mfloat-abi=hard", "-mfpu=fpv4-sp-d16", "-Wl,--gc-sections",
               "-Wl,--unresolved-symbols=report-all", "-u", "_printf_float", "-u", "_scanf_float",
               "-Wl,--wrap,_write", "-u", "__wrap__write", "--specs=nano.specs", "--specs=nosys.specs",
               "-T", variant / "linker_scripts/gcc/flash_with_bootloader.ld",
               "-o", output / "Gopher.ino.elf"]
    command += objects
    command += ["-Wl,--start-group", root / "libarm_cortexM4lf_math.a", "-lm",
                root / "core.a", "-Wl,--end-group"]
    subprocess.run([str(item) for item in command], cwd=root, check=True)
    subprocess.run([str(args.toolchain / "arm-none-eabi-objcopy"), "-O", "binary",
                    str(output / "Gopher.ino.elf"), str(output / "Gopher.ino.bin")], check=True)
    print("Linked", output / "Gopher.ino.bin")


if __name__ == "__main__":
    main()
