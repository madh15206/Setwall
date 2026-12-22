@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "SW_ROOT=%LOCALAPPDATA%\SetWall"
set "SW_BIN=%SW_ROOT%\bin"
echo This removes SetWall, its cached copies and its sign-in setting.
echo Your original videos and Windows wallpaper stay untouched.
choice /c YN /m "Remove SetWall"
if errorlevel 2 exit /b 0
if not exist "%SW_BIN%\setwall.exe" goto cleanup
"%SW_BIN%\setwall.exe" stop
if errorlevel 1 goto fail
"%SW_BIN%\setwall.exe" startup off
if errorlevel 1 goto fail
"%SW_BIN%\setwall.exe" --remove-path
if errorlevel 1 goto fail
:cleanup
del /q "%SW_BIN%\tools\ffprobe.exe" "%SW_BIN%\tools\ffprobe-new.exe" 2>nul
del /q "%SW_BIN%\tools\ffmpeg.exe" "%SW_BIN%\tools\ffmpeg.exe.part" "%SW_BIN%\tools\ffmpeg-new.exe" 2>nul
del /q "%SW_BIN%\setwall-video.exe" "%SW_BIN%\setwall.exe" 2>nul
del /q "%SW_ROOT%\startup-initialized.txt" "%SW_ROOT%\current.txt" "%SW_ROOT%\current.txt.new" 2>nul
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$p=Join-Path $env:SW_ROOT 'Cache'; if(Test-Path -LiteralPath $p){ Get-ChildItem -LiteralPath $p -File | Where-Object { $_.Name -match '^[a-f0-9]{16}((\.part)?\.mp4|\.bmp(\.part)?)$' } | Remove-Item -Force -ErrorAction Stop }"
if errorlevel 1 goto fail
rmdir "%SW_BIN%\tools" 2>nul
rmdir "%SW_BIN%" 2>nul
rmdir "%SW_ROOT%\Cache" 2>nul
if exist "%SW_BIN%\setwall.exe" goto fail
if exist "%SW_BIN%\setwall-video.exe" goto fail
if exist "%SW_BIN%\tools\ffmpeg.exe" goto fail
if exist "%SW_BIN%\tools\ffprobe.exe" goto fail
echo SetWall removed. Reopen terminals to refresh PATH.
pause
(del /q "%SW_ROOT%\Uninstall.cmd" 2>nul & rmdir "%SW_ROOT%" 2>nul & exit /b 0)
:fail
echo Could not complete removal. Close any conversion or benchmark and try again.
pause
exit /b 1
