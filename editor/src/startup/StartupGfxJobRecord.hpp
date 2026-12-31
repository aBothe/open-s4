/* StartupGfxJobRecord.hpp - the job record filler of the editor's GfxManager (S4Editor.exe): the hook entry point of
 * StartupGfxJobRecord.cpp. */
#ifndef S4E_STARTUP_STARTUPGFXJOBRECORD_HPP
#define S4E_STARTUP_STARTUPGFXJOBRECORD_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace startup {

/* 0x403630 (thiscall, five stack arguments: the output record, the kind, the index, the flags and a list of ten
 * (key, value) pairs; ret 0x14; returns eax = the frame table entry at the clamped index). Name guess: the record of one
 * job kind is filled from the list; the flag bits 0, 1 and 3 select the copies into the record (offsets 0, 0x58 and 0x34). */
uintptr_t CC_THISCALL S4R_GfxManager_FillJobRecord(void *self, uint8_t *record, uintptr_t kind, uintptr_t index, uintptr_t flags,
                                                   uintptr_t *list);

} // namespace startup
} // namespace editor

#endif
