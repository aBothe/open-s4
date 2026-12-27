/* io/FileLookup.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_FILELOOKUP_HPP
#define S4R_FILELOOKUP_HPP

#include "msvc6.h"

/* the result of the lookup: the file's size, and the library bits (the low byte: the file is inside the file library,
 * the next byte: it is also outside it) */
namespace io {
struct SFileLookup {
    uint32_t size;
    uint32_t library;
};

/* 0x4e0d30: FindFile(name, out): true if the file exists (in the archive, or on disk); out receives its size and the
 * library bits. An empty name, or a file that cannot be opened, gives false with out cleared. */
bool CC_CDECL S4R_FindFile(const char *name, io::SFileLookup *out);

/* Not part of the original (io/FileExists.cpp): whether an io::CFileEx open of the name would succeed, on disk or in the
 * archive, and a log line when not. Asked before an open whose failure the caller only catches, so that nothing is thrown. */
bool CanOpenFile(const char *name);

/* 0x4e3f60 (io/FileExists.cpp): true if the file can be opened through io::CFileEx (archive or disk) */
bool CC_CDECL S4R_FileExists(const char *name);
}

#endif