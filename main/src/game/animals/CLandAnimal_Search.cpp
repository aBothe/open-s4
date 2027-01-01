/* CLandAnimal_Search.cpp - CLandAnimal (CLandAnimal.hpp): the search helpers of the land animal's target search (0x418BD0):
   0x418B90, 0x418BA0 (the direction list), 0x4190D0, 0x4190A0 (cell tests), 0x4191C0 (neighbour object test), 0x419010
   (direction of a target), 0x4187D0 (feasibility of a cell for the kind), 0x4187B0, 0x418860, 0x418A70 (direction choice). */
#include "game/map/Landscape.hpp"
#include "msvc6.h"
#include "game/map/HexOffset.hpp"
#include "game/map/MapSector.hpp"
#include "game/map/MapPosition.hpp"
#include "game/animals/CLandAnimal.hpp"
#include "game/animals/CAnimalManager.hpp"
#include "game/map/CellObjectRecord.hpp"
#include "game/movement/WalkTables.hpp"
#include "game/animals/AnimalKind.hpp"
#include "game/CGameType.hpp"
#include "game/movement/CWalking.hpp"

namespace game {
namespace animals {


/* the direction list of the search (0x418B90 clears it, 0x418BA0 appends a direction once) */
struct SearchList {
    int      count;      /* +0x00 */
    uint32_t mask;       /* +0x04: bit d set when d is in the list */
    int      items[6];   /* +0x08 */
};

uint32_t AnimalNextRandom()
{
    return game::CGameType::Running().random.Next();
}

/* 0x418B90 (thiscall, ecx = the list; ret 0): the list is empty */
void SearchListClear(SearchList *list)
{
    list->count = 0;
    list->mask = 0;
}

/* 0x418BA0 (thiscall, ecx = the list, one argument: the direction; ret 4): the direction is added once */
void SearchListAdd(SearchList *list, int direction)
{
    if ((list->mask & (1u << direction)) == 0) {
        list->mask |= 1u << direction;
        list->items[list->count] = direction;
        list->count++;
    }
}

/* 0x4190D0 (thiscall, one argument: the cell index; ret 4): the cell is free: no object word (0x6829A4 and 0x681E08) and
   no flag bit 0 */
bool CLandAnimal::CellFree(unsigned cell)
{
    if (game::map::Landscape::Get().CellFlags()[cell] & 1)
        return false;
    if (::game::map::Landscape::Get().ObjectStore()[cell] != 0)
        return false;
    if (::game::map::Landscape::Get().CellWords()[cell] != 0)
        return false;
    return true;
}

/* 0x4190A0 (thiscall, one argument: the cell index; ret 4): the cell is free and the state lookup of the kind agrees */
bool CLandAnimal::CellFreeAndState(unsigned cell)
{
    return CellFree(cell) && StateLookup(cell);
}

/* 0x4191C0 (thiscall, one argument: the encoded position; ret 4): one of the six neighbours (not the animal's own position)
   of the position has an object word (0x681E08) */
bool CLandAnimal::NeighbourHasObject(unsigned encPos)
{
    unsigned self = pos;
    for (int k = 0; k < 6; ++k) {
        unsigned p = encPos + reinterpret_cast<const uint32_t *>(game::movement::WalkTables::GoalSteps())[k];
        if (p == self)
            continue;
        unsigned cell = EncodedToCell(p);
        if (::game::map::Landscape::Get().CellWords()[cell] > 0)
            return true;
    }
    return false;
}

/* 0x419010 (thiscall, one argument: the encoded target; ret 4): the direction index (0..5) from the animal to the target
   by the signs of the differences, 3 for (-1, +1), 0 for (+1, -1), otherwise the index of the pair; -1 when none */
int CLandAnimal::TargetDirection(unsigned target)
{
    const game::map::MapPosition targetAt(static_cast<int>(target));
    int ax = pos.X();
    int ay = pos.Y();
    int tx = targetAt.X();
    int ty = targetAt.y;   /* the target is unsigned, so its y word is not sign-extended */
    int dx = (tx < ax) ? -1 : ((tx > ax) ? 1 : 0);
    int dy = (ty < ay) ? -1 : ((ty > ay) ? 1 : 0);
    if (dx == -1 && dy == 1)
        return 3;
    if (dx == 1 && dy == -1)
        return 0;
    for (int i = 0; i < 6; ++i) {
        if (game::map::HexOffset::Neighbours()[i].dx == dx && game::map::HexOffset::Neighbours()[i].dy == dy)
            return i;
    }
    return -1;
}

/* 0x4187D0 (thiscall, two arguments: x, y; ret 8): the cell (x, y) of the 64-wide grid is feasible for the kind: the
   kind's land type 9 needs the word 0x9A4698 and the record's byte +0x20 zero; otherwise the record's word +0x0E must be in
   the kind's range (rangeA, rangeB when rangeA > 0), and the record's byte +0x20 (type 8) or +0x21 must be below 0x78 */
bool CLandAnimal::Feasible(int x, int y)
{
    int index = x + (y << 6);
    const game::map::MapSector *rec = &game::map::MapSector::Table()[index];
    AnimalKind *kind = (AnimalKind *)kindEntry;
    int landType = kind->landType;
    if (landType == 9) {
        bool word = game::map::CellObjectRecord::At(index).firstObjectId > 0;   /* lea ecx,[edx+edx*4]; cmp word [ecx*4+0x9a4698]: 20 bytes */
        return word && (rec->level == 0);
    }
    int rangeA = kind->rangeA;
    if (rangeA > 0) {
        int w = rec->value;
        if (w < rangeA || w >= kind->rangeB)
            return false;
    }
    if (landType == 8)
        return rec->level > 0x78;
    return rec->weight[0] > 0x78;
}

/* 0x4187B0 (thiscall, no arguments; ret 0): the feasibility of the animal's own cell, (x = (pos >> 4) & 0xFFF, y = pos >> 20) */
bool CLandAnimal::FeasibleHere()
{
    int x = pos.BlockX();
    int y = pos.BlockY();
    return Feasible(x, y);
}

/* 0x418860 (thiscall, no arguments; ret 0): the six directions that are feasible from the animal's cell; one of them is chosen
   with the generator (index = rand % count); -1 when none */
int CLandAnimal::ChooseFeasible()
{
    SearchList list;
    SearchListClear(&list);
    int ax = pos.BlockX();
    int ay = pos.BlockY();
    for (int k = 0; k < 6; ++k) {
        int nx = game::map::HexOffset::Neighbours()[k].dx + ax;
        int ny = game::map::HexOffset::Neighbours()[k].dy + ay;
        if (Feasible(nx, ny)) {
            list.items[list.count] = k;
            list.count++;
        }
    }
    if (list.count > 0)
        return list.items[AnimalNextRandom() % (uint32_t)list.count];
    return -1;
}

/* 0x418A70 (thiscall, no arguments; ret 0): the direction next to the base direction of the target (0x419010 of the target
   at +0x9C): the base and its two neighbours of the six-step ring, the free ones form the list; a random one of them,
   or the base when none is free */
int CLandAnimal::ChooseNearDirection()
{
    int base = TargetDirection(scanTarget) - 3;
    if (base < 0)
        base += 6;
    int before = base - 1;
    if (before < 0)
        before += 6;
    int after = base + 1;
    if (after >= 6)
        after -= 6;

    int items[3];
    int count = 0;
    if (CellFree(EncodedToCell(pos + reinterpret_cast<const uint32_t *>(game::movement::WalkTables::GoalSteps())[base]))) {
        items[count++] = base;
    }
    if (CellFree(EncodedToCell(pos + reinterpret_cast<const uint32_t *>(game::movement::WalkTables::GoalSteps())[before]))) {
        items[count++] = before;
    }
    if (CellFree(EncodedToCell(pos + reinterpret_cast<const uint32_t *>(game::movement::WalkTables::GoalSteps())[after]))) {
        items[count++] = after;
    }
    if (count == 0)
        return base;
    return items[AnimalNextRandom() % (uint32_t)count];
}

/* 0x418BD0 (thiscall, no arguments; ret 0): the target search of the land animal. Returns the direction index (0..5) or -1.
   The six neighbours of the animal's cell get a state (3: flag bit 0; 2: an object word; 1: the type byte's low bits >= 7;
   0 otherwise). Animals in state 3 keep a direction (+0xA4) for up to five steps (+0x90), others look for a feasible cell
   (+0xA0) every time the counter (+0x8C) passes 8. The direction is then the current one, the next ones of the six-step ring
   (free cells with a neighbour object are dropped), or a random choice from the list. */
int CLandAnimal::TargetSearch()
{
    SearchList list;
    SearchListClear(&list);

    unsigned animalCell = EncodedToCell(pos);
    int states[6];
    for (int k = 0; k < 6; ++k) {
        unsigned c = animalCell + (unsigned)game::movement::WalkTables::NearOffsets()[k];
        if (game::map::Landscape::Get().CellFlags()[c] & 1)
            states[k] = 3;
        else if (::game::map::Landscape::Get().CellWords()[c] != 0)
            states[k] = 2;
        else
            states[k] = ((game::map::Landscape::Get().StepFlags()[c] & 7) >= 7) ? 1 : 0;
    }

    int dir = -1;
    if (state == 3) {
        if (keptDirectionSteps < 0 || keptDirection == -1)
            keptDirection = ChooseNearDirection();
        dir = keptDirection;
        int counter = keptDirectionSteps + 1;
        keptDirectionSteps = counter;
        if (counter > 4)
            keptDirectionSteps = -1;
    } else if (searchCounter > 8) {
        if (FeasibleHere()) {
            posCopy = (int)pos;
        } else {
            int d = ChooseFeasible();
            if (d < 0)
                d = TargetDirection((unsigned)posCopy);
            dir = d;
        }
        searchCounter = 0;
    }

    if (dir == -1)
        dir = (int)(int8_t)heading;

    int prev = (dir == 0) ? 5 : dir - 1;
    int next = (dir == 5) ? 0 : dir + 1;
    uint32_t rng = AnimalNextRandom();

    /* the previous direction: free, no neighbour object -> listed */
    unsigned pp = pos + reinterpret_cast<const uint32_t *>(game::movement::WalkTables::GoalSteps())[prev];
    if (CellFreeAndState(EncodedToCell(pp)) && !NeighbourHasObject(pp))
        SearchListAdd(&list, prev);

    /* the current direction: free, no neighbour object, the random value below 0xB333: a state 0 gives the direction */
    unsigned cp = pos + reinterpret_cast<const uint32_t *>(game::movement::WalkTables::GoalSteps())[dir];
    if (CellFreeAndState(EncodedToCell(cp)) && !NeighbourHasObject(cp) && rng < 0xB333) {
        if (states[dir] == 0)
            return dir;
        SearchListAdd(&list, dir);
    }

    /* the next direction: free, no neighbour object -> listed */
    unsigned np = pos + reinterpret_cast<const uint32_t *>(game::movement::WalkTables::GoalSteps())[next];
    if (CellFreeAndState(EncodedToCell(np)) && !NeighbourHasObject(np))
        SearchListAdd(&list, next);

    if (list.count == 0) {
        /* three steps of the ring from the next direction: free cells are listed */
        int d = next;
        int ax = pos.X();
        int ay = pos.Y();
        for (int s = 0; s < 3; ++s) {
            d = (d == 5) ? 0 : d + 1;
            unsigned c = (unsigned)((ay + game::map::HexOffset::Neighbours()[d].dy) * game::map::Landscape::Get().Size() + (ax + game::map::HexOffset::Neighbours()[d].dx));
            if (CellFreeAndState(c))
                SearchListAdd(&list, d);
        }
        if (list.count == 0) {
            /* the second pass: the six cells that are free and have an object of the animal's object list (slots 5 and 6) */
            game::movement::CWalking *const objs = walker; /* +0x54 */
            for (int k = 0; k < 6; ++k) {
                unsigned c = (unsigned)((ay + game::map::HexOffset::Neighbours()[k].dy) * game::map::Landscape::Get().Size() + (ax + game::map::HexOffset::Neighbours()[k].dx));
                if (!CellFree(c))
                    continue;
                const bool a = static_cast<uint8_t>(objs->CellFlagClear(static_cast<int>(c))) != 0; /* slot 5, al */
                if (!a)
                    continue;
                const bool b = static_cast<uint8_t>(objs->CellClosed(static_cast<int>(c))) != 0; /* slot 6, al */
                if (b)
                    SearchListAdd(&list, k);
            }
        }
    }

    if (list.count == 0)
        return -1;

    int pick = dir;
    if (!(rng < 0xB333 && (list.mask & (1u << dir)) != 0))
        pick = list.items[rng % (uint32_t)list.count];
    unsigned pk = pos + reinterpret_cast<const uint32_t *>(game::movement::WalkTables::GoalSteps())[pick];
    if (NeighbourHasObject(pk))
        return -1;
    return pick;
}

/* the cell index of an encoded position (x low word, y high word), the grid is SEARCH_GRID wide */
unsigned CLandAnimal::EncodedToCell(unsigned encPos)
{
    const game::map::MapPosition at(static_cast<int>(encPos));
    return (unsigned)at.y * (unsigned)game::map::Landscape::Get().Size() + at.x;
}

}
}

