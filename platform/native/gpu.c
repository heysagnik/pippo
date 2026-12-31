#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "host.h"

#define VK_INTEGRATED 1
#define VK_DISCRETE 2
#define MOST_DEVICES 8
#define PROPERTIES_BYTES 2048
#define TYPE_AT 16

typedef struct {
    int type;
    const void *next;
    uint32_t flags;
    const void *app;
    uint32_t layers;
    const char *const *layer_names;
    uint32_t extensions;
    const char *const *extension_names;
} InstanceInfo;

typedef void *(__stdcall *Lookup)(void *, const char *);
typedef int(__stdcall *Create)(const InstanceInfo *, const void *, void **);
typedef void(__stdcall *Destroy)(void *, const void *);
typedef int(__stdcall *Enumerate)(void *, uint32_t *, void **);
typedef void(__stdcall *Describe)(void *, void *);

static uint32_t best_device(Lookup lookup, void *instance) {
    Enumerate enumerate = (Enumerate)lookup(instance, "vkEnumeratePhysicalDevices");
    Describe describe = (Describe)lookup(instance, "vkGetPhysicalDeviceProperties");
    void *devices[MOST_DEVICES];
    uint32_t count = MOST_DEVICES, best = 0;
    if (!enumerate || !describe || enumerate(instance, &count, devices) < 0) return 0;
    for (uint32_t at = 0; at < count; at++) {
        _Alignas(8) uint8_t properties[PROPERTIES_BYTES];
        describe(devices[at], properties);
        int type = *(const int *)(properties + TYPE_AT);
        if (type == VK_DISCRETE) return 2;
        if (type == VK_INTEGRATED) best = 1;
    }
    return best;
}

uint32_t pippo_host_gpu(void) {
    HMODULE library = LoadLibraryExW(L"vulkan-1.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!library) return 0;
    Lookup lookup = (Lookup)(void *)GetProcAddress(library, "vkGetInstanceProcAddr");
    Create create = lookup ? (Create)lookup(NULL, "vkCreateInstance") : NULL;
    InstanceInfo info = {.type = 1};
    void *instance = NULL;
    uint32_t found = 0;
    if (create && !create(&info, NULL, &instance)) {
        found = best_device(lookup, instance);
        Destroy destroy = (Destroy)lookup(instance, "vkDestroyInstance");
        if (destroy) destroy(instance, NULL);
    }
    FreeLibrary(library);
    return found;
}
