"""Build the desktop replay or the flashable STM32F405 ELF."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess

BASE = Path(__file__).resolve().parent
BUILD = BASE / "build"
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("target", choices=("host", "board"))
args = parser.parse_args()
BUILD.mkdir(exist_ok=True)
warnings = ["-Wall", "-Wextra", "-Werror"]

if args.target == "host":
    cc = os.environ.get("CC") or shutil.which("gcc") or shutil.which("clang")
    if not cc:
        parser.exit(2, "Install GCC or Clang, or set CC to its executable.\n")
    output = BUILD / ("meter.exe" if os.name == "nt" else "meter")
    subprocess.run([cc, "-std=c11", "-O2", *warnings, "meter.c", "host.c", "-o", output],
                   cwd=BASE, check=True)
else:
    cc = os.environ.get("ARM_CC") or shutil.which("arm-none-eabi-gcc") or shutil.which("clang")
    if not cc:
        parser.exit(2, "Install Arm GNU Toolchain, or set ARM_CC and LD_LLD for Clang/LLD.\n")
    llvm = "clang" in Path(cc).name.lower()
    target = (["--target=arm-none-eabi"] if llvm else []) + ["-mcpu=cortex-m4", "-mthumb"]
    objects = []
    for source in ("meter.c", "board/main.c", "board/platform.c", "board/display.c", "board/start.S"):
        obj = BUILD / (Path(source).stem + ".o")
        c_flags = ["-std=c11", "-Os", "-ffreestanding", "-fno-builtin",
                   "-ffunction-sections", "-fdata-sections", *warnings] if source.endswith(".c") else []
        subprocess.run([cc, *target, *c_flags, "-c", source, "-o", obj], cwd=BASE, check=True)
        objects.append(obj)
    output = BUILD / "bike.elf"
    if llvm:
        linker = os.environ.get("LD_LLD") or shutil.which("ld.lld")
        if not linker:
            parser.exit(2, "Install ld.lld or set LD_LLD to the executable.\n")
        prefix = [linker] + (["-flavor", "gnu"] if Path(linker).stem == "lld" else [])
        link_flags = ["--gc-sections", "-T", "board/f405.ld"]
    else:
        prefix = [cc, *target, "-nostdlib"]
        link_flags = ["-Wl,--gc-sections", "-T", "board/f405.ld"]
    subprocess.run([*prefix, *link_flags, *objects, "-o", output], cwd=BASE, check=True)
print(output)
