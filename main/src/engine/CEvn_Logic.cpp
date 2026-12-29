/**
 * @file CEvn_Logic.cpp
 * @brief CEvn_Logic (namespace engine): the vector deleting destructor (slot 2 of its vtable).
 */

/*
 * CEvn_Logic.cpp - the deleting destructor of CEvn_Logic (0x402FE0, RTTI .?AVCEvn_Logic@@), and the game's own class of
 * the event (CEvn_LogicEntry): slots 0 and 1 forward to the imports of EventEngine.dll, and slot 2 is this function. Bit 2 of the flags selects the array form: the element count is
 * the cookie before the object, and the CRT iterator 0x5B0286 destroys the elements (stdcall: ptr, element size, count, dtor).
 * Without bit 2 the element destructor is called once through the IAT slot 0x5C109C.
 */
#include "s4.h"
#include "msvc6_ehvec.h"
#include "engine/IEventEngine.hpp"
#include "engine/CEvn_LogicEntry.hpp"
#include "engine/eventengine/CEvn_Logic.hpp"

using engine::CEvn_Logic;
using engine::CEvn_LogicEntry;

/* 0x5AFEF6 (cdecl, one argument: the block): operator delete */
#define OPERATOR_DELETE(block) msvc6::OperatorDelete((block))

void CC_STDCALL CEvn_LogicEntry::Load(io::stream::CMemStream &stream)
{
    reinterpret_cast<engine::eventengine::CEvn_Logic *>(this)->Load(&stream);
}

void CC_STDCALL CEvn_LogicEntry::Save(io::stream::CMemStream &stream)
{
    reinterpret_cast<engine::eventengine::CEvn_Logic *>(this)->Save(&stream);
}

void *CEvn_LogicEntry::VectorDeletingDestructor(uint8_t flags)
{
    return reinterpret_cast<CEvn_Logic *>(this)->VectorDeletingDestructor(flags);
}

void CEvn_Logic::ConstructDefault(CEvn_Logic *self)
{
    ((void (CC_THISCALL *)(void *))IAT_PTR(0x005C1094u))(self);
    ::new (static_cast<void *>(self)) CEvn_LogicEntry;
}

void *CEvn_Logic::VectorDeletingDestructor(uint8_t flags)
{
    if (flags & 2) {
        unsigned count = *reinterpret_cast<unsigned *>(reinterpret_cast<char *>(this) - 4);
        void *dtor = IAT_PTR(0x005C109Cu);
        S4R_EhVectorDestructorIterator(this, 0x20, static_cast<int32_t>(count), reinterpret_cast<void (CC_THISCALL *)(void *)>(dtor));
        void *block = reinterpret_cast<char *>(this) - 4;
        if (flags & 1)
            OPERATOR_DELETE(block);
        return block;
    }
    ((void (CC_THISCALL *)(void *))IAT_PTR(0x005C109Cu))(this);
    if (flags & 1)
        OPERATOR_DELETE(this);
    return this;
}

void *CC_THISCALL S4R_CEvn_Logic_VectorDeletingDestructor(CEvn_Logic *self, uint8_t flags)
{
    void *r = self->VectorDeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

void CC_THISCALL S4R_CEvn_Logic_ConstructDefault(CEvn_Logic *self)
{
    CEvn_Logic::ConstructDefault(self);
    S4R_NO_TAIL_JUMP();
}
