/**
 * @file CEntityEvent.cpp
 * @brief CEntityEvent (game/tasks/CEntityEvent.hpp, vtable 0x5C2524): the getter at slot 0
 */

#include "s4.h"
#include "StoreVtable.hpp"
#include "msvc6_stream.h"
#include "msvc6_vector.h"
#include "game/tasks/CEntityEvent.hpp"
#include "game/objects/ObjectBase.hpp"

namespace game::tasks {

/* 0x40D8A0 (thiscall, no arguments; ret 0; vtable slot 0): the global at 0x62C724 */
int32_t CEntityEvent::ReturnGlobal62C724()
{
    return GAME_VAR(int32_t, 0x0062C724);
}

} /* namespace game::tasks */

int32_t CC_THISCALL S4R_CEntityEvent_ReturnGlobal62C724(game::tasks::CEntityEvent *self)
{
    const int32_t result = self->ReturnGlobal62C724();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4723C0 (thiscall, one argument: the flags; ret 4): the scalar deleting destructor. The vtable is stored, then bit 0 of the flags
   frees the block with operator delete (0x5AFEF6, cdecl). */
game::tasks::CEntityEvent *game::tasks::CEntityEvent::DeletingDestructor(unsigned flags)
{
    vtbl = reinterpret_cast<void *>(static_cast<uintptr_t>(0x005C2524u));
    if ((flags & 1u) != 0)
        ((void (CC_CDECL *)(void *))0x005AFEF6u)(this);
    return this;
}

game::tasks::CEntityEvent *CC_THISCALL S4R_CEntityEvent_DeletingDestructor(game::tasks::CEntityEvent *self, unsigned flags)
{
    game::tasks::CEntityEvent *r = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return r;
}

namespace game::tasks {

/* 0x41A220 (thiscall, no arguments; ret 0): the constructor body, the store of the vtable only */
void CEntityEvent::SetVtableOnly()
{
    StoreVtable<0x005C2524u>(this);
}

} /* namespace game::tasks */

void CC_THISCALL S4R_CEntityEvent_SetVtableOnly(game::tasks::CEntityEvent *self)
{
    self->SetVtableOnly();
    S4R_NO_TAIL_JUMP();
}

/* 0x472B90 (thiscall, one argument: the stream; ret 4; virtual slot 1 of 0x5C2524): the debug dump (see CEntityEvent.hpp). */
void game::tasks::CEntityEvent::Dump(msvc6::OStream &os)
{
    S4R_ObjectBase_WriteStamp(reinterpret_cast<game::simulation::ObjectBase *>(this), &os); /* 0x408740 */
    os << ' ' << 1u << ' ' << ' ' << event << ' ' << ' ' << type << ' ' << ' ' << data0 << ' ' << ' ' << data1 << ' '
       << ' ' << data2 << ' ';
}

void CC_THISCALL S4R_CEntityEvent_Dump(game::tasks::CEntityEvent *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

namespace game::tasks {

namespace {

/* 0x471870 (thiscall, the source; ret 4): the assignment moves the fields, not the vtable */
void AssignEvent(CEntityEvent *dst, const CEntityEvent *src)
{
    dst->event = src->event;
    dst->type = src->type;
    dst->data0 = src->data0;
    dst->data1 = src->data1;
    dst->data2 = src->data2;
}

/* 0x471830 (cdecl, the destination and the source): the copy construction, nothing for a null destination */
void ConstructEvent(CEntityEvent *dst, const CEntityEvent *src)
{
    if (dst == nullptr)
        return;
    AssignEvent(dst, src);
    dst->vtbl = reinterpret_cast<void *>(0x005C2524u);
}

} /* namespace */

void CEntityEvent::InsertN(msvc6::Vector<CEntityEvent> &list, CEntityEvent *pos, unsigned count, const CEntityEvent *value)
{
    using Fn = void(CC_THISCALL *)(void *, CEntityEvent *, unsigned, const CEntityEvent *);
    /* 0x471430 (thiscall on the vector, three stack arguments; ret 0xC). Not rebuilt: the port was not verified against the
       listing, so the original runs, called by its address. */
    reinterpret_cast<Fn>(static_cast<uintptr_t>(0x00471430u))(&list, pos, count, value);
}

} /* namespace game::tasks */
