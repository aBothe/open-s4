/**
 * @file CDarkTribe.cpp
 * @brief CDarkTribe: the base-part vptr store of the global object (0x0048FB20, vtable 0x005D69E0), and the vtable slots
 *        2 (0x0048F2D0), 4 (0x0048F640) and 6 (0x0048EE30).
 */

#include "s4.h"
#include "StoreVtable.hpp"
#include "game/CDarkTribe.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/simulation/CObjectList.hpp"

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

uint32_t CC_THISCALL S4R_CDarkTribe_Slot2(CDarkTribe *self, uint32_t id)
{
    uint32_t result = self->Slot2(id);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CDarkTribe_Slot4(CDarkTribe *self, uint32_t a, uint32_t b, uint32_t c)
{
    uint32_t result = self->Slot4(a, b, c);
    S4R_NO_TAIL_JUMP();
    return result;
}

ObjectBase *CC_THISCALL S4R_CDarkTribe_Slot6(CDarkTribe *self, uint32_t id)
{
    ObjectBase *result = self->Slot6(id);
    S4R_NO_TAIL_JUMP();
    return result;
}
