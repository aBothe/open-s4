/* StartupGfxFileTables.hpp - the lookups of the editor's GfxManager object (S4Editor.exe) that read its per-file tables: the
 * hook entry points of StartupGfxFileTables.cpp. Addresses and conventions are in the comments there.
 *
 * Owner: these are members of editor::GfxManager (gfx area, GfxManager.hpp). They are free functions here because this area
 * may not change GfxManager.hpp; the gfx area should move them into the class. The object's fields are read at their byte
 * offsets (the layout is not declared yet, see GfxManager.hpp), and the tables are pointers to arrays with a 0x14-byte header.
 * Rewrite boundary: the helpers 0x4032F0, 0x4033A0, 0x4033C0, 0x4033E0 and 0x403420 stay in S4Editor.exe (0x403420 is not
 * ported). */
#ifndef S4E_STARTUP_STARTUPGFXFILETABLES_HPP
#define S4E_STARTUP_STARTUPGFXFILETABLES_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace startup {

/* 0x403200 (thiscall, two stack arguments: the pair and the index; ret 8; returns eax) */
uintptr_t CC_THISCALL S4R_GfxManager_LastFileRecordPair(void *self, uintptr_t *pair, uintptr_t index);

/* 0x403250 (thiscall, three stack arguments: the pair, the index and a third argument the code does not read; ret 0xC;
 * returns eax) */
uintptr_t CC_THISCALL S4R_GfxManager_PreviousRecordPair(void *self, uintptr_t *pair, uintptr_t index, uintptr_t unusedArgument);

/* 0x403280 (thiscall, five stack arguments; ret 0x14; returns eax) */
uintptr_t CC_THISCALL S4R_GfxManager_FrameRecordPair(void *self, uintptr_t *pair, uintptr_t file, uintptr_t frame, uintptr_t job,
                                                     uintptr_t index);

/* 0x403310 (thiscall, two stack arguments: file and job; ret 8; returns eax). The name comes from its trace text. */
uintptr_t CC_THISCALL S4R_GfxManager_GetSettlerFirstJob(void *self, uintptr_t file, uintptr_t job);

/* 0x403380 (thiscall, one stack argument: file; ret 4; returns eax = (entry - 0x14) >> 2 of the table at +0x70C) */
uintptr_t CC_THISCALL S4R_GfxManager_IndexOf70CEntry(void *self, uintptr_t file);

/* 0x403800 (thiscall, four stack arguments; ret 0x10; returns eax = the pair's address) */
uintptr_t CC_THISCALL S4R_GfxManager_DirectionRecordPair(void *self, uintptr_t *pair, uintptr_t file, uintptr_t slot,
                                                         uintptr_t value);

/* 0x4037A0 (thiscall, four stack arguments; ret 0x10; returns eax = the pair's address) */
uintptr_t CC_THISCALL S4R_GfxManager_SlotRecordPair(void *self, uintptr_t *pair, uintptr_t file, uintptr_t frame,
                                                    uintptr_t entryIndex);

/* 0x403860 (thiscall, seven stack arguments; ret 0x1C; returns eax = the last value written, see the .cpp) */
uintptr_t CC_THISCALL S4R_GfxManager_FileRecordSet(void *self, uintptr_t *record, uintptr_t file, uintptr_t frame, uintptr_t entry,
                                                   uintptr_t limit, uintptr_t secondFrame, uintptr_t secondEntry);

/* 0x403910 (thiscall, two stack arguments: the pair and the index; ret 8; returns eax) */
uintptr_t CC_THISCALL S4R_GfxManager_FirstRecordValue(void *self, uintptr_t *pair, uintptr_t index);

/* 0x4046E0 (thiscall, no stack arguments; ret; returns al = 1). Guess from the call: it puts the accessory icons of the
 * 96 entries of two tables through IGfxEngine::PutAccessoryIcon. */
bool CC_THISCALL S4R_GfxManager_PutAccessoryIcons(void *self);

} // namespace startup
} // namespace editor

#endif
