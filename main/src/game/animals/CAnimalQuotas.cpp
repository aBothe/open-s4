/**
 * @file CAnimalQuotas.cpp
 * @brief CAnimalQuotas (guess, no RTTI; the 0x38-byte object at manager+0x184)
 * @details
 *   its random block release 0x413F90 (`ReleaseRandom`). The quota counters (+0x08..+0x10) and the constructor 0x413F40 are still original.
 *
 *   `src/game/animals/CAnimalQuotas.cpp` (update)
 *   now also the constructor 0x413F40 (`Construct`: new random block, dwords +4..+0x28 zeroed; +0x2C..+0x37 untouched by the original) and the limits 0x4141E0, 0x414260, 0x4142C0 (`SetLimit`). Checked: Romans 1 seed trace identical with and without the hooks; the constructor runs once and the limits are set in the animal init (original). Also the four counters 0x4141F0 (`CountRandomKind`: the random block draws the frame 0xB + draw % 3 and CEffects::AddEntry, slot 0x28, adds it at (x, y)), 0x414270 (`CountKind14`), 0x4142D0 (`CountKind15`) and 0x414330 (`CountKind17`, the fourth triple at +0x2C). Checked: Romans 1 seed trace identical with and without the three; the calls: 40, 40 and 20 in a Romans 1 start (`CountKind17` was not reached there: its hook is verified by the stack check only).
 */

/*
 * CAnimalQuotas.cpp - CAnimalQuotas (CAnimalQuotas.hpp): the constructor 0x413F40, the release of the random block
 * 0x413F90 and the limits 0x4141E0, 0x414260, 0x4142C0.
 */
#include "game/RingStepTable.hpp"
#include "CFutureEvents.hpp"
#include "msvc6.h"
#include "msvc6_heap.h"
#include "util/GameHeap.hpp"
#include "game/animals/CAnimalQuotas.hpp"
#include "game/simulation/CLogic.hpp"
#include "game/animals/AnimalKind.hpp"
#include "game/animals/AnimalSpots.hpp"
#include "game/animals/CAnimalManager.hpp"
#include "game/map/Landscape.hpp"
#include "game/movement/WalkTables.hpp"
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
    pad04 = 0;
    limit1 = 0;
    count1 = 0;
    overflow1 = 0;
    limit2 = 0;
    count2 = 0;
    overflow2 = 0;
    limit3 = 0;
    count3 = 0;
    overflow3 = 0;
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

/* adds an effect entry for the frame at (x, y) (CEffects::AddEntry, vtable slot 10); the result is the entry index, 0 when
   none was free, and the quotas count the successful ones */
static int AddAnimalEffect(int frame, int x, int y)
{
    return static_cast<int>(game::simulation::CLogic::Current()->effects->CallAddEntry(static_cast<uint32_t>(frame), x, y));
}

/* a quota triple (limit, count, overflow): a counted position adds one to the count, and when the count reaches the
   limit the overflow goes up */
static int CountInTriple(int *triple, int entryIndex)
{
    if (!entryIndex)
        return 0;
    int count = triple[1] + 1;
    triple[1] = count;
    if (triple[0] <= count)
        triple[2]++;
    return entryIndex; /* the original leaves the entry index in eax, and callers read it */
}

/* 0x4141F0 (thiscall, two arguments): the draw of the random block (state, then count) picks the frame */
int CAnimalQuotas::CountRandomKind(int x, int y)
{
    int frame = (int)((random->Next() % 3) + 0xB);
    return CountInTriple(&limit1, AddAnimalEffect(frame, x, y));
}

/* 0x414270 (thiscall, two arguments) */
int CAnimalQuotas::CountKind14(int x, int y)
{
    return CountInTriple(&limit2, AddAnimalEffect(0xE, x, y));
}

/* 0x4142D0 (thiscall, two arguments) */
int CAnimalQuotas::CountKind15(int x, int y)
{
    return CountInTriple(&limit3, AddAnimalEffect(0xF, x, y));
}

