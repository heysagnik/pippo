// Other programs' windows.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>

#include "host.h"
#include "internal.h"

uint64_t pippo_host_foreground(void) { return (uint64_t)(uintptr_t)GetForegroundWindow(); }

static HWND to_hwnd(uint64_t h) { return (HWND)(uintptr_t)h; }

static size_t to_utf8(const wchar_t *s, int len, uint8_t *out, size_t cap) {
    char buf[1024];
    int n = WideCharToMultiByte(CP_UTF8, 0, s, len, buf, sizeof(buf), NULL, NULL);
    if (n <= 0 || !cap) return 0;
    size_t take = (size_t)n;
    if (take > cap) { // cut on a character boundary
        take = cap;
        while (take && ((unsigned char)buf[take] & 0xC0) == 0x80) take--;
    }
    memcpy(out, buf, take);
    return take;
}

size_t pippo_host_window_class(uint64_t hwnd, uint8_t *out, size_t cap) {
    wchar_t name[257];
    int n = GetClassNameW(to_hwnd(hwnd), name, 257);
    return n > 0 ? to_utf8(name, n, out, cap) : 0;
}

size_t pippo_host_window_title(uint64_t hwnd, uint8_t *out, size_t cap) {
    wchar_t title[320];
    int n = GetWindowTextW(to_hwnd(hwnd), title, 320);
    return n > 0 ? to_utf8(title, n, out, cap) : 0;
}

static HANDLE window_process(uint64_t hwnd) {
    DWORD pid = 0;
    GetWindowThreadProcessId(to_hwnd(hwnd), &pid);
    return pid ? OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid) : NULL;
}

typedef struct {
    DWORD host;
    DWORD child;
} Hosted;

static BOOL CALLBACK find_hosted(HWND child, LPARAM found) {
    Hosted *hosted = (Hosted *)found;
    DWORD pid = 0;
    GetWindowThreadProcessId(child, &pid);
    if (!pid || pid == hosted->host) return TRUE;
    hosted->child = pid;
    return FALSE;
}

static HANDLE hosted_process(uint64_t hwnd, HANDLE host) {
    wchar_t path[1024];
    DWORD len = 1024;
    Hosted hosted = {GetProcessId(host), 0};
    if (!QueryFullProcessImageNameW(host, 0, path, &len)) return NULL;
    while (len && path[len - 1] != L'\\') len--;
    if (lstrcmpiW(path + len, L"ApplicationFrameHost.exe") != 0) return NULL;
    EnumChildWindows(to_hwnd(hwnd), find_hosted, (LPARAM)&hosted);
    return hosted.child ? OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, hosted.child) : NULL;
}

size_t pippo_host_process_name(uint64_t hwnd, uint8_t *out, size_t cap) {
    HANDLE p = window_process(hwnd);
    if (!p) return 0;
    wchar_t path[1024];
    DWORD len = 1024;
    size_t written = 0;
    HANDLE hosted = hosted_process(hwnd, p);
    if (hosted) {
        CloseHandle(p);
        p = hosted;
    }
    if (QueryFullProcessImageNameW(p, 0, path, &len)) {
        DWORD start = len;
        while (start && path[start - 1] != L'\\') start--;
        written = to_utf8(path + start, (int)(len - start), out, cap);
    }
    CloseHandle(p);
    return written;
}

static int elevated(HANDLE process) { // -1 unknown
    HANDLE token;
    TOKEN_ELEVATION e = {0};
    DWORD got = 0;
    if (!OpenProcessToken(process, TOKEN_QUERY, &token)) return -1;
    BOOL ok = GetTokenInformation(token, TokenElevation, &e, sizeof(e), &got);
    CloseHandle(token);
    return ok ? e.TokenIsElevated != 0 : -1;
}

uint32_t pippo_host_window_elevated(uint64_t hwnd) {
    if (elevated(GetCurrentProcess()) == 1) return 0;
    HANDLE p = window_process(hwnd);
    if (!p) return 0;
    int theirs = elevated(p);
    CloseHandle(p);
    return theirs != 0; // a token we may not open counts as elevated
}

uint32_t pippo_host_focus_window(uint64_t hwnd) { return SetForegroundWindow(to_hwnd(hwnd)) != 0; }

static BOOL CALLBACK turn_wheel(HWND window, LPARAM delta) {
    RECT area;
    if (!IsWindowVisible(window) || !GetClientRect(window, &area) || area.right < 400) return TRUE;
    POINT at = {area.right * 7 / 10, area.bottom / 2};
    ClientToScreen(window, &at);
    PostMessageW(window, WM_MOUSEWHEEL, MAKEWPARAM(0, (short)delta), MAKELPARAM(at.x, at.y));
    return FALSE;
}

void pippo_host_wheel(int32_t delta) { EnumThreadWindows(GetCurrentThreadId(), turn_wheel, delta); }
