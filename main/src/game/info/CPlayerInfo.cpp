/**
 * @file CPlayerInfo.cpp
 * @brief CPlayerInfo (namespace game::info)
 * @details
 *   CPlayerInfo (CPlayerInfo.hpp), one player's 0x30-byte record (vtable 0x5E8D0C, nine records from 0x7D19B0): Load (0x4F1160, slot 0) and Save (0x4F1190, slot 1) of race and colour through the stream's vtable. The reset (0x4F10A0) and the destructor body (0x4F0F20, Destroy) are rebuilt too. The constructor (0x4F0E80) is Construct. Tested: savetest roundtrip in both directions (Reset 27 hits, Save 2 hits in the rebuilt run).
 */

/* game/info/CPlayerInfo.cpp - CPlayerInfo: Load (0x4F1160, slot 0), Save (0x4F1190, slot 1), Reset (0x4F10A0) and the
   constructor (0x4F0E80, Construct). */
#include "s4.h"
#include "UnwindGuard.hpp"
#include "game/info/CPlayerInfo.hpp"

namespace game::info {

/* The stream's virtual functions: slot 0 reads count bytes into buf, slot 4 writes them (stdcall: stream, buf, count). */
#define STREAM_READ(stream, buf, count)  (((uint32_t (CC_STDCALL *)(void *, void *, uint32_t))VFUNC((stream), 0))((stream), (buf), (count)))
#define STREAM_WRITE(stream, buf, count) (((uint32_t (CC_STDCALL *)(void *, void *, uint32_t))VFUNC((stream), 4))((stream), (buf), (count)))

/* 0x4F1160: the race (+4) first, then the colour (+0x14), four bytes each */
void CPlayerInfo::Load(void *stream) {
    STREAM_READ(stream, &race, 4);
    STREAM_READ(stream, &colour, 4);
}

/* 0x4F1190: the same two dwords, written in the same order */
void CPlayerInfo::Save(void *stream) {
    STREAM_WRITE(stream, &race, 4);
    STREAM_WRITE(stream, &colour, 4);
}

/* 0x4F0E80 (thiscall, no arguments; ret 0; returns this): the constructor. See the header. */
CPlayerInfo *CPlayerInfo::Construct() {
    new (this) CPlayerInfo; /* before the name fields, so that the construction cannot drop their stores */
    name.allocator = 0;
    name.ptr = nullptr;
    name.len = 0;
    name.res = 0;
    msvc6::UnwindGuard freeName([this] { name.Free(); });
    Reset();
    freeName.Dismiss();
    return this;
}

/* 0x4F10A0: the five dwords to zero (race at +4, +8, +0xC, +0x10, colour at +0x14), then the name is assigned L"" with
   a zero length (the inlined wstring assign of the original calls wcslen on the literal, which is 0; _Tidy is called) */
void CPlayerInfo::Reset() {
    race = 0;
    homeCellX = 0;
    homeCellY = 0;
    netAddress = 0;
    colour = 0;
    MSVCP60_WAssign(&name, L"", 0);
}

/* 0x4F0F20: the name's buffer is released through its count (the inlined release of the original), then ptr, len and res
   are cleared (+0x1C, +0x20, +0x24). */
void CPlayerInfo::Destroy() {
    name.ReleaseShared();
}

} /* namespace game::info */

/* 0x4F10A0 (thiscall, no arguments) */
void CC_THISCALL S4R_CPlayerInfo_Reset(game::info::CPlayerInfo *self) {
    self->Reset();
}

/* 0x4F0E80 (thiscall, no arguments; ret 0; returns self) */
game::info::CPlayerInfo *CC_THISCALL S4R_CPlayerInfo_Construct(game::info::CPlayerInfo *self) {
    return self->Construct();
}

/* 0x4F0F20 (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_CPlayerInfo_Destroy(game::info::CPlayerInfo *self) {
    self->Destroy();
    S4R_NO_TAIL_JUMP();
}

/* 0x4F1160 (slot 0) */
void CC_STDCALL S4R_CPlayerInfo_Load(game::info::CPlayerInfo *self, void *stream) {
    self->Load(stream);
}

/* 0x4F1190 (slot 1) */
void CC_STDCALL S4R_CPlayerInfo_Save(game::info::CPlayerInfo *self, void *stream) {
    self->Save(stream);
}
