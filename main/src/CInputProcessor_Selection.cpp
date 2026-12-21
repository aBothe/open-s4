/**
 * @file CInputProcessor_Selection.cpp
 * @brief game::CInputProcessor, the selection part: RemoveId (0x4AF230)
 * @details
 *   `src/CInputProcessor_Selection.cpp` (with `CInputProcessor.hpp`)
 *   The selection is part of the input processor object at 0x794B98: the mode at +0x50 and the vector of the selected
 *   object ids at +0x70 (first +0x74, last +0x78).
 *   RemoveId (0x4AF230, thiscall, the id; ret 4, hooked): an id above zero clears bits 0x200 and 0x400 of the object's flags
 *   (+0x14) when the object exists; the first matching id is removed from the vector (the later ids shift down); when the
 *   vector is then empty, the originals 0x4AF340 (with 0) and 0x4AF560 run.
 *   Boundary (original): 0x4AF340 (an EH-framed helper, with a try frame) and 0x4AF560. Callers rebuilt: CMapObjectMgr_Kill,
 *   CCart, CBuilding_Release, CPioneerRole, CPriestRole, CThiefRole (TailCall).
 *   ClearIds (0x4B0240, thiscall; no arguments; ret): clears the selection (bits 0x200 and 0x400 of each selected object, the
 *   building roles' slot 12) and empties the vector. Its original callers are 0x4AF560 and 0x4B02F0.
 */

/* CInputProcessor_Selection.cpp - game::CInputProcessor, the selection: 0x4AF230 (RemoveId), 0x4B0240 (ClearIds) */
#include "s4.h"
#include "CInputProcessor.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/CObjectList.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "engine/IGfxEngine.hpp"
#include "util/TSparseMapU8.hpp"
#include "engine/IEventEngine.hpp"
#include "game/CLogic.hpp"
#include "game/CSettlers.hpp"
#include "game/CPlayerManager.hpp"
#include "game/map/TileRecord.hpp"
#include "game/map/Landscape.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/objects/ObjectKind.hpp"

using game::simulation::CObjectList;

