// Windows 7 support. Runtime library of MSVC 14.51+ is for Windows 10 only: std::chrono::system_clock imports
// GetSystemTimePreciseAsFileTime, which appeared in Windows 8, so the plugin can't be loaded on Windows 7 at all.
// Import table entry is defined here, so linker doesn't take the one from kernel32.lib. The precision is not important,
// the clock is used only to initialize random generators in openmpt.
#if defined(_WIN32) && (defined(_M_IX86) || (defined(_M_X64) && !defined(_M_ARM64EC)))

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

static void WINAPI SystemTimeAsFileTime(LPFILETIME time)
{
	GetSystemTimeAsFileTime(time);
}

typedef void (WINAPI *SystemTimeFunc)(LPFILETIME);

#ifdef _M_IX86
#define IMPORT_NAME "__imp__GetSystemTimePreciseAsFileTime@4"
#else
#define IMPORT_NAME "__imp_GetSystemTimePreciseAsFileTime"
#endif

extern "C" __attribute__((used)) SystemTimeFunc zxtune_imp_GetSystemTimePreciseAsFileTime __asm__(IMPORT_NAME) = &SystemTimeAsFileTime;

#endif
