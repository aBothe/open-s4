/*
 * CEvn_Logic.cpp - the game command event of EventEngine.dll (engine::eventengine::CEvn_Logic): constructors, copy and
 * assignment, destructor, Save and Load through the chunk interface, and the destructor callback of the static instance.
 * The hook thunks are in EventEngineHooks.cpp.
 */
#include "engine/eventengine/CEvn_Logic.hpp"
#include "engine/eventengine/IS4Chunk.hpp"

#define EVN_VT_EVENT 0x184030A8u /* CEvn_Event vtable */
#define EVN_VT_LOGIC 0x184030D4u /* CEvn_Logic vtable */

namespace engine {
namespace eventengine {

CEvn_Logic &CEvn_Logic::SendStatic()
{
    return GAME_VAR(CEvn_Logic, 0x18404198);
}

/* 0x184012F6 (the atexit stub of the static): mov ecx, 0x18404198; jmp ~CEvn_Logic */
void CEvn_Logic::DestructSendStatic()
{
    SendStatic().Destruct();
}

/* operator new (??2@YAPAXI@Z) through the DLL's IAT slot 0x18403038 (the original's 0x18401FA6 jump) */
static void *OperatorNew(unsigned size)
{
    return ((void *(CC_CDECL *)(unsigned))IAT_PTR(0x18403038))(size);
}

/* 0x18401B3F */
void CEvn_Logic::ConstructDefault()
{
    vtable  = reinterpret_cast<void *>(static_cast<uintptr_t>(EVN_VT_EVENT));
    type    = 0;
    wParam  = 0;
    lParam  = 0;
    handled = 0;
    extra   = CurrentExtra();
    vtable  = reinterpret_cast<void *>(static_cast<uintptr_t>(EVN_VT_LOGIC));
    player  = 0;
    logic18 = 0;
    logic1c = 0;
}

/* 0x18401B81 */
void CEvn_Logic::Construct(unsigned type_, unsigned wParam_, unsigned lParam_, uint8_t player_, unsigned logic18_, uint16_t logic1c_)
{
    type    = type_;
    wParam  = wParam_;
    lParam  = lParam_;
    handled = 0;
    extra   = CurrentExtra();
    vtable  = reinterpret_cast<void *>(static_cast<uintptr_t>(EVN_VT_LOGIC));
    player  = player_;
    logic18 = logic18_;
    logic1c = logic1c_;
}

/* 0x18401A3F: the event part (+4..+0x17) as the CEvn_Event copy, then logic18, logic1c (+0x1C, two bytes), player (+0x1E) and pad1f (+0x1F) */
void CEvn_Logic::CopyFrom(const CEvn_Logic *src)
{
    __builtin_memcpy(&type, &src->type, 0x14);
    logic18 = src->logic18;
    logic1c = src->logic1c;
    player  = src->player;
    pad1f   = src->pad1f;
    vtable  = reinterpret_cast<void *>(static_cast<uintptr_t>(EVN_VT_LOGIC));
}

/* 0x18401AA2: CEvn_Event::Assign (0x18401738), then the logic fields; returns this (no vtable change) */
CEvn_Logic *CEvn_Logic::Assign(const CEvn_Logic *src)
{
    CEvn_Event::Assign(src);
    logic18 = src->logic18;
    logic1c = src->logic1c;
    player  = src->player;
    pad1f   = src->pad1f;
    return this;
}

/* 0x18401AD1 */
void CEvn_Logic::Destruct()
{
    vtable = reinterpret_cast<void *>(static_cast<uintptr_t>(EVN_VT_EVENT));
}

/* 0x18401D70: extra (4), player (1), lParam (4), type (4), wParam (4), then the logic18 block of logic1c bytes when logic1c != 0 */
void CEvn_Logic::Save(void *chunk)
{
    IS4Chunk::Write(chunk, &extra, 4);
    IS4Chunk::Write(chunk, &player, 1);
    IS4Chunk::Write(chunk, &lParam, 4);
    IS4Chunk::Write(chunk, &type, 4);
    IS4Chunk::Write(chunk, &wParam, 4);
    if (logic1c != 0)
        IS4Chunk::Write(chunk, reinterpret_cast<const void *>(static_cast<uintptr_t>(logic18)), logic1c);
}

/* 0x18401DD1: the mirror of Save; the logic18 block is allocated with operator new (0x18401FA6) */
void CEvn_Logic::Load(void *chunk)
{
    IS4Chunk::Read(chunk, &extra, 4);
    IS4Chunk::Read(chunk, &player, 1);
    IS4Chunk::Read(chunk, &lParam, 4);
    IS4Chunk::Read(chunk, &type, 4);
    IS4Chunk::Read(chunk, &wParam, 4);
    if (logic1c != 0) {
        void *block = OperatorNew(logic1c);
        logic18 = static_cast<unsigned>(reinterpret_cast<uintptr_t>(block));
        IS4Chunk::Read(chunk, block, logic1c);
    }
}

} // namespace eventengine
} // namespace engine
