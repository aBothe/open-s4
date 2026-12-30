/* game/tasks/CEntityTask.hpp - a task of an entity (RTTI CEntityTask, vtable 0x5C3018, 0x18 bytes): the record of the task lists.
   One is built from each <jobPart> of GameData\JobInfo.xml (the loader at 0x473500); the field names are that file's
   attribute names (the game's loader writes each to the offset given here). The roles and CAnimal::SetRecord read them.

   A record is copy constructed into raw memory (placement new: the list nodes, the vehicle's vector) and copy assigned
   over a constructed one; the implicit assignment moves the fields and leaves the vptr, as the original's element copy
   does. The default constructor is defaulted, so that "CEntityTask record = {};" clears every field. */
#ifndef S4R_CENTITYTASK_HPP
#define S4R_CENTITYTASK_HPP

#include "msvc6.h"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "msvc6_vector.h"

namespace game::tasks {

class CEntityTask final {
public:
    CEntityTask() = default;

    /* 0x413EB0 (thiscall, no arguments; ret 0): the class id of a save, the global at 0x62C728 */
    virtual int SaveClassId();                        /* 0 */
    /* 0x472E00 (thiscall, ret 4): the element writer of a CEntityTask list (called by CVehicle::Write and the roles): the
       base record (the class id, as ObjectBase::WriteStamp 0x408740 writes it), then the fields as ' ' value ' ' pairs in
       the order of the struct */
    virtual void Write(io::stream::TextWriter &stream);       /* 1 */

    /* an object the persistence registry has read, as a task: null stays null; an object of another class throws (the
       original casts with __RTDynamicCast, which needs type data that the rebuilt classes do not have) */
    static CEntityTask *FromPersistent(void *object);

    uint8_t   type;     /* +0x04: "task", what to do */
    uint8_t   entity;   /* +0x05: "entity" (the role's byte +0xB takes it when not 0) */
    uint8_t   dir;      /* +0x06: "dir", the heading; 0xFF (negative) leaves it */
    uint8_t   duration; /* +0x07: "duration" (the loader puts frames here when the file gives 0) */
    uint8_t   frames;   /* +0x08: the frame count of the job */
    uint8_t   trigger;  /* +0x09: "trigger" (passed to a building target's role) */
    uint16_t  x;        /* +0x0A: "x", a signed step */
    uint16_t  y;        /* +0x0C: "y", a signed step */
    uint16_t  gfxJob;   /* +0x0E: the graphics job of the <jobPart> */
    uint16_t  word10;   /* +0x10: 0 from the loader; the role's word +0x22 takes it when not 0 */
    uint16_t  word12;   /* +0x12: 0 from the loader */
    uint8_t   visible;  /* +0x14: "visible" (the settler's flag 0x100) */
    uint8_t   forward;  /* +0x15: "forward": the frames start at 0, else at the last one */

    /* 0x472CE0 (thiscall, one stack argument: the stream; ret 4; returns this): the load of one task record. The vtable 0x5C3018 is
       the constructor's (the thunk runs it in place). The version is read; when it is not 1 an exception is thrown (0x404200 and 0x5B0280, as in CEntityEvent::Read).
       Then six bytes (each read as a short, the low byte kept: type, entity, dir, duration, frames, trigger), two shorts (x, y), three
       ushorts (gfxJob, word10, word12), and the flags visible and forward as bools. */
    CEntityTask *Read(io::stream::TextReader &stream);
    /* 0x46B2C0 (stdcall: first, last, dst; ret 0xC): copies the records from first up to last (not included) to dst,
       one after the other with CEntityTask::Copy (0x413E30); returns the dst after the last copy (dst itself when
       first == last). Static: it works on an array of tasks, not on one object. */
    static CEntityTask *CopyRange(const CEntityTask *first, const CEntityTask *last, CEntityTask *dst);

    /* 0x46B300 (stdcall: dst, count, src; ret 0xC): copies *src into count records from dst on, with CEntityTask::Copy
       (0x413E30) for each; nothing when count is 0. Static: the array fill, not a method of one task. */
    static void FillRange(CEntityTask *dst, uint32_t count, const CEntityTask *src);

