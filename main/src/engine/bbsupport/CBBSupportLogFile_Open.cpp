/*
 * CBBSupportLogFile_Open.cpp - the file functions of CBBSupportLogFile (BB_Support.dll): OpenIfNecessary (0x180012BC), Open (0x18001994),
 * GetFilePath (0x18001AAE), SetFileModeAndPath (0x18001832), WriteBytes (0x1800186B), PrintFormatted (the body of 0x180018EA) and
 * SetFilePath (0x18003534). See CBBSupportLogFile.hpp. The names are guesses from what the bodies do.
 */
#include "engine/WinApi.hpp"
#include "msvc6.h"
#include "engine/bbsupport/BBSupportEnvironment.hpp"
#include "engine/bbsupport/BBSupportImports.hpp"
#include "engine/bbsupport/CBBSupportLogFile.hpp"
#include "engine/bbsupport/RebuiltBBSupport.hpp"

namespace engine {
namespace bbsupport {

namespace {

/* 0x18007294: the cache of SupportFlags (BBSupportEnvironment keeps it; 0x80000000 until the registry is read) */
inline int32_t &SupportFlagsCache() { return GAME_VAR(int32_t, 0x18007294u); }

/* 0x18005304: the default name "Trace.txt" of SetFilePath */
inline const char *DefaultTraceFileName() { return reinterpret_cast<const char *>(0x18005304u); }

/* 0x18007B24: the empty string GetFilePath copies when no path is set */
inline const char *EmptyText() { return reinterpret_cast<const char *>(0x18007B24u); }

/* the size of the PrintF buffer: the original's frame reserves 0x400 bytes for it */
const unsigned kPrintBufferSize = 0x400;

} /* namespace */

/* 0x180012BC (stdcall, ret 4): cmp [esi+8], 0 (state); cmp [esi+4], 2 (mode); both: call [vtable + 0x24] (slot 9, Open) ; return handle != 0 */
bool CBBSupportLogFile::OpenIfNecessary()
{
    if (state == 0 && mode == 2) {
        reinterpret_cast<void(CC_STDCALL *)(CBBSupportLogFile *)>(VFUNC(this, 9))(this);
    }
    return handle != nullptr;
}

/* 0x18001994 (stdcall, ret 4; slot 9): the open of the path. It runs only when mode != 0, state == 0, handle == null and path is not empty.
   Last error: saved, reset to 0 for the open, restored at the end. The creation: CREATE_ALWAYS (2), or OPEN_ALWAYS (4) for mode 3, with
   GENERIC_WRITE and FILE_SHARE_READ; the attributes are FILE_ATTRIBUTE_NORMAL, plus FILE_FLAG_WRITE_THROUGH unless SupportFlags bit 1 is set.
   Mode 3 seeks to the end. state = 1 when the handle is valid, else -1. */
void CBBSupportLogFile::Open()
{
    if (mode == 0 || state != 0 || handle != nullptr || path[0] == 0) {
        return;
    }
    unsigned savedError = engine::winapi::kernel32::GetLastError();
    engine::winapi::kernel32::SetLastError(0);

    int32_t supportFlags = SupportFlagsCache();
    if (supportFlags < 0) {
        supportFlags = static_cast<int32_t>(BBSupportEnvironment::SupportFlags());
    }
    uint32_t attributes = (supportFlags & 2) != 0 ? 0x80u : 0x80000080u;
    uint32_t creationDisposition = (mode == 3) ? 4u : 2u;

    handle = ::CreateFileA(path, 0x40000000u, 1u, nullptr, creationDisposition, attributes, nullptr);
    if (handle == INVALID_HANDLE_VALUE) {
        handle = nullptr;
    } else if (mode == 3) {
        engine::winapi::kernel32::SetFilePointer(handle, 0, nullptr, 2u);
    }
    state = handle != nullptr ? 1 : -1;
    engine::winapi::kernel32::SetLastError(savedError);
}

/* 0x18001AAE (stdcall, ret 12): when mode != 0 and path is not empty: CopyBoundedString(dst, path, size) and true; else
   CopyBoundedString(dst, "", size) and false */
bool CBBSupportLogFile::GetFilePath(char *dst, unsigned size)
{
    if (mode != 0 && path[0] != 0) {
        RebuiltBBSupport::CopyBoundedString(dst, path, size);
        return true;
    }
    RebuiltBBSupport::CopyBoundedString(dst, EmptyText(), size);
    return false;
}

/* 0x18001832 (stdcall, ret 12; slot 3): SetMode(newMode) (slot 1), SetName(name) (slot 2), then by the mode the object now holds:
   1 and 3 call slot 9 (Open), 2 calls slot 10 (DeleteLogFile); others do nothing */
void CBBSupportLogFile::SetFileModeAndPath(int32_t newMode, const char *name)
{
    reinterpret_cast<void(CC_STDCALL *)(CBBSupportLogFile *, int32_t)>(VFUNC(this, 1))(this, newMode);
    reinterpret_cast<void(CC_STDCALL *)(CBBSupportLogFile *, const char *)>(VFUNC(this, 2))(this, name);
    if (mode == 1 || mode == 3) {
        reinterpret_cast<void(CC_STDCALL *)(CBBSupportLogFile *)>(VFUNC(this, 9))(this);
    } else if (mode == 2) {
        reinterpret_cast<void(CC_STDCALL *)(CBBSupportLogFile *)>(VFUNC(this, 10))(this);
    }
}

/* 0x1800186B (stdcall, ret 12; slot 4): when data and length are set and OpenIfNecessary succeeds: newLineDone = 0 and WriteFile(handle,
   data, length, &written, null); the last error is kept */
void CBBSupportLogFile::WriteBytes(const void *data, unsigned length)
{
    if (data == nullptr || length == 0) {
        return;
    }
    if (!OpenIfNecessary()) {
        return;
    }
    newLineDone = 0;
    unsigned savedError = engine::winapi::kernel32::GetLastError();
    DWORD written = 0;
    engine::winapi::kernel32::WriteFile(handle, data, length, &written, nullptr);
    engine::winapi::kernel32::SetLastError(savedError);
}

/* the body of 0x180018EA (cdecl with this on the stack; slot 6): for a non-null format, the last error is kept; wvsprintfA into a 0x400
   byte buffer; the last byte is forced to 0; the length is strlen; the table's slot 4 (WriteBytes) gets (buffer, length); the last error is
   restored */
void CBBSupportLogFile::PrintFormatted(CBBSupportLogFile *logFile, const char *format, va_list args)
{
    if (format == nullptr) {
        return;
    }
    unsigned savedError = engine::winapi::kernel32::GetLastError();
    char buffer[kPrintBufferSize];
    ::wvsprintfA(buffer, format, args);
    buffer[kPrintBufferSize - 1] = 0;
    unsigned length = static_cast<unsigned>(BB_strlen(buffer));
    reinterpret_cast<void(CC_STDCALL *)(CBBSupportLogFile *, const char *, unsigned)>(VFUNC(logFile, 4))(logFile, buffer, length);
    engine::winapi::kernel32::SetLastError(savedError);
}

/* 0x18003534 (stdcall, ret 8): SetName(name), with "Trace.txt" when name is null or empty */
void CBBSupportLogFile::SetFilePath(const char *name)
{
    if (name == nullptr || name[0] == 0) {
        name = DefaultTraceFileName();
    }
    SetName(name);
}

/* the hook thunks: each keeps the convention and the ret N of its original entry */
bool CC_STDCALL S4R_CBBSupportLogFile_OpenIfNecessary(CBBSupportLogFile *self)
{
    return self->OpenIfNecessary();
}

void CC_STDCALL S4R_CBBSupportLogFile_Open(CBBSupportLogFile *self)
{
    self->Open();
}

bool CC_STDCALL S4R_CBBSupportLogFile_GetFilePath(CBBSupportLogFile *self, char *dst, unsigned size)
{
    return self->GetFilePath(dst, size);
}

void CC_STDCALL S4R_CBBSupportLogFile_SetFileModeAndPath(CBBSupportLogFile *self, int32_t newMode, const char *name)
{
    self->SetFileModeAndPath(newMode, name);
}

void CC_STDCALL S4R_CBBSupportLogFile_WriteBytes(CBBSupportLogFile *self, const void *data, unsigned length)
{
    self->WriteBytes(data, length);
}

/* varargs entry: the cdecl frame of the original (this, format, arguments...) */
void CC_CDECL S4R_CBBSupportLogFile_PrintF(CBBSupportLogFile *self, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    CBBSupportLogFile::PrintFormatted(self, format, args);
    va_end(args);
}

void CC_STDCALL S4R_CBBSupportLogFile_SetFilePath(CBBSupportLogFile *self, const char *name)
{
    self->SetFilePath(name);
}

} /* namespace bbsupport */
} /* namespace engine */
