/* game/roles/IPileRole.hpp - IPileRole, the pile role interface (RTTI IPileRole; the original vtable 0x5C3708 is not used any more).
   The base of the pile roles: CAnyWherePileRole, CBuildingSitePileRole, CDeliverPileRole, CProductionPileRole, CStoragePileRole and
   CTradePileRole (game/roles/piles/).
   The role object is owned by a CPile (game/objects/CPile.hpp); the pile calls the role's Attach when the role is installed and the
   role's virtual destructor (slot 19) when an owned role is freed.
   Layout (as in the original, checked by the static_asserts): the vptr at +0x00 (the compiler's), the word at +0x04 that the save
   (Dump) writes and the load (LoadBase) reads back. The trade role's fields start at +0x08.
   The virtual slots are declared in the original's slot order, so a derived class's override sits in the slot of the same index, and
   exe code that still calls through a role's vptr finds the same entries. Slot 19 is the virtual destructor and is declared last.
   Slot names: TypeId, Dump and Attach are the same in every pile role. The other slots have different bodies in the classes, so
   they are named by their slot number (SlotN); each comment says what the base body does and what the classes do. */
#ifndef S4R_IPILEROLE_HPP
#define S4R_IPILEROLE_HPP

#include "msvc6.h"

/* IPileRole.cpp */

namespace io::stream { class TextReader; class TextWriter; }

namespace game {
namespace simulation {
class CPile;
}
namespace roles {

class IPileRole {
public:
    /* slot 0: the role's type id. Pure: each pile role returns its own type id global, so IPileRole is abstract. */
    virtual int TypeId() = 0;

    /* slot 1 (0x41BE90, the debug dump): the stamp (the shared 0x408740: ' ', the slot 0 value, ' '), then ' ' 1 ' ', then ' ' and
       the word at +0x04 as an unsigned short and ' '. The derived pile roles call it first. */
    virtual void Dump(io::stream::TextWriter &os);

    /* slot 2 (0x41BF50, the family base): when the pile is not in a cell list (field14 bit 0x40 clear) and its flag50 is set,
       game::map::AddToCellList(pile, value, 0) runs. The any-where and storage roles use it; the others override it. */
    virtual void Slot2(game::simulation::CPile *pile, uint32_t value);

    /* slot 3 (0x41BF80, RemoveWhenEmpty): when the pile is listed (field14 bit 0x40) and amountByte - claimedItemCount is not
       positive, game::map::RemoveFromCellList(pile, value, 0) runs. The any-where and storage roles use it. */
    virtual void Slot3(game::simulation::CPile *pile, uint32_t value);

    /* slot 4 (0x4193E0, the base step): no work. The any-where role overrides it with CPileManager::KillPile of the pile's id; the trade
       role overrides it with its step. */
    virtual void Slot4(game::simulation::CPile *pile);

    /* slot 5 (0x41BEF0, UnlistWhenEmpty): when the pile is listed (field14 bit 0x40) and amountByte - claimedItemCount is not positive,
       game::map::RemoveFromCellList(pile, 0, 0) runs. The trade role overrides it. */
    virtual void Slot5(game::simulation::CPile *pile);

    /* slot 6 (0x41BF20, ListWhenFlagged): when the pile is not listed and flag50 is set, game::map::AddToCellList(pile, 0, 0) runs.
       The trade role overrides it. */
    virtual void Slot6(game::simulation::CPile *pile);

    /* slot 7: no work. The trade role overrides it (its counter goes down). */
    virtual void Slot7(game::simulation::CPile *pile);

    /* slot 8: no work. The any-where and trade roles override it (the trade role's counter goes up). */
    virtual void Slot8(game::simulation::CPile *pile);

    /* slot 9 (0x41BFB0, the attach): no work; returns the pile (the value the pile's ReplaceRole returns). Every pile role overrides it
       with its setup of the pile's role type and flags. */
    virtual uint32_t Attach(game::simulation::CPile *pile);

    /* slot 10 (0x4193F0): no work. The any-where, deliver, production and trade roles override it (their step of the tick). */
    virtual void Slot10(game::simulation::CPile *pile);

    /* slot 11 (0x4193C0): no work. The production role overrides it (it halves the int the pointer points to). */
    virtual void Slot11(game::simulation::CPile *pile, int32_t *counter);

