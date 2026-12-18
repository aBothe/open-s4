/* game/CEntityTask.hpp - a task of an entity (RTTI CEntityTask, vtable 0x5C3018, 0x18 bytes): the record of the task lists.
   One is built from each <jobPart> of GameData\JobInfo.xml (the loader at 0x473500); the field names are that file's
   attribute names (the game's loader writes each to the offset given here). The roles and CAnimal::SetRecord read them. */
#ifndef S4R_CENTITYTASK_HPP
#define S4R_CENTITYTASK_HPP

#include "msvc6.h"
#include "msvc6_stream.h"

namespace game::simulation {

struct CEntityTask {
    void     *vtbl;     /* +0x00 */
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

    /* 0x413EB0 (thiscall, no arguments; ret 0; virtual slot 0): returns the global at 0x62C728 (not named yet) */
    int32_t ReturnGlobal62C728();

    /* 0x472E00 (thiscall, ret 4): the element writer of a CEntityTask list (the vtable slot 1, called by CVehicle::Write):
       the base record (0x408740), then the fields as ' ' value ' ' pairs in the order of the struct */
    void Write(msvc6::OStream &stream);

    /* 0x46B2C0 (stdcall: first, last, dst; ret 0xC): copies the records from first up to last (not included) to dst,
       one after the other with CEntityTask::Copy (0x413E30); returns the dst after the last copy (dst itself when
       first == last). Static: it works on an array of tasks, not on one object. */
    static CEntityTask *CopyRange(const CEntityTask *first, const CEntityTask *last, CEntityTask *dst);

    /* 0x46B300 (stdcall: dst, count, src; ret 0xC): copies *src into count records from dst on, with CEntityTask::Copy
       (0x413E30) for each; nothing when count is 0. Static: the array fill, not a method of one task. */
    static void FillRange(CEntityTask *dst, uint32_t count, const CEntityTask *src);
};

static_assert(offsetof(CEntityTask, type) == 0x04, "type");
static_assert(offsetof(CEntityTask, frames) == 0x08, "frames");
static_assert(offsetof(CEntityTask, x) == 0x0A, "x");
static_assert(offsetof(CEntityTask, gfxJob) == 0x0E, "gfxJob");
static_assert(offsetof(CEntityTask, visible) == 0x14, "visible");
static_assert(sizeof(CEntityTask) == 0x18, "CEntityTask is 0x18 bytes");

}

/* 0x413E30 (cdecl, the destination and the source of a CEntityTask): game/CEntityTask.cpp */
void CC_CDECL S4R_CEntityTask_Copy(void *dst, const void *src);

/* 0x472E00 (thiscall, ret 4): the hook thunk of CEntityTask::Write */
void CC_THISCALL S4R_CEntityTask_Write(game::simulation::CEntityTask *self, msvc6::OStream *stream);
int32_t CC_THISCALL S4R_CEntityTask_ReturnGlobal62C728(game::simulation::CEntityTask *self);

/* 0x46B2C0 (stdcall, ret 0xC): the hook thunk of CEntityTask::CopyRange */
game::simulation::CEntityTask *CC_STDCALL S4R_CEntityTask_CopyRange(const game::simulation::CEntityTask *first, const game::simulation::CEntityTask *last, game::simulation::CEntityTask *dst);

/* 0x46B300 (stdcall, ret 0xC): the hook thunk of CEntityTask::FillRange */
void CC_STDCALL S4R_CEntityTask_FillRange(game::simulation::CEntityTask *dst, uint32_t count, const game::simulation::CEntityTask *src);

#endif
