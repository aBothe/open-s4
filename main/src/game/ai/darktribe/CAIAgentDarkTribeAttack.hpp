/* game/ai/CAIAgentDarkTribeAttack.hpp - CAIAgentDarkTribeAttack (RTTI name, vtable 0x5F58A4): the attack agent of the Dark
   Tribe's AI. Its constructor (0x501B00, rebuilt) is called by the function 0x511040 (original, its only caller) with the name
   "dark attack"; its owner (+0x24) is the player's AI object. Its vtable: slot 0 the deleting destructor (0x501B70), slot 1
   the tick (0x502BC0, rebuilt: the state machine of the trace strings "DarkAttack %i: ..."), slot 2 the base's no-op, slots 3
   and 4 its own Load (0x501BA0) and Save (0x501C50), which use the tags 0xA59F1000 to 0xA59F1002. Init (0x501CE0) is rebuilt.
   The helpers of the tick are rebuilt in CAIAgentDarkTribeAttack_Helpers.cpp; the attack's start (0x5023F0, StartAttack) is rebuilt in
   CAIAgentDarkTribeAttack_Start.cpp; the check 0x502840 is Check (CAIAgentDarkTribeAttack_Check.cpp); 0x5020F0 is OrderKindList
   (CAIAgentDarkTribeAttack_Helpers.cpp). Namespace game::ai.

   The state (+0x28) takes the values of the trace strings: 0 IDLE, 1 CHECK, 2 WAIT, 3 INIT_ATTACK, 4 ATTACK,
   5 WAIT_FOR_RETURN, 6 RETURN, 7 Finished (the reset to IDLE happens in Init). */
#ifndef S4R_CAIAGENTDARKTRIBEATTACK_HPP
#define S4R_CAIAGENTDARKTRIBEATTACK_HPP

#include "msvc6.h"
#include "game/ai/agents/CAIAgent.hpp"
#include "game/map/CellCoord.hpp"

namespace io::stream {
class CMemStream;
}

namespace game::ai::sectors {
class CAIDarkTribeSectorAI;
}

namespace game::ai::darktribe {
class CAIAgentDarkTribeAttack : public agents::CAIAgent {
public:
    sectors::CAIDarkTribeSectorAI *owner;           /* +0x24: the sector AI the agent belongs to; 0 until 0x513260 or 0x511850 sets it */
    uint32_t        state;           /* +0x28: the state of the tick (0 to 7, see above); 0 at Init; Load and Save write it as an index from 0 to 7 */
    uint32_t        candidateKind;   /* +0x2C: the candidate's kind (0x17 set by 0x5027A0 when the state is IDLE; the target's id at the checks); saved */
    uint32_t        candidateRank;   /* +0x30: the candidate's rank (-1 at Init; 0x5027A0 keeps the smaller rank); saved */
    game::map::CellCoord pos;        /* +0x34 (x), +0x38 (y): the owner's cell position for the attack checks (set by the tick; 0 at the finish); saved as two dwords */
    uint32_t        nextTime;        /* +0x3C: the game tick of the next check: at Init the tick + the record's +0x58 * 840 + a draw (0 without an owner); saved from version 2 on */
    uint32_t        targets;         /* +0x40: the count of the kind list's nodes ordered by OrderKindList (set by the CHECK and WAIT_FOR_RETURN states); 0 at Init; saved */

