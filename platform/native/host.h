// Windows native layer. Blood polls; nothing here calls into Blood.
// Policy lives in Blood. Times are GetTickCount64 milliseconds.
#ifndef PIPPO_HOST_H
#define PIPPO_HOST_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t vk;
    uint32_t scan;  // raw scanCode: AltGr's fake Left Ctrl has bit 0x200
    uint32_t down;
    uint32_t ours;  // injected by this layer
    uint64_t at_ms;
} PippoKey;

int32_t  pippo_host_start(void);          // 0 ok, 1 already running, 2 failed
void     pippo_host_stop(void);           // also closes the microphone
uint32_t pippo_host_quit_requested(void); // tray Quit or session end
uint32_t pippo_host_take_open(void);      // 1 once after tray Open or a click on the icon
void     pippo_host_raise(void);          // brings the settings window to the front
void     pippo_host_rehook(void);
uint32_t pippo_host_dress_window(uint32_t rgb, uint32_t dark); // 1 once the window exists
uint32_t pippo_host_dpi(void); // of pippo's window; 0 while there is none
// The program's icon, `side` pixels square, as straight-alpha RGBA; 1 on success.
uint32_t pippo_host_icon(uint32_t side, uint8_t *rgba, size_t cap);
// Writes crashes, and with `keep_stderr` failure messages, to the log at this path.
void     pippo_host_crash_watch(const char *utf8_path, uint32_t keep_stderr);
size_t   pippo_host_machine(uint8_t *out, size_t cap); // Windows, processor and memory
uint32_t pippo_host_dark_mode(void);      // 1 if Windows is set to dark apps
int32_t  pippo_host_utc_offset_minutes(void);
uint32_t pippo_host_take_theme(void);     // 1 once after Windows' colours changed
uint32_t pippo_host_still(void);          // 1 if Windows is set to show no animations
uint32_t pippo_host_work_height(void);    // points a window's content may be tall on the main screen
void     pippo_host_alert(const uint8_t *utf8, size_t len); // error message box
void     pippo_host_clip_play(const uint8_t *utf8, size_t len); // plays a WAV file, without waiting
void     pippo_host_clip_pause(uint32_t paused);
void     pippo_host_clip_stop(void);
void     pippo_host_wheel(int32_t delta); // turns the wheel over this thread's window
uint32_t pippo_host_clip_state(void); // 0 none or finished, 1 playing, 2 paused
uint32_t pippo_host_open(const uint8_t *utf8, size_t len); // opens an address or folder; 1 if Windows did
// Folder of the running exe as UTF-8, no trailing slash; returns bytes written.
size_t   pippo_host_exe_dir(uint8_t *out, size_t cap);
uint32_t pippo_host_font_extract(const char *folder);
uint64_t pippo_host_now_ms(void);
void     pippo_host_trim(void); // gives memory that is not in use back to Windows

uint32_t pippo_host_next_key(PippoKey *out); // 1 if an event was taken
uint32_t pippo_host_keys_dropped(void);
uint32_t pippo_host_mouse_presses(void);     // wrapping counter
uint32_t pippo_host_other_presses(void);    // the same, without the left button
// One-shot: swallow the next release of vk and replay it as mask key + release,
// so an app menu or Start does not open. vk 0 disarms. A fresh press disarms.
void     pippo_host_arm_mask(uint32_t vk);
uint32_t pippo_host_key_down(uint32_t vk);
// Shortcut slot 0 to 3: the key to keep from the focused app while exactly these
// modifiers are down: 1 Ctrl, 2 Alt, 4 Shift, 8 Win. With vk 0 the modifiers are
// the shortcut: they reach the app, but open no menu and switch no layout.
void     pippo_host_bind(uint32_t slot, uint32_t vk, uint32_t modifiers);
void     pippo_host_take_escape(uint32_t on); // keep Escape from the focused app
void     pippo_host_capture(uint32_t on);     // keep every key from the focused app
uint32_t pippo_host_modifiers_held(void);    // Shift, Alt or Win
int32_t  pippo_host_send_paste(void);        // 0 sent, 1 refused or partial
int32_t  pippo_host_send_backspaces(uint32_t count);

