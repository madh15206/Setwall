# SetWall design

[Overview](../README.md) · [User guide](INSTRUCTIONS.md) · [Development](https://github.com/madh15206/Setwall/blob/main/docs/DEVELOPMENT.md) · [Verification](TESTING.md)

SetWall 1.6 has two competing requirements. When the desktop is visible, playback should resume quickly. When apps cover it, the decoder should release its memory. A small monitor owns the standby image and can close the entire video process.

## Process boundaries

```mermaid
flowchart LR
    CLI["SetWall command"] -->|inspect| Probe["FFprobe"]
    Probe -->|size and rate| Options["Choose output"]
    Options -->|cache miss| FF["FFmpeg"]
    FF -->|MP4 and BMP| Cache[("Local cache")]
    CLI -->|save selection| Cache
    CLI -->|start or control| Watch["SetWall monitor"]
    Shell["Windows events"] --> Watch
    Watch -->|hold, resume or unload| Video["Media Foundation player"]
    Cache -->|MP4| Video
    Cache -->|still frame| Watch
    Watch -->|standby image| Desktop["Explorer desktop"]
    Video -->|playing video| Desktop
```

| Component | Responsibilities | Lifetime |
| --- | --- | --- |
| CLI in `src/setwall.cpp` | Resolve the file, manage selection, send commands and collect metrics | One command |
| FFprobe | Read source dimensions, rotation and frame rate on import or identify the cached profile after benchmarking | One inspection |
| FFmpeg | Convert a new source or generate a missing still | One operation |
| Monitor in `src/setwall.cpp` | Observe the desktop, own the still window and supervise the player | Until stop or session exit |
| Player in `src/player.cpp` | Decode the cached MP4, loop silently and report playback events | While playing or briefly held |

The monitor and CLI share an executable. The separate player owns Media Foundation and decoder resources. A session-local mutex prevents duplicate monitors. A Windows job object closes the child when the monitor exits. CLI commands use window messages defined in `src/shared.h`. The monitor checks the player PID and window owner before accepting its ready signal.

## Import and cache

1. `src/input_path.h` handles bare filenames. The CLI resolves Downloads only for imports, then falls back to the current directory. An explicit path bypasses that search.
2. A session-local mutex serializes imports. FFprobe reads the first video stream excluding cover art with the same stream selector used for conversion. It runs as a short-lived process with a 20-second timeout. The CLI reads a bounded metadata record and removes the temporary file. Missing or malformed dimensions and unusable frame rates stop the import.
3. `src/conversion.h` uses the reported average frame rate, falling back to the nominal value if the average is unavailable. It compares rational rates against 24, 30 and 60. A source just below a tier within the 1000/1001 range keeps its exact rate. A slower source keeps its own rate when no tier fits. Sizes are 1280 × 720, 1920 × 1080, 2560 × 1440 and 3840 × 2160, transposed for portrait video. Both dimensions must fit. An input below all tiers retains its dimensions within the largest box. Standard quarter-turn rotations are applied before choosing options. A single option is automatic.
4. The cache key includes the conversion version, target box and exact rate, absolute path, file size and last-write timestamp. An unchanged selection reuses the cached MP4. Separate settings cannot accidentally reuse a 1.5 standard-quality copy. The existing selection format still works for resume and sign-in.
5. FFmpeg runs at below-normal priority with limited threads and file-only protocols. It converts to a constant frame rate, scales down with Lanczos and produces a silent H.264 file with CRF 15, the slow preset, three reference frames and even dimensions. The renderer crops around the center. A temporary MP4 is renamed after successful conversion. Only then does SetWall replace the 16-character hexadecimal key in `current.txt`. A failed import leaves the previous selection intact.
6. `src/preview.h` extracts the first frame to a 24-bit BMP if missing. The still fits inside 1920 × 1080 even for 4K video. That keeps the existing 6,500,000-byte validation limit and avoids retaining the decoder solely because the preview is too large. The monitor maps the file during painting, then unmaps it. The preview may differ from the last frame before standby.

FFprobe and the menus add no periodic work to the monitor or player. A benchmark checks the cached profile after it finishes sampling. It reports relative pixels per second separately from the measured average CPU and memory.

## When to unload

A focused window alone cannot answer whether the desktop is visible. Imagine a small terminal above a maximized browser. Subtracting the terminal leaves most of the screen exposed. Subtracting the browser removes the rest. The player can stay unloaded even while the terminal has focus.

`src/visibility.h` starts with the primary monitor's work area, excluding the taskbar. It walks top-level windows, skips ineligible ones and reads the compositor's visible frame bounds. It ignores minimized and cloaked windows, shell surfaces, tool windows and recognized transparent overlays. It stops at complete coverage or the desktop icon host.

`src/coverage.h` subtracts each rectangle from the remaining open regions. An intersection can leave up to four strips. Half-open coordinates prevent double counting shared edges. Storage is bounded at 64 rectangles. On overflow, the scan treats coverage as uncertain unless a single window covers the entire work area.

Foreground, minimize, move/resize completion, show, hide and virtual desktop visibility events trigger checks. A 32 ms timer groups bursts. Periodic checks handle missed events. At minimize start, the monitor can temporarily exclude the shrinking window while still checking what is behind it. No screen capture is needed.

### Playback policy

`src/policy.h` makes time-dependent decisions. `reconcile()` in `src/setwall.cpp` applies them to the current processes. These thresholds describe normal transitions from active playback. Timers and driver scheduling can add delay.

| Observation | Immediate action | If it persists |
| --- | --- | --- |
| Part of the primary work area is visible | Start or resume playback | Keep playing |
| Windows cover the work area | Pause with the player retained | After about 1.2 seconds show the still and unload the player |
| A foreground fullscreen app is detected on either display | Hold briefly | After about 1.5 seconds unload the player |
| Recognized snipping overlay | Preserve the previous action | Re-evaluate when the overlay closes |
| Manual pause, lock or display off | Release player and preview | Wait for resume, unlock or display wake |
| Stop | Close the child and the monitor | Keep selection and sign-in preference |

A held player resumes in place. An unloaded player restarts at the beginning. The preview stays available while the new player starts. If the still cannot be painted, ordinary desktop coverage falls back to holding the player. A sustained fullscreen app can still cause unloading.

## Explorer and rendering

`src/layout.h` and `src/desktop.h` examine Explorer's live window tree and validate ownership. On a classic desktop SetWall uses an empty WorkerW behind the icon host. On a raised desktop it creates a layered child of Progman and places it underneath the icon view. Both the player and preview use this placement code. SetWall leaves the Windows background selection unchanged.

Playback uses Media Foundation's window rendering mode. Decoder callbacks post messages to the window thread. The monitor hides the standby image on player readiness. A separate counter measures the delay from a detected wake to an observed change in rendered frames where the driver provides statistics. That value excludes detection time and monitor scanout.

## Local state

| Location | Purpose |
| --- | --- |
| `%LOCALAPPDATA%\SetWall\bin` | Installed programs, FFmpeg and FFprobe |
| `%LOCALAPPDATA%\SetWall\Cache` | Converted MP4s, BMPs and temporary files |
| `%LOCALAPPDATA%\SetWall\current.txt` | Last selection key |
| `%LOCALAPPDATA%\SetWall\startup-initialized.txt` | Records that setup has applied its initial sign-in choice |
| `HKCU\Software\Microsoft\Windows\CurrentVersion\Run` | The `SetWall.Local.99B61` value launches `setwall.exe --login` when enabled |

The marker records completion of setup. The current Run entry determines what `setwall startup status` reports. Sign-in exits without starting a monitor if the saved selection is missing.

## Limits and failure modes

- Explorer's wallpaper hierarchy is undocumented. A shell change may prevent attachment. SetWall checks ownership, retries missing desktop errors and responds to Explorer recreation. An unrecognized layout can still require a code change.
- Rectangle coverage approximates actual pixels. Custom window shapes, small gaps and transparent content can affect standby. A fullscreen game on a secondary display can also suspend primary-display playback.
- Conversion costs CPU time and disk space. Cache files stay until removed. Hardware decoding and wake time depend on the Windows media components and graphics driver.
- The monitor reads window geometry and the covering foreground process name for classification. It does not record window titles or screenshots. Diagnostic output can include local paths. Redact these in public issues.

The [test plan](TESTING.md) distinguishes portable policy tests, Windows command checks and interactive tests on real desktops.
