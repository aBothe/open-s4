/* game/ai/sectors/CAIDarkTribeSectorAI.hpp - CAIDarkTribeSectorAI (vtable 0x5F7178): the dark tribe AI of one sector, derived from
   CAISectorAI. Its Load and Save call the base's and then load or save eight embedded agents at +0x108, +0x14C, +0x174,
   +0x19C, +0x1C4, +0x214, +0x1EC and +0x240. The SEH frames of the original are not kept. */
#ifndef S4R_CAIDARKTRIBESECTORAI_HPP
#define S4R_CAIDARKTRIBESECTORAI_HPP

#include "msvc6.h"
#include "game/ai/sectors/CAISectorAI.hpp"
#include "game/ai/CAIEventQueue.hpp"
#include "game/ai/darktribe/CAIAgentDarkTribeAttack.hpp"
#include "game/ai/darktribe/CAIAgentDarkTribeDarkGardeners.hpp"
#include "game/ai/darktribe/CAIAgentDarkTribeMushroomFarms.hpp"
#include "game/ai/darktribe/CAIAgentDarkTribeRecruitment.hpp"
#include "game/ai/darktribe/CAIAgentDarkTribeShamans.hpp"
#include "game/ai/darktribe/CAIAgentDarkTribeManakopters.hpp"
#include "game/ai/darktribe/CAIAgentDarkTribeSquadManager.hpp"
#include "game/ai/darktribe/CAIAgentDarkTribeManakopterHalls.hpp"

namespace io::stream {
class CMemStream;
}

namespace game::ai::darktribe {
class CAIDarkTribe;
}

namespace game::ai::sectors {
class CAIDarkTribeSectorAI final : public CAISectorAI {
public:
    /* 0x511040 (thiscall, two stack arguments: the secondary base of the player's AI and an object id; ret 8; returns this):
       the constructor. The base constructor 0x510130, the agents and task forces in place, the vptr, the agents' registration
       (0x511850) and, for an id above zero, the sector's position from that object. */
    CAIDarkTribeSectorAI(void *secondary, int32_t id);
    /* 0x511560 (thiscall, no argument, ret 0): the destructor's body; slot 4 (0x511540) is the compiler's deleting variant */
    ~CAIDarkTribeSectorAI() override;

    /* the overridden slots of the vtable (0x5F7178) */
    void CC_STDCALL Update() override;                                                     /* 0x511A90 (slot 1), ret 4 */
    void CC_STDCALL Load(io::stream::CMemStream &stream) override;                         /* 0x5116B0 (slot 5), ret 8 */
    void CC_STDCALL Save(io::stream::CMemStream &stream) override;                         /* 0x511780 (slot 6), ret 8 */
    void Slot7(uint32_t a, uint32_t b, uint32_t c, uint32_t d) override;                   /* 0x511880 (slot 7, thiscall, ret 0x10) */
    void Slot8() override;                                                                 /* 0x511520 (slot 8), ret 0: a plain return */
    bool Slot9() override;                                                                 /* 0x511530 (slot 9), ret 0: returns false */
    bool Slot10(const uint32_t *record) override;                                          /* 0x511AB0 (slot 10), thiscall, ret 4: dispatch on record[0] */

    /* 0x511850 (thiscall, four stack arguments: the agent, number, a, b; ret 0x10): RegisterAgent (the same as CAINormalSectorAI's
       0x513260). The agent's owner becomes this (0x504630, not rebuilt), then the scheduler at the player's +0x1C takes the agent
       (CAIScheduler::Init, 0x503240). The name is a guess. */
    void RegisterAgent(void *agent, uint32_t number, uint32_t a, uint32_t b);

