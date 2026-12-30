// WASAPI shared-mode capture, converted by Windows to 16 kHz mono float.
#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#include <windows.h>
#include <objbase.h>
#include <mmreg.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <math.h>
#include <propsys.h>
#include <string.h>

#include "host.h"
#include "internal.h"

#define RATE 16000
#define RING (RATE * 30)

const GUID pippo_clsid_enumerator =
    {0xBCDE0395, 0xE52F, 0x467C, {0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E}};
const GUID pippo_iid_enumerator =
    {0xA95664D2, 0x9614, 0x4F35, {0xA7, 0x46, 0xDE, 0x8D, 0xB6, 0x36, 0x17, 0xE6}};
static const GUID iid_client =
    {0x1CB9AD4C, 0xDBFA, 0x4C32, {0xB1, 0x78, 0xC2, 0xF5, 0x68, 0xA7, 0x03, 0xB2}};
static const GUID iid_capture =
    {0xC8ADBD64, 0xE71E, 0x48A0, {0xA4, 0xDE, 0x18, 0x5C, 0x39, 0x5C, 0xD3, 0x17}};

static const PROPERTYKEY key_name = {{0xA45C254E, 0xDF1C, 0x4EFD, {0x80, 0x20, 0x67, 0xD1, 0x46, 0xA8, 0x50, 0xE0}}, 14};
static const PROPERTYKEY key_bus = {{0xA45C254E, 0xDF1C, 0x4EFD, {0x80, 0x20, 0x67, 0xD1, 0x46, 0xA8, 0x50, 0xE0}}, 24};

static SRWLOCK control = SRWLOCK_INIT; // starting and stopping the thread
static HANDLE thread, stop_event, retry_event;
static volatile LONG state;
static volatile LONG recording; // whether what is heard is kept
static LONG keep;
static volatile LONG level_bits; // the level as a float
static SRWLOCK choice_lock = SRWLOCK_INIT;
static wchar_t chosen[512];
static uint32_t avoid_bluetooth;
static SRWLOCK lock = SRWLOCK_INIT;
static float ring[RING];
static size_t ring_head, ring_len;
static uint64_t last_ms;

static void push(const float *src, size_t n) { // src NULL means silence
    union { float f; LONG bits; } level = { 0 };
    for (size_t i = 0; src && i < n; i++) level.f += src[i] * src[i];
    if (n) level.f = sqrtf(level.f / n);
    InterlockedExchange(&level_bits, level.bits);
    AcquireSRWLockExclusive(&lock);
    for (size_t i = 0; recording && i < n; i++) {
        if (ring_len == RING) {
            ring_head = (ring_head + 1) % RING;
            ring_len--;
        }
        ring[(ring_head + ring_len++) % RING] = src ? src[i] : 0.0f;
    }
    last_ms = GetTickCount64();
    ReleaseSRWLockExclusive(&lock);
}

// A text property of a device; empty if it has none.
static void device_text(IMMDevice *dev, const PROPERTYKEY *key, wchar_t *out, int cap) {
    IPropertyStore *store = NULL;
    PROPVARIANT value;
    PropVariantInit(&value);
    out[0] = 0;
    if (SUCCEEDED(IMMDevice_OpenPropertyStore(dev, STGM_READ, &store)) &&
        SUCCEEDED(IPropertyStore_GetValue(store, key, &value)) && value.vt == VT_LPWSTR)
        lstrcpynW(out, value.pwszVal, cap);
    PropVariantClear(&value);
    if (store) IPropertyStore_Release(store);
}

static int is_bluetooth(IMMDevice *dev) { // BTHENUM, BTHHFENUM or BTHLEENUM
    wchar_t bus[32];
    device_text(dev, &key_bus, bus, 32);
    return bus[0] == L'B' && bus[1] == L'T' && bus[2] == L'H';
}

// The connected microphones; NULL if they cannot be listed.
static IMMDeviceCollection *connected(IMMDeviceEnumerator *en, UINT *count) {
    IMMDeviceCollection *all = NULL;
    *count = 0;
    if (FAILED(IMMDeviceEnumerator_EnumAudioEndpoints(en, eCapture, DEVICE_STATE_ACTIVE, &all))) return NULL;
    IMMDeviceCollection_GetCount(all, count);
    return all;
}

