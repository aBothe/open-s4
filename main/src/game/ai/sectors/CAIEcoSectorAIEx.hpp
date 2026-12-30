/* game/ai/CAIEcoSectorAIEx.hpp - CAIEcoSectorAIEx (the original vtable was 0x5F6108; the RTTI name "CAIEcoSectorAIEx" is in the exe): the AI
   of one eco sector of a player. It holds an eco sector id (+4), the sector's serial (+8, SerialMatches compares it with the
   sector's serial), the AI tick (+0xC), the item queue (+0x10, a CAIEventQueue) and two owned objects: +0x28 (released
   with flag 1 by the body) and +0x2C (run by Execute and released by the body). Its pool at 0x7D2938 keeps free slots in a list
   (the slot's +8 is the next one). The child records of CAINormalSectorAI are objects of this class.
   A real C++ class, final. Its two virtual slots are stdcall with the object on the stack (ret 4), as the original's are:
   slot 0 is DeletingDtor (it runs DtorBody and returns the object's slot to the pool; not a C++ destructor), slot 1 is Execute.
   Construct (0x507AC0) and Create (0x507D00) build the object in its pool slot. The field names are guesses from the code.
   Known bug of the original kept: the last node's object (index 511) has its ownedB dword 4 bytes past the 512 nodes, at
   0x7D8938; the pool array has those 4 bytes here too, but the bytes after them are not the original's.
   The class has no base. Namespace game::ai::sectors. */
#ifndef S4R_CAIECOSECTORAIEX_HPP
#define S4R_CAIECOSECTORAIEX_HPP

#include "msvc6.h"
#include "game/ai/CAIEventQueue.hpp"

namespace engine::economyai {
class EcoSectorAiObject;
}

namespace game::ai::sectors {
class CAINormalSectorAI;

class CAIEcoSectorAIEx final {
public:
    /* the virtual slots, in the original's slot order (stdcall with the object as the first argument; ret 4) */
    /* 0x507DA0 (slot 0): the deleting destructor. Runs DtorBody, then puts the object's slot back on the free list. */
    virtual void CC_STDCALL DeletingDtor();
    /* 0x507C60 (slot 1): Execute. Does nothing without the object at +0x2C or when the sector does not belong to the player. */
    virtual void CC_STDCALL Execute();

    /* 0x507AC0 (thiscall, two stack arguments: the parent sector and the sector id; ret 8; returns this): Construct, the setup of an
     * object in its pool slot (the object is constructed by Create first, so its queue and vptr are already set).
     * The sector id goes to +4 and SectorSerial (0x5097C0) to +8. When the table entry 0x7798A4[id] is not null, its
     * SetByte384(0) runs. The AI tick (the dword at 0x7D8950) goes to +0xC. ownedA (+0x28) = CEcoManager::Create(id, parent, &queue)
     * (thiscall with the tick as ecx, which the callee does not read; ret 0xC). ownedB (+0x2C) = IAIEcoSectorAI::CreateEcoSectorAI
     * (IAT 0x5C1084, stdcall, one argument: ownedA). Then slot 4 of ownedB's vtable runs stdcall with (ownedB, the dword at 0x7D8940).
     * The original's exception frame is not reproduced: it only cleans up a failed construction. */
    CAIEcoSectorAIEx *Construct(CAINormalSectorAI *parent, uint32_t sectorId);
    /* 0x507D00 (cdecl, two arguments: the parent sector and the sector id; ret 0): takes the head of the free list at 0x7D2938 (a
     * signed index; the node is 48 bytes; its +8 is the next index), gives the next index's +4 the value -1, and constructs the object
     * at the node's +4 in place with Construct. Returns it, or null when the list is empty. The exception frame is not reproduced. */
    static CAIEcoSectorAIEx *Create(CAINormalSectorAI *parent, uint32_t sectorId);
    /* 0x7D2938: the head of the free pool of these objects (int32; a negative index is an empty pool); see kEcoPoolBase in the .cpp */
    static int32_t &PoolHead() { return *reinterpret_cast<int32_t *>(Pool()); }
    /* the 512 nodes of 48 bytes (0x7D2938 to 0x7D8937), plus the 4 bytes after them that the last object's ownedB uses (see above);
       the head is the first dword of node 0 */
    static uint8_t *Pool() { alignas(4) static uint8_t pool[512 * 48 + 4]{}; return pool; }
    /* 0x507A60 (cdecl, no arguments; ret 0): InitPool. Builds the free list of the pool at 0x7D2938 (48-byte nodes): the head is node 0;
     * node 0 has prev -1 and next 1; nodes 1 to 510 have prev n - 1 and next n + 1 (the node's +4 and +8). Node 511, the last one, has prev 510 (0x7D890C) and next -1 (0x7D8910). */
    static void InitPool();
    /* 0x507BA0 (thiscall, no arguments; ret 0): the body of the destructor. Releases the owned object at
     * +0x2C (its vtable slot 0, stdcall with the object) and the one at +0x28 (its vtable slot 1, thiscall with flag 1); then clears
     * the item vector (end = begin, the count +0x14 zero) and frees its block (begin). The original's exception frame is not
     * reproduced: the body only destroys members. */
    void DtorBody();
    /* 0x507E10 (thiscall, no argument, ret 0): PairIsValid. The child of CAINormalSectorAI is kept while SerialMatches(sector, serial)
     * holds for it (the cdecl test 0x509790, CEcoSectorManager::SerialMatches). PruneChildren and the children's checks use it. */
    bool PairIsValid() const;

