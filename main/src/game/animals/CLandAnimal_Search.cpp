/* CLandAnimal_Search.cpp - CLandAnimal (CLandAnimal.hpp): the search helpers of the land animal's target search (0x418BD0):
   0x418B90, 0x418BA0 (the direction list), 0x4190D0, 0x4190A0 (cell tests), 0x4191C0 (neighbour object test), 0x419010
   (direction of a target), 0x4187D0 (feasibility of a cell for the kind), 0x4187B0, 0x418860, 0x418A70 (direction choice). */
#include "s4.h"
#include "game/MapPosition.hpp"
#include "game/animals/CLandAnimal.hpp"
#include "game/animals/CAnimalKind.hpp"

namespace game {
namespace animals {

#define SEARCH_DIR_PAIRS     ((int *)0x005F7F68)          /* six (dx, dy) pairs, 8 bytes each */
#define SEARCH_DIR_ENCODED   ((uint32_t *)0x005F7FC8)     /* six encoded deltas (dy << 16 | dx) */
#define SEARCH_CELL_WORDS    GAME_VAR(uint16_t *, 0x006829A4)   /* a word per cell (object of the cell) */
#define SEARCH_CELL_OBJ      GAME_VAR(uint16_t *, 0x00681E08)   /* a word per cell (object id) */
#define SEARCH_CELL_FLAGS    GAME_VAR(uint8_t *, 0x00681CF0)    /* flags per cell: bit 0, bit 2, bit 4 */
#define SEARCH_GRID          GAME_VAR(int, 0x006829A8)          /* the map size */
#define SEARCH_RANDOM        GAME_VAR(uint8_t *, 0x00A32A04)    /* the generator object: seed +0x4C, counter +0x50 */
#define SEARCH_RECORDS       ((uint8_t *)0x007DB3A8)            /* 42-byte records, index = y * 64 + x */
#define SEARCH_RECORD_WORDS  ((uint16_t *)0x009A4698)           /* 20-byte entries, index = cell */

/* the direction list of the search (0x418B90 clears it, 0x418BA0 appends a direction once) */
struct SearchList {
    int      count;      /* +0x00 */
    uint32_t mask;       /* +0x04: bit d set when d is in the list */
    int      items[6];   /* +0x08 */
};

uint32_t AnimalNextRandom()
{
    uint8_t *g = SEARCH_RANDOM;
    uint32_t counter = *(uint32_t *)(g + 0x50) + 1;
    *(uint32_t *)(g + 0x50) = counter;
    uint32_t seed = *(uint32_t *)(g + 0x4C) * 0x6C078965u + 1;
    *(uint32_t *)(g + 0x4C) = seed;
    return seed >> 16;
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
    if (SEARCH_CELL_FLAGS[cell] & 1)
        return false;
    if (SEARCH_CELL_WORDS[cell] != 0)
        return false;
    if (SEARCH_CELL_OBJ[cell] != 0)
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
        unsigned p = encPos + SEARCH_DIR_ENCODED[k];
        if (p == self)
            continue;
        unsigned cell = EncodedToCell(p);
        if (SEARCH_CELL_OBJ[cell] > 0)
            return true;
    }
    return false;
}

/* 0x419010 (thiscall, one argument: the encoded target; ret 4): the direction index (0..5) from the animal to the target
   by the signs of the differences, 3 for (-1, +1), 0 for (+1, -1), otherwise the index of the pair; -1 when none */
int CLandAnimal::TargetDirection(unsigned target)
{
    const game::MapPosition targetAt(static_cast<int>(target));
    int ax = pos.FineX();
    int ay = pos.FineY();
    int tx = targetAt.FineX();
    int ty = targetAt.y;   /* the target is unsigned, so its y word is not sign-extended */
    int dx = (tx < ax) ? -1 : ((tx > ax) ? 1 : 0);
    int dy = (ty < ay) ? -1 : ((ty > ay) ? 1 : 0);
    if (dx == -1 && dy == 1)
        return 3;
    if (dx == 1 && dy == -1)
        return 0;
    for (int i = 0; i < 6; ++i) {
        if (SEARCH_DIR_PAIRS[2 * i] == dx && SEARCH_DIR_PAIRS[2 * i + 1] == dy)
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
    uint8_t *rec = SEARCH_RECORDS + 42 * index;
    AnimalKind *kind = (AnimalKind *)kindEntry;
    int landType = kind->landType;
    if (landType == 9) {
        bool word = SEARCH_RECORD_WORDS[index * 10] > 0;   /* lea ecx,[edx+edx*4]; cmp word [ecx*4+0x9a4698]: 20 bytes */
        return word && (rec[0x20] == 0);
    }
    int rangeA = kind->rangeA;
    if (rangeA > 0) {
        int w = *(uint16_t *)(rec + 0x0E);
        if (w < rangeA || w >= kind->rangeB)
            return false;
    }
    if (landType == 8)
        return rec[0x20] > 0x78;
    return rec[0x21] > 0x78;
}

/* 0x4187B0 (thiscall, no arguments; ret 0): the feasibility of the animal's own cell, (x = (pos >> 4) & 0xFFF, y = pos >> 20) */
bool CLandAnimal::FeasibleHere()
{
    int x = pos.CellX();
    int y = pos.CellY();
    return Feasible(x, y);
}

/* 0x418860 (thiscall, no arguments; ret 0): the six directions that are feasible from the animal's cell; one of them is chosen
   with the generator (index = rand % count); -1 when none */
int CLandAnimal::ChooseFeasible()
{
    SearchList list;
    SearchListClear(&list);
    int ax = pos.CellX();
    int ay = pos.CellY();
    for (int k = 0; k < 6; ++k) {
        int nx = SEARCH_DIR_PAIRS[2 * k] + ax;
        int ny = SEARCH_DIR_PAIRS[2 * k + 1] + ay;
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
    int base = TargetDirection(field9C) - 3;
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
    if (CellFree(EncodedToCell(pos + SEARCH_DIR_ENCODED[base]))) {
        items[count++] = base;
    }
    if (CellFree(EncodedToCell(pos + SEARCH_DIR_ENCODED[before]))) {
        items[count++] = before;
    }
    if (CellFree(EncodedToCell(pos + SEARCH_DIR_ENCODED[after]))) {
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
        unsigned c = animalCell + (unsigned)((int *)0x00681E20)[k];
        if (SEARCH_CELL_FLAGS[c] & 1)
            states[k] = 3;
        else if (SEARCH_CELL_OBJ[c] != 0)
            states[k] = 2;
        else
            states[k] = ((((uint8_t *)0x00681E04)[c] & 7) >= 7) ? 1 : 0;
    }

    int dir = -1;
    if (field60 == 3) {
        if (field90 < 0 || fieldA4 == -1)
            fieldA4 = ChooseNearDirection();
        dir = fieldA4;
        int counter = field90 + 1;
        field90 = counter;
        if (counter > 4)
            field90 = -1;
    } else if (field8C > 8) {
        if (FeasibleHere()) {
            posCopy = (int)pos;
        } else {
            int d = ChooseFeasible();
            if (d < 0)
                d = TargetDirection((unsigned)posCopy);
            dir = d;
        }
        field8C = 0;
    }

    if (dir == -1)
        dir = (int)(int8_t)byte44;

    int prev = (dir == 0) ? 5 : dir - 1;
    int next = (dir == 5) ? 0 : dir + 1;
    uint32_t rng = AnimalNextRandom();

    /* the previous direction: free, no neighbour object -> listed */
    unsigned pp = pos + SEARCH_DIR_ENCODED[prev];
    if (CellFreeAndState(EncodedToCell(pp)) && !NeighbourHasObject(pp))
        SearchListAdd(&list, prev);

    /* the current direction: free, no neighbour object, the random value below 0xB333: a state 0 gives the direction */
    unsigned cp = pos + SEARCH_DIR_ENCODED[dir];
    if (CellFreeAndState(EncodedToCell(cp)) && !NeighbourHasObject(cp) && rng < 0xB333) {
        if (states[dir] == 0)
            return dir;
        SearchListAdd(&list, dir);
    }

    /* the next direction: free, no neighbour object -> listed */
    unsigned np = pos + SEARCH_DIR_ENCODED[next];
    if (CellFreeAndState(EncodedToCell(np)) && !NeighbourHasObject(np))
        SearchListAdd(&list, next);

    if (list.count == 0) {
        /* three steps of the ring from the next direction: free cells are listed */
        int d = next;
        int ax = pos.FineX();
        int ay = pos.FineY();
        for (int s = 0; s < 3; ++s) {
            d = (d == 5) ? 0 : d + 1;
            unsigned c = (unsigned)((ay + SEARCH_DIR_PAIRS[2 * d + 1]) * SEARCH_GRID + (ax + SEARCH_DIR_PAIRS[2 * d]));
            if (CellFreeAndState(c))
                SearchListAdd(&list, d);
        }
        if (list.count == 0) {
            /* the second pass: the six cells that are free and have an object of the animal's object list (slots 5 and 6) */
            void *objs = *(void **)((char *)this + 0x54);
            for (int k = 0; k < 6; ++k) {
                unsigned c = (unsigned)((ay + SEARCH_DIR_PAIRS[2 * k + 1]) * SEARCH_GRID + (ax + SEARCH_DIR_PAIRS[2 * k]));
                if (!CellFree(c))
                    continue;
                bool a = ((bool (CC_THISCALL *)(void *, int))VFUNC(objs, 5))(objs, (int)c);
                if (!a)
                    continue;
                bool b = ((bool (CC_THISCALL *)(void *, int))VFUNC(objs, 6))(objs, (int)c);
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
    unsigned pk = pos + SEARCH_DIR_ENCODED[pick];
    if (NeighbourHasObject(pk))
        return -1;
    return pick;
}

/* the cell index of an encoded position (x low word, y high word), the grid is SEARCH_GRID wide */
unsigned CLandAnimal::EncodedToCell(unsigned encPos)
{
    const game::MapPosition at(static_cast<int>(encPos));
    return (unsigned)at.y * (unsigned)SEARCH_GRID + at.x;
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
