// The host thread: a hidden window that owns the hooks and the tray icon.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>

#include "host.h"
#include "internal.h"

#define WM_TRAY (WM_APP + 1)
#define WM_REHOOK (WM_APP + 2)
#define WM_LISTENING (WM_APP + 3)
#define ID_QUIT 1
#define ID_OPEN 2
#define ID_LISTEN 3
#define WM_NOTICE (WM_APP + 4)
#define NOTICE_CAP 256

static HANDLE ui_thread, ready, instance;
static HWND window;
static UINT taskbar_created;
static SRWLOCK notice_lock = SRWLOCK_INIT;
static wchar_t notice_text[NOTICE_CAP];
static volatile LONG unlearn_flag;
static volatile LONG quit_flag, open_flag, listen_flag, theme_flag, listening = 1;

HWND pippo_window(void) { return window; }

void pippo_host_trim(void) {
    HeapCompact(GetProcessHeap(), 0);
    SetProcessWorkingSetSize(GetCurrentProcess(), (SIZE_T)-1, (SIZE_T)-1);
}

uint64_t pippo_host_now_ms(void) { return GetTickCount64(); }

uint32_t pippo_host_quit_requested(void) { return (uint32_t)InterlockedCompareExchange(&quit_flag, 0, 0); }
uint32_t pippo_host_take_open(void) { return (uint32_t)InterlockedExchange(&open_flag, 0); }
uint32_t pippo_host_take_listen(void) { return (uint32_t)InterlockedExchange(&listen_flag, 0); }
uint32_t pippo_host_take_theme(void) { return (uint32_t)InterlockedExchange(&theme_flag, 0); }

void pippo_host_show_listening(uint32_t on) {
    if (window) PostMessageW(window, WM_LISTENING, on != 0, 0);
}

uint32_t pippo_host_take_unlearn(void) { return (uint32_t)InterlockedExchange(&unlearn_flag, 0); }

void pippo_host_notice(const uint8_t *utf8, size_t len) {
    if (!window) return;
    AcquireSRWLockExclusive(&notice_lock);
    int n = MultiByteToWideChar(CP_UTF8, 0, (const char *)utf8, (int)len, notice_text, NOTICE_CAP - 1);
    notice_text[n > 0 ? n : 0] = 0;
    ReleaseSRWLockExclusive(&notice_lock);
    PostMessageW(window, WM_NOTICE, 0, 0);
}

void pippo_host_rehook(void) {
    if (window) PostMessageW(window, WM_REHOOK, 0, 0);
}

static void tray(DWORD action) {
    NOTIFYICONDATAW n = {0};
    n.cbSize = sizeof(n);
    n.hWnd = window;
    n.uID = 1;
    n.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    n.uCallbackMessage = WM_TRAY;
    // The icon linked into the program; Windows gives it resource id 1.
    int size = GetSystemMetrics(SM_CXSMICON);
    n.hIcon = (HICON)LoadImageW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(1), IMAGE_ICON, size, size, 0);
    lstrcpynW(n.szTip, listening ? L"pippo" : L"pippo, paused", 128);
    Shell_NotifyIconW(action, &n);
    if (n.hIcon) DestroyIcon(n.hIcon); // the tray keeps a copy
}

static void balloon(void) {
    NOTIFYICONDATAW n = {0};
    n.cbSize = sizeof(n);
    n.hWnd = window;
    n.uID = 1;
    n.uFlags = NIF_INFO;
    n.dwInfoFlags = NIIF_INFO | NIIF_NOSOUND | NIIF_RESPECT_QUIET_TIME;
    AcquireSRWLockExclusive(&notice_lock);
    lstrcpynW(n.szInfoTitle, notice_text, 64);
    ReleaseSRWLockExclusive(&notice_lock);
    lstrcpynW(n.szInfo, L"Click to undo.", 256);
    Shell_NotifyIconW(NIM_MODIFY, &n);
}