    /* slot 12 (0x41BFC0): no work. The any-where and trade roles override it. */
    virtual void Slot12(game::simulation::CPile *pile, int32_t value);

    /* slot 13 (0x41BFD0): no work; returns 0. The any-where and trade roles override it. */
    virtual uint8_t Slot13(game::simulation::CPile *pile, int32_t value);

    /* slot 14 (0x41C020, ReseatInCellList): when the pile is listed (field14 bit 0x40), RemoveFromCellList(pile, -1, cellA) runs, then
       AddToCellList(pile, -1, cellB). The trade role calls it and then does its own step. */
    virtual void Slot14(game::simulation::CPile *pile, uint32_t cellA, uint32_t cellB);

    /* slot 15 (0x41BFE0): RemoveIfListed(pile, 0), then the pile's ReplaceRole with 3 (0x41A320); returns its result. The any-where role
       overrides it with no work; the trade role overrides it with its own step. */
    virtual uint32_t Slot15(game::simulation::CPile *pile, uint32_t id);

    /* slot 16 (0x41C000): no work. The any-where, building site, deliver and trade roles override it. */
    virtual void Slot16(game::simulation::CPile *pile);

    /* slot 17 (0x41C010): no work. The any-where, building site, deliver and trade roles override it. */
    virtual void Slot17(game::simulation::CPile *pile);

    /* slot 18 (0x419400): returns 0; the value is not read. The any-where role (the pile's kind change) and the trade role override it;
       the priest's goods conversion asks it through CallSlot18Query. */
    virtual uint8_t Slot18(game::simulation::CPile *pile, uint32_t value);

    /* slot 19: the virtual destructor, the scalar deleting destructor of the class. Declared last, so it is the last slot. */
    virtual ~IPileRole() {}

    /* the load of the base part (0x41BE40): reads the version (an unsigned int, must be 1; else the invalid-map exception) and the word at
       +0x04. The pile role's stream constructor calls it first. Returns this. */
    IPileRole *LoadBase(io::stream::TextReader &stream);

    /* The pile's calls. Each goes through the virtual slot, so the derived overrides run. The Call prefix keeps them apart from the
       slots; the argument and result types are those of the call sites (CPile.cpp, CEcoSector.cpp, the priest's goods conversion). */
    void CallDump(void *stream) { Dump(*static_cast<io::stream::TextWriter *>(stream)); }
    void CallFamilyListStep(game::simulation::CPile *pile, int count) { Slot2(pile, static_cast<uint32_t>(count)); }
    void CallRemoveWhenEmpty(game::simulation::CPile *pile, int ignored) { Slot3(pile, static_cast<uint32_t>(ignored)); }
    void CallBaseStep(game::simulation::CPile *pile) { Slot4(pile); }
    void CallUnlistWhenEmpty(game::simulation::CPile *pile) { Slot5(pile); }
    void CallListWhenFlagged(game::simulation::CPile *pile) { Slot6(pile); }
    void CallNoOpSlot7(game::simulation::CPile *pile) { Slot7(pile); }
    void CallNoOpSlot8(game::simulation::CPile *pile) { Slot8(pile); }
    uint32_t CallAttach(game::simulation::CPile *pile) { return Attach(pile); }
    void CallNoOpSlot10(game::simulation::CPile *pile) { Slot10(pile); }
    void CallNoOpSlot11(game::simulation::CPile *pile, uint32_t *distance)
    {
        Slot11(pile, reinterpret_cast<int32_t *>(distance));
    }
    void CallNoOpSlot12(game::simulation::CPile *pile, int sector) { Slot12(pile, sector); }
    void CallSlot13Query(game::simulation::CPile *pile, int sector) { Slot13(pile, sector); }
    void CallReseatInCellList(game::simulation::CPile *pile, int from, int to)
    {
        Slot14(pile, static_cast<uint32_t>(from), static_cast<uint32_t>(to));
    }
    void CallSlot15(game::simulation::CPile *pile, int value) { Slot15(pile, static_cast<uint32_t>(value)); }
    void CallNoOpSlot16(game::simulation::CPile *pile) { Slot16(pile); }
    void CallNoOpSlot17(game::simulation::CPile *pile) { Slot17(pile); }
    /* slot 18: the priest's goods conversion asks whether the pile may take the good; the result is a byte */
    uint8_t CallSlot18Query(void *pile, uint32_t good) { return Slot18(static_cast<game::simulation::CPile *>(pile), good); }
    /* the scalar deleting call: bit 0 of the flags frees the block (every caller passes 1). The virtual destructor runs first, as the
       original's slot 19 does. */
    void CallScalarDeleting(uint32_t flags)
    {
        if ((flags & 1) != 0)
            delete this;
    }

