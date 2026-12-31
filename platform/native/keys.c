// The keyboard and mouse hooks, and the keys pippo types itself.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdlib.h>

#include "host.h"
#include "internal.h"

#define OUR_TAG ((ULONG_PTR)0x48455821)
#define MASK_VK 0xE8
#define QUEUE 256

static HHOOK key_hook, mouse_hook;
static volatile LONG mouse_count, other_count, mask_vk, capturing, taking_escape;
enum { SLOT_COUNT = 3, INPUT_BATCH = 64 };
static volatile LONG bound_vk[SLOT_COUNT], bound_modifiers[SLOT_COUNT];
static volatile LONG taken[256]; // keys down that the focused app was not told about
static int fake_ctrl; // the Left Ctrl that is down came with AltGr
static SRWLOCK queue_lock = SRWLOCK_INIT;
static PippoKey queue[QUEUE];
static uint32_t queue_head, queue_len, queue_lost;

static DWORD click_at;
static POINT click_point, double_point;
static int doubling;
static volatile LONG double_click;

static int own_window_in_front(void) {
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    return pid == GetCurrentProcessId();
}

static void watch_double_click(WPARAM event, const MSLLHOOKSTRUCT *mouse) {
    if (event == WM_LBUTTONDOWN) {
        int again = click_at && mouse->time - click_at <= GetDoubleClickTime() &&
                    abs(mouse->pt.x - click_point.x) <= GetSystemMetrics(SM_CXDOUBLECLK) &&
                    abs(mouse->pt.y - click_point.y) <= GetSystemMetrics(SM_CYDOUBLECLK);
        doubling = again && own_window_in_front();
        click_at = again ? 0 : mouse->time;
        click_point = mouse->pt;
    } else if (event == WM_LBUTTONUP && doubling) {
        doubling = 0;
        AcquireSRWLockExclusive(&queue_lock);
        double_point = mouse->pt;
        ReleaseSRWLockExclusive(&queue_lock);
        InterlockedExchange(&double_click, 1);
    }
}

uint32_t pippo_host_take_double_click(int32_t *x, int32_t *y) {
    if (!InterlockedExchange(&double_click, 0)) return 0;
    AcquireSRWLockShared(&queue_lock);
    POINT at = double_point;
    ReleaseSRWLockShared(&queue_lock);
    HWND window = GetForegroundWindow();
    UINT dpi = GetDpiForWindow(window);
    if (!dpi || !ScreenToClient(window, &at)) return 0;
    *x = MulDiv(at.x, 96, (int)dpi);
    *y = MulDiv(at.y, 96, (int)dpi);
    return 1;
}

static void push_key(const PippoKey *k) {
    AcquireSRWLockExclusive(&queue_lock);
    if (queue_len == QUEUE) { // keep the newest: releases matter most
        queue_head = (queue_head + 1) % QUEUE;
        queue_len--;
        queue_lost++;
    }
    queue[(queue_head + queue_len++) % QUEUE] = *k;
    ReleaseSRWLockExclusive(&queue_lock);
}

uint32_t pippo_host_next_key(PippoKey *out) {
    uint32_t got = 0;
    AcquireSRWLockExclusive(&queue_lock);
    if (queue_len) {
        *out = queue[queue_head];
        queue_head = (queue_head + 1) % QUEUE;
        queue_len--;
        got = 1;
    }
    ReleaseSRWLockExclusive(&queue_lock);
    return got;
}

uint32_t pippo_host_keys_dropped(void) {
    AcquireSRWLockShared(&queue_lock);
    uint32_t n = queue_lost;
    ReleaseSRWLockShared(&queue_lock);
    return n;
}

static INPUT key_input(WORD vk, WORD scan, DWORD flags) {
    INPUT in = {0};
    in.type = INPUT_KEYBOARD;
    in.ki.wVk = vk;
    in.ki.wScan = scan;
    in.ki.dwFlags = flags;
    in.ki.dwExtraInfo = OUR_TAG;
    return in;
}

static int is_down(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }

static LONG modifiers_down(void) {
    int ctrl = is_down(VK_RCONTROL) || (is_down(VK_LCONTROL) && !fake_ctrl);
    int win = is_down(VK_LWIN) || is_down(VK_RWIN);
    return (ctrl ? 1 : 0) | (is_down(VK_MENU) ? 2 : 0) | (is_down(VK_SHIFT) ? 4 : 0) | (win ? 8 : 0);
}

static void send_mask(void) {
    INPUT in[2] = { key_input(MASK_VK, 0, 0), key_input(MASK_VK, 0, KEYEVENTF_KEYUP) };
    SendInput(2, in, sizeof(INPUT));
}

