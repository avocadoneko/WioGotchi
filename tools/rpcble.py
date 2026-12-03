"""Apply the checked-in fixes to the pinned rpcBLE sources before compilation."""
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
LIBRARY = ROOT / ".arduino/libraries/Seeed_Arduino_rpcBLE-1.0.0"
PATCH = ROOT / "tools/patches/rpcble-1.0.0.patch"


def prepare():
    command = ["patch", "--silent", "-l", "-p1", "-i", str(PATCH)]
    pending = subprocess.run(command + ["--dry-run", "--forward"], cwd=LIBRARY,
                             capture_output=True)
    if pending.returncode == 0:
        subprocess.run(command + ["--forward"], cwd=LIBRARY, check=True)
        return
    applied = subprocess.run(command + ["--dry-run", "--reverse"], cwd=LIBRARY,
                             capture_output=True)
    if applied.returncode:
        raise RuntimeError("rpcBLE sources differ from the pinned version and its local fixes")


if __name__ == "__main__":
    prepare()