namespace game {

/* 0x4AF230 (thiscall, the id; ret 4) */
void CInputProcessor::RemoveId(int id)
{
    if (id <= 0) {
        return;
    }
    simulation::ObjectBase *obj = CObjectList::Instance()[id];
    if (obj != nullptr) {
        obj->field14 &= ~(CInputProcessor::kFieldSelected | CInputProcessor::kFieldSelectionAux);
    }
    uint16_t *first = selectedIds.first;
    if (first == nullptr) {
        return;
    }
    uint16_t *last = selectedIds.last;
    if (last == first) {
        return;
    }
    uint16_t *found = first;
    while (found != last && static_cast<int>(*found) != id) {
        ++found;
    }
    if (found == last) {
        return;
    }
    /* the elements after the found one move down by one */
    for (uint16_t *q = found; q + 1 != last; ++q) {
        *q = q[1];
    }
    uint16_t *newEnd = last - 1;
    selectedIds.last = newEnd;
    if (newEnd == first) {
        /* the vector is empty: the originals 0x4AF340 (with 0) and 0x4AF560 */
        NotifySelectionReset(0);
        EmptySelection();
    }
}

/* 0x4B0240 (thiscall, no arguments; ret): the selection is cleared. For each selected id, in order: the object's flags lose
   0x200 and 0x400; a building (kind 8) gets virtual slot 12 of its role (+0x58). Then the vector is emptied (last = first).
   As in the original, the vector is read again for every element: the virtual call may change it. */
void CInputProcessor::ClearIds()
{
    if (selectedIds.first == nullptr || selectedIds.last == selectedIds.first) {
        return;
    }
    for (unsigned i = 0;; ++i) {
        uint16_t *first = selectedIds.first;
        if (first == nullptr || i >= static_cast<unsigned>(selectedIds.last - first)) {
            break;
        }
        simulation::ObjectBase *obj = simulation::CObjectList::Instance()[first[i]];
        if (obj == nullptr) {
            continue;
        }
        obj->field14 &= ~(CInputProcessor::kFieldSelected | CInputProcessor::kFieldSelectionAux);
        if (obj->kind == simulation::ObjectKind::Building) {
            game::roles::IBuildingRole *role = static_cast<simulation::CBuilding *>(obj)->role;
            ((void (CC_THISCALL *)(void *))VFUNC(role, 12))(role); /* slot 12: NoOpSlot12 in the base role */
        }
    }
    selectedIds.last = selectedIds.first;
}

/* 0x4AD540 (thiscall, the kind and the sector key; ret 8). The candidates are the chain of CSettlers::Lookup(player, kind)
   for the local player. A candidate whose cell's sector key (the low word of its tile record, 0x9040FC) equals the sector gets
   0x200 and its id is appended; the walk ends at kMaxSelected. Not reproduced: the original reads the +0x2A link at a bad address
   (a fault) when the chain holds a null id or an object that is not a settler; the rebuild ends the walk there.
   Verified in romans1: a drag over the soldiers (`input.ps1 -Seq "ldrag:230,400,520,700"`) gives the same selection panel
   ("Military Units", 7 soldiers, the bottom bar 16/50/18, the same markers) with the three selection hooks skipped and on
   (build\test\sel-off.png and sel-on.png). */
bool CInputProcessor::SelectKindInSector(int kind, uint32_t sector)
{
    if (selectedIds.Size() >= static_cast<unsigned>(kMaxSelected)) {
        return false;
    }
    const int player = game::CPlayerManager::LocalPlayer();
    const uint16_t *cells = *reinterpret_cast<const uint16_t *const *>(0x00681DFC);
    bool added = false;
    for (int32_t id = static_cast<int32_t>(simulation::CSettlers::Instance().Lookup(static_cast<uint32_t>(player), static_cast<uint32_t>(kind))); id > 0;) {
        simulation::ObjectBase *obj = simulation::CObjectList::Instance()[static_cast<unsigned>(id)];
        if (obj == nullptr || obj->kind != simulation::ObjectKind::Settler) {
            break;
        }
        const uint16_t cellWord = cells[obj->CellIndex()];
        if (game::map::TileRecord::At(cellWord).Sector() == sector) {
            obj->field14 |= static_cast<int>(kFieldSelected);
            selectedIds.PushBack(static_cast<uint16_t>(id));
            added = true;
            if (selectedIds.Size() >= static_cast<unsigned>(kMaxSelected)) {
                break;
            }
        }
        id = static_cast<int32_t>(static_cast<simulation::MovingEntity *>(obj)->nextSectorListId);
    }
    return added;
}

/* the original helpers (boundary, called by their addresses): 0x4AFB20 (player, pos, flag; ret 0xC; one selection step),
   0x4AFE90 (player, pos, byte; ret 0xC; returns the byte stored at 0x794C18), 0x4AF740 (no arguments; ret) */
#define FUN_004afb20_SelectionStep ((uint8_t (CC_THISCALL *)(void *, int, int, int))0x004AFB20)
#define FUN_004afe90_SelectionEnd  ((uint8_t (CC_THISCALL *)(void *, int, int, int))0x004AFE90)
#define FUN_004af740               ((void (CC_THISCALL *)(void *))0x004AF740)

/* 0x4AF680 (thiscall, no arguments; ret): the selection state machine (see the header). The position is the packed (x, y) at
   +0x10 (the original reads it as one dword). */
void CInputProcessor::UpdateSelectionMode()
{
    const int player = game::CPlayerManager::LocalPlayer();
    const int pos = *reinterpret_cast<const int *>(reinterpret_cast<const uint8_t *>(this) + 0x10);
    switch (selectionMode) {
    case kModePress:
        FUN_004afb20_SelectionStep(this, player, pos, 1);
        selectionMode = kModeHold;
        return;
    case kModeHold:
        if (FUN_004afb20_SelectionStep(this, player, pos, 0) == 0) {
            FUN_004af740(this);
            return;
        }
        selectionMode = kModeRelease;
        *reinterpret_cast<uint8_t *>(0x00794C18) = 1;
        *reinterpret_cast<int *>(0x00794B90) = 0;
        FUN_004af740(this);
        return;
    case kModeRelease: {
        const int counter = *reinterpret_cast<const int *>(0x00794B90) + 1;
        *reinterpret_cast<int *>(0x00794B90) = counter;
        if (counter > 5) {
            const int flag = *reinterpret_cast<const uint8_t *>(0x00794C18) & 0xFF;
            *reinterpret_cast<uint8_t *>(0x00794C18) = FUN_004afe90_SelectionEnd(this, player, pos, flag);
            *reinterpret_cast<int *>(0x00794B90) = 0;
        }
        FUN_004af740(this);
        return;
    }
    default:
        return;
    }
}

/* 0x4AF420 (thiscall, no arguments; ret; see the header). The icon map at 0x681CEC is a TSparseMapU8. */
void CInputProcessor::ResetSelectionDisplay()
{
    selectionMode = 0;
    if (selectedIds.first != nullptr && selectedIds.Size() != 0) {
        simulation::ObjectBase *obj = simulation::CObjectList::Instance()[*selectedIds.first];
        if (obj != nullptr && obj->kind == simulation::ObjectKind::Building) {
            game::roles::IBuildingRole *role = static_cast<simulation::CBuilding *>(obj)->role;
            ((void (CC_THISCALL *)(void *, void *, int))VFUNC(role, 22))(role, obj, 0);
        }
    }
    uint8_t *logic = reinterpret_cast<uint8_t *>(simulation::CLogic::Current());
    *reinterpret_cast<int *>(logic + 0x10) = 0;
    *reinterpret_cast<int *>(logic + 0x14) = 0;
    *reinterpret_cast<int *>(logic + 0x18) = 0;

    engine::IGfxEngine *gfx = engine::IGfxEngine::Current();
    gfx->SetCursorShape(true, 0);
    gfx->EnableIconLayer(false);

    util::TSparseMapU8 *icons = *reinterpret_cast<util::TSparseMapU8 *const *>(0x00681CEC);
    icons->FreeChainsButLast();
    icons->field20 = 0;
    icons->field24 = 0;

    *reinterpret_cast<uint8_t *>(0x00794EFC) = 0;
    ((void (CC_STDCALL *)(engine::IGfxEngine *, void *))IAT_PTR(0x005C11A0))(gfx, reinterpret_cast<void *>(0x00794C20));
}

/* 0x4AF560 (thiscall, no arguments; ret; see the header) */
void CInputProcessor::EmptySelection()
{
    ResetSelectionDisplay();
    ClearIds();
    engine::CEvn_Event ev(0x25B, 0, 0);
    if (engine::IEventEngine::Current() != nullptr) {
        engine::IEventEngine::Current()->SendAMessage(ev);
    }
}

/* 0x4AF340 (thiscall, one stack argument, unused; ret 4; see the header) */
bool CInputProcessor::NotifySelectionReset(int)
{
    ResetSelectionDisplay();
    *reinterpret_cast<int *>(reinterpret_cast<uint8_t *>(this) + 0x1C) = 0;
    engine::CEvn_Event first(0x260, 0, 0);
    if (engine::IEventEngine::Current() != nullptr) {
        engine::IEventEngine::Current()->SendAMessage(first);
    }
    engine::CEvn_Event second(0x259, 0, 0);
    if (engine::IEventEngine::Current() != nullptr) {
        engine::IEventEngine::Current()->SendAMessage(second);
    }
    return false;
}

/* 0x4AF5F0 (thiscall, no arguments; ret; see the header) */
void CInputProcessor::ResetAndNotify()
{
    ResetSelectionDisplay();
    NotifySelectionReset(0);
    engine::CEvn_Event ev(0x25B, 0, 0);
    if (engine::IEventEngine::Current() != nullptr) {
        engine::IEventEngine::Current()->SendAMessage(ev);
    }
}

/* 0x4B02F0 (thiscall, no arguments; ret; see the header). The vector is empty when first is null or first == last. */
void CInputProcessor::ClearSelectionIfAny()
{
    if (selectedIds.first == nullptr || selectedIds.last == selectedIds.first) {
        return;
    }
    ClearIds();
    ResetAndNotify();
}

/* 0x4AF300 (thiscall, one stack argument, unused; ret 4; see the header) */
bool CInputProcessor::ClearIdsAndNotify(int unused)
{
    ClearIds();
    uint8_t *logic = reinterpret_cast<uint8_t *>(simulation::CLogic::Current());
    *reinterpret_cast<int *>(logic + 4) = 0;
    *reinterpret_cast<int *>(logic + 8) = 0;
    *(logic + 0xC) = 0;
    NotifySelectionReset(unused);
    return false;
}

/* 0x4262C0 (cdecl, one stack argument; ret). The records of the table at 0x68CFB0 are 848 bytes (index * 0x350; the 32-bit
   product wraps as in the original). The byte at +0x1DD of the record is compared with 7. */
bool CInputProcessor::RecordKindIsSeven(uint32_t index)
{
    const uint32_t offset = index * 0x350u;
    return *reinterpret_cast<const uint8_t *>(0x0068CFB0u + 0x1DDu + offset) == 7;
}

/* 0x4AFE70 (cdecl, the pointer and lo and hi as stack arguments; ret): a value below lo becomes lo, a value above hi becomes hi;
   a value inside the range is not written. */
void CInputProcessor::ClampToRange(int *value, int lo, int hi)
{
    if (*value < lo) {
        *value = lo;
    } else if (*value > hi) {
        *value = hi;
    }
}

}

