# SetWall

**Turn any supported video into a live wallpaper on your Windows desktop.**

SetWall plays your own videos silently behind your desktop icons and automatically puts the video player into standby when other windows cover your desktop. It is a lightweight, command-line app — no separate graphical interface is needed.

[![Download SetWall for Windows](https://img.shields.io/badge/Download_SetWall-1.5.0_for_Windows-0078D4?style=for-the-badge)](https://github.com/madh15206/Setwall/raw/refs/heads/main/downloads/SetWall-v1.5.0-Windows.zip)

**[Download the Windows ZIP](https://github.com/madh15206/Setwall/raw/refs/heads/main/downloads/SetWall-v1.5.0-Windows.zip)** · [Full user guide](docs/INSTRUCTIONS.md)

Windows 10 / 11 · Intel, AMD and ARM64 · No administrator rights required

> Download the Windows ZIP above, not GitHub's **Code → Download ZIP**, which contains source code rather than a ready-to-install application. The installer selects the correct architecture automatically.

## Install in 3 steps

1. Download and extract the entire ZIP. Open the extracted `SetWall` folder.
2. Double-click **Install.cmd** and wait for setup to finish. Keep the `bin` folder beside the installer. Internet access is needed on first setup to download FFmpeg.
3. Open a **new Command Prompt**, put a video named `wallpaper.mp4` in your Downloads folder, and run:

```bat
setwall wallpaper.mp4
```

Use the name of your own video instead. Wait for conversion to finish. You can then minimize or close Command Prompt.

SetWall enables launch at sign-in by default on first 1.5 setup. To opt out, use `Install.cmd /nostartup` instead of double-clicking it, or run `setwall startup off` after installation.

The executables are unsigned. Follow your device's security policy; do not disable Windows security protections to install them.

## What you can do

- Use your own MP4, M4V, MOV, WebM or MKV videos.
- Play a silent loop behind your desktop icons on the primary display.
- Automatically unload the video player when the desktop is covered, and resume when it becomes visible again.
- Choose standard or higher-quality conversion without altering your original videos.
- Restore the last selected wallpaper when signing in.

## Useful commands

| Action | Command |
| --- | --- |
| Set a video as wallpaper | `setwall "My Video.mp4"` |
| Higher-quality conversion | `setwall hq "My Video.mp4"` |
| Pause the wallpaper | `setwall pause` |
| Resume the wallpaper | `setwall resume` |
| Stop SetWall | `setwall stop` |
| Disable launch at sign-in | `setwall startup off` |
| Check playback status | `setwall status` |
| See all commands | `setwall help` |

To select a video elsewhere, give its full path in quotes, or drag it into Command Prompt after typing `setwall `.

## Help and compatibility

- SetWall targets 64-bit Windows 10 and 11 with standard Explorer and media components. Windows N editions may require the Media Feature Pack.
- Wallpaper conversion is limited to 1080p at 24 fps. Playback on the primary display may crop the video to fit the screen.
- Playback and cached media stay local. SetWall checks window geometry, not screenshots.
- Windows interactive compatibility tests are still pending; see the [test checklist](docs/TESTING.md).

For installation problems, offline setup or updating, see the [user guide](docs/INSTRUCTIONS.md). To uninstall, open `%LOCALAPPDATA%\SetWall` and run `Uninstall.cmd`. Original videos are not deleted.

[Report a problem or request a feature](https://github.com/madh15206/Setwall/issues).

## For developers

The ready-to-install download above is for regular users. You do not need Python or Zig to use it.

- [Build from source and verify downloads](docs/DEVELOPMENT.md)
- [Architecture and design](docs/DESIGN.md)
- [Testing and performance checks](docs/TESTING.md)

Source code is in `src/`. Build with Python 3.9+ and Zig 0.14.1:

```sh
python build.py
python package.py
```
