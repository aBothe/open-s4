/**
 * @file CDarkTribe.cpp
 * @brief CDarkTribe: the base-part vptr store of the global object (0x0048FB20, vtable 0x005D69E0), and the vtable slots
 *        2 (0x0048F2D0), 4 (0x0048F640) and 6 (0x0048EE30).
 */

#include "s4.h"
#include "StoreVtable.hpp"
#include "game/CDarkTribe.hpp"
#include "game/CPlayerManager.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/map/HexDistance.hpp"
#include "game/simulation/CObjectList.hpp"
#include "util/CRandom.hpp"

using game::simulation::CObjectList;
using game::simulation::ObjectBase;
using game::simulation::ObjectFlags;
using game::simulation::ObjectKind;
using game::simulation::SettlerKind;

/* 0x0048FB20 (cdecl, no arguments; ret 0): stores the vptr at the global object, and nothing else */
void CDarkTribe::SetVtableOnly()
{
    StoreVtable<kVtable>(reinterpret_cast<void *>(kInstance));
}

void CC_CDECL S4R_CDarkTribe_SetVtableOnly()
{
    CDarkTribe::SetVtableOnly();
    S4R_NO_TAIL_JUMP();
}

/* 0x0048EE00 (stdcall, one argument: the id; ret 4; not rebuilt, only used by Slot6): the first object of the id of the
   building lists at kind 0x32; when that gives 0, the first object of kind 0x33. Its return value is the one of the last call. */
static int32_t FirstObjectOfKind32Or33(uint32_t id)
{
    int32_t r = game::buildings::CBuildingLists::Instance().FirstObject(static_cast<int>(id), 0x32);
    if (r == 0) {
        r = game::buildings::CBuildingLists::Instance().FirstObject(static_cast<int>(id), 0x33);
    }
    return r;
}

/* 0x0048F2D0 (thiscall, one argument: the id; ret 4; vtable slot 2). The result is eax at every exit:
   0 when there is no object of the id; the object itself when it is not a settler, or it is out of action, or its type
   is not 0x37; otherwise the result of 0x48F020 (stdcall: the id and the value of 0x48EED0) when 0x48EED0 gives a value
   above 0, else the result of the vtable slot 1 of this (thiscall: the id and 0). */
uint32_t CDarkTribe::Slot2(uint32_t id)
{
    ObjectBase *obj = CObjectList::Instance()[id];
    if (obj == nullptr) {
        return 0;
    }
    if (obj->kind != ObjectKind::Settler) {
        return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(obj));
    }
    if (obj->HasFlag(ObjectFlags::OutOfAction)) {
        return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(obj));
    }
    if (obj->settlerKind != SettlerKind::Slaved_settler) {
        return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(obj));
    }
    /* 0x0048EED0 (stdcall, one argument: the id; ret 4; not rebuilt; does not read ecx) */
    int32_t r = ((int32_t(CC_STDCALL *)(uint32_t))0x0048EED0)(id);
    if (r > 0) {
        /* 0x0048F020 (stdcall, the id and r; ret 8; not rebuilt; uses C++ EH) */
        return ((uint32_t(CC_STDCALL *)(uint32_t, int32_t))0x0048F020)(id, r);
    }
    /* the vtable slot 1 of this (0x0048F1F0, not rebuilt; thiscall, the id and 0; the callee cleans its arguments) */
    void **vtbl = *reinterpret_cast<void ***>(this);
    return ((uint32_t(CC_THISCALL *)(CDarkTribe *, uint32_t, uint32_t))vtbl[1])(this, id, 0);
}

/* 0x0048F330 (thiscall, three arguments a, b and flag; ret 0xC; vtable slot 3). See CDarkTribe.hpp. The loop counter is
   kept in the flag's argument slot by the original; the flag is only read once, so the counter is a local here. */
