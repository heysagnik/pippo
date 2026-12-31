#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winhttp.h>
#include <winsock2.h>
#include <bcrypt.h>
#include <stdio.h>
#include <stdlib.h>

#include "host.h"
#include "internal.h"

#define SLOTS 2
#define COMMAND_MOST 4096

typedef struct {
    HANDLE process;
    uint16_t port;
} Server;

static Server servers[SLOTS];
static HANDLE job;
static wchar_t key[33];

static int widen(const char *text, wchar_t *out, int cap) { return MultiByteToWideChar(CP_UTF8, 0, text, -1, out, cap); }

uint32_t pippo_host_file_sha256(const char *path, uint8_t *out, size_t cap) {
    wchar_t wide[1024];
    if (cap < 32 || !widen(path, wide, 1024)) return 0;
    HANDLE file = CreateFileW(wide, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    if (file == INVALID_HANDLE_VALUE) return 0;
    BCRYPT_ALG_HANDLE algorithm = NULL;
    BCRYPT_HASH_HANDLE hash = NULL;
    uint8_t *chunk = malloc(1 << 20);
    DWORD got = 0;
    int ok = chunk && !BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, NULL, 0) &&
             !BCryptCreateHash(algorithm, &hash, NULL, 0, NULL, 0, 0);
    while (ok && (ok = ReadFile(file, chunk, 1 << 20, &got, NULL)) && got)
        ok = !BCryptHashData(hash, chunk, got, 0);
    ok = ok && !BCryptFinishHash(hash, out, 32, 0);
    if (hash) BCryptDestroyHash(hash);
    if (algorithm) BCryptCloseAlgorithmProvider(algorithm, 0);
    free(chunk);
    CloseHandle(file);
    return (uint32_t)ok;
}

HANDLE pippo_spawn(wchar_t *command, const wchar_t *folder, HANDLE in, HANDLE out) {
    STARTUPINFOW startup = {0};
    PROCESS_INFORMATION made = {0};
    startup.cb = sizeof(startup);
    if (in) {
        startup.dwFlags = STARTF_USESTDHANDLES;
        startup.hStdInput = in;
        startup.hStdOutput = out;
    }
    if (!job) {
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits = {0};
        limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        job = CreateJobObjectW(NULL, NULL);
        if (job) SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof(limits));
    }
    if (!CreateProcessW(NULL, command, NULL, NULL, in != NULL, CREATE_NO_WINDOW | CREATE_SUSPENDED, NULL, folder, &startup, &made))
        return NULL;
    if (job) AssignProcessToJobObject(job, made.hProcess);
    ResumeThread(made.hThread);
    CloseHandle(made.hThread);
    return made.hProcess;
}

uint32_t pippo_host_unpack(const char *archive, const char *folder) {
    wchar_t from[1024], into[1024], system[MAX_PATH], command[COMMAND_MOST];
    if (!widen(archive, from, 1024) || !widen(folder, into, 1024) || !GetSystemDirectoryW(system, MAX_PATH)) return 0;
    CreateDirectoryW(into, NULL);
    if (swprintf(command, COMMAND_MOST, L"\"%ls\\tar.exe\" -xf \"%ls\" -C \"%ls\"", system, from, into) < 0) return 0;
    HANDLE process = pippo_spawn(command, into, NULL, NULL);
    if (!process) return 0;
    DWORD code = 1;
    if (WaitForSingleObject(process, 120000) == WAIT_OBJECT_0) GetExitCodeProcess(process, &code);
    CloseHandle(process);
    return code == 0;
}

static uint16_t free_port(void) {
    WSADATA data;
    if (WSAStartup(MAKEWORD(2, 2), &data)) return 0;
    uint16_t port = 0;
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    struct sockaddr_in address = {0};
    int length = sizeof(address);
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (s != INVALID_SOCKET && !bind(s, (struct sockaddr *)&address, sizeof(address)) &&
        !getsockname(s, (struct sockaddr *)&address, &length))
        port = ntohs(address.sin_port);
    if (s != INVALID_SOCKET) closesocket(s);
    WSACleanup();
    return port;
}

