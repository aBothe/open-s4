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
 *   0x59EE10 ParseOpenMode (cdecl, six arguments; ret 0) and 0x59F000 RecordOpenFile (cdecl, seven arguments; ret 0, eax = the entry):
 *   rebuilt here. 0x59ED00 TrackedFopen (cdecl, four arguments; ret 0): calls them by address; the C runtime's fopen stays original.
 *   Checked: syntax only (check.sh). Not built with build.cmd, not run in the game, checkrets not run.
 */
#include "s4.h"
#include "io/OpenFileList.hpp"
#include "BBSupportImports.h"
#include "engine/bbsupport/CBBFileException.hpp"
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

/* 0x59EE10 (cdecl, six arguments; ret 0; the caller pops them): the open mode parser (ParseOpenMode below). Called by address. */
typedef void (CC_CDECL *ParseOpenModeFn)(uint32_t fnIndex, int32_t line, const char *srcFile, const char *name, const char *mode, uint32_t *flags);
/* 0x59F000 (cdecl, seven arguments; ret 0; the caller pops them; eax = the new entry): RecordOpenFile below. Called by address. */
typedef OpenFileEntry *(CC_CDECL *RecordOpenFileFn)(MsvcFile *file, int32_t modeIndex, int32_t line, const char *srcFile, const char *name, const char *mode, uint32_t flags);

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

namespace {

/* the open mode table at 0x00666F38: entries of two dwords {name, flags}; the walk stops at an entry with a null name */
constexpr uintptr_t kOpenModeTable = 0x00666F38u;
/* the list holds at most this many entries; RecordOpenFile throws when it is full */
constexpr int32_t kOpenFileLimit = 0x80;

const char *OpenModeName(uint32_t index)
{
    return reinterpret_cast<const char *const *>(kOpenModeTable)[2 * index];
}

uint32_t OpenModeFlags(uint32_t index)
{
    return reinterpret_cast<const uint32_t *>(kOpenModeTable)[2 * index + 1];
}

/* strncmp(mode, name, strlen(name)) == 0: the name is a prefix of the mode */
bool HasPrefix(const char *mode, const char *name)
{
    for (; *name != '\0'; ++name, ++mode) {
        if (*mode != *name)
            return false;
    }
    return true;
}

/* strcmp(a, b) == 0 */
bool SameText(const char *a, const char *b)
{
    while (*a == *b && *a != '\0') {
        ++a;
        ++b;
    }
    return *a == *b;
}

/* 0x59F0B0 (cdecl, one argument; ret 0): a copy of the string in a block of its length plus one bytes (the terminator included) */
char *CopyText(const char *text)
{
    uint32_t length = 0;
    while (text[length] != '\0')
        ++length;
    char *copy = util::NewBytes<char>(length + 1);
    for (uint32_t i = 0; i <= length; ++i)
        copy[i] = text[i];
    return copy;
}

}  // namespace

/* 0x59EE10 (cdecl, six arguments; ret 0; the caller pops them): the open mode parser of the tracked fopen. The first argument
 * indexes the function-name table (ModeText: "fopen" on the fopen path) and is used only in the messages. The mode is matched
 * from the start of the mode table: the first entry whose name is a prefix of the mode. No entry: "Bad mode" is reported and
 * the flags are set to 1. Otherwise the entry's flags are written. The modes rw, wr, rwb and wrb are obsolete (reported). With
 * the flags 1 and 2 set and 8 clear, the update-mode warning is reported. */
void ParseOpenMode(uint32_t fnIndex, int32_t line, const char *srcFile, const char *name, const char *mode, uint32_t *flags)
{
    uint32_t index = 0;
    while (OpenModeName(index) != nullptr && !HasPrefix(mode, OpenModeName(index)))
        ++index;

    const char *entryName = OpenModeName(index);
    const char *fnName = OpenFileList::ModeText(static_cast<int32_t>(fnIndex));
    if (entryName == nullptr) {
        ReportDebugError("Bad mode \"%s\" supplied to %s to open file `%s'", srcFile, line, mode, fnName, name);
        *flags = 1;
        return;
    }

    const uint32_t entryFlags = OpenModeFlags(index);
    *flags = entryFlags;
    if (SameText(mode, "rw") || SameText(mode, "wr") || SameText(mode, "rwb") || SameText(mode, "wrb")) {
        ReportDebugError("mode \"%s\" is obsolete (use \"rb+\") -- was supplied to %s to open file `%s'", srcFile, line, mode, fnName,
                         name);
        return;
    }
    /* the entry's flag bits 1, 2 and 8 (tested by the original, not named) */
    if ((entryFlags & 1u) != 0 && (entryFlags & 2u) != 0 && (entryFlags & 8u) == 0) {
        ReportDebugError("Update mode \"%s\" specifies text file; \"%sb\" is probably intended -- was supplied to %s to open file `%s'",
                         srcFile, line, entryName, entryName, fnName, name);
    }
}

/* 0x59F000 (cdecl, seven arguments; ret 0; the caller pops them; eax = the new entry): records a newly opened file in the list.
 * The second argument is the mode index (0 on the fopen path). A full list (0x80 entries) throws a CBBFileException (cause 1, no
 * name) with _CxxThrowException and the throw info 0x60D930. */
OpenFileEntry *RecordOpenFile(MsvcFile *file, int32_t modeIndex, int32_t line, const char *srcFile, const char *name, const char *mode,
                              uint32_t flags)
{
    int32_t &count = OpenFileList::Count();
    if (count >= kOpenFileLimit) {
        /* the exception object lives in a plain buffer: the original keeps no destructor call on this path */
        alignas(8) unsigned char storage[sizeof(engine::bbsupport::CBBFileException)];
        /* the original's import of the constructor (BB_Support.dll, thiscall, cause and name) */
        BBSupportFileExceptionConstruct(storage, 1, nullptr);
        msvc6::CxxThrowException(storage, reinterpret_cast<const void *>(0x0060D930u));
    }

    OpenFileEntry *entry = &OpenFileList::Table()[count];
    ++count;
    entry->file = file;
    entry->name = CopyText(name);
    entry->field08 = CopyText(mode);
    entry->field0C = line;
    entry->field10 = CopyText(srcFile);
    entry->modeIndex = modeIndex;
    entry->field18 = flags;
    entry->field1C = 0;
    return entry;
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

CC_CDECL void S4R_io_ParseOpenMode(uint32_t fnIndex, int32_t line, const char *srcFile, const char *name, const char *mode, uint32_t *flags)
{
    io::ParseOpenMode(fnIndex, line, srcFile, name, mode, flags);
    S4R_NO_TAIL_JUMP();
}

CC_CDECL io::OpenFileEntry *S4R_io_RecordOpenFile(io::MsvcFile *file, int32_t modeIndex, int32_t line, const char *srcFile, const char *name,
                                                  const char *mode, uint32_t flags)
{
    io::OpenFileEntry *entry = io::RecordOpenFile(file, modeIndex, line, srcFile, name, mode, flags);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return entry;
}
