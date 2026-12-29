/* game/ai/players/CAIDarkTribePlayerAI.hpp - CAIDarkTribePlayerAI (primary vtable 0x5F6A9C, secondary 0x5F6A90 at +4): the AI
   of one dark tribe player. It has one sector AI (the first of the base's list), made for the player's first building of kind
   0x32 or else 0x33. Namespace game::ai::players. */
#ifndef S4R_CAIDARKTRIBEPLAYERAI_HPP
#define S4R_CAIDARKTRIBEPLAYERAI_HPP

#include "msvc6.h"
#include "game/ai/players/CAIPlayerAI.hpp"

namespace game::ai::players {
class CAIDarkTribePlayerAI final : public CAIPlayerAI {
public:
    /* 0x50D760 (thiscall, the player; ret 4; returns this): the base constructor with the flag 1. The two fields below are not
     * set here (Initialize and Load set them). */
    explicit CAIDarkTribePlayerAI(int32_t player);

    /* slot 1 (0x50D8E0, stdcall, ret 4): when 0x5082F0 on firstBuildingId holds and 0x5083A0 on it equals playerIndex, the
     * player record (table 0x805F50, stride 0x17C) gives a cadence test and a call to 0x5096A0; the tail calls 0x510740 on the
     * first sector, ProcessEvents, ApplyNodes, the scheduler's tick and the first sector's Update. Otherwise the events are
     * erased (0x50DAA0) and the queue's head is zeroed. */
    void CC_STDCALL Update() override;
    /* slot 2 (0x50DA20, thiscall, ret 0): the base's Initialize, AddFreeObjectsToSlotList, then firstBuildingId and
     * firstBuildingKind are found; with a building one sector from CreateListObject is appended to the list. */
    void Initialize() override;
    void CC_STDCALL Load(io::stream::CMemStream &stream) override; /* secondary slot 0 (0x50D790), ret 8 */
    void CC_STDCALL Save(io::stream::CMemStream &stream) override; /* secondary slot 1 (0x50D840), ret 8 */

    /* 0x5103A0 (cdecl, two stack arguments: the player AI and the value; returns eax): the list object factory. A block of
     * 0x418 bytes is allocated (operator new 0x5B0242); when the allocation succeeds the constructor 0x511040
     * (the CAIDarkTribeSectorAI constructor) runs on it and its eax is returned; otherwise nullptr. The original's
     * exception frame is cleanup-only (it frees the block when the constructor throws); this port does not reproduce it. */
    static void *CreateListObject(CAIPlayerAI *player, uint32_t value);
    uint32_t firstBuildingId;   /* +0x2AC: the id of the player's first building of kind 0x32, else of kind 0x33; saved */
    uint32_t firstBuildingKind; /* +0x2B0: the kind that firstBuildingId was found with: 0x32, 0x33, or 0 when none; saved */
};
}

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(game::ai::players::CAIDarkTribePlayerAI, firstBuildingId) == 0x2AC, "CAIDarkTribePlayerAI layout");
static_assert(offsetof(game::ai::players::CAIDarkTribePlayerAI, firstBuildingKind) == 0x2B0, "CAIDarkTribePlayerAI layout");
#pragma clang diagnostic pop
/* the largest player AI: exactly one node of the pool */
static_assert(sizeof(game::ai::players::CAIDarkTribePlayerAI) == game::ai::players::CAIPlayerAI::kPoolStride,
              "CAIDarkTribePlayerAI size");

/* hook entry points (the rebuilt code of CAIDarkTribePlayerAI.cpp; stdcall with the object and the stream, ret 8) */
void CC_STDCALL S4R_CAIDarkTribePlayerAI_Load(io::ISaveChunkObject *self, io::stream::CMemStream *stream); /* 0x50D790 (slot 0) */
void CC_STDCALL S4R_CAIDarkTribePlayerAI_Save(io::ISaveChunkObject *self, io::stream::CMemStream *stream); /* 0x50D840 (slot 1) */
void CC_THISCALL S4R_CAIDarkTribePlayerAI_Slot5(game::ai::players::CAIDarkTribePlayerAI *self);                              /* 0x50DA20 (slot 5, ret 0) */
void CC_STDCALL S4R_CAIDarkTribePlayerAI_Slot4(game::ai::players::CAIDarkTribePlayerAI *self);                              /* 0x50D8E0 (slot 4, ret 4) */
void CC_THISCALL S4R_CAIDarkTribePlayerAI_ProcessEvents(game::ai::players::CAIDarkTribePlayerAI *self);                     /* 0x50D0D0 (thiscall, ret 0) */
void CC_THISCALL S4R_CAIDarkTribePlayerAI_NotifyCellItems(game::ai::players::CAIDarkTribePlayerAI *self, uint32_t x, uint32_t y, uint8_t flag); /* 0x50CFB0 (thiscall, ret 0xC) */
void CC_THISCALL S4R_CAIDarkTribePlayerAI_DispatchListNodes(game::ai::players::CAIDarkTribePlayerAI *self);                 /* 0x50D050 (thiscall, ret 0) */
void *CC_CDECL S4R_CAIDarkTribePlayerAI_CreateListObject(void *secondary, uint32_t value);                                  /* 0x5103A0 (cdecl) */
void *CC_THISCALL S4R_CAIDarkTribePlayerAI_Construct(void *object, int32_t player);                                        /* 0x50D760 (thiscall, ret 4; eax) */

#endif