/* the hook entries (thiscall) */
uint8_t CC_THISCALL S4R_CLandAnimal_CellFree(game::animals::CLandAnimal *self, unsigned cell)
{
    return self->CellFree(cell) ? 1 : 0;
}

uint8_t CC_THISCALL S4R_CLandAnimal_CellFreeAndState(game::animals::CLandAnimal *self, unsigned cell)
{
    return self->CellFreeAndState(cell) ? 1 : 0;
}

uint8_t CC_THISCALL S4R_CLandAnimal_NeighbourHasObject(game::animals::CLandAnimal *self, unsigned encPos)
{
    return self->NeighbourHasObject(encPos) ? 1 : 0;
}

int CC_THISCALL S4R_CLandAnimal_TargetDirection(game::animals::CLandAnimal *self, unsigned target)
{
    return self->TargetDirection(target);
}

uint8_t CC_THISCALL S4R_CLandAnimal_Feasible(game::animals::CLandAnimal *self, int x, int y)
{
    return self->Feasible(x, y) ? 1 : 0;
}

uint8_t CC_THISCALL S4R_CLandAnimal_FeasibleHere(game::animals::CLandAnimal *self)
{
    return self->FeasibleHere() ? 1 : 0;
}

int CC_THISCALL S4R_CLandAnimal_ChooseFeasible(game::animals::CLandAnimal *self)
{
    return self->ChooseFeasible();
}

int CC_THISCALL S4R_CLandAnimal_ChooseNearDirection(game::animals::CLandAnimal *self)
{
    return self->ChooseNearDirection();
}

int CC_THISCALL S4R_CLandAnimal_TargetSearch(game::animals::CLandAnimal *self)
{
    return self->TargetSearch();
}

void CC_THISCALL S4R_SearchListClear(game::animals::SearchList *self)
{
    game::animals::SearchListClear(self);
}

void CC_THISCALL S4R_SearchListAdd(game::animals::SearchList *self, int direction)
{
    game::animals::SearchListAdd(self, direction);
}
