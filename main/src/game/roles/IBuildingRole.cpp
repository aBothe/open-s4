/* IBuildingRole.cpp - IBuildingRole (IBuildingRole.hpp): 0x41CFB0 (slot 2), 0x429E00 (slot 4), 0x42A630 (slot 20),
   0x4297D0 (slot 27) and the forwarding and empty slots 9, 12, 15, 16, 18, 19, 21, 29, 31 */
#include "s4.h"
#include "msvc6.h"
#include "game/EntityConstants.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/ObjectIds.hpp"
#include "game/CBuilding.hpp"
#include "game/ObjectBase.hpp"
#include "game/roles/RoleConstants.hpp"
#include "resources/CGfxManager.hpp"
#include "resources/CSoundManager.hpp"

/* game globals */
#define ROLE_TICK_PTR     GAME_VAR(int *, 0x00A326C0)     /* the game type object: its first field is the tick */
#define ROLE_GFX()        static_cast<::resources::CGfxManager *>(GAME_VAR(void *, 0x00A32A1C))   /* the graphics manager */
#define ROLE_SOUND()      static_cast<::resources::CSoundManager *>(GAME_VAR(void *, 0x00A32A20)) /* the sound manager */

#define ORIG_STATE_TEST   ((bool (CC_CDECL *)(unsigned))0x004262E0) /* CALL_STATE_TEST: the state of the building's word at +0x0C */

