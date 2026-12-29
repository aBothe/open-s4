/* game/info/CFreeCarrierInfo.hpp - the info record CFreeCarrierInfo (RTTI), a fixed-address object of S4_Main.exe at 0x00793f70.
   Vtable 0x005d7468 (the game's: slot 0 Reset 0x4A95A0, slot 1 GetSize 0x004a91c0), constructor 0x004a91a0.
   Free carrier info record. CInputProcessor::RegisterFreeCarrierInfo (0x4AB4A0) registers it as a logic command target: the command function 0x457800 gets this record as its first argument, and the argument byte is the caller's byte at +0x69. */
#ifndef S4R_CFREECARRIERINFO_HPP
#define S4R_CFREECARRIERINFO_HPP

#include "msvc6.h"
#include "game/info/CInfoRecord.hpp"

namespace game::info {

class CFreeCarrierInfo : public CInfoRecord {
public:
    /* The object at 0x00793f70 (a global of the original; the accessor is the only place of its address). */
    static CFreeCarrierInfo &Instance() { return s_instance; }
    static CFreeCarrierInfo s_instance; /* 0x793F70 in the exe; a variable of the rebuild now (engine/MovedGlobals.cpp) */
    /* The RTTI vtable of the class (game data, not written here): slot 0 is Reset, slot 1 GetSize. */
    static inline const uint32_t kVtable = 0x005d7468u;
    /* The size of the record: slot 1 returns it (0x004a91c0: mov eax, 0x38). */
    static constexpr uint32_t kSize = 0x38;

    /* The constructor (0x004a91a0): clears the first data dword and stores the vtable at +0. */
    void Construct();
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

/* Hook entry points: the constructor (0x004a91a0) and the slot 1 size function (0x004a91c0). */
void S4R_CFreeCarrierInfo_Construct(void);  /* no this: the original stores to absolute addresses and is called without an object */
uint32_t CC_THISCALL S4R_CFreeCarrierInfo_GetSize(game::info::CFreeCarrierInfo *self);
uint32_t CC_CDECL S4R_CFreeCarrierInfo_Command457800(game::info::CFreeCarrierInfo *record, uint32_t flag); /* 0x457800 */

#endif
