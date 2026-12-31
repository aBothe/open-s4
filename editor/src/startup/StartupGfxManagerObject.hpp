/* StartupGfxManagerObject.hpp - the life cycle of the editor's GfxManager object and its per-file records (S4Editor.exe):
 * the hook entry points of StartupGfxManagerObject.cpp. Addresses and conventions are in the comments there.
 *
 * Owner: these belong to editor::GfxManager (gfx area, GfxManager.hpp). They are free functions here because this area may
 * not change GfxManager.hpp; the gfx area should move them into the class. */
#ifndef S4E_STARTUP_STARTUPGFXMANAGEROBJECT_HPP
#define S4E_STARTUP_STARTUPGFXMANAGEROBJECT_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace startup {

/* 0x401100 (thiscall, two stack arguments: two flag bytes; ret 8; returns eax = the object). Guess: the first flag is the
 * allocator byte of the strings and the flag at +0xBF4; the second is the flag at +0xC0C. */
uintptr_t CC_THISCALL S4R_GfxManager_Construct(void *self, uint32_t firstFlag, uint32_t secondFlag);

/* 0x401390 (thiscall, no stack arguments; ret; returns eax = 0). Resets the vptr, disables every file (0x403050 with -1) and
 * frees the two strings at +0xBFC and +0xBE4 and the pointer at +0xBE8. */
uintptr_t CC_THISCALL S4R_GfxManager_Destruct(void *self);

/* 0x403050 (thiscall, one stack argument: the file, -1 for every file; ret 4; returns al = 1). Frees the records of the file
 * (or of all 40 files) and clears the last file loaded at +0xBF8 when it is that file. */
bool CC_THISCALL S4R_GfxManager_DisableGfxFile(void *self, int32_t file);

/* 0x401BC0 (thiscall, three stack arguments: the source string, the position and the count; ret 0xC; returns eax = this).
 * std::basic_string<char>(const string &, size_type position, size_type count) as VC6 builds it (msvc6_string.h). */
uintptr_t CC_THISCALL S4R_MsvcString_InitSubstring(void *self, const void *source, uintptr_t position, uintptr_t count);

} // namespace startup
} // namespace editor

#endif
