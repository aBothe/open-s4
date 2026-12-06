/* game/CEcoSector.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CECOSECTOR_HPP
#define S4R_CECOSECTOR_HPP

#include "msvc6.h"

/* ecosector.cpp */

/* CEcoSector (RTTI, vtable 0x5D6BBC): one eco sector; the objects by id are at 0x7798A4. Only the
   members the rebuilt code uses are named. Settlers that belong to a sector hang in a doubly linked
   list per slot (slotHead[n] = first id), linked through the objects' +0x28 (previous id) and +0x2A (next id);
   the object's +0xC is its slot and bit 0x40 of its +0x14 marks it as listed. */
class CEcoSector {
public:
    int  FirstId(int slot);              /* 0x49a7c0 */
    void Push(int slot, unsigned id);    /* 0x49a730: put object id at the front of the slot */
    void Remove(unsigned id);            /* 0x49a7e0: unlink object id from its slot */

    char     pad0[0x12];
    uint8_t  owner;                      /* +0x12: the player */
    char     pad13[0xAA - 0x13];
    uint16_t slotHead[1];                /* +0xAA: first id per slot (more than the slots 0 and 1 exist) */
};

/* node of the std::list in the iterator below */
struct SEcoListNode { SEcoListNode *next, *prev; uint16_t value; };

/* the iterator over a player's sectors, 0x90 bytes each from 0x7D1BF0: a std::list<unsigned short> of
   sector ids with a cursor */
class CEcoSectorIterator {
public:
    void Reset(); /* 0x4b8b70 */
    int  Next();  /* 0x4b8b80: the next sector id; 0 at the end, which also rewinds */

    char          pad0[0x84];
    SEcoListNode *head;                  /* +0x84: the list's sentinel node */
    int           count;                 /* +0x88 */
    SEcoListNode *cursor;                /* +0x8C */
};

/* std::vector<unsigned short> (VC6: allocator byte, first, last, end) */
struct SUShortVector {
    void     *alloc;
    uint16_t *first, *last, *end;
    unsigned  Size() const { return first ? (unsigned)(last - first) : 0; }
    void      PushBack(uint16_t value);
};

/* The manager of all eco sectors at 0x779890 (the class name is not known: it has no RTTI of its own
   under an Eco / Sector name; named after its job). Per player p (1..8) it keeps the settlers taken from
   the sectors for building work in ids[p]. */
class CEcoSectorManager {
public:
    void Update();                       /* 0x49fee0: every 32nd tick */
    void Step();                         /* 0x4a1190: trim or fill each player's ids to the wanted size */
    int  Value(int player);              /* 0x4a1620: the player's eco value */

    char          pad0[0x10014];
    int           tickCounter;           /* +0x10014 */
    int           base[9];               /* +0x10018: a value per player (index 0 unused) */
    SUShortVector ids[9];                /* +0x1003C: index 0 unused */
};

int  CC_THISCALL S4R_CEcoSector_FirstId(CEcoSector *self, int slot);
void CC_THISCALL S4R_CEcoSector_Push(CEcoSector *self, int slot, unsigned id);
void CC_THISCALL S4R_CEcoSector_Remove(CEcoSector *self, unsigned id);
void CC_THISCALL S4R_CEcoSectorIterator_Reset(CEcoSectorIterator *self);
int  CC_THISCALL S4R_CEcoSectorIterator_Next(CEcoSectorIterator *self);
void CC_THISCALL S4R_CEcoSectorManager_Update(CEcoSectorManager *self);
void CC_THISCALL S4R_CEcoSectorManager_Step(CEcoSectorManager *self);
int  CC_THISCALL S4R_CEcoSectorManager_Value(CEcoSectorManager *self, int player);
/* 0x472930: cell index of an object (position at +0x18: x low word, y high word) */
unsigned CC_THISCALL S4R_Object_CellIndex(char *self);

#endif
