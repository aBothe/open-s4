/* game/info/CEconomyGameInfo.hpp - the info record CEconomyGameInfo (RTTI), a fixed-address object of S4_Main.exe at 0x007949b0.
   Vtable 0x005d7498 (the game's: slot 0 Reset 0x4A95A0, slot 1 GetSize 0x004a92d0), constructor 0x004a92b0.
   Economy totals of the game. S4R_GoodsStatisticRefresh4BA690 (0x4BA690) (called from 0x4AACA0 with this record's address) calls Reset on it, writes 0x24 to +4 and fills seven rows of 12 bytes from +8 (a key from the global table at 0xA326C0 + 0x68 and two sums per player from CStatistic::StartKindCount (0x4B8F30)), then posts the event at 0xA32A10. */
#ifndef S4R_CECONOMYGAMEINFO_HPP
#define S4R_CECONOMYGAMEINFO_HPP

#include "msvc6.h"
#include "game/info/CInfoRecord.hpp"

namespace game::info {

class CEconomyGameInfo : public CInfoRecord {
public:
    /* The object at 0x007949b0 (a global of the original; the accessor is the only place of its address). */
    static CEconomyGameInfo &Instance() { return GAME_VAR(CEconomyGameInfo, 0x007949b0); }
    /* The RTTI vtable of the class (game data, not written here): slot 0 is Reset, slot 1 GetSize. */
    static constexpr uint32_t kVtable = 0x005d7498;
    /* The size of the record: slot 1 returns it (0x004a92d0: mov eax, 0x5c). */
    static constexpr uint32_t kSize = 0x5c;

    /* The constructor (0x004a92b0): clears the first data dword and stores the vtable at +0. */
    void Construct();

    struct Row {
        uint32_t key;  /* +0: the key of the row: a byte of the global table at 0xA326C0 + 0x68 + i */
        uint32_t sumA; /* +4: the sum CStatistic::StartKindCount (0x4B8F30) gives for the flag 1 of the player */
        uint32_t sumB; /* +8: the sum CStatistic::StartKindCount (0x4B8F30) gives for the other flag */
    };
    static_assert(sizeof(Row) == 0x0C, "CEconomyGameInfo::Row");

    uint32_t field04;  /* +0x4: set to 0x24 by S4R_GoodsStatisticRefresh4BA690 (0x4BA690) after its Reset call; the meaning is not known */
    Row rows[7];  /* +0x8: rows of the economy totals (see the comment of the class) */
};

static_assert(sizeof(CEconomyGameInfo) == CEconomyGameInfo::kSize, "CEconomyGameInfo: size");
static_assert(offsetof(CEconomyGameInfo, field04) == 0x4, "CEconomyGameInfo::field04");
static_assert(offsetof(CEconomyGameInfo, rows) == 0x8, "CEconomyGameInfo::rows");

} /* namespace game::info */

/* Hook entry points: the constructor (0x004a92b0) and the slot 1 size function (0x004a92d0). */
void S4R_CEconomyGameInfo_Construct(void);  /* no this: the original stores to absolute addresses and is called without an object */
uint32_t CC_THISCALL S4R_CEconomyGameInfo_GetSize(game::info::CEconomyGameInfo *self);

#endif