    /* the logic of the hook entry points below (the S4R_* thunks call these members); the comments hold the original address */
    CAIAgentDarkTribeAttack *Ctor();  /* 0x501B00 (ret 0) */
    void DtorBody();  /* 0x501B90 (ret 0) */
    CAIAgentDarkTribeAttack *DeletingDtor(uint32_t flags);  /* 0x501B70 (slot 0, ret 4) */
    void Init();  /* 0x501CE0 (ret 0) */
    void Load(io::stream::CMemStream &stream);  /* 0x501BA0 (slot 3, ret 8) */
    void Save(io::stream::CMemStream &stream);  /* 0x501C50 (slot 4, ret 8) */
    uint8_t HasCountedNode();  /* 0x501D50 (ret 0) */
    uint8_t HasKindNode(uint32_t wanted);  /* 0x501D80 (ret 4) */
    uint8_t Locate();  /* 0x501DC0 (ret 0) */
    uint8_t NodesReady();  /* 0x501DE0 (ret 0) */
    uint8_t BucketsReady();  /* 0x501E40 (ret 0) */
    void OrderMode(uint32_t mode);  /* 0x501EF0 (ret 4) */
    uint32_t OrderLinked();  /* 0x501F60 (ret 0) */
    /* 0x5020F0 (thiscall, one argument, ret 4): every node of the kind list (the owner's list 8, owner+0xE4) gets order 1 to a
       spot by the agent's position; returns their count. With a nonzero low byte of scatter the spot is drawn for each node
       (see the .cpp), otherwise it is the position itself. */
    uint32_t OrderKindList(uint32_t scatter);
    uint32_t OrderNine();  /* 0x501FE0 (ret 0) */
    uint32_t OrderFlagged();  /* 0x502070 (ret 0) */
    uint32_t CountMode8(uint32_t flag);  /* 0x5025A0 (ret 4) */
    int32_t CountFlagged();  /* 0x502620 (ret 0) */
    uint8_t FlaggedAreTen();  /* 0x502680 (ret 0) */
    void SetFlagByMode(uint32_t mode);  /* 0x5026D0 (ret 4) */
    void ClearFlags();  /* 0x502740 (ret 0) */
    void SetCandidate(uint32_t kind, uint32_t rank, uint32_t urgent);  /* 0x5027A0 (ret 0xC) */
    /* 0x5023F0 (thiscall, two stack arguments: the mode and the flag; ret 8): StartAttack. Picks a node of bucket 7 (see the .cpp), orders
       it and its partner, and returns 1 when the attack starts, else 0. */
    uint32_t StartAttack(uint32_t mode, uint32_t flag);
    /* 0x5087A0 (cdecl, four stack arguments: the player, x, y, mode; ret 0; the result is eax): the nearest flying object of the
       player's bucket 1 to (x, y), with the mask 2 when the low byte of mode is not zero, else 0 (FlyingEntityBuckets::FindNearest). */
    static uint32_t NearestFlyingObject(uint32_t player, uint32_t x, uint32_t y, uint32_t mode);
    uint32_t Tick(uint32_t now, uint32_t budget);  /* 0x502BC0 (slot 1, ret 8) */
    /* 0x502840 (thiscall, no stack arguments, ret 0; returns a signed int: 1, -1 or the count of the visited nodes): the attack's
       check, called by the tick in the ATTACK state. See CAIAgentDarkTribeAttack_Check.cpp. */
    int32_t Check();

private:
    uint32_t Reset();  /* the state's reset (ClearFlags, Init; returns 0), used by the tick (not a hooked function) */
};
}

/* the base is public data, so the offsets are checked with offsetof on purpose (as CAIAgentAttack does) */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(game::ai::darktribe::CAIAgentDarkTribeAttack, owner) == 0x24, "CAIAgentDarkTribeAttack layout");
static_assert(offsetof(game::ai::darktribe::CAIAgentDarkTribeAttack, state) == 0x28, "CAIAgentDarkTribeAttack layout");
static_assert(offsetof(game::ai::darktribe::CAIAgentDarkTribeAttack, candidateKind) == 0x2C, "CAIAgentDarkTribeAttack layout");
static_assert(offsetof(game::ai::darktribe::CAIAgentDarkTribeAttack, candidateRank) == 0x30, "CAIAgentDarkTribeAttack layout");
static_assert(offsetof(game::ai::darktribe::CAIAgentDarkTribeAttack, pos) == 0x34, "CAIAgentDarkTribeAttack layout");
static_assert(offsetof(game::ai::darktribe::CAIAgentDarkTribeAttack, nextTime) - offsetof(game::ai::darktribe::CAIAgentDarkTribeAttack, pos) == 8, "CAIAgentDarkTribeAttack layout");
static_assert(offsetof(game::ai::darktribe::CAIAgentDarkTribeAttack, nextTime) == 0x3C, "CAIAgentDarkTribeAttack layout");
static_assert(offsetof(game::ai::darktribe::CAIAgentDarkTribeAttack, targets) == 0x40, "CAIAgentDarkTribeAttack layout");
#pragma clang diagnostic pop

/* hook entry points (CAIAgentDarkTribeAttack.cpp; thiscall unless noted) */
game::ai::darktribe::CAIAgentDarkTribeAttack *CC_THISCALL S4R_CAIAgentDarkTribeAttack_Ctor(game::ai::darktribe::CAIAgentDarkTribeAttack *self);        /* 0x501B00 (ret 0) */
game::ai::darktribe::CAIAgentDarkTribeAttack *CC_THISCALL S4R_CAIAgentDarkTribeAttack_DeletingDtor(game::ai::darktribe::CAIAgentDarkTribeAttack *self, uint32_t flags); /* 0x501B70 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIAgentDarkTribeAttack_DtorBody(game::ai::darktribe::CAIAgentDarkTribeAttack *self);                                  /* 0x501B90 (ret 0) */
void CC_STDCALL S4R_CAIAgentDarkTribeAttack_Load(game::ai::darktribe::CAIAgentDarkTribeAttack *self, io::stream::CMemStream *stream);                         /* 0x501BA0 (slot 3, ret 8) */
void CC_STDCALL S4R_CAIAgentDarkTribeAttack_Save(game::ai::darktribe::CAIAgentDarkTribeAttack *self, io::stream::CMemStream *stream);                         /* 0x501C50 (slot 4, ret 8) */
void CC_THISCALL S4R_CAIAgentDarkTribeAttack_Init(game::ai::darktribe::CAIAgentDarkTribeAttack *self);                                      /* 0x501CE0 (ret 0) */
uint32_t CC_THISCALL S4R_CAIAgentDarkTribeAttack_Tick(game::ai::darktribe::CAIAgentDarkTribeAttack *self, uint32_t now, uint32_t budget);   /* 0x502BC0 (slot 1, ret 8) */
int32_t CC_THISCALL S4R_CAIAgentDarkTribeAttack_Check(game::ai::darktribe::CAIAgentDarkTribeAttack *self);                                  /* 0x502840 (ret 0) */

