# SetWall instructions

[Overview](../README.md) · [Design](DESIGN.md) · [Build and package](https://github.com/madh15206/Setwall/blob/main/docs/DEVELOPMENT.md) · [Testing](TESTING.md)

## Before you install

Use a 64-bit Windows 10 or 11 PC with Explorer, Windows PowerShell, Media Foundation and an H.264 decoder. The installer selects x64 or ARM64 automatically. N editions may need the matching [Microsoft Media Feature Pack](https://support.microsoft.com/en-us/windows/experience/platform-variants/media-feature-pack-list-for-windows-n-editions).

SetWall needs no administrator rights. Use the package linked from this repository and follow your device’s software policy.

## Windows security warnings

The distributed scripts and executables are unsigned. An **Open File – Security Warning** saying the publisher could not be verified means Windows has no verified publisher for that file. This wording alone cannot tell you whether the file is safe. Cancel if you are unsure. The [download checksum](https://github.com/madh15206/Setwall/blob/main/docs/DEVELOPMENT.md#distribute-a-build) helps check whether a ZIP matches the published file.

If Defender reports a named threat, keep it blocked. Open **Windows Security → Virus & threat protection → Protection history** and note the detection name, affected filename and SetWall version. Remove personal paths before reporting it. Keep SmartScreen and Defender enabled. [Microsoft Protection History](https://support.microsoft.com/en-us/windows/security/windows-security/protection-history-in-the-windows-security-app)

## Install or update

1. [Download the ready-to-install Windows ZIP](https://github.com/madh15206/Setwall/raw/refs/heads/main/downloads/SetWall-v1.6.0-Windows.zip). GitHub’s **Code → Download ZIP** requires a separate build.
2. Extract the entire Windows ZIP into a new folder. Keep the `bin` directory and both command scripts together. Leave any existing installation in place.
3. Run `Install.cmd`. To install with sign-in startup disabled, open Command Prompt in this folder and run `Install.cmd /nostartup`.
4. Open a new Command Prompt from Start. Run the checks below.

```bat
setwall version
setwall doctor
setwall startup status
```

Expect version 1.6.0 and the detected architecture. An inactive wallpaper layer can be normal before first playback. The doctor checks for files and Explorer windows. You still need to play a video to test the decoder and graphics driver.

**Upgrading** stops the old processes and keeps your selection, cache and saved sign-in preference. Setup downloads a verified pair of FFmpeg tools if either is missing. This includes upgrades from 1.5. Run `setwall resume` to play your previous copy as it was. To get the new high-quality conversion, select the original file again.

**Offline setup** requires trusted static Windows copies of `ffmpeg.exe` with libx264 and `ffprobe.exe` from the same build for your processor. Verify their source, place both beside `Install.cmd` and run `Install.cmd /offline`. Add `/nostartup` to opt out of automatic launch. Setup only uses tools from the extracted folder when you explicitly choose offline mode.

## Pick a video

Use a local MP4, M4V, MOV, WebM or MKV with a full path shorter than 260 characters. Quote names with spaces.

```bat
setwall forest.mp4
setwall "Night Sky.mp4"
setwall .\forest.mp4
setwall "D:\Wallpapers\Clouds.mp4"
```

A filename alone searches Downloads first, then the current folder. The third command uses the current folder explicitly.

### Choose frame rate and resolution

SetWall reads the video before conversion. A 3840 × 2160 file at 60 fps offers these choices in order.

```text
Frame rate   [1] 24 fps  [2] 30 fps  [3] 60 fps
Resolution   [1] 720p    [2] 1080p   [3] 1440p   [4] 2160p
```

Press one number per prompt. For 1440p at 60 fps, press **3**, then **3**. You can cancel a prompt with **Q** or **Esc**. SetWall keeps your previous selection if you cancel or conversion fails.

- A 1080p 24 fps file skips the frame rate question and offers 720p or 1080p. A 720p 24 fps file needs no input.
- A source below 24 fps keeps its rate. Rates like 23.976, 29.97 and 59.94 are kept when selecting the matching tier. Variable-rate sources use the reported average when available and convert to a constant rate.
- A resolution is a maximum bounding box. SetWall uses the source orientation, keeps the aspect ratio and rounds to even dimensions. Videos smaller than the first option stay at their source size within the overall limit. Use square-pixel SDR video for predictable results. The player crops around the center to fill the primary screen.
- Every import uses the former high-quality profile. The old `setwall hq` spelling still works as an alias. Each combination gets its own cached copy. Repeated imports with the same source and settings skip encoding. Resume and sign-in never ask questions.

### Performance

Start with **1080p at 24 fps** to match the old playback limit, or choose 720p at 24 fps for a lighter workload. The high-quality encoder runs once per selection and can temporarily use considerable CPU and RAM. A higher playback setting increases the number of pixels the decoder handles. The following figures assume 16:9 video.

| Output | Pixels per second relative to 1080p at 24 fps |
| --- | ---: |
| 720p at 24 fps | 0.44× |
| 1080p at 24 fps | 1.00× |
| 1080p at 30 fps | 1.25× |
| 1080p at 60 fps | 2.50× |
| 1440p at 60 fps | 4.44× |
| 2160p at 60 fps | 10.00× |

These ratios measure pixel throughput. Actual CPU and memory usage depend on decoding hardware, drivers and video content. Run `setwall benchmark` after each import with the same desktop visible. Compare the reported playback profile, average CPU and combined working set. Try a lower option if the decoder struggles. The standby image always fits within 1920 × 1080.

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

First setup enables sign-in startup by default, including upgrades from older versions that lacked a separate opt-out record. Later installations keep your choice. Downloading or extracting the ZIP changes no Windows settings. A sign-in without a saved wallpaper leaves no monitor running. A Windows Startup Apps setting or device policy can prevent a registered entry from running.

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
| Installer reports missing executables | Extract the Windows ZIP completely. If you chose the source download, [build it first](https://github.com/madh15206/Setwall/blob/main/docs/DEVELOPMENT.md). |
| FFmpeg or FFprobe setup failed | Check free space and network access. Retry the verified download or follow the offline instructions above. |
| Cannot read size or frame rate | Check that the video opens and that `setwall doctor` finds FFprobe. Run setup again if a tool is missing. |
| Wallpaper stays still | Expose part of the desktop. Run `setwall status` and `setwall doctor` in a small terminal. After Explorer finishes loading, try `setwall resume`. |
| Player stays loaded while browsing | Check for a visible gap, transparent window or missing preview. Check the standby state again with a maximized browser. |
| Startup says on but nothing plays | Check Windows Startup Apps. Run `setwall resume`. If the cached file is missing, select the original video again. |
| Benchmark cancels | Keep the same desktop visibility and foreground app for the entire sample. |

If you report a problem, include the Windows build, SetWall version, display layout and steps to reproduce it. Remove personal paths from status and benchmark output before sharing.

## Cache and removal

Converted MP4s and first-frame BMPs remain in `%LOCALAPPDATA%\SetWall\Cache`. They can accumulate. Run `setwall stop` before removing unwanted pairs. If you remove your current copy, select the original video again.

To remove SetWall, run `%LOCALAPPDATA%\SetWall\Uninstall.cmd` and confirm. It removes the program, its FFmpeg tools, recognized cache files, user PATH entry and sign-in setting. Your original videos and Windows background stay in place.
