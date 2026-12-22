@echo off
setlocal EnableExtensions DisableDelayedExpansion
title SetWall setup
set "SW_ROOT=%LOCALAPPDATA%\SetWall"
set "SW_BIN=%SW_ROOT%\bin"
set "SW_TOOLS=%SW_BIN%\tools"
set "SW_PS=%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe"
set "SW_SRC=%~dp0"
set "SW_CPU=%PROCESSOR_ARCHITECTURE%"
if defined PROCESSOR_ARCHITEW6432 set "SW_CPU=%PROCESSOR_ARCHITEW6432%"
set "SW_ARCH="
if /i "%SW_CPU%"=="AMD64" set "SW_ARCH=x64"
if /i "%SW_CPU%"=="ARM64" set "SW_ARCH=arm64"
if not defined SW_ARCH goto unsupported
set "SW_PAYLOAD=%SW_SRC%bin\%SW_ARCH%\"
echo SetWall 1.6.0 for Windows 10 and 11 ^(%SW_ARCH%^)
echo Installs to "%SW_ROOT%" and adds its bin folder to your user PATH.
echo Keeps your wallpaper cache. Downloads FFmpeg and FFprobe if either is missing.
if /i "%SW_ARCH%"=="x64" echo Setup uses tools from gyan.dev.
if /i "%SW_ARCH%"=="arm64" echo Setup uses tools from FFmpeg-Builds on GitHub.
echo SetWall starts at sign-in by default unless you have opted out.
echo Later setups keep your preference. Use Install.cmd /nostartup to opt out.
echo No administrator rights needed.
echo.
if not exist "%SW_PAYLOAD%setwall.exe" goto missing
if not exist "%SW_PAYLOAD%setwall-video.exe" goto missing
if not exist "%SW_SRC%Uninstall.cmd" goto missing
if not exist "%SW_TOOLS%\" mkdir "%SW_TOOLS%"
if not exist "%SW_TOOLS%\" goto fail
set "SW_FFMPEG=%SW_TOOLS%\ffmpeg.exe"
set "SW_FFPROBE=%SW_TOOLS%\ffprobe.exe"
if /i "%~1"=="/offline" goto localtools
if /i "%~2"=="/offline" goto localtools
if exist "%SW_FFMPEG%" if exist "%SW_FFPROBE%" goto check
:localtools
set "SW_FFMPEG=%SW_TOOLS%\ffmpeg-new.exe"
set "SW_FFPROBE=%SW_TOOLS%\ffprobe-new.exe"
if /i "%~1"=="/offline" goto offline
if /i "%~2"=="/offline" goto offline
echo Downloading and verifying FFmpeg and FFprobe. This may take a few minutes...
"%SW_PS%" -NoLogo -NoProfile -NonInteractive -Command ^
 "$ErrorActionPreference='Stop'; [Net.ServicePointManager]::SecurityProtocol=[Net.SecurityProtocolType]::Tls12;" ^
 "$web=New-Object Net.WebClient; $web.Headers['User-Agent']='SetWall-Setup/1.6.0';" ^
 "$tmp=[IO.Path]::GetTempFileName(); $out=$env:SW_FFMPEG; $probe=$env:SW_FFPROBE;" ^
 "try { if ($env:SW_ARCH -eq 'arm64') {" ^
 "$base='https://github.com/FFmpeg-Builds/FFmpeg-Builds/releases/download/latest/'; $name='ffmpeg-master-latest-winarm64-gpl.zip'; $url=$base+$name;" ^
 "$list=$web.DownloadString($base+'checksums.sha256'); $pattern='(?im)^([a-f0-9]{64})[ \t]+\*?(?:\./)?'+[Regex]::Escape($name)+'\s*$'; $expected=[Regex]::Match($list,$pattern).Groups[1].Value" ^
 "} else { $url='https://www.gyan.dev/ffmpeg/builds/ffmpeg-release-essentials.zip'; $expected=($web.DownloadString($url+'.sha256').Trim() -split '\s+')[0] };" ^
 "if($expected -notmatch '^[0-9a-fA-F]{64}$'){throw 'Invalid publisher checksum'};" ^
 "$web.DownloadFile($url,$tmp); if((Get-FileHash -LiteralPath $tmp -Algorithm SHA256).Hash -ne $expected){throw 'Download checksum mismatch'};" ^
 "Add-Type -AssemblyName System.IO.Compression.FileSystem; $zip=[IO.Compression.ZipFile]::OpenRead($tmp);" ^
 "try { $item=@($zip.Entries | Where-Object { $_.FullName -like '*/bin/ffmpeg.exe' }); if($item.Count -ne 1){throw 'Unexpected archive contents'};" ^
 "$other=@($zip.Entries | Where-Object { $_.FullName -like '*/bin/ffprobe.exe' }); if($other.Count -ne 1){throw 'Missing or duplicate FFprobe'};" ^
 "[IO.Compression.ZipFileExtensions]::ExtractToFile($item[0],$out,$true); [IO.Compression.ZipFileExtensions]::ExtractToFile($other[0],$probe,$true) } finally { $zip.Dispose() }" ^
 "} finally { $web.Dispose(); Remove-Item -LiteralPath $tmp -Force -ErrorAction SilentlyContinue }"
