/* engine/CEvn_Logic.cpp - see CEvn_Logic.hpp */
#include "msvc6.h"
#include "msvc6_ehvec.h"
#include "msvc6_runtime.hpp"
#include "engine/CEvn_Logic.hpp"
#include "io/stream/CMemStream.hpp"

using engine::CEvn_Logic;

CEvn_Logic::CEvn_Logic() : CEvn_Event(), logic18(0), logic1c(0), player(0), pad1f(0)
{
    pad15[0] = 0;
    pad15[1] = 0;
    pad15[2] = 0;
}

CEvn_Logic::CEvn_Logic(unsigned type_, unsigned wParam_, uint8_t player_)
    : CEvn_Event(type_, wParam_, 0), logic18(0), logic1c(0), player(player_), pad1f(0)
{
    /* the events are copied whole into net messages: no stack bytes in the padding */
    pad15[0] = 0;
    pad15[1] = 0;
    pad15[2] = 0;
}

void CC_STDCALL CEvn_Logic::Load(io::stream::CMemStream &stream)
{
    stream.Read(&extra, sizeof extra);
    stream.Read(&player, sizeof player);
    stream.Read(&lParam, sizeof lParam);
    stream.Read(&type, sizeof type);
    stream.Read(&wParam, sizeof wParam);
    if (logic1c != 0) {
        void *const block = msvc6::OperatorNew(logic1c);
        logic18 = static_cast<unsigned>(reinterpret_cast<uintptr_t>(block));
        stream.Read(block, logic1c);
    }
}

void CC_STDCALL CEvn_Logic::Save(io::stream::CMemStream &stream)
{
    stream.WriteBytes(&extra, sizeof extra);
    stream.WriteBytes(&player, sizeof player);
    stream.WriteBytes(&lParam, sizeof lParam);
    stream.WriteBytes(&type, sizeof type);
    stream.WriteBytes(&wParam, sizeof wParam);
    if (logic1c != 0)
        stream.WriteBytes(reinterpret_cast<const void *>(static_cast<uintptr_t>(logic18)), logic1c);
}

void CEvn_Logic::ConstructDefault(CEvn_Logic *self)
{
    ::new (static_cast<void *>(self)) CEvn_Logic;
}

void *CEvn_Logic::CopyTo(void *dst, const void *src)
{
    if (dst != nullptr)
        ::new (dst) CEvn_Logic(*static_cast<const CEvn_Logic *>(src));
    return dst;
}

void *CEvn_Logic::VectorDeletingDestructor(uint8_t flags)
{
    if (flags & 2) {
        unsigned *const block = reinterpret_cast<unsigned *>(this) - 1;
        S4R_EhVectorDestructorIterator(this, sizeof(CEvn_Logic), static_cast<int32_t>(*block), S4R_CEvn_Logic_DestructElement);
        if (flags & 1)
            msvc6::OperatorDelete(block);
        return block;
    }
    if (flags & 1)
        msvc6::OperatorDelete(this);
    return this;
}

void *CC_THISCALL S4R_CEvn_Logic_VectorDeletingDestructor(CEvn_Logic *self, uint8_t flags)
{
    void *r = self->CEvn_Logic::VectorDeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

void *CC_CDECL S4R_CEvn_Logic_CopyTo(void *dst, const void *src)
{
    void *const r = CEvn_Logic::CopyTo(dst, src);
    S4R_NO_TAIL_JUMP();
    return r;
}

void CC_THISCALL S4R_CEvn_Logic_ConstructDefault(CEvn_Logic *self)
{
    CEvn_Logic::ConstructDefault(self);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CEvn_Logic_DestructElement(void *) {}
