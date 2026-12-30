/* game/info/CBuildingSiteInfo.hpp - the info record CBuildingSiteInfo (RTTI), a fixed-address object of S4_Main.exe at 0x00794af0.
   Vtable 0x005d739c (the game's: slot 0 Reset 0x4A95A0, slot 1 GetSize 0x004a8d80), constructor 0x004a8d60.
   Building site info record. Its address is the data word of an event built in 0x42D8BA (posted like the others). */
#ifndef S4R_CBUILDINGSITEINFO_HPP
#define S4R_CBUILDINGSITEINFO_HPP

#include <stdint.h>
#include <stddef.h>
#include "game/info/CBuildingInfo.hpp"

namespace game::info {

class CBuildingSiteInfo final : public CBuildingInfo {
public:
    /* The object at 0x00794af0 (a global of the original; the accessor is the only place of its address). */
    static CBuildingSiteInfo &Instance() { return *reinterpret_cast<CBuildingSiteInfo *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();
    /* The size of the record: slot 1 returns it (0x004a8d80: mov eax, 0x24). */
    static constexpr uint32_t kSize = 0x24;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 6;
    /* the DLL storage of the object (0x794AF0 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The constructor (0x004a8d60): clears the first data dword and stores the vtable at +0. */
    CBuildingSiteInfo();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }

    uint32_t kind;  /* +0x4: the record kind the GUI event reads; cleared by the constructor */
    uint8_t typeLow;  /* +0x08: the low byte of the object's type word */
    uint8_t race;  /* +0x09: the object's race */
    uint8_t unnamed0A;
    uint8_t byte0B;  /* +0x0B */
    uint8_t ownerBit12;  /* +0x0C: bit 12 of the owner object's flags */
    uint8_t entryPos;  /* +0x0D: 1 when the footprint's +0x1EC is above 0 */
    uint8_t cellFlag;  /* +0x0E */
    uint8_t countNone;  /* +0x0F */
    uint8_t countBuilt;  /* +0x10 */
    uint8_t entryInhabitant;  /* +0x11 */
    uint8_t entryTool;  /* +0x12 */
    uint8_t unnamed13;
    uint8_t material7Kind;  /* +0x14 */
    uint8_t material7Gap;  /* +0x15 */
    uint8_t material32Kind;  /* +0x16 */
    uint8_t material32Gap;  /* +0x17 */
    uint8_t material14Kind;  /* +0x18 */
    uint8_t material14Gap;  /* +0x19 */
    uint8_t pile7Slot15;  /* +0x1A */
    uint8_t pile7Amount;  /* +0x1B */
    uint8_t pile32Slot15;  /* +0x1C */
    uint8_t pile32Amount;  /* +0x1D */
    uint8_t pile14Slot15;  /* +0x1E */
    uint8_t pile14Amount;  /* +0x1F */
    uint8_t claimMode;  /* +0x20 */
    uint8_t unnamed21[0x3];
};

static_assert(sizeof(CBuildingSiteInfo) == CBuildingSiteInfo::kSize, "CBuildingSiteInfo: size");
static_assert(offsetof(CBuildingSiteInfo, kind) == 0x4, "CBuildingSiteInfo::kind");

static_assert(offsetof(CBuildingSiteInfo, typeLow) == 0x08, "CBuildingSiteInfo::typeLow");
static_assert(offsetof(CBuildingSiteInfo, race) == 0x09, "CBuildingSiteInfo::race");
static_assert(offsetof(CBuildingSiteInfo, byte0B) == 0x0B, "CBuildingSiteInfo::byte0B");
static_assert(offsetof(CBuildingSiteInfo, ownerBit12) == 0x0C, "CBuildingSiteInfo::ownerBit12");
static_assert(offsetof(CBuildingSiteInfo, entryPos) == 0x0D, "CBuildingSiteInfo::entryPos");
static_assert(offsetof(CBuildingSiteInfo, cellFlag) == 0x0E, "CBuildingSiteInfo::cellFlag");
static_assert(offsetof(CBuildingSiteInfo, countNone) == 0x0F, "CBuildingSiteInfo::countNone");
static_assert(offsetof(CBuildingSiteInfo, countBuilt) == 0x10, "CBuildingSiteInfo::countBuilt");
static_assert(offsetof(CBuildingSiteInfo, entryInhabitant) == 0x11, "CBuildingSiteInfo::entryInhabitant");
static_assert(offsetof(CBuildingSiteInfo, entryTool) == 0x12, "CBuildingSiteInfo::entryTool");
static_assert(offsetof(CBuildingSiteInfo, material7Kind) == 0x14, "CBuildingSiteInfo::material7Kind");
static_assert(offsetof(CBuildingSiteInfo, material7Gap) == 0x15, "CBuildingSiteInfo::material7Gap");
static_assert(offsetof(CBuildingSiteInfo, material32Kind) == 0x16, "CBuildingSiteInfo::material32Kind");
static_assert(offsetof(CBuildingSiteInfo, material32Gap) == 0x17, "CBuildingSiteInfo::material32Gap");
static_assert(offsetof(CBuildingSiteInfo, material14Kind) == 0x18, "CBuildingSiteInfo::material14Kind");
static_assert(offsetof(CBuildingSiteInfo, material14Gap) == 0x19, "CBuildingSiteInfo::material14Gap");
static_assert(offsetof(CBuildingSiteInfo, pile7Slot15) == 0x1A, "CBuildingSiteInfo::pile7Slot15");
static_assert(offsetof(CBuildingSiteInfo, pile7Amount) == 0x1B, "CBuildingSiteInfo::pile7Amount");
static_assert(offsetof(CBuildingSiteInfo, pile32Slot15) == 0x1C, "CBuildingSiteInfo::pile32Slot15");
static_assert(offsetof(CBuildingSiteInfo, pile32Amount) == 0x1D, "CBuildingSiteInfo::pile32Amount");
static_assert(offsetof(CBuildingSiteInfo, pile14Slot15) == 0x1E, "CBuildingSiteInfo::pile14Slot15");
static_assert(offsetof(CBuildingSiteInfo, pile14Amount) == 0x1F, "CBuildingSiteInfo::pile14Amount");
static_assert(offsetof(CBuildingSiteInfo, claimMode) == 0x20, "CBuildingSiteInfo::claimMode");

} /* namespace game::info */


#endif
