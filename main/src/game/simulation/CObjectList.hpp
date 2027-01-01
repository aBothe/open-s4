/* game/simulation/CObjectList.hpp - the shared object list (0x738A4C in the exe): one ObjectBase pointer per object id (ids are 16-bit), 0 = no
   object. The original has no class for it (a guess, named after its job; `game::simulation::CObjectList`). Settlers, buildings,
   animals, vehicles and piles all share it, and `CObjectList::Instance()[id]` is the only access to it.
   `Register` (0x475FE0), `AllocId` (0x475F50) and `Delete` (0x4763F0) and the id counters (`LastId`, `PeakId`, `NextSerial`,
   `SearchStart`) belong to it. The counters are not fields of the list (0x778A4C, right after it, is another static,
   std::_Winit), so they are static accessors. Code that reads a kind's fields past ObjectBase casts the element to the derived
   class or to a byte pointer. */
#pragma once

#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"

namespace game::simulation {

class CObjectList {
public:
    static constexpr unsigned CAPACITY = 0x10000;

    static CObjectList &Instance() { return s_instance; }
    /* the exe's table was at 0x738A4C; it is this variable now */
    static CObjectList s_instance;

    /* 0x778A50: the highest id in use. Register raises it, Delete lowers it. */
    static int &LastId() { static int lastId; return lastId; }
    /* 0x778A54: the highest id ever registered (Delete leaves it) */
    static int &PeakId() { static int peakId; return peakId; }
    /* 0x62C97C: the serial number of the next object registered with one */
    static int &NextSerial() { static int nextSerial = 1; return nextSerial; }
    /* 0x62C978: where AllocId starts to search */
    static int &SearchStart() { static int searchStart = 1; return searchStart; }

    ObjectBase *&operator[](unsigned id) { return entries[id]; }

    /* the object of the id when there is one and T::AcceptsKind takes its kind, else null (an id can be empty) */
    template <class T> T *Get(unsigned id) const
    {
        ObjectBase *const object = entries[id];
        return object != nullptr && T::AcceptsKind(object->kind) ? static_cast<T *>(object) : nullptr;
    }

    /* The occupied ids from first to last, ascending, for range-for. The bound is fixed when the range is made; an entry is
       tested when the walk reaches it, so the body may delete or register objects. */
    class OccupiedRange {
    public:
        class Iterator {
        public:
            Iterator(const CObjectList &list, int id, int last) : list(list), id(id), last(last) { SkipEmpty(); }
            int operator*() const { return id; }
            Iterator &operator++() { ++id; SkipEmpty(); return *this; }
            /* only for the test against end() */
            bool operator!=(const Iterator &) const { return id <= last; }

        private:
            void SkipEmpty() { while (id <= last && list.entries[id] == nullptr) ++id; }

            const CObjectList &list;
            int id;
            const int last;
        };

        OccupiedRange(const CObjectList &list, int first, int last) : list(list), first(first), last(last) {}
        Iterator begin() const { return Iterator(list, first, last); }
        Iterator end() const { return Iterator(list, last + 1, last); }

    private:
        const CObjectList &list;
        const int first;
        const int last;
    };

    OccupiedRange OccupiedIds(int first, int last) const { return OccupiedRange(*this, first, last); }
    /* the ids in use; id 0 is never given out */
    OccupiedRange OccupiedIds() const { return OccupiedIds(1, LastId()); }

    /* 0x475FE0 (cdecl, three arguments): puts obj at the id; when serial is set, the object gets the next serial number
       (+4); LastId and PeakId are raised to the id */
    void Register(int id, ObjectBase *obj, bool serial);

    /* 0x475F50 (cdecl, no arguments): the first free id from SearchStart on; -1 when there is none (the search then
       starts at 0xFFFF). Both cases write a line into the trace ring. */
    int AllocId();

    /* 0x4763F0 (one argument: the id; ret 4; `this` is not read, the callers load the object manager at 0xA32A2C): the
       object of the id, when there is one, is deleted (virtual slot 2 with flag 1) and its entry cleared; SearchStart
       drops to the id when that is lower, and LastId drops past the empty entries at the end */
    void Delete(int id);

    /* 0x402D90 (cdecl, one id, plain ret; static): the id itself when the object of that id is a building (kind byte +0x0A
       is 8), else 0; an empty id gives 0. CEcoManager::ObjectAtCell calls it. */
    static uint32_t KindEightIdOrZero(uint32_t id);

