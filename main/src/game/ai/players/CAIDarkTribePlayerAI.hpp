/* game/ai/CAIDarkTribePlayerAI.hpp - CAIDarkTribePlayerAI (vtable 0x5F6A90): the AI of one dark tribe player. Its Load and Save
   call the base CAIPlayerAI's (0x50D520 and 0x50D5E0, left original) on the same object, then read or write two dwords
   (+0x2A8 and +0x2AC), and a list: a count (+0x44) and object pointers from +0x48. The Load makes one list object with the
   factory 0x5103A0 (cdecl: the secondary base at this-4 and the first dword, +0x2A8) and loads it through its vtable +0x14;
   the Save writes only the first list object (through its vtable +0x18). Rebuilt: Load (slot 0, 0x50D790) and Save (slot 1,
   0x50D840), both stdcall with the object and the stream (ret 8). The base's and the list object's own code stays original.
   The inheritance is not settled (the same open question as CAINormalPlayerAI.hpp). Namespace game::ai. */
#ifndef S4R_CAIDARKTRIBEPLAYERAI_HPP
#define S4R_CAIDARKTRIBEPLAYERAI_HPP

#include "msvc6.h"

namespace io::stream {
class CMemStream;
}

namespace game::ai::players {
class CAIDarkTribePlayerAI {
public:
    /* the logic of the hook entries below (each S4R_ function is a thunk to its member) */
    void Load(io::stream::CMemStream &stream);                                             /* 0x50D790 (slot 0), ret 8 */
    void Save(io::stream::CMemStream &stream);                                             /* 0x50D840 (slot 1), ret 8 */

    uint32_t vptr;          /* +0x00: the vtable 0x5F6A90 */
    uint8_t  base04[0x40];  /* +0x04: the base's fields as far as the rebuilt code does not use them */
    int32_t  count;         /* +0x44: the number of list objects */
    void    *items[0x20];   /* +0x48: the list objects (the Save reads only the first; the capacity is not known) */
    uint8_t  pad0C8[0x2A8 - 0xC8];
    uint32_t value2A8;      /* +0x2A8: the first dword read by Load (the factory's argument, and the list's gate on Save) */
    uint32_t value2AC;      /* +0x2AC: the second dword read by Load and written by Save */
};
}

static_assert(offsetof(game::ai::players::CAIDarkTribePlayerAI, vptr) == 0x00, "CAIDarkTribePlayerAI layout");
static_assert(offsetof(game::ai::players::CAIDarkTribePlayerAI, count) == 0x44, "CAIDarkTribePlayerAI layout");
static_assert(offsetof(game::ai::players::CAIDarkTribePlayerAI, items) == 0x48, "CAIDarkTribePlayerAI layout");
static_assert(offsetof(game::ai::players::CAIDarkTribePlayerAI, value2A8) == 0x2A8, "CAIDarkTribePlayerAI layout");
static_assert(offsetof(game::ai::players::CAIDarkTribePlayerAI, value2AC) == 0x2AC, "CAIDarkTribePlayerAI layout");

/* hook entry points (the rebuilt code of CAIDarkTribePlayerAI.cpp; stdcall with the object and the stream, ret 8) */
void CC_STDCALL S4R_CAIDarkTribePlayerAI_Load(game::ai::players::CAIDarkTribePlayerAI *self, io::stream::CMemStream *stream); /* 0x50D790 (slot 0) */
void CC_STDCALL S4R_CAIDarkTribePlayerAI_Save(game::ai::players::CAIDarkTribePlayerAI *self, io::stream::CMemStream *stream); /* 0x50D840 (slot 1) */

#endif