    int32_t  sector;        /* +0x04: the eco sector id (an index of the table at 0x7798A4, below 0x4000) */
    int32_t  serial;        /* +0x08: the serial of the sector (SectorSerial when made); SerialMatches(sector, serial) checks it */
    uint32_t tick;          /* +0x0C: the AI tick (0x7D8950) when the object was made (the constructor stores it) */
    game::ai::CAIEventQueue queue; /* +0x10: the item queue (head at +0x14, items 16 bytes each at +0x1C). The body empties it and frees the block. */
    void    *ownedA;        /* +0x28: released by the body (its vtable slot 1 is called thiscall with flag 1) */
    engine::economyai::EcoSectorAiObject *ownedB; /* +0x2C: run by Execute (StorageFinish) and deleted by the body */
};
}

static_assert(sizeof(game::ai::sectors::CAIEcoSectorAIEx) == 0x30, "CAIEcoSectorAIEx is 0x30 bytes: the vptr, then the fields");
static_assert(offsetof(game::ai::sectors::CAIEcoSectorAIEx, sector) == 0x04, "CAIEcoSectorAIEx layout");
static_assert(offsetof(game::ai::sectors::CAIEcoSectorAIEx, serial) == 0x08, "CAIEcoSectorAIEx layout");
static_assert(offsetof(game::ai::sectors::CAIEcoSectorAIEx, tick) == 0x0C, "CAIEcoSectorAIEx layout");
static_assert(offsetof(game::ai::sectors::CAIEcoSectorAIEx, queue) == 0x10, "CAIEcoSectorAIEx layout");
static_assert(sizeof(game::ai::CAIEventQueue) == 0x18, "CAIEventQueue is 0x18 bytes");
static_assert(offsetof(game::ai::sectors::CAIEcoSectorAIEx, ownedA) == 0x28, "CAIEcoSectorAIEx layout");
static_assert(offsetof(game::ai::sectors::CAIEcoSectorAIEx, ownedB) == 0x2C, "CAIEcoSectorAIEx layout");
/* the child-record fields of CAINormalSectorAI (the child's key, serial, queue head and item vector) are these members */
static_assert(offsetof(game::ai::sectors::CAIEcoSectorAIEx, queue) + offsetof(game::ai::CAIEventQueue, head) == 0x14, "CAIEcoSectorAIEx layout");
static_assert(offsetof(game::ai::sectors::CAIEcoSectorAIEx, queue) + offsetof(game::ai::CAIEventQueue, items) == 0x18, "CAIEcoSectorAIEx layout");

/* hook entry points (the rebuilt code of CAIEcoSectorAIEx.cpp; stdcall with the object as the first argument, ret 4) */
void CC_STDCALL S4R_CAIEcoSectorAIEx_DeletingDtor(game::ai::sectors::CAIEcoSectorAIEx *self); /* 0x507DA0 (slot 0) */
void CC_STDCALL S4R_CAIEcoSectorAIEx_Execute(game::ai::sectors::CAIEcoSectorAIEx *self);      /* 0x507C60 (slot 1) */
void CC_THISCALL S4R_CAIEcoSectorAIEx_DtorBody(game::ai::sectors::CAIEcoSectorAIEx *self);    /* 0x507BA0 (thiscall, ret 0) */
game::ai::sectors::CAIEcoSectorAIEx *CC_THISCALL S4R_CAIEcoSectorAIEx_Construct(game::ai::sectors::CAIEcoSectorAIEx *self, game::ai::sectors::CAINormalSectorAI *parent, uint32_t sectorId); /* 0x507AC0 (thiscall, ret 8) */
game::ai::sectors::CAIEcoSectorAIEx *CC_CDECL S4R_CAIEcoSectorAIEx_Create(game::ai::sectors::CAINormalSectorAI *parent, uint32_t sectorId); /* 0x507D00 (cdecl, ret 0) */
bool CC_THISCALL S4R_CAIEcoSectorAIEx_PairIsValid(const game::ai::sectors::CAIEcoSectorAIEx *self); /* 0x507E10 (thiscall, ret 0) */
void CC_CDECL S4R_CAIEcoSectorAIEx_InitPool(void); /* 0x507A60 (cdecl, ret 0) */

#endif
