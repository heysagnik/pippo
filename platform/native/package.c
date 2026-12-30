// What is different when pippo is installed from an MSIX package (the Microsoft
// Store): it has an identity, and Windows starts it at login through a startup
// task, as what it writes to the Run key would stay inside the package.
#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#include <windows.h>
#include <appmodel.h>
#include <asyncinfo.h>
#include <roapi.h>
#include <winstring.h>
#include <windows.applicationmodel.h>

#include "host.h"
#include "internal.h"

// The TaskId in packaging/AppxManifest.xml.
static const wchar_t task_id[] = L"PippoStartup";
static const wchar_t task_class[] = L"Windows.ApplicationModel.StartupTask";
static const GUID STATICS_IID = { 0xee5b60bd, 0xa148, 0x41a7, { 0xb2, 0x6e, 0xe8, 0xb8, 0x8a, 0x1e, 0x62, 0xf8 } };
static const GUID ASYNC_IID = { 0x00000036, 0, 0, { 0xc0, 0, 0, 0, 0, 0, 0, 0x46 } };

typedef __x_ABI_CWindows_CApplicationModel_CIStartupTaskStatics Statics;
typedef __x_ABI_CWindows_CApplicationModel_CIStartupTask Task;
typedef __FIAsyncOperation_1_Windows__CApplicationModel__CStartupTask TaskAsync;
typedef __FIAsyncOperation_1_Windows__CApplicationModel__CStartupTaskState StateAsync;
typedef enum __x_ABI_CWindows_CApplicationModel_CStartupTaskState State;

enum { TASK_GET, TASK_ENABLE, TASK_DISABLE };
enum { STATE_ENABLED = 2, STATE_ENABLED_BY_POLICY = 4 };

uint32_t pippo_host_packaged(void) {
    UINT32 length = 0;
    return GetCurrentPackageFullName(&length, NULL) != APPMODEL_ERROR_NO_PACKAGE;
}

size_t pippo_host_package_family(uint8_t *out, size_t cap) {
    wchar_t name[PACKAGE_FAMILY_NAME_MAX_LENGTH + 1];
    UINT32 length = PACKAGE_FAMILY_NAME_MAX_LENGTH + 1;
    if (GetCurrentPackageFamilyName(&length, name) != ERROR_SUCCESS) return 0;
    int n = WideCharToMultiByte(CP_UTF8, 0, name, -1, (char *)out, (int)cap, NULL, NULL);
    return n > 0 ? (size_t)n - 1 : 0;
}

static int finished(IUnknown *operation) {
    IAsyncInfo *info = NULL;
    if (FAILED(IUnknown_QueryInterface(operation, &ASYNC_IID, (void **)&info))) return 0;
    AsyncStatus status = Started;
    for (int tries = 0; tries < 500 && SUCCEEDED(IAsyncInfo_get_Status(info, &status)) && status == Started; tries++)
        Sleep(10);
    IAsyncInfo_Release(info);
    return status == Completed;
}

typedef struct {
    int what;
    uint32_t enabled, done;
} Request;

static void with_task(Task *task, Request *r) {
    State state = 0;
    if (r->what == TASK_DISABLE) {
        r->done = SUCCEEDED(__x_ABI_CWindows_CApplicationModel_CIStartupTask_Disable(task));
        return;
    }
    if (r->what == TASK_ENABLE) {
        // Refused when the user turned it off in Task Manager or Settings.
        StateAsync *asked = NULL;
        if (FAILED(__x_ABI_CWindows_CApplicationModel_CIStartupTask_RequestEnableAsync(task, &asked))) return;
        if (finished((IUnknown *)asked))
            __FIAsyncOperation_1_Windows__CApplicationModel__CStartupTaskState_GetResults(asked, &state);
        __FIAsyncOperation_1_Windows__CApplicationModel__CStartupTaskState_Release(asked);
    } else if (FAILED(__x_ABI_CWindows_CApplicationModel_CIStartupTask_get_State(task, &state))) {
        return;
    }
    r->enabled = state == STATE_ENABLED || state == STATE_ENABLED_BY_POLICY;
    r->done = r->what == TASK_GET || r->enabled;
}

// On a thread of its own, so the caller's COM apartment does not matter.
static DWORD WINAPI run(LPVOID argument) {
    Request *r = argument;
    if (FAILED(RoInitialize(RO_INIT_MULTITHREADED))) return 0;
    HSTRING class_name = NULL, id = NULL;
    Statics *statics = NULL;
    TaskAsync *getting = NULL;
    Task *task = NULL;
    if (SUCCEEDED(WindowsCreateString(task_class, ARRAYSIZE(task_class) - 1, &class_name)) &&
        SUCCEEDED(WindowsCreateString(task_id, ARRAYSIZE(task_id) - 1, &id)) &&
        SUCCEEDED(RoGetActivationFactory(class_name, &STATICS_IID, (void **)&statics)) &&
        SUCCEEDED(__x_ABI_CWindows_CApplicationModel_CIStartupTaskStatics_GetAsync(statics, id, &getting)) &&
        finished((IUnknown *)getting) &&
        SUCCEEDED(__FIAsyncOperation_1_Windows__CApplicationModel__CStartupTask_GetResults(getting, &task)) && task)
        with_task(task, r);
    if (task) __x_ABI_CWindows_CApplicationModel_CIStartupTask_Release(task);
    if (getting) __FIAsyncOperation_1_Windows__CApplicationModel__CStartupTask_Release(getting);
    if (statics) __x_ABI_CWindows_CApplicationModel_CIStartupTaskStatics_Release(statics);
    WindowsDeleteString(id);
    WindowsDeleteString(class_name);
    RoUninitialize();
    return 0;
}

static Request ask(int what) {
    Request r = { what, 0, 0 };
    HANDLE thread = CreateThread(NULL, 0, run, &r, 0, NULL);
    if (thread) {
        WaitForSingleObject(thread, INFINITE);
        CloseHandle(thread);
    }
    return r;
}

uint32_t pippo_startup_get(void) { return ask(TASK_GET).enabled; }
uint32_t pippo_startup_set(uint32_t on) { return ask(on ? TASK_ENABLE : TASK_DISABLE).done; }