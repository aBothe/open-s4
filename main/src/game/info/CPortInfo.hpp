/* game/info/CPortInfo.hpp - the info record CPortInfo (RTTI; vtable 0x005D73CC, object 0x00794660, record size 0x34).
   Slot 0 of the vtable is the shared Reset (CInfoExchange, 0x4A95A0); slot 1 is the size function 0x004A8E80,
   rebuilt in CPortInfo.cpp as S4R_CPortInfo_GetSize. The constructor 0x004A8E60 is rebuilt as CPortInfo::Construct and hooked;
   the CRT's static initializer calls it through the thunk 0x004A8E50. Fields: the constructor clears +0x04 and stores the vtable at +0x00; the other fields are not decoded yet.
   Readers (Ghidra XrefsAll, the object address): 2 data references (no named function, and 2 in unnamed code); the constructor store at 0x004A8E6A.
   The original's other data is not decoded; the object is a fixed-address global, read through Instance(). */
#ifndef S4R_CPORTINFO_HPP
#define S4R_CPORTINFO_HPP

#include <stdint.h>
#include <stddef.h>
#include "game/info/SlotValuePair.hpp"
#include "game/info/CBuildingInfo.hpp"

namespace game::info {

class CPortInfo final : public CBuildingInfo {
public:
    /* The record size: slot 1 of the class returns it (S4R_CPortInfo_GetSize). */
    static constexpr uint32_t kSize = 0x34;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 21;
    /* the DLL storage of the object (0x794660 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The object of the original: the global at 0x00794660. */
    static CPortInfo &Instance() { return *reinterpret_cast<CPortInfo *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();

    /* 0x004A8E60 (no arguments; ret): the constructor, clear +0x04, then the vtable store at +0x00. Named method, not a C++ constructor: the object
       is at a fixed address. */
    CPortInfo();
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
    SlotValuePair pairs[16];  /* +0x14: the trade piles; the index is not checked */
};

static_assert(sizeof(CPortInfo) == CPortInfo::kSize, "CPortInfo is 0x34 bytes");
static_assert(offsetof(CPortInfo, firstDword) == 0x04, "CPortInfo: +0x04");

static_assert(offsetof(CPortInfo, typeLow) == 0x08, "CPortInfo::typeLow");
static_assert(offsetof(CPortInfo, race) == 0x09, "CPortInfo::race");
static_assert(offsetof(CPortInfo, hasTarget) == 0x0A, "CPortInfo::hasTarget");
static_assert(offsetof(CPortInfo, byte0B) == 0x0B, "CPortInfo::byte0B");
static_assert(offsetof(CPortInfo, working) == 0x0C, "CPortInfo::working");
static_assert(offsetof(CPortInfo, byte0D) == 0x0D, "CPortInfo::byte0D");
static_assert(offsetof(CPortInfo, countNone) == 0x0F, "CPortInfo::countNone");
static_assert(offsetof(CPortInfo, countBuilt) == 0x10, "CPortInfo::countBuilt");
static_assert(offsetof(CPortInfo, inhabitant) == 0x11, "CPortInfo::inhabitant");
static_assert(offsetof(CPortInfo, pairs) == 0x14, "CPortInfo::pairs");

} /* namespace game::info */


#endif
