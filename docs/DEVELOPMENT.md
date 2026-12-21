# Building and verifying SetWall

[Overview](../README.md) · [Instructions](INSTRUCTIONS.md) · [Design](DESIGN.md) · [Test checklist](TESTING.md)

## Build

Use Python 3.9+ and Zig 0.14.1 on PATH. As an alternative, install the pinned Zig Python package in an isolated environment. The scripts prefer a `zig` executable on PATH, then fall back to `python -m ziglang`.

From the repository root, run the following in Windows Command Prompt if you need the packaged compiler.

```bat
python -m venv .venv
.venv\Scripts\python -m pip install ziglang==0.14.1
.venv\Scripts\python build.py
.venv\Scripts\python package.py
```

On Linux, use `python3 -m venv .venv` and `.venv/bin/python` in the remaining steps. Both hosts can cross-compile the x64 and ARM64 targets. The runtime is native C++17. Python and Zig are development dependencies only.

| Command with the build environment active | Result |
| --- | --- |
| `python build.py --arch x64` | Build for Intel and AMD x64 |
| `python build.py --arch arm64` | Build for Windows on Arm |
| `python build.py` | Build both architectures |
| `python package.py` | Create the two distribution ZIPs from both builds |

`build.py` embeds `src/setwall.manifest` and the version resource in each executable. `package.py` checks the machine type and manifest version. Always rebuild both architectures before packaging to avoid stale binaries.

## Verify a change

1. On Linux, install g++, FFmpeg with libx264, and ffprobe. Run `python3 test.py`. The tests generate short videos in a temporary folder.
2. Run `python build.py` followed by `python package.py`. Check the hashes printed by the packaging script.
3. On Windows, run `python test.py --windows x64` or `python test.py --windows arm64` for the matching architecture. The smoke tests check the command line without changing startup settings.
4. Follow the [interactive checklist](TESTING.md#interactive-windows-checklist) for changes that affect Explorer, playback or sign-in. A passing command-line test cannot verify that the video appears behind the icons.

## Distribute a build

The Windows package includes both architectures, the two setup scripts, documentation and `SHA256SUMS.txt`. The source package uses an explicit file list and excludes compiled executables. Add new source files and documents to the appropriate list in `package.py` before packaging.

The public Windows download is a single ZIP. Optional integrity verification: run the following in PowerShell from the repository root (or adjust the path to your downloaded ZIP).

```powershell
Get-FileHash .\downloads\SetWall-v1.5.0-Windows.zip -Algorithm SHA256
```

Expected SHA-256 for the published `SetWall-v1.5.0-Windows.zip`:

```text
5ee50720521fc0c6a89b0b26c6327fe15aefe94a424aba3925d305f17a293103
```

For a new version, update the version in `src/shared.h`, `src/setwall.rc`, `src/setwall.manifest`, `Install.cmd`, `package.py`, `test.py` and the docs. Rebuild, check the ZIP contents and update the download, this checksum and the download links in the README and user guide together. Keep personal videos, FFmpeg, credentials, local caches and test output outside the repository.

Setup obtains FFmpeg separately from [Gyan](https://www.gyan.dev/ffmpeg/builds/) on x64 or [FFmpeg-Builds](https://github.com/FFmpeg-Builds/FFmpeg-Builds/releases/tag/latest) on ARM64. The installer checks downloaded archives against the provider's SHA-256 list. Local offline copies are supplied by the person installing SetWall. No FFmpeg binary is distributed in these packages.
