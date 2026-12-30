/* game/persistence/UniqueStream_Sweep13.cpp - the stream functions of the unique id (sweep 13). Free functions: the owner class
 * (CUnique) has no header yet. The global at 0x626874 is named LastReadUniqueId (a guess from ReadUniqueIdIfGood).
 *
 * Callees: 0x408BD0 (cdecl, one argument, returns the id), 0x408740 (thiscall, one argument), 0x40C090 (cdecl,
 * two arguments: the object and the id). The MSVCP60 operators come from the IAT (msvc6_msvcp.h). */
#include "game/persistence/CUnique.hpp"
#include "game/persistence/UniqueStream_Sweep13.hpp"

#include "msvc6_msvcp.h"
#include "game/persistence/CLoadedObjectMap.hpp"
#include "game/objects/ObjectBase.hpp"

namespace game::persistence {
namespace {

/* 0x408BD0 (cdecl, one argument: the stream; ret 0): reads the id */
uint32_t CallReadUniqueId(void *stream)
{
    return S4R_CLoadedObjectMap_ReadId(static_cast<msvc6::IStream *>(stream));
}

/* 0x40C090 (cdecl, two arguments; ret 0). The caller pushes the object first and the id last, so the callee's first parameter
 * (the last push) is the id and the second is the object. */
void CallSetUnique(uint32_t id, void *self)
{
    S4R_CLoadedObjectMap_Set(id, self);
}

/* 0x408740 (thiscall, one argument: the stream; ret 4): writes the stamp of the base record to the stream (CEntityEvent::Dump uses
 * the same call) */
void CallWriteStamp(void *self, void *stream)
{
    reinterpret_cast<void(CC_THISCALL *)(void *, void *)>(&S4R_ObjectBase_WriteStamp)(self, stream);
}

/* the global 0x626874: the id last read by ReadUniqueIdIfGood (name is a guess) */
uint32_t &LastReadUniqueId()
{
    static uint32_t id = 1;
    return id;
}

}  // namespace

/* 0x40C470 (cdecl, one argument: the stream; ret 0; eax result). A null stream makes the original read the dword at address 4
 * (bug of the original kept: it faults the same way). */
uint32_t ReadUniqueIdIfGood(void *stream)
{
    uintptr_t streamObject = 0;
    if (stream != nullptr) {
        const uintptr_t streamVtable = *reinterpret_cast<const uintptr_t *>(stream);
        const int32_t virtualBaseOffset = *reinterpret_cast<const int32_t *>(streamVtable + 4);
        streamObject = reinterpret_cast<uintptr_t>(stream) + static_cast<uintptr_t>(virtualBaseOffset);
    }
    const uint32_t streamState = *reinterpret_cast<const uint32_t *>(streamObject + 4);
    if (streamObject != 0 && (streamState & 6u) == 0) {
        const uint32_t id = CallReadUniqueId(stream);
        LastReadUniqueId() = id;
        return id;
    }
    return static_cast<uint32_t>(streamObject);
}

/* 0x40C4B0 (cdecl, one argument: the stream; ret 0; eax result): ' ', the id, ' ' (eax = the stream of the last operator) */
void *WriteLastUniqueIdSpaced(void *stream)
{
    const uint32_t id = LastReadUniqueId();
    void *afterFirstSpace = msvcp_ostream_put_char(stream, ' ');
    void *afterId = msvcp_ostream_put_ulong(afterFirstSpace, id);
    return msvcp_ostream_put_char(afterId, ' ');
}

/* 0x40C4E0 (thiscall, one argument: the stream; ret 4; returns this). The original stores the base's vptr before the read,
 * which nothing can see. */
void *ConstructUniqueFromStream(void *self, void *stream)
{
    const uint32_t id = CallReadUniqueId(stream);
    ::new (self) CUnique(id);
    CallSetUnique(id, self);
    return self;
}

/* 0x40C520 (thiscall, one argument: the stream; ret 4; eax = the stream returned by the last operator). */
void *WriteUniqueIdOfObject(void *self, void *stream)
{
    CallWriteStamp(self, stream);
    const uint32_t id = static_cast<const CUnique *>(self)->id;
    void *afterFirstSpace = msvcp_ostream_put_char(stream, ' ');
    void *afterId = msvcp_ostream_put_ulong(afterFirstSpace, id);
    return msvcp_ostream_put_char(afterId, ' ');
}

}  // namespace game::persistence

uint32_t CC_CDECL S4R_ReadUniqueIdIfGood(void *stream)
{
    const uint32_t result = game::persistence::ReadUniqueIdIfGood(stream);
    S4R_NO_TAIL_JUMP();
    return result;
}

void *CC_CDECL S4R_WriteLastUniqueIdSpaced(void *stream)
{
    void *result = game::persistence::WriteLastUniqueIdSpaced(stream);
    S4R_NO_TAIL_JUMP();
    return result;
}

void *CC_THISCALL S4R_ConstructUniqueFromStream(void *self, void *stream)
{
    void *result = game::persistence::ConstructUniqueFromStream(self, stream);
    S4R_NO_TAIL_JUMP();
    return result;
}

void *CC_THISCALL S4R_WriteUniqueIdOfObject(void *self, void *stream)
{
    void *result = game::persistence::WriteUniqueIdOfObject(self, stream);
    S4R_NO_TAIL_JUMP();
    return result;
}
