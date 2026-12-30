/* game/ecosector/CEcoManager_DestroyElementArrays.cpp - the three element arrays of a CEcoManager block, destroyed through the CRT
 * iterator 0x5B0286 (msvc6::EhVectorDestructorIterator).
 *
 * The offsets are taken from ecx as the listing gives them. The only direct jumps into 0x4F75F0 are in the unwind stubs at
 * 0x5B9F21 and 0x5B9F7E; the value those stubs leave in ecx is not verified. The destructor body (0x4F76C0) reaches the same
 * arrays through this + 4 (its listing: esi = this + 4, then the same offsets), so ecx is most likely this + 4 here too
 * (open point). The SEH frame of the original has only unwind actions for the arrays built before a throw; an element
 * destructor does not throw, so they are not reproduced (see msvc6_ehvec.h). */
#include "msvc6_ehvec.h"
#include "game/ecosector/CEcoFlaggedPairList.hpp"
#include "game/ecosector/CEcoListItemList.hpp"
#include "game/ecosector/CEcoBlockQueue.hpp"
#include "game/ecosector/CEcoManager.hpp"

/* 0x4F75F0 (thiscall, no arguments; ret 0; ecx = the block plus 4): destroys 0x53 elements of each array, the 16-byte entries
 * (dtor 0x4FBFC0) first, then the 16-byte entry headers (dtor 0x4FC1B0), then the 0xA10-byte elements (dtor 0x4F6BF0, a bare ret). */
void game::ecosector::CEcoManager::DestroyElementArrays()
{
    msvc6::EhVectorDestructorIterator(candidateLists_, sizeof(candidateLists_[0]), kPlayerCount,
                                      reinterpret_cast<void (CC_THISCALL *)(void *)>(&S4R_CEcoFlaggedPairList_ClearItems));
    msvc6::EhVectorDestructorIterator(entryLists_, sizeof(entryLists_[0]), kPlayerCount,
                                      reinterpret_cast<void (CC_THISCALL *)(void *)>(&S4R_CEcoListItemList_ReleaseStorage));
    msvc6::EhVectorDestructorIterator(queues_, sizeof(queues_[0]), kPlayerCount,
                                      reinterpret_cast<void (CC_THISCALL *)(void *)>(&S4R_CEcoBlockQueue_DtorBody));
}

void CC_THISCALL S4R_CEcoManager_DestroyElementArrays(void *fieldsAfterVptr)
{
    /* the hook's ecx is the object past its vptr */
    reinterpret_cast<game::ecosector::CEcoManager *>(static_cast<void **>(fieldsAfterVptr) - 1)->DestroyElementArrays();
    S4R_NO_TAIL_JUMP();
}
