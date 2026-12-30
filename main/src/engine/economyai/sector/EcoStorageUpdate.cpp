/*
 * EcoStorageUpdate.cpp - 0x1980F950 and 0x1980FD10 of EconomyAI.dll (see the header). The exception frames are not
 * reproduced. Original calls left, by address: 0x1980BA80, 0x1980CF30, 0x1980B930, 0x1980B9C0, 0x1980B840, 0x1980B8B0,
 * 0x1980F860, 0x19805F90.
 */
#include <stdint.h>
#include "msvc6.h"
#include "msvc6_vector.h"
#include "engine/economyai/records/EcoProductionTable.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/sector/EcoStorageUpdate.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine::economyai {

namespace {

using game::ecosector::IAIEcoManager;

/* 0x1980BA80 (thiscall: x, y; ret 8) */
using FindKind9ByPointFn = EcoSectorRecord *(CC_THISCALL *)(EcoSectorStorage *storage, int32_t x, int32_t y);
/* 0x1980CF30 (thiscall: key2C, new key2C, new key30; ret 0xC) */
using ReplaceKind2KeysFn = void(CC_THISCALL *)(EcoSectorStorage *storage, int32_t key2C, int32_t newKey2C, int32_t newKey30);
/* 0x1980B930 and 0x1980B9C0 (thiscall: two keys; ret 8) */
using FindByTwoKeysFn = EcoSectorRecord *(CC_THISCALL *)(EcoSectorStorage *storage, int32_t first, int32_t second);
/* 0x1980B8B0 (thiscall: kind; ret 4) */
using FindByKindFn = EcoSectorRecord *(CC_THISCALL *)(EcoSectorStorage *storage, int32_t kind);
/* 0x1980B840 (thiscall: record; ret 4) */
using AddRecordFn = void(CC_THISCALL *)(EcoSectorStorage *storage, void *record);
/* 0x1980F860 (thiscall: value; ret 4) */
using UpdateKindSevenFn = void(CC_THISCALL *)(EcoSectorStorage *storage, int32_t value);
/* 0x19805F90 (thiscall, five arguments; ret 0x14; returns this): constructor of the 0x70-byte mode task */
using ModeTaskConstructFn = void *(CC_THISCALL *)(void *self, int32_t first, int32_t second, int32_t third, int32_t packedPoint,
                                                  int32_t fifth);
/* slot 2 of the manager's event queue (stdcall: queue, out event, count) */
using NextEventFn = uint8_t(CC_STDCALL *)(void *queue, EcoStorageUpdate::ManagerEvent *event, int32_t count);

constexpr uint32_t kModeTaskBytes = 0x70u;

/* the manager's event types that change records (the others only count as handled) */
enum ManagerEventType : int32_t {
    kEventRecordFinished = 4,
    kEventBuildingAdded = 5,
    kEventBuildingLost = 6,
    kEventKind2Check = 7,
    kEventMarkKind8 = 8,
    kEventUpdateKindSeven = 10,
    kEventAmounts = 30
};

IAIEcoManager *Manager(const EcoSectorStorage &storage)
{
    return storage.parent->evaluatorObject;
}

/* true when the manager's slot 24 of the id equals its slot 33 (guess: the id belongs to this player) */
bool IsOwnId(const EcoSectorStorage &storage, int32_t id)
{
    IAIEcoManager *const manager = Manager(storage);
    const uint32_t owner = manager->Slot24(static_cast<uint32_t>(id));
    return static_cast<int32_t>(owner) == manager->Slot33();
}

/* the goods the manager's slot 36 and 67 take; the fourth depends on the storage's kind (0 for other kinds) */
int32_t KindGood(int32_t kind)
{
    if (kind == 1)
        return 5;
    if (kind == 2)
        return 6;
    if (kind == 4)
        return 0x26;
    return 0;
}

/* The event of a new building (type 5) */
bool HandleBuildingAdded(EcoSectorStorage &storage, int32_t id)
{
    IAIEcoManager *const manager = Manager(storage);
    if (manager->Slot76(static_cast<uint32_t>(id)) == 0)
        return false;
    if (!IsOwnId(storage, id))
        return false;

    uint32_t x = 0;
    int32_t y = 0;
    Manager(storage)->Slot13(static_cast<uint32_t>(id), &x, &y);
    EcoSectorRecord *const marker =
        reinterpret_cast<FindKind9ByPointFn>(0x1980BA80u)(&storage, static_cast<int32_t>(x), y);
    if (marker != nullptr) {
        reinterpret_cast<ReplaceKind2KeysFn>(0x1980CF30u)(&storage, marker->key30, id, 2);
        marker->key30 = id;
        marker->key34 = 2;
        marker->value38 = 4;
    }

    const int32_t product = static_cast<int32_t>(Manager(storage)->Slot18(static_cast<uint32_t>(id)));
    if (reinterpret_cast<FindByTwoKeysFn>(0x1980B930u)(&storage, id, 2) != nullptr)
        return true;
    const int32_t row = EcoProductionTable::RowIndexTable()[product + storage.kind * EcoProductionTable::kProductIdCount];
    if (EcoProductionTable::Record(row).unknown38 == 0)
        return true;

    void *const block = EconomyNew(kModeTaskBytes);
    void *task = nullptr;
    if (block != nullptr) {
        task = reinterpret_cast<ModeTaskConstructFn>(0x19805F90u)(
            block, id, 2, product, static_cast<int32_t>((static_cast<uint32_t>(y) << 16) + x), 0);
    }
    reinterpret_cast<AddRecordFn>(0x1980B840u)(&storage, task);
    return true;
}

/* the lost building (type 6) */
bool HandleBuildingLost(EcoSectorStorage &storage, int32_t id)
{
    if (Manager(storage)->Slot76(static_cast<uint32_t>(id)) == 0)
        return false;
    if (!IsOwnId(storage, id))
        return false;
    EcoSectorRecord *const marker = reinterpret_cast<FindByTwoKeysFn>(0x1980B9C0u)(&storage, id, 2);
    if (marker != nullptr) {
        marker->value38 = 7;
        marker->key34 = 3;
    }
    reinterpret_cast<ReplaceKind2KeysFn>(0x1980CF30u)(&storage, id, id, 3);
    return true;
}

/* type 4: the kind 9 record and the kind 2 record of the id get sub kind 3 (excluded) */
bool HandleRecordFinished(EcoSectorStorage &storage, int32_t id)
{
    if (!IsOwnId(storage, id))
        return false;
    int32_t secondKey = EcoSectorRecord::kExcludedSubKind;
    EcoSectorRecord *const marker = reinterpret_cast<FindByTwoKeysFn>(0x1980B9C0u)(&storage, id, 2);
    if (marker != nullptr) {
        secondKey = 2;
        marker->subKind = EcoSectorRecord::kExcludedSubKind;
    }
    EcoSectorRecord *const record = reinterpret_cast<FindByTwoKeysFn>(0x1980B930u)(&storage, id, secondKey);
    if (record != nullptr)
        record->subKind = EcoSectorRecord::kExcludedSubKind;
    return true;
}

/* one event; true when it counts for the result */
bool HandleEvent(EcoSectorStorage &storage, const EcoStorageUpdate::ManagerEvent &event)
{
    const int32_t id = event.second;
    switch (event.type) {
    case kEventRecordFinished:
        return HandleRecordFinished(storage, id);
    case kEventBuildingAdded:
        return HandleBuildingAdded(storage, id);
    case kEventBuildingLost:
        return HandleBuildingLost(storage, id);
    case kEventKind2Check:
        if (!IsOwnId(storage, id))
            return false;
        return reinterpret_cast<FindByTwoKeysFn>(0x1980B930u)(&storage, id, 3) != nullptr;
    case kEventMarkKind8: {
        EcoSectorRecord *const record = reinterpret_cast<FindByKindFn>(0x1980B8B0u)(&storage, 8);
        if (!IsOwnId(storage, id))
            return false;
        if (record != nullptr) {
            /* the byte at +0x3C of the kind 8 record (the other kinds read a dword there) */
            *reinterpret_cast<uint8_t *>(&record->key3C) = 1;
        }
        return true;
    }
    case kEventUpdateKindSeven:
        if (!IsOwnId(storage, id))
            return false;
        reinterpret_cast<UpdateKindSevenFn>(0x1980F860u)(&storage, id);
        return true;
    case kEventAmounts:
        /* the result of the call is not used; neither is the one of slot 33 */
        Manager(storage)->Slot33();
        EcoStorageUpdate::GiveAmountsToUnit(storage, event.first, event.second);
        return true;
    default:
        return true;
    }
}

} /* namespace */

