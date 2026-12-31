#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "internal.h"
#include "transcribe_api.h"

#define WORKER_FLAG L"--speech-worker"
#define MOST_SAMPLES (16000u * 60u * 30u)
#define SAMPLE_RATE 16000u
#define LOAD_MS 60000u
#define COMMAND_MOST 4096

typedef struct {
    HANDLE process;
    HANDLE to;
    HANDLE from;
    int ready;
} Worker;

static Worker worker;

static int widen(const char *text, wchar_t *out, int cap) { return MultiByteToWideChar(CP_UTF8, 0, text, -1, out, cap); }

static int write_all(HANDLE pipe, const void *data, size_t len) {
    const uint8_t *at = data;
    while (len) {
        DWORD put = 0;
        if (!WriteFile(pipe, at, (DWORD)len, &put, NULL) || !put) return 0;
        at += put;
        len -= put;
    }
    return 1;
}

static int read_all(HANDLE pipe, void *data, size_t len) {
    uint8_t *at = data;
    while (len) {
        DWORD got = 0;
        if (!ReadFile(pipe, at, (DWORD)len, &got, NULL) || !got) return 0;
        at += got;
        len -= got;
    }
    return 1;
}

static int read_within(void *data, size_t len, uint64_t until) {
    uint8_t *at = data;
    while (len) {
        DWORD ready = 0;
        if (!PeekNamedPipe(worker.from, NULL, 0, NULL, &ready, NULL)) return 0;
        if (!ready) {
            if (GetTickCount64() >= until || WaitForSingleObject(worker.process, 0) != WAIT_TIMEOUT) return 0;
            Sleep(2);
            continue;
        }
        DWORD got = 0;
        if (!ReadFile(worker.from, at, ready < len ? ready : (DWORD)len, &got, NULL) || !got) return 0;
        at += got;
        len -= got;
    }
    return 1;
}

void pippo_host_worker_stop(void) {
    if (!worker.process) return;
    TerminateProcess(worker.process, 0);
    WaitForSingleObject(worker.process, 5000);
    CloseHandle(worker.process);
    CloseHandle(worker.to);
    CloseHandle(worker.from);
    memset(&worker, 0, sizeof(worker));
}

uint32_t pippo_host_worker_alive(void) {
    return worker.process && WaitForSingleObject(worker.process, 0) == WAIT_TIMEOUT;
}

static int pipe_pair(HANDLE *read, HANDLE *write, int child_reads) {
    SECURITY_ATTRIBUTES inherit = {sizeof(inherit), NULL, TRUE};
    if (!CreatePipe(read, write, &inherit, 1 << 20)) return 0;
    return SetHandleInformation(child_reads ? *write : *read, HANDLE_FLAG_INHERIT, 0);
}

uint32_t pippo_host_worker_start(const char *runtime, const char *model, uint32_t gpu, uint32_t threads) {
    wchar_t exe[1024], folder[1024], file[1024], command[COMMAND_MOST];
    HANDLE child_in = NULL, child_out = NULL;
    pippo_host_worker_stop();
    if (!GetModuleFileNameW(NULL, exe, 1024) || !widen(runtime, folder, 1024) || !widen(model, file, 1024)) return 0;
    if (swprintf(command, COMMAND_MOST, L"\"%ls\" %ls \"%ls\" \"%ls\" %u %u", exe, WORKER_FLAG, folder, file, gpu,
                 threads) < 0)
        return 0;
    Worker made = {0};
    if (!pipe_pair(&child_in, &made.to, 1) || !pipe_pair(&made.from, &child_out, 0)) return 0;
    made.process = pippo_spawn(command, folder, child_in, child_out);
    CloseHandle(child_in);
    CloseHandle(child_out);
    if (!made.process) {
        CloseHandle(made.to);
        CloseHandle(made.from);
        return 0;
    }
    worker = made;
    return 1;
}

uint32_t pippo_host_worker_ready(void) {
    if (!pippo_host_worker_alive()) return 0;
    if (worker.ready) return 1;
    uint32_t status = 1;
    worker.ready = read_within(&status, sizeof(status), GetTickCount64() + LOAD_MS) && status == 0;
    if (!worker.ready) pippo_host_worker_stop();
    return worker.ready;
}

size_t pippo_host_worker_hear(const float *audio, size_t samples, uint8_t *out, size_t cap, uint32_t timeout_ms) {
    uint32_t head = (uint32_t)samples, status = 1, len = 0;
    if (!samples || samples > MOST_SAMPLES || !pippo_host_worker_ready()) return 0;
    uint64_t until = GetTickCount64() + timeout_ms;
    if (write_all(worker.to, &head, sizeof(head)) && write_all(worker.to, audio, samples * sizeof(float)) &&
        read_within(&status, sizeof(status), until) && read_within(&len, sizeof(len), until) && !status && len < cap &&
        read_within(out, len, until)) {
        out[len] = '\n';
        return (size_t)len + 1;
    }
    pippo_host_worker_stop();
    return 0;
}

