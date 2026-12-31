#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>

#include "host.h"
#include "internal.h"

#define MAX_FORMATS 64
#define MAX_BYTES ((SIZE_T)256 * 1024 * 1024)

static SRWLOCK lock = SRWLOCK_INIT;
static struct { UINT format; HGLOBAL data; } saved[MAX_FORMATS];
static int saved_count, saved_valid;

uint32_t pippo_host_clipboard_seq(void) { return GetClipboardSequenceNumber(); }

// An owner window is required: with none, SetClipboardData fails after EmptyClipboard.
static int open_clipboard(void) {
    HWND owner = pippo_window();
    if (!owner) return 0;
    for (int i = 0; i < 20; i++) {
        if (OpenClipboard(owner)) return 1;
        Sleep(5);
    }
    return 0;
}

static HGLOBAL copy_global(const void *src, SIZE_T size) {
    HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, size ? size : 1);
    if (!g) return NULL;
    void *dst = GlobalLock(g);
    if (!dst) {
        GlobalFree(g);
        return NULL;
    }
    if (size) memcpy(dst, src, size);
    GlobalUnlock(g);
    return g;
}

static int put(UINT format, HGLOBAL g) {
    if (!g) return 0;
    if (SetClipboardData(format, g)) return 1; // the system owns g now
    GlobalFree(g);
    return 0;
}

static void exclude_from_history(void) {
    DWORD no = 0;
    const wchar_t *names[] = { L"ExcludeClipboardContentFromMonitorProcessing",
                               L"CanIncludeInClipboardHistory", L"CanUploadToCloudClipboard" };
    for (int i = 0; i < 3; i++) {
        UINT f = RegisterClipboardFormatW(names[i]);
        if (f && !IsClipboardFormatAvailable(f)) put(f, copy_global(&no, sizeof(no)));
    }
}

static void drop_saved(void) {
    for (int i = 0; i < saved_count; i++) GlobalFree(saved[i].data);
    saved_count = saved_valid = 0;
}

// 1 copied, 0 safely skipped (Windows re-synthesizes it), -1 cannot be kept
static int save_format(UINT f, SIZE_T *total) {
    if (f == CF_BITMAP || f == CF_PALETTE)
        return IsClipboardFormatAvailable(CF_DIB) || IsClipboardFormatAvailable(CF_DIBV5) ? 0 : -1;
    if (f == CF_METAFILEPICT || f == CF_ENHMETAFILE || f == CF_OWNERDISPLAY ||
        f == CF_DSPBITMAP || f == CF_DSPMETAFILEPICT || f == CF_DSPENHMETAFILE ||
        (f >= CF_PRIVATEFIRST && f <= CF_GDIOBJLAST))
        return -1;
    HANDLE h = GetClipboardData(f);
    if (!h || saved_count == MAX_FORMATS) return -1;
    SIZE_T size = GlobalSize(h);
    if (size > MAX_BYTES - *total) return -1;
    void *src = GlobalLock(h);
    if (!src) return size ? -1 : 0;
    HGLOBAL g = copy_global(src, size);
    GlobalUnlock(h);
    if (!g) return -1;
    *total += size;
    saved[saved_count].format = f;
    saved[saved_count++].data = g;
    return 1;
}

int32_t pippo_host_clipboard_snapshot(void) {
    AcquireSRWLockExclusive(&lock);
    drop_saved();
    int32_t result = -1;
    if (open_clipboard()) {
        SIZE_T total = 0;
        result = 0;
        UINT f = 0;
        while ((f = EnumClipboardFormats(f)) != 0) {
            if (save_format(f, &total) < 0) {
                result = 1;
                break;
            }
        }
        CloseClipboard();
        if (result == 0) saved_valid = 1;
        else drop_saved();
    }
    ReleaseSRWLockExclusive(&lock);
    return result;
}

static int bare_newline(const wchar_t *w, int i) { return w[i] == L'\n' && (i == 0 || w[i - 1] != L'\r'); }

// Windows text is CF_UNICODETEXT with CRLF; classic edit controls show nothing for a lone LF.
static HGLOBAL windows_text(const uint8_t *utf8, int len, int wide) {
    wchar_t *raw = HeapAlloc(GetProcessHeap(), 0, ((SIZE_T)wide + 1) * sizeof(wchar_t));
    if (!raw) return NULL;
    if (wide) MultiByteToWideChar(CP_UTF8, 0, (const char *)utf8, len, raw, wide);
    SIZE_T size = (SIZE_T)wide + 1;
    for (int i = 0; i < wide; i++) size += bare_newline(raw, i);
    HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, size * sizeof(wchar_t));
    wchar_t *w = g ? GlobalLock(g) : NULL;
    if (w) {
        SIZE_T n = 0;
        for (int i = 0; i < wide; i++) {
            if (bare_newline(raw, i)) w[n++] = L'\r';
            w[n++] = raw[i];
        }
        w[n] = 0;
        GlobalUnlock(g);
    } else if (g) {
        GlobalFree(g);
        g = NULL;
    }
    HeapFree(GetProcessHeap(), 0, raw);
    return g;
}

uint32_t pippo_host_clipboard_set(const uint8_t *utf8, size_t len) {
    if (len > 0x1000000) return 0;
    int wide = len ? MultiByteToWideChar(CP_UTF8, 0, (const char *)utf8, (int)len, NULL, 0) : 0;
    if (len && !wide) return 0;
    HGLOBAL g = windows_text(utf8, (int)len, wide);
    if (!g) return 0;

    AcquireSRWLockExclusive(&lock);
    uint32_t seq = 0;
    if (open_clipboard()) {
        int ok = 0;
        if (EmptyClipboard()) {
            exclude_from_history();
            ok = put(CF_UNICODETEXT, g);
            g = NULL; // put consumed it
        }
        CloseClipboard();
        if (ok) seq = GetClipboardSequenceNumber();
    }
    ReleaseSRWLockExclusive(&lock);
    if (g) GlobalFree(g);
    return seq;
}

int32_t pippo_host_clipboard_restore(uint32_t expected_seq) {
    AcquireSRWLockExclusive(&lock);
    int32_t result = 2;
    if (saved_valid) {
        result = -1;
        if (open_clipboard()) {
            // Checked while open, so nobody can change it in between.
            if (GetClipboardSequenceNumber() != expected_seq) {
                result = 1;
            } else if (EmptyClipboard()) {
                result = 0;
                for (int i = 0; i < saved_count; i++)
                    if (!put(saved[i].format, saved[i].data)) result = -1;
                if (saved_count) exclude_from_history(); // already in history once
                saved_count = saved_valid = 0;
            }
            CloseClipboard();
        }
        if (result == 1) drop_saved();
    }
    ReleaseSRWLockExclusive(&lock);
    return result;
}
