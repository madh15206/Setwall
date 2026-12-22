#pragma once
#ifndef UNICODE
#define UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#include <windows.h>
#include <wchar.h>
#include <strsafe.h>
#include <stdint.h>

#if defined(_M_ARM64) || defined(__aarch64__)
#define SETWALL_ARCH L"ARM64"
#elif defined(_M_X64) || defined(__x86_64__)
#define SETWALL_ARCH L"x64"
#else
#error SetWall targets x64 and ARM64 only
#endif
#define SETWALL_VERSION L"1.6.0"
constexpr wchar_t monitorClass[] = L"SetWall.Monitor.99B61.v1";
constexpr wchar_t videoClass[] = L"SetWall.Video.99B61.v1";
enum : UINT { Q_STATE=WM_APP+40, Q_PID, Q_ERROR, Q_LOAD, Q_PAUSE,
              Q_EXIT, Q_READY, VIDEO_EVENT, VIDEO_HOLD, Q_HELD, Q_LAUNCHES, Q_HOLDS, Q_UNLOADS, Q_FRAME, Q_WAKE_MS, Q_PARKS, Q_MINIMIZE, VIDEO_ORDER, Q_COVERAGE };
enum State { OFF, STARTING, PLAYING, COVERED, SLEEPING, PAUSED, FAILED_VIDEO, HELD, PARKED };
enum : DWORD { NO_DESKTOP=101, WINDOW_ERROR, LOAD_TIMEOUT, VIDEO_ERROR, JOB_ERROR, NO_FILE };
template<size_t N, typename... A>
bool fmt(wchar_t (&dst)[N], const wchar_t* f, A... args) {
    return SUCCEEDED(StringCchPrintfW(dst,N,f,args...));
}
