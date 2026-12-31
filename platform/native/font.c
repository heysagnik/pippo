#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <compressapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "font_blob.h"
#include "host.h"

#define PATH_CHARS 1024

static const uint8_t packed_font[] = {
#embed "font_blob.bin"
};

static const uint8_t licence[] = {
#embed "../../assets/fonts/Inter-LICENSE.txt"
};

static const uint8_t font_sha256[32] = {FONT_SHA256};

static int font_is_current(const char *path) {
    uint8_t found[32];
    return pippo_host_file_sha256(path, found, sizeof(found)) && !memcmp(found, font_sha256, sizeof(found));
}

static int widen(const char *path, wchar_t *out) {
    return MultiByteToWideChar(CP_UTF8, 0, path, -1, out, PATH_CHARS) != 0;
}

static int write_file(const wchar_t *path, const uint8_t *data, size_t size) {
    HANDLE file = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return 0;
    DWORD written = 0;
    int ok = WriteFile(file, data, (DWORD)size, &written, NULL) && written == size;
    CloseHandle(file);
    return ok;
}

static int replace_file(const char *path, const uint8_t *data, size_t size) {
    wchar_t target[PATH_CHARS], partial[PATH_CHARS];
    if (!widen(path, target)) return 0;
    if (_snwprintf_s(partial, PATH_CHARS, _TRUNCATE, L"%ls.%lu.partial", target, GetCurrentProcessId()) < 0) return 0;
    int ok = write_file(partial, data, size) &&
             MoveFileExW(partial, target, MOVEFILE_REPLACE_EXISTING);
    if (!ok) DeleteFileW(partial);
    return ok;
}

static int unpack_font(uint8_t *out) {
    DECOMPRESSOR_HANDLE decompressor = NULL;
    SIZE_T size = 0;
    if (!CreateDecompressor(COMPRESS_ALGORITHM_XPRESS_HUFF, NULL, &decompressor)) return 0;
    int ok = Decompress(decompressor, packed_font, sizeof(packed_font), out, FONT_SIZE, &size) && size == FONT_SIZE;
    CloseDecompressor(decompressor);
    return ok;
}

static int has_size(const char *path, size_t size) {
    wchar_t wide[PATH_CHARS];
    WIN32_FILE_ATTRIBUTE_DATA found;
    return widen(path, wide) && GetFileAttributesExW(wide, GetFileExInfoStandard, &found) &&
           !found.nFileSizeHigh && found.nFileSizeLow == size;
}

static int extract_licence(const char *path) {
    return has_size(path, sizeof(licence)) || replace_file(path, licence, sizeof(licence));
}

static int extract_font(const char *path) {
    if (font_is_current(path)) return 1;
    uint8_t *font = malloc(FONT_SIZE);
    int ok = font && unpack_font(font) && replace_file(path, font, FONT_SIZE);
    free(font);
    return ok;
}

static int make_folder(const char *path) {
    wchar_t wide[PATH_CHARS];
    return widen(path, wide) && (CreateDirectoryW(wide, NULL) || GetLastError() == ERROR_ALREADY_EXISTS);
}

static int join(char *out, const char *folder, const char *name) {
    return snprintf(out, PATH_CHARS, "%s\\%s", folder, name) < PATH_CHARS;
}

uint32_t pippo_host_font_extract(const char *folder) {
    char fonts[PATH_CHARS], font[PATH_CHARS], notice[PATH_CHARS];
    if (!join(fonts, folder, "fonts") || !join(font, fonts, "InterVariable.ttf") ||
        !join(notice, fonts, "Inter-LICENSE.txt"))
        return 0;
    return make_folder(folder) && make_folder(fonts) && extract_licence(notice) &&
           extract_font(font);
}
