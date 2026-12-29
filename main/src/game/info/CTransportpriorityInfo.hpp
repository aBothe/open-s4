/* game/info/CTransportpriorityInfo.hpp - the info record CTransportpriorityInfo (RTTI; vtable 0x005D7480, object 0x007944C8, record size 0x88).
   Slot 0 of the vtable is the shared Reset (CInfoExchange, 0x4A95A0); slot 1 is the size function 0x004A9240,
   rebuilt in CTransportpriorityInfo.cpp as S4R_CTransportpriorityInfo_GetSize. The constructor 0x004A9220 is rebuilt as CTransportpriorityInfo::Construct and hooked;
   the CRT's static initializer calls it through the thunk 0x004A9210. Fields: +0x08 valid and, from +0x0C, the goods in priority order (filled by CEcoSector 0x49CCB0); the constructor clears +0x04, +0x08 and +0x0C after the vtable store.
   Readers (Ghidra XrefsAll, the object address): 3 data references (CEcoSectorManager::ChangeTransportPriorityAndNotify, CInputProcessor::RegisterTransportPriorityInfo); the constructor store at 0x004A9222.
   The object is a fixed-address global, read through Instance(). */
#ifndef S4R_CTRANSPORTPRIORITYINFO_HPP
#define S4R_CTRANSPORTPRIORITYINFO_HPP

#include <stdint.h>
#include <stddef.h>
#include "game/info/CInfoExchange.hpp"
#include "game/GoodKind.hpp"

namespace game::info {

class CTransportpriorityInfo final : public CInfoExchange {
public:
    /* The record size: slot 1 of the class returns it (S4R_CTransportpriorityInfo_GetSize). */
    static constexpr uint32_t kSize = 0x88;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 31;
    /* the DLL storage of the object (0x7944C8 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The object of the original: the global at 0x007944C8. */
    static CTransportpriorityInfo &Instance() { return *reinterpret_cast<CTransportpriorityInfo *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();

    /* 0x004A9220 (no arguments; ret): the constructor, vtable store, then +0x04 dword, +0x08 byte and +0x0C dword cleared (no +0x09..+0x0B writes). Named method, not a C++ constructor: the object
       is at a fixed address. */
    CTransportpriorityInfo();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }

    /* +0x04: the dword the constructor clears first (named after that write; its meaning is not known). */
    uint32_t firstDword;
    /* +0x08: set to 1 by 0x4A19B0 when a sector filled the record, to 0 when there was none. */
    uint8_t valid;
    /* +0x09..+0x0B: not written by the constructor (padding of the layout, not decoded). */
    uint8_t reserved09[3];
    /* +0x0C: the number of goods the tribe has a priority for. */
    int32_t count;
    /* +0x10: those goods, the first to be transported first. */
    game::GoodKind goods[30];
};

static_assert(sizeof(CTransportpriorityInfo) == CTransportpriorityInfo::kSize, "CTransportpriorityInfo is 0x88 bytes");
static_assert(offsetof(CTransportpriorityInfo, firstDword) == 0x04, "CTransportpriorityInfo: +0x04");
static_assert(offsetof(CTransportpriorityInfo, valid) == 0x08, "CTransportpriorityInfo: +0x08");
static_assert(offsetof(CTransportpriorityInfo, count) == 0x0C, "CTransportpriorityInfo: +0x0C");
static_assert(offsetof(CTransportpriorityInfo, goods) == 0x10, "CTransportpriorityInfo: +0x10");

} /* namespace game::info */


#endif
