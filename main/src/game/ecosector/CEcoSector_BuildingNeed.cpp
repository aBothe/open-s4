/* game/ecosector/CEcoSector_BuildingNeed.cpp - CEcoSector::CleanUpBuildingNeed (0x49C8A0, thiscall, one stack argument:
 * the building id; ret 4). The sector's 43 records (0x30 bytes each, from the vector at +0x18C) are visited in order. In each
 * record the scan walks the deque from its begin to its end iterator; the first element equal to the id is erased and the scan
 * of that record ends. The erase is the one element [first, first + 1), done by msvc6::DequeRecord::Erase, which keeps the
 * order of the other elements. The original's inline block arithmetic and copies do the same erase: the elements that remain
 * and their order are the same, only the block placement can differ.
 * The original logs "CleanUpBuildingNeed  erase building %u" (cdecl: the format, then the id; 0x4F69B0) before each erase.
 */
#include "s4.h"
#include "game/ecosector/CEcoSector.hpp"
#include "msvc6_deque.h"

/* 0x49C8A0 (thiscall, one stack argument; ret 4) */
void game::ecosector::CEcoSector::CleanUpBuildingNeed(uint32_t id)
{
    unsigned char *base = reinterpret_cast<unsigned char *>(this);
    unsigned char *records = *reinterpret_cast<unsigned char **>(base + 0x18C);
    for (int i = 0; i < 43; i++) {
        msvc6::DequeRecord<uint16_t> *rec = reinterpret_cast<msvc6::DequeRecord<uint16_t> *>(records + i * 0x30);
        msvc6::DequeIterator<uint16_t> it = rec->begin;
        const msvc6::DequeIterator<uint16_t> end = rec->end;
        while (it.cur != end.cur) {
            if (static_cast<uint32_t>(*it.cur) == id) {
                ((void(CC_CDECL *)(const char *, uint32_t))0x004F69B0u)("CleanUpBuildingNeed  erase building %u", id);
                msvc6::DequeIterator<uint16_t> last = it;
                last.Increment();
                msvc6::DequeIterator<uint16_t> result;
                rec->Erase(&result, it, last);
                break;
            }
            it.Increment();
        }
    }
}

/* the hook entry of 0x49C8A0 (the thunk of dllmain.cpp's kHooks) */
void CC_THISCALL S4R_CEcoSector_CleanUpBuildingNeed49C8A0(game::ecosector::CEcoSector *self, uint32_t id)
{
    self->CleanUpBuildingNeed(id);
    /* not a tail call: a jump at the end would hide this function's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}
