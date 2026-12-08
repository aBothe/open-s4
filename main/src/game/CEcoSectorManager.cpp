/* CEcoSectorManager.cpp - CEcoSectorManager (CEcoSectorManager.hpp): every 32nd tick it brings, per player, the vector of
   settler ids it holds to the size the player's value asks for */
#include "s4.h"

#define g_numPlayers  GAME_VAR(int, 0x007D207C)
#define FUN_004261d0_BuildingCount ((int (CC_THISCALL *)(void *, int, int, int))0x004261D0)
#define g_ecoSectorObjects ((CEcoSector **)0x007798A4) /* sectors by id */
#define g_ecoIterators     ((CEcoSectorIterator *)0x007D1BF0) /* per player, from player 1 */
#define g_slotIndexTable   GAME_VAR(uint16_t *, 0x00681DFC)

static_assert(offsetof(CEcoSectorManager, tickCounter) == 0x10014, "manager layout");
static_assert(offsetof(CEcoSectorManager, ids) == 0x1003C, "manager layout");

/* the event as the original builds it: no target handle (extra 0) */
static void SendEvent(char *obj, unsigned lParam)
{
    CEvn_Event ev(0x1B, 0, lParam);
    ev.extra   = 0;
    ev.handled = 0;
    ((void (CC_THISCALL *)(void *, CEvn_Event *))VFUNC(obj, 20))(obj, &ev);
}

/* ------------------------------------------------------------------------ */
/* CEcoSectorManager                                                         */
/* ------------------------------------------------------------------------ */

/* 0x4A1620 (ret 4): the manager's own value of a player (base[player]) plus the building counts
   (0x4261D0 of 0x6E4F80, types 0x2A, 0x29, 0x28) times three factors of the player's record
   (0x7D19B4 + 0x30 * player selects a 0x112F0-byte record) */
int CEcoSectorManager::Value(int p)
{
    if (p < 1 || p > 8)
        return 0;
    unsigned rec = *(unsigned *)(0x007D19B4 + 0x30 * p) * 70384u;
    void *counts = (void *)0x006E4F80;
    int a = FUN_004261d0_BuildingCount(counts, p, 0x2A, 1) * *(int *)(0x00695CC0 + rec);
    int b = FUN_004261d0_BuildingCount(counts, p, 0x29, 1) * *(int *)(0x00695970 + rec);
    int c = FUN_004261d0_BuildingCount(counts, p, 0x28, 1) * *(int *)(0x00695620 + rec);
    return base[p] + a + b + c;
}

/* 0x4A1190: per player, the wanted size is the target (0x72CEE8 + 0x10C * (p - 1)) minus the vector's
   size minus Value(p). Too many: the last ids get event 0x1B (wParam 0, lParam 0) and go back to their
   sector. Too few: the sectors of the player hand out a settler each, which gets event 0x1B with
   lParam 1 and is appended. */
void CEcoSectorManager::Step()
{
    for (int p = 1; p <= g_numPlayers; p++) {
        SUShortVector      *vec    = &ids[p];
        CEcoSectorIterator *iter   = &g_ecoIterators[p - 1];
        int                 target = *(int *)(0x0072CEE8 + 0x10C * (p - 1));
        int                 diff   = target - (int)vec->Size() - Value(p);

        if (diff < 0) {
            int n    = -diff;
            int size = (int)vec->Size();
            int k    = size < n ? size : n;
            if (k > 0) {
                int i = 0;
                do {
                    if (n == 0)
                        break;
                    unsigned id  = vec->last[-1];
                    char    *obj = (char *)CMapObject::Valid(id);
                    if (obj) {
                        SendEvent(obj, 0);
                        unsigned cell   = ((ObjectBase *)obj)->CellIndex();
                        unsigned rec    = *(unsigned *)(0x009040FC + 20 * g_slotIndexTable[cell]);
                        CEcoSector *sec = g_ecoSectorObjects[rec >> 16];
                        if (sec)
                            sec->Push(1, id);
                        vec->last--; /* the original also runs trivial copy / destroy helpers on ushorts */
                        n--;
                    }
                    /* an invalid id stays and is looked at again in the next round */
                } while (++i < k);
            }
        } else {
            while (diff > 0) {
                bool taken = false;
                iter->Reset();
                int it = iter->Next();
                if (!it)
                    break;
                for (;;) {
                    if (diff == 0)
                        break;
                    CEcoSector *sec = g_ecoSectorObjects[it];
                    if (sec && sec->owner == (unsigned)p) {
                        int id = sec->FirstId(1);
                        if (id) {
                            /* bug of the original kept: an object that is not valid (type != 1) gives a
                               null pointer which is used right away */
                            char *obj = (char *)CMapObject::Valid(id);
                            SendEvent(obj, 1);
                            uint16_t oid = *(uint16_t *)(obj + 8);
                            sec->Remove(oid);
                            vec->PushBack(oid);
                            taken = true;
                            diff--;
                        }
                    }
                    it = iter->Next();
                    if (!it)
                        break;
                }
                if (!taken)
                    break;
            }
        }
    }
}

/* 0x49FEE0 */
void CEcoSectorManager::Update()
{
    if (++tickCounter >= 0x20) {
        Step();
        tickCounter = 0;
    }
}

void CC_THISCALL S4R_CEcoSectorManager_Update(CEcoSectorManager *self) { self->Update(); }
void CC_THISCALL S4R_CEcoSectorManager_Step(CEcoSectorManager *self) { self->Step(); }
int CC_THISCALL S4R_CEcoSectorManager_Value(CEcoSectorManager *self, int player) { return self->Value(player); }
