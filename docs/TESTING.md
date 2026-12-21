# Testing SetWall 1.5.0

[Overview](../README.md) · [User guide](INSTRUCTIONS.md) · [Design](DESIGN.md) · [Development](DEVELOPMENT.md)

## Automated checks

Run these from the repository root.

| Check | Command | Requirements |
| --- | --- | --- |
| Input paths, Explorer layout, window coverage, standby policy and media conversion | `python test.py` | Linux, g++ with C++17, FFmpeg with libx264 and ffprobe |
| Compile x64 and ARM64 | `python build.py` | Python 3.9+ and Zig 0.14.1 |
| Create both ZIPs and check binary architecture and manifest version | `python package.py` | Both builds in `bin` |
| Load the x64 command | `python test.py --windows x64` | Windows x64 and compiled programs |
| Load the ARM64 command | `python test.py --windows arm64` | Windows ARM64 and compiled programs |

The optional GitHub Actions workflow **Check SetWall** runs manually. It builds both architectures, runs the portable tests and checks the CLI on Windows runners. It keeps temporary binaries for one day and does not publish releases. The CLI checks do not install SetWall, start a wallpaper or require a signed-in Explorer desktop.

For this package the Linux tests passed, including 120,000 coverage checks against a grid model, 64 window-flag combinations, 64 Explorer layout inputs, six media cases in each conversion mode, first-frame extraction and invalid input rejection. Windows executable headers, manifest resources, version data, imports and installer PowerShell syntax were inspected. These checks cannot validate the live Explorer window hierarchy. Windows CLI and interactive tests remain pending.

## Check the two 1.5 changes on Windows

1. Install over 1.4. Run `setwall startup status` in a fresh Command Prompt. Expect the entry to be on. Run `setwall resume` if there is an existing wallpaper. Otherwise select one. Sign out and back in and check that playback starts. Confirm that a clean account without a selection starts no long-running process.
2. Run `setwall startup off` and reinstall 1.5. Confirm the setting remains off. Sign in again and verify that SetWall stays stopped. Run `setwall startup on` to restore the default. Test `Install.cmd /nostartup` separately.
3. Maximize a browser on the primary screen. Focus a small Task Manager over it. After a few seconds the `setwall-video.exe` process should disappear. Check `setwall status` from a small terminal. The monitor should still be running. Switch between the small windows and check that the player start count stays unchanged.
4. Tile two ordinary opaque windows to cover the entire work area. Expect standby. Leave a visible gap and expect playback. Move the covering windows to another virtual desktop and check that the player resumes on the uncovered desktop.
5. While the desktop is covered, minimize only the small front window. Expect continued standby. Press Win+D. Check for prompt wake and no original wallpaper flash. Repeat a snip with Win+Shift+S.

## Interactive Windows checklist

Record the exact build from `winver`, architecture, GPU, display scaling and whether the computer has an N edition. Test on a standard user account. Include an early Windows 10 build, Windows 10 LTSC, Windows 10 22H2, Windows 11 with the classic layout, a recent Windows 11 with the raised layout, and ARM64 machines when available. Track results per build. Leave untested configurations marked pending.

1. Extract the Windows ZIP to a path with spaces. Run `Install.cmd`. Try both online and offline installation. Check `setwall version`, `where setwall` and `setwall doctor` in a new Command Prompt.
2. Select a short local video from Downloads. Try a quoted filename, a non-ASCII filename and a full path. Check both standard and HQ modes and confirm a second import reuses the cache.
3. Verify that the video loops silently behind clickable icons, allows desktop selection and stays on the primary monitor. Try 100% and 150% scaling and a monitor to the left of the primary.
4. Maximize a browser for at least five seconds. Press Win+D. Check for a still frame while decoding restarts and watch for any flash of the original static wallpaper. Try Win+Shift+S on systems that provide the snipping overlay. Repeat with a small terminal in front.
5. Try a fullscreen game. Use both benchmarks as described below. Check that a maximized browser and a sustained fullscreen game unload the video process.
6. Lock and unlock. Sleep and wake. Change resolution, switch virtual desktops and check after Explorer restarts. Confirm recovery or record the `setwall doctor` output.
7. Run `setwall pause`, `setwall resume` and `setwall stop`. Verify that stop ends both processes. Test both sign-in settings.
8. Upgrade an existing installation and check that the saved wallpaper still plays after `setwall resume`. Uninstall and verify that the original files, normal background and unrelated PATH entries are unchanged.

## Measurements

- Run `setwall benchmark` and minimize the terminal. Leave the desktop visible for 40 seconds.
- Run `setwall benchmark idle`, switch to a maximized browser or fullscreen game within eight seconds, then leave it in front for 40 seconds. Stay in one state throughout each test.
- CPU is SetWall process time as a percentage of available logical CPU time. RAM sums the monitor and video working sets and may count some shared pages twice. Private resident memory is an additional estimate. The standby limit uses 30,000,000 bytes. The displayed MiB values use 1,048,576 bytes per MiB.
- Samples exclude FFmpeg, the measuring command, GPU memory, Windows desktop composition and other programs. These tests cannot determine changes in game FPS. Wake timing starts when the monitor detects the change and ends when the media engine reports another rendered frame, if available.

For a public bug report, include the build, exact steps and diagnostic output. Redact private file paths from `setwall status` and benchmark output.
