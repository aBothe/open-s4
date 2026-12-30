/* game/info/CResourceUpgradeInfo.hpp - the info record CResourceUpgradeInfo (RTTI; vtable 0x005D73B4, object 0x00794AB8, record size 0x34).
   Slot 0 of the vtable is the shared Reset (CInfoExchange, 0x4A95A0); slot 1 is the size function 0x004A8E00,
   rebuilt in CResourceUpgradeInfo.cpp as S4R_CResourceUpgradeInfo_GetSize. The constructor 0x004A8DE0 is rebuilt as CResourceUpgradeInfo::Construct and hooked;
   the CRT's static initializer calls it through the thunk 0x004A8DD0. Fields: the constructor clears +0x04 and stores the vtable at +0x00; the other fields are not decoded yet.
   Readers (Ghidra XrefsAll, the object address): 5 data references (no named function, and 5 in unnamed code); the constructor store at 0x004A8DEA.
   The original's other data is not decoded; the object is a fixed-address global, read through Instance(). */
#ifndef S4R_CRESOURCEUPGRADEINFO_HPP
#define S4R_CRESOURCEUPGRADEINFO_HPP

#include <stdint.h>
#include <stddef.h>
#include "game/info/SlotValuePair.hpp"
#include "game/info/CBuildingInfo.hpp"

namespace game::info {

#pragma pack(push, 1)
class CResourceUpgradeInfo final : public CBuildingInfo {
public:
    /* The record size: slot 1 of the class returns it (S4R_CResourceUpgradeInfo_GetSize). */
    static constexpr uint32_t kSize = 0x34;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 23;
    /* the DLL storage of the object (0x794AB8 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The object of the original: the global at 0x00794AB8. */
    static CResourceUpgradeInfo &Instance() { return *reinterpret_cast<CResourceUpgradeInfo *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();

    /* 0x004A8DE0 (no arguments; ret): the constructor, clear +0x04, then the vtable store at +0x00. Named method, not a C++ constructor: the object
       is at a fixed address. */
    CResourceUpgradeInfo();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }

    /* +0x04: the first data dword, cleared by the constructor (named after that write; its meaning is not known). */
    uint32_t firstDword;
    uint8_t typeLow;       /* +0x08: the low byte of the object's type word */
    uint8_t race;          /* +0x09: the object's race */
    uint8_t hasTarget;     /* +0x0A: the role's hasTarget (guess) */
    uint8_t byte0B;        /* +0x0B */
    uint8_t working;       /* +0x0C: the object's working flag */
    uint8_t byte0D;        /* +0x0D */
    uint8_t byte0E;        /* +0x0E: the mine's average table value */
    uint8_t countNone;     /* +0x0F: the count of mode 0 */
    uint8_t countBuilt;    /* +0x10: the count of mode 1 */
    uint8_t inhabitant;    /* +0x11: the footprint byte +0x1DE */
    uint8_t unnamed12[2];
    /* from +0x14 the writers disagree: the mine clears dwords and writes its pairs, the production building writes two pair lists */
    union {
        SlotValuePair pairs[16];        /* +0x14: one per listed object; the index is not checked */
        struct {
            uint32_t dword14;           /* +0x14: cleared by the mine */
            uint32_t dword18;           /* +0x18 */
            uint16_t word1C;            /* +0x1C */
            union {
                uint32_t dword1E;       /* +0x1E */
                SlotValuePair watched;  /* +0x1E: the mine's watched object */
            };
            uint32_t dword22;           /* +0x22 */
            uint32_t dword26;           /* +0x26 */
            uint32_t dword2A;           /* +0x2A */
            uint32_t dword2E;           /* +0x2E */
            uint16_t unnamed32;
        };
    };
};

#pragma pack(pop)

static_assert(sizeof(CResourceUpgradeInfo) == CResourceUpgradeInfo::kSize, "CResourceUpgradeInfo is 0x34 bytes");
static_assert(offsetof(CResourceUpgradeInfo, firstDword) == 0x04, "CResourceUpgradeInfo: +0x04");

static_assert(offsetof(CResourceUpgradeInfo, typeLow) == 0x08, "CResourceUpgradeInfo::typeLow");
static_assert(offsetof(CResourceUpgradeInfo, byte0E) == 0x0E, "CResourceUpgradeInfo::byte0E");
static_assert(offsetof(CResourceUpgradeInfo, inhabitant) == 0x11, "CResourceUpgradeInfo::inhabitant");
static_assert(offsetof(CResourceUpgradeInfo, pairs) == 0x14, "CResourceUpgradeInfo::pairs");
static_assert(offsetof(CResourceUpgradeInfo, dword18) == 0x18, "CResourceUpgradeInfo::dword18");
static_assert(offsetof(CResourceUpgradeInfo, word1C) == 0x1C, "CResourceUpgradeInfo::word1C");
static_assert(offsetof(CResourceUpgradeInfo, dword1E) == 0x1E, "CResourceUpgradeInfo::dword1E");
static_assert(offsetof(CResourceUpgradeInfo, dword22) == 0x22, "CResourceUpgradeInfo::dword22");
static_assert(offsetof(CResourceUpgradeInfo, dword2E) == 0x2E, "CResourceUpgradeInfo::dword2E");

} /* namespace game::info */


#endif
