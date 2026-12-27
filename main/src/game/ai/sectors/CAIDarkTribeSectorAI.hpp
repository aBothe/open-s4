/* game/ai/CAIDarkTribeSectorAI.hpp - CAIDarkTribeSectorAI (vtable 0x5F7178): the dark tribe AI of one sector. Its Load and Save
   call the CAISectorAI Load and Save (0x5101D0 and 0x510270) on the same object, which lays out the object up to +0x108, and
   then load or save eight embedded sub-objects at +0x108, +0x14C, +0x174, +0x19C, +0x1C4, +0x214, +0x1EC and +0x240.
   Rebuilt: Load (slot 5, 0x5116B0) and Save (slot 6, 0x511780), both stdcall with the object and the stream (ret 8), and slot 1
   (0x511A90, stdcall with the object, ret 4), which calls 0x510480 on the object and then slot 1 of the sub-object at +0x414;
   slot 8 (0x511520, a plain return) and slot 9 (0x511530, returns false), both thiscall with no arguments. Slot 0 (0x510410) is a static member:
   stdcall with one pointer, which calls vtable slot 4 of a non-null object with the argument 1. The other
   slots stay original: 2 (0x5104C0), 3 (0x5104E0), and 10 (0x511AB0; the record dispatch is Slot10). The sub-objects' own code stays original.
   Slot 4 (0x511540) is rebuilt as ScalarDtor: DtorBody (0x511560) sets the vptr, releases the part pointed to at +0x414, the Entries16 at
   +0x404 (0x50A140), 5 and 8 sub-objects, then the base body 0x5104F0. The SEH frame of the original is not kept.
   It derives from CAISectorAI (the constructor 0x511040 calls 0x510130 first). Namespace game::ai. */
#ifndef S4R_CAIDARKTRIBESECTORAI_HPP
#define S4R_CAIDARKTRIBESECTORAI_HPP

#include "msvc6.h"
#include "game/ai/sectors/CAISectorAI.hpp"

namespace io::stream {
class CMemStream;
}

namespace game::ai::sectors {
class CAIDarkTribeSectorAI : public CAISectorAI {
public:
    /* the logic of the hook entries below (each S4R_ function is a thunk to its member) */
    void Load(io::stream::CMemStream &stream);                                             /* 0x5116B0 (slot 5), ret 8 */
    /* 0x511040 (thiscall, two stack arguments: the secondary base of the player's AI and an object id; ret 8; returns this):
       the constructor. The base constructor 0x510130, the agents and task forces in place, the vptr, the agents' registration
       (0x511850) and, for an id above zero, the sector's position from that object. */
    CAIDarkTribeSectorAI *Construct(void *secondary, int32_t id);
    void Save(io::stream::CMemStream &stream);                                             /* 0x511780 (slot 6), ret 8 */
    void Slot1();                                                                          /* 0x511A90 (slot 1), stdcall, ret 4 */
    void Slot8();                                                                          /* 0x511520 (slot 8), ret 0: a plain return */
    bool Slot9();                                                                          /* 0x511530 (slot 9), ret 0: returns false */
    bool Slot10(const uint32_t *record);                                                   /* 0x511AB0 (slot 10), thiscall, ret 4: dispatch on record[0] */                                                                          /* 0x511530 (slot 9), ret 0: returns false */
    /* 0x511850 (thiscall, four stack arguments: the agent, number, a, b; ret 0x10): RegisterAgent (the same as CAINormalSectorAI's
       0x513260). The agent's owner becomes this (0x504630, not rebuilt), then the scheduler at the player's +0x1C takes the agent
       (CAIScheduler::Init, 0x503240). The name is a guess. */
    void RegisterAgent(void *agent, uint32_t number, uint32_t a, uint32_t b);
    CAIDarkTribeSectorAI *ScalarDtor(uint32_t flags);                                      /* 0x511540 (slot 4, thiscall, ret 4) */
    void DtorBody();                                                                       /* 0x511560: thiscall, no argument, ret 0 */
    void Slot7(uint32_t a, uint32_t b, uint32_t c, uint32_t d);                            /* 0x511880 (slot 7, thiscall, ret 0x10) */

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

    /* the offsets of the embedded sub-objects (each one's first dword is its vtable pointer); Load uses vtable slot 3 and
       Save uses slot 4 for each of them */
    enum : uint32_t {
        kEntries10 = 0x10,      /* a vector of Entry16 (Slot7 pushes to it through 0x511D70) */
        kPart108 = 0x108, kPart14C = 0x14C, kPart174 = 0x174, kPart19C = 0x19C,
        kPart1C4 = 0x1C4, kPart1EC = 0x1EC, kPart214 = 0x214, kPart240 = 0x240,
        kPart26C = 0x26C, kPart2BC = 0x2BC, kPart30C = 0x30C, kPart35C = 0x35C, kPart3AC = 0x3AC,
        kPart3FC = 0x3FC,       /* a CAIEventQueue, built by the constructor (its items are the vector at +0x404) */
        kPart404 = 0x404,       /* a Entries16 (its begin at +4), released by 0x50A140 */
        kPart414 = 0x414   /* a POINTER to the part, not the part itself; slot 1 calls its vtable slot 1 with the vtable in ecx and the part as the stack argument */
    };

    /* the fields after the base (the vtable is 0x5F7178); only the one the agents use is named */
    uint8_t  pad108[0x414 - 0x108];
    void    *part414;       /* +0x414: see kPart414 */
};
}

static_assert(offsetof(game::ai::sectors::CAIDarkTribeSectorAI, part414) == 0x414, "CAIDarkTribeSectorAI layout");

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