    /* a 16-byte record: the four dwords Slot7 pushes */
    struct Entry16 {
        uint32_t a;
        uint32_t b;
        uint32_t c;
        uint32_t d;
    };
    /* a vector of Entry16 (MSVC6: begin at +4, end at +8, storage end at +0xC). Release frees the storage (0x50A140). */
    struct Entries16 {
        uint32_t pad0;
        Entry16 *begin;
        Entry16 *end;
        Entry16 *cap;
        void Release();                   /* 0x50A140: thiscall, no argument, ret 0 */
        void PushBack(const Entry16 &e);  /* the inline push_back of Slot7 (MSVC6 insert at the end, one element) */
        /* 0x511D70 (thiscall, three stack arguments: the position, the count, the record; ret 0xC): MSVC6 vector::insert of
           count copies of *value before pos. Also used by CAINormalSectorAI::Slot7. */
        void Insert(Entry16 *pos, uint32_t count, const Entry16 *value);
    };

    /* the agents. In unions: the constructor builds them in place and the destructor body destroys them */
    union { darktribe::CAIAgentDarkTribeAttack attackAgent; };  /* +0x108 */
    union { darktribe::CAIAgentDarkTribeDarkGardeners darkGardeners; };  /* +0x14C */
    union { darktribe::CAIAgentDarkTribeMushroomFarms mushroomFarms; };  /* +0x174 */
    union { darktribe::CAIAgentDarkTribeRecruitment recruitment; };  /* +0x19C */
    union { darktribe::CAIAgentDarkTribeShamans shamans; };  /* +0x1C4 */
    union { darktribe::CAIAgentDarkTribeManakopters manakopters; };  /* +0x1EC */
    union { darktribe::CAIAgentDarkTribeSquadManager squadManager; };  /* +0x214 */
    union { darktribe::CAIAgentDarkTribeManakopterHalls manakopterHalls; };  /* +0x240 */
    Part part26C;  /* +0x26C */
    Part part2BC;  /* +0x2BC */
    Part part30C;  /* +0x30C */
    Part part35C;  /* +0x35C */
    Part part3AC;  /* +0x3AC */
    union { CAIEventQueue secondQueue; };  /* +0x3FC: built by the constructor; its item vector is released by the destructor */
    darktribe::CAIDarkTribe *part414; /* +0x414: the sector's Dark Tribe object */
};
}

static_assert(offsetof(game::ai::sectors::CAIDarkTribeSectorAI, part414) == 0x414, "CAIDarkTribeSectorAI layout");
static_assert(sizeof(game::ai::sectors::CAIDarkTribeSectorAI) == 0x418, "CAIDarkTribeSectorAI size");

static_assert(offsetof(game::ai::sectors::CAIDarkTribeSectorAI, attackAgent) == 0x108, "CAIDarkTribeSectorAI layout");
static_assert(offsetof(game::ai::sectors::CAIDarkTribeSectorAI, darkGardeners) == 0x14C, "CAIDarkTribeSectorAI layout");
static_assert(offsetof(game::ai::sectors::CAIDarkTribeSectorAI, mushroomFarms) == 0x174, "CAIDarkTribeSectorAI layout");
static_assert(offsetof(game::ai::sectors::CAIDarkTribeSectorAI, recruitment) == 0x19C, "CAIDarkTribeSectorAI layout");
static_assert(offsetof(game::ai::sectors::CAIDarkTribeSectorAI, shamans) == 0x1C4, "CAIDarkTribeSectorAI layout");
static_assert(offsetof(game::ai::sectors::CAIDarkTribeSectorAI, manakopters) == 0x1EC, "CAIDarkTribeSectorAI layout");
static_assert(offsetof(game::ai::sectors::CAIDarkTribeSectorAI, squadManager) == 0x214, "CAIDarkTribeSectorAI layout");
static_assert(offsetof(game::ai::sectors::CAIDarkTribeSectorAI, manakopterHalls) == 0x240, "CAIDarkTribeSectorAI layout");
static_assert(offsetof(game::ai::sectors::CAIDarkTribeSectorAI, part26C) == 0x26C, "CAIDarkTribeSectorAI layout");
static_assert(offsetof(game::ai::sectors::CAIDarkTribeSectorAI, part2BC) == 0x2BC, "CAIDarkTribeSectorAI layout");
static_assert(offsetof(game::ai::sectors::CAIDarkTribeSectorAI, part30C) == 0x30C, "CAIDarkTribeSectorAI layout");
static_assert(offsetof(game::ai::sectors::CAIDarkTribeSectorAI, part35C) == 0x35C, "CAIDarkTribeSectorAI layout");
static_assert(offsetof(game::ai::sectors::CAIDarkTribeSectorAI, part3AC) == 0x3AC, "CAIDarkTribeSectorAI layout");
static_assert(offsetof(game::ai::sectors::CAIDarkTribeSectorAI, secondQueue) == 0x3FC, "CAIDarkTribeSectorAI layout");

