# SetWall instructions

[Overview](../README.md) · [Design](DESIGN.md) · [Build and package](DEVELOPMENT.md) · [Testing](TESTING.md)

## Before you install

Use a 64-bit Windows 10 or 11 PC with Explorer, Windows PowerShell, Media Foundation and an H.264 decoder. The installer selects x64 or ARM64 automatically. N editions may need the matching [Microsoft Media Feature Pack](https://support.microsoft.com/en-us/windows/experience/platform-variants/media-feature-pack-list-for-windows-n-editions).

The executable files are unsigned. Follow your device's software policy. SetWall needs no administrator rights.

## Install or update

1. Download the [Windows ZIP](https://github.com/madh15206/Setwall/raw/refs/heads/main/downloads/SetWall-v1.5.0-Windows.zip). If you downloaded the whole repository, extract the Windows ZIP in `downloads` too. The installer in a source checkout requires a build first.
2. Extract the entire Windows ZIP into a new folder. Keep the `bin` directory and both command scripts together. Leave any existing installation in place.
3. Run `Install.cmd`. To install with sign-in startup disabled, open Command Prompt in this folder and run `Install.cmd /nostartup`.
4. Open a new Command Prompt from Start. Run the checks below.

```bat
setwall version
setwall doctor
setwall startup status
```

Expect version 1.5.0 and the detected architecture. An inactive wallpaper layer can be normal before first playback. The doctor checks for files and Explorer windows. You still need to play a video to test the decoder and graphics driver.

**Upgrading** stops the old processes and keeps your selection, cache and installed FFmpeg. Run `setwall resume` to start the saved wallpaper now.

**Offline installation** works with a trusted, static Windows build of `ffmpeg.exe` for your processor that includes the `libx264` encoder. Place it next to `Install.cmd` before running setup. Setup checks encoder availability. You are responsible for verifying the local executable's origin.

## Pick a video

Use a local MP4, M4V, MOV, WebM or MKV. Keep the full path under 260 characters. Use quotes for names with spaces.

```bat
setwall forest.mp4
setwall hq "Night Sky.mp4"
setwall .\forest.mp4
setwall "D:\Wallpapers\Clouds.mp4"
```

A filename alone searches Windows Downloads first, then the current folder. The third command forces the file in the current folder. You can also drag a file into Command Prompt after typing `setwall `.

| Mode | Best use | Conversion |
| --- | --- | --- |
| Standard | Try a wallpaper quickly | H.264, CRF 19, veryfast preset |
| HQ | Keep more fine detail when downscaling | Lanczos scaling, CRF 15, slow preset |

HQ can take longer and use more disk space. Select the original file with `hq` to create that copy. `resume` simply loads the previous selection. The modes have separate caches.

Both modes remove audio and limit the result to 1920 × 1080 at 24 fps. Lower constant frame rates and smaller dimensions are preserved where possible. Variable frame rates are normalized. Dimensions are rounded to even pixels. Playback fills the primary display by cropping around the center. For predictable results, use square-pixel SDR video with the same aspect ratio as your display.

## Control playback and sign-in

| Command | Result |
| --- | --- |
| `setwall pause` | Unloads the player and shows the normal Windows background. The monitor stays active. |
| `setwall resume` | Starts or reloads the last saved wallpaper. |
| `setwall stop` | Exits both processes. Keeps the cache and sign-in preference. |
| `setwall startup on` | Registers the last selection to play when you sign in. |
| `setwall startup off` | Removes the sign-in entry. Current playback continues. |
| `setwall startup status` | Checks the current user's registration. |
| `setwall status` | Reports state, process IDs, memory, CPU and available wake timing. |
| `setwall help` | Lists commands. |
| `setwall version` | Reports version and processor architecture. |
| `setwall doctor` | Checks the desktop layout, local dependencies and startup entry. |

First setup of 1.5 enables sign-in startup by default, including upgrades from older versions that lacked a separate opt-out record. Later installations keep your choice. Downloading or extracting the ZIP changes no Windows settings. A sign-in without a saved wallpaper leaves no monitor running. A Windows Startup Apps setting or device policy can prevent a registered entry from running.

## Check standby and performance

1. Maximize a browser on your primary screen. Open a small Command Prompt over it.
2. Wait two seconds, then run `setwall status`. Look for **Standby**, a monitor PID and no video PID. Switching to a small Task Manager over that browser should keep the player unloaded.
3. Minimize the browser so the desktop is visible. Check for motion. After a full unload, playback restarts from the beginning.

| Command | During the test |
| --- | --- |
| `setwall benchmark` | Minimize Command Prompt and keep the desktop visible for 40 seconds. |
| `setwall benchmark idle` | Within eight seconds, cover the desktop or switch to a fullscreen game. Stay there for 40 seconds. |

The benchmarks sample about 30 seconds after an eight-second delay. Keep the state steady. CPU below 0.8% on average and RAM below 30 MB in standby are design goals. SetWall has no hard CPU or RAM limit. A short CPU peak can exceed the average. See [what the measurements include](TESTING.md#measurements).

## Troubleshooting

| Symptom | What to check |
| --- | --- |
| Command missing | Open a fresh Command Prompt. Try `"%LOCALAPPDATA%\SetWall\bin\setwall.exe" version`. Use `where setwall` to check for an older copy. |
| Installer reports missing executables | Extract the Windows ZIP completely. If you chose the source download, [build it first](DEVELOPMENT.md). |
| FFmpeg setup failed | Check free space and network access. Retry the verified download or follow the offline instructions above. |
| Wallpaper stays still | Expose part of the desktop. Run `setwall status` and `setwall doctor` in a small terminal. After Explorer finishes loading, try `setwall resume`. |
| Player stays loaded while browsing | Check for a visible gap, transparent window or missing preview. Check the standby state again with a maximized browser. |
| Startup says on but nothing plays | Check Windows Startup Apps. Run `setwall resume`. If the cached file is missing, select the original video again. |
| Benchmark cancels | Keep the same desktop visibility and foreground app for the entire sample. |

If you report a problem, include the Windows build, SetWall version, display layout and steps to reproduce it. Remove personal paths from status and benchmark output before sharing.

## Cache and removal

Converted MP4s and first-frame BMPs remain in `%LOCALAPPDATA%\SetWall\Cache`. They can accumulate. Run `setwall stop` before removing unwanted pairs. If you remove your current copy, select the original video again.

To remove SetWall, run `%LOCALAPPDATA%\SetWall\Uninstall.cmd` and confirm. It removes the program, its FFmpeg copy, recognized cache files, user PATH entry and sign-in setting. Your original videos and Windows background stay in place.
