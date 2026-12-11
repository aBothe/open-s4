/* game/CEcoSector.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CECOSECTOR_HPP
#define S4R_CECOSECTOR_HPP

#include "msvc6.h"
#include "msvc6_stream.h"

/* CEcoSector.cpp */

/* CEcoSector (RTTI, vtable 0x5D6BBC): one eco sector; the objects by id are at 0x7798A4. Only the
   members the rebuilt code uses are named. Settlers that belong to a sector hang in a doubly linked
   list per slot (slotHead[n] = first id), linked through the objects' +0x28 (previous id) and +0x2A (next id);
   the object's +0xC is its slot and bit 0x40 of its +0x14 marks it as listed. */
namespace game::ecosector {
class CEcoSector {
public:
    uint32_t ClassWord();                /* 0x497d90 (ret 0): the class word of the registration (global 0x64fff8) */
    int  FirstId(int slot);              /* 0x49a7c0 */
    void Push(int slot, unsigned id);    /* 0x49a730: put object id at the front of the slot */
    void Remove(unsigned id);            /* 0x49a7e0: unlink object id from its slot */
    void AddStock(int kind, int amount); /* 0x49da10 (ret 8): the stock word of the kind (1 to 0x2A) plus the amount, not below 0 */

    char     pad0[0x12];
    uint8_t  owner;                      /* +0x12: the player */
    char     pad13[0xAA - 0x13];
    uint16_t slotHead[1];                /* +0xAA: first id per slot (more than the slots 0 and 1 exist) */
    char     padAC[0x2AC - 0xAC];
    uint16_t stock[0x2B];                /* +0x2AC: the stock word per pile kind (index 0 is never used by AddStock) */
};
static_assert(offsetof(CEcoSector, stock) == 0x2AC, "CEcoSector::stock");
}

uint32_t CC_THISCALL S4R_CEcoSector_ClassWord(game::ecosector::CEcoSector *self);
int  CC_THISCALL S4R_CEcoSector_FirstId(game::ecosector::CEcoSector *self, int slot);
void CC_THISCALL S4R_CEcoSector_Push(game::ecosector::CEcoSector *self, int slot, unsigned id);
void CC_THISCALL S4R_CEcoSector_Remove(game::ecosector::CEcoSector *self, unsigned id);
void CC_THISCALL S4R_CEcoSector_AddStock(game::ecosector::CEcoSector *self, int kind, int amount);
void CC_THISCALL S4R_CEcoSector_Save(game::ecosector::CEcoSector *self, msvc6::OStream *stream);    /* 0x499C30 (CEcoSector_Save.cpp) */
#endif
