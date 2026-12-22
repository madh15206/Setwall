# SetWall

**Turn a local video into a live wallpaper on Windows.**

SetWall plays silent loops behind your desktop icons. When other windows cover the desktop, it can unload the video player to free memory.

[![Download SetWall for Windows](https://img.shields.io/badge/Download_SetWall-1.6.0_for_Windows-0078D4?style=for-the-badge)](https://github.com/madh15206/Setwall/raw/refs/heads/main/downloads/SetWall-v1.6.0-Windows.zip)

**[Download the Windows ZIP](https://github.com/madh15206/Setwall/raw/refs/heads/main/downloads/SetWall-v1.6.0-Windows.zip)** · [Full user guide](docs/INSTRUCTIONS.md)

Windows 10 / 11 · Intel, AMD and ARM64 · No administrator rights required

> The Windows ZIP includes the installer for both architectures. GitHub’s **Code → Download ZIP** is for building from source.

## Install in 3 steps

1. Download and extract the entire ZIP. Open the extracted `SetWall` folder.
2. Double-click **Install.cmd** and wait for setup to finish. Keep the `bin` folder beside the installer. Setup downloads FFmpeg and FFprobe on first install and when upgrading from 1.5.
3. Open a **new Command Prompt**, put a video named `wallpaper.mp4` in your Downloads folder, and run the following command.

```bat
setwall wallpaper.mp4
```

Use your own filename. **High quality is automatic.** Press a number for the frame rate, then another for the resolution. There’s no need to press Enter.

A 4K video at 60 fps gives you all the options below.

```text
Frame rate   [1] 24 fps  [2] 30 fps  [3] 60 fps
Resolution   [1] 720p    [2] 1080p   [3] 1440p   [4] 2160p
```

For a lighter setting, choose **1** then **2** for 1080p at 24 fps. SetWall hides options above your source and automatically selects a single available choice. With a 1080p 24 fps video, you only choose between 720p and 1080p. Press **Q** at a prompt to cancel.

Wait for conversion to finish. You can then close Command Prompt. Selecting the same file and settings again reuses the converted copy.

SetWall enables launch at sign-in by default on first setup. To opt out, use `Install.cmd /nostartup` instead of double-clicking it, or run `setwall startup off` after installation.

**Windows warnings** — This build is unsigned. See [how to check a warning](docs/INSTRUCTIONS.md#windows-security-warnings). Keep Windows protection enabled.

## What you can do

- Use your own MP4, M4V, MOV, WebM or MKV videos.
- Play a silent loop behind your desktop icons on the primary display.
- Automatically unload the video player when the desktop is covered, and resume when it becomes visible again.
- Change the frame rate and resolution without altering your original video.
- Restore the last selected wallpaper when signing in.

## Useful commands

| Action | Command |
| --- | --- |
| Set a video as wallpaper | `setwall "My Video.mp4"` |
| Compare playback cost across settings | `setwall benchmark` |
| Pause the wallpaper | `setwall pause` |
| Resume the wallpaper | `setwall resume` |
| Stop SetWall | `setwall stop` |
| Disable launch at sign-in | `setwall startup off` |
| Check playback status | `setwall status` |
| See all commands | `setwall help` |

To select a video elsewhere, give its full path in quotes, or drag it into Command Prompt after typing `setwall `.

## Help and compatibility

- SetWall targets 64-bit Windows 10 and 11 with standard Explorer and media components. Windows N editions may require the Media Feature Pack.
- Higher resolutions and frame rates can increase CPU use, GPU use, memory and disk space. 4K60 needs a capable H.264 decoder. Playback can crop the video to fill your display.
- Playback and cached media stay local. SetWall checks window geometry, not screenshots.
- For Windows compatibility and performance checks, see the [test checklist](docs/TESTING.md).

For installation problems, offline setup or updating, see the [user guide](docs/INSTRUCTIONS.md). To uninstall, open `%LOCALAPPDATA%\SetWall` and run `Uninstall.cmd`. Original videos are not deleted.

[Report a problem or request a feature](https://github.com/madh15206/Setwall/issues).

## For developers

The ready-to-install download above is for regular users. You do not need Python or Zig to use it.

- [Build from source and verify downloads](https://github.com/madh15206/Setwall/blob/main/docs/DEVELOPMENT.md)
- [Architecture and design](docs/DESIGN.md)
- [Testing and performance checks](docs/TESTING.md)

Source code is in `src/`. Build with Python 3.9+ and Zig 0.14.1.

```sh
python build.py
python package.py
```
