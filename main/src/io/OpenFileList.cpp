/**
 * @file OpenFileList.cpp
 * @brief io::OpenFileList, the free functions FindOpenFile and RemoveOpenFile, and BaseLib's tracked fopen with its error
 *        reporter (BaseLib's list of open files)
 * @details
 *   0x59F1D0 OpenFileList::FindByFile (cdecl, one argument; ret 0): the entry whose FILE* is the argument.
 *   0x59F210 FindOpenFile (cdecl, four arguments; ret 0): null for a null FILE* or an unknown one, with a message from
 *   BaseLib's error reporter. The reporter takes (format, srcFile, line, arguments of the format), so the message's %s is the function name.
 *   0x59F0F0 RemoveOpenFile (cdecl, one argument; ret 0): releases the entry's strings (OpenFileEntry::ReleaseStrings, 0x59F120), then the last
 *   entry is copied over the removed one and the count goes down by one.
 *   0x59EDB0 ReportDebugError (cdecl, the format, source file, line, then the arguments; ret 0): the text goes to the trace at level 2.
 *   0x59F160 OpenFileList::FindByName (cdecl, one argument; ret 0): the entry whose name is the argument, or null (rebuilt).
 *   0x59ED00 TrackedFopen (cdecl, four arguments; ret 0): the open mode parser (0x59EE10), the C runtime's
 *   fopen and the record writer (0x59F000) stay original and are called by address.
 *   Checked: build and checkrets only (not run in the game).
 */
#include "s4.h"
#include "io/OpenFileList.hpp"
#include "util/GameHeap.hpp"

namespace io {

namespace {

/* the text of the messages (the original's data at 0x667238 and 0x667200) */
const char kNullFileText[] = "FILE* pointer passed to `%s' is NULL";
const char kNotOpenedText[] = "FILE* pointer passed to `%s' was not previously opened";

/* the size of one FILE struct of the C runtime: the three standard streams are the first three of _iob */
constexpr uintptr_t kMsvcFileSize = 0x20;

}  // namespace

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

/* 0x59EE10 (cdecl, six arguments; ret 0; the caller pops them): the open mode parser of the tracked fopen. The first argument
 * is the index of the mode table where the parser starts (0 on the fopen path); the flags are written to the last argument. */
typedef void (CC_CDECL *ParseOpenModeFn)(uint32_t modeIndex, int32_t line, const char *srcFile, const char *name, const char *mode, uint32_t *flags);
/* 0x59F000 (cdecl, seven arguments; ret 0; the caller pops them): records a newly opened file in the list. The second argument is
 * pushed as 0 by the tracked fopen; its use is in the original record writer. */
typedef void (CC_CDECL *RecordOpenFileFn)(MsvcFile *file, uint32_t zeroArg, int32_t line, const char *srcFile, const char *name, const char *mode, uint32_t flags);

/* 0x59F160 (cdecl, one argument; ret 0): the entry whose name is the argument, or null. The name is compared as a plain
 * string: the first differing byte, or the terminator of both, decides. */
OpenFileEntry *OpenFileList::FindByName(const char *name)
{
    OpenFileEntry *table = Table();
    const int32_t count = Count();
    for (int32_t i = 0; i < count; ++i) {
        const char *a = table[i].name;
        const char *b = name;
        while (*a == *b && *a != '\0') {
            ++a;
            ++b;
        }
        if (*a == *b)
            return &table[i];
    }
    return nullptr;
}

static OpenFileEntry *FindOpenFileByName(const char *name)
{
    return OpenFileList::FindByName(name);
}

OpenFileEntry *FindOpenFile(MsvcFile *file, const char *fn, const char *srcFile, int32_t line)
{
    if (file == nullptr) {
        ReportDebugError(kNullFileText, srcFile, line, fn);
        return nullptr;
    }
    OpenFileEntry *entry = OpenFileList::FindByFile(file);
    if (entry == nullptr) {
        ReportDebugError(kNotOpenedText, srcFile, line, fn);
    }
    return entry;
}

void RemoveOpenFile(OpenFileEntry *entry)
{
    entry->ReleaseStrings();

    int32_t &count = OpenFileList::Count();
    --count;
    /* the last entry (at the new count) takes the place of the removed one: nine dwords, as in the original */
    *entry = OpenFileList::Table()[count];
}

/* 0x59F120 (cdecl, the entry as its one argument; ret 0) */
void OpenFileEntry::ReleaseStrings()
{
    /* the three standard streams are the first three FILE structs of _iob: their entries keep their strings */
    const uintptr_t self = reinterpret_cast<uintptr_t>(file);
    const uintptr_t stdStreams = reinterpret_cast<uintptr_t>(crt_iob);
    for (uintptr_t i = 0; i < 3; ++i) {
        if (self == stdStreams + i * kMsvcFileSize)
            return;
    }
    /* the order of the original: the +0x10 string, the name, then the +0x08 string */
    util::Free(field10);
    util::Free(const_cast<char *>(name));
    util::Free(field08);
}

/* 0x59EDB0 (cdecl; ret 0). The original first formats "DEBUGLIB Error (Line %ld, FILE '%s'): " from the line and the source file
 * into the buffer, then vsprintf writes the format from the start of the same buffer, so the prefix is gone before the trace:
 * only the format's text is traced. The source file and the line are therefore not read. The arguments start after the line. */
void ReportDebugErrorV(const char *format, const char *srcFile, int32_t line, va_list args)
{
    (void)srcFile;
    (void)line;
    char buf[0x100];
    crt_vsprintf(buf, format, args);
    BBSupportTracePrint(2, buf);
}

void ReportDebugError(const char *format, const char *srcFile, int32_t line, ...)
{
    va_list args;
    va_start(args, line);
    ReportDebugErrorV(format, srcFile, line, args);
    va_end(args);
}

}  // namespace io

