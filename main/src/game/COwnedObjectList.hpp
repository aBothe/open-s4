/* game/COwnedObjectList.hpp - COwnedObjectList (namespace game; the name is a guess from the job): a vector of owned,
 * polymorphic element pointers with a name. It is the primary base of an unnamed class of S4_Main.exe; there is no RTTI name.
 * The base destructor 0x58F740 deletes every element and destroys the name, so the elements are owned by the list.
 *
 * Layout, from the functions below and the base constructor 0x58F6E0 (the constructors and destructors are not ported):
 *   +0x00 vtable (0x604D18 for this base; the derived vtables 0x604D30 and 0x604D48 are not mapped)
 *   +0x04 name: MsvcString (16 bytes; the base constructor 0x58EF50 builds it from its argument)
 *   +0x14 owner: the list the constructor is given
 *   +0x18 flag byte (the base constructor stores its argument here)
 *   +0x1C begin: first slot of the element vector (void *)
 *   +0x20 end: one past the last slot
 *   +0x24 capacity end (zeroed by the constructor; the functions below do not use it)
 *   +0x28 unknown (zeroed by the constructor)
 *
 * Elements are object pointers stored in the slots. Their vtable is used as follows (guesses from the calls):
 *   slot 0: the deleting destructor, called with flags 1 (EraseAt)
 *   slot 3: a match predicate, thiscall with one argument, bool result (FindVirtual, FindNamed)
 *   the name (MsvcString) of an element is at element +4 (FindNamed compares it with a C string)
 *
 * Iterators are slot addresses (void **). A position is a void ** variable holding an iterator (void ***).
 * Ported here: 0x58F720 (the deleting destructor of the base), 0x590300, 0x590050, 0x590090, 0x5901F0, 0x590290 and the copies
 * 0x590340 and 0x5903E0 (identical code, so the copies share the member). Not ported: 0x590490, 0x590740, 0x5904B0 (constructors
 * and destructors of the derived classes; they call the base constructors and destructors 0x58F6E0, 0x58EF50, 0x58F740, which are
 * still original) and 0x5904D0 (a forwarder in the derived vtable 0x604D30, slot 1, which calls that vtable's slot 2). The
 * derived vtable 0x604D30 (the destructor 0x58C4B0 is a jump to 0x58F740) has no class name, so its members stay unported.
 * The vtable 0x604D48 belongs to another class (its destructor base is 0x58F0B0, vtable 0x604CE8), not to this family.
 */
#ifndef S4R_GAME_COWNEDOBJECTLIST_HPP
#define S4R_GAME_COWNEDOBJECTLIST_HPP

#include "msvc6.h"

namespace game {

class COwnedObjectList {
public:
    /* 0x58F720 (thiscall, one stack argument (the flags); ret 4): the deleting destructor of this base class (vtable 0x604D18
     * slot 0). Calls the destructor body DestroyBody (0x58F740), then operator delete when bit 0 of flags is set.
     * Returns the object in eax. */
    COwnedObjectList *DeletingDestructor(uint32_t flags);

    /* 0x58F6E0 (thiscall, two stack arguments: the owner, the source; ret 8; returns this): the base constructor. The name part
     * 0x58EF50 runs first, then the flag (the low byte of the source, +0x18), the slots are zeroed and the vtable 0x604D18 is written. */
    COwnedObjectList *Construct(COwnedObjectList *owner, const msvc6::MsvcString *source);

    /* 0x58F740 (thiscall, no arguments; ret 0): the destructor body (elements deleted, slot buffer freed, name part 0x58F0B0). */
    void DestroyBody();

    /* 0x590300 (thiscall, two stack arguments (the value, the position); ret 8). Walks from the position to the end and
     * returns true at the first slot whose element equals value; the position stays on that slot. When nothing matches the
     * position is left at the end and the result is false. */
    bool FindValue(void *value, void ***position);

    /* 0x58F860 (thiscall, one stack argument: the target; ret 4): for each element from begin to end, the element's slot 4 is
     * called with the target, and the result is handed to the target's push (0x58F8A0). Guessed name: the meaning of the target is not settled. */
    void PushResultsTo(void *target);

    /* 0x590050 (thiscall, one stack argument (the iterator, by value); ret 4). Deletes the element in the slot (slot 0 with
     * flags 1, when it is not null), moves the slots behind it one step back and drops the end by one slot. */
    void EraseAt(void **slot);

    /* 0x590090 (thiscall, one stack argument (the object); ret 4). Erases the first slot that holds the object: FindValue from
     * begin, then EraseAt on the found iterator. Nothing happens when the object is not in the list. */
    void Remove(void *object);

