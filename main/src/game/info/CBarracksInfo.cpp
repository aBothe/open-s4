/**
 * @file CBarracksInfo.cpp
 * @brief CBarracksInfo
 * @details
 *   barracks info record (0x794230, 0x20 bytes): constructor 0x4A8F20, size 0x4A8F40 rebuilt. Its address is the data word of an event built near 0x41E361. NOT RUN.
 */

/* game/info/CBarracksInfo.cpp - the constructor and the slot 1 size function of CBarracksInfo (RTTI); the vtable and the object are in the header. */
#include "game/info/CBarracksInfo.hpp"

alignas(4) uint8_t game::info::CBarracksInfo::s_storage[game::info::CBarracksInfo::kSize];

namespace game::info {

/* 0x004a8f20 (constructor, thiscall, ret 0): clears the first data dword at +4 and stores the vtable 0x005d73f0 at +0. */
CBarracksInfo::CBarracksInfo() {
    kind = 0;  /* +0x04: mov [0x00794234], 0 */
}

void CBarracksInfo::ConstructInstance() {
    new (&Instance()) CBarracksInfo();
}

} /* namespace game::info */

