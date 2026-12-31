/* game/info/CVehicleLoadInfo.hpp - the info record CVehicleLoadInfo (RTTI; vtable 0x005D742C, object 0x00794290, record size 0x104).
   Slot 0 of the vtable is the shared Reset (CInfoExchange, 0x4A95A0); slot 1 is the size function 0x004A9080,
   rebuilt in CVehicleLoadInfo.cpp as S4R_CVehicleLoadInfo_GetSize. The constructor 0x004A9060 is rebuilt as CVehicleLoadInfo::Construct and hooked;
   the CRT's static initializer calls it through the thunk 0x004A9050. Fields: the constructor clears +0x04 and stores the vtable at +0x00; the other fields are not decoded yet.
   Readers (Ghidra XrefsAll, the object address): 4 data references (no named function, and 4 in unnamed code); the constructor store at 0x004A906A.
   The original's other data is not decoded; the object is a fixed-address global, read through Instance(). */
#pragma once

#include <stdint.h>
#include <stddef.h>
#include "game/info/CInfoExchange.hpp"

namespace game::info {

class CVehicleLoadInfo final : public CInfoExchange {
public:
    /* The record size: slot 1 of the class returns it (S4R_CVehicleLoadInfo_GetSize). */
    static constexpr uint32_t kSize = 0x104;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 33;
    /* the DLL storage of the object (0x794290 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The object of the original: the global at 0x00794290. */
    static CVehicleLoadInfo &Instance() { return *reinterpret_cast<CVehicleLoadInfo *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();

    /* 0x004A9060 (no arguments; ret): the constructor, clear +0x04, then the vtable store at +0x00. Named method, not a C++ constructor: the object
       is at a fixed address. */
    CVehicleLoadInfo();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }

    /* +0x04: the first data dword, cleared by the constructor (named after that write; its meaning is not known). */
    uint32_t firstDword;
    /* one goods row of dialog 0x29 */
    struct Goods {
        int32_t kind;
        int32_t current;
        int32_t maximum;
    };
    static_assert(sizeof(Goods) == 0x0C, "CVehicleLoadInfo::Goods");

    union {
        struct {
            uint32_t snapshotField50;  /* +0x08 */
            uint32_t snapshotFirst54;  /* +0x0C */
            uint8_t unnamed10[0x4];
            uint32_t snapshotField5C;  /* +0x14 */
            uint32_t snapshotSecond60;  /* +0x18 */
            uint8_t unnamed1C[0xE8];
        };
        struct {
            Goods goods[20];  /* +0x08: the rows of dialog 0x29 */
            uint8_t hasSettlementSpace;      /* +0xF8: room to found a settlement here */
            uint8_t isFoundationCart;        /* +0xF9 */
            uint8_t canBecomeFoundationCart; /* +0xFA: the sector holds enough goods */
            uint8_t planFlag; /* +0xFB */
            uint32_t settlersInside; /* +0xFC: written by CCart::Slot37 (the name is a guess) */
            uint32_t requiredSettlers; /* +0x100: written by CCart::Slot37 (the name is a guess) */
        };
    };
};

static_assert(sizeof(CVehicleLoadInfo) == CVehicleLoadInfo::kSize, "CVehicleLoadInfo is 0x104 bytes");
static_assert(offsetof(CVehicleLoadInfo, goods) == 0x08, "CVehicleLoadInfo::goods");
static_assert(offsetof(CVehicleLoadInfo, planFlag) == 0xFB, "CVehicleLoadInfo::planFlag");
static_assert(offsetof(CVehicleLoadInfo, firstDword) == 0x04, "CVehicleLoadInfo: +0x04");

static_assert(offsetof(CVehicleLoadInfo, snapshotField50) == 0x08, "CVehicleLoadInfo::snapshotField50");
static_assert(offsetof(CVehicleLoadInfo, snapshotFirst54) == 0x0C, "CVehicleLoadInfo::snapshotFirst54");
static_assert(offsetof(CVehicleLoadInfo, snapshotField5C) == 0x14, "CVehicleLoadInfo::snapshotField5C");
static_assert(offsetof(CVehicleLoadInfo, snapshotSecond60) == 0x18, "CVehicleLoadInfo::snapshotSecond60");

} /* namespace game::info */
