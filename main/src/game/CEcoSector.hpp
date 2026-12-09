/* game/CEcoSector.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CECOSECTOR_HPP
#define S4R_CECOSECTOR_HPP

#include "msvc6.h"

/* CEcoSector.cpp */

/* CEcoSector (RTTI, vtable 0x5D6BBC): one eco sector; the objects by id are at 0x7798A4. Only the
   members the rebuilt code uses are named. Settlers that belong to a sector hang in a doubly linked
   list per slot (slotHead[n] = first id), linked through the objects' +0x28 (previous id) and +0x2A (next id);
   the object's +0xC is its slot and bit 0x40 of its +0x14 marks it as listed. */
namespace game {
class CEcoSector {
public:
    int  FirstId(int slot);              /* 0x49a7c0 */
    void Push(int slot, unsigned id);    /* 0x49a730: put object id at the front of the slot */
    void Remove(unsigned id);            /* 0x49a7e0: unlink object id from its slot */

    char     pad0[0x12];
    uint8_t  owner;                      /* +0x12: the player */
    char     pad13[0xAA - 0x13];
    uint16_t slotHead[1];                /* +0xAA: first id per slot (more than the slots 0 and 1 exist) */
};
}

int  CC_THISCALL S4R_CEcoSector_FirstId(CEcoSector *self, int slot);
void CC_THISCALL S4R_CEcoSector_Push(CEcoSector *self, int slot, unsigned id);
void CC_THISCALL S4R_CEcoSector_Remove(CEcoSector *self, unsigned id);
void CC_THISCALL S4R_CEcoSector_Save(CEcoSector *self, void *stream);    /* 0x499C30 (CEcoSector_Save.cpp) */
#endif
