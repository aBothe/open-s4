/* game/info/CInfoExchangeEx.hpp - the info record CInfoExchangeEx (RTTI), a fixed-address object of S4_Main.exe at 0x007940d8.
   Vtable 0x005d7378 (the game's: slot 0 Reset 0x4A95A0, slot 1 GetSize 0x004a8cc0), constructor 0x004a8ca0.
   Exchange info record (extended, 8 bytes). Only its constructor and the vtable reference the address; no other code reads it. */
#ifndef S4R_CINFOEXCHANGEEX_HPP
#define S4R_CINFOEXCHANGEEX_HPP

#include "msvc6.h"
#include "game/info/CInfoRecord.hpp"

namespace game::info {

class CInfoExchangeEx : public CInfoRecord {
public:
    /* The object at 0x007940d8 (a global of the original; the accessor is the only place of its address). */
    static CInfoExchangeEx &Instance() { return s_instance; }
    static CInfoExchangeEx s_instance; /* 0x7940D8 in the exe; a variable of the rebuild now (engine/MovedGlobals.cpp) */
    /* The RTTI vtable of the class (game data, not written here): slot 0 is Reset, slot 1 GetSize. */
    static inline const uint32_t kVtable = 0x005d7378u;
    /* The size of the record: slot 1 returns it (0x004a8cc0: mov eax, 0x8). */
    static constexpr uint32_t kSize = 0x8;

    /* The constructor (0x004a8ca0): clears the first data dword and stores the vtable at +0. */
    void Construct();

    uint32_t kind;  /* +0x4: cleared by the constructor; named kind as in the sibling records, no writer of a kind was found */
};

static_assert(sizeof(CInfoExchangeEx) == CInfoExchangeEx::kSize, "CInfoExchangeEx: size");
static_assert(offsetof(CInfoExchangeEx, kind) == 0x4, "CInfoExchangeEx::kind");

} /* namespace game::info */

/* Hook entry points: the constructor (0x004a8ca0) and the slot 1 size function (0x004a8cc0). */
void S4R_CInfoExchangeEx_Construct(void);  /* no this: the original stores to absolute addresses and is called without an object */
uint32_t CC_THISCALL S4R_CInfoExchangeEx_GetSize(game::info::CInfoExchangeEx *self);

#endif
