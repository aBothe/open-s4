/**
 * @file OpenFileList.cpp
 * @brief io::OpenFileList and the free functions FindOpenFile, RemoveOpenFile (BaseLib's list of open files)
 * @details
 *   0x59F1D0 OpenFileList::FindByFile (cdecl, one argument; ret 0): the entry whose FILE* is the argument.
 *   0x59F210 FindOpenFile (cdecl, four arguments; ret 0): null for a null FILE* or an unknown one, with a message from
 *   BaseLib's error reporter (0x59EDB0). The reporter takes (format, srcFile, line, arguments of the format), so the message's %s is the function name.
 *   0x59F0F0 RemoveOpenFile (cdecl, one argument; ret 0): releases the entry's strings (original 0x59F120), then the last
 *   entry is copied over the removed one and the count goes down by one.
 *   Checked: build and checkrets only (not run in the game).
 */
#include "s4.h"
#include "io/OpenFileList.hpp"

namespace io {

namespace {

/* the original's error reporter (0x59EDB0, cdecl, a format and its arguments; ret 0) */
void ReportOpenFileError(const char *format, const char *srcFile, int32_t line, const char *fn)
{
    ((void (CC_CDECL *)(const char *, const char *, int32_t, const char *))0x0059EDB0)(format, srcFile, line, fn);
}

/* text of the two messages (at 0x667238 and 0x667200 in the original) */
const char kNullFileText[] = "FILE* pointer passed to `%s' is NULL";
const char kNotOpenedText[] = "FILE* pointer passed to `%s' was not previously opened";

} // namespace

OpenFileEntry *OpenFileList::FindByFile(MsvcFile *file)
{
    OpenFileEntry *table = Table();
    const int32_t count = Count();
    for (int32_t i = 0; i < count; ++i) {
        if (table[i].file == file)
            return &table[i];
    }
    return nullptr;
}

OpenFileEntry *FindOpenFile(MsvcFile *file, const char *fn, const char *srcFile, int32_t line)
{
    if (file == nullptr) {
        ReportOpenFileError(kNullFileText, srcFile, line, fn);
        return nullptr;
    }
    OpenFileEntry *entry = OpenFileList::FindByFile(file);
    if (entry == nullptr) {
        ReportOpenFileError(kNotOpenedText, srcFile, line, fn);
    }
    return entry;
}

void RemoveOpenFile(OpenFileEntry *entry)
{
    /* releases the three strings of the entry (the original 0x59F120, cdecl, one argument) */
    ((void (CC_CDECL *)(void *))0x0059F120)(entry);

    int32_t &count = OpenFileList::Count();
    --count;
    /* the last entry (at the new count) takes the place of the removed one: nine dwords, as in the original */
    *entry = OpenFileList::Table()[count];
}

} // namespace io

CC_CDECL io::OpenFileEntry *S4R_io_FindOpenFile(io::MsvcFile *file, const char *fn, const char *srcFile, int32_t line)
{
    io::OpenFileEntry *entry = io::FindOpenFile(file, fn, srcFile, line);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return entry;
}

CC_CDECL void S4R_io_RemoveOpenFile(io::OpenFileEntry *entry)
{
    io::RemoveOpenFile(entry);
    S4R_NO_TAIL_JUMP();
}

CC_CDECL io::OpenFileEntry *S4R_io_OpenFileList_FindByFile(io::MsvcFile *file)
{
    io::OpenFileEntry *entry = io::OpenFileList::FindByFile(file);
    S4R_NO_TAIL_JUMP();
    return entry;
}
