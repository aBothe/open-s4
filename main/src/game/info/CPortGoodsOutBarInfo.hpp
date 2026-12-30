/* game/info/CPortGoodsOutBarInfo.hpp - the info record CPortGoodsOutBarInfo (RTTI; vtable 0x005D74EC, object 0x00793F38, record size 0x34).
   Slot 0 of the vtable is the shared Reset (CInfoExchange, 0x4A95A0); slot 1 is the size function 0x004A9490,
   rebuilt in CPortGoodsOutBarInfo.cpp as S4R_CPortGoodsOutBarInfo_GetSize. The constructor 0x004A9470 is rebuilt as CPortGoodsOutBarInfo::Construct and hooked;
   the CRT's static initializer calls it through the thunk 0x004A9460. Fields: the constructor clears +0x04 and stores the vtable at +0x00; the other fields are not decoded yet.
   Readers (Ghidra XrefsAll, the object address): 2 data references (no named function, and 2 in unnamed code); the constructor store at 0x004A947A.
   The original's other data is not decoded; the object is a fixed-address global, read through Instance(). */
#ifndef S4R_CPORTGOODSOUTBARINFO_HPP
#define S4R_CPORTGOODSOUTBARINFO_HPP

#include <stdint.h>
#include <stddef.h>
#include "game/info/CInfoExchange.hpp"

namespace game::info {

class CPortGoodsOutBarInfo final : public CInfoExchange {
public:
    /* The record size: slot 1 of the class returns it (S4R_CPortGoodsOutBarInfo_GetSize). */
    static constexpr uint32_t kSize = 0x34;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 19;
    /* the DLL storage of the object (0x793F38 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The object of the original: the global at 0x00793F38. */
    static CPortGoodsOutBarInfo &Instance() { return *reinterpret_cast<CPortGoodsOutBarInfo *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();

    /* 0x004A9470 (no arguments; ret): the constructor, clear +0x04, then the vtable store at +0x00. Named method, not a C++ constructor: the object
       is at a fixed address. */
    CPortGoodsOutBarInfo();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }

    /* +0x04: the first data dword, cleared by the constructor (named after that write; its meaning is not known). */
    uint32_t firstDword;
    /* +0x08: the rest of the record, not decoded yet. */
    uint8_t byte08;
    int8_t counts[0x2B]; /* +0x9: the count of each row of dialog 0x35 */
};

static_assert(sizeof(CPortGoodsOutBarInfo) == CPortGoodsOutBarInfo::kSize, "CPortGoodsOutBarInfo is 0x34 bytes");
static_assert(offsetof(CPortGoodsOutBarInfo, counts) == 0x09, "CPortGoodsOutBarInfo::counts");
static_assert(offsetof(CPortGoodsOutBarInfo, firstDword) == 0x04, "CPortGoodsOutBarInfo: +0x04");

} /* namespace game::info */


#endif