uint32_t CDarkTribe::Slot3(uint32_t a, uint32_t b, uint32_t flag)
{
    const int count = ((flag & 0xFF) != 0) ? 7 : 1;
    util::CRandom *rng = reinterpret_cast<util::CRandom *>(reinterpret_cast<uint8_t *>(GAME_VAR(void *, 0x00A32A04)) + 0x4C);
    const int8_t *offset = reinterpret_cast<const int8_t *>(0x0066E6EDu);
    for (int i = 0; i < count; ++i, offset += 4) {
        if (reinterpret_cast<uintptr_t>(offset) > 0x0066E6EDu && reinterpret_cast<uintptr_t>(offset) != 0x0066E705u) {
            if ((rng->Step() & 0xFFFF0000u) < 0x40000000u) {
                continue;
            }
        }
        const int32_t x = static_cast<int32_t>(a) + offset[-1];
        const int32_t y = static_cast<int32_t>(b) + offset[0];
        const int32_t width = GAME_VAR(int32_t, 0x006829A8);
        const uint8_t *flags = GAME_VAR(uint8_t *, 0x00681CF0);
        if ((flags[width * y + x] & 0x04) != 0) {
            continue;
        }
        const uint8_t *cells = GAME_VAR(uint8_t *, 0x006829A0);
        const uint8_t kind = cells[(width * y + x) * 4 + 1];
        if ((GAME_VAR(uint8_t, 0x00681CF8u + kind) & 0x10) != 0) {
            continue;
        }
        if ((kind & 0xF0) == 0x20) {
            continue;
        }
        /* 0x0048F500 (ret 0x10; not rebuilt): the pair (x, y), 1 and 0; ecx is this */
        ((uint32_t(CC_THISCALL *)(CDarkTribe *, uint32_t, uint32_t, uint32_t, uint32_t))0x0048F500)(this, static_cast<uint32_t>(x), static_cast<uint32_t>(y), 1, 0);
        /* 0x0048F410 (thiscall, ret 0x10; not rebuilt): the same arguments */
        ((uint32_t(CC_THISCALL *)(CDarkTribe *, uint32_t, uint32_t, uint32_t, uint32_t))0x0048F410)(this, static_cast<uint32_t>(x), static_cast<uint32_t>(y), 1, 0);
    }
    return 0;
}

/* 0x0048F640 (thiscall, three arguments; ret 0xC; vtable slot 4). The original calls 0x48F500 and then 0x48F410 with the
   arguments (a, b, 0, c), ecx left as this for both; the result is eax of 0x48F410. */
uint32_t CDarkTribe::Slot4(uint32_t a, uint32_t b, uint32_t c)
{
    /* 0x0048F500 (ret 0x10; not rebuilt; its convention is not checked: ecx is passed as this, as the original leaves it) */
    ((uint32_t(CC_THISCALL *)(CDarkTribe *, uint32_t, uint32_t, uint32_t, uint32_t))0x0048F500)(this, a, b, 0, c);
    /* 0x0048F410 (thiscall, ret 0x10; not rebuilt) */
    return ((uint32_t(CC_THISCALL *)(CDarkTribe *, uint32_t, uint32_t, uint32_t, uint32_t))0x0048F410)(this, a, b, 0, c);
}

/* 0x0048EE30 (thiscall, one argument: the id; ret 4; vtable slot 6). The building of the id from FirstObjectOfKind32Or33,
   when its kind is 8 and its field14 has bit 0x02000000; null otherwise. */
ObjectBase *CDarkTribe::Slot6(uint32_t id)
{
    uint32_t cell = static_cast<uint32_t>(FirstObjectOfKind32Or33(id));
    ObjectBase *obj = CObjectList::Instance()[cell];
    if (obj != nullptr && obj->kind == ObjectKind::Building && obj->HasFlag(ObjectFlags::Bit25)) {
        return obj;
    }
    return nullptr;
}

/* one search of Slot5 (0x0048F840), for the player and the kind: the chain of the building lists from FirstObject (0x426020),
   each link being the word at +0x2A of the building. The chain stops at 0 (the end), and the search also ends (true, as the
   original falls through to its next search) when an entry is null or not a building (kind 8). A building with bit 0x03000000
   (Bit24 or Bit25) that lies nearer than radius to (x, y) (HexDistance of the offset of its cell) makes it false. */
static bool BuildingNearerThan(int player, int kind, uint32_t x, uint32_t y, int radius)
{
    uint32_t id = static_cast<uint32_t>(game::buildings::CBuildingLists::Instance().FirstObject(player, kind));
    while (id != 0) {
        ObjectBase *obj = CObjectList::Instance()[id];
        if (obj == nullptr || obj->kind != ObjectKind::Building) {
            return true;
        }
        if (obj->HasFlag(ObjectFlags::Bit24 | ObjectFlags::Bit25)) {
            const int dx = static_cast<int>(x - static_cast<uint32_t>(obj->pos.X()));
            const int dy = static_cast<int>(y - static_cast<uint32_t>(obj->pos.Y()));
            if (game::map::HexDistance(dx, dy) < radius) {
                return false;
            }
        }
        /* the next id of the chain: the word at +0x2A of the building (no name in ObjectBase yet) */
        id = *reinterpret_cast<const uint16_t *>(reinterpret_cast<const uint8_t *>(obj) + 0x2A);
    }
    return true;
}

/* 0x0048F840 (thiscall, three arguments: the player, x, y; ret 0xC; vtable slot 5). See CDarkTribe.hpp. The map width W at
   0x6829A8 bounds x and y: both must lie in 0x10 <= v < W - 0x10 (unsigned compares). Then for each player i from 1 to the
   count (0x7D207C) whose race (CPlayerInfo +4) is 3, the radius is 0x28 when i is the player and 0x3C otherwise, and the two
   searches (kind 0x32, then kind 0x33) run; a false from either returns false. Returns al: the original's eax is not kept. */
