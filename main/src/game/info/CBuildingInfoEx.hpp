/* game/info/CBuildingInfoEx.hpp - the info record CBuildingInfoEx (RTTI), a fixed-address object of S4_Main.exe at 0x00794648.
   Vtable 0x005d7390 (the game's: slot 0 Reset 0x4A95A0, slot 1 GetSize 0x004a8d40), constructor 0x004a8d20.
   Building info record (extended). Its address is the data word of five events built in 0x41EAE4, 0x42FC0E, 0x431056, 0x437A46 and 0x439247 (CEvn_Event vtable 0x5C10A8 in the last two). */
#ifndef S4R_CBUILDINGINFOEX_HPP
#define S4R_CBUILDINGINFOEX_HPP

#include "msvc6.h"
#include "game/info/CInfoRecord.hpp"

namespace game::info {

class CBuildingInfoEx : public CInfoRecord {
public:
    /* The object at 0x00794648 (a global of the original; the accessor is the only place of its address). */
    static CBuildingInfoEx &Instance() { return s_instance; }
    static CBuildingInfoEx s_instance; /* 0x794648 in the exe; a variable of the rebuild now (engine/MovedGlobals.cpp) */
    /* The RTTI vtable of the class (game data, not written here): slot 0 is Reset, slot 1 GetSize. */
    static inline const uint32_t kVtable = 0x005d7390u;
    /* The size of the record: slot 1 returns it (0x004a8d40: mov eax, 0x14). */
    static constexpr uint32_t kSize = 0x14;

    /* The constructor (0x004a8d20): clears the first data dword and stores the vtable at +0. */
    void Construct();

    uint32_t kind;  /* +0x4: the record kind the GUI event reads; cleared by the constructor */
    uint8_t bytes08[0xc];  /* +0x8: not named, no reader of these bytes was found */
};

static_assert(sizeof(CBuildingInfoEx) == CBuildingInfoEx::kSize, "CBuildingInfoEx: size");
static_assert(offsetof(CBuildingInfoEx, kind) == 0x4, "CBuildingInfoEx::kind");

} /* namespace game::info */

/* Hook entry points: the constructor (0x004a8d20) and the slot 1 size function (0x004a8d40). */
void S4R_CBuildingInfoEx_Construct(void);  /* no this: the original stores to absolute addresses and is called without an object */
uint32_t CC_THISCALL S4R_CBuildingInfoEx_GetSize(game::info::CBuildingInfoEx *self);

#endif
