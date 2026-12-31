// pippo's own window, its start at login, and what the user set in Windows.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <dwmapi.h>
#include <shellapi.h>

#include "host.h"
#include "internal.h"

static const wchar_t run_key[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
static const wchar_t at_login[] = L" --login";

// The command Windows should run at login: this program, told so.
static int login_command(wchar_t *out) {
    wchar_t path[MAX_PATH];
    DWORD len = GetModuleFileNameW(NULL, path, MAX_PATH);
    if (len == 0 || len == MAX_PATH) return 0;
    wsprintfW(out, L"\"%s\"%s", path, at_login);
    return 1;
}

uint32_t pippo_host_login_get(void) {
    wchar_t want[MAX_PATH + 16], have[MAX_PATH + 16];
    DWORD size = sizeof(have);
    return login_command(want) &&
           RegGetValueW(HKEY_CURRENT_USER, run_key, L"pippo", RRF_RT_REG_SZ, NULL, have, &size) == ERROR_SUCCESS &&
           lstrcmpiW(want, have) == 0;
}

uint32_t pippo_host_login_set(uint32_t on) {
    wchar_t command[MAX_PATH + 16];
    if (!on) {
        LSTATUS gone = RegDeleteKeyValueW(HKEY_CURRENT_USER, run_key, L"pippo");
        return gone == ERROR_SUCCESS || gone == ERROR_FILE_NOT_FOUND;
    }
    return login_command(command) &&
           RegSetKeyValueW(HKEY_CURRENT_USER, run_key, L"pippo", REG_SZ, command,
                           (DWORD)(lstrlenW(command) + 1) * sizeof(wchar_t)) == ERROR_SUCCESS;
}

uint32_t pippo_host_at_login(void) {
    const wchar_t *line = GetCommandLineW();
    int len = lstrlenW(line), tail = lstrlenW(at_login);
    return len >= tail && lstrcmpiW(line + len - tail, at_login) == 0;
}

static BOOL CALLBACK find_own(HWND h, LPARAM found) {
    DWORD pid = 0;
    wchar_t title[16];
    GetWindowThreadProcessId(h, &pid);
    if (pid != GetCurrentProcessId() || h == pippo_window() || !GetWindowTextW(h, title, 16) || lstrcmpW(title, L"pippo") != 0)
        return TRUE;
    *(HWND *)found = h;
    return FALSE;
}

// Paints the native title bar in the page's background, so they read as one surface.
uint32_t pippo_host_dress_window(uint32_t rgb, uint32_t dark) {
    HWND h = NULL;
    EnumWindows(find_own, (LPARAM)&h);
    if (!h) return 0;
    BOOL immersive = dark != 0;
    COLORREF caption = RGB((rgb >> 16) & 0xff, (rgb >> 8) & 0xff, rgb & 0xff);
    COLORREF text = dark ? RGB(0xfa, 0xfa, 0xfa) : RGB(0x16, 0x16, 0x16);
    DwmSetWindowAttribute(h, DWMWA_USE_IMMERSIVE_DARK_MODE, &immersive, sizeof(immersive));
    DwmSetWindowAttribute(h, DWMWA_CAPTION_COLOR, &caption, sizeof(caption));
    DwmSetWindowAttribute(h, DWMWA_TEXT_COLOR, &text, sizeof(text));
    return 1;
}

uint32_t pippo_host_dpi(void) {
    HWND h = NULL;
    EnumWindows(find_own, (LPARAM)&h);
    return h ? GetDpiForWindow(h) : 0;
}

// The first icon in the program is its own.
static BOOL CALLBACK first_icon(HMODULE module, LPCWSTR type, LPWSTR name, LONG_PTR icon) {
    (void)type;
    LPARAM *found = (LPARAM *)icon;
    found[1] = (LPARAM)LoadImageW(module, name, IMAGE_ICON, (int)found[0], (int)found[0], LR_DEFAULTCOLOR);
    return FALSE;
}

uint32_t pippo_host_icon(uint32_t side, uint8_t *rgba, size_t cap) {
    if (!side || side > 256 || cap < (size_t)side * side * 4) return 0;
    LPARAM found[2] = {(LPARAM)side, 0};
    EnumResourceNamesW(GetModuleHandleW(NULL), (LPCWSTR)RT_GROUP_ICON, first_icon, (LONG_PTR)found);
    HICON icon = (HICON)found[1];
    ICONINFO info;
    if (!icon || !GetIconInfo(icon, &info)) return 0;
    BITMAPINFO want = {0};
    want.bmiHeader.biSize = sizeof(want.bmiHeader);
    want.bmiHeader.biWidth = (LONG)side;
    want.bmiHeader.biHeight = -(LONG)side; // top row first
    want.bmiHeader.biPlanes = 1;
    want.bmiHeader.biBitCount = 32;
    HDC dc = GetDC(NULL);
    int rows = GetDIBits(dc, info.hbmColor, 0, side, rgba, &want, DIB_RGB_COLORS);
    ReleaseDC(NULL, dc);
    DeleteObject(info.hbmColor);
    DeleteObject(info.hbmMask);
    DestroyIcon(icon);
    for (size_t at = 0; at < (size_t)side * side * 4; at += 4) {
        uint8_t blue = rgba[at];
        rgba[at] = rgba[at + 2];
        rgba[at + 2] = blue;
    }
    return rows == (int)side;
}

static BOOL CALLBACK raise_own(HWND h, LPARAM unused) {
    (void)unused;
    DWORD pid = 0;
    wchar_t title[16];
    GetWindowThreadProcessId(h, &pid);
    if (pid != GetCurrentProcessId() || h == pippo_window() || !IsWindowVisible(h) ||
        !GetWindowTextW(h, title, 16) || lstrcmpW(title, L"pippo") != 0)
        return TRUE;
    if (IsIconic(h)) ShowWindow(h, SW_RESTORE);
    SetForegroundWindow(h);
    return FALSE;
}

void pippo_host_raise(void) { EnumWindows(raise_own, 0); }

uint32_t pippo_host_dark_mode(void) {
    DWORD light = 1, size = sizeof(light);
    RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                 L"AppsUseLightTheme", RRF_RT_REG_DWORD, NULL, &light, &size);
    return light == 0;
}

