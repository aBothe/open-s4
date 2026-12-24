/*
 * game/animals/CAnimalManager_Quota.cpp - two members of CAnimalManager that use the quota object (CAnimalQuotas at +0x184),
 * the view generator (viewRandom at +0x17C) and the message object at CLogic +0x20:
 * CountQuotaAndNotify (0x416010) and SpawnButterflies (0x417860). The names are guesses (no RTTI).
 * The message is the object's virtual slot 3 (thiscall, five arguments): (7, subtype, 0, (x << 16) | count, y).
 */
#include "s4.h"
#include "msvc6.h"
#include "game/animals/CAnimalManager.hpp"
#include "game/animals/CAnimalQuotas.hpp"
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

}
}

/* the hook entries (thiscall) */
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
