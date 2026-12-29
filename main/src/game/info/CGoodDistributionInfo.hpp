/* game/info/CGoodDistributionInfo.hpp - the info record CGoodDistributionInfo (RTTI), a fixed-address object of S4_Main.exe at 0x00794398.
   Vtable 0x005d748c (the game's: slot 0 Reset 0x4A95A0, slot 1 GetSize 0x004a9290), constructor 0x004a9260.
   Good distribution info record. Its constructor (0x4A9260, reached from the stub at 0x4A9250) also leaves eax at 0; the rebuilt constructor does not set eax (no reader of eax after the static initializer was found). The function at 0x4AB5E0 stores the caller's dword +8 in +0x3C and registers the record (0x4A18C0 with this record and the caller's byte +0x69). */
#ifndef S4R_CGOODDISTRIBUTIONINFO_HPP
#define S4R_CGOODDISTRIBUTIONINFO_HPP

#include <stdint.h>
#include <stddef.h>
#include "game/info/CInfoExchange.hpp"
#include "game/GoodKind.hpp"
#include "game/ecosector/supply/BuildingSupplyPriority.hpp"

namespace game::info {

class CGoodDistributionInfo final : public CInfoExchange {
public:
    /* The object at 0x00794398 (a global of the original; the accessor is the only place of its address). */
    static CGoodDistributionInfo &Instance() { return *reinterpret_cast<CGoodDistributionInfo *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();
    /* The size of the record: slot 1 returns it (0x004a9290: mov eax, 0x44). */
    static constexpr uint32_t kSize = 0x44;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 12;
    /* the DLL storage of the object (0x794398 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The constructor (0x004a9260): clears the first data dword and stores the vtable at +0. */
    CGoodDistributionInfo();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }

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


#endif
