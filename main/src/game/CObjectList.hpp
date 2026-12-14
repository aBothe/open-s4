/* game/CObjectList.hpp - the shared object list at 0x738A4C: one ObjectBase pointer per object id (ids are 16-bit), 0 = no
   object (no class of its own in the original: a guess, named after its job). Settlers, buildings, animals, vehicles and
   piles all share it. The counters of the ids are not fields of the list (0x778A4C, right after it, is another static,
   std::_Winit), so they are static accessors.
   Code that reads a kind's fields past ObjectBase casts the element to the derived class or to a byte pointer. */
#ifndef S4R_COBJECTLIST_HPP
#define S4R_COBJECTLIST_HPP

#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"

namespace game::simulation {

class CObjectList {
public:
    static constexpr unsigned CAPACITY = 0x10000;

    static CObjectList &Instance() { return *reinterpret_cast<CObjectList *>(0x00738A4C); }

    /* 0x778A50: the highest id in use. Register raises it, the original's release (0x4763F0) lowers it. */
    static int &LastId() { return *reinterpret_cast<int *>(0x00778A50); }
    /* 0x778A54: the highest id ever registered (the release leaves it) */
    static int &PeakId() { return *reinterpret_cast<int *>(0x00778A54); }
    /* 0x62C97C: the serial number of the next object registered with one */
    static int &NextSerial() { return *reinterpret_cast<int *>(0x0062C97C); }
    /* 0x62C978: where AllocId starts to search */
    static int &SearchStart() { return *reinterpret_cast<int *>(0x0062C978); }

    ObjectBase *&operator[](unsigned id) { return entries[id]; }

    /* 0x475FE0 (cdecl, three arguments): puts obj at the id; when serial is set, the object gets the next serial number
       (+4); LastId and PeakId are raised to the id */
    void Register(int id, ObjectBase *obj, bool serial);

    /* 0x475F50 (cdecl, no arguments): the first free id from SearchStart on; -1 when there is none (the search then
       starts at 0xFFFF). Both cases write a line into the trace ring. */
    int AllocId();

    ObjectBase *entries[CAPACITY];
};

static_assert(sizeof(CObjectList) == 0x40000, "one pointer per 16-bit id");

}

/* the hook entries */
void CC_CDECL S4R_CObjectList_Register(int id, game::simulation::ObjectBase *obj, int serial);
int CC_CDECL S4R_CObjectList_AllocId();

#endif
