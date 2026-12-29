/**
 * @file CInfoExchangeEx.cpp
 * @brief CInfoExchangeEx
 * @details
 *   exchange info record, extended (0x7940D8, 8 bytes): constructor 0x4A8CA0, size 0x4A8CC0 rebuilt. No code reads the object (only its constructor refers to it). NOT RUN.
 */

/* game/info/CInfoExchangeEx.cpp - the constructor and the slot 1 size function of CInfoExchangeEx (RTTI); the vtable and the object are in the header. */
#include "game/info/CInfoExchangeEx.hpp"

game::info::CInfoExchangeEx game::info::CInfoExchangeEx::s_instance;

namespace game::info {

/* 0x004a8ca0 (constructor, thiscall, ret 0): clears the first data dword at +4 and stores the vtable 0x005d7378 at +0. */
void CInfoExchangeEx::Construct() {
    kind = 0;  /* +0x04: mov [0x007940dc], 0 */
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVtable));
}

} /* namespace game::info */

/* 0x004a8cc0 (virtual slot 1 of CInfoExchangeEx, thiscall, ret 0): mov eax, 0x8; ret. */
uint32_t CC_THISCALL S4R_CInfoExchangeEx_GetSize(game::info::CInfoExchangeEx *self) {
    (void)self;
    return game::info::CInfoExchangeEx::kSize;
}

void S4R_CInfoExchangeEx_Construct(void) { game::info::CInfoExchangeEx::Instance().Construct(); }
