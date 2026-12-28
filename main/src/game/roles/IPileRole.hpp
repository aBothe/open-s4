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
class IStream;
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
    static inline const uintptr_t kVtable = EXE_ADDRESS(0x005C3708);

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
    /* virtual slot 18 (thiscall, two arguments: the pile and a good; ret 8; al): the priest's goods conversion asks the
       pile's role whether the pile may take the good */
    uint8_t CallSlot18Query(void *pile, uint32_t good)
    {
        return reinterpret_cast<uint8_t (CC_THISCALL *)(void *, void *, uint32_t)>(VFUNC(this, 18))(this, pile, good);
    }

    /* 0x41BF50 (thiscall, two stack arguments: the pile, an ignored value; ret 8): virtual slot 2, the family base of the pile
       roles (CProductionPileRole calls it first). When the pile is not in a cell list (field14 bit 0x40 clear) and its flag50
       is set, game::map::AddToCellList(pile, ignored, 0) runs. The role object itself is not read. The name is a guess. */
    void FamilyListStep(game::simulation::CPile *pile, uint32_t ignored);
    /* 0x41BF20 (thiscall, one stack argument: the pile; ret 4): virtual slot 6. The same guard as slot 2 (not listed, flag50 set),
       then game::map::AddToCellList(pile, 0, 0). The name is a guess. */
    void ListWhenFlagged(game::simulation::CPile *pile);
    /* 0x41BEF0 (thiscall, one stack argument: the pile; ret 4): virtual slot 5. When the pile is listed (field14 bit 0x40) and
       amountByte - claimedItemCount is not positive, game::map::RemoveFromCellList(pile, 0, 0) runs. The name is a guess. */
    void UnlistWhenEmpty(game::simulation::CPile *pile);
    /* 0x41BF80 (thiscall, two stack arguments: the pile, an ignored value; ret 8): virtual slot 3. The same test as slot 5
       (listed, amountByte - claimedItemCount not positive), then game::map::RemoveFromCellList(pile, ignored, 0). The name is a guess. */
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

    /* 0x41BE40 (thiscall, one argument: the stream; ret 4; returns this): the base part of the load. The vptr (0x5C3708) is
       stored first; then the version (an unsigned int, must be 1; else the invalid-map exception) and the word at +0x04. The
       pile role constructors (ConstructForLoad) call it first. */
    IPileRole *LoadBase(msvc6::IStream &stream);

    /* 0x41BE90 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. The stamp (0x408740: ' ', the
       slot 0 value, ' '), then ' ' 1 ' ', then ' ' and the word at +0x04 as an unsigned short and ' '. The derived pile roles
       call it first. The original leaves the stream in eax; no caller reads it. */
    void Dump(msvc6::OStream &os);

    /* Virtual dispatch of the slots. Each calls the slot through VFUNC(this, n), so the subclass overrides run (never a
       direct call to the bodies above). Named by the hook method of the slot (the Call prefix keeps them apart from the
       bodies of the same name). The argument and result types are those of the call sites. */

    /* vtable slot 1 (Dump) */
    void CallDump(void *stream) { ((void (CC_THISCALL *)(void *, void *))VFUNC(this, 1))(this, stream); }
    /* vtable slot 2 (FamilyListStep) */
    void CallFamilyListStep(game::simulation::CPile *pile, int count)
    {
        ((void (CC_THISCALL *)(void *, game::simulation::CPile *, int))VFUNC(this, 2))(this, pile, count);
    }
    /* vtable slot 3 (RemoveWhenEmpty) */
    void CallRemoveWhenEmpty(game::simulation::CPile *pile, int ignored)
    {
        ((void (CC_THISCALL *)(void *, game::simulation::CPile *, int))VFUNC(this, 3))(this, pile, ignored);
    }
    /* vtable slot 4 (BaseStep) */
    void CallBaseStep(game::simulation::CPile *pile) { ((void (CC_THISCALL *)(void *, game::simulation::CPile *))VFUNC(this, 4))(this, pile); }
    /* vtable slot 5 (UnlistWhenEmpty) */
    void CallUnlistWhenEmpty(game::simulation::CPile *pile)
    {
        ((void (CC_THISCALL *)(void *, game::simulation::CPile *))VFUNC(this, 5))(this, pile);
    }
    /* vtable slot 6 (ListWhenFlagged) */
    void CallListWhenFlagged(game::simulation::CPile *pile)
    {
        ((void (CC_THISCALL *)(void *, game::simulation::CPile *))VFUNC(this, 6))(this, pile);
    }
    /* vtable slot 7 (NoOpSlot7) */
    void CallNoOpSlot7(game::simulation::CPile *pile) { ((void (CC_THISCALL *)(void *, game::simulation::CPile *))VFUNC(this, 7))(this, pile); }
    /* vtable slot 8 (NoOpSlot8, CAnyWherePileRole) */
    void CallNoOpSlot8(game::simulation::CPile *pile) { ((void (CC_THISCALL *)(void *, game::simulation::CPile *))VFUNC(this, 8))(this, pile); }
    /* vtable slot 9 (Attach); the result is eax (the call sites that do not use it ignore it) */
    uint32_t CallAttach(game::simulation::CPile *pile)
    {
        return ((uint32_t (CC_THISCALL *)(void *, game::simulation::CPile *))VFUNC(this, 9))(this, pile);
    }
    /* vtable slot 10 (NoOpSlot10 in the base; the step of the tick in the normal pile roles) */
    void CallNoOpSlot10(game::simulation::CPile *pile)
    {
        ((void (CC_THISCALL *)(void *, game::simulation::CPile *))VFUNC(this, 10))(this, pile);
    }
    /* vtable slot 11 (NoOpSlot11; the distance pointer may be changed by an override) */
    void CallNoOpSlot11(game::simulation::CPile *pile, uint32_t *distance)
    {
        ((void (CC_THISCALL *)(void *, game::simulation::CPile *, uint32_t *))VFUNC(this, 11))(this, pile, distance);
    }
    /* vtable slot 12 (NoOpSlot12) */
    void CallNoOpSlot12(game::simulation::CPile *pile, int sector)
    {
        ((void (CC_THISCALL *)(void *, game::simulation::CPile *, int))VFUNC(this, 12))(this, pile, sector);
    }
    /* vtable slot 13 (Slot13Query) */
    void CallSlot13Query(game::simulation::CPile *pile, int sector)
    {
        ((void (CC_THISCALL *)(void *, game::simulation::CPile *, int))VFUNC(this, 13))(this, pile, sector);
    }
    /* vtable slot 14 (ReseatInCellList) */
    void CallReseatInCellList(game::simulation::CPile *pile, int from, int to)
    {
        ((void (CC_THISCALL *)(void *, game::simulation::CPile *, int, int))VFUNC(this, 14))(this, pile, from, to);
    }
    /* vtable slot 15 (Slot15) */
    void CallSlot15(game::simulation::CPile *pile, int value)
    {
        ((void (CC_THISCALL *)(void *, game::simulation::CPile *, int))VFUNC(this, 15))(this, pile, value);
    }
    /* vtable slot 16 (NoOpSlot16) */
    void CallNoOpSlot16(game::simulation::CPile *pile) { ((void (CC_THISCALL *)(void *, game::simulation::CPile *))VFUNC(this, 16))(this, pile); }
    /* vtable slot 17 (NoOpSlot17) */
    void CallNoOpSlot17(game::simulation::CPile *pile) { ((void (CC_THISCALL *)(void *, game::simulation::CPile *))VFUNC(this, 17))(this, pile); }
    /* vtable slot 19 (ScalarDeleting); the flags are the unsigned word the call sites pass (1 frees the block) */
    void CallScalarDeleting(uint32_t flags) { ((void (CC_THISCALL *)(void *, uint32_t))VFUNC(this, 19))(this, flags); }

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
game::roles::IPileRole *CC_THISCALL S4R_IPileRole_LoadBase(game::roles::IPileRole *self, void *stream); /* 0x41BE40 (ret 4; returns this) */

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
