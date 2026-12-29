/* game/info/CFreeCarrierInfo.hpp - the info record CFreeCarrierInfo (RTTI), a fixed-address object of S4_Main.exe at 0x00793f70.
   Vtable 0x005d7468 (the game's: slot 0 Reset 0x4A95A0, slot 1 GetSize 0x004a91c0), constructor 0x004a91a0.
   Free carrier info record. CInputProcessor::RegisterFreeCarrierInfo (0x4AB4A0) registers it as a logic command target: the command function 0x457800 gets this record as its first argument, and the argument byte is the caller's byte at +0x69. */
#ifndef S4R_CFREECARRIERINFO_HPP
#define S4R_CFREECARRIERINFO_HPP

#include "msvc6.h"
#include "game/info/CInfoExchange.hpp"

namespace game::info {

class CFreeCarrierInfo final : public CInfoExchange {
public:
    /* The object at 0x00793f70 (a global of the original; the accessor is the only place of its address). */
    static CFreeCarrierInfo &Instance() { return *reinterpret_cast<CFreeCarrierInfo *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();
    /* The size of the record: slot 1 returns it (0x004a91c0: mov eax, 0x38). */
    static constexpr uint32_t kSize = 0x38;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 11;
    /* the DLL storage of the object (0x793F70 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The constructor (0x004a91a0): clears the first data dword and stores the vtable at +0. */
    CFreeCarrierInfo();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }
    /* 0x457800 (cdecl, two stack arguments: the record and the flag byte, ret 0): the command the logic table runs for this record.
       Calls slot 0 (Reset), fills the record from the cursor object (0x458000) when it belongs to the local player, then sends the
       event 0x25C (flag set) or 0x25A with the record as lParam. Returns the send result (0 without an event engine). */
    static uint32_t Command(CFreeCarrierInfo *record, uint32_t flag);

    uint32_t kind;  /* +0x4: cleared by the constructor; named kind as in the sibling records, no writer of a kind was found */
    uint8_t bytes08[0x30];  /* +0x8: not named, no reader of these bytes was found */
};

static_assert(sizeof(CFreeCarrierInfo) == CFreeCarrierInfo::kSize, "CFreeCarrierInfo: size");
static_assert(offsetof(CFreeCarrierInfo, kind) == 0x4, "CFreeCarrierInfo::kind");

} /* namespace game::info */

uint32_t CC_CDECL S4R_CFreeCarrierInfo_Command457800(game::info::CFreeCarrierInfo *record, uint32_t flag); /* 0x457800 */

#endif
