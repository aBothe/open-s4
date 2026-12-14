/**
 * @file CCarrierRole.cpp
 * @brief CCarrierRole (RTTI)
 * @details
 *   `src/game/roles/CCarrierRole.cpp` (class CCarrierRole, vtable 0x5C6904, role id 1 = CARRIER)
 *   the carrier role, partly rebuilt. Rebuilt and hooked: QueueStep (0x445DC0, slot 9), LogicUpdate (0x445880, slot 10: states 10 to 39, with the walk, the random task, the object goals, the release and the pile search of state 39 (0x445B61)), Release16 (0x445E80, slot 16: statistics 0x4A16C0, cell marks 0x41B6F0, the eco sector via 0x49C370 / 0x49BF00, then the base release 0x459470), Construct (0x4450E0, the factory's case 1 of CSettlerCensus::CreateRole: the base constructor, vtable 0x5C6904, cleared fields and the random word +0x36 from the generator at 0xA32A04; the bytes +0x2D and +0x2E are base padding, kept as bytes). Boundary (original): the handler (0x445FE0, slot 14: dispatch rebuilt in the notes only; cases 24, 25 and 27 not read), the destructor (0x445160), the dump (0x445320), and the vtable slots 3 (0x445440), 5 (0x4454E0), 6 (0x445510), 7 (0x4455F0), 8 (0x445800), 11 (0x445450), 18 (0x445140), 20 (0x4465E0), 21 (0x446640), 28 (0x4466B0), 29 (0x4466A0). The callees 0x459020, 0x479FD0, 0x4466C0, 0x459790, 0x458FE0, 0x4742F0, 0x459470 and the statistics are the same boundaries as the other roles. Checked: 902 hooks, 0 mismatches; hunt map 60 s with the carrier hooks on and off: 361 of 361 trace lines identical, no crashes. States 6, 16, 17, 18, 19, 21 and 22 ran on that map; the other states are verified only by reading the code. The release's last assumption: the object release (vt16) uses the settler's id from a stack slot (not verified by a run).
 */

/* CCarrierRole.cpp - CCarrierRole (CCarrierRole.hpp): 0x445DC0 (QueueStep, slot 9), 0x445880 (LogicUpdate, slot 10) */
#include "game/Landscape.hpp"
#include "s4.h"
#include "game/CPileManager.hpp"
#include "game/roles/settlers/CCarrierRole.hpp"
#include "game/CPileManager.hpp"
#include "game/roles/settlers/SettlerConstants.hpp"
#include "game/CPileManager.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/CPileManager.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/CPileManager.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/CPileManager.hpp"
#include "game/CObjectList.hpp"
#include "game/CPileManager.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/objects/ObjectKind.hpp"

using game::simulation::CObjectList;

#define CARRIER_CELL_OBJECTS GAME_VAR(uint16_t *, 0x00681DFC)    /* cell -> object id (neighbours of the search) */
#define CARRIER_START_CELLS  GAME_VAR(uint16_t *, 0x009A4124)    /* cell -> object id (the settler's cell) */
#define CARRIER_KIND_RECORDS ((uint32_t *)0x009040FC)            /* records of 20 bytes, the low word is the kind */
#define CARRIER_SEARCH_COUNT GAME_VAR(uint16_t, 0x0066E5FA)      /* the number of search offsets minus one */
#define CARRIER_SEARCH_TABLE 0x0066E6ED                          /* (dx, dy) pairs, 4 bytes per step */
#define CARRIER_RANDOM       GAME_VAR(uint8_t *, 0x00A32A04)     /* the random generator object */

/* the task of a carry: vtable 0x5C2524 (guess: CEntityTask), type 0x11, sub-type 0xD (the pile search) or 0 (the object) */
#define CARRIER_TASK_VTABLE  ((void *)0x005C2524)
#define CARRIER_TASK_KIND    0x11
#define CARRIER_TASK_SUB     0xD

