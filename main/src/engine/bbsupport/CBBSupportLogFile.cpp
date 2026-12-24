/*
 * CBBSupportLogFile.cpp - bodies of the rebuilt CBBSupportLogFile members (BB_Support.dll). See CBBSupportLogFile.hpp.
 */
#include "engine/WinApi.hpp"
#include "msvc6.h"
#include "engine/bbsupport/BBSupportImports.hpp"
#include "engine/bbsupport/CBBSupportLogFile.hpp"

namespace engine {
namespace bbsupport {

namespace {
const uintptr_t kVtable = 0x180051F4u;
const uintptr_t kNewLine = 0x18007260u; /* "\r\n" */
const unsigned kPathSize = 0x114;
const unsigned kPathCopyMax = 0x113; /* SetName copies at most this many characters */
} /* namespace */

/* 0x18001791: mode = state = newLineDone = 0, handle = 0; vtable = 0x180051F4; memset(path, 0, 0x114); returns this */
CBBSupportLogFile *CBBSupportLogFile::Construct()
{
    mode = 0;
    state = 0;
    newLineDone = 0;
    handle = nullptr;
    vtable = reinterpret_cast<void *>(kVtable);
    BB_memset(path, 0, kPathSize);
    return this;
}

/* 0x180011DA: mode, state, newLineDone and handle copied from src; path copied (0x114 bytes); vtable = 0x180051F4; returns this */
CBBSupportLogFile *CBBSupportLogFile::CopyConstruct(const CBBSupportLogFile *src)
{
    mode = src->mode;
    state = src->state;
    newLineDone = src->newLineDone;
    handle = src->handle;
    for (unsigned i = 0; i < kPathSize; ++i) {
        path[i] = src->path[i];
    }
    vtable = reinterpret_cast<void *>(kVtable);
    return this;
}

/* 0x18001210: mode, state, newLineDone and handle copied from src; path copied (0x114 bytes); returns this (no vtable store) */
CBBSupportLogFile *CBBSupportLogFile::Assign(const CBBSupportLogFile *src)
{
    mode = src->mode;
    state = src->state;
    newLineDone = src->newLineDone;
    handle = src->handle;
    for (unsigned i = 0; i < kPathSize; ++i) {
        path[i] = src->path[i];
    }
    return this;
}

/* 0x180017BE: mov [ecx], 0x180051F4; push ecx; call Close (0x18001A72) */
void CBBSupportLogFile::Destruct()
{
    vtable = reinterpret_cast<void *>(kVtable);
    Close();
    S4R_NO_TAIL_JUMP();
}

/* 0x180017F4: when state == 0 and name != null: memset(path, 0, 0x114), then copy up to 0x113 characters of name */
void CBBSupportLogFile::SetName(const char *name)
{
    if (state != 0) {
        return;
    }
    BB_memset(path, 0, kPathSize);
    if (name == nullptr) {
        return;
    }
    for (unsigned i = 0; i < kPathCopyMax; ++i) {
        char c = name[i];
        if (c == 0) {
            break;
        }
        path[i] = c;
    }
}

/* 0x18001A72: when handle != 0: err = GetLastError(); state = -1; CloseHandle(handle); handle = 0; SetLastError(err).
   Otherwise state = -1 and handle = 0. */
void CBBSupportLogFile::Close()
{
    if (handle == nullptr) {
        state = -1;
        handle = nullptr;
        return;
    }
    unsigned err = engine::winapi::kernel32::GetLastError();
    state = -1;
    void *h = handle;
    handle = nullptr;
    engine::winapi::kernel32::CloseHandle(h);
    engine::winapi::kernel32::SetLastError(err);
}

/* 0x18001A50: err = GetLastError(); DeleteFileA(path); SetLastError(err) */
void CBBSupportLogFile::DeleteLogFile()
{
    unsigned err = engine::winapi::kernel32::GetLastError();
    engine::winapi::kernel32::DeleteFileA(path);
    engine::winapi::kernel32::SetLastError(err);
}

/* 0x1800196B: when handle != 0: err = GetLastError(); FlushFileBuffers(handle); SetLastError(err) */
void CBBSupportLogFile::Flush()
{
    if (handle == nullptr) {
        return;
    }
    unsigned err = engine::winapi::kernel32::GetLastError();
    engine::winapi::kernel32::FlushFileBuffers(handle);
    engine::winapi::kernel32::SetLastError(err);
}

/* 0x1800194A: when newLineDone == 0: Write("\r\n") (virtual slot 4 with length 2), then newLineDone = 1 */
void CBBSupportLogFile::EnsureNewLine()
{
    if (newLineDone != 0) {
        return;
    }
    Write(reinterpret_cast<const char *>(kNewLine));
    newLineDone = 1;
}

/* 0x180017CB: when state == 0: mode = newMode if newMode is 0..3, else 0 */
void CBBSupportLogFile::SetMode(int newMode)
{
    if (state != 0) {
        return;
    }
    if (newMode != 0 && newMode != 1 && newMode != 2 && newMode != 3) {
        newMode = 0;
    }
    mode = newMode;
}

/* 0x180018C4: when str != null: len = strlen(str); (*vtable[4])(this, str, len) */
void CBBSupportLogFile::Write(const char *str)
{
    if (str == nullptr) {
        return;
    }
    unsigned len = static_cast<unsigned>(BB_strlen(str));
    void **vt = *reinterpret_cast<void ***>(this);
    auto slot = reinterpret_cast<void(CC_STDCALL *)(CBBSupportLogFile *, const char *, unsigned)>(vt[4]);
    slot(this, str, len);
    S4R_NO_TAIL_JUMP();
}

} /* namespace bbsupport */
} /* namespace engine */
