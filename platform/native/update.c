// Installing a staged update over the running program: the old files are renamed
// aside, and put back unless the new program reports that it started.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "host.h"

#define PATH_CHARS 1024
#define MAX_FILES 16
#define START_MS 60000

static const wchar_t signal_name[] = L"PIPPO_UPDATE";
static volatile LONG requested;

typedef struct {
    wchar_t target[PATH_CHARS], old[PATH_CHARS];
    int replaced;
} Swap;

void pippo_host_update_request(void) { InterlockedExchange(&requested, 1); }

// The running program and, ending in a backslash, its folder.
static int own_paths(wchar_t *exe, wchar_t *dir) {
    DWORD len = GetModuleFileNameW(NULL, exe, PATH_CHARS);
    if (!len || len >= PATH_CHARS) return 0;
    lstrcpyW(dir, exe);
    while (len && dir[len - 1] != L'\\') len--;
    dir[len] = 0;
    return len != 0;
}

static int join(wchar_t *out, const wchar_t *a, const wchar_t *b) {
    if (lstrlenW(a) + lstrlenW(b) >= PATH_CHARS - 8) return 0;
    lstrcpyW(out, a);
    lstrcatW(out, b);
    return 1;
}

static void roll_back(Swap *swaps, int count) {
    while (count--) {
        DeleteFileW(swaps[count].target);
        if (swaps[count].replaced) MoveFileW(swaps[count].old, swaps[count].target);
    }
}

// pippo.exe replaces the running program; every other file is a font.
static int swap_in(const wchar_t *staged, const wchar_t *exe, const wchar_t *dir, Swap *swaps) {
    wchar_t pattern[PATH_CHARS], source[PATH_CHARS], fonts[PATH_CHARS], folder[PATH_CHARS];
    WIN32_FIND_DATAW found;
    if (!join(folder, staged, L"\\") || !join(pattern, folder, L"*") || !join(fonts, dir, L"assets\\fonts\\"))
        return -1;
    HANDLE search = FindFirstFileW(pattern, &found);
    if (search == INVALID_HANDLE_VALUE) return -1;
    int count = 0, failed = 0, program = 0;
    do {
        if (found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        Swap *swap = &swaps[count];
        int is_program = lstrcmpiW(found.cFileName, L"pippo.exe") == 0;
        if (count == MAX_FILES || !join(source, folder, found.cFileName) ||
            !(is_program ? join(swap->target, exe, L"") : join(swap->target, fonts, found.cFileName)) ||
            !join(swap->old, swap->target, L".old")) {
            failed = 1;
            break;
        }
        DeleteFileW(swap->old);
        swap->replaced = MoveFileW(swap->target, swap->old) != 0;
        if (!swap->replaced && GetLastError() != ERROR_FILE_NOT_FOUND) {
            failed = 1;
            break;
        }
        count++;
        program |= is_program;
        if (!MoveFileExW(source, swap->target, MOVEFILE_COPY_ALLOWED | MOVEFILE_WRITE_THROUGH)) failed = 1;
    } while (!failed && FindNextFileW(search, &found));
    FindClose(search);
    if (failed || !program) {
        roll_back(swaps, count);
        return -1;
    }
    return count;
}

static HANDLE launch(const wchar_t *exe) {
    wchar_t line[PATH_CHARS + 2];
    STARTUPINFOW startup = {0};
    PROCESS_INFORMATION process;
    startup.cb = sizeof(startup);
    wsprintfW(line, L"\"%s\"", exe);
    if (!CreateProcessW(exe, line, NULL, NULL, FALSE, 0, NULL, NULL, &startup, &process)) return NULL;
    CloseHandle(process.hThread);
    return process.hProcess;
}

// Starts the new program and waits until it confirms, exits or takes too long.
static int started(const wchar_t *exe) {
    wchar_t name[64];
    wsprintfW(name, L"Local\\PippoUpdate%lu", GetCurrentProcessId());
    HANDLE ready = CreateEventW(NULL, TRUE, FALSE, name);
    if (!ready) return 0;
    SetEnvironmentVariableW(signal_name, name);
    HANDLE process = launch(exe);
    SetEnvironmentVariableW(signal_name, NULL);
    int ok = 0;
    if (process) {
        HANDLE either[2] = {ready, process};
        ok = WaitForMultipleObjects(2, either, FALSE, START_MS) == WAIT_OBJECT_0;
        if (!ok) {
            TerminateProcess(process, 1);
            WaitForSingleObject(process, 5000);
        }
        CloseHandle(process);
    }
    CloseHandle(ready);
    return ok;
}

int32_t pippo_host_update_apply(const char *staged) {
    wchar_t from[PATH_CHARS], exe[PATH_CHARS], dir[PATH_CHARS];
    static Swap swaps[MAX_FILES];
    if (!InterlockedExchange(&requested, 0)) return 0;
    if (!own_paths(exe, dir)) return 1;
    int count = MultiByteToWideChar(CP_UTF8, 0, staged, -1, from, PATH_CHARS)
                    ? swap_in(from, exe, dir, swaps) : -1;
    if (count >= 0) {
        if (started(exe)) return 0;
        roll_back(swaps, count);
    }
    HANDLE old = launch(exe);
    if (old) CloseHandle(old);
    return 1;
}

// Deletes the *.old files in a folder; the program that was just replaced may
// still be closing, so this waits a little for it.
static void sweep(const wchar_t *dir) {
    wchar_t pattern[PATH_CHARS], path[PATH_CHARS];
    WIN32_FIND_DATAW found;
    if (!join(pattern, dir, L"*.old")) return;
    HANDLE search = FindFirstFileW(pattern, &found);
    if (search == INVALID_HANDLE_VALUE) return;
    do {
        if (!join(path, dir, found.cFileName)) continue;
        for (int tries = 0; !DeleteFileW(path) && GetLastError() == ERROR_ACCESS_DENIED && tries < 40; tries++)
            Sleep(50);
    } while (FindNextFileW(search, &found));
    FindClose(search);
}

void pippo_host_update_confirm(void) {
    wchar_t name[64], exe[PATH_CHARS], dir[PATH_CHARS], fonts[PATH_CHARS];
    DWORD len = GetEnvironmentVariableW(signal_name, name, 64);
    if (len && len < 64) {
        HANDLE ready = OpenEventW(EVENT_MODIFY_STATE, FALSE, name);
        if (ready) {
            SetEvent(ready);
            CloseHandle(ready);
        }
        SetEnvironmentVariableW(signal_name, NULL);
    }
    if (!own_paths(exe, dir)) return;
    sweep(dir);
    if (join(fonts, dir, L"assets\\fonts\\")) sweep(fonts);
}