/* settler flag bits (ObjectBase::field14) */
#define CARRIER_SETTLER_FLAG_TASK 0x100000

/* original functions still called (their stack cleanup as in the disassembly) */
#define ORIG_4466C0  ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *, int, int))0x004466C0)   /* ret 0xC: role; settler, a, b */
#define ORIG_49C370(s, b, f) ((void (CC_THISCALL *)(void *, int, int))0x0049C370)(s, b, f)     /* ret 8: the eco sector */
#define ORIG_49BF00(s, b, f) ((void (CC_THISCALL *)(void *, int, int))0x0049BF00)(s, b, f)     /* ret 8: the eco sector */
#define STAT_OBJECT          ((void *)0x00779890)
#define CARRIER_SECTORS      ((void **)0x007798A4)    /* the eco sectors by group */

namespace game {
namespace roles {
namespace settlers {

namespace {

/* the signed division by 2, rounded toward zero, of the role's byte +6 (the task of states 20/22, 21 and 23) */
int HalfOfByte6(int v)
{
    return (v - (v >> 31)) >> 1;
}

}

/* 0x4450E0 (thiscall, no arguments; ret 0; returns this): the base constructor (ISettlerRole::Construct, 0x4586C0), then
   the carrier's vtable (0x5C6904) at +0, the bytes +0x2C and +0x2D and the words +0x2E, +0x30, +0x32 and +0x34 cleared, and
   the word +0x36 set to 300 + (seed >> 16) % 300, the seed of the random generator at *0xA32A04 (its counter at +0x50 is
   stepped, its seed at +0x4C takes the LCG step seed * 0x6C078965 + 1). */
CCarrierRole *CCarrierRole::Construct()
{
    ISettlerRole::Construct();
    vtable = (void *)0x005C6904;
    byte2C = 0;
    reinterpret_cast<uint8_t *>(this)[0x2D] = 0;     /* +0x2D: the base's padding byte, not named yet */
    *reinterpret_cast<uint16_t *>(reinterpret_cast<uint8_t *>(this) + 0x2E) = 0;   /* +0x2E: the base's padding word, not named yet */
    word30 = 0;
    word32 = 0;
    word34 = 0;
    uint8_t *rng = CARRIER_RANDOM;
    *(uint32_t *)(rng + 0x50) += 1;
    uint32_t seed = *(uint32_t *)(rng + 0x4C) * 0x6C078965u + 1;
    *(uint32_t *)(rng + 0x4C) = seed;
    word36 = (uint16_t)(300 + (seed >> 16) % 300);
    return this;
}

/* 0x445DC0 (thiscall, one argument: the settler; ret 4) */
void CCarrierRole::QueueStep(game::simulation::ObjectBase *settler)
{
    uint32_t *node = *(uint32_t **)((char *)settler + 0x5C);
    *(uint32_t *)((char *)settler + 0x5C) = *node;
    uint32_t *head = *(uint32_t **)((char *)settler + 0x58);
    uint32_t cur = *(uint32_t *)((char *)settler + 0x5C);
    if (cur != head[1]) {
        LogicStep(settler);
    } else {
        Release(settler);
    }
}

/* the release: the role's slot 16 with -1 (0x445D3B / 0x44597A) */
void CCarrierRole::Release(game::simulation::ObjectBase *settler)
{
    ReleaseVirtual(settler, -1);
}

/* 0x445E80 (thiscall, two arguments: the settler, the value; ret 8): the carrier's release. Records the settler in the
   statistics (0x4A16C0, object 0x779890), clears the cell mark of the walk (0x41B6F0) when the role's byte +0x2C is set,
   and, when the role's byte +0x2D is set, releases the work place: the settler's flag 0x20 gives the manager's slot 20 (and
   the object's slot 16); the eco sector of the group (table 0x7798A4) gets 0x49C370 (kinds 2, 3) or 0x49BF00 (kinds 0x2F,
   0x31, 0x32). Then the role's word +0x20 object is released (slot 16) and the base release (0x459470) runs. */
void CCarrierRole::Release16(game::simulation::ObjectBase *settler, int value)
{
    unsigned id = settler->id;
    unsigned player = (unsigned)(*((uint8_t *)settler + 0x20) >> 4);
    S4R_CEcoSectorManager_RemoveId(reinterpret_cast<game::ecosector::CEcoSectorManager *>(STAT_OBJECT), player, (int)id);

    int group;
    if (value > 0) {
        group = value;
    } else {
        unsigned cell = S4R_ObjectBase_CellIndex(reinterpret_cast<game::simulation::ObjectBase *>(settler));
        unsigned oid = CARRIER_CELL_OBJECTS[cell];
        group = (int)(CARRIER_KIND_RECORDS[oid * 5] >> 16);
    }

    uint8_t walkMark = byte2C;
    if (walkMark != 0) {
        int p = settler->pos;
        game::simulation::CPileManager::Instance()->DepositNear(p & 0xFFFF, p >> 16, (int)walkMark, 1);
    }
    byte2C = 0;

    if (*((uint8_t *)this + 0x2D) != 0) {
        if (*((uint8_t *)settler + 0x14) & 0x20) {
            game::simulation::ObjectBase *obj = CObjectList::Instance()[word20];
            void *mgr = *(void **)((char *)obj + 0x58);
            ((void (CC_THISCALL *)(void *, int))VFUNC(mgr, 20))(mgr, (int)id);
            if (*((uint8_t *)settler + 0x14) & 0x20)
                ((void (CC_THISCALL *)(void *, int))VFUNC(obj, 16))(obj, (int)id);
            word20 = 0;
        }
        void *sector = CARRIER_SECTORS[group];
        if (sector != NULL) {
            uint8_t b = *((uint8_t *)this + 0x2D);
            if (b == 2 || b == 3)
                ORIG_49C370(sector, (int)b, 1);
            else if (b == 0x32 || b == 0x2F || b == 0x31)
                ORIG_49BF00(sector, (int)b, 1);
        }
    }

    *((uint8_t *)this + 0x2D) = 0;
    if (word20 != 0) {
        game::simulation::ObjectBase *obj = CObjectList::Instance()[word20];
        ((void (CC_THISCALL *)(void *, int))VFUNC(obj, 16))(obj, (int)id);
    }
    ReleaseBase(settler, value);
    /* no tail jump: the hook thunk keeps its own ret 8 (checkrets cannot follow a jump through eax) */
    S4R_NO_TAIL_JUMP();
}

/* states 10 and 37 (0x445A9A): one walk step by the stored offsets; the flag 0x2000 when the state is 0x25 */
void CCarrierRole::WalkStep(game::simulation::ObjectBase *settler)
{
    if (byte2C != 0)
        *(uint16_t *)((char *)settler + 0x26) = (uint16_t)(*(uint16_t *)((char *)settler + 0x26) + byte2C);
    *((uint8_t *)settler + 0x24) = 1;
    int p = targetPos;
    int newp = (p & 0xFFFF) + ((((p >> 16) + (int)short10) << 16) + (int)short0E);
    int flag = (state == 0x25) ? 0x2000 : 0;
    targetPos = newp;
    game::roles::ISettlerRole::WalkSettler(settler, newp, flag);
    state = 6;
    *((uint8_t *)settler + 0x46) = 5;
    BaseStep(settler);
}

/* state 38 (0x445B61): the pile search. The settler's cell gives a kind; a spiral around the target object's position
   (its +0x50) looks for a neighbour cell of the same kind; the carry task (type 0x11, sub-type 0xD, at that cell) goes to
   the settler's slot 20. */
void CCarrierRole::PileSearch(game::simulation::ObjectBase *settler)
{
    if (*((uint8_t *)this + 0x2D) == 0 || word20 == 0 || word14 == 0 ||
        word30 == 0 || word32 == 0) {
        Release(settler);
        return;
    }
    game::simulation::ObjectBase *obj = CObjectList::Instance()[word20];
    ((void (CC_THISCALL *)(void *, int))VFUNC(obj, 16))(obj, (int)settler->id);
    word12 = settler->id;
    S4R_ISettlerRole_ReleaseKind(reinterpret_cast<game::roles::ISettlerRole *>(this), settler, 2, 1);
    S4R_ISettlerRole_ReleaseKind(reinterpret_cast<game::roles::ISettlerRole *>(this), settler, 3, 1);
    S4R_ISettlerRole_ReleaseKind(reinterpret_cast<game::roles::ISettlerRole *>(this), settler, 4, 1);
    ORIG_4466C0(this, settler, 1, 0);

    /* the time check: (settler[+0x3C] - settler[+0x38]) / 24, rounded toward zero, must be 0 unless the start is 0 */
    uint32_t a = *(uint32_t *)((char *)settler + 0x38);
    if (a != 0) {
        int diff = (int)(*(uint32_t *)((char *)settler + 0x3C) - a);
        int64_t prod = (int64_t)diff * (int64_t)(int32_t)0x2AAAAAABu;
        int q = (int)(prod >> 32);
        q >>= 2;
        q += ((unsigned)q >> 31);
        if (q != 0)
            return;
    }

    /* the start kind: the object on the settler's cell (table at 0x9A4124, kind of the record) */
    unsigned cell = (unsigned)settler->pos;
    unsigned startCell = ((unsigned)(cell >> 16) * (unsigned)game::Landscape::Get().Size()) + (cell & 0xFFFF);
    unsigned startId = CARRIER_START_CELLS[startCell];
    unsigned startKind = CARRIER_KIND_RECORDS[startId * 5] & 0xFFFF;

    int x0 = (int)(*(uint32_t *)((char *)obj + 0x50) & 0xFFFF);
    int y0 = (int)(*(uint32_t *)((char *)obj + 0x50) >> 16);
    int count = (int)CARRIER_SEARCH_COUNT;
    int size = game::Landscape::Get().Size();
    for (int i = 0; i <= count; ++i) {
        int dx = (int8_t)*(uint8_t *)(CARRIER_SEARCH_TABLE - 1 + 4 * i);
        int dy = (int8_t)*(uint8_t *)(CARRIER_SEARCH_TABLE + 4 * i);
        int cx = x0 + dx;
        int cy = y0 + dy;
        if ((unsigned)cx >= (unsigned)size || (unsigned)cy >= (unsigned)size)
            continue;
        unsigned id = CARRIER_CELL_OBJECTS[(unsigned)cy * (unsigned)size + (unsigned)cx];
        unsigned kind = CARRIER_KIND_RECORDS[id * 5] & 0xFFFF;
        if (kind != startKind)
            continue;

        /* found: the carry task at this cell goes to the settler */
        struct {
            void *vtbl;
            uint32_t kindOfTask;
            uint32_t sub;
            uint32_t zero0;
            uint32_t where;
            uint32_t zero1;
        } task = { CARRIER_TASK_VTABLE, CARRIER_TASK_KIND, CARRIER_TASK_SUB, 0, (uint32_t)(((unsigned)cy << 16) + (unsigned)cx), 0 };
        ((void (CC_THISCALL *)(void *, void *))VFUNC(settler, 20))(settler, &task);
        return;
    }
}

/* the states of the carrier's logic step (the role's state byte); the names are from what each case does */
enum class CarrierState : int {
    Walk = 10,                  /* walk step (WalkStep) */
    TaskFromByte6 = 16,         /* the task from byte +6 */
    RandomTask = 17,            /* a random task of 1 to 4 */
    WalkToWord14 = 18,          /* walk to the object of word +0x14, or release */
    WalkToWord2E = 19,          /* walk to the object of word +0x2E */
    HalfByte6Minus1 = 20,       /* half of byte +6, minus 1 */
    Byte7MinusOneTask = 21,     /* task half of byte +6; +0x24 is byte +7 minus 1 */
    HalfByte6MinusOne = 22,     /* the same as 20 */
    Byte6Task = 23,             /* the task is byte +6 */
    CarryToObject = 24,         /* the object of word +0x20 gets the settler (kinds 8 and 4) */
    CarryOrRelease = 26,        /* byte +0x2D: carry (0x4466C0) or release */
    CarryTaskSubType0 = 39,     /* the object's carry task, sub-type 0 (0x445A30) */
    PileSearch = 38,            /* pile search (PileSearch, 0x445B61) */
    WalkAlt = 37,               /* walk step (WalkStep), the second state of it */
};
/* 0x445880 (thiscall, one argument: the settler; ret 4) */
void CCarrierRole::LogicUpdate(game::simulation::ObjectBase *settler)
{
    *(uint32_t *)((char *)settler + 0x14) &= 0xFFEFFFFFu;   /* clears the 0x100000 flag */
    game::roles::ISettlerRole::SetCursor(settler, reinterpret_cast<const uint8_t *>(*(int *)((char *)settler + 0x5C) + 8));

    int st = (int8_t)state;
    if ((unsigned)(st - 10) > 0x1D)
        return;

    switch (static_cast<CarrierState>(st)) {
    case CarrierState::Walk:
    case CarrierState::WalkAlt:
        WalkStep(settler);
        return;

    case CarrierState::TaskFromByte6:                             /* 0x445906: the task from the role's byte +6, the settler's +0x24 zeroed */
        *((uint8_t *)settler + 0x46) = 0x0A;
        *((uint8_t *)settler + 0x24) = 0;
        settler->SetTaskByManager((int)(int8_t)byte6);
        return;

    case CarrierState::RandomTask: {                           /* 0x4458D9: a random task of 1 to 4 */
        *((uint8_t *)settler + 0x46) = 0;
        uint32_t counter = *(uint32_t *)(CARRIER_RANDOM + 0x50) + 1;
        *(uint32_t *)(CARRIER_RANDOM + 0x50) = counter;
        uint32_t seed = *(uint32_t *)(CARRIER_RANDOM + 0x4C) * 0x6C078965u + 1;
        *(uint32_t *)(CARRIER_RANDOM + 0x4C) = seed;
        settler->SetTaskByManager((int)(((seed >> 16) & 3) + 1));
        return;
    }

    case CarrierState::WalkToWord14: {                           /* 0x445971: walk to the object of the role's word +0x14, or release */
        uint16_t w14 = word14;
        if (w14 == 0) {
            Release(settler);
            return;
        }
        game::simulation::ObjectBase *target = CObjectList::Instance()[w14];
        *(int *)((char *)this + 0x1C) = settler->pos;
        game::roles::ISettlerRole::WalkSettler(settler, target->pos, 0x1000);
        state = 6;
        *((uint8_t *)settler + 0x46) = 5;
        BaseStep(settler);
        return;
    }

    case CarrierState::WalkToWord2E: {                           /* 0x4459C0: walk to the object of the role's word +0x2E, the counter +0x2C is added */
        uint16_t w2e = *(uint16_t *)((char *)this + 0x2E);
        if (w2e == 0 || CObjectList::Instance()[w2e] == NULL) {
            Release(settler);
            return;
        }
        *(uint16_t *)((char *)settler + 0x26) = (uint16_t)(*(uint16_t *)((char *)settler + 0x26) + byte2C);
        game::simulation::ObjectBase *target = CObjectList::Instance()[w2e];
        game::roles::ISettlerRole::WalkSettler(settler, target->pos, 0x1000);
        state = 6;
        *((uint8_t *)settler + 0x46) = 5;
        BaseStep(settler);
        return;
    }

    case CarrierState::HalfByte6Minus1:
    case CarrierState::HalfByte6MinusOne:                             /* 0x44595D: half of the byte +6, minus 1 */
        *((uint8_t *)settler + 0x46) = 0x0A;
        settler->SetTaskByManager(HalfOfByte6((int)(int8_t)byte6) - 1);
        return;

    case CarrierState::Byte7MinusOneTask: {                           /* 0x445918: the settler's +0x24 is byte +7 minus 1 (0 when byte +7 is 0) */
        *((uint8_t *)settler + 0x46) = 0x0A;
        uint8_t b7 = (uint8_t)byte7;
        *((uint8_t *)settler + 0x24) = (b7 != 0) ? (uint8_t)(b7 - 1) : 0;
        settler->SetTaskByManager(HalfOfByte6((int)(int8_t)byte6));
        return;
    }

    case CarrierState::Byte6Task:                             /* 0x44594F: the task is byte +6 */
        *((uint8_t *)settler + 0x46) = 0x0A;
        settler->SetTaskByManager((int)(int8_t)byte6);
        return;

    case CarrierState::CarryToObject: {                           /* 0x445AFE: the object of the role's word +0x20 gets the settler (kinds 8 and 4) */
        if (word20 == 0)
            return;
        *(uint32_t *)((char *)settler + 0x14) &= ~0x100u;
        *((uint8_t *)settler + 0x46) = 0x0A;
        game::simulation::ObjectBase *obj = CObjectList::Instance()[word20];
        if (obj == NULL)
            return;
        if (obj->kind == game::simulation::ObjectKind::Building) {
            void *mgr = *(void **)((char *)obj + 0x58);
            ((void (CC_THISCALL *)(void *, void *, int))VFUNC(mgr, 19))(mgr, obj, (int)settler->id);
        }
        if (obj->kind == game::simulation::ObjectKind::VehicleAlt)
            ((void (CC_THISCALL *)(void *, int))VFUNC(obj, 32))(obj, (int)settler->id);
        return;
    }

    case CarrierState::CarryOrRelease:                             /* 0x445A14: when byte +0x2D is set, 0x4466C0(settler, 1, 1), else the release */
        if (*((uint8_t *)this + 0x2D) != 0)
            ORIG_4466C0(this, settler, 1, 1);
        else
            Release(settler);
        return;

    case CarrierState::CarryTaskSubType0: {                           /* 0x445A30: the object's carry task (sub-type 0), by the manager of the settler */
        if (*((uint8_t *)this + 0x2D) == 0 || word20 == 0) {
            Release(settler);
            return;
        }
        ORIG_4466C0(this, settler, 1, 0);
        void *ctx = *(void **)((char *)settler + 0x64);
        ((void (CC_THISCALL *)(void *, int))VFUNC(ctx, 12))(ctx, (int)word20);
        struct {
            void *vtbl;
            uint32_t one;
            uint32_t zero0;
            uint32_t object;
            uint32_t zero1;
            uint32_t zero2;
        } task = { CARRIER_TASK_VTABLE, 1, 0, word20, 0, 0 };
        ((void (CC_THISCALL *)(void *, void *))VFUNC(settler, 20))(settler, &task);
        return;
    }

    case CarrierState::PileSearch:
        PileSearch(settler);
        return;

    default:
        return;
    }
}

}
}
}

CC_THISCALL void S4R_CCarrierRole_QueueStep(game::roles::settlers::CCarrierRole *self, game::simulation::ObjectBase *settler)
{
    self->QueueStep(settler);
}

CC_THISCALL void S4R_CCarrierRole_LogicUpdate(game::roles::settlers::CCarrierRole *self, game::simulation::ObjectBase *settler)
{
    self->LogicUpdate(settler);
}

CC_THISCALL void S4R_CCarrierRole_Release16(game::roles::settlers::CCarrierRole *self, game::simulation::ObjectBase *settler, int value)
{
    self->Release16(settler, value);
}

game::roles::settlers::CCarrierRole *CC_THISCALL S4R_CCarrierRole_Construct(game::roles::settlers::CCarrierRole *self)
{
    return self->Construct();
}
