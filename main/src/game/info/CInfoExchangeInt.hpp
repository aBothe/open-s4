/* game/info/CInfoExchangeInt.hpp - the info record CInfoExchangeInt (RTTI), a fixed-address object of S4_Main.exe at 0x007940e0.
   Vtable 0x005d7384 (the game's: slot 0 Reset 0x4A95A0, slot 1 GetSize 0x004a8d00), constructor 0x004a8ce0.
   Exchange info record (internal). S4R_CInfoExchangeInt_Event41F960 (0x41F960) writes it: +4 gets 10, and +8 gets 0 or 1 depending on the event's kind and the owner's flag (the event handler is not identified). */
#ifndef S4R_CINFOEXCHANGEINT_HPP
#define S4R_CINFOEXCHANGEINT_HPP

#include "msvc6.h"
#include "game/info/CInfoExchange.hpp"

namespace game::info {

class CInfoExchangeInt final : public CInfoExchange {
public:
    /* The object at 0x007940e0 (a global of the original; the accessor is the only place of its address). */
    static CInfoExchangeInt &Instance() { return *reinterpret_cast<CInfoExchangeInt *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();
    /* The size of the record: slot 1 returns it (0x004a8d00: mov eax, 0xc). */
    static constexpr uint32_t kSize = 0xc;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 16;
    /* the DLL storage of the object (0x7940E0 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The constructor (0x004a8ce0): clears the first data dword and stores the vtable at +0. */
    CInfoExchangeInt();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }

    uint32_t exchangeMode;  /* +0x4: set to 10 by S4R_CInfoExchangeInt_Event41F960 (0x41F960) before its checks */
    uint32_t exchangeFlag;  /* +0x8: set to 1 by S4R_CInfoExchangeInt_Event41F960 (0x41F960) when the exchange is blocked (width as in the decompile) */
};

static_assert(sizeof(CInfoExchangeInt) == CInfoExchangeInt::kSize, "CInfoExchangeInt: size");
static_assert(offsetof(CInfoExchangeInt, exchangeMode) == 0x4, "CInfoExchangeInt::exchangeMode");
static_assert(offsetof(CInfoExchangeInt, exchangeFlag) == 0x8, "CInfoExchangeInt::exchangeFlag");

} /* namespace game::info */


/* 0x41F960 (thiscall, the object as ECX, no arguments; returns eax): the event handler of the first selected object. The sub-object at +0x58
   answers virtual slot 10; when it is false, the result is that value. Else the internal exchange record (0x7940E0) gets +4 = 10 and +8 = 0 or 1
   (from 0x428250 for the object kinds 0x2E..0x33 with flag 0x2000000 and the sub-object byte +0x1D), and event 0x25A goes to the engine with the
   record as lParam. The return value is the last eax of the original (the type, the sub-object or the 0x428250 result) when there is no engine.
   SEH frame not reproduced. */
uint32_t CC_THISCALL S4R_CInfoExchangeInt_Event41F960(void *self);

#endif
