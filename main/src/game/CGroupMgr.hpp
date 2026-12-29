/* game/CGroupMgr.hpp - the group manager (RTTI CGroupMgr, vtable 0x5CC298). The table of 204-byte entries that starts at +0x68 and is indexed by 11 * a + b (a and b are the two stack arguments).
 * Slot 3 (0x474650) reads the dword at the entry's +0x68; slot 4 (0x474680) returns the address of the entry's +0x6C. */
#ifndef S4R_GAME_CGROUPMGR_HPP
#define S4R_GAME_CGROUPMGR_HPP

#include "msvc6.h"
#include "WrapperTrace.hpp"

namespace io {
namespace stream {
class CMemStream;
}
}

class CGroupMgr {
public:
    /* 0x62C8DC: the pointer to the group manager (statically 0x733B00, the object that gets the vtable 0x5CC298). Other
       code calls its slots with an object id and saves it as the GROUPS chunk. */
    static CGroupMgr *Current() { return &Instance(); } /* the exe holds the pointer at 0x62C8DC, never written */

    /* 0x475020 (cdecl, no arguments; ret 0): the static initialiser of the object at 0x733B00 (Instance()): the entries' dwords at +0x68
     * are cleared, then the vptr 0x5CC298 is stored (CGroupMgr_InitializeInstance.cpp) */
    static void InitializeInstance();

    /* the entry table index for (a, b): 11 * a + b */
    static uint32_t EntryIndex(uint32_t a, uint32_t b) { return 11u * a + b; }

    /* 0x474650 (vtable slot 3; thiscall, two stack arguments, ret 8): the dword at the entry's +0x68 */
    __attribute__((noinline)) int32_t ValueAt68(uint32_t a, uint32_t b);

    /* 0x474610 (vtable slot 2; thiscall, no arguments; ret 0): clears the 0x63 bytes of flags at +4 and the dword at +0x68 of the
     * 99 entries (9 rows of 11, 204 bytes apart) */
    __attribute__((noinline)) void ClearEntries();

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

        /* 0x474440 (thiscall on the list, ecx; five stack arguments: x, y, count, mode, target; ret 0x14; returns the list): fills
           the walk from the cell (x, y) with up to count cells (see the .cpp). The mode bit 1 picks MaskedCellValue, bit 0 lets the
           walk search for a cell of the target's value. target is a packed cell ((y << 16) + x), zero or negative when there is none. */
        CellList *Fill(int32_t x, int32_t y, int32_t count, uint32_t mode, int32_t target);

        /* 0x4743D0 (fastcall: x in ecx, y in edx; ret 0): the low word of the dword at 0x9040FC + 20 * id, where id is the word of
           the cell (x, y) in the cell map at 0x681DFC (the map width is the int at 0x6829A8). */
        static uint32_t CellValue(int32_t x, int32_t y);

        /* 0x474400 (fastcall: x in ecx, y in edx; ret 0): as CellValue, with the cell map at 0x9A4128, and a word of 0x8000 or more
           counts as id 0. */
        static uint32_t MaskedCellValue(int32_t x, int32_t y);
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
    __attribute__((noinline)) bool AddWord(uint32_t group, uint32_t index, uint32_t kind);

    /* 0x4747E0 (vtable slot 6; thiscall, three stack arguments (group, index, kind), ret 0xC; returns bool): the table object
     * CObjectList[kind] must exist, have group (byte +0x20 >> 4) equal to group, and have bit `index` in its slot-21 mask; else false.
     * The word `kind` (low 16 bits) is removed from the entry (group, index) (+0x68: count, words from +4) by moving the last word into
     * its place. Then, when the table's word at +0xC is 0x2C and its byte at +0xA is odd, the table's slot 22 is called with 0 and bit 0
     * of the flag byte of the entry is cleared; the words of the entry are used as the kinds of tables that get their slot 24 called
     * with 0x800; when that condition is false, the table's slot 24 is called with 1 << index. Returns true. */
    __attribute__((noinline)) bool RemoveWord(uint32_t group, uint32_t index, uint32_t kind);

    /* vtable slot 6 (RemoveWord; thiscall, three stack arguments; ret 0xC; the result is not read by the callers) */
    void CallRemoveWord(uint32_t group, uint32_t index, uint32_t kind)
    {
        S4R_COUNT_WRAPPER(CGroupMgr_RemoveWord);
        if (S4R_WRAPPER_VIRTUAL(CGroupMgr_RemoveWord))
            reinterpret_cast<void (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t)>(VFUNC(this, 6))(this, group, index, kind);
        else
            RemoveWord(group, index, kind);
    }

