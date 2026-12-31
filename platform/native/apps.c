#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <initguid.h>
#include <ole2.h>
#include <shlobj.h>
#include <knownfolders.h>
#include <shlguid.h>
#include <shobjidl.h>
#include <propkey.h>
#include <appmodel.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"

#define APPS_MOST 600
#define ICON_REQUEST 256
#define ICON_KEPT 64
#define ICON_FAINT 8
#define MANIFEST_MOST (1 << 20)

typedef struct {
    char line[320];
    uint8_t *icon;
    int icon_side;
} App;

static App *apps[APPS_MOST];
static volatile LONG found, done, started;

static const wchar_t *base_name(const wchar_t *path) {
    const wchar_t *name = path;
    for (const wchar_t *at = path; *at; at++)
        if (*at == L'\\' || *at == L'/') name = at + 1;
    return name;
}

static int ends_with_exe(const wchar_t *path) {
    int len = lstrlenW(path);
    return len > 4 && lstrcmpiW(path + len - 4, L".exe") == 0;
}

static int manifest_exe(const wchar_t *folder, const char *app_id, wchar_t *out, int cap) {
    wchar_t path[1024];
    if (swprintf(path, 1024, L"%ls\\AppxManifest.xml", folder) < 0) return 0;
    HANDLE file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (file == INVALID_HANDLE_VALUE) return 0;
    DWORD size = GetFileSize(file, NULL), got = 0;
    char *text = size < MANIFEST_MOST ? calloc(1, (size_t)size + 1) : NULL;
    if (text) ReadFile(file, text, size, &got, NULL);
    CloseHandle(file);
    if (!text) return 0;
    char id[300];
    snprintf(id, sizeof(id), "Id=\"%s\"", app_id);
    int ok = 0;
    for (char *tag = strstr(text, "<Application "); tag && !ok; tag = strstr(tag + 1, "<Application ")) {
        char *end = strchr(tag, '>');
        if (!end) break;
        *end = 0;
        char *exe = strstr(tag, "Executable=\"");
        if (strstr(tag, id) && exe) {
            exe += 12;
            char *quote = strchr(exe, '"');
            if (quote)
                ok = MultiByteToWideChar(CP_UTF8, 0, exe, (int)(quote - exe), out, cap - 1);
            if (ok) out[ok] = 0;
        }
        *end = '>';
    }
    free(text);
    return ok > 0;
}

static int packaged_exe(const wchar_t *model_id, wchar_t *out, int cap) {
    const wchar_t *bang = wcschr(model_id, L'!');
    wchar_t family[256], folder[512];
    if (!bang || bang - model_id >= 256) return 0;
    lstrcpynW(family, model_id, (int)(bang - model_id) + 1);
    UINT32 count = 0, length = 0;
    FindPackagesByPackageFamily(family, PACKAGE_FILTER_HEAD, &count, NULL, &length, NULL, NULL);
    if (!count || !length) return 0;
    PWSTR *names = calloc(count, sizeof(*names));
    wchar_t *buffer = calloc(length, sizeof(*buffer));
    int ok = 0;
    if (names && buffer &&
        FindPackagesByPackageFamily(family, PACKAGE_FILTER_HEAD, &count, names, &length, buffer, NULL) == ERROR_SUCCESS) {
        UINT32 room = 512;
        char app_id[256];
        ok = GetPackagePathByFullName(names[0], &room, folder) == ERROR_SUCCESS &&
             WideCharToMultiByte(CP_UTF8, 0, bang + 1, -1, app_id, sizeof(app_id), NULL, NULL) > 0 &&
             manifest_exe(folder, app_id, out, cap);
    }
    free(names);
    free(buffer);
    return ok;
}

static int item_exe(IShellItem2 *item, wchar_t *out, int cap) {
    PWSTR text = NULL;
    int ok = 0;
    if (SUCCEEDED(IShellItem2_GetString(item, &PKEY_Link_TargetParsingPath, &text)) && text && ends_with_exe(text)) {
        lstrcpynW(out, base_name(text), cap);
        ok = 1;
    }
    CoTaskMemFree(text);
    text = NULL;
    if (!ok && SUCCEEDED(IShellItem2_GetString(item, &PKEY_AppUserModel_ID, &text)) && text) {
        wchar_t path[512];
        if (packaged_exe(text, path, 512) && ends_with_exe(path)) {
            lstrcpynW(out, base_name(path), cap);
            ok = 1;
        }
    }
    CoTaskMemFree(text);
    return ok;
}

typedef struct {
    const uint8_t *pixels;
    int width, height;
    int left, top, side;
} Picture;

static double overlap(double from, double to, int at) {
    double low = from > at ? from : at, high = to < at + 1 ? to : at + 1;
    return high > low ? high - low : 0;
}

