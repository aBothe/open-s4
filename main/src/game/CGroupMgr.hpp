/* game/CGroupMgr.hpp - the group manager (RTTI CGroupMgr, vtable 0x5CC298). The table of 204-byte entries that starts at +0x68 and is indexed by 11 * a + b (a and b are the two stack arguments).
 * Slot 3 (0x474650) reads the dword at the entry's +0x68; slot 4 (0x474680) returns the address of the entry's +0x6C. */
#ifndef S4R_GAME_CGROUPMGR_HPP
#define S4R_GAME_CGROUPMGR_HPP

#include "msvc6.h"

namespace io {
namespace stream {
class CMemStream;
}
}

class CGroupMgr {
public:
    /* the entry table index for (a, b): 11 * a + b */
    static uint32_t EntryIndex(uint32_t a, uint32_t b) { return 11u * a + b; }

    /* 0x474650 (vtable slot 3; thiscall, two stack arguments, ret 8): the dword at the entry's +0x68 */
    int32_t ValueAt68(uint32_t a, uint32_t b);

    /* 0x474610 (vtable slot 2; thiscall, no arguments; ret 0): clears the 0x63 bytes of flags at +4 and the dword at +0x68 of the
     * 99 entries (9 rows of 11, 204 bytes apart) */
    void ClearEntries();

    /* 0x474E90 (vtable slot 0; stdcall, two stack arguments (group, stream), ret 8; the vtable's thiscall object is not used):
     * clears the group's entries, then reads the group's contents from the stream: the tag 0x3257F159 and the constants 1, 10 and
     * 100 (each read as a dword that must equal the constant), then for each of the 99 entries the flag byte (read as 0..0xFF) and the
     * word count (0..100), with each word read as 0..0xFFFF and appended to the entry; ends with the tag 0x3257F151. */
    static void Load(CGroupMgr *group, io::stream::CMemStream *ar);

    /* 0x474F60 (vtable slot 1; stdcall, two stack arguments (group, stream), ret 8): writes the same layout as Load: the tag
     * 0x3257F159, the constants 1, 10 and 100, then for each of the 99 entries the flag byte, the word count and the words, and the
     * tag 0x3257F151. */
    static void Save(CGroupMgr *group, io::stream::CMemStream *ar);

    /* the task record that DispatchTasks sends to an object (0x18 bytes; the vtable is the task vtable 0x5C2524; type 0x11, sub 0xD) */
    struct DispatchRecord {
        void *vtbl;        /* +0x00: 0x005C2524 */
        int32_t type;      /* +0x04: 0x11 */
        int32_t sub;       /* +0x08: 0xD */
        uint32_t flags;    /* +0x0C: the flags argument of DispatchTasks */
        uint32_t pos;      /* +0x10: the cell of the walk list (zero on the flags path) */
        uint32_t target;   /* +0x14: (y << 16) + x (zero on the flags path) */
    };

    /* the cell list that 0x474440 fills for the walk (its `this`): the last index at +0x00 (the number of cells less one), the
     * index of the next cell at +0x04 and up to 100 cells from +0x08 (the first one is the start cell) */
    struct CellList {
        int32_t count;        /* +0x00 */
        int32_t index;        /* +0x04 */
        uint32_t cells[100];  /* +0x08 */
    };

    /* 0x474C70 (vtable slot 10; the object in ecx is not used; five stack arguments: count, ids, x, y, flags; ret 0x14; no result that
     * the callers read). ids holds count object ids; an object is usable when it exists and (its flags & 0x2008000) == 0x2000000.
     * The first usable object decides the path: with flags & 8 every usable object from there on gets the record {flags, 0, 0}
     * (slot 20 of the object); otherwise 0x474440 (not rebuilt, called by address) fills a CellList of the walk from (x, y) for
     * `count` and the mode (3 when the first object's kind is 4, else 1) at the first object's position, and each usable object gets
     * the cell at the list's index (the index then goes on, back to 0 past count) and (y << 16) + x. */
    static void DispatchTasks(int32_t count, const uint16_t *ids, uint32_t x, uint32_t y, uint32_t flags);

