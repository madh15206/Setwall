"""Package only the named release files, with a SHA-256 list in the Windows ZIP."""
import argparse
from hashlib import sha256
import subprocess
from pathlib import Path
import struct
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

from build import ROOT, PROGRAMS, TARGETS

VERSION = "1.6.0"
COMMON = ["README.md", "Install.cmd", "Uninstall.cmd", "docs/TESTING.md",
          "docs/INSTRUCTIONS.md", "docs/DESIGN.md"]
SOURCES = COMMON + [
    "docs/DEVELOPMENT.md",  # Contains the final Windows ZIP hash. Keep outside that ZIP.
    ".gitattributes", ".gitignore", ".github/workflows/check.yml",
    "build.py", "package.py", "test.py", "src/setwall.cpp", "src/player.cpp",
    "src/policy.h", "src/layout.h", "src/desktop.h", "src/input_path.h", "src/shared.h",
    "src/conversion.h", "src/conversion_test.cpp",
    "src/coverage.h", "src/coverage_test.cpp", "src/visibility.h",
    "src/preview.h", "src/setwall.rc", "src/setwall.manifest", "src/conversion_test.py",
    "src/input_path_test.cpp", "src/layout_test.cpp", "src/policy_test.cpp",
]
BINARIES = [f"bin/{arch}/{name}.exe" for arch in TARGETS for name, _, _ in PROGRAMS]


def load(name):
    data = (ROOT / name).read_bytes()
    if name.endswith(".exe"):
        # Catch architecture swaps, wrong manifests and obviously incomplete builds.
        machine = {"x64": 0x8664, "arm64": 0xAA64}[Path(name).parts[1]]
        pe = struct.unpack_from("<I", data, 60)[0]
        if data[:2] != b"MZ" or data[pe:pe + 4] != b"PE\x00\x00" or \
           struct.unpack_from("<H", data, pe + 4)[0] != machine or \
           (f'version="{VERSION}.0"').encode() not in data:
            raise ValueError("Check the Windows build for " + name)
        return data
    data = data.replace(b"\r\n", b"\n")
    return data.replace(b"\n", b"\r\n") if name.endswith(".cmd") else data


def package(flavor, names):
    content = {name: load(name) for name in names}
    if flavor == "Windows":
        hashes = [f"{sha256(data).hexdigest()}  {name}\n" for name, data in sorted(content.items())]
        content["SHA256SUMS.txt"] = "".join(hashes).encode("ascii")
    dest = ROOT / "dist" / f"SetWall-v{VERSION}-{flavor}.zip"
    dest.parent.mkdir(exist_ok=True)
    with ZipFile(dest, "w") as bundle:
        for name, data in sorted(content.items()):
            record = ZipInfo("SetWall/" + name, date_time=(2026, 12, 22, 0, 0, 0))
            record.create_system = 3
            record.external_attr = (0o100755 if name.endswith(".exe") else 0o100644) << 16
            bundle.writestr(record, data, compress_type=ZIP_DEFLATED, compresslevel=9)
    print(sha256(dest.read_bytes()).hexdigest(), dest.name)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--require-signed", action="store_true",
                        help="Require SignTool to verify all SetWall executables before packaging")
    if parser.parse_args().require_signed:
        for name in BINARIES:
            subprocess.run(["signtool", "verify", "/pa", "/all", str(ROOT / name)], check=True)
    package("Windows", COMMON + BINARIES)
    package("Source", SOURCES)