static LONG modifier_bit(DWORD vk) {
    switch (vk) {
    case VK_LCONTROL: case VK_RCONTROL: return fake_ctrl ? 0 : 1;
    case VK_LMENU: case VK_RMENU: return 2;
    case VK_LSHIFT: case VK_RSHIFT: return 4;
    case VK_LWIN: case VK_RWIN: return 8;
    }
    return 0;
}

// Modifiers that are a shortcut by themselves must not also open Start or a menu,
// or switch the keyboard layout. A key pressed among them prevents that.
static void mask_chord(DWORD vk) {
    LONG bit = modifier_bit(vk);
    if (!bit || is_down((int)vk)) return;
    LONG held = modifiers_down() | bit;
    for (int slot = 0; slot < SLOT_COUNT; slot++)
        if (!bound_vk[slot] && bound_modifiers[slot] == held) {
            send_mask();
            return;
        }
}

// Whether to keep this event from the focused app. A key is kept from its press
// to its release, so no app sees half of it.
static int take(const PippoKey *k) {
    DWORD vk = k->vk & 0xff;
    if (vk == VK_LCONTROL) fake_ctrl = k->down && (k->scan & 0x200);
    if (!k->down) return InterlockedExchange(&taken[vk], 0) != 0;
    if (taken[vk]) return 1;
    if (is_down((int)vk)) return 0; // repeats of a press the app has seen
    if (!capturing) {
        LONG held = modifiers_down();
        if (!(vk == VK_ESCAPE && taking_escape && !held)) {
            int slot = 0;
            while (slot < SLOT_COUNT && ((LONG)vk != bound_vk[slot] || held != bound_modifiers[slot])) slot++;
            if (slot == SLOT_COUNT) return 0;
            if (held & 2) send_mask(); // Alt would seem pressed alone and open a menu
        }
    }
    InterlockedExchange(&taken[vk], 1);
    return 1;
}

static LRESULT CALLBACK key_proc(int code, WPARAM wp, LPARAM lp) {
    if (code != HC_ACTION) return CallNextHookEx(NULL, code, wp, lp);
    const KBDLLHOOKSTRUCT *kb = (const KBDLLHOOKSTRUCT *)lp;
    PippoKey k;
    k.vk = kb->vkCode;
    k.scan = kb->scanCode;
    k.down = !(kb->flags & LLKHF_UP);
    k.ours = kb->dwExtraInfo == OUR_TAG;
    k.at_ms = GetTickCount64() - (DWORD)(GetTickCount() - kb->time);
    push_key(&k);
    if (!k.ours && take(&k)) return 1;
    if (!k.ours && k.down) mask_chord(k.vk);

    if (!k.ours && (DWORD)InterlockedCompareExchange(&mask_vk, 0, 0) == kb->vkCode) {
        if (k.down) {
            // Async state is not yet updated here, so "up" means not a repeat.
            if (!(GetAsyncKeyState((int)kb->vkCode) & 0x8000)) InterlockedExchange(&mask_vk, 0);
        } else {
            DWORD ext = (kb->flags & LLKHF_EXTENDED) ? KEYEVENTF_EXTENDEDKEY : 0;
            INPUT in[3] = {
                key_input(MASK_VK, 0, 0),
                key_input(MASK_VK, 0, KEYEVENTF_KEYUP),
                key_input((WORD)kb->vkCode, (WORD)kb->scanCode, KEYEVENTF_KEYUP | ext),
            };
            InterlockedExchange(&mask_vk, 0);
            if (SendInput(3, in, sizeof(INPUT)) == 3) return 1;
        }
    }
    return CallNextHookEx(NULL, code, wp, lp);
}

static LRESULT CALLBACK mouse_proc(int code, WPARAM wp, LPARAM lp) {
    if (code == HC_ACTION &&
        (wp == WM_LBUTTONDOWN || wp == WM_RBUTTONDOWN || wp == WM_MBUTTONDOWN || wp == WM_XBUTTONDOWN))
    {
        InterlockedIncrement(&mouse_count);
        if (wp != WM_LBUTTONDOWN) InterlockedIncrement(&other_count);
    }
    if (code == HC_ACTION) watch_double_click(wp, (const MSLLHOOKSTRUCT *)lp);
    return CallNextHookEx(NULL, code, wp, lp);
}

uint32_t pippo_host_mouse_presses(void) { return (uint32_t)InterlockedCompareExchange(&mouse_count, 0, 0); }

uint32_t pippo_host_other_presses(void) { return (uint32_t)InterlockedCompareExchange(&other_count, 0, 0); }

void pippo_host_arm_mask(uint32_t vk) { InterlockedExchange(&mask_vk, (LONG)vk); }

