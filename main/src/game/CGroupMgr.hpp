/* game/CGroupMgr.hpp - the group manager (RTTI CGroupMgr, no base class; its exe vtable had 11 slots, 0 to 10, and no destructor). The object at 0x733B00 (Instance(); the exe's pointer at 0x62C8DC is Current()) holds 99 groups: the flag byte of each
 * at +4, and the entry at +0x68 of 204 bytes: a dword word count and up to 100 words (kind ids). The entry is indexed by 11 * a + b
 * (a and b are the two stack arguments of the slots); a and b are not range checked, as in the original: a bug of the original kept.
 * Persistence: the object is saved as the GROUPS chunk (0x86) through the generic chunk layer (CMapFile), which calls slots 0 and 1; the
 * class has no class id of its own. */
#ifndef S4R_GAME_CGROUPMGR_HPP
#define S4R_GAME_CGROUPMGR_HPP

#include "msvc6.h"

namespace io {
namespace stream {
class CMemStream;
}
}

class CGroupMgr final {
public:
    /* one group: the number of words and the words (kind ids); 0xCC bytes */
    struct Entry {
        int32_t wordCount;    /* +0x00 */
        uint16_t words[100];  /* +0x04 */
    };

    /* 0x62C8DC: the pointer to the group manager (the object at 0x733B00). The exe holds the pointer, never written. */
    static CGroupMgr *Current() { return &Instance(); }

    /* the group manager object (99 entries of 0xCC bytes from +0x68; the storage is the old place of the object) */
    static CGroupMgr &Instance()
    {
        alignas(4) static uint8_t storage[0x4F4C];
        return *reinterpret_cast<CGroupMgr *>(storage);
    }

    /* 0x475020 (cdecl, no arguments; ret 0): placement new of the object at Instance(); the constructor zeroes the word counts */
    static void InitializeInstance() { new (&Instance()) CGroupMgr(); }

    CGroupMgr();

    /* the entry index for (a, b): 11 * a + b (unchecked, as in the original) */
    static uint32_t EntryIndex(uint32_t a, uint32_t b) { return 11u * a + b; }

    /* vtable slot 0 (0x474E90): stdcall in the original with (group, stream), ret 8. The hook thunk keeps that shape; the object in ecx
     * is not used by the body, which works on group. */
    virtual void Load(CGroupMgr *group, io::stream::CMemStream *ar);

    /* vtable slot 1 (0x474F60): stdcall in the original with (group, stream), ret 8, as Load */
    virtual void Save(CGroupMgr *group, io::stream::CMemStream *ar);

    /* vtable slot 2 (0x474610; thiscall, no arguments): clears the 99 flag bytes and the 99 word counts */
    virtual void ClearEntries();

    /* vtable slot 3 (0x474650; thiscall, two stack arguments, ret 8): the word count of the entry (a, b) */
    virtual int32_t ValueAt68(uint32_t a, uint32_t b);

    /* vtable slot 4 (0x474680; thiscall, two stack arguments, ret 8): the address of the entry's words (the entry's +0x6C) */
    virtual uint8_t *AddressAt6C(uint32_t a, uint32_t b);

    /* vtable slot 5 (0x4746B0; thiscall, three stack arguments (group, index, kind), ret 0xC; returns bool): adds the kind to the entry */
    virtual bool AddWord(uint32_t group, uint32_t index, uint32_t kind);

    /* vtable slot 6 (0x4747E0; thiscall, three stack arguments, ret 0xC; returns bool): removes the kind from the entry */
    virtual bool RemoveWord(uint32_t group, uint32_t index, uint32_t kind);

    /* vtable slot 7 (0x474900; thiscall, one stack argument (kind), ret 4) */
    virtual void ProcessTable(uint32_t kind);

    /* vtable slot 8 (0x474970; thiscall, two stack arguments (a, b), ret 8): drains the entry (a, b) through RemoveWord */
    virtual void DrainEntry(uint32_t a, uint32_t b);

