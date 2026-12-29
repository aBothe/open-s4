/* game/info/CInfoExchangeEx.hpp - the info record CInfoExchangeEx (RTTI), a fixed-address object of S4_Main.exe at 0x007940d8.
   Vtable 0x005d7378 (the game's: slot 0 Reset 0x4A95A0, slot 1 GetSize 0x004a8cc0), constructor 0x004a8ca0.
   Exchange info record (extended, 8 bytes). Only its constructor and the vtable reference the address; no other code reads it. */
#ifndef S4R_CINFOEXCHANGEEX_HPP
#define S4R_CINFOEXCHANGEEX_HPP

#include <stdint.h>
#include <stddef.h>
#include "game/info/CInfoExchange.hpp"

namespace game::info {

class CInfoExchangeEx final : public CInfoExchange {
public:
    /* The object at 0x007940d8 (a global of the original; the accessor is the only place of its address). */
    static CInfoExchangeEx &Instance() { return *reinterpret_cast<CInfoExchangeEx *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();
    /* The size of the record: slot 1 returns it (0x004a8cc0: mov eax, 0x8). */
    static constexpr uint32_t kSize = 0x8;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 15;
    /* the DLL storage of the object (0x7940D8 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The constructor (0x004a8ca0): clears the first data dword and stores the vtable at +0. */
    CInfoExchangeEx();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }

    uint32_t kind;  /* +0x4: cleared by the constructor; named kind as in the sibling records, no writer of a kind was found */
};

static_assert(sizeof(CInfoExchangeEx) == CInfoExchangeEx::kSize, "CInfoExchangeEx: size");
static_assert(offsetof(CInfoExchangeEx, kind) == 0x4, "CInfoExchangeEx::kind");

} /* namespace game::info */


#endif
