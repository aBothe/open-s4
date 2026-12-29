/* game/trade/CInternationalTrader.hpp - the international trader (RTTI ".?AVCInternationalTrader@@", vtable 0x5D76E8). The
   base-part vptr store (0x4B1180) and the two virtual slots 0 (Load, 0x4B1360) and 1 (Save, 0x4B1560) are rebuilt here. The
   object itself (the first stack argument of Save) is not decoded: Save reads only its dword at +8. The table of entries the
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
class CInternationalTrader {
public:
    static inline const uint32_t kVtable = 0x005D76E8u; /* CInternationalTrader's vtable, stored at +0x00 */
    /* the table of the entries: a vector of dwords (the entries' addresses) whose object is at 0x794F20 (its byte 0 is the
       flag byte the table init stores), so first is at 0x794F24, last at 0x794F28 and end at 0x794F2C */
    static msvc6::Vector<uint32_t> &Table() { alignas(4) static uint8_t storage[sizeof(msvc6::Vector<uint32_t>)]{}; return *reinterpret_cast<msvc6::Vector<uint32_t> *>(storage); } /* 0x794F20 */
    /* the one-time flag byte of the table, set by the table init and cleared by its reset (0x794F30) */
    static uint8_t &TableInitialized() { static uint8_t value{}; return value; } /* 0x794F30 */

    /* the object's own dwords (the object is 0x14 bytes in CSavegame; these are the first three): */
    uint32_t vtable;    /* +0x00: the vptr, stored by SetVtableOnly and Construct */
    int32_t  tradingPlayer;   /* +0x04: the player of this trader (ReleaseObject compares it with the object's player); -1 after Construct */
    uint32_t version08; /* +0x08: 1 after Construct; Save writes it as the version (the name is a guess) */

    /* one 0x160-byte element of the two lists (a node of msvc6::List is that plus the two links) */
    struct Record {
        uint8_t bytes[0x160];
    };
    static_assert(sizeof(Record) == 0x160, "CInternationalTrader::Record is 0x160 bytes");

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

    /* 0x4B1180 (thiscall, no arguments; ret 0): the base-part store of the vptr, and nothing else */
    void SetVtableOnly();

    /* 0x4B1340 (thiscall, no arguments; ret 0; returns this in eax, which the caller reads): the full constructor. The
       version dword +0x08 becomes 1, the vptr is stored, the one-time block table is built (S4R_InitTables4B1190, 0x4B1190,
       cdecl, rebuilt), then tradingPlayer becomes -1. */
    CInternationalTrader *Construct();

    /* 0x4B1360 (stdcall: the object, the stream; ret 8; virtual slot 0, the load): the object is not used. The tag 0x2D6EBB9B
       (stream slot 3), then the version as a dword, which must be 1 (else nothing more). Then the count n, then for each of
       the n table entries (no check against the table's size): 9 bytes to +0x1C, the count of list A and its records (0x160
       bytes each, appended at the end of list A, whose size is counted up), the count of list B and its records likewise.
       Last the byte 0x794F30 is set to 1 (also when n is not positive). */
    static void Load(void *object, void *stream);

    /* 0x4B1560 (stdcall: the object, the stream; ret 8; virtual slot 1, the save): the tag 0x2D6EBB9B (stream slot 6), the
       dword at +8 of the object as the version, the count (the table's (end - begin) / 4, 0 when the begin is null), then per
       entry the layout Load reads (the counts are the lists' sizes). The name is a guess. */
    static void Save(void *object, void *stream);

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
}

/* hook thunks of CInternationalTrader (stdcall, as the virtual slots are called) */
void CC_THISCALL S4R_CInternationalTrader_SetVtableOnly(game::trade::CInternationalTrader *self);
game::trade::CInternationalTrader *CC_THISCALL S4R_CInternationalTrader_Construct(game::trade::CInternationalTrader *self); /* 0x4B1340 */
void CC_STDCALL S4R_CInternationalTrader_Load(void *object, void *stream); /* 0x4B1360 */
void CC_STDCALL S4R_CInternationalTrader_Save(void *object, void *stream); /* 0x4B1560 */
void CC_STDCALL S4R_CInternationalTrader_SetFlag(uint32_t player, uint32_t offset, uint8_t value); /* 0x4B1660 */
void CC_STDCALL S4R_CInternationalTrader_ToggleFlag(uint32_t player, uint32_t offset); /* 0x4B1680 */
uint32_t CC_STDCALL S4R_CInternationalTrader_GetFlag(uint32_t player, uint32_t offset); /* 0x4B16B0 */
uint8_t CC_THISCALL S4R_CInternationalTrader_ReleaseObject(game::trade::CInternationalTrader *self, game::simulation::ObjectBase *object); /* 0x4B0B10 (ret 4) */

#endif
