/* game/ArmTask.cpp - 0x440920 (see the header). The chosen object is a CCart-layout object (the CCart accessors are called on it, as
   the original does). The two path results are not read by the original; each call gets its own 0x58-byte result buffer. */
#include "msvc6.h"
#include "game/ArmTask.hpp"
#include "game/objects/CCart.hpp"
#include "game/EntityTask.hpp"
#include "game/KeyPairCount.hpp"
#include "game/KeyPairList.hpp"
#include "game/MapPosition.hpp"
#include "game/NearestObject.hpp"
#include "game/ObjectFlag13D.hpp"
#include "game/ObjectTaskArm.hpp"
#include "game/astar/AStarTiling.hpp"

namespace game::simulation {

namespace {

constexpr uintptr_t kEntityEventVtbl = 0x005C2524;

ObjectBase *ObjectAt(uint32_t id)
{
    return reinterpret_cast<ObjectBase *const *>(0x00738A4C)[id];
}

}

/* 0x440920 (thiscall, three stack arguments; ret 0xC) */
bool ArmTask(void *self, void *target, void *second, uint8_t flag)
{
    uint8_t *o = static_cast<uint8_t *>(self);
    uint8_t *t = static_cast<uint8_t *>(target);
    uint8_t *s = static_cast<uint8_t *>(second);

    if (KeyPairCount(self, 3, flag) != 0)
        return false;
    if (*reinterpret_cast<int32_t *>(o + 0x290) != 0)
        return false;

    const bool pending = HasPendingOrCellIdFour(self, target);
    CCart *chosen = nullptr;
    if (!pending) {
        const int32_t packed = *reinterpret_cast<int32_t *>(t + 0x4C);
        const int col = static_cast<int>(static_cast<uint32_t>(packed) & 0xFFFFu);
        const int row = packed >> 16;
        const uint32_t nibble = static_cast<uint32_t>(t[0x20]) >> 4;
        chosen = reinterpret_cast<CCart *>(FindNearestObject(4, 5, nibble, col, row));
    } else {
        const uint32_t id = PendingOrCellIdFour(self, target);
        chosen = (id != 0) ? reinterpret_cast<CCart *>(ObjectAt(id)) : reinterpret_cast<CCart *>(self);
    }
    if (chosen == nullptr)
        return false;
    if (chosen->GetPending138() != 0)
        return false;

    uint8_t *c = reinterpret_cast<uint8_t *>(chosen);
    const int32_t posChosen = *reinterpret_cast<int32_t *>(c + 0x18);
    const int32_t posTarget = *reinterpret_cast<int32_t *>(t + 0x18);
    const int32_t posSecond = *reinterpret_cast<int32_t *>(s + 0x18);

    uint8_t resultA[0x58];
    uint8_t resultB[0x58];
    const int foundA = game::astar::AStarTiling::FindPath(game::MapPosition(posChosen), game::MapPosition(posTarget), resultA, 2u);
    const int foundB = game::astar::AStarTiling::FindPath(game::MapPosition(posTarget), game::MapPosition(posSecond), resultB, 2u);
    if (foundA == 0 && foundB == 0)
        return false;

    const uint16_t chosenId = *reinterpret_cast<uint16_t *>(c + 8);
    KeyPairAdd(self, chosenId, 3, flag);
    chosen->SetObjectIdB(static_cast<int32_t>(*reinterpret_cast<uint16_t *>(t + 8)));
    chosen->SetObjectIdA(static_cast<int32_t>(*reinterpret_cast<uint16_t *>(s + 8)));
    chosen->SetPending138(2);

    if (pending) {
        chosen->SetFlag128(0);
        chosen->NotifyBuildings();
        SetFlag13D(chosen, flag);
        return true;
    }

    *reinterpret_cast<int32_t *>(c + 0x12C) = posChosen;
    chosen->SetFlag128(1);
    chosen->SetFlag12A(0);

    EntityTask task{};
    task.vtbl = reinterpret_cast<void *>(kEntityEventVtbl);
    task.type = 0x11;
    task.sub = 0x0D;
    task.value = 0;
    task.pos = *reinterpret_cast<int32_t *>(t + 0x4C);
    task.tail = 0;
    void **vtbl = *reinterpret_cast<void ***>(chosen);
    ((void (CC_THISCALL *)(void *, EntityTask *))vtbl[20])(chosen, &task);

    SetFlag13D(chosen, flag);
    return true;
}

}

CC_THISCALL bool S4R_ArmTask(void *self, void *target, void *second, unsigned flag)
{
    return game::simulation::ArmTask(self, target, second, static_cast<uint8_t>(flag));
}
