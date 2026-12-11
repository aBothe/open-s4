/* game/info/CInfoRecord.cpp - the shared Reset of the info records (0x4A95A0, virtual slot 0 of the record classes) */
#include "s4.h"
#include "game/info/CInfoRecord.hpp"

namespace game::info {

/* 0x4A95A0: push esi; mov esi, ecx; size = [esi]->slot1(); if size > 4, zero size - 4 bytes from esi + 4 (rep stosd, then the
   remaining bytes) ; pop esi; ret. The same bytes are cleared as with memset. */
void CInfoRecord::Reset() {
    uint32_t size = ((uint32_t (CC_THISCALL *)(void *))VFUNC(this, 1))(this);
    if (size > 4) {
        memset(reinterpret_cast<char *>(this) + 4, 0, size - 4);
    }
}

/* Slot 1 of the record's vtable: the size of the record, called through the vtable. */
uint32_t CInfoRecord::Size() {
    return ((uint32_t (CC_THISCALL *)(void *))VFUNC(this, 1))(this);
}

} /* namespace game::info */

void CC_THISCALL S4R_CInfoRecord_Reset(game::info::CInfoRecord *self) { self->Reset(); }