/* 0x59ED00 (cdecl, four arguments: the name, the mode, the source file and the line; ret 0): BaseLib's tracked fopen */
io::MsvcFile *TrackedFopen(const char *name, const char *mode, const char *srcFile, int32_t line)
{
    if (name == nullptr)
        io::ReportDebugError("Filename argument to fopen is NULL", srcFile, line);
    if (mode == nullptr)
        io::ReportDebugError("Mode argument to fopen is NULL", srcFile, line);

    uint32_t modeFlags = 0;
    reinterpret_cast<io::ParseOpenModeFn>(0x0059EE10)(0, line, srcFile, name, mode, &modeFlags);

    if (io::OpenFileEntry *open = io::FindOpenFileByName(name)) {
        io::ReportDebugError("File `%s' is already open in fopen (due to earlier %s on line %d, file `%s')", srcFile, line, name,
                             io::OpenFileList::ModeText(open->modeIndex), open->field0C, open->field10);
    }

    io::MsvcFile *file = crt_fopen(name, mode);
    if (file == nullptr)
        return nullptr;
    reinterpret_cast<io::RecordOpenFileFn>(0x0059F000)(file, 0, line, srcFile, name, mode, modeFlags);
    return file;
}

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

CC_CDECL io::OpenFileEntry *S4R_io_OpenFileList_FindByName(const char *name)
{
    io::OpenFileEntry *entry = io::OpenFileList::FindByName(name);
    S4R_NO_TAIL_JUMP();
    return entry;
}

CC_CDECL void S4R_io_OpenFileEntry_ReleaseStrings(io::OpenFileEntry *entry)
{
    entry->ReleaseStrings();
    S4R_NO_TAIL_JUMP();
}

CC_CDECL void S4R_io_ReportDebugError(const char *format, const char *srcFile, int32_t line, ...)
{
    va_list args;
    va_start(args, line);
    io::ReportDebugErrorV(format, srcFile, line, args);
    va_end(args);
    S4R_NO_TAIL_JUMP();
}

CC_CDECL io::MsvcFile *S4R_io_TrackedFopen(const char *name, const char *mode, const char *srcFile, int32_t line)
{
    io::MsvcFile *file = TrackedFopen(name, mode, srcFile, line);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return file;
}
