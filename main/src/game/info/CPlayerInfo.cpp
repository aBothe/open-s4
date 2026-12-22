/**
 * @file CPlayerInfo.cpp
 * @brief CPlayerInfo (namespace game::info)
 * @details
 *   CPlayerInfo (CPlayerInfo.hpp), one player's 0x30-byte record (vtable 0x5E8D0C, nine records from 0x7D19B0): Load (0x4F1160, slot 0) and Save (0x4F1190, slot 1) of race and colour through the stream's vtable. The reset (0x4F10A0) is rebuilt too. The constructor (0x4F0E80) and the destructor (0x4F0F20) are original. Tested: savetest roundtrip in both directions (Reset 27 hits, Save 2 hits in the rebuilt run).
 */

/* game/info/CPlayerInfo.cpp - CPlayerInfo: Load (0x4F1160, slot 0), Save (0x4F1190, slot 1) and Reset (0x4F10A0). The
   constructor (0x4F0E80) stays original: it has the C++ exception frame and the wstring setup. */
#include "s4.h"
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

/* 0x4F10A0: the five dwords to zero (race at +4, +8, +0xC, +0x10, colour at +0x14), then the name is assigned L"" with
   a zero length (the inlined wstring assign of the original calls wcslen on the literal, which is 0; _Tidy is called) */
void CPlayerInfo::Reset() {
    race = 0;
    field08 = 0;
    field0C = 0;
    netAddress = 0;
    colour = 0;
    MSVCP60_WAssign(&name, L"", 0);
}

} /* namespace game::info */

/* 0x4F10A0 (thiscall, no arguments) */
void CC_THISCALL S4R_CPlayerInfo_Reset(game::info::CPlayerInfo *self) {
    self->Reset();
}

/* 0x4F1160 (slot 0) */
void CC_STDCALL S4R_CPlayerInfo_Load(game::info::CPlayerInfo *self, void *stream) {
    self->Load(stream);
}

/* 0x4F1190 (slot 1) */
void CC_STDCALL S4R_CPlayerInfo_Save(game::info::CPlayerInfo *self, void *stream) {
    self->Save(stream);
}
