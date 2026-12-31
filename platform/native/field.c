// Asks UI Automation about the control pippo pasted into, on a thread of its own,
// as another app may be slow to answer: whether it takes a password, and after a
// click or once it stops watching where the cursor is, with no more text around it than was pasted.
#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#include <windows.h>
#include <ole2.h>
#include <uiautomation.h>
#include <string.h>

#include "host.h"

#define MAX_UNITS 4000
#define PART_CAP (MAX_UNITS * 3)

static const GUID AUTOMATION_CLASS = { 0xff48dba4, 0x60ef, 0x4201, { 0xaa, 0x87, 0x54, 0x10, 0x3e, 0xef, 0x59, 0x4e } };
static const GUID AUTOMATION_IID = { 0x30cbe57d, 0xd9d0, 0x452a, { 0xab, 0x13, 0x7a, 0xc5, 0xac, 0x48, 0x25, 0xee } };
static const GUID TEXT_PATTERN_IID = { 0x32eba289, 0x3583, 0x42c9, { 0x9c, 0x59, 0x3b, 0x6d, 0x9a, 0x1e, 0x9b, 0x6a } };

enum { ASK_NONE, ASK_LOOK, ASK_CARET, ASK_AFTER, ASK_DROP };

// The text before the selection, the selection, and the text after it.
typedef struct {
    char text[3][PART_CAP];
    size_t len[3];
} Around;

static SRWLOCK lock = SRWLOCK_INIT;
static HANDLE wake;
static int asked;
static HWND asked_window;
static uint32_t asked_reach;
static uint32_t state = PIPPO_FIELD_GONE;
static Around around;

static int is_password(IUIAutomationElement *element) {
    BOOL password = TRUE;
    return FAILED(IUIAutomationElement_get_CurrentIsPassword(element, &password)) || password;
}

static int read_range(IUIAutomationTextRange *range, int cap, char *out, size_t *len) {
    BSTR text = NULL;
    if (FAILED(IUIAutomationTextRange_GetText(range, cap, &text))) return 0;
    *len = 0;
    if (text && SysStringLen(text))
        *len = (size_t)WideCharToMultiByte(CP_UTF8, 0, text, (int)SysStringLen(text), out, PART_CAP, NULL, NULL);
    if (text) {
        SecureZeroMemory(text, SysStringByteLen(text));
        SysFreeString(text);
    }
    return 1;
}

// Reads `reach` characters before (side 0) or after (side 2) the selection.
static int read_side(IUIAutomationTextRange *selection, int side, int reach, Around *out) {
    IUIAutomationTextRange *range = NULL;
    if (FAILED(IUIAutomationTextRange_Clone(selection, &range)) || !range) return 0;
    enum TextPatternRangeEndpoint near_end = side ? TextPatternRangeEndpoint_Start : TextPatternRangeEndpoint_End;
    enum TextPatternRangeEndpoint far_end = side ? TextPatternRangeEndpoint_End : TextPatternRangeEndpoint_Start;
    int moved = 0;
    int ok = SUCCEEDED(IUIAutomationTextRange_MoveEndpointByRange(range, near_end, selection, far_end)) &&
             SUCCEEDED(IUIAutomationTextRange_MoveEndpointByRange(range, far_end, selection, far_end)) &&
             SUCCEEDED(IUIAutomationTextRange_MoveEndpointByUnit(range, far_end, TextUnit_Character, side ? reach : -reach, &moved)) &&
             read_range(range, MAX_UNITS, out->text[side], &out->len[side]);
    IUIAutomationTextRange_Release(range);
    return ok;
}

static int read_around(IUIAutomationElement *element, int reach, Around *out) {
    IUIAutomationTextPattern *pattern = NULL;
    if (FAILED(IUIAutomationElement_GetCurrentPatternAs(element, UIA_TextPatternId, &TEXT_PATTERN_IID, (void **)&pattern)) || !pattern)
        return 0;
    int ok = 0, count = 0;
    IUIAutomationTextRangeArray *ranges = NULL;
    IUIAutomationTextRange *selection = NULL;
    if (SUCCEEDED(IUIAutomationTextPattern_GetSelection(pattern, &ranges)) && ranges &&
        SUCCEEDED(IUIAutomationTextRangeArray_get_Length(ranges, &count)) && count == 1 &&
        SUCCEEDED(IUIAutomationTextRangeArray_GetElement(ranges, 0, &selection)) && selection) {
        ok = read_range(selection, reach + 1, out->text[1], &out->len[1]) &&
             read_side(selection, 0, reach, out) && read_side(selection, 2, reach, out);
    }
    if (selection) IUIAutomationTextRange_Release(selection);
    if (ranges) IUIAutomationTextRangeArray_Release(ranges);
    IUIAutomationTextPattern_Release(pattern);
    return ok;
}

