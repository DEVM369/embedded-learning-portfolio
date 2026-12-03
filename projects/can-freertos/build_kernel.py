"""Build the Cortex-M3 port and heap for the RTOS environment only."""
from pathlib import Path
import subprocess

Import("env")

project = Path(env.subst("$PROJECT_DIR"))
kernel = project / ".deps" / "FreeRTOS-Kernel"
release = "def7d2df2b0506d3d249334974f51e427c17a41c"  # V10.5.1
if not (kernel / "tasks.c").is_file():
    raise RuntimeError("Clone FreeRTOS-Kernel V10.5.1 into .deps/FreeRTOS-Kernel (see README).")

head = subprocess.check_output(["git", "-C", str(kernel), "rev-parse", "HEAD"], text=True).strip()
if head != release:
    raise RuntimeError("Expected the FreeRTOS-Kernel V10.5.1 checkout.")

port = kernel / "portable" / "GCC" / "ARM_CM3"
env.Append(CPPPATH=[str(project / "include"), str(kernel / "include"), str(port)])
env.BuildSources(
    "$BUILD_DIR/kernel",
    str(kernel),
    src_filter=[
        "+<tasks.c>", "+<queue.c>", "+<list.c>",
        "+<portable/GCC/ARM_CM3/port.c>", "+<portable/MemMang/heap_4.c>",
    ],
)