if errorlevel 1 goto downloadfail
goto check
:offline
echo Using your supplied local copies of FFmpeg and FFprobe.
if not exist "%SW_SRC%ffmpeg.exe" goto downloadfail
if not exist "%SW_SRC%ffprobe.exe" goto downloadfail
copy /y "%SW_SRC%ffmpeg.exe" "%SW_FFMPEG%" >nul
if errorlevel 1 goto downloadfail
copy /y "%SW_SRC%ffprobe.exe" "%SW_FFPROBE%" >nul
if errorlevel 1 goto downloadfail
:check
"%SW_FFMPEG%" -hide_banner -encoders 2>nul | "%SystemRoot%\System32\findstr.exe" /c:" libx264 " >nul
if errorlevel 1 goto downloadfail
"%SW_FFPROBE%" -version >nul 2>nul
if errorlevel 1 goto downloadfail
if /i "%SW_FFMPEG%"=="%SW_TOOLS%\ffmpeg.exe" goto ready
move /y "%SW_FFPROBE%" "%SW_TOOLS%\ffprobe.exe" >nul
if errorlevel 1 goto fail
move /y "%SW_FFMPEG%" "%SW_TOOLS%\ffmpeg.exe" >nul
if errorlevel 1 goto fail
:ready
if not exist "%SW_BIN%\setwall.exe" goto install
"%SW_BIN%\setwall.exe" stop
if errorlevel 1 goto fail
:install
copy /y "%SW_PAYLOAD%setwall.exe" "%SW_BIN%\setwall.exe" >nul
if errorlevel 1 goto fail
copy /y "%SW_PAYLOAD%setwall-video.exe" "%SW_BIN%\setwall-video.exe" >nul
if errorlevel 1 goto fail
copy /y "%SW_SRC%Uninstall.cmd" "%SW_ROOT%\Uninstall.cmd" >nul
if errorlevel 1 goto fail
"%SW_BIN%\setwall.exe" --add-path
if errorlevel 1 goto fail
rem Older builds did not remember an explicit opt-out. Apply this default
rem once and leave the user's Run entry untouched on later installations.
if /i "%~1"=="/nostartup" goto startupoff
if /i "%~2"=="/nostartup" goto startupoff
if exist "%SW_ROOT%\startup-initialized.txt" goto keepstartup
"%SW_BIN%\setwall.exe" startup on
if errorlevel 1 goto startupfail
goto remember
:startupoff
"%SW_BIN%\setwall.exe" startup off
if errorlevel 1 goto startupfail
:remember
> "%SW_ROOT%\startup-initialized.txt" echo Sign-in default processed. Use setwall startup status to check the current setting.
if not exist "%SW_ROOT%\startup-initialized.txt" goto startupfail
goto installed
:keepstartup
"%SW_BIN%\setwall.exe" startup status
if errorlevel 1 goto startupfail
goto installed
:startupfail
echo SetWall is installed but could not confirm your sign-in settings.
echo Use setwall startup status and check Windows Startup Apps.
pause
exit /b 1
:installed
echo.
echo Installed. Open a NEW Command Prompt from the Start menu.
echo To disable sign-in launch, run setwall startup off.
echo Run setwall doctor to check local requirements.
if exist "%SW_ROOT%\current.txt" echo Type setwall resume to start your saved wallpaper.
if not exist "%SW_ROOT%\current.txt" echo Try setwall example.mp4
echo High quality is automatic. Press a number to select each available option.
echo After conversion, minimize the window to reveal your desktop.
pause
exit /b 0
:unsupported
echo SetWall needs Windows 10 or 11 on x64 or ARM64.
goto fail
:missing
echo Extract the complete Windows release, including the bin folder.
echo When installing from the source repository, run python build.py first.
goto fail
:downloadfail
if exist "%SW_TOOLS%\ffmpeg-new.exe" del /q "%SW_TOOLS%\ffmpeg-new.exe"
if exist "%SW_TOOLS%\ffprobe-new.exe" del /q "%SW_TOOLS%\ffprobe-new.exe"
echo FFmpeg or FFprobe download or validation failed. See the offline steps in docs\INSTRUCTIONS.md.
echo Offline setup needs trusted ffmpeg.exe and ffprobe.exe beside Install.cmd. Run Install.cmd /offline.
:fail
echo Setup could not finish. See the message above.
pause
exit /b 1
