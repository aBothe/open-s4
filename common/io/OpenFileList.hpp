/* io/OpenFileList.hpp - BaseLib's list of open files: a static array of OpenFileEntry (the exe's place was 0x00A32ED8, its
 * count 0x00666FEC; both are variables now). The list is filled by the tracked fopen (0x59ED00, original; it calls the rebuilt RecordOpenFile at 0x59F000). */
#ifndef S4R_OPENFILELIST_HPP
#define S4R_OPENFILELIST_HPP

#include <stdint.h>
#include "io/FileCommon.hpp"
#include "io/OpenFileEntry.hpp"
#include "io/MsvcFile.hpp"

namespace io {

struct OpenFileList {
    /* the list holds at most this many entries; RecordOpenFile throws when it is full */
    static constexpr int32_t kMaximumEntries = 0x80;

    /* the number of entries in use (the exe's start value is 3: the three standard streams) */
    static int32_t &Count() { return s_count; }

    /* the array itself (not a pointer to it): entry i is at Table()[i] */
    static OpenFileEntry *Table() { return s_entries; }

private:
    static inline OpenFileEntry s_entries[kMaximumEntries] = {};
    static inline int32_t s_count = 3;

public:

    /* 0x59EC00: fills the first three entries, the standard streams; a program calls it before it opens a file */
    static void InitialiseStandardStreams();

    /* 0x59F1D0 (cdecl, one argument; ret 0): the entry whose FILE* is the argument, or null */
    static OpenFileEntry *FindByFile(MsvcFile *file);

    /* 0x59F160 (cdecl, one argument; ret 0): the entry whose name is the argument, or null */
    static OpenFileEntry *FindByName(const char *name);

    /* the function name of an entry's modeIndex (0x00666FD8 of the original) */
    static const char *ModeText(int32_t index)
    {
        static constexpr const char *names[5] = {"fopen", "freopen", "tmpfile", "remove", "rename"};
        return names[index];
    }
};

/* 0x59ED00 (cdecl, four arguments, ret 0): BaseLib's tracked fopen. The name, mode, the source file and line of the call. Reports
 * a null name or mode, and an already open name, through the error reporter; the file is opened with the C runtime's fopen and
 * recorded in the list. Gives the FILE* or null. Declared in io/FileCommon.hpp as TrackedFopen. */

/* 0x59EDB0 (cdecl: the format, the source file, the line, then the arguments of the format; ret 0): BaseLib's error reporter.
 * The format's arguments start after the line (the fourth argument). The text is sent to the trace at level 2. */
void ReportDebugError(const char *format, const char *srcFile, int32_t line, ...);
void ReportDebugErrorV(const char *format, const char *srcFile, int32_t line, va_list args);

/* 0x59F210 (cdecl, four arguments; ret 0): the entry of a FILE* given to a close or read call. The caller passes the
 * name of the function (fn) and the source file and line. A null FILE* or an unknown one is reported through BaseLib's
 * error reporter (0x59EDB0) and gives null. */
OpenFileEntry *FindOpenFile(MsvcFile *file, const char *fn, const char *srcFile, int32_t line);

/* 0x59F0F0 (cdecl, one argument; ret 0): removes an entry. The original releases its three strings (0x59F120), then
 * moves the last entry into its place. */
void RemoveOpenFile(OpenFileEntry *entry);

/* 0x59EE10 (cdecl, six arguments; ret 0): the open mode parser of the tracked fopen; flags receives the mode's flags (or 1) */
void ParseOpenMode(uint32_t fnIndex, int32_t line, const char *srcFile, const char *name, const char *mode, uint32_t *flags);

/* 0x59F000 (cdecl, seven arguments; ret 0; eax = the new entry): records a newly opened file in the list */
OpenFileEntry *RecordOpenFile(MsvcFile *file, int32_t modeIndex, int32_t line, const char *srcFile, const char *name, const char *mode,
                              uint32_t flags);

} // namespace io

/* the hooks for the original addresses (declared for main\src\GameStart.cpp) */
CC_CDECL void S4R_io_InitialiseStandardStreams();                                                                     /* 0x59EC00 */
CC_CDECL io::OpenFileEntry *S4R_io_FindOpenFile(io::MsvcFile *file, const char *fn, const char *srcFile, int32_t line); /* 0x59F210 */
CC_CDECL void S4R_io_RemoveOpenFile(io::OpenFileEntry *entry);                                                        /* 0x59F0F0 */
CC_CDECL io::OpenFileEntry *S4R_io_OpenFileList_FindByFile(io::MsvcFile *file);                                       /* 0x59F1D0 */
CC_CDECL io::OpenFileEntry *S4R_io_OpenFileList_FindByName(const char *name);                                         /* 0x59F160 */
CC_CDECL void S4R_io_OpenFileEntry_ReleaseStrings(io::OpenFileEntry *entry);                                          /* 0x59F120 */
CC_CDECL void S4R_io_ReportDebugError(const char *format, const char *srcFile, int32_t line, ...);                    /* 0x59EDB0 */
CC_CDECL io::MsvcFile *S4R_io_TrackedFopen(const char *name, const char *mode, const char *srcFile, int32_t line);     /* 0x59ED00 */
CC_CDECL void S4R_io_ParseOpenMode(uint32_t fnIndex, int32_t line, const char *srcFile, const char *name, const char *mode, uint32_t *flags); /* 0x59EE10 */
CC_CDECL io::OpenFileEntry *S4R_io_RecordOpenFile(io::MsvcFile *file, int32_t modeIndex, int32_t line, const char *srcFile, const char *name, const char *mode, uint32_t flags); /* 0x59F000 */

#endif
