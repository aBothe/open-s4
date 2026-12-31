/* ObjectEntryLog.hpp - a log of 8-byte entries of the editor (guess: entries of a dword and two words, appended by 0x417110
 * and cleared when full). The append and the users of the entries are not ported; this class holds the setup, the reset
 * and the release of the buffer. Field names that are not read by the ported functions are neutral (unknown04, ...).
 *
 * Layout (from the listings): +0 active (1 after setup and reset), +4 and +8 zero, +0xC entries (allocated with 8 bytes
 * per entry), +0x10 capacity, +0x14 next index, +0x18 zero, +0x1C tag (the first argument of the setup), +0x20 zero,
 * +0x24 buffer (released by the unported 0x4171F0), +0x28 set to 1 by 0x4171F0. */
#ifndef EDITOR_OBJECTS_OBJECTENTRYLOG_HPP
#define EDITOR_OBJECTS_OBJECTENTRYLOG_HPP

#include <stddef.h>
#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace objects {

class ObjectEntryLog {
public:
    /* 0x417060 (thiscall, two arguments: the tag, the capacity; ret 8; returns this in eax): sets the fields and allocates
     * capacity * 8 bytes for the entries. */
    ObjectEntryLog *Initialize(uint32_t tag, uint32_t capacity);

    /* 0x4170F0 (thiscall, no arguments; ret; returns 0 in eax): clears the log for a new run of entries. */
    uint32_t Reset();

    /* 0x4171D0 (thiscall, no arguments; ret): releases the buffer through the unported 0x4171F0 when there is one, then
     * clears the field at +0x20. The eax value is not set. */
    void ReleaseBuffer();

    uint32_t active;     /* +0 */
    uint32_t unknown04;  /* +4 */
    uint32_t unknown08;  /* +8 */
    void *entries;       /* +0xC */
    uint32_t capacity;   /* +0x10 */
    uint32_t nextIndex;  /* +0x14 */
    uint32_t unknown18;  /* +0x18 */
    uint32_t tag;        /* +0x1C */
    uint32_t unknown20;  /* +0x20 */
    void *buffer;        /* +0x24 */
    uint32_t unknown28;  /* +0x28 */
};

static_assert(sizeof(ObjectEntryLog) == 0x2C, "eleven dwords");
static_assert(offsetof(ObjectEntryLog, active) == 0, "active at +0");
static_assert(offsetof(ObjectEntryLog, entries) == 0xC, "entries at +0xC");
static_assert(offsetof(ObjectEntryLog, capacity) == 0x10, "capacity at +0x10");
static_assert(offsetof(ObjectEntryLog, nextIndex) == 0x14, "nextIndex at +0x14");
static_assert(offsetof(ObjectEntryLog, tag) == 0x1C, "tag at +0x1C");
static_assert(offsetof(ObjectEntryLog, unknown20) == 0x20, "unknown20 at +0x20");
static_assert(offsetof(ObjectEntryLog, buffer) == 0x24, "buffer at +0x24");
static_assert(offsetof(ObjectEntryLog, unknown28) == 0x28, "unknown28 at +0x28");

/* Hook entries (the original's convention: ecx = this, ret N). */
ObjectEntryLog *CC_THISCALL S4R_ObjectEntryLog_Initialize(ObjectEntryLog *self, uint32_t tag, uint32_t capacity); /* 0x417060 */
uint32_t CC_THISCALL S4R_ObjectEntryLog_Reset(ObjectEntryLog *self);                                            /* 0x4170F0 */
void CC_THISCALL S4R_ObjectEntryLog_ReleaseBuffer(ObjectEntryLog *self);                                        /* 0x4171D0 */

} // namespace objects
} // namespace editor

#endif