    /* 0x5901F0 and 0x590340 (thiscall, two stack arguments (the argument, the position); ret 8). From the position on, calls
     * the element's slot 3 with the argument and stops at the first element whose answer is true. The position moves on
     * with the walk and stays on the match. */
    bool FindVirtual(void *argument, void ***position);

    /* 0x590290 and 0x5903E0 (thiscall, three stack arguments (the name, the argument, the position); ret 0xC). From the
     * position on: an element matches when its name (MsvcString at element +4) equals the C string name and then its slot 3
     * answers true for the argument. */
    bool FindNamed(const char *name, void *argument, void ***position);

    /* 0x5A1A50 (thiscall, one stack argument: the argument passed to each element; ret 4; returns eax = the end slot
     * read after the last element call, or the end when the list is empty). For each element from begin to end, its
     * virtual slot 5 is called with the argument (the slot is a guess: it writes the element, as the XML writer uses it). */
    void **CallElementsSlot5(void *argument);

    /* 0x58F8A0 in the exe: the element is appended to the vector (+0x18); when its slot 3 answers false for 3, reserved28
       is cleared. */
    void Append(void *element);

    /* 0x590170 in the exe: the element of the match number `index` of FindNamed(name, argument), counted from 0; when there
       are fewer matches, the dword at 0xA32A60. */
    uint32_t NamedElement(const char *name, int32_t index, void *argument);
    /* 0xA32A60: what NamedElement answers without a match; a start-up initialiser sets it */
    static uint32_t &NoneToken() { static uint32_t token; return token; }

    void *vtable;                       /* +0x00 */
    msvc6::MsvcString name;             /* +0x04 */
    COwnedObjectList *owner;            /* +0x14 */
    uint8_t flag;                       /* +0x18 */
    void **begin;                       /* +0x1C */
    void **end;                         /* +0x20 */
    void **capacityEnd;                 /* +0x24 */
    uint32_t reserved28;                /* +0x28 */
};

static_assert(offsetof(COwnedObjectList, name) == 0x04, "name");
static_assert(offsetof(COwnedObjectList, flag) == 0x18, "flag");
static_assert(offsetof(COwnedObjectList, begin) == 0x1C, "begin");
static_assert(offsetof(COwnedObjectList, end) == 0x20, "end");
static_assert(offsetof(COwnedObjectList, capacityEnd) == 0x24, "capacityEnd");

} /* namespace game */

/* Hook entry points (thiscall; the stack arguments are as in the original, the callee pops them). */
game::COwnedObjectList *CC_THISCALL S4R_COwnedObjectList_DeletingDestructor(game::COwnedObjectList *self, uint32_t flags); /* 0x58F720 */
game::COwnedObjectList *CC_THISCALL S4R_COwnedObjectList_Construct(game::COwnedObjectList *self, game::COwnedObjectList *owner,
                                                                   const msvc6::MsvcString *source); /* 0x58F6E0; ret 8 */
void CC_THISCALL S4R_COwnedObjectList_DestroyBody(game::COwnedObjectList *self);                     /* 0x58F740; ret 0 */
bool CC_THISCALL S4R_COwnedObjectList_FindValue(game::COwnedObjectList *self, void *value, void ***position);      /* 0x590300 */
void CC_THISCALL S4R_COwnedObjectList_PushResultsTo(game::COwnedObjectList *self, void *target); /* 0x58F860; ret 4 */
void CC_THISCALL S4R_COwnedObjectList_EraseAt(game::COwnedObjectList *self, void **slot);                           /* 0x590050 */
void CC_THISCALL S4R_COwnedObjectList_Remove(game::COwnedObjectList *self, void *object);                           /* 0x590090 */
bool CC_THISCALL S4R_COwnedObjectList_FindVirtual(game::COwnedObjectList *self, void *argument, void ***position);  /* 0x5901F0 */
bool CC_THISCALL S4R_COwnedObjectList_FindVirtualCopy(game::COwnedObjectList *self, void *argument, void ***position); /* 0x590340 */
bool CC_THISCALL S4R_COwnedObjectList_FindNamed(game::COwnedObjectList *self, const char *name, void *argument,
                                                void ***position);                                                  /* 0x590290 */
bool CC_THISCALL S4R_COwnedObjectList_FindNamedCopy(game::COwnedObjectList *self, const char *name, void *argument,
                                                    void ***position);                                              /* 0x5903E0 */
void **CC_THISCALL S4R_COwnedObjectList_CallElementsSlot5(game::COwnedObjectList *self, void *argument); /* 0x5A1A50; ret 4; returns eax */

#endif
