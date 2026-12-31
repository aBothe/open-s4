/* StartupGfxManagerObject.hpp - the life cycle of the editor's GfxManager object and its per-file records (S4Editor.exe):
 * the hook entry points of StartupGfxManagerObject.cpp. Addresses and conventions are in the comments there.
 *
 * Owner: these belong to editor::GfxManager (gfx area, GfxManager.hpp). They are free functions here because this area may
 * not change GfxManager.hpp; the gfx area should move them into the class. */
#pragma once

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace startup {

/* 0x401100 (thiscall, two stack arguments: two flag bytes; ret 8; returns eax = the object). Guess: the first flag is the
 * allocator byte of the strings and the flag at +0xBF4; the second is the flag at +0xC0C. */
uintptr_t CC_THISCALL S4R_GfxManager_Construct(void *self, uint32_t firstFlag, uint32_t secondFlag);

/* 0x401390 (thiscall, no stack arguments; ret; returns eax = 0). The original resets the vptr first (not kept: no vtable in the
 * rebuild), disables every file (0x403050 with -1) and frees the two strings at +0xBFC and +0xBE4.
 * Callers of the object (all of them, by the references to the global 0x48DB10 and to the object's pointer): the constructor
 * and destructor, Init (0x4014E0), EnableGfxFile (0x401660), PutAccessoryIcons (0x4046E0), PutLandscapeObjects (0x404730),
 * DisableGfxFile, the unported helper 0x4037A0 with its frame-count wrappers 0x4033A0..0x403400 (direct calls only), and
 * GetJobFrameCount (0x403420, direct calls only). None of them calls through the object. */
uintptr_t CC_THISCALL S4R_GfxManager_Destruct(void *self);

/* 0x403050 (thiscall, one stack argument: the file, -1 for every file; ret 4; returns al = 1). Frees the records of the file
 * (or of all 40 files) and clears the last file loaded at +0xBF8 when it is that file. */
bool CC_THISCALL S4R_GfxManager_DisableGfxFile(void *self, int32_t file);

/* 0x401BC0 (thiscall, three stack arguments: the source string, the position and the count; ret 0xC; returns eax = this).
 * std::basic_string<char>(const string &, size_type position, size_type count) as VC6 builds it (msvc6_string.h). */
uintptr_t CC_THISCALL S4R_MsvcString_InitSubstring(void *self, const void *source, uintptr_t position, uintptr_t count);

} // namespace startup
} // namespace editor
