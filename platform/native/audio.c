// The dictation sounds, and other apps' volume while dictating. One thread does
// both, so nothing that waits for a device holds up the keyboard or the window.
#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#include <windows.h>
#include <mmsystem.h>
#include <objbase.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <audiopolicy.h>
#include <math.h>
#include <string.h>

#include "host.h"
#include "internal.h"

static const GUID iid_manager = {0x77AA99A0, 0x1BD6, 0x484F, {0x8B, 0xC7, 0x2C, 0x65, 0x4C, 0x9A, 0x9B, 0x6F}};
static const GUID iid_control2 = {0xBFB7FF88, 0x7239, 0x4FC9, {0x8F, 0xA2, 0x07, 0xC9, 0x50, 0xBE, 0x9C, 0x6D}};
static const GUID iid_volume = {0x87CE5498, 0x68D6, 0x44E5, {0x92, 0x15, 0x6D, 0xA4, 0x7E, 0xF8, 0x83, 0xD8}};

// Sounds, made here: a pair of notes, or one sliding note, that rises when
// dictation starts and falls when it ends.

#define RATE 44100
#define SAMPLES (RATE / 2)

typedef struct {
    double low, high;       // Hz
    double gap;             // seconds between the notes; 0 slides from one to the other
    double fade;            // seconds until a note is a third as loud
    double overtone, share; // a second partial, and how loud it is
} Sound;

static const Sound sounds[] = {
    {659.3, 987.8, 0.075, 0.110, 2.0, 0.18},  // Chime
    {523.3, 784.0, 0.080, 0.045, 3.93, 0.35}, // Wood
    {440.0, 880.0, 0.0, 0.050, 2.0, 0.05},    // Drop
    {1500.0, 2100.0, 0.050, 0.008, 2.7, 0.4}, // Tick
};

static uint8_t wave[44 + SAMPLES * 2];

static void put(size_t at, uint32_t value, int bytes) {
    for (int i = 0; i < bytes; i++) wave[at + i] = (uint8_t)(value >> (8 * i));
}

static double note(const Sound *s, double hz, double t) {
    if (t < 0) return 0;
    double rise = t < 0.003 ? t / 0.003 : 1; // no click at the start
    double w = 2 * 3.14159265358979 * t * hz;
    return rise * (exp(-t / s->fade) * sin(w) + s->share * exp(-2.5 * t / s->fade) * sin(w * s->overtone));
}