typedef struct {
    struct transcribe_session *session;
    TranscribeApi api;
} Loaded;

static int resolve(HMODULE library, TranscribeApi *api) {
#define TAKE(name) \
    if (!(*(void **)&api->name = (void *)GetProcAddress(library, "transcribe_" #name))) return 0;
    TRANSCRIBE_FUNCTIONS(TAKE)
#undef TAKE
    return 1;
}

static int open_api(const wchar_t *folder, TranscribeApi *api) {
    wchar_t path[1024];
    char utf8[2048];
    if (swprintf(path, 1024, L"%ls\\transcribe.dll", folder) < 0) return 0;
    HMODULE library = LoadLibraryExW(path, NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (!library || !resolve(library, api)) return 0;
    if (!WideCharToMultiByte(CP_UTF8, 0, folder, -1, utf8, sizeof(utf8), NULL, NULL)) return 0;
    return api->init_backends(utf8) == 0;
}

static transcribe_device_t graphics_device(const TranscribeApi *api) {
    transcribe_device_t found = NULL;
    for (int at = 0; at < api->device_count(); at++) {
        struct transcribe_device_info info;
        api->device_info_init(&info);
        transcribe_device_t device = api->device_get(at);
        if (api->device_get_info(device, &info)) continue;
        if (info.device_type == TRANSCRIBE_DEVICE_TYPE_GPU) return device;
        if (info.device_type == TRANSCRIBE_DEVICE_TYPE_IGPU && !found) found = device;
    }
    return found;
}

static int load(Loaded *loaded, const wchar_t *model, int gpu, int threads) {
    char utf8[2048];
    const TranscribeApi *api = &loaded->api;
    struct transcribe_model_load_params from;
    struct transcribe_session_params use;
    if (!WideCharToMultiByte(CP_UTF8, 0, model, -1, utf8, sizeof(utf8), NULL, NULL)) return 0;
    api->model_load_params_init(&from);
    api->session_params_init(&use);
    from.backend = gpu ? TRANSCRIBE_BACKEND_VULKAN : TRANSCRIBE_BACKEND_CPU;
    if (gpu && !(from.device = graphics_device(api))) return 0;
    use.n_threads = threads;
    return api->open(utf8, &from, &use, &loaded->session) == 0;
}

static const char *run(const Loaded *loaded, const float *audio, int samples) {
    struct transcribe_run_params params;
    loaded->api.run_params_init(&params);
    params.timestamps = TRANSCRIBE_TIMESTAMPS_NONE;
    if (loaded->api.run(loaded->session, audio, samples, &params)) return NULL;
    return loaded->api.full_text(loaded->session);
}

static void warm(const Loaded *loaded) {
    float *noise = malloc(SAMPLE_RATE * sizeof(float));
    if (!noise) return;
    uint32_t seed = 1;
    for (uint32_t at = 0; at < SAMPLE_RATE; at++) {
        seed = seed * 1103515245u + 12345u;
        noise[at] = ((float)(seed >> 16 & 0x7fff) / 32768.0f - 0.5f) * 0.01f;
    }
    run(loaded, noise, (int)SAMPLE_RATE);
    free(noise);
}

static int answer(const Loaded *loaded, HANDLE in, HANDLE out) {
    uint32_t samples = 0;
    if (!read_all(in, &samples, sizeof(samples)) || !samples || samples > MOST_SAMPLES) return 0;
    float *audio = malloc(samples * sizeof(float));
    if (!audio || !read_all(in, audio, samples * sizeof(float))) {
        free(audio);
        return 0;
    }
    const char *text = run(loaded, audio, (int)samples);
    uint32_t status = text == NULL, len = text ? (uint32_t)strlen(text) : 0;
    int sent = write_all(out, &status, sizeof(status)) && write_all(out, &len, sizeof(len)) &&
               (!len || write_all(out, text, len));
    free(audio);
    return sent;
}

static void serve(wchar_t **words) {
    HANDLE in = GetStdHandle(STD_INPUT_HANDLE), out = GetStdHandle(STD_OUTPUT_HANDLE);
    static Loaded loaded;
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    uint32_t status = !(open_api(words[2], &loaded.api) && load(&loaded, words[3], _wtoi(words[4]), _wtoi(words[5])));
    if (!status) warm(&loaded);
    if (!write_all(out, &status, sizeof(status)) || status) return;
    while (answer(&loaded, in, out)) {
    }
}

uint32_t pippo_host_worker_serve(void) {
    int count = 0;
    wchar_t **words = CommandLineToArgvW(GetCommandLineW(), &count);
    if (!words || count != 6 || wcscmp(words[1], WORKER_FLAG)) {
        LocalFree(words);
        return 0;
    }
    serve(words);
    TerminateProcess(GetCurrentProcess(), 0);
    return 1;
}