// The microphone to use now. The chosen one, if it is connected; else the
// default one, or instead of a Bluetooth default the first that is not.
static IMMDevice *pick(IMMDeviceEnumerator *en) {
    wchar_t id[512];
    IMMDevice *dev = NULL;
    AcquireSRWLockShared(&choice_lock);
    lstrcpynW(id, chosen, 512);
    int avoid = avoid_bluetooth != 0;
    ReleaseSRWLockShared(&choice_lock);
    if (id[0] && SUCCEEDED(IMMDeviceEnumerator_GetDevice(en, id, &dev))) {
        DWORD now = 0;
        if (SUCCEEDED(IMMDevice_GetState(dev, &now)) && now == DEVICE_STATE_ACTIVE) return dev;
        IMMDevice_Release(dev);
        dev = NULL;
    }
    if (FAILED(IMMDeviceEnumerator_GetDefaultAudioEndpoint(en, eCapture, eConsole, &dev))) return NULL;
    if (!avoid || !is_bluetooth(dev)) return dev;
    UINT count;
    IMMDeviceCollection *all = connected(en, &count);
    for (UINT i = 0; i < count; i++) {
        IMMDevice *other = NULL;
        if (FAILED(IMMDeviceCollection_Item(all, i, &other))) continue;
        if (!is_bluetooth(other)) {
            IMMDevice_Release(dev);
            dev = other;
            break;
        }
        IMMDevice_Release(other);
    }
    if (all) IMMDeviceCollection_Release(all);
    return dev;
}

static int still_picked(IMMDeviceEnumerator *en, const wchar_t *id) {
    IMMDevice *dev = pick(en);
    wchar_t *now = NULL;
    int same = 0;
    if (dev) {
        if (SUCCEEDED(IMMDevice_GetId(dev, &now))) same = lstrcmpW(now, id) == 0;
        CoTaskMemFree(now);
        IMMDevice_Release(dev);
    }
    return same;
}

// Returns 1 if the stream delivered audio before it ended.
static int session(IMMDeviceEnumerator *en) {
    IMMDevice *dev = NULL;
    IAudioClient *client = NULL;
    IAudioCaptureClient *cap = NULL;
    wchar_t *id = NULL;
    HANDLE data = CreateEventW(NULL, FALSE, FALSE, NULL);
    int delivered = 0;

    WAVEFORMATEX f = {0};
    f.wFormatTag = WAVE_FORMAT_IEEE_FLOAT;
    f.nChannels = 1;
    f.nSamplesPerSec = RATE;
    f.wBitsPerSample = 32;
    f.nBlockAlign = 4;
    f.nAvgBytesPerSec = RATE * 4;
    DWORD flags = AUDCLNT_STREAMFLAGS_EVENTCALLBACK | AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM |
                  AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY;

    if (!data ||
        !(dev = pick(en)) ||
        FAILED(IMMDevice_GetId(dev, &id)) ||
        FAILED(IMMDevice_Activate(dev, &iid_client, CLSCTX_ALL, NULL, (void **)&client)) ||
        FAILED(IAudioClient_Initialize(client, AUDCLNT_SHAREMODE_SHARED, flags, 1000000, 0, &f, NULL)) ||
        FAILED(IAudioClient_SetEventHandle(client, data)) ||
        FAILED(IAudioClient_GetService(client, &iid_capture, (void **)&cap)) ||
        FAILED(IAudioClient_Start(client)))
        goto done;

    uint64_t last_data = GetTickCount64(), last_check = last_data;
    HANDLE waits[2] = { stop_event, data };
    for (;;) {
        if (WaitForMultipleObjects(2, waits, FALSE, 200) == WAIT_OBJECT_0) break;
        uint64_t now = GetTickCount64();
        UINT32 frames = 0;
        HRESULT hr = IAudioCaptureClient_GetNextPacketSize(cap, &frames);
        while (SUCCEEDED(hr) && frames) {
            BYTE *buf;
            DWORD bits;
            hr = IAudioCaptureClient_GetBuffer(cap, &buf, &frames, &bits, NULL, NULL);
            if (FAILED(hr)) break;
            push((bits & AUDCLNT_BUFFERFLAGS_SILENT) ? NULL : (const float *)buf, frames);
            IAudioCaptureClient_ReleaseBuffer(cap, frames);
            InterlockedExchange(&state, 2);
            delivered = 1;
            last_data = now;
            hr = IAudioCaptureClient_GetNextPacketSize(cap, &frames);
        }
        if (FAILED(hr) || now - last_data > 3000) break;
        if (now - last_check >= 1000) {
            last_check = now;
            if (!still_picked(en, id)) break;
        }
    }
    IAudioClient_Stop(client);

done:
    if (cap) IAudioCaptureClient_Release(cap);
    if (client) IAudioClient_Release(client);
    if (dev) IMMDevice_Release(dev);
    CoTaskMemFree(id);
    if (data) CloseHandle(data);
    return delivered;
}

static DWORD WINAPI capture_main(LPVOID unused) {
    (void)unused;
    HRESULT co = CoInitializeEx(NULL, COINIT_MULTITHREADED);
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
    IMMDeviceEnumerator *en = NULL;
    DWORD backoff = 250;
    while (WaitForSingleObject(stop_event, 0) != WAIT_OBJECT_0) {
        if (!en && FAILED(CoCreateInstance(&pippo_clsid_enumerator, NULL, CLSCTX_ALL, &pippo_iid_enumerator, (void **)&en)))
            en = NULL;
        if (en && session(en)) backoff = 250;
        if (WaitForSingleObject(stop_event, 0) == WAIT_OBJECT_0) break;
        InterlockedExchange(&state, 3);
        HANDLE waits[2] = { stop_event, retry_event };
        if (WaitForMultipleObjects(2, waits, FALSE, backoff) == WAIT_OBJECT_0) break;
        backoff = backoff * 2 > 5000 ? 5000 : backoff * 2;
    }
    if (en) IMMDeviceEnumerator_Release(en);
    if (SUCCEEDED(co)) CoUninitialize();
    return 0;
}

