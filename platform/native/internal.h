#ifndef PIPPO_INTERNAL_H
#define PIPPO_INTERNAL_H

#include <windows.h>

// Hidden window owned by the UI thread; NULL before start.
HWND pippo_window(void);

// Installs the hooks anew on the calling thread; 0 if Windows refuses the keyboard one.
int  pippo_hooks_install(void);
void pippo_hooks_remove(void);

// The audio device enumerator, defined in capture.c.
extern const GUID pippo_clsid_enumerator, pippo_iid_enumerator;

HANDLE pippo_spawn(wchar_t *command, const wchar_t *folder, HANDLE in, HANDLE out);

#endif