CC_THISCALL void S4R_CInputProcessor_RemoveId(game::CInputProcessor *self, int id)
{
    self->RemoveId(id);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret N (checkrets) */
}

CC_THISCALL void S4R_CInputProcessor_ClearIds(game::CInputProcessor *self)
{
    self->ClearIds();
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret (checkrets) */
}

bool CC_THISCALL S4R_CInputProcessor_SelectKindInSector(game::CInputProcessor *self, int kind, uint32_t sector)
{
    const bool r = self->SelectKindInSector(kind, sector);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 8 (checkrets) */
    return r;
}

void CC_THISCALL S4R_CInputProcessor_UpdateSelectionMode(game::CInputProcessor *self)
{
    self->UpdateSelectionMode();
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret (checkrets) */
}

void CC_THISCALL S4R_CInputProcessor_ResetSelectionDisplay(game::CInputProcessor *self)
{
    self->ResetSelectionDisplay();
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret (checkrets) */
}

void CC_THISCALL S4R_CInputProcessor_EmptySelection(game::CInputProcessor *self)
{
    self->EmptySelection();
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret (checkrets) */
}

bool CC_THISCALL S4R_CInputProcessor_NotifySelectionReset(game::CInputProcessor *self, int unused)
{
    const bool r = self->NotifySelectionReset(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

void CC_THISCALL S4R_CInputProcessor_ResetAndNotify(game::CInputProcessor *self)
{
    self->ResetAndNotify();
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret (checkrets) */
}

void CC_THISCALL S4R_CInputProcessor_ClearSelectionIfAny(game::CInputProcessor *self)
{
    self->ClearSelectionIfAny();
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret (checkrets) */
}

bool CC_THISCALL S4R_CInputProcessor_ClearIdsAndNotify(game::CInputProcessor *self, int unused)
{
    const bool r = self->ClearIdsAndNotify(unused);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret 4 (checkrets) */
    return r;
}

bool CC_CDECL S4R_CInputProcessor_RecordKindIsSeven(uint32_t index)
{
    const bool r = game::CInputProcessor::RecordKindIsSeven(index);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret (checkrets) */
    return r;
}

void CC_CDECL S4R_CInputProcessor_ClampToRange(int *value, int lo, int hi)
{
    game::CInputProcessor::ClampToRange(value, lo, hi);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret (checkrets) */
}

/* 0x46C350 (stdcall, one stack argument: the object id; ret 4). An id above zero whose object is in the table at 0x738A4C
   with kind 2 or 4 (byte +0x0A): when its flags have 0x200 or 0x400 (dword +0x14), the id is removed from the selection
   (RemoveId, 0x4AF230); then the object manager at 0xA32A2C kills the id (0x476070, thiscall, id and 0). */
void CC_STDCALL S4R_CInputProcessor_RemoveAndKill46C350(uint32_t objectId)
{
    if (objectId == 0)
        return;
    const uint32_t obj = *reinterpret_cast<const uint32_t *>(0x00738A4Cu + 4u * objectId);
    if (obj == 0)
        return;
    const uint8_t kind = *reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(obj) + 0xAu);
    if (kind != 4u && kind != 2u)
        return;
    if ((*reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(obj) + 0x14u) & 0x600u) != 0)
        S4R_CInputProcessor_RemoveId(&game::CInputProcessor::Instance(), static_cast<int>(objectId));
    const uint32_t mgr = *reinterpret_cast<const uint32_t *>(0x00A32A2Cu);
    ((void(CC_THISCALL *)(void *, uint32_t, uint32_t))0x00476070u)(reinterpret_cast<void *>(static_cast<uintptr_t>(mgr)), objectId, 0u);
    /* not a tail call: a jump at the end would hide this function's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}