/* 0x414330 (thiscall, two arguments): the fourth quota (+0x2C .. +0x34), not set by the initialiser */
int CAnimalQuotas::CountKind17(int x, int y)
{
    return CountInTriple(&limit4, AddAnimalEffect(0x11, x, y));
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

namespace game {
namespace animals {

namespace {

/* the headings of a move are the spiral entries from 7 on (the cells two steps away: twelve of them, and the original's
   wrap also lets the first entry of the next ring, heading 12, through) */
constexpr int32_t kFirstHeadingEntry = 7;
constexpr int32_t kLastHeading = 12;     /* a right turn past this goes to 0 */
constexpr int32_t kLeftWrapHeading = 11; /* a left turn below 0 goes here */
constexpr int32_t kTurnBack = 6;         /* added to the old heading when no turn finds a cell */
constexpr int kTurnTries = 12;

constexpr uint32_t kTurnChance = 0x4000;  /* a draw below this changes the heading (or the seagull's frame) */
constexpr uint32_t kRightChance = 0x8000; /* a draw below this turns right, otherwise left */

constexpr uint8_t kBlockedCellFlag = 0x04; /* CellFlags: an animal on such a cell is removed (guess) */
constexpr int32_t kRemovalResource = 0x40; /* the resource effect placed where such an animal was */
constexpr int32_t kRemovalResourceArg = 0x45;
constexpr int kOffScreen = 3; /* GetScreenOffsetsByMapIndices: an animal over the quota goes unless this is returned */

constexpr int32_t kGrazingSearchEntry = 19; /* the first spiral entry three steps away */
/* the dword at 0x66E634: its low word ends the spiral search of the butterflies (the name is a guess) */
uint32_t GrazingSearchEnd() { return GAME_VAR(uint32_t, ::game::RingStepTable::Bytes(0x7Cu)) & 0xFFFF; }

/* the cell of a spiral entry around (x, y); the entry is not range checked, as in the original */
void SpiralCell(int32_t entry, int32_t x, int32_t y, int32_t &cellX, int32_t &cellY)
{
    const int8_t *const step = game::movement::WalkTables::Spiral() + 4 * entry;
    cellX = x + step[0];
    cellY = y + step[1];
}

void HeadingCell(int32_t heading, int32_t x, int32_t y, int32_t &cellX, int32_t &cellY)
{
    SpiralCell(kFirstHeadingEntry + heading, x, y, cellX, cellY);
}

/* one heading to the right or to the left, as the draw says */
int32_t Turn(int32_t heading, uint32_t draw)
{
    if (draw < kRightChance) {
        ++heading;
        return heading > kLastHeading ? 0 : heading;
    }
    --heading;
    return heading < 0 ? kLeftWrapHeading : heading;
}

int32_t TurnedBack(int32_t heading)
{
    heading += kTurnBack;
    return heading > kLastHeading ? heading - kLastHeading : heading;
}

uint32_t Draw(util::CRandom &random) { return random.Step() >> 16; }

bool IsOverScreen(int32_t x, int32_t y)
{
    int offsetX, offsetY;
    return engine::IGfxEngine::GetScreenOffsetsByMapIndices(x, y, offsetX, offsetY) != kOffScreen;
}

bool IsBlockedCell(int32_t x, int32_t y)
{
    const game::map::Landscape land = game::map::Landscape::Get();
    return (land.CellFlags()[land.Size() * y + x] & kBlockedCellFlag) != 0;
}

/* the message to the object at CLogic +0x20 (virtual slot 3, five arguments) that moves the animal of an effect: the
   refilled entry's value, the effect with the target column, and the target row with the heading. The result is the
   byte the slot returns. */
bool SendMoveMessage(int32_t value, int32_t effect, int32_t targetX, int32_t targetY, uint32_t heading)
{
    constexpr int32_t kMessageType = 7;
    const uint32_t first = (static_cast<uint32_t>(targetX) << 16) | static_cast<uint32_t>(effect);
    const uint32_t second = (heading << 16) | static_cast<uint32_t>(targetY);
    return game::simulation::CLogic::Current()->futureEvents->CallSchedule(static_cast<FutureEventKind>(kMessageType), static_cast<uint32_t>(value), 0u, first, second);
}

/* a blocked cell: the effect of the animal goes and a resource effect takes its place */
void RemoveOnBlockedCell(game::CEffects *effects, int32_t effect, int32_t x, int32_t y)
{
    effects->ReleaseEntry(effect);
    effects->PlaceResourceEntry(kRemovalResource, kRemovalResourceArg, x, y, 0, 0, 0);
}

} // namespace

/* 0x414370 (thiscall, five arguments, ret 0x14): the next move of a butterfly (kinds 0xB .. 0xD), quota 1. The count in
   byte 1 of stepAndDirection is read only on a blocked cell, where every value leads to the removal. */
bool CAnimalQuotas::MoveButterfly(int32_t effect, int32_t x, int32_t y, uint32_t direction, uint32_t)
{
    if (overflow1 != 0 && IsOverScreen(x, y)) {
        game::simulation::CLogic::Current()->effects->ReleaseEntry(effect);
        --overflow1;
        --count1;
        return false;
    }
    if (IsBlockedCell(x, y)) {
        RemoveOnBlockedCell(game::simulation::CLogic::Current()->effects, effect, x, y);
        --count1;
        return false;
    }

    int32_t heading = static_cast<int32_t>(Draw(*random) % kTurnTries);
    int32_t targetX, targetY;
    HeadingCell(heading, x, y, targetX, targetY);
    if (!HasNeighbourCell10(targetX, targetY)) {
        bool found = false;
        for (int i = 0; i < kTurnTries && !found; ++i) {
            heading = Turn(heading, 0); /* always to the right */
            HeadingCell(heading, x, y, targetX, targetY);
            found = HasNeighbourCell10(targetX, targetY);
        }
        if (!found) {
            heading = TurnedBack(static_cast<int32_t>(direction));
            HeadingCell(heading, x, y, targetX, targetY);
        }
    }
    /* still no grass there: the first grass cell further out (the heading stays) */
    if (!HasNeighbourCell10(targetX, targetY)) {
        const int32_t end = static_cast<int32_t>(GrazingSearchEnd());
        for (int32_t entry = kGrazingSearchEntry; entry < end; ++entry) {
            SpiralCell(entry, x, y, targetX, targetY);
            if (IsCell10(targetX, targetY))
                break;
        }
    }

    game::CEffects *const effects = game::simulation::CLogic::Current()->effects;
    const int32_t value = effects->RefillEntry(effect, targetX, targetY, 0);
    if (value == 0)
        return true;
    const bool sent = SendMoveMessage(value, effect, targetX, targetY, static_cast<uint32_t>(heading) & 0xFF);
    if (!sent)
        game::simulation::CLogic::Current()->effects->ReleaseEntry(effect);
    return sent;
}

/* 0x4145F0 (thiscall, four arguments, ret 0x10): the next move of a bird (kind 0xE), quota 2 */
bool CAnimalQuotas::MoveBird(int32_t effect, int32_t x, int32_t y, uint32_t stepAndDirection)
{
    if (overflow2 != 0 && IsOverScreen(x, y)) {
        game::simulation::CLogic::Current()->effects->ReleaseEntry(effect);
        --overflow2;
        --count2;
        return false;
    }
    if (IsBlockedCell(x, y)) {
        RemoveOnBlockedCell(game::simulation::CLogic::Current()->effects, effect, x, y);
        --count2;
        return false;
    }

    int32_t heading = static_cast<int32_t>(stepAndDirection & 0xFF);
    if (Draw(*random) < kTurnChance)
        heading = Turn(heading, Draw(*random));
    int32_t targetX, targetY;
    HeadingCell(heading, x, y, targetX, targetY);
    bool found = HasNeighbourInTerrainSet(targetX, targetY);
    const uint32_t side = Draw(*random); /* drawn also when the first cell is taken */
    if (!found) {
        for (int i = 0; i < kTurnTries && !found; ++i) {
            heading = Turn(heading, side);
            HeadingCell(heading, x, y, targetX, targetY);
            found = HasNeighbourInTerrainSet(targetX, targetY);
        }
        if (!found) {
            /* the whole dword, not only the direction byte */
            heading = TurnedBack(static_cast<int32_t>(stepAndDirection));
            HeadingCell(heading, x, y, targetX, targetY);
        }
    }

    game::CEffects *const effects = game::simulation::CLogic::Current()->effects;
    const int32_t value = effects->RefillEntry(effect, targetX, targetY, 0);
    if (value == 0)
        return true;
    if (SendMoveMessage(value, effect, targetX, targetY, static_cast<uint32_t>(heading) & 0xFF))
        return true;
    game::simulation::CLogic::Current()->effects->ReleaseEntry(effect);
    --overflow2;
    --count2;
    return false;
}

/* 0x414880 (thiscall, four arguments, ret 0x10): the next move of a seagull (kinds 0xF and 0x10), quota 3 */
bool CAnimalQuotas::MoveSeagull(int32_t effect, int32_t x, int32_t y, uint32_t stepAndDirection)
{
    const uint32_t size = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    /* an animal that left the map: its quota counters go down, not below zero */
    const auto removeOffMap = [this, effect]() {
        game::simulation::CLogic::Current()->effects->ReleaseEntry(effect);
        if (overflow3 > 0)
            --overflow3;
        if (count3 > 0)
            --count3;
        return false;
    };
    if (static_cast<uint32_t>(x) >= size || static_cast<uint32_t>(y) >= size)
        return removeOffMap();
    if (overflow3 != 0 && IsOverScreen(x, y)) {
        game::simulation::CLogic::Current()->effects->ReleaseEntry(effect);
        --overflow3;
        --count3;
        return false;
    }

    /* the whole dword is the old heading here */
    int32_t heading = static_cast<int32_t>(stepAndDirection);
    const uint32_t turnDraw = Draw(*random);
    if (turnDraw < kTurnChance)
        heading = Turn(heading, Draw(*random));
    int32_t targetX, targetY;
    HeadingCell(heading, x, y, targetX, targetY);
    CAnimalManager &manager = CAnimalManager::Instance();
    const auto isSeagullCell = [&manager](int32_t cellX, int32_t cellY) {
        return manager.IsInCells154(cellX >> 4, cellY >> 4) && HasOpenNeighbour(cellX, cellY);
    };
    bool found = isSeagullCell(targetX, targetY);
    const uint32_t side = Draw(*random);
    if (!found) {
        for (int i = 0; i < kTurnTries && !found; ++i) {
            heading = Turn(heading, side);
            HeadingCell(heading, x, y, targetX, targetY);
            found = isSeagullCell(targetX, targetY);
        }
        if (!found) {
            heading = TurnedBack(static_cast<int32_t>(stepAndDirection));
            HeadingCell(heading, x, y, targetX, targetY);
        }
    }

    game::CEffects *const effects = game::simulation::CLogic::Current()->effects;
    const uint32_t mapSize = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    if (static_cast<uint32_t>(targetX) >= mapSize || static_cast<uint32_t>(targetY) >= mapSize)
        return removeOffMap();

    uint32_t kind, sampledX, sampledY, sampledDirection;
    effects->SampleEntry(effect, &kind, &sampledX, &sampledY, &sampledDirection);
    random->Step(); /* a draw whose value is not used */
    if (turnDraw < kTurnChance) {
        /* the other of the two seagull frames */
        game::simulation::CLogic::Current()->effects->SetEntryFrame(effect, kind == 0xF ? 0x10 : 0xF);
    }

    const int32_t value = game::simulation::CLogic::Current()->effects->RefillEntry(effect, targetX, targetY, 0);
    if (value == 0)
        return true;
    if (SendMoveMessage(value, effect, targetX, targetY, static_cast<uint32_t>(heading)))
        return true;
    game::simulation::CLogic::Current()->effects->ReleaseEntry(effect);
    --overflow3;
    --count3;
    return false;
}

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
        moved = MoveButterfly(effect, cellX, cellY, direction, stepAndDirection);
        break;
    case 0xE:
        moved = MoveBird(effect, cellX, cellY, stepAndDirection);
        break;
    case 0xF:
    case 0x10:
        moved = MoveSeagull(effect, cellX, cellY, stepAndDirection);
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
    if (!game::map::CFogging::Current()->IsCellVisible(cellX, cellY))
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

bool CC_THISCALL S4R_CAnimalQuotas_MoveButterfly(game::animals::CAnimalQuotas *self, int32_t effect, int32_t x, int32_t y,
                                                uint32_t direction, uint32_t stepAndDirection)
{
    const bool result = self->MoveButterfly(effect, x, y, direction, stepAndDirection);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CAnimalQuotas_MoveBird(game::animals::CAnimalQuotas *self, int32_t effect, int32_t x, int32_t y,
                                           uint32_t stepAndDirection)
{
    const bool result = self->MoveBird(effect, x, y, stepAndDirection);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CAnimalQuotas_MoveSeagull(game::animals::CAnimalQuotas *self, int32_t effect, int32_t x, int32_t y,
                                              uint32_t stepAndDirection)
{
    const bool result = self->MoveSeagull(effect, x, y, stepAndDirection);
    S4R_NO_TAIL_JUMP();
    return result;
}
