/**
 * @file CEntityTask.cpp
 * @brief CEntityTask (RTTI, vtable 0x5C3018, 0x18 bytes, CEntityTask.hpp)
 * @details
 *   the copy constructor 0x413E30: the CPersistence vtable, the payload (+4..+0x15), then the CEntityTask vtable (here the implicit copy constructor). Boundary: none (leaf). Checked: `checkrets` 2150 hooks, 0 mismatches; dark-test seed trace identical with the hook skipped and on (6 of 6). Not confirmed by a test: the copy is reached only from the persistence loader (0x4088D0 and the thief loader 0x45D900, still original), which the seed runs do not exercise.
 */

/* game/tasks/CEntityTask.cpp - CEntityTask: the save and load of a record, the copy 0x413E30 and the element moves of the
   task vector. */
#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/tasks/CEntityTask.hpp"
#include "engine/bbsupport/CBBException.hpp"
#include "CS4InvalidMapException.hpp"
#include "game/objects/ObjectBase.hpp"

/* 0x413E30 (cdecl; ret 0): copy constructor: destination (raw memory), source */
void CC_CDECL S4R_CEntityTask_Copy(void *dst, const void *src)
{
    ::new (dst) game::tasks::CEntityTask(*static_cast<const game::tasks::CEntityTask *>(src));
}

/* 0x472E00 (thiscall, ret 4): the base record (0x408740), then ' ' 1 ' ', then the fields, each as ' ' value ' ':
   type, entity, dir, duration, frames, trigger (ints; dir, duration and frames are signed bytes), x and y (signed
   shorts), gfxJob, word10, word12 (uint16), visible and forward (the bool overload, the low byte of the value). */
