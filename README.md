# SetWall

Turn a local video into a silent, looping wallpaper behind your Windows desktop icons. SetWall runs from the command line on your primary display. When a browser, a game or several windows cover the desktop, it can unload the video player to free memory.

**[Download SetWall 1.5.0 for Windows](https://github.com/madh15206/Setwall/raw/refs/heads/main/downloads/SetWall-v1.5.0-Windows.zip)** · [Installation and commands](docs/INSTRUCTIONS.md) · [Design](docs/DESIGN.md) · [Testing](docs/TESTING.md)

## Get started

1. Extract the Windows ZIP. Keep the `bin` folder beside `Install.cmd`.
2. Run `Install.cmd` as your regular Windows user. Setup downloads FFmpeg if needed, adds SetWall to your user PATH and enables sign-in startup on first 1.5 setup. To opt out, run `Install.cmd /nostartup` from Command Prompt in the extracted folder.
3. Put a video in Downloads, open a **new Command Prompt** and substitute your filename below.

```bat
setwall "Night Sky.mp4"
```

Wait for the first conversion to finish, then minimize the terminal. You can close it and keep the wallpaper running.

| To do this | Run |
| --- | --- |
| Make a higher-quality copy from the original | `setwall hq "Night Sky.mp4"` |
| See whether the player is running or in standby | `setwall status` |
| End playback and exit the monitor | `setwall stop` |
| Start the saved wallpaper again | `setwall resume` |
| Disable launch at the next sign-in | `setwall startup off` |

## What to expect

- **Playback** uses Windows Media Foundation. Cached videos are H.264, capped at 1920 × 1080 and 24 fps. Import leaves your original video untouched.
- **Standby** checks the combined area covered by windows. A small Task Manager in front of a maximized browser can stay open without restarting playback. When an unloaded wallpaper returns, its loop starts over.
- **Compatibility** targets Windows 10 and 11 on x64 and ARM64 with standard Explorer and media components. The binaries are unsigned. Shell integration depends on an undocumented Explorer layout. See [known limitations](docs/DESIGN.md#limits-and-failure-modes) and [Windows test coverage](docs/TESTING.md).
- **Privacy** stays local during playback. SetWall checks window geometry without taking screenshots. No wallpapers or FFmpeg binaries are bundled.

## Build from source

The Windows ZIP above contains the executables. A source checkout needs Python 3.9+ and Zig 0.14.1. With Zig on PATH or `ziglang==0.14.1` installed in your Python environment, run these commands from the repository root.

```sh
python build.py
python package.py
```

The build writes native executables to `bin/x64` and `bin/arm64`. Packaging creates the source and Windows ZIPs under `dist`. See [build and verification instructions](docs/DEVELOPMENT.md) for tests and packaging details.
