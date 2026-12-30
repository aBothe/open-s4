/* game/trade/CInternationalTrader.hpp - the international trader (RTTI ".?AVCInternationalTrader@@", vtable 0x5D76E8). A class with
   the two virtual slots 0 (Load, 0x4B1360) and 1 (Save, 0x4B1560), both stdcall; no destructor slot. The object is 0xC bytes. The table of entries the
   slots walk is the global at 0x794F24 (begin) and 0x794F28 (end); the element type is decoded from the two slots only. The
   trading building role frees a vector of these objects in its destructor (CTradingBuildingRole.hpp, field +0x2AC). */
#ifndef S4R_CINTERNATIONALTRADER_HPP
#define S4R_CINTERNATIONALTRADER_HPP

#include "msvc6.h"
#include "msvc6_list.h"
#include "msvc6_vector.h"

namespace game::simulation {
class ObjectBase;
}

namespace game::trade {
class CInternationalTrader final {
public:
    /* the table of the entries: a vector of dwords (the entries' addresses) whose object is at 0x794F20 (its byte 0 is the
       flag byte the table init stores), so first is at 0x794F24, last at 0x794F28 and end at 0x794F2C */
    static msvc6::Vector<uint32_t> &Table() { alignas(4) static uint8_t storage[sizeof(msvc6::Vector<uint32_t>)]{}; return *reinterpret_cast<msvc6::Vector<uint32_t> *>(storage); } /* 0x794F20 */
    /* the one-time flag byte of the table, set by the table init and cleared by its reset (0x794F30) */
    static uint8_t &TableInitialized() { static uint8_t value{}; return value; } /* 0x794F30 */

    /* the object's dwords after the vptr */
    int32_t  tradingPlayer;   /* +0x04: the player of this trader (ReleaseObject compares it with the object's player); -1 after construction */
    uint32_t version08; /* +0x08: 1 after construction; Save writes it as the version (the name is a guess) */

    /* one of the 43 slots of a record: the slot's index and its value (the collectors look for the values 4 and 8) */
    struct Slot {
        uint32_t index; /* +0 */
        uint32_t value; /* +4 */
    };

    /* one 0x160-byte element of the two lists (a node of msvc6::List is that plus the two links) */
    struct Record {
        uint32_t id;    /* +0x00: the id of the building; -1 before a load */
        uint32_t kind;  /* +0x04: the building's type */
        Slot slots[43]; /* +0x08 */
    };
    static_assert(offsetof(Record, kind) == 0x04, "CInternationalTrader::Record::kind");
    static_assert(offsetof(Record, slots) == 0x08, "CInternationalTrader::Record::slots");
    static_assert(sizeof(Record) == 0x160, "CInternationalTrader::Record is 0x160 bytes");

    /* one element of the temporary vectors that the collectors build from the slots */
    struct SlotMatch {
        uint32_t buildingId; /* +0: Record::id */
        uint32_t slotIndex;  /* +4: the slot's index */
    };
    static_assert(sizeof(SlotMatch) == 8, "CInternationalTrader::SlotMatch is 8 bytes");

    /* an element of the table at 0x794F24: list A (a msvc6 list object: head at +4, size at +8), 9 bytes at +0x1C, and
       list B (the same layout at +0x0C: head at +0x10, size at +0x14). The layout of the rest is not decoded. */
    struct Entry {
        msvc6::List<Record> first;   /* +0x00 */
        msvc6::List<Record> second;  /* +0x0C */
        int32_t skippedIndex;        /* +0x18: the entry index that ReleaseObject skips in its loop over the entries (a guess from that use) */
        uint8_t flagBytes[9];        /* +0x1C: the flag bytes, indexed by the player or by the offset (GetFlag, SetFlag, the entry lookup) */
    };
    static_assert(offsetof(Entry, second) == 0x0C, "CInternationalTrader::Entry::second");
    static_assert(offsetof(Entry, skippedIndex) == 0x18, "CInternationalTrader::Entry::skippedIndex");
    static_assert(offsetof(Entry, flagBytes) == 0x1C, "CInternationalTrader::Entry::flagBytes");
    static_assert(sizeof(Entry) == 0x28, "CInternationalTrader::Entry is 0x28 bytes");

    /* the entry of the table at index (the table's dwords are the entries' addresses) */
    static Entry *EntryAt(uint32_t index) { return reinterpret_cast<Entry *>(static_cast<uintptr_t>(Table().first[index])); }

