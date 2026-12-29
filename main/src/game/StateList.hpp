/* game/StateList.hpp - the list of game states of CGameStateHandler (std::list<GameState>, the global g_stateList at
 * 0x7B93C8). The class name is a guess (the object has no RTTI of its own): it is the VC6 list, an allocator byte, the
 * end sentinel (the head node, g_stateListHead) and the size (g_stateCount). The nodes are StateNode (CGameStateHandler.hpp). */
#ifndef S4R_STATELIST_HPP
#define S4R_STATELIST_HPP

#include "msvc6.h"
#include "msvc6_list.h"
#include "game/CGameStateHandler.hpp"

namespace game {
/* the list object is msvc6::List<GameState> (allocator +0, head +4 = g_stateListHead, size +8 = g_stateCount) */
class StateList : public msvc6::List<GameState> {
public:
    /* the list object at 0x7B93C8 */
    static StateList &Instance() { alignas(4) static uint8_t storage[0x0C]{}; return *reinterpret_cast<StateList *>(storage); }
    /* its end sentinel (the head field of the list, 0x7B93CC) */
    static StateNode *&Head() { return *reinterpret_cast<StateNode **>(reinterpret_cast<uint8_t *>(&Instance()) + 4); }
    /* the size of the list (+8 of the list object, 0x7B93D0) */
    static int &Count() { return *reinterpret_cast<int *>(reinterpret_cast<uint8_t *>(&Instance()) + 8); }
    /* the guard byte of the once-only Clear (bit 0x01, 0x7B8ECC) */
    static uint8_t &ClearGuard() { static uint8_t value{}; return value; } /* 0x7B8ECC */
    /* std::list::erase(first, last): unlinks and frees the nodes from first up to last; returns last (0x4ed850) */
    StateNode *Erase(StateNode *first, StateNode *last);
    /* std::list::insert(where, value): a new node with the value before where; returns the node (0x4be800) */
    StateNode *Insert(StateNode *where, const GameState *value);
    /* std::list::push_back(value) (0x4bf960): the insert before the end sentinel */
    void PushBack(const GameState *value);
    /* 0x4EAAE0 (cdecl, no argument; plain ret): the once-only clear of the list (guard bit 0x01 of the byte 0x7B8ECC): erases
     * every node, frees the sentinel at 0x7B93CC and zeroes the sentinel pointer and the size */
    static void CC_CDECL Clear();
    /* 0x4EAAA0 (cdecl, no argument; plain ret): the static initializer: the allocator byte (set to 0, see StateList.cpp), then
     * InitEmpty (a self-pointing sentinel, size 0) */
    static void CC_CDECL Initialize();
};
}

static_assert(sizeof(game::StateList) == sizeof(msvc6::List<GameState>), "StateList adds no fields");
static_assert(sizeof(game::StateList) == 0x0C, "StateList");
static_assert(sizeof(StateNode) == 0x10, "StateNode");

/* hook entry points (original addresses in the comments); the thiscall ones take the list in ECX */
namespace game {
StateNode **CC_THISCALL S4R_StateList_Erase(game::StateList *self, StateNode **out, StateNode *first, StateNode *last); /* 0x4ed850 */
StateNode **CC_THISCALL S4R_StateList_Insert(game::StateList *self, StateNode **out, StateNode *where, const GameState *value); /* 0x4be800 */
void CC_THISCALL S4R_StateList_PushBack(game::StateList *self, const GameState *value);                                 /* 0x4bf960 */
void CC_CDECL    S4R_GameState_Copy(GameState *dst, const GameState *src);                                       /* 0x4c0230 */
/* 0x4EAAA0 (cdecl, no arguments; ret 0): the static initializer of the list (StateList::Initialize) */
void CC_CDECL S4R_StateList_Initialize();
/* the node factory of the list (stdcall, ret 8; ECX is not read): next and prev, a null one stands for the node itself */
StateNode *CC_STDCALL S4R_StateNode_New(StateNode *next, StateNode *prev);                                      /* 0x4c0200 */
}

#endif