static void sample(const Picture *p, double x, double y, double reach, uint8_t *out) {
    double sum[4] = {0}, total = 0;
    double left = x - reach / 2, right = x + reach / 2, top = y - reach / 2, bottom = y + reach / 2;
    for (int row = (int)floor(top); row < (int)ceil(bottom); row++) {
        double tall = overlap(top, bottom, row);
        for (int column = (int)floor(left); column < (int)ceil(right); column++) {
            double weight = tall * overlap(left, right, column);
            total += weight;
            if (row < 0 || column < 0 || row >= p->height || column >= p->width) continue;
            const uint8_t *pixel = p->pixels + ((size_t)row * p->width + column) * 4;
            for (int c = 0; c < 4; c++) sum[c] += weight * pixel[c];
        }
    }
    for (int c = 0; c < 4; c++) out[c] = total > 0 ? (uint8_t)(sum[c] / total + 0.5) : 0;
}

static void resample(const Picture *p, int side, uint8_t *out) {
    double step = (double)p->side / side, reach = step > 1 ? step : 1;
    for (int y = 0; y < side; y++)
        for (int x = 0; x < side; x++)
            sample(p, p->left + (x + 0.5) * step, p->top + (y + 0.5) * step, reach, out + (size_t)(y * side + x) * 4);
}

static int trim(Picture *p) {
    int left = p->width, top = p->height, right = -1, bottom = -1;
    for (int y = 0; y < p->height; y++)
        for (int x = 0; x < p->width; x++) {
            if (p->pixels[((size_t)y * p->width + x) * 4 + 3] <= ICON_FAINT) continue;
            if (x < left) left = x;
            if (x > right) right = x;
            if (y < top) top = y;
            if (y > bottom) bottom = y;
        }
    if (right < 0) return 0;
    int wide = right - left + 1, tall = bottom - top + 1;
    p->side = wide > tall ? wide : tall;
    p->left = left - (p->side - wide) / 2;
    p->top = top - (p->side - tall) / 2;
    return 1;
}

static void make_opaque_without_alpha(uint8_t *pixels, size_t bytes) {
    for (size_t at = 3; at < bytes; at += 4)
        if (pixels[at]) return;
    for (size_t at = 3; at < bytes; at += 4) pixels[at] = 255;
}

static void keep_icon(App *app, HBITMAP bitmap) {
    BITMAP shape;
    if (!GetObjectW(bitmap, sizeof(shape), &shape) || shape.bmWidth <= 0 || shape.bmHeight == 0) return;
    int width = shape.bmWidth, height = abs(shape.bmHeight);
    size_t bytes = (size_t)width * height * 4;
    uint8_t *pixels = malloc(bytes);
    if (!pixels) return;
    BITMAPINFO want = {0};
    want.bmiHeader.biSize = sizeof(want.bmiHeader);
    want.bmiHeader.biWidth = width;
    want.bmiHeader.biHeight = -height;
    want.bmiHeader.biPlanes = 1;
    want.bmiHeader.biBitCount = 32;
    HDC dc = GetDC(NULL);
    int read = GetDIBits(dc, bitmap, 0, height, pixels, &want, DIB_RGB_COLORS) == height;
    ReleaseDC(NULL, dc);
    Picture picture = {pixels, width, height, 0, 0, 0};
    if (read) make_opaque_without_alpha(pixels, bytes);
    if (read && trim(&picture)) {
        int side = picture.side < ICON_KEPT ? picture.side : ICON_KEPT;
        app->icon = malloc((size_t)side * side * 4);
        if (app->icon) {
            resample(&picture, side, app->icon);
            app->icon_side = side;
        }
    }
    free(pixels);
}

static void item_icon(IShellItem2 *item, App *app) {
    IShellItemImageFactory *factory = NULL;
    if (FAILED(IShellItem2_QueryInterface(item, &IID_IShellItemImageFactory, (void **)&factory))) return;
    HBITMAP bitmap = NULL;
    SIZE size = {ICON_REQUEST, ICON_REQUEST};
    if (SUCCEEDED(IShellItemImageFactory_GetImage(factory, size, SIIGBF_ICONONLY, &bitmap)) && bitmap) {
        keep_icon(app, bitmap);
        DeleteObject(bitmap);
    }
    IShellItemImageFactory_Release(factory);
}

static void straighten(uint8_t *rgba, int side) {
    for (size_t at = 0; at < (size_t)side * side * 4; at += 4) {
        uint8_t blue = rgba[at], alpha = rgba[at + 3];
        rgba[at] = rgba[at + 2];
        rgba[at + 2] = blue;
        for (int c = 0; c < 3 && alpha && alpha < 255; c++) {
            unsigned value = (rgba[at + c] * 255u + alpha / 2) / alpha;
            rgba[at + c] = (uint8_t)(value > 255 ? 255 : value);
        }
    }
}

