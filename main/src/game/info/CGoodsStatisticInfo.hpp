/* game/info/CGoodsStatisticInfo.hpp - the info record CGoodsStatisticInfo (RTTI), a fixed-address object of S4_Main.exe at 0x007946c0.
   Vtable 0x005d7474 (the game's: slot 0 Reset 0x4A95A0, slot 1 GetSize 0x004a9200), constructor 0x004a91e0.
   Goods statistic info record (0x164 bytes, the largest of the group). FUN_0x4AB5A0 registers it as a logic command target: the command function 0x4A1760 gets this record as its first argument. */
#ifndef S4R_CGOODSSTATISTICINFO_HPP
#define S4R_CGOODSSTATISTICINFO_HPP

#include "msvc6.h"
#include "game/info/CInfoRecord.hpp"

namespace game::info {

class CGoodsStatisticInfo : public CInfoRecord {
public:
    /* The object at 0x007946c0 (a global of the original; the accessor is the only place of its address). */
    static CGoodsStatisticInfo &Instance() { return GAME_VAR(CGoodsStatisticInfo, 0x007946c0); }
    /* The RTTI vtable of the class (game data, not written here): slot 0 is Reset, slot 1 GetSize. */
    static constexpr uint32_t kVtable = 0x005d7474;
    /* The size of the record: slot 1 returns it (0x004a9200: mov eax, 0x164). */
    static constexpr uint32_t kSize = 0x164;

    /* The constructor (0x004a91e0): clears the first data dword and stores the vtable at +0. */
    void Construct();

    uint32_t field04;  /* +0x4: cleared by the constructor; no reader of this dword was found */
    uint8_t bytes08[0x15c];  /* +0x8: not named, no reader of these bytes was found */
};

static_assert(sizeof(CGoodsStatisticInfo) == CGoodsStatisticInfo::kSize, "CGoodsStatisticInfo: size");
static_assert(offsetof(CGoodsStatisticInfo, field04) == 0x4, "CGoodsStatisticInfo::field04");

} /* namespace game::info */

/* Hook entry points: the constructor (0x004a91e0) and the slot 1 size function (0x004a9200). */
void S4R_CGoodsStatisticInfo_Construct(void);  /* no this: the original stores to absolute addresses and is called without an object */
uint32_t CC_THISCALL S4R_CGoodsStatisticInfo_GetSize(game::info::CGoodsStatisticInfo *self);

#endif
