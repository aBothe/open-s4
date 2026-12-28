/* game/simulation/CDecoObjects_CreateObject.cpp - CDecoObjects::CreateObject (0x40EFD0): thiscall, seven stack arguments (x, y, kind,
 * variant, pooled, id, stream), ret 0x1C; returns the id. The listing's order of the cases is kept: one function per group of kinds,
 * the group is found by the byte table of the first dispatch (kind - 1, 0x40FA98; 8 targets in the jump table 0x40FA78) and, for the
 * group of kinds 162, 209, 210, 211 and 255, the type code is found by the second dispatch (0x40FBAC / 0x40FB98).
 *
 * Calls that the original makes through addresses are made the same way. The constructors return eax, which the original reads
 * (the cell of a stored object, see GroupA), so they are typed as returning the object. The unwind frame of the original (fs:[0],
 * the state byte at [esp+0x1C]) is not reproduced: a constructor that throws leaves the block allocated.
 *
 * Globals: the cell word table 0x6829A4 (Landscape::ObjectStore), the cell level bytes 0x681E0C (Landscape::LevelBytes), the map
 * width 0x6829A8 (Landscape::Size), the GfxManager at 0xA32A1C (CGfxManager::Current, the kind capacities), the object list
 * 0x738A4C (CObjectList) and the object list's manager at 0xA32A2C (CObjectList::Delete does not read it).
 *
 * Not tested in this session (the build and the game were not run): the first port of this function was rejected because the romans1
 * seed trace changed at tick 10 (docs/open-points.md). Check the trace after the next build. */
#include "s4.h"
#include "msvc6.h"
#include "game/simulation/CDecoObjects.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/DecoRing.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/objects/CDecoObject.hpp"
#include "game/map/Landscape.hpp"
#include "resources/CGfxManager.hpp"

