/* game/roles/IPileRole.hpp - the pile role interface (RTTI IPileRole, vtable 0x5C3708), the base of the pile roles
   (CAnyWherePileRole, CBuildingSitePileRole, CDeliverPileRole, CProductionPileRole, CStoragePileRole, CTradePileRole).
   The role object is owned by a CPile (the role at +0x58 of the pile, see game/objects/CPile.hpp); the pile calls the role's
   slot 9 when it is constructed and the role's slot 19 when an owned role is freed.
   Layout: the vtable at +0x00 (the object has no vptr member, as in ISettlerRole), the word at +0x04 that the save
   (slot 1) writes and the load (0x41BE40) reads back. The derived pile roles add their own fields after it.
   Rebuilt here: slot 2 (0x41BF50, the family base, FamilyListStep), slot 4 (0x4193E0, the base step of the four normal pile
   classes), slot 5 (0x41BEF0, UnlistWhenEmpty), slot 6 (0x41BF20, ListWhenFlagged), slot 9 (0x41BFB0, the attach),
   slot 3 (0x41BF80, RemoveWhenEmpty), slot 14 (0x41C020, ReseatInCellList), slot 18 (0x419400) and slot 19 (0x419410,
   the scalar deleting destructor), and slot 1 (0x41BE90, Dump, the debug dump). The rest: see IPileRole.cpp. */
#ifndef S4R_IPILEROLE_HPP
#define S4R_IPILEROLE_HPP

#include "msvc6.h"

/* IPileRole.cpp */

namespace msvc6 {
class OStream;
}

namespace game {
namespace simulation {
class CPile;
}
namespace roles {

class IPileRole {
public:
    /* the vtable of the interface (RTTI IPileRole); the constructor 0x419490 and the deleting destructor store it */
    static constexpr uintptr_t kVtable = 0x005C3708;

    /* 0x4193E0 (thiscall, one argument; ret 4): virtual slot 4, the base step. The four normal pile classes use it
       unchanged (the step does nothing); the argument is not read. */
    void BaseStep(void *arg);

    /* 0x41BFB0 (thiscall, one argument: the pile; ret 4): virtual slot 9, the attach. The pile's constructor calls it
       with the pile (CPile::Construct); the interface does nothing with it. */
    void Attach(game::simulation::CPile *pile);

    /* 0x4193F0 (thiscall, one argument; ret 4; virtual slot 10): a no-op. The name is a guess. */
    void NoOpSlot10(int32_t unused);

    /* 0x4193A0 (thiscall, one argument; ret 4; virtual slot 7): a no-op. The name is a guess. */
    void NoOpSlot7(int32_t unused);
    /* 0x41C000 (thiscall, one argument; ret 4; virtual slot 16): a no-op. The name is a guess. */
    void NoOpSlot16(int32_t unused);
    void NoOpSlot12(int32_t first, int32_t second);
    void NoOpSlot17(int32_t unused);
    void NoOpSlot11(int32_t first, int32_t second);
    uint8_t Slot13Query(void *a, void *b);
    /* 0x41BFE0 (thiscall, two stack arguments: the pile and an unused value; ret 8; virtual slot 15 of IPileRole, also CBuildingSitePileRole
       and CDeliverPileRole): RemoveIfListed(pile, cell 0) (the pile leaves its cell list when listed), then 0x41A320 (thiscall, one
       argument 3, ret 4) on the pile. The eax of 0x41A320 is the result, unchanged. The name is a guess. */
    uint32_t Slot15(game::simulation::CPile *pile, uint32_t unused);
    /* 0x419400 (thiscall, two arguments; ret 8): virtual slot 18. Returns false (xor al, al); the two arguments are not
       read. Name not known: see UNCERTAIN in the report. */
    uint8_t Slot18Query(void *a, void *b);

    /* 0x41BF50 (thiscall, two stack arguments: the pile, an ignored value; ret 8): virtual slot 2, the family base of the pile
       roles (CProductionPileRole calls it first). When the pile is not in a cell list (field14 bit 0x40 clear) and its flag50
       is set, game::map::AddToCellList(pile, ignored, 0) runs. The role object itself is not read. The name is a guess. */
    void FamilyListStep(game::simulation::CPile *pile, uint32_t ignored);
    /* 0x41BF20 (thiscall, one stack argument: the pile; ret 4): virtual slot 6. The same guard as slot 2 (not listed, flag50 set),
       then game::map::AddToCellList(pile, 0, 0). The name is a guess. */
    void ListWhenFlagged(game::simulation::CPile *pile);
    /* 0x41BEF0 (thiscall, one stack argument: the pile; ret 4): virtual slot 5. When the pile is listed (field14 bit 0x40) and
       amountByte - byte46 is not positive, game::map::RemoveFromCellList(pile, 0, 0) runs. The name is a guess. */
    void UnlistWhenEmpty(game::simulation::CPile *pile);
    /* 0x41BF80 (thiscall, two stack arguments: the pile, an ignored value; ret 8): virtual slot 3. The same test as slot 5
       (listed, amountByte - byte46 not positive), then game::map::RemoveFromCellList(pile, ignored, 0). The name is a guess. */
    void RemoveWhenEmpty(game::simulation::CPile *pile, uint32_t ignored);
    /* 0x41C020 (thiscall, three stack arguments: the pile and two cells; ret 0xC): virtual slot 14. When the pile is listed
       (field14 bit 0x40), RemoveFromCellList(pile, -1, cellA) runs, then AddToCellList(pile, -1, cellB). The name is a guess. */
    void ReseatInCellList(game::simulation::CPile *pile, uint32_t cellA, uint32_t cellB);