    /* vtable slot 9 (0x4749D0; thiscall, two stack arguments, ret 8): bit 0 of the flag byte of the entry (a, b) */
    virtual int32_t FlagBit0(uint32_t a, uint32_t b);

    /* vtable slot 10 (0x474C70; the object in ecx is not used; five stack arguments: count, ids, x, y, flags; ret 0x14). ids holds count
     * object ids; an object is usable when it exists and (its flags & 0x2008000) == 0x2000000. The first usable object decides the path:
     * with flags & 8 every usable object from there on gets the record {flags, 0, 0} (slot 20 of the object); otherwise 0x474440 fills a
     * CellList of the walk from (x, y) and each usable object gets the cell at the list's index and (y << 16) + x. */
    virtual void DispatchTasks(int32_t count, const uint16_t *ids, uint32_t x, uint32_t y, uint32_t flags);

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

    /* the callers' entry points: thin forwarders to the virtual slots (the object's own class, no vtable access) */
    void CallRemoveWord(uint32_t group, uint32_t index, uint32_t kind) { RemoveWord(group, index, kind); }
    void CallClearEntries() { ClearEntries(); }
    void CallProcessTable(uint32_t kind) { ProcessTable(kind); }
    void CallDrainEntry(uint32_t a, uint32_t b) { DrainEntry(a, b); }
    void CallAddWord(uint32_t group, uint32_t index, uint32_t kind) { AddWord(group, index, kind); }
    void CallDispatchTasks(int32_t count, const uint16_t *ids, uint32_t x, uint32_t y, uint32_t flags) { DispatchTasks(count, ids, x, y, flags); }
    int32_t CallValueAt68(uint32_t a, uint32_t b) { return ValueAt68(a, b); }
    uint8_t *CallAddressAt6C(uint32_t a, uint32_t b) { return AddressAt6C(a, b); }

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

    /* the flag byte of each entry (+4, 99 bytes), then the entries (+0x68): the layout of the exe's object */
    uint8_t entryFlags[99];
    Entry entries[99];
};

static_assert(sizeof(CGroupMgr::Entry) == 0xCC, "CGroupMgr::Entry is 204 bytes");
static_assert(sizeof(CGroupMgr) == 0x4F4C, "CGroupMgr: the vptr, 99 flag bytes, 99 entries from +0x68");
static_assert(offsetof(CGroupMgr, entryFlags) == 0x04, "CGroupMgr::entryFlags");
static_assert(offsetof(CGroupMgr, entries) == 0x68, "CGroupMgr::entries");

/* the hook entries for the slots (thunks: the members are called qualified, so no virtual dispatch) */
void CC_STDCALL S4R_CGroupMgr_Load(CGroupMgr *group, io::stream::CMemStream *ar);
void CC_STDCALL S4R_CGroupMgr_Save(CGroupMgr *group, io::stream::CMemStream *ar);
void CC_THISCALL S4R_CGroupMgr_ClearEntries(CGroupMgr *self);
int32_t CC_THISCALL S4R_CGroupMgr_ValueAt68(CGroupMgr *self, uint32_t a, uint32_t b);
uint8_t *CC_THISCALL S4R_CGroupMgr_AddressAt6C(CGroupMgr *self, uint32_t a, uint32_t b);
bool CC_THISCALL S4R_CGroupMgr_AddWord(CGroupMgr *self, uint32_t group, uint32_t index, uint32_t kind);
bool CC_THISCALL S4R_CGroupMgr_RemoveWord(CGroupMgr *self, uint32_t group, uint32_t index, uint32_t kind);
void CC_THISCALL S4R_CGroupMgr_ProcessTable(CGroupMgr *self, uint32_t kind);
void CC_THISCALL S4R_CGroupMgr_DrainEntry(CGroupMgr *self, uint32_t a, uint32_t b);
int32_t CC_THISCALL S4R_CGroupMgr_FlagBit0(CGroupMgr *self, uint32_t a, uint32_t b);
void CC_CDECL S4R_CGroupMgr_InitializeInstance();   /* 0x475020 (cdecl, no arguments, ret 0) */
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