namespace game {
namespace roles {

namespace {

/* the graphics job count of a building kind (0x586140, GfxBuildingFrames) */
unsigned JobCount(unsigned kind, unsigned job)
{
    return S4R_GfxBuildingFrames(ROLE_GFX(), (int)kind, job);
}

/* the next counter of a job: (counter + 1) modulo the count (a count of zero or less counts as one) */
uint32_t NextCycle(uint32_t counter, unsigned count)
{
    unsigned n = ((int)count > 0) ? count : 1u;
    return (counter + 1) % n;
}

/* a percent chance: 100 always plays; otherwise the draw rand() % 100 must not exceed the chance */
bool ChanceHit(uint8_t chance)
{
    if (chance == 100)
        return true;
    int draw = crt_rand() % 100;
    return !((int)chance < draw);
}

/* the sound of the building: the sound manager plays the id at the position (x low word, y high word) */
void PlaySoundAt(uint32_t id, int pos)
{
    int x = pos & 0xFFFF;
    int y = pos >> 16;
    S4R_CSoundManager_PlaySoundFXAt(ROLE_SOUND(), id, x, y, 0); /* 0x4F35F0, loop 0 */
}

/* the level part: the level advances when its count of steps is reached (0x42A0DF) */
void AdvanceLevel(IBuildingRole *role)
{
    uint8_t flags = role->levelFlags;
    if ((flags & 1) == 0) {
        role->level = 0;
        return;
    }
    uint8_t next = (uint8_t)(role->level + 1);
    role->levelCounter = 0;
    role->cycle = 0;
    role->level = next;
    if ((flags & 0x40) == 0) {
        role->levelLimit = role->nextLimit;
        role->levelFlags = (uint8_t)(flags | 0x40);
    } else {
        role->levelLimit = (uint8_t)S4R_GfxResourceFrames(ROLE_GFX(), next); /* 0x586810 */
        role->levelFlags = 0;
    }
}

}

/* 0x41CFB0 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor */
IBuildingRole *IBuildingRole::ScalarDeleting(unsigned flags)
{
    IBuildingRole *self = this;
    vtable = reinterpret_cast<void *>(game::roles::IBuildingRole::kVtable);
    if ((flags & 1) != 0)
        CALL_OPERATOR_DELETE(this);
    return self;
}

/* the ostream writes of the dump (the MSVC6 operator<< overloads; the IAT addresses as in CEcoSector_Save.cpp) */
#define ORIG_DUMP_HEADER   ((void (CC_THISCALL *)(void *, void *))0x00408740) /* ret 4: runs slot 0 and writes the first part */

/* 0x429070 (thiscall, one argument: the stream; ret 4): virtual slot 1. Each field is written as " value " (a space, the
   value, a space) in this order: the constant 4, active, flag05, ownerId, targetId, ticks, word0C, field10, word14,
   word16, word18, word1A, byte1C (bool), byte1D (bool), level, levelLimit, levelCounter, cycle, word168, word16A,
   levelFlags, nextLimit, extraSoundId, extraChance, extraTrigger, the ten job pairs and the ten sound slots (the rest
   of the list; the reader 0x428D70 fails on a save that stops here). */
void IBuildingRole::Dump(void *stream)
{
    ORIG_DUMP_HEADER(this, stream);
    void *s = stream;
    s = DUMP_CHAR(s, ' '); s = DUMP_UINT(s, 4);         s = DUMP_CHAR(s, ' ');
    s = DUMP_CHAR(s, ' '); s = DUMP_INT(s, active);     s = DUMP_CHAR(s, ' ');
    s = DUMP_CHAR(s, ' '); s = DUMP_INT(s, flag05);     s = DUMP_CHAR(s, ' ');
    s = DUMP_CHAR(s, ' '); s = DUMP_USHORT(s, ownerId); s = DUMP_CHAR(s, ' ');
    s = DUMP_CHAR(s, ' '); s = DUMP_USHORT(s, targetId); s = DUMP_CHAR(s, ' ');
    s = DUMP_CHAR(s, ' '); s = DUMP_SHORT(s, ticks);    s = DUMP_CHAR(s, ' ');
    s = DUMP_CHAR(s, ' '); s = DUMP_USHORT(s, word0C);  s = DUMP_CHAR(s, ' ');
    s = DUMP_CHAR(s, ' '); s = DUMP_INT(s, field10);    s = DUMP_CHAR(s, ' ');
    s = DUMP_CHAR(s, ' '); s = DUMP_USHORT(s, word14);  s = DUMP_CHAR(s, ' ');
    s = DUMP_CHAR(s, ' '); s = DUMP_USHORT(s, word16);  s = DUMP_CHAR(s, ' ');
    s = DUMP_CHAR(s, ' '); s = DUMP_USHORT(s, word18);  s = DUMP_CHAR(s, ' ');
    s = DUMP_CHAR(s, ' '); s = DUMP_USHORT(s, word1A);  s = DUMP_CHAR(s, ' ');
    s = DUMP_CHAR(s, ' '); s = DUMP_BOOL(s, byte1C != 0); s = DUMP_CHAR(s, ' ');
    s = DUMP_CHAR(s, ' '); s = DUMP_BOOL(s, byte1D != 0); s = DUMP_CHAR(s, ' ');
    s = DUMP_CHAR(s, ' '); s = DUMP_INT(s, level);      s = DUMP_CHAR(s, ' ');
    s = DUMP_CHAR(s, ' '); s = DUMP_INT(s, levelLimit); s = DUMP_CHAR(s, ' ');
    s = DUMP_CHAR(s, ' '); s = DUMP_INT(s, levelCounter); s = DUMP_CHAR(s, ' ');
    s = DUMP_CHAR(s, ' '); s = DUMP_INT(s, cycle);      s = DUMP_CHAR(s, ' ');
    s = DUMP_CHAR(s, ' '); s = DUMP_SHORT(s, word168);  s = DUMP_CHAR(s, ' ');
    s = DUMP_CHAR(s, ' '); s = DUMP_SHORT(s, word16A);  s = DUMP_CHAR(s, ' ');
    /* the rest of the original writer's list (0x4292D9..0x429510), read by raw offset as the original does */
    const uint8_t *raw = reinterpret_cast<const uint8_t *>(this);
    s = DUMP_CHAR(s, ' '); s = DUMP_INT(s, raw[0x16C]); s = DUMP_CHAR(s, ' ');
    s = DUMP_CHAR(s, ' '); s = DUMP_INT(s, raw[0x16D]); s = DUMP_CHAR(s, ' ');
    s = DUMP_CHAR(s, ' '); s = DUMP_INT(s, *reinterpret_cast<const uint32_t *>(raw + 0x170)); s = DUMP_CHAR(s, ' ');
    s = DUMP_CHAR(s, ' '); s = DUMP_INT(s, raw[0x174]); s = DUMP_CHAR(s, ' ');
    s = DUMP_CHAR(s, ' '); s = DUMP_INT(s, raw[0x175]); s = DUMP_CHAR(s, ' ');
    /* ten job pairs from +0x4C: each is two uints (the job, then the counter) */
    for (int k = 0; k < 10; ++k) {
        const uint8_t *job = raw + 0x4C + 8 * k;
        s = DUMP_CHAR(s, ' '); s = DUMP_UINT(s, *reinterpret_cast<const uint32_t *>(job)); s = DUMP_CHAR(s, ' ');
        s = DUMP_CHAR(s, ' '); s = DUMP_UINT(s, *reinterpret_cast<const uint32_t *>(job + 4)); s = DUMP_CHAR(s, ' ');
    }
    /* ten sound slots of 0x14 bytes from +0x9C. Each is written from its offsets T+1, T+2, T+3, T+4 (uint), T+8, T+9,
       T+0, T+12 (int), T+16, T+17 (the original's read order: T+4 is printed as uint, the others as int, the reader 0x428D70
       reads T+12 as int, so a value above 2^31 would fail the load) */
    for (int k = 0; k < 10; ++k) {
        const uint8_t *t = raw + 0x9C + 0x14 * k;
        s = DUMP_CHAR(s, ' '); s = DUMP_INT(s, t[1]); s = DUMP_CHAR(s, ' ');
        s = DUMP_CHAR(s, ' '); s = DUMP_INT(s, t[2]); s = DUMP_CHAR(s, ' ');
        s = DUMP_CHAR(s, ' '); s = DUMP_INT(s, t[3]); s = DUMP_CHAR(s, ' ');
        s = DUMP_CHAR(s, ' '); s = DUMP_UINT(s, *reinterpret_cast<const uint32_t *>(t + 4)); s = DUMP_CHAR(s, ' ');
        s = DUMP_CHAR(s, ' '); s = DUMP_INT(s, t[8]); s = DUMP_CHAR(s, ' ');
        s = DUMP_CHAR(s, ' '); s = DUMP_INT(s, t[9]); s = DUMP_CHAR(s, ' ');
        s = DUMP_CHAR(s, ' '); s = DUMP_INT(s, t[0]); s = DUMP_CHAR(s, ' ');
        s = DUMP_CHAR(s, ' '); s = DUMP_INT(s, *reinterpret_cast<const int32_t *>(t + 12)); s = DUMP_CHAR(s, ' ');
        s = DUMP_CHAR(s, ' '); s = DUMP_INT(s, t[16]); s = DUMP_CHAR(s, ' ');
        s = DUMP_CHAR(s, ' '); s = DUMP_INT(s, t[17]); s = DUMP_CHAR(s, ' ');
    }
}

/* 0x42A630 (thiscall, one argument, unused; ret 4): virtual slot 20, the init */
void IBuildingRole::Init()
{
    uint16_t owner = ownerId;
    active = 1;
    flag05 = 0;
    targetId = 0;
    g_objects[owner]->SetTaskByManager(1); /* 0x470C70 */
    byte1D = 0;
}

/* 0x4297D0 (thiscall, one argument; ret 4): virtual slot 27 */
int IBuildingRole::ScaledCount(int n)
{
    if (n <= 0)
        return 0;
    int v = (n - 5) / 2;
    return v > 0 ? v : 1;
}

/* 0x429E00 (thiscall, one argument: the building; ret 4): virtual slot 4, the base step of the building roles.
   Ticks since the last step, then the ten sound entries (rebuilt from the disassembly; the sound and graphics calls
   are the originals' helpers 0x4F35F0, 0x586140, 0x586810, 0x4262E0). */
void IBuildingRole::BaseStep(game::simulation::CBuilding *building)
{
    uint32_t now = (uint32_t)*ROLE_TICK_PTR;
    uint16_t delta = (uint16_t)(now - building->dword2C);
    ticks = delta;
    if (delta == 0)
        return;
    building->dword2C = now;

    unsigned kind = building->byte20 & 0xF;

    for (int i = 0; i < 10; i++) {
        Job &job = jobs[i];
        SoundSlot &slot = soundSlots[i];
        if (slot.active == 0)
            continue;

        /* the kinds 0 and 1 play only every third step */
        if (kind == 0 || kind == 1) {
            uint8_t r = (uint8_t)(slot.rate + 1);
            slot.rate = r;
            if (r <= 2)
                continue;
            slot.rate = 0;
        }

        switch (slot.mode) {
        case 0:
            job.counter = NextCycle(job.counter, JobCount(kind, job.job));
            break;

        case 1:
            if (slot.limit == 0) {
                /* countdown; at zero the entry activates and takes the job count as its limit */
                if (slot.counter > 0) {
                    slot.counter--;
                } else {
                    slot.active = 1;
                    slot.limit = (uint8_t)JobCount(kind, job.job);
                    job.counter = 0;
                }
            } else {
                uint32_t count = JobCount(kind, job.job);
                job.counter++;
                if (job.counter >= count) {
                    /* the job is complete: the counter restarts with a random delay, and the base step ends here */
                    job.counter = 0;
                    uint8_t base = slot.base;
                    if (base == 0)
                        return;
                    int draw = crt_rand();
                    slot.counter = (uint8_t)(draw % ((base + 1) / 2) + base);
                    slot.limit = 0;
                    return;
                }
            }
            break;

        case 2:
            if (slot.limit != 0) {
                slot.counter++;
                if (slot.counter < slot.limit) {
                    job.counter = NextCycle(job.counter, JobCount(kind, job.job));
                } else {
                    slot.active = 0;
                }
            }
            break;

        default:
            break;
        }

        /* the sound: its id (count) is set, the job counter has reached the trigger, the chance draw passes */
        if ((int32_t)slot.soundId > 0 && job.counter == slot.trigger) {
            if (ChanceHit(slot.chance))
                PlaySoundAt(slot.soundId, building->pos);
        }
    }

    /* the level part: only with a level, and while the building's state test (0x4262E0) is false */
    if (level == 0 || ORIG_STATE_TEST(building->word0C))
        return;

    uint8_t counted = (uint8_t)(levelCounter + 1);
    levelCounter = counted;
    if (counted >= levelLimit) {
        AdvanceLevel(this);
        return;
    }

    int frames = (int)S4R_GfxResourceFrames(ROLE_GFX(), level); /* 0x586810 */
    cycle = (uint8_t)(((int)cycle + 1) % frames);

    if ((int32_t)extraSoundId <= 0)
        return;
    if (extraTrigger != cycle)
        return;
    if (!ChanceHit(extraChance))
        return;
    PlaySoundAt(extraSoundId, building->pos);
}

/* 0x41CEC0 (thiscall; ret 0): virtual slot 9, empty */
void IBuildingRole::NoOpSlot9()
{
}

/* 0x41CED0 (thiscall; ret 0): virtual slot 12, empty */
void IBuildingRole::NoOpSlot12()
{
}

/* 0x41CEE0 (thiscall, one argument; ret 4): virtual slot 15, returns false */
bool IBuildingRole::ReturnFalse(int unused)
{
    (void)unused;
    return false;
}

/* 0x41CEF0 (thiscall, one argument; ret 4): virtual slot 16, calls the role's slot 14 with the value */
void IBuildingRole::ForwardSlot14(int value)
{
    ((void (CC_THISCALL *)(void *, int))VFUNC(this, 14))(this, value);
}

/* 0x41CF80 (thiscall, two arguments; ret 8): virtual slot 18, empty */
void IBuildingRole::NoOpSlot18(int a, int b)
{
    (void)a;
    (void)b;
}

/* 0x41CF90 (thiscall, two arguments; ret 8): virtual slot 19, calls the role's slot 18 with (a, 0), returns true */
bool IBuildingRole::ForwardSlot18(int a, int b)
{
    (void)b;
    ((void (CC_THISCALL *)(void *, int, int))VFUNC(this, 18))(this, a, 0);
    return true;
}

/* 0x41CF00 (thiscall, one argument, unused; ret 4): virtual slot 21, calls the role's slot 20 with the target id */
void IBuildingRole::ForwardSlot20(int unused)
{
    (void)unused;
    ((void (CC_THISCALL *)(void *, int))VFUNC(this, 20))(this, (int)targetId);
}

/* 0x42A680 (thiscall, one argument; ret 4): virtual slot 29, empty */
void IBuildingRole::NoOpSlot29(int unused)
{
    (void)unused;
}

/* 0x41CF10 (thiscall, two arguments; ret 8): virtual slot 31, empty */
void IBuildingRole::NoOpSlot31(int a, int b)
{
    (void)a;
    (void)b;
}

}
}