    /* 0x46AEC0 (thiscall, no arguments; ret 0; the list is this): the number of records of a task list (the vector's size). */
    static int32_t ListCount(const msvc6::Vector<CEntityTask> *list);
    /* 0x46AEF0 (thiscall, two stack arguments: first, last; ret 8; returns first): erases [first, last) of the list. The records
       from last to the end move down to first and the list's end becomes the new end. The original also writes the old end into
       the first argument's stack slot; that write is not reproduced (the caller does not read it, the guess is by the code). */
    static CEntityTask *ListEraseRange(msvc6::Vector<CEntityTask> *list, CEntityTask *first, CEntityTask *last);
    /* 0x46B330 (cdecl, three arguments: first, last, dst; ret 0; returns the dst after the copies): copies the records of [first, last)
       to dst by assignment: the fields +4 .. +0x15 only (the vptr at +0 is left alone). */
    static CEntityTask *CopyRecords(const CEntityTask *first, const CEntityTask *last, CEntityTask *dst);
    /* 0x46B3B0 (cdecl, three arguments: dst, end, value; ret 0; returns end): assigns value to every record of [dst, end). */
    static CEntityTask *FillRecords(CEntityTask *dst, CEntityTask *end, const CEntityTask *value);
    /* 0x46B430 (cdecl, three arguments: first, last, dstEnd; ret 0; returns the new dst begin): copies [first, last) backward so that
       the last record ends at dstEnd, by the same assignment. */
    static CEntityTask *CopyRecordsBackward(const CEntityTask *first, const CEntityTask *last, CEntityTask *dstEnd);
};

static_assert(offsetof(CEntityTask, type) == 0x04, "type");
static_assert(offsetof(CEntityTask, frames) == 0x08, "frames");
static_assert(offsetof(CEntityTask, x) == 0x0A, "x");
static_assert(offsetof(CEntityTask, gfxJob) == 0x0E, "gfxJob");
static_assert(offsetof(CEntityTask, visible) == 0x14, "visible");
static_assert(sizeof(CEntityTask) == 0x18, "CEntityTask is 0x18 bytes");

}

/* 0x413E30 (cdecl, the destination and the source of a CEntityTask): game/tasks/CEntityTask.cpp */
game::tasks::CEntityTask *CC_THISCALL S4R_CEntityTask_Read(game::tasks::CEntityTask *self, io::stream::TextReader *stream); /* 0x472CE0 (thiscall, ret 4) */
void CC_CDECL S4R_CEntityTask_Copy(void *dst, const void *src);
/* 0x452850 (thiscall, one stack argument: the source; ret 4; returns this): the copy constructor into this (CEntityTask_CopyThis.cpp) */
game::tasks::CEntityTask *CC_THISCALL S4R_CEntityTask_CopyThis(game::tasks::CEntityTask *self, const game::tasks::CEntityTask *src);

/* 0x472E00 (thiscall, ret 4): the hook thunk of CEntityTask::Write */
void CC_THISCALL S4R_CEntityTask_Write(game::tasks::CEntityTask *self, io::stream::TextWriter *stream);
int32_t CC_THISCALL S4R_CEntityTask_ReturnGlobal62C728(game::tasks::CEntityTask *self);

/* 0x46B2C0 (stdcall, ret 0xC): the hook thunk of CEntityTask::CopyRange */
game::tasks::CEntityTask *CC_STDCALL S4R_CEntityTask_CopyRange(const game::tasks::CEntityTask *first, const game::tasks::CEntityTask *last, game::tasks::CEntityTask *dst);

/* 0x46B300 (stdcall, ret 0xC): the hook thunk of CEntityTask::FillRange */
void CC_STDCALL S4R_CEntityTask_FillRange(game::tasks::CEntityTask *dst, uint32_t count, const game::tasks::CEntityTask *src);

int32_t CC_THISCALL S4R_CEntityTask_ListCount_46AEC0(msvc6::Vector<game::tasks::CEntityTask> *list); /* 0x46AEC0 (thiscall, ret 0) */
game::tasks::CEntityTask *CC_THISCALL S4R_CEntityTask_ListEraseRange_46AEF0(msvc6::Vector<game::tasks::CEntityTask> *list,
                                                                             game::tasks::CEntityTask *first, game::tasks::CEntityTask *last); /* 0x46AEF0 (thiscall, ret 8) */
game::tasks::CEntityTask *CC_CDECL S4R_CEntityTask_CopyRecords_46B330(const game::tasks::CEntityTask *first,
                                                                       const game::tasks::CEntityTask *last, game::tasks::CEntityTask *dst); /* 0x46B330 (cdecl, ret 0) */
game::tasks::CEntityTask *CC_CDECL S4R_CEntityTask_FillRecords_46B3B0(game::tasks::CEntityTask *dst, game::tasks::CEntityTask *end,
                                                                       const game::tasks::CEntityTask *value); /* 0x46B3B0 (cdecl, ret 0) */
game::tasks::CEntityTask *CC_CDECL S4R_CEntityTask_CopyRecordsBackward_46B430(const game::tasks::CEntityTask *first,
                                                                               const game::tasks::CEntityTask *last,
                                                                               game::tasks::CEntityTask *dstEnd); /* 0x46B430 (cdecl, ret 0) */

#endif