// Foreground window. Text is UTF-8, truncated to cap; returns bytes written.
uint64_t pippo_host_foreground(void);
size_t   pippo_host_window_title(uint64_t hwnd, uint8_t *out, size_t cap);
size_t   pippo_host_window_class(uint64_t hwnd, uint8_t *out, size_t cap);
size_t   pippo_host_process_name(uint64_t hwnd, uint8_t *out, size_t cap);
uint32_t pippo_host_window_elevated(uint64_t hwnd); // 1: higher than us, paste will be blocked
uint32_t pippo_host_focus_window(uint64_t hwnd);

uint32_t pippo_host_clipboard_seq(void);
int32_t  pippo_host_clipboard_snapshot(void);  // 0 saved, 1 not restorable, -1 busy
// Sets text, excluded from history and cloud sync. Returns new sequence, 0 on failure.
uint32_t pippo_host_clipboard_set(const uint8_t *utf8, size_t len);
// 0 restored, 1 clipboard changed since expected_seq, 2 nothing saved, -1 failed
int32_t  pippo_host_clipboard_restore(uint32_t expected_seq);

// Fetches an https URL to a file; both are UTF-8. Blocks. Call begin first, from
// the thread that may cancel. 0 ok, 1 network or server error, 2 cancelled, 3 cannot write,
// 4 not found, 5 refused (any other status, as when rate limited)
int32_t  pippo_host_download(const char *url, const char *path);
void     pippo_host_download_begin(void);
void     pippo_host_download_cancel(void);
uint64_t pippo_host_download_received(void); // bytes so far

// The same for the updater, so that it and a model download do not mix.
int32_t  pippo_host_update_download(const char *url, const char *path);
// Saves where url redirects to instead of following it.
int32_t  pippo_host_update_latest(const char *url, const char *path);
void     pippo_host_update_begin(void);
void     pippo_host_update_cancel(void);
uint64_t pippo_host_update_received(void);

// request marks the staged update (UTF-8 folder) for apply, which the program
// calls once it has stopped: 0 nothing to do or the new program is running,
// 1 the old one was put back and started again. A program calls confirm when it
// has started; that also deletes what an update replaced.
void     pippo_host_update_request(void);
int32_t  pippo_host_update_apply(const char *staged);
void     pippo_host_update_confirm(void);

// Dictation sounds and other apps' volume. start also puts back what a pippo that
// was killed had changed, noted in the file (UTF-8 path); stop puts back the rest.
void     pippo_host_audio_start(const char *file);
void     pippo_host_audio_stop(void);
// kind 0 to 3. Plays the start sound or the ending one.
void     pippo_host_sound(uint32_t kind, uint32_t ending, uint32_t percent);
// mode 0 puts the volume back, 1 lowers it to percent of what it is, 2 mutes.
void     pippo_host_quiet(uint32_t mode, uint32_t percent);

uint32_t pippo_host_login_get(void); // whether pippo opens at login
uint32_t pippo_host_login_set(uint32_t on); // 1 if saved
uint32_t pippo_host_at_login(void);  // 1 if Windows opened pippo at login
void     pippo_host_show_listening(uint32_t on); // the tray's menu and tooltip
uint32_t pippo_host_take_listen(void); // 1 once after the tray's Pause or Start listening

// The microphones, one a line: id, tab, 1 if Bluetooth, tab, name. UTF-8;
// returns bytes written.
size_t   pippo_host_mics(uint8_t *out, size_t cap);
// Use the microphone with this id, or with "" the default one, or with
// avoid_bluetooth another than a Bluetooth default.
void     pippo_host_mic_choose(const char *id, uint32_t avoid_bluetooth);
// Keep the microphone running between recordings: bit 0 to be ready, bit 1 for
// its level to be read. What it hears then is dropped at once.
void     pippo_host_mic_keep(uint32_t why);
float    pippo_host_mic_level(void); // RMS of the newest audio, 0 to 1

