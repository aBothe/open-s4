/**
 * @file CEcoSector.cpp
 * @brief CEcoSector, CMapObject
 * @details
 *   CEcoSector (CEcoSector.hpp): the settlers of a sector, in lists per slot
 */

/* CEcoSector.cpp - CEcoSector (CEcoSector.hpp): the settlers of a sector, in lists per slot */
#include "s4.h"
#include "game/ecosector/CEcoSector.hpp"
#include "game/objects/CMapObject.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/CObjectList.hpp"

using game::simulation::CObjectList;
using game::ecosector::CEcoSector;
using game::simulation::CMapObject;
using game::simulation::MovingEntity;

static_assert(offsetof(CEcoSector, owner) == 0x12, "CEcoSector layout");
static_assert(offsetof(CEcoSector, slotHead) == 0xAA, "CEcoSector layout");

/* ------------------------------------------------------------------------ */
/* CEcoSector                                                                */
/* ------------------------------------------------------------------------ */

/* 0x49A7C0 (ret 4) */
int CEcoSector::FirstId(int slot) { return slotHead[slot]; }

/* 0x49A730 (ret 8).
   bug of the original kept: an invalid object gives a null pointer which is written through */
void CEcoSector::Push(int slot, unsigned id)
{
    game::simulation::MovingEntity *obj = (game::simulation::MovingEntity *)game::simulation::CMapObject::Valid(id);
    obj->previousSectorListId = 0;
    unsigned head = slotHead[slot];
    if (head)
        ((game::simulation::MovingEntity *)CObjectList::Instance()[head])->previousSectorListId = (uint16_t)id;
    obj->nextSectorListId = (uint16_t)head;
    slotHead[slot] = (uint16_t)id;
    obj->field14 = (int)((uint32_t)obj->field14 | 0x40u);
}

/* 0x49A7E0 (ret 4) */
void CEcoSector::Remove(unsigned id)
{
    game::simulation::MovingEntity *obj = (game::simulation::MovingEntity *)CObjectList::Instance()[id];
    uint16_t prev = obj->previousSectorListId, next = obj->nextSectorListId;
    if (prev)
        ((game::simulation::MovingEntity *)CObjectList::Instance()[prev])->nextSectorListId = next;
    else
        slotHead[obj->word0C] = next;
    if (next)
        ((game::simulation::MovingEntity *)CObjectList::Instance()[next])->previousSectorListId = prev;
    obj->nextSectorListId = 0;
    obj->previousSectorListId = 0;
    obj->field14 = (int)((uint32_t)obj->field14 & ~0x40u);
}

/* 0x49DA10 (ret 8): the stock word of the kind gets the amount; a sum below zero is stored as 0 (the sign of the 32-bit sum).
   Only the kinds 1 to 0x2A count here: kind 0 and the kinds from 0x2B on are left alone (the original's test is "kind > 0 and
   kind < 0x2B"); the word is not checked for the upper limit (0xFFFF). */
void CEcoSector::AddStock(int kind, int amount)
{
    if (kind > 0 && kind < 0x2B) {
        int sum = (int)stock[kind] + amount;
        stock[kind] = (uint16_t)(sum < 0 ? 0 : sum);
    }
}

/* 0x49A900 (thiscall, one argument: the index, ret 4): Word24. The word of the index in the table at +0x24, zero-extended. */
uint32_t CEcoSector::Word24(int index)
{
    const uint16_t *words = reinterpret_cast<const uint16_t *>(reinterpret_cast<const uint8_t *>(this) + 0x24);
    return words[index];
}

uint32_t CC_THISCALL S4R_CEcoSector_Word24(CEcoSector *self, int index)
{
    return self->Word24(index);
}

/* 0x49A910 (thiscall, two arguments: the index and the amount; ret 8): the word of the index in the table at +0x24 gets the
   amount. A sum below zero is stored as 0 (the sign of the 32-bit sum), a sum above 0xFFFF as 0xFFFF (the original's signed
   compare with 0xFFFF). The table has no named field yet; the constructor zero-fills it (CEcoSector_Ctor.cpp, a024). */
void CEcoSector::AddToWord24(int index, int amount)
{
    uint16_t *words = reinterpret_cast<uint16_t *>(reinterpret_cast<uint8_t *>(this) + 0x24);
    int sum = (int)words[index] + amount;
    if (sum < 0)
        sum = 0;
    else if (sum > 0xFFFF)
        sum = 0xFFFF;
    words[index] = (uint16_t)sum;
}

/* 0x497D90 (ret 0): the class word of CEcoSector, the value that start-up stores in the global 0x64FFF8 */
#define g_ecoSectorClassWord GAME_VAR(uint32_t, 0x0064FFF8)
uint32_t CEcoSector::ClassWord() { return g_ecoSectorClassWord; }

/* 0x49E210 (thiscall, no arguments; ret 0): ReleaseV198Entries. Each 16-byte record of v198 frees its pointer at +4 (the free is
   called even for zero) and its words +4, +8 and +0xC are zeroed; then the array (begin) is freed and the three words of v198
   are zeroed. The free is the CRT's (0x5AFEF6). */
void CEcoSector::ReleaseV198Entries()
{
    typedef void (CC_CDECL *FreeFn)(void *);
    const FreeFn freeBlock = reinterpret_cast<FreeFn>(0x005AFEF6);
    uint8_t *record = reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(v198.begin));
    uint8_t *recordsEnd = reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(v198.end));
    for (; record != recordsEnd; record += 0x10) {
        uint32_t *words = reinterpret_cast<uint32_t *>(record);
        freeBlock(reinterpret_cast<void *>(static_cast<uintptr_t>(words[1])));
        words[1] = 0;
        words[2] = 0;
        words[3] = 0;
    }
    freeBlock(reinterpret_cast<void *>(static_cast<uintptr_t>(v198.begin)));
    v198.begin = 0;
    v198.end = 0;
    v198.capacity = 0;
}

void CC_THISCALL S4R_CEcoSector_ReleaseV198Entries(game::ecosector::CEcoSector *self)
{
    self->ReleaseV198Entries();
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

int CC_THISCALL S4R_CEcoSector_FirstId(CEcoSector *self, int slot) { return self->FirstId(slot); }
uint32_t CC_THISCALL S4R_CEcoSector_ClassWord(CEcoSector *self) { return self->ClassWord(); }
void CC_THISCALL S4R_CEcoSector_Push(CEcoSector *self, int slot, unsigned id) { self->Push(slot, id); }
void CC_THISCALL S4R_CEcoSector_Remove(CEcoSector *self, unsigned id) { self->Remove(id); }
void CC_THISCALL S4R_CEcoSector_AddStock(CEcoSector *self, int kind, int amount) { self->AddStock(kind, amount); }
void CC_THISCALL S4R_CEcoSector_AddToWord24(CEcoSector *self, int index, int amount)
{
    self->AddToWord24(index, amount);
    S4R_NO_TAIL_JUMP();
}