static void play(LONG request) { // kind, whether it is the ending one, percent
    const Sound *s = &sounds[(request >> 16 & 0xff) % (sizeof(sounds) / sizeof(sounds[0]))];
    int ending = request >> 8 & 1;
    double loud = (request & 0x7f) / 100.0;
    double first = ending ? s->high : s->low, second = ending ? s->low : s->high;
    PlaySoundW(NULL, NULL, 0); // lets go of the buffer
    memcpy(wave, "RIFF", 4);
    put(4, sizeof(wave) - 8, 4);
    memcpy(wave + 8, "WAVEfmt ", 8);
    put(16, 16, 4);
    put(20, 1, 2);
    put(22, 1, 2);
    put(24, RATE, 4);
    put(28, RATE * 2, 4);
    put(32, 2, 2);
    put(34, 16, 2);
    memcpy(wave + 36, "data", 4);
    put(40, SAMPLES * 2, 4);
    double phase = 0;
    for (int i = 0; i < SAMPLES; i++) {
        double t = (double)i / RATE, v;
        if (s->gap > 0) {
            v = 0.6 * note(s, first, t) + 0.8 * note(s, second, t - s->gap);
        } else {
            double along = t < 0.09 ? t / 0.09 : 1;
            phase += 2 * 3.14159265358979 * (first + (second - first) * along) / RATE;
            v = (t < 0.004 ? t / 0.004 : 1) * (t < 0.06 ? 1 : exp(-(t - 0.06) / s->fade)) * sin(phase);
        }
        put(44 + (size_t)i * 2, (uint32_t)(int32_t)(v * loud * loud * 0.55 * 32767), 2);
    }
    PlaySoundW((LPCWSTR)wave, NULL, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
}

// Other apps' volume. Windows remembers an app's volume, so what is changed is
// written to a file first and put back from it if pippo ends without doing so.

#define APPS 64
#define STEP_MS 15

typedef struct {
    wchar_t id[400]; // the session's identifier, the same after its app restarts
    float volume;    // before
    float lowered;   // what it was set to
    int32_t muted;   // 1 if it was muted here instead
} Change;

static Change changes[APPS];
static uint32_t change_count;
static ISimpleAudioVolume *held[APPS]; // the live session of each change, or NULL
static wchar_t file_path[MAX_PATH];

static void save_changes(void) {
    if (!change_count) {
        DeleteFileW(file_path);
        return;
    }
    HANDLE f = CreateFileW(file_path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return;
    DWORD wrote;
    WriteFile(f, changes, change_count * sizeof(Change), &wrote, NULL);
    FlushFileBuffers(f);
    CloseHandle(f);
}

static void load_changes(void) {
    HANDLE f = CreateFileW(file_path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return;
    DWORD got = 0;
    if (ReadFile(f, changes, sizeof(changes), &got, NULL)) change_count = got / sizeof(Change);
    for (uint32_t i = 0; i < change_count; i++) changes[i].id[399] = 0;
    CloseHandle(f);
}

// Calls fn for each app playing or able to play on the default output, pippo aside.
static void each_app(void (*fn)(const wchar_t *id, ISimpleAudioVolume *volume, void *ctx), void *ctx) {
    IMMDeviceEnumerator *en = NULL;
    IMMDevice *dev = NULL;
    IAudioSessionManager2 *manager = NULL;
    IAudioSessionEnumerator *list = NULL;
    int count = 0;
    if (SUCCEEDED(CoCreateInstance(&pippo_clsid_enumerator, NULL, CLSCTX_ALL, &pippo_iid_enumerator, (void **)&en)) &&
        SUCCEEDED(IMMDeviceEnumerator_GetDefaultAudioEndpoint(en, eRender, eMultimedia, &dev)) &&
        SUCCEEDED(IMMDevice_Activate(dev, &iid_manager, CLSCTX_ALL, NULL, (void **)&manager)) &&
        SUCCEEDED(IAudioSessionManager2_GetSessionEnumerator(manager, &list)))
        IAudioSessionEnumerator_GetCount(list, &count);
    for (int i = 0; i < count; i++) {
        IAudioSessionControl *control = NULL;
        IAudioSessionControl2 *control2 = NULL;
        ISimpleAudioVolume *volume = NULL;
        wchar_t *id = NULL;
        DWORD pid = 0;
        if (SUCCEEDED(IAudioSessionEnumerator_GetSession(list, i, &control)) &&
            SUCCEEDED(IAudioSessionControl_QueryInterface(control, &iid_control2, (void **)&control2)) &&
            SUCCEEDED(IAudioSessionControl2_GetProcessId(control2, &pid)) && pid != GetCurrentProcessId() &&
            SUCCEEDED(IAudioSessionControl2_GetSessionIdentifier(control2, &id)) && id && lstrlenW(id) < 400 &&
            SUCCEEDED(IAudioSessionControl_QueryInterface(control, &iid_volume, (void **)&volume)))
            fn(id, volume, ctx);
        CoTaskMemFree(id);
        if (volume) ISimpleAudioVolume_Release(volume);
        if (control2) IAudioSessionControl2_Release(control2);
        if (control) IAudioSessionControl_Release(control);
    }
    if (list) IAudioSessionEnumerator_Release(list);
    if (manager) IAudioSessionManager2_Release(manager);
    if (dev) IMMDevice_Release(dev);
    if (en) IMMDeviceEnumerator_Release(en);
}

static void put_back(const Change *c, ISimpleAudioVolume *volume, float part) {
    float now = 0;
    BOOL muted = FALSE;
    if (c->muted) {
        if (SUCCEEDED(ISimpleAudioVolume_GetMute(volume, &muted)) && muted) ISimpleAudioVolume_SetMute(volume, FALSE, NULL);
    } else if (part < 1 || (SUCCEEDED(ISimpleAudioVolume_GetMasterVolume(volume, &now)) && now < c->volume)) {
        ISimpleAudioVolume_SetMasterVolume(volume, c->lowered + (c->volume - c->lowered) * part, NULL);
    }
}

// Left over from a pippo that was killed: put back what is running now, and
// keep the rest for when it is.
static void recover_one(const wchar_t *id, ISimpleAudioVolume *volume, void *found) {
    for (uint32_t i = 0; i < change_count; i++)
        if (lstrcmpW(changes[i].id, id) == 0) {
            put_back(&changes[i], volume, 1);
            ((uint8_t *)found)[i] = 1;
        }
}

static void recover(void) {
    uint8_t found[APPS] = {0};
    if (!change_count) return;
    each_app(recover_one, found);
    uint32_t kept = 0;
    for (uint32_t i = 0; i < change_count; i++)
        if (!found[i]) changes[kept++] = changes[i];
    change_count = kept;
    save_changes();
}

typedef struct { int mute; float part; } Want;

static void note_app(const wchar_t *id, ISimpleAudioVolume *volume, void *ctx) {
    const Want *want = ctx;
    float now = 0;
    BOOL muted = FALSE;
    if (change_count == APPS || FAILED(ISimpleAudioVolume_GetMasterVolume(volume, &now)) ||
        FAILED(ISimpleAudioVolume_GetMute(volume, &muted)) || muted || (!want->mute && now <= 0))
        return;
    Change *c = &changes[change_count];
    memset(c, 0, sizeof(*c));
    lstrcpynW(c->id, id, 400);
    c->volume = now;
    c->lowered = now * want->part;
    c->muted = want->mute;
    ISimpleAudioVolume_AddRef(volume);
    held[change_count++] = volume;
}

static void quieten(const Want *want) {
    each_app(note_app, (void *)want);
    save_changes();
    for (int step = 1; step <= 8; step++) {
        for (uint32_t i = 0; i < change_count; i++) {
            if (!held[i]) continue;
            if (changes[i].muted) {
                if (step == 1) ISimpleAudioVolume_SetMute(held[i], TRUE, NULL);
            } else {
                float along = step / 8.0f;
                ISimpleAudioVolume_SetMasterVolume(held[i], changes[i].volume + (changes[i].lowered - changes[i].volume) * along, NULL);
            }
        }
        if (want->mute) break;
        Sleep(STEP_MS);
    }
}

static void restore(int slowly) {
    for (int step = slowly ? 1 : 16; step <= 16; step++) {
        for (uint32_t i = 0; i < change_count; i++)
            if (held[i] && (!changes[i].muted || step == 16)) put_back(&changes[i], held[i], step / 16.0f);
        if (step < 16) Sleep(STEP_MS);
    }
    uint32_t kept = 0;
    for (uint32_t i = 0; i < change_count; i++) {
        if (held[i]) {
            ISimpleAudioVolume_Release(held[i]);
            held[i] = NULL;
        } else {
            changes[kept++] = changes[i];
        }
    }
    change_count = kept;
    save_changes();
}

static HANDLE thread, wake;
static volatile LONG wanted, sound_request, ending;

static DWORD WINAPI audio_main(LPVOID unused) {
    (void)unused;
    HRESULT co = CoInitializeEx(NULL, COINIT_MULTITHREADED);
    LONG now = 0;
    load_changes();
    recover();
    for (;;) {
        WaitForSingleObject(wake, INFINITE);
        LONG sound = InterlockedExchange(&sound_request, 0);
        if (sound) play(sound);
        int last = InterlockedCompareExchange(&ending, 0, 0);
        LONG next = last ? 0 : InterlockedCompareExchange(&wanted, 0, 0);
        if (next != now) {
            if (now) restore(!next && !last);
            if (next) {
                Want want = { next == 0x200, (next & 0x7f) / 100.0f };
                recover();
                quieten(&want);
            }
            now = next;
        }
        if (last) break;
    }
    PlaySoundW(NULL, NULL, 0);
    if (SUCCEEDED(co)) CoUninitialize();
    return 0;
}

void pippo_host_audio_start(const char *file) {
    if (thread || !MultiByteToWideChar(CP_UTF8, 0, file, -1, file_path, MAX_PATH)) return;
    InterlockedExchange(&ending, 0);
    InterlockedExchange(&wanted, 0);
    wake = CreateEventW(NULL, FALSE, FALSE, NULL);
    thread = wake ? CreateThread(NULL, 0, audio_main, NULL, 0, NULL) : NULL;
}

void pippo_host_audio_stop(void) {
    if (!thread) return;
    InterlockedExchange(&ending, 1);
    SetEvent(wake);
    WaitForSingleObject(thread, INFINITE);
    CloseHandle(thread);
    CloseHandle(wake);
    thread = NULL;
}

void pippo_host_sound(uint32_t kind, uint32_t is_ending, uint32_t percent) {
    if (!thread || !percent) return;
    InterlockedExchange(&sound_request, 1 << 24 | (LONG)(kind & 0xff) << 16 | (is_ending ? 1 << 8 : 0) | (LONG)(percent > 100 ? 100 : percent));
    SetEvent(wake);
}

void pippo_host_quiet(uint32_t mode, uint32_t percent) {
    if (!thread) return;
    LONG want = mode == 0 ? 0 : mode == 2 ? 0x200 : 0x100 | (LONG)(percent > 100 ? 100 : percent);
    InterlockedExchange(&wanted, want);
    SetEvent(wake);
}

static int clip_mode(void) {
    wchar_t mode[32];
    if (mciSendStringW(L"status clip mode", mode, 32, NULL) != 0) return 0;
    if (lstrcmpW(mode, L"playing") == 0) return 1;
    return lstrcmpW(mode, L"paused") == 0 ? 2 : 0;
}

void pippo_host_clip_stop(void) { mciSendStringW(L"close clip", NULL, 0, NULL); }

uint32_t pippo_host_clip_state(void) {
    int mode = clip_mode();
    if (!mode) pippo_host_clip_stop();
    return (uint32_t)mode;
}

void pippo_host_clip_pause(uint32_t paused) {
    mciSendStringW(paused ? L"pause clip" : L"resume clip", NULL, 0, NULL);
}

void pippo_host_clip_play(const uint8_t *utf8, size_t len) {
    wchar_t path[1024], command[1100];
    int n = MultiByteToWideChar(CP_UTF8, 0, (const char *)utf8, (int)len, path, 1023);
    if (n <= 0) return;
    path[n] = 0;
    for (wchar_t *c = path; *c; c++)
        if (*c == L'/') *c = L'\\';
    pippo_host_clip_stop();
    wsprintfW(command, L"open \"%.1000s\" type waveaudio alias clip", path);
    if (mciSendStringW(command, NULL, 0, NULL) == 0) mciSendStringW(L"play clip", NULL, 0, NULL);
}