    /* 0x4746B0 (vtable slot 5; thiscall, three stack arguments (group, index, kind), ret 0xC; returns bool): the table object
     * CObjectList[kind] must exist, have group (byte +0x20 >> 4) equal to group, and not have bit `index` in its slot-21 mask; the entry
     * (group, index) must hold fewer than 100 words. Otherwise, when the table's word at +0xC is 0x2C and its byte at +0xA is odd, the
     * entry's flag byte bit 0 must be clear and the mask must be zero; the table's slot 22 is called with (index << 12) | bit, slot 23 is
     * called with 0x800 on the table of each word in the entry, and bit 0 of the flag byte is set. Otherwise the table's slot 23 is called
     * with the bit, and its result must contain the bit. Then `kind` is appended to the entry and true is returned. */
    bool AddWord(uint32_t group, uint32_t index, uint32_t kind);

    /* 0x4747E0 (vtable slot 6; thiscall, three stack arguments (group, index, kind), ret 0xC; returns bool): the table object
     * CObjectList[kind] must exist, have group (byte +0x20 >> 4) equal to group, and have bit `index` in its slot-21 mask; else false.
     * The word `kind` (low 16 bits) is removed from the entry (group, index) (+0x68: count, words from +4) by moving the last word into
     * its place. Then, when the table's word at +0xC is 0x2C and its byte at +0xA is odd, the table's slot 22 is called with 0 and bit 0
     * of the flag byte of the entry is cleared; the words of the entry are used as the kinds of tables that get their slot 24 called
     * with 0x800; when that condition is false, the table's slot 24 is called with 1 << index. Returns true. */
    bool RemoveWord(uint32_t group, uint32_t index, uint32_t kind);

    /* 0x474900 (vtable slot 7; thiscall, one stack argument (kind), ret 4): the table object at CObjectList[kind] (none: nothing).
     * group = its byte at +0x20 >> 4; mask = its virtual slot 21. For each bit i of the mask from 1 to 10, this object's slot 6 is called
     * with (group, i, kind); then the table's slot 22 is called with 0 */
    void ProcessTable(uint32_t kind);

    /* 0x474970 (vtable slot 8; thiscall, two stack arguments (a, b), ret 8): drains the entry (a, b). While its count at +0x68 is
     * positive, the virtual slot 6 is called with (a, b, the word at entry +0x6A + 2 * count); the count is then lowered by one unless
     * slot 6 already lowered it below the count it was called with */
    void DrainEntry(uint32_t a, uint32_t b);

    /* 0x4749D0 (vtable slot 9; thiscall, two stack arguments, ret 8): bit 0 of the flag byte at +4 + (11 * a + b) (0 or 1) */
    int32_t FlagBit0(uint32_t a, uint32_t b);

    /* 0x474680 (vtable slot 4; thiscall, two stack arguments, ret 8): the address of the entry's +0x6C */
    uint8_t *AddressAt6C(uint32_t a, uint32_t b);
};

int32_t CC_THISCALL S4R_CGroupMgr_ValueAt68(CGroupMgr *self, uint32_t a, uint32_t b);
uint8_t *CC_THISCALL S4R_CGroupMgr_AddressAt6C(CGroupMgr *self, uint32_t a, uint32_t b);
void CC_THISCALL S4R_CGroupMgr_ClearEntries(CGroupMgr *self);
int32_t CC_THISCALL S4R_CGroupMgr_FlagBit0(CGroupMgr *self, uint32_t a, uint32_t b);
void CC_THISCALL S4R_CGroupMgr_DrainEntry(CGroupMgr *self, uint32_t a, uint32_t b);
void CC_THISCALL S4R_CGroupMgr_ProcessTable(CGroupMgr *self, uint32_t kind);
bool CC_THISCALL S4R_CGroupMgr_RemoveWord(CGroupMgr *self, uint32_t group, uint32_t index, uint32_t kind);
bool CC_THISCALL S4R_CGroupMgr_AddWord(CGroupMgr *self, uint32_t group, uint32_t index, uint32_t kind);
void CC_STDCALL S4R_CGroupMgr_Load(CGroupMgr *group, io::stream::CMemStream *ar);
void CC_STDCALL S4R_CGroupMgr_Save(CGroupMgr *group, io::stream::CMemStream *ar);
/* the hook entry for 0x474C70 (vtable slot 10: stdcall shape, the object in ecx is ignored; ret 0x14) */
void CC_STDCALL S4R_CGroupMgr_DispatchTasks(int32_t count, const uint16_t *ids, uint32_t x, uint32_t y, uint32_t flags);

#endif