    /* 0x419410 (thiscall, one argument: the flags byte; ret 4): virtual slot 19, the scalar deleting destructor. Stores
       the interface's vtable, then with bit 0 of the flags the block is freed through 0x5AFEF6 (the game's operator
       delete wrapper). Returns the object in eax. */
    IPileRole *ScalarDeleting(uint8_t flags);

    /* 0x4193D0, 0x419490, 0x419700 and 0x41C4D0 (thiscall, no arguments; ret 0): the base-part store of the interface.
       Each stores the vptr only; the four pile constructors (base parts of the derived pile roles) call them. */
    void SetVtableOnly();

    /* 0x41BE90 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. The stamp (0x408740: ' ', the
       slot 0 value, ' '), then ' ' 1 ' ', then ' ' and the word at +0x04 as an unsigned short and ' '. The derived pile roles
       call it first. The original leaves the stream in eax; no caller reads it. */
    void Dump(msvc6::OStream &os);

    /* +0x00: the vtable (kVtable); not a C++ member here, the layout of the original is kept */
    char     pad0[4];
    /* +0x04: a word of the role that the save (slot 1, 0x41BE90) writes as text and the load (0x41BE40) reads back;
       its meaning is not known, the name comes from those two functions */
    uint16_t savedWord;
};

static_assert(offsetof(IPileRole, savedWord) == 0x04, "savedWord");

}
}

/* the hook entries (thiscall) */
void CC_THISCALL S4R_IPileRole_BaseStep(game::roles::IPileRole *self, void *arg);
void CC_THISCALL S4R_IPileRole_Attach(game::roles::IPileRole *self, game::simulation::CPile *pile);
uint8_t CC_THISCALL S4R_IPileRole_Slot18Query(game::roles::IPileRole *self, void *a, void *b);
game::roles::IPileRole *CC_THISCALL S4R_IPileRole_ScalarDeleting(game::roles::IPileRole *self, uint8_t flags);
void CC_THISCALL S4R_IPileRole_SetVtableOnly(game::roles::IPileRole *self);
void CC_THISCALL S4R_IPileRole_Dump(game::roles::IPileRole *self, void *stream); /* 0x41BE90 */

void CC_THISCALL S4R_IPileRole_NoOpSlot7(game::roles::IPileRole *self, int32_t unused); /* 0x4193A0 */
void CC_THISCALL S4R_IPileRole_NoOpSlot10(game::roles::IPileRole *self, int32_t unused); /* 0x4193F0 */
void CC_THISCALL S4R_IPileRole_NoOpSlot16(game::roles::IPileRole *self, int32_t unused); /* 0x41C000 */
void CC_THISCALL S4R_IPileRole_NoOpSlot12(game::roles::IPileRole *self, int32_t first, int32_t second); /* 0x41BFC0 */
void CC_THISCALL S4R_IPileRole_NoOpSlot17(game::roles::IPileRole *self, int32_t unused); /* 0x41C010 */
void CC_THISCALL S4R_IPileRole_NoOpSlot11(game::roles::IPileRole *self, int32_t first, int32_t second); /* 0x4193C0 */
void CC_THISCALL S4R_IPileRole_FamilyListStep(game::roles::IPileRole *self, game::simulation::CPile *pile, uint32_t ignored); /* 0x41BF50 */
void CC_THISCALL S4R_IPileRole_ListWhenFlagged(game::roles::IPileRole *self, game::simulation::CPile *pile); /* 0x41BF20 */
void CC_THISCALL S4R_IPileRole_UnlistWhenEmpty(game::roles::IPileRole *self, game::simulation::CPile *pile); /* 0x41BEF0 */
void CC_THISCALL S4R_IPileRole_RemoveWhenEmpty(game::roles::IPileRole *self, game::simulation::CPile *pile, uint32_t ignored); /* 0x41BF80 */
void CC_THISCALL S4R_IPileRole_ReseatInCellList(game::roles::IPileRole *self, game::simulation::CPile *pile, uint32_t cellA, uint32_t cellB); /* 0x41C020 */
uint8_t CC_THISCALL S4R_IPileRole_Slot13Query(game::roles::IPileRole *self, void *a, void *b); /* 0x41BFD0 */
uint32_t CC_THISCALL S4R_IPileRole_Slot15(game::roles::IPileRole *self, game::simulation::CPile *pile, uint32_t unused); /* 0x41BFE0 */

#endif