    /* vtable slot 2 (ClearEntries; thiscall, no arguments) */
    void CallClearEntries()
    {
        S4R_COUNT_WRAPPER(CGroupMgr_ClearEntries);
        if (S4R_WRAPPER_VIRTUAL(CGroupMgr_ClearEntries))
            reinterpret_cast<void (CC_THISCALL *)(void *)>(VFUNC(this, 2))(this);
        else
            ClearEntries();
    }

    /* 0x474900 (vtable slot 7; thiscall, one stack argument (kind), ret 4): the table object at CObjectList[kind] (none: nothing).
     * group = its byte at +0x20 >> 4; mask = its virtual slot 21. For each bit i of the mask from 1 to 10, this object's slot 6 is called
     * with (group, i, kind); then the table's slot 22 is called with 0 */
    __attribute__((noinline)) void ProcessTable(uint32_t kind);

    /* vtable slot 7 (ProcessTable; thiscall, one stack argument (kind); ret 4) */
    void CallProcessTable(uint32_t kind)
    {
        S4R_COUNT_WRAPPER(CGroupMgr_ProcessTable);
        if (S4R_WRAPPER_VIRTUAL(CGroupMgr_ProcessTable))
            reinterpret_cast<void (CC_THISCALL *)(void *, uint32_t)>(VFUNC(this, 7))(this, kind);
        else
            ProcessTable(kind);
    }

    /* vtable slot 8 (DrainEntry; thiscall, two stack arguments (a, b)) */
    void CallDrainEntry(uint32_t a, uint32_t b)
    {
        S4R_COUNT_WRAPPER(CGroupMgr_DrainEntry);
        if (S4R_WRAPPER_VIRTUAL(CGroupMgr_DrainEntry))
            reinterpret_cast<void (CC_THISCALL *)(void *, uint32_t, uint32_t)>(VFUNC(this, 8))(this, a, b);
        else
            DrainEntry(a, b);
    }

    /* vtable slot 5 (AddWord; thiscall, three stack arguments; the caller reads no result) */
    void CallAddWord(uint32_t group, uint32_t index, uint32_t kind)
    {
        S4R_COUNT_WRAPPER(CGroupMgr_AddWord);
        if (S4R_WRAPPER_VIRTUAL(CGroupMgr_AddWord))
            reinterpret_cast<void (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t)>(VFUNC(this, 5))(this, group, index, kind);
        else
            AddWord(group, index, kind);
    }

    /* vtable slot 10 (DispatchTasks; thiscall, the object in ecx, five stack arguments (count, ids, x, y, flags); ret 0x14). The body
     * does not read the object, so the member is static and the direct route calls it without one. */
    void CallDispatchTasks(int32_t count, const uint16_t *ids, uint32_t x, uint32_t y, uint32_t flags)
    {
        S4R_COUNT_WRAPPER(CGroupMgr_DispatchTasks);
        if (S4R_WRAPPER_VIRTUAL(CGroupMgr_DispatchTasks))
            reinterpret_cast<void (CC_THISCALL *)(void *, int32_t, const uint16_t *, uint32_t, uint32_t, uint32_t)>(VFUNC(this, 10))(
                this, count, ids, x, y, flags);
        else
            DispatchTasks(count, ids, x, y, flags);
    }

    /* 0x474970 (vtable slot 8; thiscall, two stack arguments (a, b), ret 8): drains the entry (a, b). While its count at +0x68 is
     * positive, the virtual slot 6 is called with (a, b, the word at entry +0x6A + 2 * count); the count is then lowered by one unless
     * slot 6 already lowered it below the count it was called with */
    __attribute__((noinline)) void DrainEntry(uint32_t a, uint32_t b);

    /* 0x4749D0 (vtable slot 9; thiscall, two stack arguments, ret 8): bit 0 of the flag byte at +4 + (11 * a + b) (0 or 1) */
    int32_t FlagBit0(uint32_t a, uint32_t b);

    /* 0x474680 (vtable slot 4; thiscall, two stack arguments, ret 8): the address of the entry's +0x6C */
    __attribute__((noinline)) uint8_t *AddressAt6C(uint32_t a, uint32_t b);

