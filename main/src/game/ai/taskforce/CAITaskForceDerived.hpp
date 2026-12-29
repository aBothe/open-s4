/* game/ai/taskforce/CAITaskForceDerived.hpp - CAITaskForceDerived (the priests' base; vtable slots 8, 9, 10, 12, 13 of the
   derived families): a CAITaskForceEx with the time of the next retarget.
   Slot 8 is Assign (0x516D20, the restart of the kinds 0 and 6), slot 9 IsAddEntityOk (the base's), slot 10 StepState (TimedRetarget,
   0x516DD0), slot 12 Pick (the candidate roll of each family, pure here), slot 13 Search (the family's search, pure here).
   The Priests classes are abstract (Pick and Search stay pure); the four variants are final.
   Namespace game::ai::taskforce. */
#ifndef S4R_CAITASKFORCEDERIVED_HPP
#define S4R_CAITASKFORCEDERIVED_HPP

#include "game/ai/taskforce/CAITaskForceEx.hpp"

namespace game::ai::taskforce {

struct CAINearbyCounts;

class CAITaskForceDerived : public CAITaskForceEx {
public:
    uint32_t nextTime60;             /* +0x60: the AI clock (0x7D8950) before which TimedRetarget only runs RunSubState */

    CAITaskForceDerived() {}

    /* slot 8 (0x516D20, thiscall, three stack arguments (kind, b, c), ret 0xC; returns a bool): the restart for a kind */
    bool Assign(uint32_t kind, uint32_t b, uint32_t c) override;
    /* slot 10 (0x516DD0, ret 0): TimedRetarget (see the .cpp) */
    void StepState() override;
    /* 0x516DD0: the candidate loop of the timed retarget; the sub-state runs when no retarget is due */
    void TimedRetarget();
    /* slot 12 (stdcall in the original, the counts and the flags; ret 8): the candidate roll of the family. Pure here. */
    virtual int32_t Pick(const CAINearbyCounts &counts, uint32_t flags) = 0;
    /* slot 13 (thiscall, four stack arguments (type, startX, startY, unused), ret 0x10): the family's search. Pure here. */
    virtual int32_t Search(int32_t type, int32_t startX, int32_t startY, int32_t unusedArg) = 0;
    /* 0x517120, 0x517650, 0x517490, 0x5172B0: the four searches the families use as Search (see the .cpp) */
    int32_t KindSearch(int32_t type, int32_t startX, int32_t startY, int32_t unusedArg);
    int32_t NearestObject(int32_t type, int32_t startX, int32_t startY, int32_t unusedArg);
    int32_t RandomSpot(int32_t type, int32_t startX, int32_t startY, int32_t unusedArg);
    int32_t TypeSearch(int32_t type, int32_t startX, int32_t startY, int32_t unusedArg);
    /* 0x5081A0 (cdecl, three stack arguments; ret 0): the result of a retarget is sent to the object */
    static void SendResult(uint32_t id, int32_t a, int32_t b);
};

static_assert(sizeof(CAITaskForceDerived) == 0x64, "CAITaskForceDerived size");
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CAITaskForceDerived, nextTime60) == 0x60, "CAITaskForceDerived::nextTime60");
#pragma clang diagnostic pop

} /* namespace game::ai::taskforce */

/* hook entry points (CAITaskForceDerived.cpp and the search files; thiscall unless noted) */
uint8_t CC_THISCALL S4R_CAITaskForceDerived_Slot8(game::ai::taskforce::CAITaskForceDerived *self, uint32_t kind, uint32_t b, uint32_t c); /* 0x516D20 (slot 8, ret 0xC) */
void CC_THISCALL S4R_CAITaskForceDerived_TimedRetarget_516DD0(game::ai::taskforce::CAITaskForceDerived *self);                          /* 0x516DD0 (ret 0) */
void CC_CDECL S4R_CAITaskForceDerived_SendResult(uint32_t id, int32_t a, int32_t b);                                                    /* 0x5081A0 (cdecl, ret 0) */
int32_t CC_THISCALL S4R_CAITaskForceDerived_KindSearch_517120(game::ai::taskforce::CAITaskForceDerived *self, int32_t type, int32_t startX, int32_t startY, int32_t unusedArg); /* 0x517120 (ret 0x10) */
int32_t CC_THISCALL S4R_CAITaskForceDerived_NearestObject_517650(game::ai::taskforce::CAITaskForceDerived *self, int32_t type, int32_t startX, int32_t startY, int32_t unusedArg); /* 0x517650 (ret 0x10) */
int32_t CC_THISCALL S4R_CAITaskForceDerived_RandomSpot_517490(game::ai::taskforce::CAITaskForceDerived *self, int32_t type, int32_t startX, int32_t startY, int32_t unusedArg); /* 0x517490 (ret 0x10) */
int32_t CC_THISCALL S4R_CAITaskForceDerived_TypeSearch_5172B0(game::ai::taskforce::CAITaskForceDerived *self, int32_t type, int32_t startX, int32_t startY, int32_t unusedArg); /* 0x5172B0 (ret 0x10) */
int32_t CC_CDECL S4R_AIWeightedPick_5170A0(const int32_t *values, const int32_t *weights, int32_t count); /* 0x5170A0 (cdecl, plain ret) */
int32_t CC_CDECL S4R_CAITaskForceDerived_PickFromFour_517000(int32_t idx0, int32_t w0, int32_t idx1, int32_t w1, int32_t idx2, int32_t w2, int32_t w3, uint32_t mask); /* 0x517000 (cdecl, plain ret) */
int32_t CC_STDCALL S4R_CAITaskForceDerived_Pick_5171B0(const game::ai::taskforce::CAINearbyCounts &counts, uint32_t flags); /* 0x5171B0 (stdcall, ret 8; slot 12) */
int32_t CC_STDCALL S4R_CAITaskForceDerived_Pick_516F40(const game::ai::taskforce::CAINearbyCounts &counts, uint32_t flags); /* 0x516F40 (stdcall, ret 8; slot 12) */
int32_t CC_STDCALL S4R_CAITaskForceDerived_Pick_517380(const game::ai::taskforce::CAINearbyCounts &counts, uint32_t flags); /* 0x517380 (stdcall, ret 8; slot 12) */
int32_t CC_STDCALL S4R_CAITaskForceDerived_Pick_517580(const game::ai::taskforce::CAINearbyCounts &counts, uint32_t flags); /* 0x517580 (stdcall, ret 8; slot 12) */

#endif