// Microphone: WASAPI shared mode, 16 kHz mono float
int32_t  pippo_host_mic_open(void);    // 0 ok (opens asynchronously), -1 failed
void     pippo_host_mic_close(void);
int32_t  pippo_host_mic_state(void);   // 0 closed, 1 opening, 2 running, 3 failed, retrying
// Takes up to cap samples, oldest first. *end_ms is the time of the last one taken.
size_t   pippo_host_mic_read(float *out, size_t cap, uint64_t *end_ms);

// The control pippo pasted into. The calls ask a thread of their own and return
// at once; take says how far the last one is. Password fields are never read.
#define PIPPO_FIELD_BUSY 0
#define PIPPO_FIELD_CLEAR 1    // not a password field
#define PIPPO_FIELD_CARET 2
#define PIPPO_FIELD_NO_CARET 3 // the same control, which does not say
#define PIPPO_FIELD_GONE 4     // a password, another control, or unknown
void     pippo_host_field_look(uint64_t hwnd);  // the control with the focus in this window
void     pippo_host_field_caret(uint32_t reach); // its selection, and that much around it
void     pippo_host_field_after(uint32_t reach);
void     pippo_host_field_drop(void);           // forgets it
// UTF-8, handed out once: the text before the selection, the selection, then the rest.
uint32_t pippo_host_field_take(uint8_t *out, size_t cap, size_t *before, size_t *selected);
// The character this key types in the foreground window's layout, or 0 for none
// or a dead key. The layout's state is left as it is.
uint32_t pippo_host_key_char(uint32_t vk, uint32_t scan, uint32_t shift);
// Spoken language detection. hear writes the likelihood of each of the
// comma-separated codes in langs to out and returns the seconds of speech it
// judged by; 0 when it heard none.
typedef struct TinylidModel PippoLid;
PippoLid *pippo_lid_load(const uint8_t *model, size_t len, const uint8_t *vad, size_t vad_len); // NULL if unusable
void     pippo_lid_free(PippoLid *m);
float    pippo_lid_hear(const PippoLid *m, const char *langs, const float *audio, size_t n, float *out, size_t cap);

uint32_t pippo_host_take_double_click(int32_t *x, int32_t *y);
void     pippo_host_select_all(void);

void     pippo_host_apps_scan(void);
uint32_t pippo_host_apps_done(void);
uint32_t pippo_host_apps_count(void);
size_t   pippo_host_apps_line(uint32_t at, uint8_t *out, size_t cap);
uint32_t pippo_host_apps_icon(uint32_t at, uint32_t side, uint8_t *rgba, size_t cap);

uint32_t pippo_host_file_sha256(const char *path, uint8_t *out, size_t cap);
uint32_t pippo_host_unpack(const char *archive, const char *folder);
uint32_t pippo_host_server_start(uint32_t slot, const char *program, const char *arguments);
void     pippo_host_server_stop(uint32_t slot);
uint32_t pippo_host_server_alive(uint32_t slot);
size_t   pippo_host_server_request(uint32_t slot, const char *path, const char *content_type, const uint8_t *body,
                                   size_t len, uint8_t *out, size_t cap, uint32_t timeout_ms);

uint32_t pippo_host_gpu(void);
uint32_t pippo_host_worker_serve(void);
uint32_t pippo_host_worker_start(const char *runtime, const char *model, uint32_t gpu, uint32_t threads);
uint32_t pippo_host_worker_ready(void);
uint32_t pippo_host_worker_alive(void);
void     pippo_host_worker_stop(void);
size_t   pippo_host_worker_hear(const float *audio, size_t samples, uint8_t *out, size_t cap, uint32_t timeout_ms);

#endif
