/**
 * @file CAnimalQuotas.cpp
 * @brief CAnimalQuotas (guess, no RTTI; the 0x38-byte object at manager+0x184)
 * @details
 *   its random block release 0x413F90 (`ReleaseRandom`). The quota counters (+0x08..+0x10) and the constructor 0x413F40 are still original.
 *
 *   `src/game/animals/CAnimalQuotas.cpp` (update)
 *   now also the constructor 0x413F40 (`Construct`: new random block, dwords +4..+0x28 zeroed; +0x2C..+0x37 untouched by the original) and the limits 0x4141E0, 0x414260, 0x4142C0 (`SetLimit`). Checked: Romans 1 seed trace identical with and without the hooks; the constructor runs once and the limits are set in the animal init (original). Also the four counters 0x4141F0 (`CountRandomKind`: the random block draws the rule 0xB + draw % 3, the rule object's slot 0x28 tests (rule, x, y)), 0x414270 (`CountKind14`), 0x4142D0 (`CountKind15`) and 0x414330 (`CountKind17`, the fourth triple at +0x2C). Checked: Romans 1 seed trace identical with and without the three; the calls: 40, 40 and 20 in a Romans 1 start (`CountKind17` was not reached there: its hook is verified by the stack check only).
 */

/*
 * CAnimalQuotas.cpp - CAnimalQuotas (CAnimalQuotas.hpp): the constructor 0x413F40, the release of the random block
 * 0x413F90 and the limits 0x4141E0, 0x414260, 0x4142C0.
 */
#include "s4.h"
#include "util/GameHeap.hpp"
#include "game/animals/CAnimalQuotas.hpp"
#include "game/simulation/CLogic.hpp"
#include "game/animals/AnimalKind.hpp"
#include "game/CEffects.hpp"
#include "game/map/CFogging.hpp"
#include "engine/IGfxEngine.hpp"
#include "resources/CSoundManager.hpp"
#include "msvc6_crt.h"

namespace game {
namespace animals {

/* 0x413F40 (fastcall): the random block gets the seed 0x12CC2A5 and the draw count 0; the dwords +4 .. +0x28 are
   zeroed (the original does not touch +0x2C .. +0x37) */
CAnimalQuotas *CAnimalQuotas::Construct()
{
    util::CRandom *block = util::NewBytes<util::CRandom>(sizeof(util::CRandom));
    if (block != 0) {
        block->seed = 0x12CC2A5;
        block->counter = 0;
    }
    random = block;
    uint32_t *w = (uint32_t *)this;
    for (int i = 1; i <= 10; i++)
        w[i] = 0;
    return this;
}

/* 0x413F90 (fastcall): if the random block is set, free it and clear the pointer */
void CAnimalQuotas::ReleaseRandom()
{
    if (random != 0) {
        game_delete(random);
        random = 0;
    }
}

/* 0x4141E0 (thiscall): the limit of the first triple; 0x414260 and 0x4142C0 take the second and third */
void CAnimalQuotas::SetLimit(int slot, int value)
{
    switch (slot) {
    case 1: limit1 = value; break;
    case 2: limit2 = value; break;
    case 3: limit3 = value; break;
    }
}

/* the rule object of the animals (the object at 0xA32A28, its +0x24 member; no RTTI, a guess): vtable slot 0x28 is
   the rule test (rule, x, y) */
static int AnimalRuleAllows(int rule, int x, int y)
{
    void *hub = game::simulation::CLogic::Current();
    void *rules = *(void **)((char *)hub + 0x24);
    return ((int (CC_THISCALL *)(void *, int, int, int))VFUNC(rules, 10))(rules, rule, x, y);
}

/* a quota triple (limit, count, overflow): a counted position adds one to the count, and when the count reaches the
   limit the overflow goes up */
static int CountInTriple(int *triple, int allowed)
{
    if (!allowed)
        return 0;
    int count = triple[1] + 1;
    triple[1] = count;
    if (triple[0] <= count)
        triple[2]++;
    return allowed; /* the original leaves the rule test's value in eax, and callers read it */
}

/* 0x4141F0 (thiscall, two arguments): the draw of the random block (state, then count) picks the rule */
int CAnimalQuotas::CountRandomKind(int x, int y)
{
    int rule = (int)((random->Next() % 3) + 0xB);
    return CountInTriple(&limit1, AnimalRuleAllows(rule, x, y));
}

/* 0x414270 (thiscall, two arguments) */
int CAnimalQuotas::CountKind14(int x, int y)
{
    return CountInTriple(&limit2, AnimalRuleAllows(0xE, x, y));
}

/* 0x4142D0 (thiscall, two arguments) */
int CAnimalQuotas::CountKind15(int x, int y)
{
    return CountInTriple(&limit3, AnimalRuleAllows(0xF, x, y));
}

/* 0x414330 (thiscall, two arguments): the fourth quota (+0x2C .. +0x34), not set by the initialiser */
int CAnimalQuotas::CountKind17(int x, int y)
{
    return CountInTriple((int *)((char *)this + 0x2C), AnimalRuleAllows(0x11, x, y));
}

/* the hook entries */
}
}