namespace game::simulation {
namespace {

/* the allocators of the original: cdecl, one argument (the size), plain ret; each returns a block of its pool or 0 */
using AllocFn = void *(CC_CDECL *)(int size);
/* the constructors and loaders: thiscall on the new block; ret 4 (one argument) or 0x14 / 0x18 (five or six) */
using Ctor1Fn = void *(CC_THISCALL *)(void *self, void *a);
using Ctor5Fn = void *(CC_THISCALL *)(void *self, int a, int b, int c, int d, int e);
using Ctor6Fn = void *(CC_THISCALL *)(void *self, int a, int b, int c, int d, int e, int f);
/* 0x586030 and 0x5860C0 (thiscall on the GfxManager, one argument, ret 4) */
using KindCountFn = int32_t(CC_THISCALL *)(void *self, int kind);
using CapacityFn = int32_t(CC_THISCALL *)(void *self, int value);

/* the group of each kind (index kind - 1, kinds 1..255): 0 = kinds 1..22, 1 = 41 and 253, 2 = 124..136, 3 = 162, 209, 210, 211 and
 * 255, 4 = 212..214, 5 = 216, 6 = 217, 7 = the default (every other kind; kind 0 too, by the unsigned compare of the dispatch) */
constexpr uint8_t kGroupDefault = 7;
constexpr uint8_t kGroupOfKindMinusOne[255] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 1, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 2, 2, 2, 2, 2,
    2, 2, 2, 2, 2, 2, 2, 2, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 3, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    3, 3, 3, 4, 4, 4, 7, 5, 6, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 1, 7, 3,
};


void *Alloc(uint32_t address, int size)
{
    return reinterpret_cast<AllocFn>(address)(size);
}

void *Ctor1(uint32_t address, void *obj, void *a)
{
    return reinterpret_cast<Ctor1Fn>(address)(obj, a);
}

void *Ctor5(uint32_t address, void *obj, int a, int b, int c, int d, int e)
{
    return reinterpret_cast<Ctor5Fn>(address)(obj, a, b, c, d, e);
}

void *Ctor6(uint32_t address, void *obj, int a, int b, int c, int d, int e, int f)
{
    return reinterpret_cast<Ctor6Fn>(address)(obj, a, b, c, d, e, f);
}

/* the type code of the group of kinds 162, 209, 210, 211 and 255 (the second dispatch sets ebx: 0x25, 0x10, 0x10, 1 and 0x2A); 0
 * for any other kind */
int TypeCodeOfKind(int kind)
{
    switch (kind) {
    case 162:
        return 0x25;
    case 209:
    case 210:
        return 0x10;
    case 211:
        return 1;
    case 255:
        return 0x2A;
    default:
        return 0;
    }
}

/* 0x586030 then 0x5860C0 on the GfxManager at 0xA32A1C (the manager is read again for the second call, as in the listing): the
 * capacity of the kind's ring. extra is 3 for the pooled groups, 0 for the default group. The byte result is stored. */
int8_t KindCapacity(int kind, int extra)
{
    const int32_t count = reinterpret_cast<KindCountFn>(EXE_ADDRESS(0x00586030))(static_cast<void *>(resources::CGfxManager::Current()), kind);
    const int32_t value = reinterpret_cast<CapacityFn>(EXE_ADDRESS(0x005860C0))(static_cast<void *>(resources::CGfxManager::Current()), count + extra);
    return static_cast<int8_t>(value);
}

int32_t MapWidth()
{
    return game::map::Landscape::Get().Size();
}

/* the cell index of the Landscape tables: width * y + x in 32 bits (the listing's imul and add) */
uint32_t CellIndex(int x, int y)
{
    return static_cast<uint32_t>(MapWidth()) * static_cast<uint32_t>(y) + static_cast<uint32_t>(x);
}

/* the object store word of the cell (0x6829A4) */
void SetCellWord(int x, int y, uint16_t word)
{
    game::map::Landscape::Get().ObjectStore()[CellIndex(x, y)] = word;
}

/* the level byte of the cell (0x681E0C) */
void SetCellLevel(int x, int y, uint8_t value)
{
    game::map::Landscape::Get().LevelBytes()[CellIndex(x, y)] = value;
}

/* the object of an id (0x738A4C), null for an empty id */
ObjectBase *ObjectOf(int id)
{
    return CObjectList::Instance()[static_cast<unsigned>(id)];
}

/* buildOver of a deco object (a null object faults, as in the listing) */
uint8_t BuildOverOf(const ObjectBase *obj)
{
    return static_cast<uint8_t>(static_cast<const CDecoObject *>(obj)->buildOver);
}

/* the ring's tail of a pooled object: ids[used] = id, used++ */
void AppendRingId(DecoRing &ring, int id)
{
    ring.ids[ring.used] = static_cast<uint32_t>(id);
    ring.used = static_cast<int8_t>(ring.used + 1);
}

/* the ring's cursor moves on: cursor++, and back to 0 when it reaches the capacity (the groups A, D, E and their stream cases) */
void AdvanceCursor(DecoRing &ring)
{
    ring.cursor = static_cast<int8_t>(ring.cursor + 1);
    if (!(ring.cursor < ring.capacity))
        ring.cursor = 0;
}

/* the object of the cursor's slot is deleted when the new object's buildOver is set; the cell gets the cursor's id (the flag
 * path) or the new object's id (the other path). Shared by the full-ring cases of the groups A, D and E. */
void FullRingCellWord(int x, int y, const ObjectBase *built, DecoRing &ring)
{
    if (BuildOverOf(built) != 0) {
        CObjectList::Instance().Delete(built->id);
        SetCellWord(x, y, static_cast<uint16_t>(ring.ids[ring.cursor]));
    } else {
        SetCellWord(x, y, built->id);
    }
}

/* group A, kinds 1..22 (0x40F024). Pooled kinds keep a ring; the others create or load one object. */
void GroupA(CDecoObjects &self, int x, int y, int kind, int pooled, int id, void *stream, int resultId)
{
    DecoRing &ring = self.Ring(kind);
    if (pooled != 1) {
        /* 0x40F1F5: one object, no ring */
        void *const obj = Alloc(EXE_ADDRESS(0x00412E70), 0x50);
        if (id == 0) {
            if (obj != nullptr)
                Ctor5(EXE_ADDRESS(0x00412B40), obj, x, y, kind, resultId, 0);
        } else if (obj != nullptr) {
            Ctor1(EXE_ADDRESS(0x00412D00), obj, stream);
        }
        return;
    }

    if (ring.used == 0)
        ring.capacity = KindCapacity(kind, 3);
    if (ring.used < ring.capacity) {
        /* 0x40F06E: the ring has room; the object is stored in the ring and the cell gets the level 0x71 */
        void *const obj = Alloc(EXE_ADDRESS(0x00412E70), 0x50);
        if (id == 0) {
            if (obj != nullptr)
                Ctor5(EXE_ADDRESS(0x00412B40), obj, x, y, kind, resultId, 3);
        } else if (obj != nullptr) {
            Ctor1(EXE_ADDRESS(0x00412D00), obj, stream);
        }
        AppendRingId(ring, resultId);
        SetCellLevel(x, y, 0x71);
        return;
    }

    /* 0x40F0F1: the ring is full; the cursor moves on */
    AdvanceCursor(ring);
    if (stream == nullptr) {
        /* 0x40F1AB: no stream: the cell takes the id at the cursor */
        SetCellWord(x, y, static_cast<uint16_t>(ring.ids[ring.cursor]));
        SetCellLevel(x, y, 0x71);
        return;
    }
    void *const obj = Alloc(EXE_ADDRESS(0x00412E70), 0x50);
    /* a failed allocation leaves a null object, which the listing then reads (a fault, as in the original) */
    void *const built = (obj != nullptr) ? Ctor1(EXE_ADDRESS(0x00412D00), obj, stream) : nullptr;
    FullRingCellWord(x, y, static_cast<const ObjectBase *>(built), ring);
    SetCellLevel(x, y, 0x71);
}

/* group B, kinds 41 and 253 (0x40F30F): the id is kept in the ring's slot variant - 1; the cell gets the variant's level byte
 * (kind 253 keeps it as it is) */
void GroupB(CDecoObjects &self, int x, int y, int kind, int variant, int id, void *stream, int resultId)
{
    DecoRing &ring = self.Ring(kind);
    if (ring.used == 0)
        ring.capacity = 15;
    uint32_t &slot = ring.ids[variant - 1];
    if (slot == 0) {
        /* 0x40F34E: the slot is empty: a new object (id 0) or a loaded one (id set) */
        void *const obj = Alloc(EXE_ADDRESS(0x004128F0), 0x48);
        if (id == 0) {
            if (obj != nullptr)
                Ctor5(EXE_ADDRESS(0x00412690), obj, x, y, kind, variant, resultId);
        } else if (obj != nullptr) {
            Ctor1(EXE_ADDRESS(0x00412840), obj, stream);
        }
        /* 0x40F3AA: the object of the new id is a deco object with buildOver set: it takes the slot */
        const ObjectBase *const found = ObjectOf(resultId);
        const ObjectBase *const deco = (found != nullptr && found->kind == ObjectKind::DecoObject) ? found : nullptr;
        if (BuildOverOf(deco) != 0) {
            slot = static_cast<uint32_t>(resultId);
            ring.used = static_cast<int8_t>(ring.used + 1);
        }
    } else if (stream == nullptr) {
        /* 0x40F3E2: no stream: the cell gets the slot's id */
        SetCellWord(x, y, static_cast<uint16_t>(slot));
    } else {
        /* 0x40F3DC: a stream: the loaded object decides the cell word */
        void *const obj = Alloc(EXE_ADDRESS(0x004128F0), 0x48);
        const ObjectBase *const built = (obj != nullptr) ? static_cast<const ObjectBase *>(Ctor1(EXE_ADDRESS(0x00412840), obj, stream)) : nullptr;
        if (BuildOverOf(built) != 0) {
            CObjectList::Instance().Delete(built->id);
            SetCellWord(x, y, static_cast<uint16_t>(slot));
        } else {
            SetCellWord(x, y, built->id);
        }
    }
    /* 0x40F44E: the level byte is variant | 0x60, except for kind 253 */
    if (kind != 0xFD)
        SetCellLevel(x, y, static_cast<uint8_t>(variant | 0x60));
}

/* group C, kinds 124..136 (0x40F25E): one id per kind (the table at +0x1358) and a count of the kinds (at +0x1546; the byte at
 * +0x1544 is set to 12 while the count is zero). The cell level is the kind's index | 0x60. */
void GroupC(CDecoObjects &self, int x, int y, int kind, int id, void *stream, int resultId)
{
    (void)stream;
    const int index = kind - 123;
    if (self.GroupCCount() == 0)
        self.GroupCLimit() = 12;
    uint32_t &single = self.GroupCId(kind);
    if (single == 0) {
        /* 0x40F281: the first object of the kind: a new one (id 0) is constructed, a loaded one is not built here */
        if (id == 0) {
            void *const obj = Alloc(EXE_ADDRESS(0x004128F0), 0x48);
            if (obj != nullptr)
                Ctor5(EXE_ADDRESS(0x00412690), obj, x, y, 0x29, index, resultId);
        }
        single = static_cast<uint32_t>(resultId);
        self.GroupCCount() = static_cast<uint8_t>(self.GroupCCount() + 1);
    } else {
        /* 0x40F2D3: the id of the kind is already there: the cell gets it */
        SetCellWord(x, y, static_cast<uint16_t>(single));
    }
    SetCellLevel(x, y, static_cast<uint8_t>(index | 0x60));
}

/* group D, kinds 162, 209, 210, 211 and 255 (0x40F49B): the type code (ebx, from the second dispatch) is a constructor argument.
 * The pooled cases keep a ring; the non-pooled case branches on the stream (0x40F5FE). */
void GroupD(CDecoObjects &self, int x, int y, int kind, int pooled, int id, void *stream, int resultId)
{
    const int typeCode = TypeCodeOfKind(kind);
    DecoRing &ring = self.Ring(kind);
    if (pooled != 1) {
        /* 0x40F5FE: one object; the stream decides between the constructor and the loader */
        void *const obj = Alloc(EXE_ADDRESS(0x00411D70), 0x50);
        if (stream == nullptr) {
            if (obj != nullptr)
                Ctor6(EXE_ADDRESS(0x004119F0), obj, x, y, kind, resultId, typeCode, 0);
        } else if (obj != nullptr) {
            Ctor1(EXE_ADDRESS(0x00411BD0), obj, stream);
        }
        return;
    }

    if (ring.used == 0)
        ring.capacity = KindCapacity(kind, 3);
    if (ring.used < ring.capacity) {
        /* 0x40F51B: the ring has room; the id is appended (tail D: no level byte) */
        void *const obj = Alloc(EXE_ADDRESS(0x00411D70), 0x50);
        if (id == 0) {
            if (obj != nullptr)
                Ctor6(EXE_ADDRESS(0x004119F0), obj, x, y, kind, resultId, typeCode, 3);
        } else if (obj != nullptr) {
            Ctor1(EXE_ADDRESS(0x00411BD0), obj, stream);
        }
        AppendRingId(ring, resultId);
        return;
    }

    /* 0x40F59F: the ring is full */
    AdvanceCursor(ring);
    if (stream == nullptr) {
        /* 0x40F863: no stream: the cell takes the id at the cursor */
        SetCellWord(x, y, static_cast<uint16_t>(ring.ids[ring.cursor]));
        return;
    }
    void *const obj = Alloc(EXE_ADDRESS(0x00411D70), 0x50);
    void *const built = (obj != nullptr) ? Ctor1(EXE_ADDRESS(0x00411BD0), obj, stream) : nullptr;
    FullRingCellWord(x, y, static_cast<const ObjectBase *>(built), ring);
}

/* group E, kinds 212, 213 and 214 (0x40F6D5): the same ring as group D, with the mushroom constructors and no type code */
void GroupE(CDecoObjects &self, int x, int y, int kind, int pooled, int id, void *stream, int resultId)
{
    DecoRing &ring = self.Ring(kind);
    if (pooled != 1) {
        /* 0x40F890: one object; the stream decides between the constructor and the loader */
        void *const obj = Alloc(EXE_ADDRESS(0x004116E0), 0x50);
        if (stream == nullptr) {
            if (obj != nullptr)
                Ctor5(EXE_ADDRESS(0x004113B0), obj, x, y, kind, resultId, 0);
        } else if (obj != nullptr) {
            Ctor1(EXE_ADDRESS(0x00411570), obj, stream);
        }
        return;
    }

    if (ring.used == 0)
        ring.capacity = KindCapacity(kind, 3);
    if (ring.used < ring.capacity) {
        /* 0x40F711: the ring has room */
        void *const obj = Alloc(EXE_ADDRESS(0x004116E0), 0x50);
        if (id == 0) {
            if (obj != nullptr)
                Ctor5(EXE_ADDRESS(0x004113B0), obj, x, y, kind, resultId, 3);
        } else if (obj != nullptr) {
            Ctor1(EXE_ADDRESS(0x00411570), obj, stream);
        }
        AppendRingId(ring, resultId);
        return;
    }

    /* 0x40F796: the ring is full */
    AdvanceCursor(ring);
    if (stream == nullptr) {
        SetCellWord(x, y, static_cast<uint16_t>(ring.ids[ring.cursor]));
        return;
    }
    void *const obj = Alloc(EXE_ADDRESS(0x004116E0), 0x50);
    void *const built = (obj != nullptr) ? Ctor1(EXE_ADDRESS(0x00411570), obj, stream) : nullptr;
    FullRingCellWord(x, y, static_cast<const ObjectBase *>(built), ring);
}

/* group F, kind 216 (0x40F66C): one object, no ring */
void GroupF(int x, int y, int kind, int id, void *stream, int resultId)
{
    void *const obj = Alloc(EXE_ADDRESS(0x00412360), 0x50);
    if (id == 0) {
        if (obj != nullptr)
            Ctor5(EXE_ADDRESS(0x00412100), obj, x, y, kind, resultId, 0);
    } else if (obj != nullptr) {
        Ctor1(EXE_ADDRESS(0x004121F0), obj, stream);
    }
}

/* group G, kind 217 (0x40F8F9): one object, no ring; the 0x54-byte block */
void GroupG(int x, int y, int kind, int id, void *stream, int resultId)
{
    void *const obj = Alloc(EXE_ADDRESS(0x00410E90), 0x54);
    if (id == 0) {
        if (obj != nullptr)
            Ctor5(EXE_ADDRESS(0x00410B70), obj, x, y, kind, resultId, 0);
    } else if (obj != nullptr) {
        Ctor1(EXE_ADDRESS(0x00410CF0), obj, stream);
    }
}

/* the default group (0x40F962): the ring of the kind, the record's objectFlag as the last constructor argument, and the
 * cell word from the cursor when the ring is full. The cell level is not written here. */
void GroupDefault(CDecoObjects &self, int x, int y, int kind, int id, void *stream, int resultId)
{
    DecoRing &ring = self.Ring(kind);
    if (ring.used == 0)
        ring.capacity = KindCapacity(kind, 0);
    if (ring.used < ring.capacity) {
        /* 0x40F99E: the ring has room */
        void *const obj = Alloc(EXE_ADDRESS(0x0040DCD0), 0x50);
        if (id == 0) {
            if (obj != nullptr)
                Ctor6(EXE_ADDRESS(0x0040DA30), obj, x, y, kind, resultId, ring.used, self.Record(kind).objectFlag);
        } else if (obj != nullptr) {
            Ctor1(EXE_ADDRESS(0x0040DB70), obj, stream);
        }
        AppendRingId(ring, resultId);
        return;
    }

    /* 0x40FA26: the ring is full: the cursor is wrapped at capacity - 1, a capacity of 1 or less takes the cursor's id */
    if (ring.cursor >= ring.capacity - 1)
        ring.cursor = 0;
    if (ring.capacity <= 1) {
        SetCellWord(x, y, static_cast<uint16_t>(ring.ids[ring.cursor]));
        return;
    }
    ring.cursor = static_cast<int8_t>(ring.cursor + 1);
    SetCellWord(x, y, static_cast<uint16_t>(ring.ids[ring.cursor]));
}

} // namespace

