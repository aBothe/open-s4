/* game/info/CPortGoodsTradeBarInfo.hpp - the info record CPortGoodsTradeBarInfo (RTTI; vtable 0x005D74F8, object 0x00794B18, record size 0x3C).
   Slot 0 of the vtable is the shared Reset (CInfoExchange, 0x4A95A0); slot 1 is the size function 0x004A94D0,
   rebuilt in CPortGoodsTradeBarInfo.cpp as S4R_CPortGoodsTradeBarInfo_GetSize. The constructor 0x004A94B0 is rebuilt as CPortGoodsTradeBarInfo::Construct and hooked;
   the CRT's static initializer calls it through the thunk 0x004A94A0. Fields: the constructor clears +0x04 and stores the vtable at +0x00; the other fields are not decoded yet.
   Readers (Ghidra XrefsAll, the object address): 2 data references (no named function, and 2 in unnamed code); the constructor store at 0x004A94BA.
   The original's other data is not decoded; the object is a fixed-address global, read through Instance(). */
#ifndef S4R_CPORTGOODSTRADEBARINFO_HPP
#define S4R_CPORTGOODSTRADEBARINFO_HPP

#include <stdint.h>
#include <stddef.h>
#include "game/info/CInfoExchange.hpp"

namespace game::info {

class CPortGoodsTradeBarInfo final : public CInfoExchange {
public:
    /* The record size: slot 1 of the class returns it (S4R_CPortGoodsTradeBarInfo_GetSize). */
    static constexpr uint32_t kSize = 0x3C;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 20;
    /* the DLL storage of the object (0x794B18 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The object of the original: the global at 0x00794B18. */
    static CPortGoodsTradeBarInfo &Instance() { return *reinterpret_cast<CPortGoodsTradeBarInfo *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();

    /* 0x004A94B0 (no arguments; ret): the constructor, clear +0x04, then the vtable store at +0x00. Named method, not a C++ constructor: the object
       is at a fixed address. */
    CPortGoodsTradeBarInfo();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }

    /* +0x04: the first data dword, cleared by the constructor (named after that write; its meaning is not known). */
    uint32_t firstDword;
    /* +0x08: the rest of the record, not decoded yet. */
    uint8_t byte08;
    uint8_t playerRules[8]; /* +0x9: one per player: dialog 0x36 selects the player's control when it is not zero */
    uint8_t rowRules[0x2B]; /* +0x11: one signed byte per row of dialog 0x36 (above 0: the row is active) */
};

static_assert(sizeof(CPortGoodsTradeBarInfo) == CPortGoodsTradeBarInfo::kSize, "CPortGoodsTradeBarInfo is 0x3C bytes");
static_assert(offsetof(CPortGoodsTradeBarInfo, playerRules) == 0x09, "CPortGoodsTradeBarInfo::playerRules");
static_assert(offsetof(CPortGoodsTradeBarInfo, rowRules) == 0x11, "CPortGoodsTradeBarInfo::rowRules");
static_assert(offsetof(CPortGoodsTradeBarInfo, firstDword) == 0x04, "CPortGoodsTradeBarInfo: +0x04");

} /* namespace game::info */


#endif