/* the helpers of the tick (CAIAgentDarkTribeAttack_Helpers.cpp; thiscall unless noted) */
uint8_t CC_THISCALL S4R_CAIAgentDarkTribeAttack_HasCountedNode(game::ai::darktribe::CAIAgentDarkTribeAttack *self);                              /* 0x501D50 (ret 0) */
uint8_t CC_THISCALL S4R_CAIAgentDarkTribeAttack_HasKindNode(game::ai::darktribe::CAIAgentDarkTribeAttack *self, uint32_t wanted);               /* 0x501D80 (ret 4) */
uint8_t CC_THISCALL S4R_CAIAgentDarkTribeAttack_Locate(game::ai::darktribe::CAIAgentDarkTribeAttack *self);                                     /* 0x501DC0 (ret 0) */
uint8_t CC_THISCALL S4R_CAIAgentDarkTribeAttack_NodesReady(game::ai::darktribe::CAIAgentDarkTribeAttack *self);                                 /* 0x501DE0 (ret 0) */
uint8_t CC_THISCALL S4R_CAIAgentDarkTribeAttack_BucketsReady(game::ai::darktribe::CAIAgentDarkTribeAttack *self);                              /* 0x501E40 (ret 0) */
void CC_THISCALL S4R_CAIAgentDarkTribeAttack_OrderMode(game::ai::darktribe::CAIAgentDarkTribeAttack *self, uint32_t mode);                  /* 0x501EF0 (ret 4) */
uint32_t CC_THISCALL S4R_CAIAgentDarkTribeAttack_OrderKindList(game::ai::darktribe::CAIAgentDarkTribeAttack *self, uint32_t scatter);    /* 0x5020F0 (ret 4) */
uint32_t CC_THISCALL S4R_CAIAgentDarkTribeAttack_OrderLinked(game::ai::darktribe::CAIAgentDarkTribeAttack *self);                              /* 0x501F60 (ret 0) */
uint32_t CC_THISCALL S4R_CAIAgentDarkTribeAttack_OrderNine(game::ai::darktribe::CAIAgentDarkTribeAttack *self);                                /* 0x501FE0 (ret 0) */
uint32_t CC_THISCALL S4R_CAIAgentDarkTribeAttack_OrderFlagged(game::ai::darktribe::CAIAgentDarkTribeAttack *self);                             /* 0x502070 (ret 0) */
uint32_t CC_THISCALL S4R_CAIAgentDarkTribeAttack_CountMode8(game::ai::darktribe::CAIAgentDarkTribeAttack *self, uint32_t flag);                /* 0x5025A0 (ret 4) */
int32_t CC_THISCALL S4R_CAIAgentDarkTribeAttack_CountFlagged(game::ai::darktribe::CAIAgentDarkTribeAttack *self);                              /* 0x502620 (ret 0) */
uint8_t CC_THISCALL S4R_CAIAgentDarkTribeAttack_FlaggedAreTen(game::ai::darktribe::CAIAgentDarkTribeAttack *self);                             /* 0x502680 (ret 0) */
void CC_THISCALL S4R_CAIAgentDarkTribeAttack_SetFlagByMode(game::ai::darktribe::CAIAgentDarkTribeAttack *self, uint32_t mode);                 /* 0x5026D0 (ret 4) */
void CC_THISCALL S4R_CAIAgentDarkTribeAttack_ClearFlags(game::ai::darktribe::CAIAgentDarkTribeAttack *self);                                   /* 0x502740 (ret 0) */
void CC_THISCALL S4R_CAIAgentDarkTribeAttack_SetCandidate(game::ai::darktribe::CAIAgentDarkTribeAttack *self, uint32_t kind, uint32_t rank, uint32_t urgent); /* 0x5027A0 (ret 0xC) */
uint32_t CC_THISCALL S4R_CAIAgentDarkTribeAttack_StartAttack(game::ai::darktribe::CAIAgentDarkTribeAttack *self, uint32_t mode, uint32_t flag); /* 0x5023F0 (ret 8) */
uint32_t CC_CDECL S4R_CAIAgentDarkTribeAttack_NearestFlyingObject(uint32_t player, uint32_t x, uint32_t y, uint32_t mode); /* 0x5087A0 (cdecl, ret 0) */

#endif