// Runs the thread while something wants it. Call with `control` held.
static int follow(void) {
    int want = recording || keep;
    if (want && !thread) {
        stop_event = CreateEventW(NULL, TRUE, FALSE, NULL);
        retry_event = CreateEventW(NULL, FALSE, FALSE, NULL);
        InterlockedExchange(&state, 1);
        thread = stop_event && retry_event ? CreateThread(NULL, 0, capture_main, NULL, 0, NULL) : NULL;
        if (thread) return 1;
    } else if (!want && thread) {
        SetEvent(stop_event);
        WaitForSingleObject(thread, INFINITE);
        CloseHandle(thread);
        thread = NULL;
    } else {
        return want;
    }
    if (stop_event) CloseHandle(stop_event);
    if (retry_event) CloseHandle(retry_event);
    stop_event = retry_event = NULL;
    InterlockedExchange(&state, 0);
    InterlockedExchange(&level_bits, 0);
    return 0;
}

static void forget(void) {
    AcquireSRWLockExclusive(&lock);
    ring_head = ring_len = 0;
    ReleaseSRWLockExclusive(&lock);
}

int32_t pippo_host_mic_open(void) {
    AcquireSRWLockExclusive(&control);
    forget();
    InterlockedExchange(&recording, 1);
    // A microphone kept ready may have been waiting to try again.
    if (InterlockedCompareExchange(&state, 1, 3) == 3) SetEvent(retry_event);
    int ok = follow();
    if (!ok) InterlockedExchange(&recording, 0);
    ReleaseSRWLockExclusive(&control);
    return ok ? 0 : -1;
}

void pippo_host_mic_close(void) {
    AcquireSRWLockExclusive(&control);
    InterlockedExchange(&recording, 0);
    follow();
    forget();
    ReleaseSRWLockExclusive(&control);
}

void pippo_host_mic_keep(uint32_t why) {
    AcquireSRWLockExclusive(&control);
    keep = (LONG)why;
    follow();
    ReleaseSRWLockExclusive(&control);
}

void pippo_host_mic_choose(const char *id, uint32_t avoid) {
    AcquireSRWLockExclusive(&choice_lock);
    if (!MultiByteToWideChar(CP_UTF8, 0, id, -1, chosen, 512)) chosen[0] = 0;
    avoid_bluetooth = avoid;
    ReleaseSRWLockExclusive(&choice_lock);
}

float pippo_host_mic_level(void) {
    union { LONG bits; float f; } level = { InterlockedCompareExchange(&level_bits, 0, 0) };
    return level.f;
}

size_t pippo_host_mics(uint8_t *out, size_t cap) {
    HRESULT co = CoInitializeEx(NULL, COINIT_MULTITHREADED);
    IMMDeviceEnumerator *en = NULL;
    size_t len = 0;
    if (SUCCEEDED(CoCreateInstance(&pippo_clsid_enumerator, NULL, CLSCTX_ALL, &pippo_iid_enumerator, (void **)&en))) {
        UINT count;
        IMMDeviceCollection *all = connected(en, &count);
        for (UINT i = 0; i < count; i++) {
            IMMDevice *dev = NULL;
            wchar_t *id = NULL, name[256], line[800];
            if (FAILED(IMMDeviceCollection_Item(all, i, &dev))) continue;
            device_text(dev, &key_name, name, 256);
            if (SUCCEEDED(IMMDevice_GetId(dev, &id)) && lstrlenW(id) < 512) {
                wsprintfW(line, L"%s\t%d\t%s\n", id, is_bluetooth(dev), name);
                len += (size_t)WideCharToMultiByte(CP_UTF8, 0, line, lstrlenW(line), (char *)out + len, (int)(cap - len), NULL, NULL);
            }
            CoTaskMemFree(id);
            IMMDevice_Release(dev);
        }
        if (all) IMMDeviceCollection_Release(all);
        IMMDeviceEnumerator_Release(en);
    }
    if (SUCCEEDED(co)) CoUninitialize();
    return len;
}

int32_t pippo_host_mic_state(void) { return InterlockedCompareExchange(&state, 0, 0); }

size_t pippo_host_mic_read(float *out, size_t cap, uint64_t *end_ms) {
    AcquireSRWLockExclusive(&lock);
    size_t n = ring_len < cap ? ring_len : cap;
    for (size_t i = 0; i < n; i++) out[i] = ring[(ring_head + i) % RING];
    ring_head = (ring_head + n) % RING;
    ring_len -= n;
    *end_ms = last_ms - ring_len / (RATE / 1000);
    ReleaseSRWLockExclusive(&lock);
    return n;
}
