/**
 * @file CInfoExchangeInt.cpp
 * @brief CInfoExchangeInt
 * @details
 *   exchange info record, internal (0x7940E0, 0xC bytes): constructor 0x4A8CE0, size 0x4A8D00 rebuilt. Written by the event handler 0x41F960 (not rebuilt): +4 = 10, +8 = 0 or 1. NOT RUN.
 */

/* game/info/CInfoExchangeInt.cpp - the constructor and the slot 1 size function of CInfoExchangeInt (RTTI); the vtable and the object are in the header. */
#include "game/info/CInfoExchangeInt.hpp"

namespace game::info {

/* 0x004a8ce0 (constructor, thiscall, ret 0): clears the first data dword at +4 and stores the vtable 0x005d7384 at +0. */
void CInfoExchangeInt::Construct() {
    exchangeMode = 0;  /* +0x04: mov [0x007940e4], 0 */
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVtable));
}

} /* namespace game::info */

/* 0x004a8d00 (virtual slot 1 of CInfoExchangeInt, thiscall, ret 0): mov eax, 0xc; ret. */
uint32_t CC_THISCALL S4R_CInfoExchangeInt_GetSize(game::info::CInfoExchangeInt *self) {
    (void)self;
    return game::info::CInfoExchangeInt::kSize;
}

void S4R_CInfoExchangeInt_Construct(void) { game::info::CInfoExchangeInt::Instance().Construct(); }