/* 0x1980F950 (thiscall, two arguments; ret 8; al 0). When the manager's slot 39 (0x16) is above 0, its slot 40 fills the
 * vector of units and the first one that slot 19 accepts gets the amounts: firstAmounts holds (low, high) - stock of the
 * goods 0x22 and 8; secondAmounts holds (low, high) - stock of the kind's good and of good 3. Slot 67 first sets each good
 * to 0, then to the amounts above 0. The vector's allocator byte is the low byte of firstAmounts. */
bool EcoStorageUpdate::GiveAmountsToUnit(EcoSectorStorage &storage, int32_t firstAmounts, int32_t secondAmounts)
{
    msvc6::Vector<uint32_t> units;
    units.alloc = static_cast<uint8_t>(firstAmounts);
    units.first = nullptr;
    units.last = nullptr;
    units.end = nullptr;

    if (static_cast<int32_t>(Manager(storage)->Slot39(0x16)) > 0) {
        Manager(storage)->Slot40(0x16, &units);

        const uint32_t stock22 = Manager(storage)->Slot36(0x22);
        const int32_t amount22 = static_cast<int32_t>((static_cast<uint32_t>(firstAmounts) & 0xFFFFu) - stock22);
        const uint32_t stock8 = Manager(storage)->Slot36(8);
        const int32_t amount8 = static_cast<int32_t>(static_cast<uint32_t>(firstAmounts >> 16) - stock8);
        const uint32_t stock3 = Manager(storage)->Slot36(3);
        const int32_t amount3 = static_cast<int32_t>(static_cast<uint32_t>(secondAmounts >> 16) - stock3);
        uint32_t kindAmount = static_cast<uint32_t>(secondAmounts) & 0xFFFFu;
        if (storage.kind == 1)
            kindAmount -= Manager(storage)->Slot36(5);
        if (storage.kind == 2)
            kindAmount -= Manager(storage)->Slot36(6);
        if (storage.kind == 4)
            kindAmount -= Manager(storage)->Slot36(0x26);
        const int32_t amountOfKind = static_cast<int32_t>(kindAmount);

        uint32_t unit = 0;
        for (uint32_t index = 0; units.first != nullptr; ++index) {
            if (index >= static_cast<uint32_t>(units.last - units.first))
                break;
            if (static_cast<uint8_t>(Manager(storage)->Slot19(units.first[index])) != 0) {
                unit = units.first[index];
                break;
            }
        }

        if (units.first != nullptr && units.last - units.first != 0 && unit != 0) {
            Manager(storage)->Slot67(unit, 0x22, 0);
            Manager(storage)->Slot67(unit, 8, 0);
            Manager(storage)->Slot67(unit, 3, 0);
            if (storage.kind == 1)
                Manager(storage)->Slot67(unit, static_cast<uint32_t>(KindGood(1)), 0);
            if (storage.kind == 2)
                Manager(storage)->Slot67(unit, static_cast<uint32_t>(KindGood(2)), 0);
            if (storage.kind == 4)
                Manager(storage)->Slot67(unit, static_cast<uint32_t>(KindGood(4)), 0);

            if (amount22 > 0)
                Manager(storage)->Slot67(unit, 0x22, static_cast<uint32_t>(amount22));
            if (amount8 > 0)
                Manager(storage)->Slot67(unit, 8, static_cast<uint32_t>(amount8));
            if (amount3 > 0)
                Manager(storage)->Slot67(unit, 3, static_cast<uint32_t>(amount3));
            if (storage.kind == 1 && amountOfKind > 0)
                Manager(storage)->Slot67(unit, static_cast<uint32_t>(KindGood(1)), static_cast<uint32_t>(amountOfKind));
            if (storage.kind == 2 && amountOfKind > 0)
                Manager(storage)->Slot67(unit, static_cast<uint32_t>(KindGood(2)), static_cast<uint32_t>(amountOfKind));
            if (storage.kind == 4 && amountOfKind > 0)
                Manager(storage)->Slot67(unit, static_cast<uint32_t>(KindGood(4)), static_cast<uint32_t>(amountOfKind));
        }
    }
    EconomyDelete(units.first);
    return false;
}