int32_t pippo_host_utc_offset_minutes(void) {
    TIME_ZONE_INFORMATION zone;
    DWORD kind = GetTimeZoneInformation(&zone);
    LONG bias = zone.Bias;
    if (kind == TIME_ZONE_ID_DAYLIGHT) bias += zone.DaylightBias;
    if (kind == TIME_ZONE_ID_STANDARD) bias += zone.StandardBias;
    return kind == TIME_ZONE_ID_INVALID ? 0 : -bias;
}

uint32_t pippo_host_work_height(void) {
    RECT area;
    if (!SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0)) return 740;
    UINT dpi = GetDpiForSystem();
    int bar = GetSystemMetricsForDpi(SM_CYCAPTION, dpi) + 2 * GetSystemMetricsForDpi(SM_CYSIZEFRAME, dpi);
    return (uint32_t)MulDiv(area.bottom - area.top - bar, 96, (int)dpi);
}

uint32_t pippo_host_still(void) {
    BOOL moving = TRUE;
    SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &moving, 0);
    return !moving;
}

void pippo_host_alert(const uint8_t *utf8, size_t len) {
    wchar_t text[1024];
    int n = MultiByteToWideChar(CP_UTF8, 0, (const char *)utf8, (int)len, text, 1023);
    text[n] = 0;
    MessageBoxW(NULL, text, L"pippo", MB_OK | MB_ICONERROR | MB_SETFOREGROUND);
}

uint32_t pippo_host_open(const uint8_t *utf8, size_t len) {
    wchar_t target[1024];
    int n = MultiByteToWideChar(CP_UTF8, 0, (const char *)utf8, (int)len, target, 1023);
    if (n == 0) return 0;
    target[n] = 0;
    return (INT_PTR)ShellExecuteW(NULL, L"open", target, NULL, NULL, SW_SHOWNORMAL) > 32;
}

size_t pippo_host_exe_dir(uint8_t *out, size_t cap) {
    wchar_t path[MAX_PATH];
    DWORD len = GetModuleFileNameW(NULL, path, MAX_PATH);
    if (len == 0 || len == MAX_PATH) return 0;
    while (len > 0 && path[len - 1] != L'\\') len--;
    if (len == 0) return 0;
    int n = WideCharToMultiByte(CP_UTF8, 0, path, (int)len - 1, (char *)out, (int)cap, NULL, NULL);
    return n > 0 ? (size_t)n : 0;
}