/* hook entry points (the rebuilt code of CAIDarkTribeSectorAI.cpp; stdcall with the object and the stream, ret 8) */
static_assert(offsetof(game::ai::sectors::CAIDarkTribeSectorAI::Entries16, begin) == 0x04, "Entries16 layout");
static_assert(sizeof(game::ai::sectors::CAIDarkTribeSectorAI::Entry16) == 16, "Entry16 size");
void CC_STDCALL S4R_CAIDarkTribeSectorAI_Load(game::ai::sectors::CAIDarkTribeSectorAI *self, io::stream::CMemStream *stream); /* 0x5116B0 (slot 5) */
void CC_STDCALL S4R_CAIDarkTribeSectorAI_Save(game::ai::sectors::CAIDarkTribeSectorAI *self, io::stream::CMemStream *stream); /* 0x511780 (slot 6) */
game::ai::sectors::CAIDarkTribeSectorAI *CC_THISCALL S4R_CAIDarkTribeSectorAI_Construct(game::ai::sectors::CAIDarkTribeSectorAI *self, void *secondary, int32_t id); /* 0x511040 (ret 8) */
void CC_THISCALL S4R_CAIDarkTribeSectorAI_Entries16_Insert(game::ai::sectors::CAIDarkTribeSectorAI::Entries16 *self, game::ai::sectors::CAIDarkTribeSectorAI::Entry16 *pos, uint32_t count, const game::ai::sectors::CAIDarkTribeSectorAI::Entry16 *value); /* 0x511D70 (thiscall, ret 0xC) */
void CC_STDCALL S4R_CAIDarkTribeSectorAI_Slot1(game::ai::sectors::CAIDarkTribeSectorAI *self);                              /* 0x511A90 (slot 1, ret 4) */
void CC_THISCALL S4R_CAIDarkTribeSectorAI_Slot8(game::ai::sectors::CAIDarkTribeSectorAI *self);                             /* 0x511520 (slot 8, ret 0) */
bool CC_THISCALL S4R_CAIDarkTribeSectorAI_Slot9(game::ai::sectors::CAIDarkTribeSectorAI *self);                             /* 0x511530 (slot 9, ret 0) */
bool CC_THISCALL S4R_CAIDarkTribeSectorAI_Slot10(game::ai::sectors::CAIDarkTribeSectorAI *self, const uint32_t *record); /* 0x511AB0 (slot 10, ret 4) */
game::ai::sectors::CAIDarkTribeSectorAI *CC_THISCALL S4R_CAIDarkTribeSectorAI_ScalarDtor(game::ai::sectors::CAIDarkTribeSectorAI *self, uint32_t flags); /* 0x511540 (slot 4, ret 4) */
void CC_THISCALL S4R_CAIDarkTribeSectorAI_Slot7(game::ai::sectors::CAIDarkTribeSectorAI *self, uint32_t a, uint32_t b, uint32_t c, uint32_t d); /* 0x511880 (slot 7, ret 0x10) */
void CC_THISCALL S4R_CAIDarkTribeSectorAI_Entries16_Release(game::ai::sectors::CAIDarkTribeSectorAI::Entries16 *self); /* 0x50A140 (thiscall, ret 0) */
void CC_THISCALL S4R_CAIDarkTribeSectorAI_RegisterAgent(game::ai::sectors::CAIDarkTribeSectorAI *self, void *agent, uint32_t number, uint32_t a, uint32_t b); /* 0x511850 (thiscall, ret 0x10) */
void CC_THISCALL S4R_CAIDarkTribeSectorAI_DtorBody(game::ai::sectors::CAIDarkTribeSectorAI *self); /* 0x511560 (thiscall, no argument, ret 0) */
#endif