static void make_key(void) {
    uint8_t random[16];
    if (key[0] || BCryptGenRandom(NULL, random, sizeof(random), BCRYPT_USE_SYSTEM_PREFERRED_RNG)) return;
    for (int i = 0; i < 16; i++) swprintf(key + 2 * i, 3, L"%02x", random[i]);
}

void pippo_host_server_stop(uint32_t slot) {
    if (slot >= SLOTS || !servers[slot].process) return;
    TerminateProcess(servers[slot].process, 0);
    WaitForSingleObject(servers[slot].process, 5000);
    CloseHandle(servers[slot].process);
    servers[slot].process = NULL;
}

uint32_t pippo_host_server_start(uint32_t slot, const char *program, const char *arguments) {
    wchar_t exe[1024], rest[2048], command[COMMAND_MOST], folder[1024];
    if (slot >= SLOTS || !widen(program, exe, 1024) || !widen(arguments, rest, 2048)) return 0;
    pippo_host_server_stop(slot);
    make_key();
    SetEnvironmentVariableW(L"LLAMA_API_KEY", key);
    uint16_t port = free_port();
    if (!port || swprintf(command, COMMAND_MOST, L"\"%ls\" %ls --host 127.0.0.1 --port %u", exe, rest, port) < 0) return 0;
    lstrcpynW(folder, exe, 1024);
    for (int at = lstrlenW(folder); at > 0; at--)
        if (folder[at] == L'\\' || folder[at] == L'/') {
            folder[at] = 0;
            break;
        }
    servers[slot].process = pippo_spawn(command, folder, NULL, NULL);
    servers[slot].port = port;
    return servers[slot].process != NULL;
}

uint32_t pippo_host_server_alive(uint32_t slot) {
    return slot < SLOTS && servers[slot].process && WaitForSingleObject(servers[slot].process, 0) == WAIT_TIMEOUT;
}

static size_t exchange(HINTERNET request, const uint8_t *body, size_t len, const wchar_t *headers, uint8_t *out, size_t cap) {
    DWORD status = 0, size = sizeof(status);
    if (!WinHttpSendRequest(request, headers, (DWORD)-1, (LPVOID)body, (DWORD)len, (DWORD)len, 0) ||
        !WinHttpReceiveResponse(request, NULL) ||
        !WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, NULL, &status, &size, NULL) ||
        status != 200)
        return 0;
    size_t total = 0;
    DWORD got = 0;
    while (total < cap && WinHttpReadData(request, out + total, (DWORD)(cap - total), &got) && got) total += got;
    return total < cap ? total : 0;
}

size_t pippo_host_server_request(uint32_t slot, const char *path, const char *content_type, const uint8_t *body,
                                 size_t len, uint8_t *out, size_t cap, uint32_t timeout_ms) {
    if (!pippo_host_server_alive(slot)) return 0;
    wchar_t where[256], type[256], headers[512];
    if (!widen(path, where, 256) || !widen(content_type, type, 256) ||
        swprintf(headers, 512, L"Authorization: Bearer %ls\r\nContent-Type: %ls", key, type) < 0)
        return 0;
    size_t total = 0;
    HINTERNET session = WinHttpOpen(L"pippo", WINHTTP_ACCESS_TYPE_NO_PROXY, NULL, NULL, 0);
    HINTERNET server = session ? WinHttpConnect(session, L"127.0.0.1", servers[slot].port, 0) : NULL;
    HINTERNET request = server ? WinHttpOpenRequest(server, len ? L"POST" : L"GET", where, NULL, WINHTTP_NO_REFERER,
                                                    WINHTTP_DEFAULT_ACCEPT_TYPES, 0) : NULL;
    if (request) {
        WinHttpSetTimeouts(session, (int)timeout_ms, (int)timeout_ms, (int)timeout_ms, (int)timeout_ms);
        WinHttpSetOption(request, WINHTTP_OPTION_RECEIVE_RESPONSE_TIMEOUT, &timeout_ms, sizeof(timeout_ms));
        total = exchange(request, body, len, headers, out, cap);
    }
    if (request) WinHttpCloseHandle(request);
    if (server) WinHttpCloseHandle(server);
    if (session) WinHttpCloseHandle(session);
    return total;
}
