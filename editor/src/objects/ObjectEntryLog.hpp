/* ObjectEntryLog.hpp - a log of 8-byte entries of the editor (guess: entries of a dword and two words, appended by 0x417110
 * and cleared when full). The append (Append) is ported; the users of the entries are not. The class holds the setup, the
 * reset, the release of the buffer and the append. Field names that are not read by the ported functions are neutral (unknown04, ...).
 *
 * Layout (from the listings): +0 active (1 after setup and reset), +4 and +8 zero, +0xC entries (allocated with 8 bytes
 * per entry), +0x10 capacity, +0x14 next index, +0x18 zero, +0x1C tag (the first argument of the setup), +0x20 zero,
 * +0x24 buffer (set means: undo to the mark), +0x28 set to 1 while Undo or Redo run. */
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

    /* 0x4171D0 (thiscall, no arguments; ret): when the buffer field is set, undoes down to the mark (0x4171F0), then
     * clears the field at +0x20. The eax value is not set. */
    void ReleaseBuffer();

    /* 0x4170B0 (thiscall, no arguments; ret): frees the entries (+0xC) through the unported 0x44452E (cdecl, one argument:
     * the block; the caller pops it: guess free). The pointer is not cleared. */
    void ReleaseEntries();

    /* 0x4171C0 (thiscall, no arguments; ret; returns nextIndex in eax): stores 1 in the buffer field (+0x24, as the
     * original does) and nextIndex in the field at +0x20. Guess: marks the log as holding its entries from nextIndex. */
    uint32_t MarkBufferedAtNextIndex();

    /* One entry of the log, 8 bytes (+0 value, +4 secondary word, +6 kind word). The names are guesses. */
    struct Entry {
        uint32_t value;
        uint16_t secondary;
        uint16_t kind;
    };

    /* 0x417110 (thiscall, three arguments: the value, the kind, the secondary; ret 0xC; returns in eax what the original
     * leaves there). For kinds 0, 1 and 14 it first calls the engine's UpdateWorldPosition (stdcall, the engine pointer
     * of the global at 0x46CE60 and the value; the call is skipped when the pointer is null). Then, when the field at
     * +0x28 is zero, it appends an entry at nextIndex; a full log is reset (0x4170F0) and the active and unknown04
     * fields are set to 1. */
    uint32_t Append(uint32_t value, uint32_t kind, uint32_t secondary);

    /* 0x4171F0 (thiscall, one argument; ret 4): applies the entries backwards, down to the mark at +0x20 when toMark is
     * nonzero */
    void Undo(uint32_t toMark);

    /* 0x417690 (thiscall, no arguments; ret): applies the entries that Undo took back */
    void Redo();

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
void CC_THISCALL S4R_ObjectEntryLog_ReleaseEntries(ObjectEntryLog *self);                                       /* 0x4170B0 */
uint32_t CC_THISCALL S4R_ObjectEntryLog_MarkBufferedAtNextIndex(ObjectEntryLog *self);                          /* 0x4171C0 */
uint32_t CC_THISCALL S4R_ObjectEntryLog_Append(ObjectEntryLog *self, uint32_t value, uint32_t kind, uint32_t secondary); /* 0x417110 */
void CC_THISCALL S4R_ObjectEntryLog_Undo(ObjectEntryLog *self, uint32_t toMark);                                /* 0x4171F0 */
void CC_THISCALL S4R_ObjectEntryLog_Redo(ObjectEntryLog *self);                                                 /* 0x417690 */

} // namespace objects
} // namespace editor

#endif
