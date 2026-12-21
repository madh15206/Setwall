"""Build native Windows desktop binaries with Zig 0.14.1."""
import argparse
from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parent
SRC = ROOT / "src"
ZIG = ["zig"] if shutil.which("zig") else [sys.executable, "-m", "ziglang"]
TARGETS = {"x64": "x86_64-windows-gnu", "arm64": "aarch64-windows-gnu"}
PROGRAMS = (
    ("setwall", "setwall.cpp", ["user32", "advapi32", "wtsapi32", "psapi", "gdi32", "dwmapi"]),
    ("setwall-video", "player.cpp", ["user32", "ole32", "oleaut32", "shlwapi", "mfplat"]),
)


def build(arch):
    out = ROOT / "bin" / arch
    out.mkdir(parents=True, exist_ok=True)
    resource = str(out / "setwall.res")
    subprocess.run([*ZIG, "rc", "/fo", resource, "setwall.rc"], cwd=SRC, check=True)
    for name, source, libs in PROGRAMS:
        print("Building", arch, name, flush=True)
        cmd = [*ZIG, "cc", "-target", TARGETS[arch], "-std=c++17", "-municode",
               "-fno-exceptions", "-fno-rtti", "-Os", "-s", "-Wall", "-Wextra",
               "-Wno-missing-field-initializers", source, resource,
               "-o", str(out / (name + ".exe"))] + ["-l" + lib for lib in libs]
        subprocess.run(cmd, cwd=SRC, check=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--arch", choices=["all", *TARGETS], default="all")
    arch = parser.parse_args().arch
    for target in TARGETS if arch == "all" else [arch]:
        build(target)
