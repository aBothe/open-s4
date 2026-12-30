/* game/info/CStorageInfo.hpp - the info record CStorageInfo (RTTI; vtable 0x005D73D8, object 0x00794598, record size 0x28).
   Slot 0 of the vtable is the shared Reset (CInfoExchange, 0x4A95A0); slot 1 is the size function 0x004A8EC0,
   rebuilt in CStorageInfo.cpp as S4R_CStorageInfo_GetSize. The constructor 0x004A8EA0 is rebuilt as CStorageInfo::Construct and hooked;
   the CRT's static initializer calls it through the thunk 0x004A8E90. Fields: the constructor clears +0x04 and stores the vtable at +0x00; the other fields are not decoded yet.
   Readers (Ghidra XrefsAll, the object address): 1 data references (no named function, and 1 in unnamed code); the constructor store at 0x004A8EAA.
   The original's other data is not decoded; the object is a fixed-address global, read through Instance(). */
#ifndef S4R_CSTORAGEINFO_HPP
#define S4R_CSTORAGEINFO_HPP

#include <stdint.h>
#include <stddef.h>
#include "game/info/SlotValuePair.hpp"
#include "game/info/CBuildingInfo.hpp"

namespace game::info {

class CStorageInfo final : public CBuildingInfo {
public:
    /* The record size: slot 1 of the class returns it (S4R_CStorageInfo_GetSize). */
    static constexpr uint32_t kSize = 0x28;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 29;
    /* the DLL storage of the object (0x794598 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The object of the original: the global at 0x00794598. */
    static CStorageInfo &Instance() { return *reinterpret_cast<CStorageInfo *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();

    /* 0x004A8EA0 (no arguments; ret): the constructor, clear +0x04, then the vtable store at +0x00. Named method, not a C++ constructor: the object
       is at a fixed address. */
    CStorageInfo();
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
    SlotValuePair pairs[10];  /* +0x14: one per listed object; the index is not checked */
};

static_assert(sizeof(CStorageInfo) == CStorageInfo::kSize, "CStorageInfo is 0x28 bytes");
static_assert(offsetof(CStorageInfo, firstDword) == 0x04, "CStorageInfo: +0x04");

static_assert(offsetof(CStorageInfo, typeLow) == 0x08, "CStorageInfo::typeLow");
static_assert(offsetof(CStorageInfo, race) == 0x09, "CStorageInfo::race");
static_assert(offsetof(CStorageInfo, hasTarget) == 0x0A, "CStorageInfo::hasTarget");
static_assert(offsetof(CStorageInfo, byte0B) == 0x0B, "CStorageInfo::byte0B");
static_assert(offsetof(CStorageInfo, working) == 0x0C, "CStorageInfo::working");
static_assert(offsetof(CStorageInfo, byte0D) == 0x0D, "CStorageInfo::byte0D");
static_assert(offsetof(CStorageInfo, countNone) == 0x0F, "CStorageInfo::countNone");
static_assert(offsetof(CStorageInfo, countBuilt) == 0x10, "CStorageInfo::countBuilt");
static_assert(offsetof(CStorageInfo, inhabitant) == 0x11, "CStorageInfo::inhabitant");
static_assert(offsetof(CStorageInfo, pairs) == 0x14, "CStorageInfo::pairs");

} /* namespace game::info */


#endif