static int known(const char *exe) {
    size_t len = strlen(exe);
    for (LONG at = 0; at < found; at++)
        if (_strnicmp(apps[at]->line, exe, len) == 0 && apps[at]->line[len] == '\t') return 1;
    return 0;
}

static int borrows_a_host(IShellItem2 *item, const wchar_t *exe) {
    static const wchar_t *const hosts[] = {L"cmd.exe", L"powershell.exe", L"pwsh.exe", L"explorer.exe",
                                           L"control.exe", L"rundll32.exe", L"mmc.exe", L"wscript.exe"};
    PWSTR arguments = NULL;
    int given = SUCCEEDED(IShellItem2_GetString(item, &PKEY_Link_Arguments, &arguments)) && arguments && *arguments;
    CoTaskMemFree(arguments);
    for (size_t at = 0; given && at < sizeof(hosts) / sizeof(*hosts); at++)
        if (lstrcmpiW(exe, hosts[at]) == 0) return 1;
    return 0;
}

static void add(IShellItem *shell) {
    IShellItem2 *item = NULL;
    if (FAILED(IShellItem_QueryInterface(shell, &IID_IShellItem2, (void **)&item))) return;
    PWSTR title = NULL;
    wchar_t exe[96];
    char exe8[288], name8[480];
    if (SUCCEEDED(IShellItem2_GetDisplayName(item, SIGDN_NORMALDISPLAY, &title)) && title &&
        !wcsstr(title, L"Uninstall") && item_exe(item, exe, 96) &&
        !borrows_a_host(item, exe) &&
        WideCharToMultiByte(CP_UTF8, 0, exe, -1, exe8, sizeof(exe8), NULL, NULL) > 0 &&
        WideCharToMultiByte(CP_UTF8, 0, title, -1, name8, sizeof(name8), NULL, NULL) > 0 && !known(exe8)) {
        App *app = calloc(1, sizeof(*app));
        if (app) {
            snprintf(app->line, sizeof(app->line), "%.95s\t%.200s", exe8, name8);
            item_icon(item, app);
            apps[found] = app;
            InterlockedIncrement(&found);
        }
    }
    CoTaskMemFree(title);
    IShellItem2_Release(item);
}

static DWORD WINAPI scan(LPVOID unused) {
    (void)unused;
    if (SUCCEEDED(CoInitializeEx(NULL, COINIT_APARTMENTTHREADED))) {
        IShellItem *folder = NULL;
        IEnumShellItems *items = NULL;
        if (SUCCEEDED(SHGetKnownFolderItem(&FOLDERID_AppsFolder, KF_FLAG_DEFAULT, NULL, &IID_IShellItem, (void **)&folder)) &&
            SUCCEEDED(IShellItem_BindToHandler(folder, NULL, &BHID_EnumItems, &IID_IEnumShellItems, (void **)&items))) {
            IShellItem *item = NULL;
            while (found < APPS_MOST && IEnumShellItems_Next(items, 1, &item, NULL) == S_OK) {
                add(item);
                IShellItem_Release(item);
            }
        }
        if (items) IEnumShellItems_Release(items);
        if (folder) IShellItem_Release(folder);
        CoUninitialize();
    }
    InterlockedExchange(&done, 1);
    return 0;
}

void pippo_host_apps_scan(void) {
    if (InterlockedExchange(&started, 1)) return;
    HANDLE thread = CreateThread(NULL, 0, scan, NULL, 0, NULL);
    if (thread) CloseHandle(thread);
    else InterlockedExchange(&done, 1);
}

uint32_t pippo_host_apps_done(void) { return (uint32_t)InterlockedCompareExchange(&done, 0, 0); }
uint32_t pippo_host_apps_count(void) { return (uint32_t)InterlockedCompareExchange(&found, 0, 0); }

size_t pippo_host_apps_line(uint32_t at, uint8_t *out, size_t cap) {
    if (at >= pippo_host_apps_count()) return 0;
    size_t len = strlen(apps[at]->line);
    if (len > cap) return 0;
    memcpy(out, apps[at]->line, len);
    return len;
}

uint32_t pippo_host_apps_icon(uint32_t at, uint32_t side, uint8_t *rgba, size_t cap) {
    if (at >= pippo_host_apps_count() || !apps[at]->icon || !side || side > ICON_KEPT || cap < (size_t)side * side * 4)
        return 0;
    Picture kept = {apps[at]->icon, apps[at]->icon_side, apps[at]->icon_side, 0, 0, apps[at]->icon_side};
    resample(&kept, (int)side, rgba);
    straighten(rgba, (int)side);
    return side;
}