/* the hook entries (thiscall; a forwarding call ends with its own ret, the barrier keeps the compiler from a jmp) */

CC_THISCALL game::roles::IBuildingRole *S4R_IBuildingRole_ScalarDeleting(game::roles::IBuildingRole *self, unsigned flags)
{
    game::roles::IBuildingRole *r = self->ScalarDeleting(flags);
    __asm__ __volatile__("" ::: "memory");
    return r;
}

CC_THISCALL void S4R_IBuildingRole_Dump(game::roles::IBuildingRole *self, void *stream)
{
    self->Dump(stream);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL void S4R_IBuildingRole_BaseStep(game::roles::IBuildingRole *self, game::simulation::CBuilding *building)
{
    self->BaseStep(building);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL void S4R_IBuildingRole_Init(game::roles::IBuildingRole *self, int unused)
{
    (void)unused; /* the original never reads the argument */
    self->Init();
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL int S4R_IBuildingRole_ScaledCount(game::roles::IBuildingRole *self, int n)
{
    (void)self;
    int r = game::roles::IBuildingRole::ScaledCount(n);
    __asm__ __volatile__("" ::: "memory");
    return r;
}

CC_THISCALL void S4R_IBuildingRole_NoOpSlot9(game::roles::IBuildingRole *self)
{
    self->NoOpSlot9();
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL void S4R_IBuildingRole_NoOpSlot12(game::roles::IBuildingRole *self)
{
    self->NoOpSlot12();
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL uint8_t S4R_IBuildingRole_ReturnFalse(game::roles::IBuildingRole *self, int unused)
{
    bool r = self->ReturnFalse(unused);
    __asm__ __volatile__("" ::: "memory");
    return r ? 1 : 0;
}

CC_THISCALL void S4R_IBuildingRole_ForwardSlot14(game::roles::IBuildingRole *self, int value)
{
    self->ForwardSlot14(value);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL void S4R_IBuildingRole_NoOpSlot18(game::roles::IBuildingRole *self, int a, int b)
{
    self->NoOpSlot18(a, b);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL uint8_t S4R_IBuildingRole_ForwardSlot18(game::roles::IBuildingRole *self, int a, int b)
{
    bool r = self->ForwardSlot18(a, b);
    __asm__ __volatile__("" ::: "memory");
    return r ? 1 : 0;
}

CC_THISCALL void S4R_IBuildingRole_ForwardSlot20(game::roles::IBuildingRole *self, int unused)
{
    self->ForwardSlot20(unused);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL void S4R_IBuildingRole_NoOpSlot29(game::roles::IBuildingRole *self, int unused)
{
    self->NoOpSlot29(unused);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL void S4R_IBuildingRole_NoOpSlot31(game::roles::IBuildingRole *self, int a, int b)
{
    self->NoOpSlot31(a, b);
    __asm__ __volatile__("" ::: "memory");
}