    /* 0x4B1340 (thiscall, no arguments; ret 0; returns this): the constructor. version08 becomes 1, the one-time block table is
       built (S4R_InitTables4B1190, 0x4B1190, cdecl, rebuilt), then tradingPlayer becomes -1. */
    CInternationalTrader();

    /* 0x4B1180 (thiscall, no arguments; ret 0): the destructor; the original only stores the vptr. Not virtual. */
    ~CInternationalTrader() {}

    /* 0x4B1360 (virtual slot 0; stdcall: the object, the stream; ret 8): the load; the object is not read. The tag 0x2D6EBB9B
       (stream slot 3), then the version as a dword, which must be 1 (else nothing more). Then the count n, then for each of
       the n table entries (no check against the table's size): 9 bytes to +0x1C, the count of list A and its records (0x160
       bytes each, appended at the end of list A, whose size is counted up), the count of list B and its records likewise.
       Last the byte 0x794F30 is set to 1 (also when n is not positive). */
    virtual void CC_STDCALL Load(void *stream);

    /* 0x4B1560 (virtual slot 1; stdcall: the object, the stream; ret 8): the save: the tag 0x2D6EBB9B (stream slot 6),
       version08, the count (the table's (end - begin) / 4, 0 when the begin is null), then per entry the layout Load reads
       (the counts are the lists' sizes). The name is a guess. */
    virtual void CC_STDCALL Save(void *stream);

    /* 0x4B1660 (stdcall: player, offset, value; ret 0xC): writes byte offset of the player's entry field1C (no checks) */
    static void SetFlag(uint32_t player, uint32_t offset, uint8_t value);
    /* 0x4B1680 (stdcall: player, offset; ret 8): that byte becomes 1 when it is zero, else 0 */
    static void ToggleFlag(uint32_t player, uint32_t offset);
    /* 0x4B16B0 (stdcall: player, offset; ret 8; returns eax): the byte offset of the player's entry field1C; the upper 24 bits of
       eax keep the offset as in the original (only al is set by the load) */
    static uint32_t GetFlag(uint32_t player, uint32_t offset);

    /* 0x4B0B10 (thiscall, one argument: the object, a building of kind 8, or null; ret 4; returns al). The object is released from
       this trader's list (tradingPlayer is the player): the pairs of the player's entry keyed by the object are gathered (0x4B1C50), and
       the result is 0 for a null object or a missing entry, 1 when the player differs or nothing is left to do. Otherwise the
       pairs are passed to the role's 0x441EA0 (when 0x4B16D0 answers), a loop over the entries from index 1 looks for a matched
       id (0x4B0CF0), and on a match the role and the matched building are notified and the matched building's role gets 0x4419E0.
       The vector of pairs is freed (operator delete) on every path that allocated it. */
    bool ReleaseObject(game::simulation::ObjectBase *object);
};
static_assert(offsetof(CInternationalTrader, tradingPlayer) == 0x04, "tradingPlayer");
static_assert(offsetof(CInternationalTrader, version08) == 0x08, "version08");
static_assert(sizeof(CInternationalTrader) == 0x0C, "CInternationalTrader is 0xC bytes");
}

/* hook thunks of CInternationalTrader */
void CC_THISCALL S4R_CInternationalTrader_SetVtableOnly(game::trade::CInternationalTrader *self);
game::trade::CInternationalTrader *CC_THISCALL S4R_CInternationalTrader_Construct(game::trade::CInternationalTrader *self); /* 0x4B1340 */
void CC_STDCALL S4R_CInternationalTrader_Load(void *object, void *stream); /* 0x4B1360 */
void CC_STDCALL S4R_CInternationalTrader_Save(void *object, void *stream); /* 0x4B1560 */
void CC_STDCALL S4R_CInternationalTrader_SetFlag(uint32_t player, uint32_t offset, uint8_t value); /* 0x4B1660 */
void CC_STDCALL S4R_CInternationalTrader_ToggleFlag(uint32_t player, uint32_t offset); /* 0x4B1680 */
uint32_t CC_STDCALL S4R_CInternationalTrader_GetFlag(uint32_t player, uint32_t offset); /* 0x4B16B0 */
uint8_t CC_THISCALL S4R_CInternationalTrader_ReleaseObject(game::trade::CInternationalTrader *self, game::simulation::ObjectBase *object); /* 0x4B0B10 (ret 4) */

#endif