game::animals::CAnimalQuotas *CC_FASTCALL S4R_CAnimalQuotas_Construct(game::animals::CAnimalQuotas *self) { return self->Construct(); }
void CC_FASTCALL S4R_CAnimalQuotas_ReleaseRandom(game::animals::CAnimalQuotas *self) { self->ReleaseRandom(); }
void CC_THISCALL S4R_CAnimalQuotas_SetLimit1(game::animals::CAnimalQuotas *self, int value) { self->SetLimit(1, value); }
void CC_THISCALL S4R_CAnimalQuotas_SetLimit2(game::animals::CAnimalQuotas *self, int value) { self->SetLimit(2, value); }
void CC_THISCALL S4R_CAnimalQuotas_SetLimit3(game::animals::CAnimalQuotas *self, int value) { self->SetLimit(3, value); }
int CC_THISCALL S4R_CAnimalQuotas_CountRandomKind(game::animals::CAnimalQuotas *self, int x, int y) { return self->CountRandomKind(x, y); }
int CC_THISCALL S4R_CAnimalQuotas_CountKind14(game::animals::CAnimalQuotas *self, int x, int y) { return self->CountKind14(x, y); }
int CC_THISCALL S4R_CAnimalQuotas_CountKind15(game::animals::CAnimalQuotas *self, int x, int y) { return self->CountKind15(x, y); }
int CC_THISCALL S4R_CAnimalQuotas_CountKind17(game::animals::CAnimalQuotas *self, int x, int y) { return self->CountKind17(x, y); }

/* the moves of the animal kinds (thiscall on the quota object; not rebuilt): 0x414370 (ret 0x14) takes the direction of
   the effect too; 0x4145F0 and 0x414880 (ret 0x10) do not */
using GrazingMoveFn = bool (CC_THISCALL *)(game::animals::CAnimalQuotas *self, int32_t effect, int32_t x, int32_t y,
                                           uint32_t direction, uint32_t stepAndDirection);
using AnimalMoveFn = bool (CC_THISCALL *)(game::animals::CAnimalQuotas *self, int32_t effect, int32_t x, int32_t y,
                                          uint32_t stepAndDirection);

namespace game {
namespace animals {

bool CAnimalQuotas::StayMove(int32_t, int32_t, int32_t, uint32_t)
{
    return true;
}

void CAnimalQuotas::ContinueAnimalMove(int32_t effect, int32_t, int32_t, uint32_t stepAndDirection)
{
    game::CEffects *const effects = game::simulation::CLogic::Current()->effects;
    uint32_t kind, x, y, direction;
    effects->SampleEntry(effect, &kind, &x, &y, &direction);
    const int32_t cellX = static_cast<int32_t>(x);
    const int32_t cellY = static_cast<int32_t>(y);
    constexpr uint32_t firstKind = 0xB;
    bool moved;
    switch (kind) {
    case 0xB:
    case 0xC:
    case 0xD:
        moved = reinterpret_cast<GrazingMoveFn>(0x00414370)(this, effect, cellX, cellY, direction, stepAndDirection);
        break;
    case 0xE:
        moved = reinterpret_cast<AnimalMoveFn>(0x004145F0)(this, effect, cellX, cellY, stepAndDirection);
        break;
    case 0xF:
    case 0x10:
        moved = reinterpret_cast<AnimalMoveFn>(0x00414880)(this, effect, cellX, cellY, stepAndDirection);
        break;
    case 0x11:
    case 0x12:
        moved = StayMove(effect, cellX, cellY, direction);
        break;
    default:
        return;
    }
    if (!moved)
        return;
    const AnimalKind *const entry = FindEffect(static_cast<int>(kind - firstKind));
    if (entry->sound == 0)
        return;
    resources::CSoundManager *const sounds = resources::CSoundManager::Current();
    if (sounds->IsRunning(static_cast<unsigned>(effects->ReadEntryValue(effect))))
        return;
    effects->WriteEntryValue(effect, -1);

    /* the sound only plays when the animal is at most one 16x16 block away from the middle of the screen */
    engine::IGfxEngine *const gfx = engine::IGfxEngine::Current();
    const int32_t halfHeight = gfx->GetOutputHeight() >> 1;
    const int32_t halfWidth = gfx->GetOutputWidth() >> 1;
    /* the original's two locals are not set before the call: the second holds the last argument, the first is stack rest */
    int centerX = -1;
    int centerY = static_cast<int>(stepAndDirection);
    gfx->GetClosestMapPoint(halfWidth, halfHeight, centerX, centerY);
    if (centerY < 0 || centerX < 0)
        return;
    const int32_t dx = (cellX >> 4) - (centerX >> 4);
    const int32_t dy = (cellY >> 4) - (centerY >> 4);
    if (dx < -1 || dx > 1 || dy < -1 || dy > 1)
        return;
    if (entry->soundInterval != 100 && crt_rand() % 100 + 1 > entry->soundInterval)
        return;
    if (!game::map::CFogging::Current()->CallIsCellVisible(cellX, cellY))
        return;
    const unsigned handle = sounds->PlaySoundFXAt(static_cast<unsigned>(entry->sound), cellX, cellY, 0);
    effects->WriteEntryValue(effect, static_cast<int32_t>(handle));
}

}
}

void CC_THISCALL S4R_CAnimalQuotas_ContinueAnimalMove(game::animals::CAnimalQuotas *self, int32_t effect, int32_t unused1,
                                                     int32_t unused2, uint32_t stepAndDirection)
{
    self->ContinueAnimalMove(effect, unused1, unused2, stepAndDirection);
    S4R_NO_TAIL_JUMP();
}

bool CC_THISCALL S4R_CAnimalQuotas_StayMove(game::animals::CAnimalQuotas *self, int32_t effect, int32_t x, int32_t y,
                                           uint32_t direction)
{
    const bool result = self->StayMove(effect, x, y, direction);
    S4R_NO_TAIL_JUMP();
    return result;
}
