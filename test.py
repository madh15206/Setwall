"""Portable regression suite. Native Windows CLI smoke tests are optional."""
import argparse
from pathlib import Path
import subprocess
import sys
import tempfile
from build import ROOT, SRC, TARGETS


def run(args, **kw):
    subprocess.run(args, cwd=ROOT, check=True, **kw)


def portable():
    with tempfile.TemporaryDirectory() as tmp:
        for test in sorted(SRC.glob("*_test.cpp")):
            target = Path(tmp) / (test.stem + ".exe")
            run(["g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", str(test), "-o", str(target)])
            run([str(target)])
    run([sys.executable, str(SRC / "conversion_test.py")])


def windows(arch):
    if sys.platform != "win32":
        raise SystemExit("Native smoke tests require Windows.")
    folder = ROOT / "bin" / arch
    command = str(folder / "setwall.exe")
    for arg, expected in [("version", "SetWall 1.6.0 " + ("ARM64" if arch == "arm64" else "x64")),
                          ("help", "High quality by default"),
                          ("help", "setwall benchmark idle"), ("help", "setwall doctor"),
                          ("help", "setwall startup on|off|status")]:
        result = subprocess.check_output([command, arg], text=True, timeout=15)
        if expected not in result:
            raise RuntimeError(f"Unexpected {arg} output {result!r}")
    # No WTS session or interactive Explorer is required for this check.
    # The uninstalled build normally has no tools/ffmpeg.exe beside it.
    check = subprocess.run([command, "doctor"], capture_output=True, text=True, timeout=20)
    print(check.stdout)
    if check.returncode not in (0, 1) or "Windows build" not in check.stdout or "ffprobe.exe" not in check.stdout:
        raise RuntimeError("Diagnostics failed to run")
    status = subprocess.run([command, "startup", "status"], capture_output=True, text=True, timeout=15)
    if status.returncode not in (0, 1) or not any(s in status.stdout for s in (
            "Start at sign-in:", "startup entry points to a different command")):
        raise RuntimeError("Startup registration query failed")
    print("PASS native command loading, registration query and diagnostics")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--windows", choices=TARGETS, help="Run only the built Windows CLI checks")
    args = parser.parse_args()
    if args.windows:
        windows(args.windows)
    else:
        portable()
