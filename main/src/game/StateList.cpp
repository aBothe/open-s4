/**
 * @file StateList.cpp
 * @brief StateList (guess: the VC6 list of game states, global g_stateList)
 * @details
 *   `src/game/StateList.cpp` / `.hpp`
 *   the state list of CGameStateHandler: Erase (0x4ED850), Insert (0x4BE800), PushBack (0x4BF960, the same linking as Insert) and the copy of a GameState (0x4C0230). Init, PushState and the main menu's pushes use them. Checked: the build and checkrets only; the state changes of a run are not yet tested.
 */

/*
 * StateList.cpp - the state list of CGameStateHandler (game/StateList.hpp): Erase (0x4ed850), Insert (0x4be800),
 * PushBack (0x4bf960) and the copy of a GameState (0x4c0230). Written from the assembly: the nodes are linked as
 * VC6's std::list does it, with the sentinel head; the null checks of the original (its head node and the
 * allocated node) are kept.
 */
#include "s4.h"
#include "util/GameHeap.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/StateList.hpp"
#include "game/GameState.hpp"

namespace game {

/* 0x4ed850 - std::list::erase(first, last): unlink and free every node from first up to last. The size is
 * decremented per node. Returns last (the original stores it through the out pointer). */
StateNode *StateList::Erase(StateNode *first, StateNode *last)
{
    while (first != last) {
        StateNode *next = first->next;
        first->prev->next = first->next; /* unlink */
        first->next->prev = first->prev;
        util::Free(first);
        size--;
        first = next;
    }
    return last;
}

/* 0x4be800 - std::list::insert(where, value): a node holding value is linked before where; the size grows by one.
 * The node comes from game_new (0x10 bytes: next, prev, the GameState). */
StateNode *StateList::Insert(StateNode *where, const GameState *value)
{
    StateNode *prev = where->prev;
    StateNode *node = util::Alloc<StateNode>();
    node->next = where ? where : node;
    node->prev = prev ? prev : node;
    where->prev = node;
    node->prev->next = node;
    S4R_GameState_Copy(&node->value, value);
    size++;
    return node;
}

static_assert(sizeof(msvc6::ListNode<GameState>) == 0x10, "the list sentinel is 0x10 bytes (the original's push 0x10)");

/* 0x4EAAA0 (cdecl, no arguments; ret 0): the static initializer of the list at 0x7B93C8: the allocator byte (+0), then the sentinel
 * node, which points to itself, and size 0. The byte stored at +0 is read in the original from the stack (the top byte of the ecx that
 * the function pushes), so its value is not defined; the port stores 0. */
void CC_CDECL StateList::Initialize()
{
    StateList &list = Instance();
    list.alloc = 0;
    list.InitEmpty();
}

/* 0x4EAAA0 (cdecl, no arguments; ret 0): the thunk keeps the original convention */
void CC_CDECL S4R_StateList_Initialize()
{
    StateList::Initialize();
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x4EAAE0 - the once-only clear of the list (guard bit 0x01 of the byte 0x7B8ECC): Erase from the first node up to the
 * end sentinel, then the sentinel is freed and the list is empty (head and size zero). */
void CC_CDECL StateList::Clear()
{
    uint8_t &guard = GAME_VAR(uint8_t, 0x007B8ECC);
    if ((guard & 1u) != 0)
        return;
    guard = static_cast<uint8_t>(guard | 1u);
    StateList &list = Instance();
    list.Erase(list.head->next, list.head);
    util::Free(list.head);
    list.head = nullptr;
    list.size = 0;
}

/* 0x4bf960 - std::list::push_back(value): the same linking as Insert before the end sentinel (the original
 * repeats the code of Insert; the result is the same node and the same size) */
void StateList::PushBack(const GameState *value)
{
    Insert(head, value);
}

}

/* hook entry points: the out pointer comes back in EAX, as the original returns it */
namespace game {

StateNode **CC_THISCALL S4R_StateList_Erase(StateList *self, StateNode **out, StateNode *first, StateNode *last)
{
    *out = self->Erase(first, last);
    return out;
}

StateNode **CC_THISCALL S4R_StateList_Insert(StateList *self, StateNode **out, StateNode *where, const GameState *value)
{
    *out = self->Insert(where, value);
    return out;
}

void CC_THISCALL S4R_StateList_PushBack(StateList *self, const GameState *value)
{
    self->PushBack(value);
}

/* 0x4c0230 - copies one GameState (two dwords) when the destination is not NULL */
void CC_CDECL S4R_GameState_Copy(GameState *dst, const GameState *src)
{
    if (dst)
        *dst = *src;
}

/* 0x4c0200 - the node of the list: a 0x10 block from game_new, next and prev from the two stack arguments (ECX is not
 * read; stdcall, ret 8; returns the node in EAX). A null argument stands for the node itself. The value is left as the
 * allocation gave it: the caller copies it. */
StateNode *CC_STDCALL S4R_StateNode_New(StateNode *next, StateNode *prev)
{
    StateNode *node = util::Alloc<StateNode>();
    node->next = next ? next : node;
    node->prev = prev ? prev : node;
    return node;
}

}
