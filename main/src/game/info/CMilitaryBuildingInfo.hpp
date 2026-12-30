/* game/info/CMilitaryBuildingInfo.hpp - the info record CMilitaryBuildingInfo (RTTI; vtable 0x005D73C0, object 0x00794250, record size 0x3C).
   Slot 0 of the vtable is the shared Reset (CInfoExchange, 0x4A95A0); slot 1 is the size function 0x004A8E40,
   rebuilt in CMilitaryBuildingInfo.cpp as S4R_CMilitaryBuildingInfo_GetSize. The constructor 0x004A8E20 is rebuilt as CMilitaryBuildingInfo::Construct and hooked;
   the CRT's static initializer calls it through the thunk 0x004A8E10. Fields: the constructor clears +0x04 and stores the vtable at +0x00; the other fields are not decoded yet.
   Readers (Ghidra XrefsAll, the object address): 2 data references (no named function, and 2 in unnamed code); the constructor store at 0x004A8E2A.
   The original's other data is not decoded; the object is a fixed-address global, read through Instance(). */
#ifndef S4R_CMILITARYBUILDINGINFO_HPP
#define S4R_CMILITARYBUILDINGINFO_HPP

#include <stdint.h>
#include <stddef.h>
#include "game/info/TypeValuePair.hpp"
#include "game/info/CBuildingInfo.hpp"

namespace game::info {

class CMilitaryBuildingInfo final : public CBuildingInfo {
public:
    /* The record size: slot 1 of the class returns it (S4R_CMilitaryBuildingInfo_GetSize). */
    static constexpr uint32_t kSize = 0x3C;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 18;
    /* the DLL storage of the object (0x794250 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The object of the original: the global at 0x00794250. */
    static CMilitaryBuildingInfo &Instance() { return *reinterpret_cast<CMilitaryBuildingInfo *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();

    /* 0x004A8E20 (no arguments; ret): the constructor, clear +0x04, then the vtable store at +0x00. Named method, not a C++ constructor: the object
       is at a fixed address. */
    CMilitaryBuildingInfo();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }

    /* +0x04: the first data dword, cleared by the constructor (named after that write; its meaning is not known). */
    uint32_t firstDword;
    uint8_t typeLow;  /* +0x08: the low byte of the object's type word */
    uint8_t race;  /* +0x09: the object's race */
    uint8_t hasTarget;  /* +0x0A: the role's hasTarget (guess) */
    uint8_t byte0B;  /* +0x0B */
    uint8_t working;  /* +0x0C: the object's working flag */
    uint8_t byte0D;  /* +0x0D */
    uint8_t unnamed0E;
    uint8_t countNone;  /* +0x0F: the count of mode 0 */
    uint8_t countBuilt;  /* +0x10: the count of mode 1 */
    uint8_t inhabitant;  /* +0x11: the footprint byte +0x1DE */
    uint8_t unnamed12[0x2];
    TypeValuePair garrisonB[10];  /* +0x14: the settlers in the footprint's top places */
    TypeValuePair garrisonA[10];  /* +0x28: the settlers in the other places */
};

static_assert(sizeof(CMilitaryBuildingInfo) == CMilitaryBuildingInfo::kSize, "CMilitaryBuildingInfo is 0x3C bytes");
static_assert(offsetof(CMilitaryBuildingInfo, firstDword) == 0x04, "CMilitaryBuildingInfo: +0x04");

static_assert(offsetof(CMilitaryBuildingInfo, typeLow) == 0x08, "CMilitaryBuildingInfo::typeLow");
static_assert(offsetof(CMilitaryBuildingInfo, race) == 0x09, "CMilitaryBuildingInfo::race");
static_assert(offsetof(CMilitaryBuildingInfo, hasTarget) == 0x0A, "CMilitaryBuildingInfo::hasTarget");
static_assert(offsetof(CMilitaryBuildingInfo, byte0B) == 0x0B, "CMilitaryBuildingInfo::byte0B");
static_assert(offsetof(CMilitaryBuildingInfo, working) == 0x0C, "CMilitaryBuildingInfo::working");
static_assert(offsetof(CMilitaryBuildingInfo, byte0D) == 0x0D, "CMilitaryBuildingInfo::byte0D");
static_assert(offsetof(CMilitaryBuildingInfo, countNone) == 0x0F, "CMilitaryBuildingInfo::countNone");
static_assert(offsetof(CMilitaryBuildingInfo, countBuilt) == 0x10, "CMilitaryBuildingInfo::countBuilt");
static_assert(offsetof(CMilitaryBuildingInfo, inhabitant) == 0x11, "CMilitaryBuildingInfo::inhabitant");
static_assert(offsetof(CMilitaryBuildingInfo, garrisonB) == 0x14, "CMilitaryBuildingInfo::garrisonB");
static_assert(offsetof(CMilitaryBuildingInfo, garrisonA) == 0x28, "CMilitaryBuildingInfo::garrisonA");

} /* namespace game::info */


#endif
