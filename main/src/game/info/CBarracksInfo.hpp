/* game/info/CBarracksInfo.hpp - the info record CBarracksInfo (RTTI), a fixed-address object of S4_Main.exe at 0x00794230.
   Vtable 0x005d73f0 (the game's: slot 0 Reset 0x4A95A0, slot 1 GetSize 0x004a8f40), constructor 0x004a8f20.
   Barracks info record. Its address is the data word of an event built in the function around 0x41E361 and posted to the engine at 0xA32A10 when that is set. */
#ifndef S4R_CBARRACKSINFO_HPP
#define S4R_CBARRACKSINFO_HPP

#include "msvc6.h"
#include "game/info/CInfoRecord.hpp"

namespace game::info {

class CBarracksInfo : public CInfoRecord {
public:
    /* The object at 0x00794230 (a global of the original; the accessor is the only place of its address). */
    static CBarracksInfo &Instance() { return s_instance; }
    static CBarracksInfo s_instance; /* 0x794230 in the exe; a variable of the rebuild now (engine/MovedGlobals.cpp) */
    /* The RTTI vtable of the class (game data, not written here): slot 0 is Reset, slot 1 GetSize. */
    static inline const uint32_t kVtable = 0x005d73f0u;
    /* The size of the record: slot 1 returns it (0x004a8f40: mov eax, 0x20). */
    static constexpr uint32_t kSize = 0x20;

    /* The constructor (0x004a8f20): clears the first data dword and stores the vtable at +0. */
    void Construct();

    uint32_t kind;  /* +0x4: cleared by the constructor; named kind as in the sibling records, no writer of a kind was found */
    uint8_t bytes08[0x18];  /* +0x8: not named, no reader of these bytes was found */
};

static_assert(sizeof(CBarracksInfo) == CBarracksInfo::kSize, "CBarracksInfo: size");
static_assert(offsetof(CBarracksInfo, kind) == 0x4, "CBarracksInfo::kind");

} /* namespace game::info */

/* Hook entry points: the constructor (0x004a8f20) and the slot 1 size function (0x004a8f40). */
void S4R_CBarracksInfo_Construct(void);  /* no this: the original stores to absolute addresses and is called without an object */
uint32_t CC_THISCALL S4R_CBarracksInfo_GetSize(game::info::CBarracksInfo *self);

#endif
