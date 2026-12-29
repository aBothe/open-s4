/* game/info/CEconomyGameInfo.hpp - the info record CEconomyGameInfo (RTTI), a fixed-address object of S4_Main.exe at 0x007949b0.
   Vtable 0x005d7498 (the game's: slot 0 Reset 0x4A95A0, slot 1 GetSize 0x004a92d0), constructor 0x004a92b0.
   Economy totals of the game. S4R_GoodsStatisticRefresh4BA690 (0x4BA690) (called from 0x4AACA0 with this record's address) calls Reset on it, writes 0x24 to +4 and fills seven rows of 12 bytes from +8 (a key from the global table at 0xA326C0 + 0x68 and two sums per player from CStatistic::StartKindCount (0x4B8F30)), then posts the event at 0xA32A10. */
#ifndef S4R_CECONOMYGAMEINFO_HPP
#define S4R_CECONOMYGAMEINFO_HPP

#include <stdint.h>
#include <stddef.h>
#include "game/info/CInfoExchange.hpp"

namespace game::info {

class CEconomyGameInfo final : public CInfoExchange {
public:
    /* The object at 0x007949b0 (a global of the original; the accessor is the only place of its address). */
    static CEconomyGameInfo &Instance() { return *reinterpret_cast<CEconomyGameInfo *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();
    /* The size of the record: slot 1 returns it (0x004a92d0: mov eax, 0x5c). */
    static constexpr uint32_t kSize = 0x5c;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 7;
    /* the DLL storage of the object (0x7949B0 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The constructor (0x004a92b0): clears the first data dword and stores the vtable at +0. */
    CEconomyGameInfo();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }

    struct Row {
        uint32_t key;  /* +0: the key of the row: a byte of the global table at 0xA326C0 + 0x68 + i */
        uint32_t sumA; /* +4: the sum CStatistic::StartKindCount (0x4B8F30) gives for the flag 1 of the player */
        uint32_t sumB; /* +8: the sum CStatistic::StartKindCount (0x4B8F30) gives for the other flag */
    };
    static_assert(sizeof(Row) == 0x0C, "CEconomyGameInfo::Row");

    /* +0x4: the record's kind, a constant (0x24) that S4R_GoodsStatisticRefresh4BA690 (0x4BA690) stores after its Reset call, before
       the event that carries the record. The sibling records store theirs the same way (CExtendedMenuInfo 0x25, CEyeCatcherBarInfo
       0x1B); the reader was not found, so the name rests on the writes. */
    uint32_t kind;
    Row rows[7];  /* +0x8: rows of the economy totals (see the comment of the class) */
};

static_assert(sizeof(CEconomyGameInfo) == CEconomyGameInfo::kSize, "CEconomyGameInfo: size");
static_assert(offsetof(CEconomyGameInfo, kind) == 0x4, "CEconomyGameInfo::kind");
static_assert(offsetof(CEconomyGameInfo, rows) == 0x8, "CEconomyGameInfo::rows");

} /* namespace game::info */


#endif
