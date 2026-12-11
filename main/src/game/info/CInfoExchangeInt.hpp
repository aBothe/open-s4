/* game/info/CInfoExchangeInt.hpp - the info record CInfoExchangeInt (RTTI), a fixed-address object of S4_Main.exe at 0x007940e0.
   Vtable 0x005d7384 (the game's: slot 0 Reset 0x4A95A0, slot 1 GetSize 0x004a8d00), constructor 0x004a8ce0.
   Exchange info record (internal). FUN_0x41F960 writes it: +4 gets 10, and +8 gets 0 or 1 depending on the event's kind and the owner's flag (the event handler is not identified). */
#ifndef S4R_CINFOEXCHANGEINT_HPP
#define S4R_CINFOEXCHANGEINT_HPP

#include "msvc6.h"
#include "game/info/CInfoRecord.hpp"

namespace game::info {

class CInfoExchangeInt : public CInfoRecord {
public:
    /* The object at 0x007940e0 (a global of the original; the accessor is the only place of its address). */
    static CInfoExchangeInt &Instance() { return GAME_VAR(CInfoExchangeInt, 0x007940e0); }
    /* The RTTI vtable of the class (game data, not written here): slot 0 is Reset, slot 1 GetSize. */
    static constexpr uint32_t kVtable = 0x005d7384;
    /* The size of the record: slot 1 returns it (0x004a8d00: mov eax, 0xc). */
    static constexpr uint32_t kSize = 0xc;

    /* The constructor (0x004a8ce0): clears the first data dword and stores the vtable at +0. */
    void Construct();

    uint32_t exchangeMode;  /* +0x4: set to 10 by FUN_0x41F960 before its checks */
    uint32_t exchangeFlag;  /* +0x8: set to 1 by FUN_0x41F960 when the exchange is blocked (width as in the decompile) */
};

static_assert(sizeof(CInfoExchangeInt) == CInfoExchangeInt::kSize, "CInfoExchangeInt: size");
static_assert(offsetof(CInfoExchangeInt, exchangeMode) == 0x4, "CInfoExchangeInt::exchangeMode");
static_assert(offsetof(CInfoExchangeInt, exchangeFlag) == 0x8, "CInfoExchangeInt::exchangeFlag");

} /* namespace game::info */

/* Hook entry points: the constructor (0x004a8ce0) and the slot 1 size function (0x004a8d00). */
void S4R_CInfoExchangeInt_Construct(void);  /* no this: the original stores to absolute addresses and is called without an object */
uint32_t CC_THISCALL S4R_CInfoExchangeInt_GetSize(game::info::CInfoExchangeInt *self);

#endif