    /* vtable slot 3 (ValueAt68; thiscall, two stack arguments; dword in eax): the wrappers call the member or the slot */
    int32_t CallValueAt68(uint32_t a, uint32_t b)
    {
        S4R_COUNT_WRAPPER(CGroupMgr_ValueAt68);
        if (S4R_WRAPPER_VIRTUAL(CGroupMgr_ValueAt68))
            return reinterpret_cast<int32_t (CC_THISCALL *)(void *, uint32_t, uint32_t)>(VFUNC(this, 3))(this, a, b);
        return ValueAt68(a, b);
    }
    /* vtable slot 4 (AddressAt6C; thiscall, two stack arguments; pointer in eax) */
    uint8_t *CallAddressAt6C(uint32_t a, uint32_t b)
    {
        S4R_COUNT_WRAPPER(CGroupMgr_AddressAt6C);
        if (S4R_WRAPPER_VIRTUAL(CGroupMgr_AddressAt6C))
            return reinterpret_cast<uint8_t *(CC_THISCALL *)(void *, uint32_t, uint32_t)>(VFUNC(this, 4))(this, a, b);
        return AddressAt6C(a, b);
    }

    /* the group manager object at 0x733B00 (it gets its vtable 0x5CC298 at 0x475048) */
    static CGroupMgr &Instance() { alignas(4) static uint8_t storage[0x4F4C]; return *reinterpret_cast<CGroupMgr *>(storage); } /* 99 entries of 0xCC bytes from +0x68 */

    /* 0x4749F0 (thiscall on the manager, ecx; three stack arguments (exchange, flag, unused); ret 0xC; no result: the callers do
     * not read eax, see CGroupMgr.cpp). The exchange, cast to CGroupSideBarInfo (__RTDynamicCast), gets Reset (slot 0) and then
     * 0x19 at +4 when it is one.
     * For the groups b = 1..10 of the local player (the entries 11 * player + b), the group's first object decides the state written
     * to the info's dword at +8 + 4 * (b - 1): the object's class (FlagClass, the low nibble of its flags) 2..6 gives 1, 7 gives 2,
     * 10 or 11 gives 3; classes 8 and 9 and the others leave it alone, and so does an empty entry (count not positive) or a missing
     * object. Then the event 0x25E (flag set) or 0x25F goes to the event engine with the info as lParam. */
    void FillGroupSideBar(void *exchange, uint8_t flag, uint32_t unused);

    /* 0x474B50 (three stack arguments, ret 0xC; the ecx is not read, so static; no result read by the callers): the exchange, cast
     * to CMagicSpellSideBarInfo (__RTDynamicCast), gets Reset, then its eight entries (the entry i: the index i, 0x4B7540 (player, i,
     * 0), 0x4B7310 (player, i) and 100 * second / 0x4B72F0 (player) when the divisor is positive, else 0), then the dword at +4 = 0x1A.
     * Then the event 0x25E (flag set) or 0x25F goes to the event engine with the info as lParam. */
    static void FillMagicSpellSideBar(void *exchange, uint8_t flag, uint32_t unused);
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
void CC_CDECL S4R_CGroupMgr_InitializeInstance();   /* 0x475020 (cdecl, no arguments, ret 0) */
void CC_STDCALL S4R_CGroupMgr_Save(CGroupMgr *group, io::stream::CMemStream *ar);
/* the hook entry for 0x474C70 (vtable slot 10: stdcall shape, the object in ecx is ignored; ret 0x14) */
void CC_STDCALL S4R_CGroupMgr_DispatchTasks(int32_t count, const uint16_t *ids, uint32_t x, uint32_t y, uint32_t flags);
/* the hook entries for 0x4749F0 (thiscall on 0x733B00) and 0x474B50 (three stack arguments; ecx not read) */
void CC_THISCALL S4R_CGroupMgr_FillGroupSideBar(CGroupMgr *self, void *exchange, uint32_t flag, uint32_t unused);
void CC_STDCALL S4R_CGroupMgr_FillMagicSpellSideBar(void *exchange, uint32_t flag, uint32_t unused);
/* the hook entries for 0x474440 (thiscall on the list; ret 0x14), 0x4743D0 and 0x474400 (fastcall: x in ecx, y in edx; ret 0) */
CGroupMgr::CellList *CC_THISCALL S4R_CGroupMgr_FillCells(CGroupMgr::CellList *self, int32_t x, int32_t y, int32_t count, uint32_t mode, int32_t target);
uint32_t CC_FASTCALL S4R_CGroupMgr_CellValue(int32_t x, int32_t y);
uint32_t CC_FASTCALL S4R_CGroupMgr_MaskedCellValue(int32_t x, int32_t y);

#endif
