#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winhttp.h>

#include "host.h"

#define TIMEOUT_MS 10000
// Windows takes about 21 s to give up on an unreachable address and try the
// host's next one; a shorter limit fails the whole request.
#define CONNECT_MS 30000

typedef struct {
    volatile LONG cancelled;
    volatile LONG64 received;
} Transfer;

static Transfer model, update;

static void begin(Transfer *t) {
    InterlockedExchange64(&t->received, 0);
    InterlockedExchange(&t->cancelled, 0);
}

static uint64_t received(Transfer *t) { return (uint64_t)InterlockedCompareExchange64(&t->received, 0, 0); }

void pippo_host_download_begin(void) { begin(&model); }
void pippo_host_download_cancel(void) { InterlockedExchange(&model.cancelled, 1); }
uint64_t pippo_host_download_received(void) { return received(&model); }
void pippo_host_update_begin(void) { begin(&update); }
void pippo_host_update_cancel(void) { InterlockedExchange(&update.cancelled, 1); }
uint64_t pippo_host_update_received(void) { return received(&update); }

static int32_t save_body(HINTERNET request, HANDLE file, Transfer *t) {
    static _Thread_local uint8_t chunk[65536];
    for (;;) {
        DWORD got = 0, put = 0;
        if (t->cancelled) return 2;
        if (!WinHttpReadData(request, chunk, sizeof(chunk), &got)) return 1;
        if (!got) return 0;
        if (!WriteFile(file, chunk, got, &put, NULL) || put != got) return 3;
        InterlockedExchangeAdd64(&t->received, got);
    }
}

static int32_t save_location(HINTERNET request, const wchar_t *path) {
    wchar_t location[1024];
    char utf8[3072];
    DWORD size = sizeof(location), put = 0;
    if (!WinHttpQueryHeaders(request, WINHTTP_QUERY_LOCATION, NULL, location, &size, NULL)) return 5;
    int length = WideCharToMultiByte(CP_UTF8, 0, location, -1, utf8, sizeof(utf8), NULL, NULL) - 1;
    if (length < 0) return 5;
    HANDLE file = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return 3;
    int32_t result = WriteFile(file, utf8, (DWORD)length, &put, NULL) && put == (DWORD)length ? 0 : 3;
    CloseHandle(file);
    return result;
}

static int32_t fetch(HINTERNET session, const wchar_t *url, const wchar_t *path, Transfer *t, int redirect) {
    wchar_t host[256];
    URL_COMPONENTS parts = {0};
    parts.dwStructSize = sizeof(parts);
    parts.lpszHostName = host;
    parts.dwHostNameLength = 256;
    parts.dwUrlPathLength = (DWORD)-1;
    if (!WinHttpCrackUrl(url, 0, 0, &parts) || parts.nScheme != INTERNET_SCHEME_HTTPS) return 1;
    int32_t result = 1;
    HINTERNET server = WinHttpConnect(session, host, parts.nPort, 0);
    HINTERNET request = server ? WinHttpOpenRequest(server, NULL, parts.lpszUrlPath, NULL, WINHTTP_NO_REFERER,
                                                    WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE) : NULL;
    DWORD status = 0, size = sizeof(status), stay = WINHTTP_DISABLE_REDIRECTS;
    if (request && (!redirect || WinHttpSetOption(request, WINHTTP_OPTION_DISABLE_FEATURE, &stay, sizeof(stay))) &&
        WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, NULL, 0, 0, 0) &&
        WinHttpReceiveResponse(request, NULL))
        WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, NULL, &status, &size, NULL);
    if (status) result = status == 404 ? 4 : 5;
    if (redirect && status >= 300 && status < 400) result = save_location(request, path);
    if (!redirect && status == 200) {
        HANDLE file = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        result = file == INVALID_HANDLE_VALUE ? 3 : save_body(request, file, t);
        if (file != INVALID_HANDLE_VALUE) CloseHandle(file);
    }
    if (request) WinHttpCloseHandle(request);
    if (server) WinHttpCloseHandle(server);
    return result;
}

static int32_t download(const char *url, const char *path, Transfer *t, int redirect) {
    wchar_t wide_url[1024], wide_path[1024];
    if (!MultiByteToWideChar(CP_UTF8, 0, url, -1, wide_url, 1024) ||
        !MultiByteToWideChar(CP_UTF8, 0, path, -1, wide_path, 1024))
        return 1;
    HINTERNET session = WinHttpOpen(L"pippo", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, NULL, NULL, 0);
    if (!session) return 1;
    WinHttpSetTimeouts(session, TIMEOUT_MS, CONNECT_MS, TIMEOUT_MS, TIMEOUT_MS);
    int32_t result = fetch(session, wide_url, wide_path, t, redirect);
    WinHttpCloseHandle(session);
    return t->cancelled ? 2 : result;
}

int32_t pippo_host_download(const char *url, const char *path) { return download(url, path, &model, 0); }
// The Store updates a packaged pippo, so it asks GitHub for nothing: 4, not found,
// is what "nothing released" looks like.
int32_t pippo_host_update_download(const char *url, const char *path) {
    return pippo_host_packaged() ? 4 : download(url, path, &update, 0);
}
int32_t pippo_host_update_latest(const char *url, const char *path) {
    return pippo_host_packaged() ? 4 : download(url, path, &update, 1);
}
