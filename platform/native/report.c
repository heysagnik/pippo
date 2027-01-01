// What a problem report needs: crashes written to a log, and what this PC is.

#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <io.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

#include "host.h"
#include "internal.h"

#define REPORT_LOG_MOST (256 * 1024)
#define REPORT_FRAMES 24

static wchar_t report_log[MAX_PATH];

static void report_line(const char *line) {
    HANDLE file = CreateFileW(report_log, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return;
    DWORD written;
    WriteFile(file, line, (DWORD)strlen(line), &written, NULL);
    CloseHandle(file);
}

static void report_address(const char *label, void *address) {
    HMODULE module = NULL;
    char path[MAX_PATH] = "?";
    char line[MAX_PATH + 64];
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)address, &module))
        GetModuleFileNameA(module, path, MAX_PATH);
    const char *name = strrchr(path, '\\');
    snprintf(line, sizeof line, "%s %s+0x%llx\n", label, name ? name + 1 : path, (unsigned long long)((char *)address - (char *)module));
    report_line(line);
}

static void report_stack(const char *what) {
    SYSTEMTIME now;
    GetSystemTime(&now);
    char line[128];
    snprintf(line, sizeof line, "crash %04u-%02u-%02u %02u:%02u:%02u UTC %s\n", now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond, what);
    report_line(line);
    void *frames[REPORT_FRAMES];
    USHORT count = CaptureStackBackTrace(0, REPORT_FRAMES, frames, NULL);
    for (USHORT at = 0; at < count; at++) report_address("  at", frames[at]);
}

static LONG WINAPI report_crash(EXCEPTION_POINTERS *found) {
    char what[32];
    snprintf(what, sizeof what, "exception 0x%08lx", found->ExceptionRecord->ExceptionCode);
    report_stack(what);
    report_address("  in", found->ExceptionRecord->ExceptionAddress);
    return EXCEPTION_CONTINUE_SEARCH;
}

static void report_abort(int signal_number) {
    (void)signal_number;
    report_stack("abort");
}

// Failure messages go to stderr, which a windowed program does not have. The
// handle is kept from child processes, whose output is not ours to keep.
static void report_keep_stderr(void) {
    FILE *stream;
    // Unlike _wfreopen_s, this lets others read and write the file meanwhile.
    stream = _wfreopen(report_log, L"a", stderr);
    if (!stream) return;
    setvbuf(stderr, NULL, _IONBF, 0);
    HANDLE file = (HANDLE)_get_osfhandle(_fileno(stderr));
    SetHandleInformation(file, HANDLE_FLAG_INHERIT, 0);
    SetStdHandle(STD_ERROR_HANDLE, file);
}

void pippo_host_crash_watch(const char *utf8_path, uint32_t keep_stderr) {
    if (!MultiByteToWideChar(CP_UTF8, 0, utf8_path, -1, report_log, MAX_PATH)) return;
    WIN32_FILE_ATTRIBUTE_DATA found;
    if (GetFileAttributesExW(report_log, GetFileExInfoStandard, &found) && found.nFileSizeLow > REPORT_LOG_MOST) DeleteFileW(report_log);
    SetUnhandledExceptionFilter(report_crash);
    signal(SIGABRT, report_abort);
    if (keep_stderr) report_keep_stderr();
}

size_t pippo_host_machine(uint8_t *out, size_t cap) {
    typedef LONG(WINAPI *Version)(OSVERSIONINFOW *);
    OSVERSIONINFOW os = {.dwOSVersionInfoSize = sizeof os};
    Version version = (Version)(void *)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlGetVersion");
    if (version) version(&os);
    char cpu[128] = "unknown processor";
    DWORD size = sizeof cpu;
    RegGetValueA(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", "ProcessorNameString", RRF_RT_REG_SZ, NULL, cpu, &size);
    MEMORYSTATUSEX memory = {.dwLength = sizeof memory};
    GlobalMemoryStatusEx(&memory);
    SYSTEM_INFO system;
    GetNativeSystemInfo(&system);
    int length = snprintf((char *)out, cap, "Windows %lu.%lu.%lu, %s, %lu threads, %llu MB memory (%llu MB free)",
        os.dwMajorVersion, os.dwMinorVersion, os.dwBuildNumber, cpu, system.dwNumberOfProcessors,
        memory.ullTotalPhys >> 20, memory.ullAvailPhys >> 20);
    return length < 0 ? 0 : (size_t)length < cap ? (size_t)length : cap - 1;
}
