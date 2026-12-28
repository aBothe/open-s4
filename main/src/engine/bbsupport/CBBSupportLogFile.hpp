/*
 * CBBSupportLogFile.hpp - engine::bbsupport::CBBSupportLogFile (BB_Support.dll, image base 0x18000000). Vtable 0x180051F4, size 0x128.
 * Layout: the vtable (+0x00), mode (+0x04: 1..3 select the file kind, 0 is the default), state (+0x08: 0 while a name may be set,
 * -1 after Close), newLineDone (+0x0C), the file handle (+0x10) and the file path (+0x14, 0x114 bytes).
 * Virtual slot 4 (vtable +0x10) is the write function called by Write and EnsureNewLine: WriteBytes (CBBSupportLogFile_Open.cpp).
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
    /* 0x180012BC (stdcall(this), ret 4): when state is 0 and mode is 2, the virtual slot 9 (Open); returns handle != 0 */
    bool OpenIfNecessary();
    /* 0x18001994 (stdcall(this), ret 4; virtual slot 9): opens or creates the file named by path when mode, state, handle and path allow it;
       state becomes 1 when the handle is set, else -1 */
    void Open();
    /* 0x18001AAE (stdcall(this, dst, size), ret 12; virtual): CopyBoundedString of path into dst when mode and path are set (returns true),
       else of the empty string (returns false) */
    bool GetFilePath(char *dst, unsigned size);
    /* 0x18001832 (stdcall(this, mode, name), ret 12; virtual slot 3): SetMode (slot 1) and SetName (slot 2) through the table, then Open for
       modes 1 and 3 and DeleteLogFile (slot 10) for mode 2 */
    void SetFileModeAndPath(int32_t newMode, const char *name);
    /* 0x1800186B (stdcall(this, data, length), ret 12; virtual slot 4): WriteFile of length bytes when data and length are set; opens the file
       first through OpenIfNecessary; newLineDone is cleared when written */
    void WriteBytes(const void *data, unsigned length);
    /* the body of 0x180018EA (PrintF, virtual slot 6): formats fmt with args into a 0x400 byte buffer (the last byte forced to 0), writes it
       through the table's slot 4 and keeps the last error; does nothing when fmt is null */
    static void PrintFormatted(CBBSupportLogFile *logFile, const char *format, va_list args);
    /* 0x18003534 (stdcall(this, name), ret 8): SetName with "Trace.txt" when name is null or empty. The original is virtual in the trace
       object's table; the body only calls SetName, so it is kept as a member here */
    void SetFilePath(const char *name);
    /* 0x1800126E (thiscall, one argument, ret 4; vtable slot 0): vector deleting destructor, see CBBSupportLogFile_Deleting.cpp */
    /* 0x18001252 (thiscall, one argument: the flags; ret 4): Destruct, then operator delete (eax = this) when bit 0 is set */
    CBBSupportLogFile *ScalarDeletingDestructor(unsigned flags);
    CBBSupportLogFile *VectorDeletingDestructor(unsigned flags);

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

/* the hook thunks of the functions above: each keeps the convention and the ret N of its original entry */
bool CC_STDCALL S4R_CBBSupportLogFile_OpenIfNecessary(CBBSupportLogFile *self);
void CC_STDCALL S4R_CBBSupportLogFile_Open(CBBSupportLogFile *self);
bool CC_STDCALL S4R_CBBSupportLogFile_GetFilePath(CBBSupportLogFile *self, char *dst, unsigned size);
void CC_STDCALL S4R_CBBSupportLogFile_SetFileModeAndPath(CBBSupportLogFile *self, int32_t newMode, const char *name);
void CC_STDCALL S4R_CBBSupportLogFile_WriteBytes(CBBSupportLogFile *self, const void *data, unsigned length);
void CC_CDECL S4R_CBBSupportLogFile_PrintF(CBBSupportLogFile *self, const char *format, ...);
void CC_STDCALL S4R_CBBSupportLogFile_SetFilePath(CBBSupportLogFile *self, const char *name);
CBBSupportLogFile *CC_THISCALL S4R_CBBSupportLogFile_ScalarDeletingDestructor(CBBSupportLogFile *self, unsigned flags);
CBBSupportLogFile *CC_THISCALL S4R_CBBSupportLogFile_VectorDeletingDestructor(CBBSupportLogFile *self, unsigned flags);

} /* namespace bbsupport */
} /* namespace engine */

#endif
