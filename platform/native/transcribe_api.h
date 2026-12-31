#ifndef PIPPO_TRANSCRIBE_API_H
#define PIPPO_TRANSCRIBE_API_H

#include <stdbool.h>
#include <stdint.h>

#define TRANSCRIBE_BACKEND_CPU 1
#define TRANSCRIBE_BACKEND_VULKAN 3
#define TRANSCRIBE_DEVICE_TYPE_GPU 1
#define TRANSCRIBE_DEVICE_TYPE_IGPU 2
#define TRANSCRIBE_TIMESTAMPS_NONE 0

struct transcribe_model;
struct transcribe_session;
typedef struct transcribe_device *transcribe_device_t;

struct transcribe_device_info {
    uint64_t struct_size;
    const char *name;
    const char *description;
    const char *kind;
    const char *device_id;
    uint64_t memory_total;
    uint64_t memory_free;
    int device_type;
    const char *device_uuid;
};

struct transcribe_model_load_params {
    uint64_t struct_size;
    int backend;
    transcribe_device_t device;
    bool no_mmap;
    bool metadata_only;
};

struct transcribe_session_params {
    uint64_t struct_size;
    int n_threads;
    int kv_type;
    int32_t n_ctx;
};

struct transcribe_run_params {
    uint64_t struct_size;
    int task;
    int timestamps;
    int pnc;
    int itn;
    int diarize;
    const char *language;
    const char *target_language;
    bool keep_special_tags;
    const void *family;
    int32_t spec_k_drafts;
    const char *const *vocabulary;
    int32_t n_vocabulary;
    const char *prompt;
    const char *prefix;
    int transcript_style;
};

#define TRANSCRIBE_FUNCTIONS(take) \
    take(init_backends)            \
    take(device_count)             \
    take(device_get)               \
    take(device_info_init)         \
    take(device_get_info)          \
    take(model_load_params_init)   \
    take(session_params_init)      \
    take(run_params_init)          \
    take(open)                     \
    take(run)                      \
    take(full_text)

typedef struct {
    int (*init_backends)(const char *);
    int (*device_count)(void);
    transcribe_device_t (*device_get)(int);
    void (*device_info_init)(struct transcribe_device_info *);
    int (*device_get_info)(transcribe_device_t, struct transcribe_device_info *);
    void (*model_load_params_init)(struct transcribe_model_load_params *);
    void (*session_params_init)(struct transcribe_session_params *);
    void (*run_params_init)(struct transcribe_run_params *);
    int (*open)(const char *, const struct transcribe_model_load_params *, const struct transcribe_session_params *,
                struct transcribe_session **);
    int (*run)(struct transcribe_session *, const float *, int, const struct transcribe_run_params *);
    const char *(*full_text)(const struct transcribe_session *);
} TranscribeApi;

#endif
