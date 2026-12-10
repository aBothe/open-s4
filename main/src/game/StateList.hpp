/* game/StateList.hpp - the list of game states of CGameStateHandler (std::list<GameState>, the global g_stateList at
 * 0x7B93C8). The class name is a guess (the object has no RTTI of its own): it is the VC6 list, an allocator byte, the
 * end sentinel (the head node, g_stateListHead) and the size (g_stateCount). The nodes are StateNode (CGameStateHandler.hpp). */
#ifndef S4R_STATELIST_HPP
#define S4R_STATELIST_HPP

#include "msvc6.h"
#include "game/CGameStateHandler.hpp"

namespace game {
class StateList {
public:
    uint8_t    allocator;  /* +0x00: the VC6 allocator (an empty class: one byte) */
    StateNode *head;       /* +0x04: the end sentinel of the list (g_stateListHead) */
    int        size;       /* +0x08: the number of states (g_stateCount) */

    /* std::list::erase(first, last): unlinks and frees the nodes from first up to last; returns last (0x4ed850) */
    StateNode *Erase(StateNode *first, StateNode *last);
    /* std::list::insert(where, value): a new node with the value before where; returns the node (0x4be800) */
    StateNode *Insert(StateNode *where, const GameState *value);
    /* std::list::push_back(value) (0x4bf960): the insert before the end sentinel */
    void PushBack(const GameState *value);
};
}

static_assert(__builtin_offsetof(game::StateList, head) == 0x04, "StateList::head");
static_assert(__builtin_offsetof(game::StateList, size) == 0x08, "StateList::size");
static_assert(sizeof(game::StateList) == 0x0C, "StateList");
static_assert(sizeof(StateNode) == 0x10, "StateNode");

/* hook entry points (original addresses in the comments); the thiscall ones take the list in ECX */
namespace game {
StateNode **CC_THISCALL S4R_StateList_Erase(game::StateList *self, StateNode **out, StateNode *first, StateNode *last); /* 0x4ed850 */
StateNode **CC_THISCALL S4R_StateList_Insert(game::StateList *self, StateNode **out, StateNode *where, const GameState *value); /* 0x4be800 */
void CC_THISCALL S4R_StateList_PushBack(game::StateList *self, const GameState *value);                                 /* 0x4bf960 */
void CC_CDECL    S4R_GameState_Copy(GameState *dst, const GameState *src);                                       /* 0x4c0230 */
}

#endif
