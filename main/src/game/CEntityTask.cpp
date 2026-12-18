/**
 * @file CEntityTask.cpp
 * @brief CEntityTask (RTTI, vtable 0x5C3018, 0x18 bytes, CEntityTask.hpp)
 * @details
 *   the copy constructor 0x413E30: the CPersistence vtable (0x5C2224) first, the payload (+4..+0x15), then the CEntityTask vtable. Boundary: none (leaf). Checked: `checkrets` 2150 hooks, 0 mismatches; dark-test seed trace identical with the hook skipped and on (6 of 6). Not confirmed by a test: the copy is reached only from the persistence loader (0x4088D0 and the thief loader 0x45D900, still original), which the seed runs do not exercise.
 */

/* game/CEntityTask.cpp - CEntityTask: the copy 0x413E30.
   The copy stores the CPersistence vtable (0x5C2224) first, copies the payload (+4..+0x15, the fields of the
   record) and then stores the CEntityTask vtable, so the derived vtable is the one left in place. */
#include "msvc6.h"
#include "game/CPersistence.hpp"
#include "game/CEntityTask.hpp"

#define VTBL_ENTITYTASK ((const void *)0x005C3018)

/* 0x413E30 (cdecl; ret 0): copy constructor: destination, source */
void CC_CDECL S4R_CEntityTask_Copy(void *dst, const void *src)
{
    game::simulation::CEntityTask *d = static_cast<game::simulation::CEntityTask *>(dst);
    const game::simulation::CEntityTask *s = static_cast<const game::simulation::CEntityTask *>(src);

    d->vtbl = const_cast<void *>(VTBL_CPersistence);
    d->type = s->type;
    d->entity = s->entity;
    d->dir = s->dir;
    d->duration = s->duration;
    d->frames = s->frames;
    d->trigger = s->trigger;
    d->x = s->x;
    d->y = s->y;
    d->gfxJob = s->gfxJob;
    d->word10 = s->word10;
    d->word12 = s->word12;
    d->visible = s->visible;
    d->forward = s->forward;
    d->vtbl = const_cast<void *>(VTBL_ENTITYTASK);
}

/* 0x408740 (thiscall, one stack argument: the stream): the base record of the task, written first; not rebuilt */
#define CENTITYTASK_BASE_WRITE_ADDR 0x00408740u

/* 0x472E00 (thiscall, ret 4): the base record (0x408740), then ' ' 1 ' ', then the fields, each as ' ' value ' ':
   type, entity, dir, duration, frames, trigger (ints; dir, duration and frames are signed bytes), x and y (signed
   shorts), gfxJob, word10, word12 (uint16), visible and forward (the bool overload, the low byte of the value). */
void game::simulation::CEntityTask::Write(msvc6::OStream &stream)
{
    ((void (CC_THISCALL *)(void *, msvc6::OStream *))(uintptr_t)CENTITYTASK_BASE_WRITE_ADDR)(this, &stream);

    stream << ' ' << 1u << ' ';
    stream << ' ' << static_cast<int>(type) << ' ';
    stream << ' ' << static_cast<int>(entity) << ' ';
    stream << ' ' << static_cast<int>(static_cast<int8_t>(dir)) << ' ';
    stream << ' ' << static_cast<int>(static_cast<int8_t>(duration)) << ' ';
    stream << ' ' << static_cast<int>(static_cast<int8_t>(frames)) << ' ';
    stream << ' ' << static_cast<int>(trigger) << ' ';
    stream << ' ' << static_cast<short>(x) << ' ';
    stream << ' ' << static_cast<short>(y) << ' ';
    stream << ' ' << static_cast<uint16_t>(gfxJob) << ' ';
    stream << ' ' << static_cast<uint16_t>(word10) << ' ';
    stream << ' ' << static_cast<uint16_t>(word12) << ' ';
    stream.OutBoolByte(visible);
    stream << ' ';
    stream.OutBoolByte(forward);
    stream << ' ';
}

/* the hook thunk: the callee pops its stream argument (ret 4) */
void CC_THISCALL S4R_CEntityTask_Write(game::simulation::CEntityTask *self, msvc6::OStream *stream)
{
    self->Write(*stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x413EB0 (thiscall, no arguments; ret 0; virtual slot 0): the global at 0x62C728 */
int32_t game::simulation::CEntityTask::ReturnGlobal62C728()
{
    return GAME_VAR(int32_t, 0x0062C728);
}

int32_t CC_THISCALL S4R_CEntityTask_ReturnGlobal62C728(game::simulation::CEntityTask *self)
{
    const int32_t result = self->ReturnGlobal62C728();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x46B2C0 (stdcall, ret 0xC; first, last, dst): copies the records from first up to last (not included) to dst, each
   with CEntityTask::Copy (0x413E30). The steps are one record (0x18 bytes, the typed pointer step). Returns dst after the
   last copy, dst itself when the range is empty. */
game::simulation::CEntityTask *game::simulation::CEntityTask::CopyRange(const CEntityTask *first, const CEntityTask *last, CEntityTask *dst)
{
    CEntityTask *out = dst;
    for (const CEntityTask *src = first; src != last; ++src, ++out)
        S4R_CEntityTask_Copy(out, src);
    return out;
}

/* 0x46B300 (stdcall, ret 0xC; dst, count, src): count copies of *src in a row from dst on, each with CEntityTask::Copy
   (0x413E30). Nothing is copied when count is 0. */
void game::simulation::CEntityTask::FillRange(CEntityTask *dst, uint32_t count, const CEntityTask *src)
{
    for (uint32_t i = 0; i < count; ++i)
        S4R_CEntityTask_Copy(dst + i, src);
}

game::simulation::CEntityTask *CC_STDCALL S4R_CEntityTask_CopyRange(const game::simulation::CEntityTask *first, const game::simulation::CEntityTask *last, game::simulation::CEntityTask *dst)
{
    game::simulation::CEntityTask *out = game::simulation::CEntityTask::CopyRange(first, last, dst);
    S4R_NO_TAIL_JUMP();
    return out;
}

void CC_STDCALL S4R_CEntityTask_FillRange(game::simulation::CEntityTask *dst, uint32_t count, const game::simulation::CEntityTask *src)
{
    game::simulation::CEntityTask::FillRange(dst, count, src);
    S4R_NO_TAIL_JUMP();
}