    /* +0x00 is the vptr (the compiler's). +0x04: the word that the save (Dump) writes and the load (LoadBase) reads back; its meaning is
       not known, the name comes from those two functions. */
    uint16_t savedWord;
};

static_assert(sizeof(IPileRole) == 0x08, "the pile role base is 8 bytes (the vptr and the word at +0x04)");
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(IPileRole, savedWord) == 0x04, "savedWord");
#pragma clang diagnostic pop

}
}

/* the hook entries (thiscall): the base's own bodies, called by their exe addresses; each calls the base body qualified */
void CC_THISCALL S4R_IPileRole_BaseStep(game::roles::IPileRole *self, game::simulation::CPile *pile);                                      /* 0x4193E0 */
uint32_t CC_THISCALL S4R_IPileRole_Attach(game::roles::IPileRole *self, game::simulation::CPile *pile);                                   /* 0x41BFB0 */
uint8_t CC_THISCALL S4R_IPileRole_Slot18Query(game::roles::IPileRole *self, void *pile, void *value);                                     /* 0x419400 */
game::roles::IPileRole *CC_THISCALL S4R_IPileRole_ScalarDeleting(game::roles::IPileRole *self, uint8_t flags);                             /* 0x419410 */
void CC_THISCALL S4R_IPileRole_Dump(game::roles::IPileRole *self, void *stream);                                                          /* 0x41BE90 */
game::roles::IPileRole *CC_THISCALL S4R_IPileRole_LoadBase(game::roles::IPileRole *self, void *stream);                                   /* 0x41BE40 (ret 4; returns this) */
void CC_THISCALL S4R_IPileRole_NoOpSlot10(game::roles::IPileRole *self, game::simulation::CPile *pile);                                   /* 0x4193F0 */
void CC_THISCALL S4R_IPileRole_NoOpSlot16(game::roles::IPileRole *self, game::simulation::CPile *pile);                                   /* 0x41C000 */
void CC_THISCALL S4R_IPileRole_NoOpSlot17(game::roles::IPileRole *self, game::simulation::CPile *pile);                                   /* 0x41C010 */
void CC_THISCALL S4R_IPileRole_NoOpSlot12(game::roles::IPileRole *self, game::simulation::CPile *pile, int32_t value);                    /* 0x41BFC0 */
void CC_THISCALL S4R_IPileRole_NoOpSlot11(game::roles::IPileRole *self, game::simulation::CPile *pile, int32_t *counter);                 /* 0x4193C0 */
uint8_t CC_THISCALL S4R_IPileRole_Slot13Query(game::roles::IPileRole *self, game::simulation::CPile *pile, int32_t value);               /* 0x41BFD0 */
uint32_t CC_THISCALL S4R_IPileRole_Slot15(game::roles::IPileRole *self, game::simulation::CPile *pile, uint32_t id);                     /* 0x41BFE0 */
void CC_THISCALL S4R_IPileRole_FamilyListStep(game::roles::IPileRole *self, game::simulation::CPile *pile, uint32_t value);              /* 0x41BF50 */
void CC_THISCALL S4R_IPileRole_ListWhenFlagged(game::roles::IPileRole *self, game::simulation::CPile *pile);                              /* 0x41BF20 */
void CC_THISCALL S4R_IPileRole_UnlistWhenEmpty(game::roles::IPileRole *self, game::simulation::CPile *pile);                              /* 0x41BEF0 */
void CC_THISCALL S4R_IPileRole_RemoveWhenEmpty(game::roles::IPileRole *self, game::simulation::CPile *pile, uint32_t value);              /* 0x41BF80 */
void CC_THISCALL S4R_IPileRole_ReseatInCellList(game::roles::IPileRole *self, game::simulation::CPile *pile, uint32_t cellA, uint32_t cellB); /* 0x41C020 */

#endif