    /* 0x402D70 (cdecl, one id, plain ret; static): the id itself when the object of that id is a settler (kind byte +0x0A
       is 1), else 0; an empty id gives 0. The sibling of KindEightIdOrZero (kind 1 instead of 8). */
    static uint32_t KindOneIdOrZero(uint32_t id);

    /* 0x508A30 (cdecl, one argument: the id; ret 0; eax result): the sector key (the low word of the tile record of the cell
       that the building's second point, CBuilding::point4C, names in the territory table) of the object of the id when it is a
       building (kind byte +0x0A is 8), else 0. The name is a guess; no caller in main\src yet. */
    static uint32_t BuildingSectorKeyOrZero(uint32_t id);

    /* 0x4B7A00 (cdecl, one id, plain ret; static): the object of the id when it is a settler (kind byte +0x0A is 1)
       and bit 0x02000000 of field14 (+0x14) is set; null otherwise (an empty id gives null too) */
    static ObjectBase *SettlerWithField14Bit2000000(uint32_t id);

    /* 0x4B7A90 (cdecl, two arguments: the id and the group; plain ret; static): the object of the id when it is a building
       (kind byte +0x0A is 8), bit 0x04000000 of field14 (+0x14) is clear and the high nibble of playerAndRace (+0x20) equals
       group; null otherwise (an empty id gives null too) */
    static ObjectBase *BuildingOfGroupWithoutField14Bit4000000(uint32_t id, uint32_t group);

    /* 0x4B7A60 (cdecl, one id, plain ret; static): the object of the id when it is a building (kind byte +0x0A is 8) and bit
       0x04000000 of field14 (+0x14) is clear; null otherwise (an empty id gives null too) */
    static ObjectBase *BuildingWithoutField14Bit4000000(uint32_t id);

    /* 0x4B7AD0 (cdecl, one id, plain ret; static): the object of the id when it is a vehicle (kind byte +0x0A is 2 or 4, the
       ObjectKind::Vehicle and ObjectKind::VehicleAlt kinds) and bit 0x02000000 of field14 (+0x14) is set; null otherwise */
    static ObjectBase *VehicleWithField14Bit2000000(uint32_t id);

    /* 0x476030 (cdecl, one argument: the id; ret 0; static): when the id is above 0 and below 0xFFFF (signed compares), the object
       of the id exists and bit 0x20000000 of its serial (+4) is clear, the object gets the next serial number (NextSerial) and the
       counter goes up by one. Nothing else. The eax at the ret is not kept (the one original caller, ApproachSettler, overwrites it). */
    static void AssignSerialIfUnmarked(int id);

    ObjectBase *entries[CAPACITY];
};

static_assert(sizeof(CObjectList) == 0x40000, "one pointer per 16-bit id");

}

/* the hook entries */
void CC_CDECL S4R_CObjectList_Register(int id, game::simulation::ObjectBase *obj, int serial);
int CC_CDECL S4R_CObjectList_AllocId();
void CC_CDECL S4R_CObjectList_AssignSerialIfUnmarked(int id); /* 0x476030 (ret 0) */
void CC_STDCALL S4R_CObjectList_Delete(int id);
uint32_t CC_CDECL S4R_CObjectList_KindEightIdOrZero(uint32_t id); /* 0x402D90 (cdecl, plain ret) */
uint32_t CC_CDECL S4R_CObjectList_KindOneIdOrZero(uint32_t id);   /* 0x402D70 (cdecl, plain ret) */
uint32_t CC_CDECL S4R_CObjectList_BuildingSectorKeyOrZero(uint32_t id); /* 0x508A30 (cdecl, plain ret; eax result) */
game::simulation::ObjectBase *CC_CDECL S4R_CObjectList_SettlerWithField14Bit2000000(uint32_t id); /* 0x4B7A00 (cdecl, plain ret) */
game::simulation::ObjectBase *CC_CDECL S4R_CObjectList_BuildingOfGroupWithoutField14Bit4000000(uint32_t id, uint32_t group); /* 0x4B7A90 (cdecl, plain ret) */
game::simulation::ObjectBase *CC_CDECL S4R_CObjectList_BuildingWithoutField14Bit4000000(uint32_t id); /* 0x4B7A60 (cdecl, plain ret) */
game::simulation::ObjectBase *CC_CDECL S4R_CObjectList_VehicleWithField14Bit2000000(uint32_t id); /* 0x4B7AD0 (cdecl, plain ret) */