/* 0x1980FD10 (thiscall, no arguments; ret 0; returns al): the manager's slot 84 gives the event queue (none: false). Each
 * event the queue's slot 2 returns is handled by its type; the event block is zeroed once, before the first one. */
bool EcoStorageUpdate::ProcessManagerEvents(EcoSectorStorage &storage)
{
    ManagerEvent event = {0, 0, 0, 0};
    void *const queue = reinterpret_cast<void *>(static_cast<uintptr_t>(static_cast<uint32_t>(Manager(storage)->Slot84())));
    bool handled = false;
    if (queue == nullptr)
        return false;
    while (reinterpret_cast<NextEventFn>(VFUNC(queue, 2))(queue, &event, 1) != 0) {
        if (HandleEvent(storage, event))
            handled = true;
    }
    return handled;
}

bool CC_THISCALL S4R_EcoStorageUpdate_GiveAmountsToUnit(EcoSectorStorage *self, int32_t firstAmounts, int32_t secondAmounts)
{
    const bool result = EcoStorageUpdate::GiveAmountsToUnit(*self, firstAmounts, secondAmounts);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoStorageUpdate_ProcessManagerEvents(EcoSectorStorage *self)
{
    const bool result = EcoStorageUpdate::ProcessManagerEvents(*self);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