static DWORD WINAPI run(LPVOID unused) {
    (void)unused;
    static Around found;
    IUIAutomation *automation = NULL;
    IUIAutomationElement *element = NULL;
    HWND window = NULL;
    if (SUCCEEDED(CoInitializeEx(NULL, COINIT_MULTITHREADED)))
        CoCreateInstance(&AUTOMATION_CLASS, NULL, CLSCTX_INPROC_SERVER, &AUTOMATION_IID, (void **)&automation);
    for (;;) {
        WaitForSingleObject(wake, INFINITE);
        AcquireSRWLockExclusive(&lock);
        int ask = asked;
        HWND target = asked_window;
        int reach = (int)asked_reach;
        asked = ASK_NONE;
        ReleaseSRWLockExclusive(&lock);
        uint32_t result = PIPPO_FIELD_GONE;
        if (ask == ASK_LOOK || ask == ASK_DROP) {
            if (element) IUIAutomationElement_Release(element);
            element = NULL;
        }
        if (ask == ASK_LOOK) {
            window = target;
            if (automation && GetForegroundWindow() == window &&
                SUCCEEDED(IUIAutomation_GetFocusedElement(automation, &element)) && element) {
                if (!is_password(element) && GetForegroundWindow() == window) {
                    result = PIPPO_FIELD_CLEAR;
                } else {
                    IUIAutomationElement_Release(element);
                    element = NULL;
                }
            }
        } else if (ask == ASK_CARET && element) {
            IUIAutomationElement *now = NULL;
            BOOL same = FALSE;
            if (GetForegroundWindow() == window && SUCCEEDED(IUIAutomation_GetFocusedElement(automation, &now)) && now &&
                SUCCEEDED(IUIAutomation_CompareElements(automation, element, now, &same)) && same && !is_password(now))
                result = read_around(now, reach < MAX_UNITS ? reach : MAX_UNITS - 1, &found) ? PIPPO_FIELD_CARET : PIPPO_FIELD_NO_CARET;
            if (now) IUIAutomationElement_Release(now);
        } else if (ask == ASK_AFTER && element && !is_password(element)) {
            result = read_around(element, reach < MAX_UNITS ? reach : MAX_UNITS - 1, &found) ? PIPPO_FIELD_CARET : PIPPO_FIELD_NO_CARET;
        }
        AcquireSRWLockExclusive(&lock);
        // A newer request makes this answer stale.
        if (asked == ASK_NONE && ask != ASK_DROP) {
            state = result;
            if (result == PIPPO_FIELD_CARET) around = found;
        }
        ReleaseSRWLockExclusive(&lock);
        SecureZeroMemory(&found, sizeof(found));
    }
}

static void ask(int what, HWND window, uint32_t reach) {
    AcquireSRWLockExclusive(&lock);
    if (!wake) {
        wake = CreateEventW(NULL, FALSE, FALSE, NULL);
        HANDLE thread = wake ? CreateThread(NULL, 0, run, NULL, 0, NULL) : NULL;
        if (thread) CloseHandle(thread);
    }
    asked = what;
    if (window) asked_window = window;
    asked_reach = reach;
    SecureZeroMemory(&around, sizeof(around));
    state = what == ASK_DROP ? PIPPO_FIELD_GONE : PIPPO_FIELD_BUSY;
    ReleaseSRWLockExclusive(&lock);
    if (wake) SetEvent(wake);
}

void pippo_host_field_look(uint64_t hwnd) { ask(ASK_LOOK, (HWND)(uintptr_t)hwnd, 0); }
void pippo_host_field_caret(uint32_t reach) { ask(ASK_CARET, NULL, reach); }
void pippo_host_field_after(uint32_t reach) { ask(ASK_AFTER, NULL, reach); }
void pippo_host_field_drop(void) { ask(ASK_DROP, NULL, 0); }

uint32_t pippo_host_field_take(uint8_t *out, size_t cap, size_t *before, size_t *selected) {
    AcquireSRWLockExclusive(&lock);
    uint32_t result = state;
    *before = *selected = 0;
    size_t total = around.len[0] + around.len[1] + around.len[2];
    if (result == PIPPO_FIELD_CARET && total <= cap) {
        size_t at = 0;
        for (int i = 0; i < 3; i++) {
            memcpy(out + at, around.text[i], around.len[i]);
            at += around.len[i];
        }
        *before = around.len[0];
        *selected = around.len[1];
        SecureZeroMemory(&around, sizeof(around));
    }
    ReleaseSRWLockExclusive(&lock);
    return result;
}

uint32_t pippo_host_key_char(uint32_t vk, uint32_t scan, uint32_t shift) {
    BYTE keys[256] = { 0 };
    if (shift) keys[VK_SHIFT] = 0x80;
    keys[VK_CAPITAL] = (BYTE)(GetKeyState(VK_CAPITAL) & 1);
    HKL layout = GetKeyboardLayout(GetWindowThreadProcessId(GetForegroundWindow(), NULL));
    wchar_t typed[4];
    // Flag 4: leave the layout's dead-key state alone.
    int n = ToUnicodeEx(vk, scan, keys, typed, 4, 4, layout);
    return n == 1 && typed[0] >= 32 && typed[0] != 127 ? typed[0] : 0;
}