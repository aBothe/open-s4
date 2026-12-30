/* game/info/CGoodsStatisticInfo.hpp - the info record CGoodsStatisticInfo (RTTI), a fixed-address object of S4_Main.exe at 0x007946c0.
   Vtable 0x005d7474 (the game's: slot 0 Reset 0x4A95A0, slot 1 GetSize 0x004a9200), constructor 0x004a91e0.
   Goods statistic info record (0x164 bytes, the largest of the group). CInputProcessor::RegisterGoodsStatisticInfo (0x4AB5A0) registers it as a logic command target: the command function 0x4A1760 gets this record as its first argument. */
#ifndef S4R_CGOODSSTATISTICINFO_HPP
#define S4R_CGOODSSTATISTICINFO_HPP

#include "msvc6.h"
#include "game/info/CInfoExchange.hpp"

namespace game::info {

class CGoodsStatisticInfo final : public CInfoExchange {
public:
    /* The object at 0x007946c0 (a global of the original; the accessor is the only place of its address). */
    static CGoodsStatisticInfo &Instance() { return *reinterpret_cast<CGoodsStatisticInfo *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();
    /* the record as this class when source is one of this class (null otherwise): replaces the RTTI cast from CInfoExchange */
    static CGoodsStatisticInfo *FromExchange(void *source)
    {
        CInfoExchange *const exchange = static_cast<CInfoExchange *>(source);
        return exchange != nullptr && exchange->TypeId() == kTypeId ? static_cast<CGoodsStatisticInfo *>(exchange) : nullptr;
    }
    /* The size of the record: slot 1 returns it (0x004a9200: mov eax, 0x164). */
    static constexpr uint32_t kSize = 0x164;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 13;
    /* the DLL storage of the object (0x7946C0 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The constructor (0x004a91e0): clears the first data dword and stores the vtable at +0. */
    CGoodsStatisticInfo();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }

    uint32_t kind;  /* +0x4: cleared by the constructor; named kind as in the sibling records, no writer of a kind was found */
    /* one goods row of dialog 0x1B */
    struct Pair {
        int32_t key;   /* picks the control */
        int32_t value; /* shown on it */
    };
    static_assert(sizeof(Pair) == 8, "CGoodsStatisticInfo::Pair");

    uint8_t flag08;      /* +0x8: when 0, control 0x143 of dialog 0x1B is selected */
    uint8_t unnamed09[3];
    Pair pairs[43];      /* +0xC */
};

static_assert(sizeof(CGoodsStatisticInfo) == CGoodsStatisticInfo::kSize, "CGoodsStatisticInfo: size");
static_assert(offsetof(CGoodsStatisticInfo, flag08) == 0x8, "CGoodsStatisticInfo::flag08");
static_assert(offsetof(CGoodsStatisticInfo, pairs) == 0xC, "CGoodsStatisticInfo::pairs");
static_assert(offsetof(CGoodsStatisticInfo, kind) == 0x4, "CGoodsStatisticInfo::kind");

} /* namespace game::info */

/* 0x4A1760 (cdecl: the CInfoExchange source, a refresh byte and the detail flag byte; ret 0): the logic
   command of the goods statistic record. The source is cast (__RTDynamicCast 0x5B03B0, CInfoExchange to this class); the record gets +8 = the detail flag,
   and its 42 table entries (key k at +0xC+8(k-1), value at +0x10+8(k-1)) are filled from 0x4B8F00 (detail flag 0) or from the cursor object (0x4A1E10,
   0x49D9B0; zero when there is none). Then +4 = 0x20, and event 0x25C (refresh set) or 0x25A goes to the engine. The SEH frame is not reproduced. */
void CC_CDECL S4R_GoodsStatisticCommand4A1760(void *source, uint32_t refresh, uint32_t detailFlag);
/* 0x4BA690 (cdecl, no arguments; ret 0): resets the object 0x7949B0 (0x4A95A0, not named), sets its count +4 = 0x24, and fills its seven
   entries (12 bytes from +8): the key is the kind byte of the table at 0xA326C0 (+0x68 + i), the two sums are 0x4B8F30 (player, kind)
   over the players 1..count, added to the first sum when the player's flag at 0x8076E0 is 1, else to the second. Event 0x25A goes to
   the engine with 0x7949B0 as lParam. The SEH frame is not reproduced. */
void CC_CDECL S4R_GoodsStatisticRefresh4BA690(void);
/* 0x4BA360 (thiscall on self, no stack arguments; ret 0): resets the object 0x794610 (its slot 0), sums the owned objects of the player
   (the iterator at 0x7D1B60 + 144 player, owner table 0x7798A4, 0x49A900 minus +0x20, positive parts only), stores the sums at
   0x794618..0x79462C and 0x794630, the table sums (base + 4 * 67 player) at 0x794634, the scaled values at 0x794638 and 0x79463C, 0x4B9B70
   at 0x794640, then 0x794614 = 0x25 and event 0x25C with 0x794610 as lParam. The self object is not named yet. SEH frame not reproduced. */
void CC_THISCALL S4R_PlayerStatSums4BA360(void *self);

#endif