static LRESULT CALLBACK window_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    if (taskbar_created && msg == taskbar_created) {
        tray(NIM_ADD);
        return 0;
    }
    switch (msg) {
    case WM_NOTICE:
        balloon();
        return 0;
    case WM_TRAY:
        if (LOWORD(lp) == NIN_BALLOONUSERCLICK) {
            InterlockedExchange(&unlearn_flag, 1);
        } else if (LOWORD(lp) == WM_LBUTTONUP) {
            InterlockedExchange(&open_flag, 1);
        } else if (LOWORD(lp) == WM_RBUTTONUP || LOWORD(lp) == WM_CONTEXTMENU) {
            POINT p;
            GetCursorPos(&p);
            HMENU menu = CreatePopupMenu();
            AppendMenuW(menu, MF_STRING, ID_OPEN, L"Open");
            AppendMenuW(menu, MF_STRING, ID_LISTEN, listening ? L"Pause listening" : L"Start listening");
            AppendMenuW(menu, MF_STRING, ID_QUIT, L"Quit");
            SetMenuDefaultItem(menu, ID_OPEN, FALSE);
            SetForegroundWindow(h); // lets the menu close on an outside click
            int chosen = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON, p.x, p.y, 0, h, NULL);
            PostMessageW(h, WM_NULL, 0, 0);
            DestroyMenu(menu);
            if (chosen == ID_OPEN) InterlockedExchange(&open_flag, 1);
            if (chosen == ID_LISTEN) InterlockedExchange(&listen_flag, 1);
            if (chosen == ID_QUIT) InterlockedExchange(&quit_flag, 1);
        }
        return 0;
    case WM_LISTENING:
        InterlockedExchange(&listening, (LONG)wp);
        tray(NIM_MODIFY);
        return 0;
    case WM_REHOOK:
        pippo_hooks_install();
        return 0;
    case WM_SETTINGCHANGE:
        if (lp && lstrcmpW((const wchar_t *)lp, L"ImmersiveColorSet") == 0) InterlockedExchange(&theme_flag, 1);
        return 0;
    case WM_POWERBROADCAST:
        if (wp == PBT_APMRESUMEAUTOMATIC) pippo_hooks_install();
        return TRUE;
    case WM_QUERYENDSESSION:
        return TRUE;
    case WM_ENDSESSION:
        if (wp) InterlockedExchange(&quit_flag, 1);
        return 0;
    case WM_CLOSE:
        DestroyWindow(h);
        return 0;
    case WM_DESTROY:
        tray(NIM_DELETE);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

static DWORD WINAPI ui_main(LPVOID unused) {
    (void)unused;
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
    WNDCLASSW wc = {0};
    wc.lpfnWndProc = window_proc;
    wc.hInstance = GetModuleHandleW(NULL);
    wc.lpszClassName = L"PippoHost";
    RegisterClassW(&wc);
    taskbar_created = RegisterWindowMessageW(L"TaskbarCreated");
    // Hidden top-level (not message-only) so it receives broadcasts.
    window = CreateWindowExW(WS_EX_TOOLWINDOW, wc.lpszClassName, L"Pippo", WS_POPUP,
                             0, 0, 0, 0, NULL, NULL, wc.hInstance, NULL);
    if (!window || !pippo_hooks_install()) {
        if (window) DestroyWindow(window);
        window = NULL;
        SetEvent(ready);
        return 1;
    }
    tray(NIM_ADD);
    SetEvent(ready);
    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    pippo_hooks_remove();
    window = NULL;
    return 0;
}

int32_t pippo_host_start(void) {
    if (ui_thread) return 0;
    instance = CreateMutexW(NULL, FALSE, L"Local\\PippoVoiceTyping");
    if (!instance) return 2;
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        CloseHandle(instance);
        instance = NULL;
        return 1;
    }
    InterlockedExchange(&quit_flag, 0);
    InterlockedExchange(&open_flag, 0);
    ready = CreateEventW(NULL, TRUE, FALSE, NULL);
    ui_thread = ready ? CreateThread(NULL, 0, ui_main, NULL, 0, NULL) : NULL;
    if (ui_thread) WaitForSingleObject(ready, INFINITE);
    if (ready) CloseHandle(ready);
    if (!ui_thread || !window) {
        pippo_host_stop();
        return 2;
    }
    return 0;
}

void pippo_host_stop(void) {
    pippo_host_mic_close();
    if (ui_thread) {
        if (window) PostMessageW(window, WM_CLOSE, 0, 0);
        WaitForSingleObject(ui_thread, INFINITE);
        CloseHandle(ui_thread);
        ui_thread = NULL;
    }
    if (instance) CloseHandle(instance);
    instance = NULL;
}
