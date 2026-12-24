/*
 * game/animals/CAnimalManager_Quota.cpp - two members of CAnimalManager that use the quota object (CAnimalQuotas at +0x184),
 * the view generator (viewRandom at +0x17C) and the message object at CLogic +0x20:
 * CountQuotaAndNotify (0x416010) and SpawnButterflies (0x417860), and the three spawns of the birds, seagulls and ducks
 * (0x417980, 0x417AE0, 0x417C40) that draw from the cell lists 144, 154 and 164. The names are guesses (no RTTI).
 * The message is the object's virtual slot 3 (thiscall, five arguments): (7, subtype, 0, (x << 16) | count, y).
 */
#include "s4.h"
#include "msvc6.h"
#include "game/animals/CAnimalManager.hpp"
#include "game/animals/CAnimalQuotas.hpp"
#include "game/animals/AnimalSpots.hpp"
#include "game/simulation/CLogic.hpp"
#include "util/CRandom.hpp"
#include "util/DwordVector.hpp"

namespace game {
namespace animals {

namespace {

/* the game's values of the message (the others are the original's arithmetic, kept as numbers) */
constexpr int kMessageType = 7;        /* the first argument of every quota message */
constexpr int kNotifySubtype = 1;      /* the subtype of CountQuotaAndNotify */
constexpr uint32_t kButterflySubtypes = 0x14; /* SpawnButterflies: the subtype is (seed >> 16) % 20 */

/* the message to the object at CLogic +0x20: its virtual slot 3 (thiscall, five arguments, the callee pops them) */
void SendQuotaMessage(int subtype, uint32_t packed, int y)
{
    void *sink = game::simulation::CLogic::Current()->objectAt20;
    ((void (CC_THISCALL *)(void *, int, int, int, uint32_t, int))VFUNC(sink, 3))(sink, kMessageType, subtype, 0, packed, y);
}

using CellTest = bool (*)(int x, int y);
using QuotaCount = int (CAnimalQuotas::*)(int x, int y);

/* a quota count that is not zero sends its message: the subtype is one draw of the view generator ((seed >> 16) % 20) */
void NotifyCount(CAnimalManager &mgr, int x, int y, int count)
{
    if (count == 0)
        return;
    const uint32_t subtype = (mgr.viewRandom.Step() >> 16) % kButterflySubtypes;
    const uint32_t packed = (static_cast<uint32_t>(x) << 16) | static_cast<uint32_t>(count);
    SendQuotaMessage(static_cast<int>(subtype), packed, y);
}

/* 0x417980 (birds, list cells144, test HasNeighbourInTerrainSet, quota CountKind14) and 0x417AE0 (seagulls, list cells154,
   test HasOpenNeighbour, quota CountKind15). An empty list or an amount of zero or less returns. Each pass: one draw picks an
   entry ((seed >> 16) % count); the entry's low word << 4 is the block's x and its high word << 4 the block's y. The block's 256
   cells (i: x = base + (i & 15), y = base + (i >> 4)) are tested in order; the first that passes is counted. No cell passing:
   the pass is drawn again and the amount does not go up. A cell found counts up the amount. */
void SpawnInBlocks(CAnimalManager &mgr, const util::DwordVector &list, int amount, CellTest test, QuotaCount count)
{
    const uint32_t size = list.Size();
    if (size == 0 || amount <= 0)
        return;
    for (int n = 0; n < amount;) {
        const uint32_t pick = (mgr.viewRandom.Step() >> 16) % size;
        const uint32_t entry = list.first[pick];
        const int32_t baseX = static_cast<int32_t>((entry & 0xFFFF) << 4);
        const int32_t baseY = (static_cast<int32_t>(entry) >> 16) << 4;
        bool found = false;
        int x = 0;
        int y = 0;
        for (int i = 0; i < 0x100 && !found; ++i) {
            x = baseX + (i & 0xF);
            y = baseY + (i >> 4);
            found = test(x, y);
        }
        if (!found)
            continue;
        NotifyCount(mgr, x, y, (mgr.quotas->*count)(x, y));
        ++n;
    }
}

} // namespace

/* 0x416010 (thiscall, two arguments: x, y; ret 8): when the quota object is set, the count is CountRandomKind (x, y); the message
   carries (x << 16) | count as the packed value and y as the last argument. A null quota object returns without a message. */
void CAnimalManager::CountQuotaAndNotify(int x, int y)
{
    if (quotas == nullptr)
        return;
    const int count = quotas->CountRandomKind(x, y);
    const uint32_t packed = (static_cast<uint32_t>(x) << 16) | static_cast<uint32_t>(count);
    SendQuotaMessage(kNotifySubtype, packed, y);
}

/* 0x417860 (thiscall, no arguments; ret 0). The count is amountButterfly when it is below the size of cells124 (an unsigned
   compare, as the original's jb), else the size; the loop runs while the count is above zero. Each pass: one draw of viewRandom
   picks an entry of cells124 ((seed >> 16) % size); the entry's low word is x and its high word (signed) is y. CountRandomKind
   (x, y) is taken; when it is nonzero a second draw gives the subtype ((seed >> 16) % 20) and the message goes out. */
void CAnimalManager::SpawnButterflies()
{
    const uint32_t size = cells124.Size();
    int32_t n = (static_cast<uint32_t>(amountButterfly) < size) ? amountButterfly : static_cast<int32_t>(size);
    for (; n > 0; --n) {
        const uint32_t pick = (viewRandom.Step() >> 16) % size;
        const uint32_t entry = cells124.first[pick];
        const int32_t x = static_cast<int32_t>(entry & 0xFFFF);
        const int32_t y = static_cast<int32_t>(entry) >> 16;
        const int result = quotas->CountRandomKind(x, y);
        if (result != 0) {
            const uint32_t subtype = (viewRandom.Step() >> 16) % kButterflySubtypes;
            const uint32_t packed = (static_cast<uint32_t>(x) << 16) | static_cast<uint32_t>(result);
            SendQuotaMessage(static_cast<int>(subtype), packed, y);
        }
    }
}

/* 0x417980 (thiscall, no arguments; ret 0): the birds (see SpawnInBlocks) */
void CAnimalManager::SpawnBirds()
{
    SpawnInBlocks(*this, cells144, amountBirds, &game::animals::HasNeighbourInTerrainSet, &CAnimalQuotas::CountKind14);
}

/* 0x417AE0 (thiscall, no arguments; ret 0): the seagulls (see SpawnInBlocks) */
void CAnimalManager::SpawnSeagulls()
{
    SpawnInBlocks(*this, cells154, amountSeagull, &game::animals::HasOpenNeighbour, &CAnimalQuotas::CountKind15);
}

/* 0x417C40 (thiscall, no arguments; ret 0). An empty list or an amount of zero or less returns. Each pass: one draw picks an
   entry of cells164 ((seed >> 16) % count). Two more draws give the cell: x = (draw & 15) + (low word << 4), y = (draw & 15) +
   (high word << 4) (the high word signed). No test: CountKind17 (x, y) is taken and NotifyCount sends its message. */
void CAnimalManager::SpawnDucks()
{
    const uint32_t size = cells164.Size();
    if (size == 0 || amountDuck <= 0)
        return;
    for (int n = 0; n < amountDuck; ++n) {
        const uint32_t pick = (viewRandom.Step() >> 16) % size;
        const uint32_t entry = cells164.first[pick];
        const int32_t x = static_cast<int32_t>(((viewRandom.Step() >> 16) & 0xF) + ((entry & 0xFFFF) << 4));
        const int32_t y = static_cast<int32_t>(((viewRandom.Step() >> 16) & 0xF) + ((static_cast<int32_t>(entry) >> 16) << 4));
        NotifyCount(*this, x, y, quotas->CountKind17(x, y));
    }
}

}
}

/* the hook entries (thiscall) */
void CC_THISCALL S4R_CAnimalManager_SpawnBirds(game::animals::CAnimalManager *self)
{
    self->SpawnBirds();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CAnimalManager_SpawnSeagulls(game::animals::CAnimalManager *self)
{
    self->SpawnSeagulls();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CAnimalManager_SpawnDucks(game::animals::CAnimalManager *self)
{
    self->SpawnDucks();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CAnimalManager_CountQuotaAndNotify(game::animals::CAnimalManager *self, int x, int y)
{
    self->CountQuotaAndNotify(x, y);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CAnimalManager_SpawnButterflies(game::animals::CAnimalManager *self)
{
    self->SpawnButterflies();
    S4R_NO_TAIL_JUMP();
}
