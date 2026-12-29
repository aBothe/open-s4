/**
 * @file CTransportpriorityInfo.cpp
 * @brief CTransportpriorityInfo (namespace game::info; info record at 0x007944C8, vtable 0x005D7480, size 0x88)
 * @details
 *   `src/game/info/CTransportpriorityInfo.cpp` (with `CTransportpriorityInfo.hpp`)
 *   the constructor 0x004A9220 (`Construct`, hooked) and the slot-1 size function 0x004A9240 (`GetSize`, hooked); the readers (CEcoSectorManager::ChangeTransportPriorityAndNotify, CInputProcessor::RegisterTransportPriorityInfo) are rebuilt.
 */

/* game/info/CTransportpriorityInfo.cpp - the constructor and the slot-1 size function of the info record CTransportpriorityInfo (vtable 0x005D7480,
   object 0x007944C8). Both are rebuilt from the original code: the constructor 0x004A9220, the size function
   0x004A9240. */
#include "game/info/CTransportpriorityInfo.hpp"

game::info::CTransportpriorityInfo game::info::CTransportpriorityInfo::s_instance;

namespace game::info {

/* 0x004A9220 (no arguments; ret): the constructor. Original order: vtable store, then +0x04 dword, +0x08 byte and +0x0C dword cleared (no +0x09..+0x0B writes). */
void CTransportpriorityInfo::Construct() {
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVTable));
    firstDword = 0;
    valid = 0;
    count = 0;
}

} /* namespace game::info */

/* 0x004A9240 (virtual slot 1 of CTransportpriorityInfo, thiscall with no arguments; ret): the record size, 0x88. The object
   (ECX) is not used. */
uint32_t CC_THISCALL S4R_CTransportpriorityInfo_GetSize(game::info::CTransportpriorityInfo *self) {
    (void)self;
    return game::info::CTransportpriorityInfo::kSize;
}

/* Hook entry of the constructor 0x004A9220: the CRT's static initializer calls it without arguments. */
void CC_CDECL S4R_CTransportpriorityInfo_Construct() {
    game::info::CTransportpriorityInfo::Instance().Construct();
}