/* 0x40EFD0 (thiscall, seven stack arguments: x, y, kind, variant, pooled, id, stream; ret 0x1C): creates (id 0) or loads (id and stream
 * set) a deco object and returns its id. */
int CDecoObjects::CreateObject(int x, int y, int kind, int variant, int pooled, int id, void *stream)
{
    /* 0x40EFF8: an id of zero takes a new one from the object list (0x475F50) */
    const int resultId = (id != 0) ? id : CObjectList::Instance().AllocId();

    /* the first dispatch: kind - 1 (unsigned) selects the group; kind 0 and the kinds above 0xFF take the default group */
    const uint32_t kindIndex = static_cast<uint32_t>(kind) - 1;
    const uint8_t group = (kindIndex <= 0xFE) ? kGroupOfKindMinusOne[kindIndex] : kGroupDefault;
    switch (group) {
    case 0:
        GroupA(*this, x, y, kind, pooled, id, stream, resultId);
        break;
    case 1:
        GroupB(*this, x, y, kind, variant, id, stream, resultId);
        break;
    case 2:
        GroupC(*this, x, y, kind, id, stream, resultId);
        break;
    case 3:
        GroupD(*this, x, y, kind, pooled, id, stream, resultId);
        break;
    case 4:
        GroupE(*this, x, y, kind, pooled, id, stream, resultId);
        break;
    case 5:
        GroupF(x, y, kind, id, stream, resultId);
        break;
    case 6:
        GroupG(x, y, kind, id, stream, resultId);
        break;
    default:
        GroupDefault(*this, x, y, kind, id, stream, resultId);
        break;
    }
    return resultId;
}

}

/* 0x40EFD0 as a hook thunk (thiscall, ret 0x1C) */
int CC_THISCALL S4R_CDecoObjects_CreateObject(game::simulation::CDecoObjects *self, int x, int y, int kind, int variant, int pooled,
                                              int id, void *stream)
{
    const int result = self->CreateObject(x, y, kind, variant, pooled, id, stream);
    S4R_NO_TAIL_JUMP();
    return result;
}