bool CDarkTribe::Slot5(uint32_t player, uint32_t x, uint32_t y)
{
    const uint32_t span = static_cast<uint32_t>(GAME_VAR(int32_t, 0x006829A8) - 0x20);
    if ((x - 0x10) >= span || (y - 0x10) >= span) {
        return false;
    }
    const int count = game::CPlayerManager::NumPlayers();
    for (int i = 1; i <= count; ++i) {
        if (game::CPlayerManager::Info(i).race != 3) {
            continue;
        }
        const int radius = (static_cast<uint32_t>(i) != player) ? 0x3C : 0x28;
        if (!BuildingNearerThan(i, 0x32, x, y, radius)) {
            return false;
        }
        if (!BuildingNearerThan(i, 0x33, x, y, radius)) {
            return false;
        }
    }
    return true;
}

/* 0x0048F9A0 (thiscall, two arguments: the cell and the flag byte; ret 8; vtable slot 7). See CDarkTribe.hpp. The mask is
   0x40 for a nonzero flag and 0x48 for zero; wantBit2 is 4 or 0 the same way. The six neighbours are cell + the table at
   0x681E20 (in the order of the table). A first pass counts the neighbours whose flag bit 0 is set (occupied) and keeps the
   last direction whose cell has a kind above 8 (when the centre's bit 0x40 is set, or the neighbour has bit 8). Then, if fewer
   than six are occupied and a direction was kept, a walk of at most 0x4000 steps goes round the ring starting after that
   direction: an occupied neighbour (bit 0 set) must pass the mask, and count goes up; an empty one must match the bit 4 rule
   and the mask, and count goes down; the walk ends false when a check fails, and true when it comes back to the cell with
   count below zero. Returns al = (count < 0) at that point; every other exit is 0. */
bool CDarkTribe::Slot7(uint32_t cell, uint8_t flag)
{
    const uint8_t *flags = GAME_VAR(uint8_t *, 0x00681CF0);
    const uint8_t *cells = GAME_VAR(uint8_t *, 0x006829A0);
    const int32_t *ring = reinterpret_cast<const int32_t *>(0x00681E20u);
    const uint32_t mask = (flag != 0) ? 0x40u : 0x48u;
    const uint32_t bit2 = (flag != 0) ? 4u : 0u;

    const uint8_t centre = flags[cell];
    if ((mask & centre) == 0) {
        return false;
    }
    const bool centreBit6Clear = (centre & 0x40) == 0;

    int32_t lastDir = -1;
    int32_t occupied = 0;
    for (int k = 0; k < 6; ++k) {
        const uint32_t n = cell + static_cast<uint32_t>(ring[k]);
        const uint8_t f = flags[n];
        if ((f & 1) == 0) {
            continue;
        }
        ++occupied;
        if (cells[n * 4 + 1] <= 8) {
            continue;
        }
        if (!centreBit6Clear || (f & 8) != 0) {
            lastDir = k;
        }
    }
    if (!(occupied < 6 && lastDir >= 0)) {
        return false;
    }

    int32_t count = 1;
    int32_t dir = (lastDir == 5) ? 0 : lastDir + 1;
    for (int32_t j = 0; j < 0x4000; ++j) {
        const uint32_t n = cell + static_cast<uint32_t>(ring[dir]);
        const uint8_t f = flags[n];
        if ((f & 1) != 0) {
            if ((mask & f) == 0) {
                return false;
            }
            ++count;
            dir = (dir == 5) ? 0 : dir + 1;
            continue;
        }
        if ((f & 4) != bit2) {
            return false;
        }
        if ((mask & f) == 0) {
            return false;
        }
        --count;
        dir = (dir == 0) ? 5 : dir - 1;
        if (n == cell) {
            return count < 0;
        }
    }
    return false;
}

uint32_t CC_THISCALL S4R_CDarkTribe_Slot2(CDarkTribe *self, uint32_t id)
{
    uint32_t result = self->Slot2(id);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CDarkTribe_Slot3(CDarkTribe *self, uint32_t a, uint32_t b, uint32_t flag)
{
    uint32_t result = self->Slot3(a, b, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CDarkTribe_Slot4(CDarkTribe *self, uint32_t a, uint32_t b, uint32_t c)
{
    uint32_t result = self->Slot4(a, b, c);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CDarkTribe_Slot5(CDarkTribe *self, uint32_t player, uint32_t x, uint32_t y)
{
    bool result = self->Slot5(player, x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CDarkTribe_Slot7(CDarkTribe *self, uint32_t cell, uint8_t flag)
{
    /* static member: the object is not read */
    (void)self;
    bool result = CDarkTribe::Slot7(cell, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}

ObjectBase *CC_THISCALL S4R_CDarkTribe_Slot6(CDarkTribe *self, uint32_t id)
{
    ObjectBase *result = self->Slot6(id);
    S4R_NO_TAIL_JUMP();
    return result;
}