void game::tasks::CEntityTask::Write(msvc6::OStream &stream)
{
    /* 0x408740: the base record */
    stream << ' ';
    stream << static_cast<unsigned>(SaveClassId());
    stream << ' ';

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
void CC_THISCALL S4R_CEntityTask_Write(game::tasks::CEntityTask *self, msvc6::OStream *stream)
{
    self->CEntityTask::Write(*stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x413EB0 (slot 0): the global at 0x62C728 */
int game::tasks::CEntityTask::SaveClassId()
{
    return static_cast<int>(::game::persistence::PersistentClassIds::entityTask);
}

int32_t CC_THISCALL S4R_CEntityTask_ReturnGlobal62C728(game::tasks::CEntityTask *self)
{
    const int32_t result = self->CEntityTask::SaveClassId();
    S4R_NO_TAIL_JUMP();
    return result;
}

game::tasks::CEntityTask *game::tasks::CEntityTask::FromPersistent(void *object)
{
    if (object == nullptr)
        return nullptr;
    /* slot 0 is the class id in every persistent class; the object is read as ObjectBase only for that call */
    if (static_cast<game::simulation::ObjectBase *>(object)->SaveClassId() != ::game::persistence::PersistentClassIds::entityTask)
        game::persistence::ThrowInvalidEntityVersion();
    return static_cast<CEntityTask *>(object);
}

/* 0x46B2C0 (stdcall, ret 0xC; first, last, dst): copies the records from first up to last (not included) to dst, each
   with CEntityTask::Copy (0x413E30). The steps are one record (0x18 bytes, the typed pointer step). Returns dst after the
   last copy, dst itself when the range is empty. */
game::tasks::CEntityTask *game::tasks::CEntityTask::CopyRange(const CEntityTask *first, const CEntityTask *last, CEntityTask *dst)
{
    CEntityTask *out = dst;
    for (const CEntityTask *src = first; src != last; ++src, ++out)
        S4R_CEntityTask_Copy(out, src);
    return out;
}

/* 0x46B300 (stdcall, ret 0xC; dst, count, src): count copies of *src in a row from dst on, each with CEntityTask::Copy
   (0x413E30). Nothing is copied when count is 0. */
void game::tasks::CEntityTask::FillRange(CEntityTask *dst, uint32_t count, const CEntityTask *src)
{
    for (uint32_t i = 0; i < count; ++i)
        S4R_CEntityTask_Copy(dst + i, src);
}

game::tasks::CEntityTask *CC_STDCALL S4R_CEntityTask_CopyRange(const game::tasks::CEntityTask *first, const game::tasks::CEntityTask *last, game::tasks::CEntityTask *dst)
{
    game::tasks::CEntityTask *out = game::tasks::CEntityTask::CopyRange(first, last, dst);
    S4R_NO_TAIL_JUMP();
    return out;
}

void CC_STDCALL S4R_CEntityTask_FillRange(game::tasks::CEntityTask *dst, uint32_t count, const game::tasks::CEntityTask *src)
{
    game::tasks::CEntityTask::FillRange(dst, count, src);
    S4R_NO_TAIL_JUMP();
}

namespace game::tasks {

/* 0x46AEC0 (thiscall; ret 0): ListCount */
int32_t CEntityTask::ListCount(const msvc6::Vector<CEntityTask> *list)
{
    return static_cast<int32_t>(list->Size());
}

/* 0x46AEF0 (thiscall, two stack arguments; ret 8; returns first): ListEraseRange */
CEntityTask *CEntityTask::ListEraseRange(msvc6::Vector<CEntityTask> *list, CEntityTask *first, CEntityTask *last)
{
    CEntityTask *out = first;
    CEntityTask *end = list->last;
    for (CEntityTask *src = last; src != end; ++src, ++out)
        *out = *src;
    list->last = out;
    return first;
}

/* 0x46B330 (cdecl; ret 0): CopyRecords */
CEntityTask *CEntityTask::CopyRecords(const CEntityTask *first, const CEntityTask *last, CEntityTask *dst)
{
    CEntityTask *out = dst;
    for (const CEntityTask *src = first; src != last; ++src, ++out)
        *out = *src;
    return out;
}

/* 0x46B3B0 (cdecl; ret 0): FillRecords. The result is end. */
CEntityTask *CEntityTask::FillRecords(CEntityTask *dst, CEntityTask *end, const CEntityTask *value)
{
    for (CEntityTask *out = dst; out != end; ++out)
        *out = *value;
    return end;
}

/* 0x46B430 (cdecl; ret 0): CopyRecordsBackward */
CEntityTask *CEntityTask::CopyRecordsBackward(const CEntityTask *first, const CEntityTask *last, CEntityTask *dstEnd)
{
    CEntityTask *out = dstEnd;
    for (const CEntityTask *src = last; src != first;) {
        --src;
        --out;
        *out = *src;
    }
    return out;
}

} /* namespace game::tasks */

int32_t CC_THISCALL S4R_CEntityTask_ListCount_46AEC0(msvc6::Vector<game::tasks::CEntityTask> *list)
{
    const int32_t count = game::tasks::CEntityTask::ListCount(list);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0 of this function */
    return count;
}

game::tasks::CEntityTask *CC_THISCALL S4R_CEntityTask_ListEraseRange_46AEF0(msvc6::Vector<game::tasks::CEntityTask> *list,
                                                                             game::tasks::CEntityTask *first, game::tasks::CEntityTask *last)
{
    game::tasks::CEntityTask *out = game::tasks::CEntityTask::ListEraseRange(list, first, last);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 8 of this function */
    return out;
}

game::tasks::CEntityTask *CC_CDECL S4R_CEntityTask_CopyRecords_46B330(const game::tasks::CEntityTask *first,
                                                                       const game::tasks::CEntityTask *last, game::tasks::CEntityTask *dst)
{
    game::tasks::CEntityTask *out = game::tasks::CEntityTask::CopyRecords(first, last, dst);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0 of this function */
    return out;
}

game::tasks::CEntityTask *CC_CDECL S4R_CEntityTask_FillRecords_46B3B0(game::tasks::CEntityTask *dst, game::tasks::CEntityTask *end,
                                                                       const game::tasks::CEntityTask *value)
{
    game::tasks::CEntityTask *out = game::tasks::CEntityTask::FillRecords(dst, end, value);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0 of this function */
    return out;
}

game::tasks::CEntityTask *CC_CDECL S4R_CEntityTask_CopyRecordsBackward_46B430(const game::tasks::CEntityTask *first,
                                                                               const game::tasks::CEntityTask *last,
                                                                               game::tasks::CEntityTask *dstEnd)
{
    game::tasks::CEntityTask *out = game::tasks::CEntityTask::CopyRecordsBackward(first, last, dstEnd);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0 of this function */
    return out;
}

namespace game::tasks {

/* 0x472CE0 (thiscall, one stack argument: the stream; ret 4; returns this): the load of one task record (see the header) */
CEntityTask *CEntityTask::Read(msvc6::IStream &stream)
{
    unsigned version = 0;
    stream >> &version;
    if (version != 1u) {
        uint32_t exc = 0;
        S4R_CS4InvalidMapException_SetVtableOnlyReturnThis(reinterpret_cast<CS4InvalidMapException *>(&exc));
        msvc6::CxxThrowException(&exc, engine::bbsupport::CBBException::ThrowInfo());
    }
    short raw = 0;
    stream >> &raw;
    type = static_cast<uint8_t>(raw);
    stream >> &raw;
    entity = static_cast<uint8_t>(raw);
    stream >> &raw;
    dir = static_cast<uint8_t>(raw);
    stream >> &raw;
    duration = static_cast<uint8_t>(raw);
    stream >> &raw;
    frames = static_cast<uint8_t>(raw);
    stream >> &raw;
    trigger = static_cast<uint8_t>(raw);
    stream >> reinterpret_cast<short *>(&x);
    stream >> reinterpret_cast<short *>(&y);
    stream >> &gfxJob;
    stream >> &word10;
    stream >> &word12;
    bool flag = false;
    stream >> &flag;
    visible = flag ? 1 : 0;
    stream >> &flag;
    forward = flag ? 1 : 0;
    return this;
}

} /* namespace game::tasks */

game::tasks::CEntityTask *CC_THISCALL S4R_CEntityTask_Read(game::tasks::CEntityTask *self, msvc6::IStream *stream)
{
    ::new (static_cast<void *>(self)) game::tasks::CEntityTask; /* the fields are read below */
    game::tasks::CEntityTask *r = self->Read(*stream);
    S4R_NO_TAIL_JUMP();
    return r;
}
