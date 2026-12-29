/* game/info/CGoodDistributionInfo.hpp - the info record CGoodDistributionInfo (RTTI), a fixed-address object of S4_Main.exe at 0x00794398.
   Vtable 0x005d748c (the game's: slot 0 Reset 0x4A95A0, slot 1 GetSize 0x004a9290), constructor 0x004a9260.
   Good distribution info record. Its constructor (0x4A9260, reached from the stub at 0x4A9250) also leaves eax at 0; the rebuilt constructor does not set eax (no reader of eax after the static initializer was found). The function at 0x4AB5E0 stores the caller's dword +8 in +0x3C and registers the record (0x4A18C0 with this record and the caller's byte +0x69). */
#ifndef S4R_CGOODDISTRIBUTIONINFO_HPP
#define S4R_CGOODDISTRIBUTIONINFO_HPP

#include "msvc6.h"
#include "game/info/CInfoRecord.hpp"
#include "game/GoodKind.hpp"
#include "game/ecosector/supply/BuildingSupplyPriority.hpp"

namespace game::info {

class CGoodDistributionInfo : public CInfoRecord {
public:
    /* The object at 0x00794398 (a global of the original; the accessor is the only place of its address). */
    static CGoodDistributionInfo &Instance() { return s_instance; }
    static CGoodDistributionInfo s_instance; /* 0x794398 in the exe; a variable of the rebuild now (engine/MovedGlobals.cpp) */
    /* The RTTI vtable of the class (game data, not written here): slot 0 is Reset, slot 1 GetSize. */
    static inline const uint32_t kVtable = 0x005d748cu;
    /* The size of the record: slot 1 returns it (0x004a9290: mov eax, 0x44). */
    static constexpr uint32_t kSize = 0x44;

    /* The constructor (0x004a9260): clears the first data dword and stores the vtable at +0. */
    void Construct();

    uint32_t kind;  /* +0x4: cleared by the constructor; named kind as in the sibling records, no writer of a kind was found */
    int32_t count;  /* +0x8: the number of entries used (written by 0x49CC40) */
    uint32_t dword0C;  /* +0xc: written by 0x4A18C0; the meaning is not known */
    game::ecosector::supply::BuildingSupplyPriority entries[5];  /* +0x10: the buildings that take `good`, with their priority */
    uint8_t flag38;  /* +0x38: cleared by the constructor; written by no other code that was found */
    uint8_t bytes39[0x3];  /* +0x39: not named, no reader of these bytes was found */
    game::GoodKind good;  /* +0x3c: the good the entries are for; written by the function at 0x4AB5E0 from the caller's record (+8) */
    uint32_t value40;  /* +0x40: set to -1 by the constructor; the meaning is not known */
};

static_assert(sizeof(CGoodDistributionInfo) == CGoodDistributionInfo::kSize, "CGoodDistributionInfo: size");
static_assert(offsetof(CGoodDistributionInfo, kind) == 0x4, "CGoodDistributionInfo::kind");
static_assert(offsetof(CGoodDistributionInfo, flag38) == 0x38, "CGoodDistributionInfo::flag38");
static_assert(offsetof(CGoodDistributionInfo, count) == 0x8, "CGoodDistributionInfo::count");
static_assert(offsetof(CGoodDistributionInfo, entries) == 0x10, "CGoodDistributionInfo::entries");
static_assert(offsetof(CGoodDistributionInfo, good) == 0x3c, "CGoodDistributionInfo::good");
static_assert(offsetof(CGoodDistributionInfo, value40) == 0x40, "CGoodDistributionInfo::value40");

} /* namespace game::info */

/* Hook entry points: the constructor (0x004a9260) and the slot 1 size function (0x004a9290). */
void S4R_CGoodDistributionInfo_Construct(void);  /* no this: the original stores to absolute addresses and is called without an object */
uint32_t CC_THISCALL S4R_CGoodDistributionInfo_GetSize(game::info::CGoodDistributionInfo *self);

#endif
