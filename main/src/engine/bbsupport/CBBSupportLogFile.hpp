/*
 * CBBSupportLogFile.hpp - engine::bbsupport::CBBSupportLogFile (BB_Support.dll, image base 0x18000000). Vtable 0x180051F4, size 0x128.
 * Layout: the vtable (+0x00), mode (+0x04: 1..3 select the file kind, 0 is the default), state (+0x08: 0 while a name may be set,
 * -1 after Close), newLineDone (+0x0C), the file handle (+0x10) and the file path (+0x14, 0x114 bytes).
 * Virtual slot 4 (vtable +0x10) is the write function called by Write and EnsureNewLine; it is not rebuilt.
 * Not rebuilt yet: Open (0x18001994), the functions at 0x18001832, 0x1800186B, 0x180012BC, 0x180012E9, 0x180018EA and 0x18001AAE,
 * the scalar and vector deleting destructors (0x18001252, 0x1800126E) and the init function 0x18001AED.
 */
#ifndef S4R_ENGINE_BBSUPPORT_CBBSUPPORTLOGFILE_HPP
#define S4R_ENGINE_BBSUPPORT_CBBSUPPORTLOGFILE_HPP

#include "msvc6.h"

namespace engine {
namespace bbsupport {

class CBBSupportLogFile {
public:
    /* 0x18001791 (thiscall, plain ret): default constructor, zeroes the fields and the path; returns this in eax */
    CBBSupportLogFile *Construct();
    /* 0x180011DA (thiscall, ret 4): copy constructor, copies the fields and the path, then sets the vtable; returns this */
    CBBSupportLogFile *CopyConstruct(const CBBSupportLogFile *src);
    /* 0x18001210 (thiscall, ret 4): operator=, copies the fields and the path; returns this */
    CBBSupportLogFile *Assign(const CBBSupportLogFile *src);
    /* 0x180017BE (thiscall, plain ret): sets the vtable, then Close */
    void Destruct();
    /* 0x180017F4 (stdcall(this, name), ret 8): copies name into the path (at most 0x113 characters) when state is 0 */
    void SetName(const char *name);
    /* 0x18001A72 (stdcall(this), ret 4): closes the handle (keeping the last error), state = -1, handle = 0 */
    void Close();
    /* 0x18001A50 (stdcall(this), ret 4): DeleteFileA on the path, keeping the last error */
    void DeleteLogFile();
    /* 0x1800196B (stdcall(this), ret 4): FlushFileBuffers on the handle when it is set, keeping the last error */
    void Flush();
    /* 0x1800194A (cdecl(this), plain ret): writes "\r\n" once (newLineDone 0 -> 1) */
    void EnsureNewLine();
    /* 0x180017CB (stdcall(this, mode), ret 8): when state == 0, mode = the argument if it is 0..3, else 0 */
    void SetMode(int newMode);
    /* 0x180018C4 (stdcall(this, str), ret 8): when str is not null, calls virtual slot 4 with (this, str, strlen(str)) */
    void Write(const char *str);
    /* 0x180011CB (stdcall, one argument: the log file; ret 4): true when the file handle (+0x10) is set; no caller is listed in the DLL */
    static bool HasHandle(const CBBSupportLogFile *logFile);

    void *vtable;        /* +0x00: 0x180051F4 */
    int32_t mode;        /* +0x04 */
    int32_t state;       /* +0x08 */
    int32_t newLineDone; /* +0x0C */
    void *handle;        /* +0x10 */
    char path[0x114];    /* +0x14 */
};

static_assert(offsetof(CBBSupportLogFile, vtable) == 0x00, "CBBSupportLogFile::vtable");
static_assert(offsetof(CBBSupportLogFile, mode) == 0x04, "CBBSupportLogFile::mode");
static_assert(offsetof(CBBSupportLogFile, state) == 0x08, "CBBSupportLogFile::state");
static_assert(offsetof(CBBSupportLogFile, newLineDone) == 0x0C, "CBBSupportLogFile::newLineDone");
static_assert(offsetof(CBBSupportLogFile, handle) == 0x10, "CBBSupportLogFile::handle");
static_assert(offsetof(CBBSupportLogFile, path) == 0x14, "CBBSupportLogFile::path");
static_assert(sizeof(CBBSupportLogFile) == 0x128, "CBBSupportLogFile size");

/* the hook thunk of HasHandle: keeps the stdcall convention and the ret 4 of its original entry */
bool CC_STDCALL S4R_CBBSupportLogFile_HasHandle(const CBBSupportLogFile *logFile);

} /* namespace bbsupport */
} /* namespace engine */

#endif
