/* game/ai/CAINormalPlayerAI.hpp - CAINormalPlayerAI (vtable 0x5F6B80): the normal AI of one player. Its Load and Save call the
   base CAIPlayerAI's (0x50D520 and 0x50D5E0) and then handle a list of objects: a count (+0x44) and the object pointers from
   +0x48. Each listed object is made by the factory 0x510330 (cdecl: the secondary base at this-4 and a flag, 0) and loaded or
   saved through its own vtable. Rebuilt: Load (slot 0, 0x50DBA0) and Save (slot 1, 0x50DC40), both stdcall with the object and
   the stream (ret 8). The base's and the list objects' own code stays original. The size of the object and the capacity of the
   list are not known, so only the offsets used by the rebuilt code are declared. Load and Save run on the secondary base, 4 bytes into the object: their +0x44 and +0x48 are
   the primary object's +0x48 and +0x4C, the base CAIPlayerAI's listCount and list (AddChainSectors, 0x50CCE0, uses those). Namespace game::ai. */
#ifndef S4R_CAINORMALPLAYERAI_HPP
#define S4R_CAINORMALPLAYERAI_HPP

#include "msvc6.h"

namespace io::stream {
class CMemStream;
}

namespace game::ai::players {
class CAINormalPlayerAI {
public:
    /* the logic of the hook entries below (each S4R_ function is a thunk to its member) */
    void Load(io::stream::CMemStream &stream);                                             /* 0x50DBA0 (slot 0), ret 8 */
    void Save(io::stream::CMemStream &stream);                                             /* 0x50DC40 (slot 1), ret 8 */
    /* slot 5 (0x50DCB0, thiscall, ret 0): the base's no-op CAIPlayerAI::NoOpSlot5 (0x50D510), then the helpers 0x50D380 and
     * 0x50CCE0 (AddChainSectors), each on this. */
    void Slot5();
    /* 0x50CCE0 (thiscall, no arguments; ret 0; not virtual): the chain-sector helper of slot 5. Up to eight sectors of the player:
     * for the building chain kinds 0x30, 0x2F and 0x2E, each cell the cursor reports whose record low word (0x5080F0) is not the
     * sectorNumber of a listed sector gets a new sector (0x510330) at the end of the list. Uses the base's listCount (+0x48) and
     * list (+0x4C). */
    void AddChainSectors();

    uint32_t vptr;          /* +0x00: the vtable 0x5F6B80 (the derived class's; the base's own vptr is the same field) */
    uint8_t  base04[0x40];  /* +0x04: the base CAIPlayerAI's fields and the sub-objects (their layout is not known here) */
    int32_t  count;         /* +0x44: the number of list objects */
    void    *items[0x20];   /* +0x48: the list objects (count entries; the capacity is not known) */

    /* 0x50DB70 (thiscall, ecx = the object, one stack argument: the player; ret 4; returns the object in eax): Construct. Runs the
     * base constructor 0x50C910 with the player and flag 0, then sets the primary vptr 0x5F6B8C (+0) and the secondary vptr 0x5F6B80
     * (+4). Called by CAIPlayerAI::Create for the races other than 3. */
    static void *Construct(void *object, int32_t player);
};
}

static_assert(offsetof(game::ai::players::CAINormalPlayerAI, vptr) == 0x00, "CAINormalPlayerAI layout");
static_assert(offsetof(game::ai::players::CAINormalPlayerAI, count) == 0x44, "CAINormalPlayerAI layout");
static_assert(offsetof(game::ai::players::CAINormalPlayerAI, items) == 0x48, "CAINormalPlayerAI layout");

/* hook entry points (the rebuilt code of CAINormalPlayerAI.cpp; stdcall with the object and the stream, ret 8) */
void CC_STDCALL S4R_CAINormalPlayerAI_Load(game::ai::players::CAINormalPlayerAI *self, io::stream::CMemStream *stream); /* 0x50DBA0 (slot 0) */
void *CC_THISCALL S4R_CAINormalPlayerAI_Construct(void *object, int32_t player);                                        /* 0x50DB70 (thiscall, ret 4; eax) */
void CC_THISCALL S4R_CAINormalPlayerAI_AddChainSectors(game::ai::players::CAINormalPlayerAI *self); /* 0x50CCE0 (thiscall, ret 0) */
void CC_STDCALL S4R_CAINormalPlayerAI_Save(game::ai::players::CAINormalPlayerAI *self, io::stream::CMemStream *stream); /* 0x50DC40 (slot 1) */
void CC_THISCALL S4R_CAINormalPlayerAI_Slot5(game::ai::players::CAINormalPlayerAI *self);                              /* 0x50DCB0 (slot 5, ret 0) */

#endif
