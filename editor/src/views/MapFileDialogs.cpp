/* MapFileDialogs.cpp - 0x428020 and 0x428300. comdlg32 is not on the DLL's link line, so the two dialog functions are
 * called through the editor's import slots. */
#include "views/MapFileDialogs.hpp"

#include <commdlg.h>
#include <stdlib.h>
#include <string.h>

#include "Original.hpp"
#include "util/BoundedText.hpp"

namespace editor {
namespace views {

namespace {

constexpr UINT kFirstFilterNameId = 0x2A;
constexpr UINT kSecondFilterNameId = 0x2B;
constexpr int kTextBytes = 0x104;
/* the size of OPENFILENAMEA before Windows 2000, which the original passes */
constexpr DWORD kOpenFileNameBytes = 0x4C;
constexpr int kFilterBytes = 2 * kTextBytes + 16;

/* 0x48FE08 and 0x48ED84 in the original, used by these two functions only */
char s_openFilter[kFilterBytes];
char s_saveFilter[kFilterBytes];

/* "<first name>\0*.edm\0<second name>\0*.*\0\0" */
void BuildFilter(char (&filter)[kFilterBytes], HINSTANCE strings) {
    char name[kTextBytes] = {};
    LoadStringA(strings, kFirstFilterNameId, name, kTextBytes);
    util::CopyText(filter, name);
    char *end = filter + strlen(name);
    memcpy(end, "\0*.edm\0", 7);
    char *second = end + 7;
    LoadStringA(strings, kSecondFilterNameId, name, kTextBytes);
    util::CopyText(second, name, static_cast<size_t>(filter + kFilterBytes - second));
    memcpy(second + strlen(name), "\0*.*\0\0", 6);
}

struct DialogPaths {
    char file[kTextBytes];
    char directory[2 * kTextBytes];
    char name[kTextBytes];
};

/* the file is the name of the given path with the extension, the directory its drive and directory */
void SplitDialogPath(DialogPaths &paths, const char *path, const char *extension) {
    char drive[kTextBytes];
    char directory[kTextBytes];
    char oldExtension[kTextBytes];
    _splitpath(path, drive, directory, paths.name, oldExtension);
    util::CopyText(paths.file, paths.name);
    util::AppendText(paths.file, ".");
    util::AppendText(paths.file, extension);
    util::CopyText(paths.directory, drive);
    util::AppendText(paths.directory, directory);
}

} // namespace

BOOL CC_CDECL S4R_ShowOpenMapDialog(char *path, HWND owner, HINSTANCE strings, const char *extension, DWORD filterIndex) {
    DialogPaths paths;
    BuildFilter(s_openFilter, strings);
    SplitDialogPath(paths, path, extension);

    OPENFILENAMEA request = {};
    request.lStructSize = kOpenFileNameBytes;
    request.hwndOwner = owner;
    request.lpstrFilter = s_openFilter;
    request.nFilterIndex = filterIndex;
    request.lpstrFile = paths.file;
    request.nMaxFile = kTextBytes;
    request.lpstrInitialDir = paths.directory;
    request.lpstrTitle = "Load File...";
    /* bug of the original kept, as far as possible: for other filter indices the flags are never set (stack garbage
     * there, 0 here) */
    if (filterIndex == 1 || filterIndex == 3 || filterIndex == 4)
        request.Flags = 0x980C;
    if (filterIndex == 2)
        request.Flags = 0xA80C;
    request.nFileExtension = static_cast<WORD>(strlen(paths.name) + 1);
    request.lpstrDefExt = extension;

    BOOL chosen = GetOpenFileNameA(&request);
    if (chosen)
        util::CopyText(path, paths.file, kTextBytes);
    return chosen;
}

BOOL CC_CDECL S4R_ShowSaveMapDialog(char *path, HWND owner, HINSTANCE strings, const char *extension, DWORD filterIndex) {
    DialogPaths paths;
    BuildFilter(s_saveFilter, strings);
    SplitDialogPath(paths, path, extension);

    OPENFILENAMEA request = {};
    request.lStructSize = kOpenFileNameBytes;
    request.hwndOwner = owner;
    request.lpstrFilter = s_saveFilter;
    request.nFilterIndex = filterIndex;
    request.lpstrFile = paths.file;
    request.nMaxFile = kTextBytes;
    request.lpstrInitialDir = paths.directory;
    request.lpstrTitle = "Save File...";
    request.Flags = 0x880E;
    request.nFileExtension = static_cast<WORD>(strlen(paths.name) + 1);
    request.lpstrDefExt = extension;

    BOOL chosen = GetSaveFileNameA(&request);
    if (chosen)
        util::CopyText(path, paths.file, kTextBytes);
    return chosen;
}

} // namespace views
} // namespace editor