void pippo_host_bind(uint32_t slot, uint32_t vk, uint32_t modifiers) {
    if (slot >= SLOT_COUNT) return;
    InterlockedExchange(&bound_modifiers[slot], (LONG)modifiers);
    InterlockedExchange(&bound_vk[slot], (LONG)vk);
}

void pippo_host_take_escape(uint32_t on) { InterlockedExchange(&taking_escape, on != 0); }

void pippo_host_capture(uint32_t on) { InterlockedExchange(&capturing, on != 0); }

// Windows does not know that a taken key is down. The hook does, unless the key
// went up on the lock screen or a consent prompt, where it cannot look.
uint32_t pippo_host_key_down(uint32_t vk) {
    if (!taken[vk & 0xff]) return is_down((int)vk);
    HDESK desktop = OpenInputDesktop(0, FALSE, DESKTOP_READOBJECTS);
    if (desktop) {
        CloseDesktop(desktop);
        return 1;
    }
    InterlockedExchange(&taken[vk & 0xff], 0);
    return 0;
}

// Ctrl is left out: it is part of the paste chord.
uint32_t pippo_host_modifiers_held(void) {
    return pippo_host_key_down(VK_SHIFT) || pippo_host_key_down(VK_MENU) ||
           pippo_host_key_down(VK_LWIN) || pippo_host_key_down(VK_RWIN);
}

int pippo_hooks_install(void) {
    pippo_hooks_remove();
    key_hook = SetWindowsHookExW(WH_KEYBOARD_LL, key_proc, GetModuleHandleW(NULL), 0);
    mouse_hook = SetWindowsHookExW(WH_MOUSE_LL, mouse_proc, GetModuleHandleW(NULL), 0);
    return key_hook != NULL;
}

void pippo_hooks_remove(void) {
    if (key_hook) UnhookWindowsHookEx(key_hook);
    if (mouse_hook) UnhookWindowsHookEx(mouse_hook);
    key_hook = mouse_hook = NULL;
}

int32_t pippo_host_send_paste(void) {
    HKL layout = GetKeyboardLayout(GetWindowThreadProcessId(GetForegroundWindow(), NULL));
    WORD v = (WORD)MapVirtualKeyExW('V', MAPVK_VK_TO_VSC, layout);
    if (!v) v = 0x2F;
    INPUT in[4];
    UINT n = 0;
    int own_ctrl = !pippo_host_key_down(VK_CONTROL); // never release a held Ctrl
    if (own_ctrl) in[n++] = key_input(0, 0x1D, KEYEVENTF_SCANCODE);
    in[n++] = key_input(0, v, KEYEVENTF_SCANCODE);
    in[n++] = key_input(0, v, KEYEVENTF_SCANCODE | KEYEVENTF_KEYUP);
    if (own_ctrl) in[n++] = key_input(0, 0x1D, KEYEVENTF_SCANCODE | KEYEVENTF_KEYUP);
    UINT sent = SendInput(n, in, sizeof(INPUT));
    if (sent == n) return 0;
    if (sent > 0) { // release whatever may be stuck down
        INPUT up[2] = { key_input(0, v, KEYEVENTF_SCANCODE | KEYEVENTF_KEYUP),
                        key_input(0, 0x1D, KEYEVENTF_SCANCODE | KEYEVENTF_KEYUP) };
        SendInput(own_ctrl ? 2 : 1, up, sizeof(INPUT));
    }
    return 1;
}

void pippo_host_select_all(void) {
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    if (pid != GetCurrentProcessId() || pippo_host_modifiers_held()) return;
    INPUT in[4] = {
        key_input(VK_CONTROL, 0, 0),
        key_input('A', 0, 0),
        key_input('A', 0, KEYEVENTF_KEYUP),
        key_input(VK_CONTROL, 0, KEYEVENTF_KEYUP),
    };
    SendInput(4, in, sizeof(INPUT));
}

int32_t pippo_host_send_backspaces(uint32_t count) {
    if (pippo_host_key_down(VK_CONTROL) || pippo_host_modifiers_held()) return 1;
    WORD scan = (WORD)MapVirtualKeyW(VK_BACK, MAPVK_VK_TO_VSC);
    INPUT in[INPUT_BATCH];
    while (count) {
        UINT n = 0;
        for (; count && n < INPUT_BATCH; count--) {
            in[n++] = key_input(VK_BACK, scan, 0);
            in[n++] = key_input(VK_BACK, scan, KEYEVENTF_KEYUP);
        }
        if (SendInput(n, in, sizeof(INPUT)) != n) return 2;
    }
    return 0;
}
