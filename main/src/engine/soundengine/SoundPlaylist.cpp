/*
 * SoundPlaylist.cpp - rebuilt methods of the playlist entry of SoundEngine.dll (image base 0x19000000). Each method is a
 * member; the S4R_SoundPlaylist_* thunks at the bottom are the hook targets at the original addresses (thiscall, the
 * arguments as the listing pops them). Imports are called through their IAT slots (SE_IAT), as stdcall.
 *
 * Ported and verified against the listing (each read to its last ret):
 *   0x19002BBB GetCurrentTitle (thiscall, ret)
 *   0x19002BE4 UpdateStreamPosition (thiscall, ret): _AIL_stream_position@4
 *   0x19002C05 SeekStream (thiscall, ret): _AIL_set_stream_position@8
 *   0x19002C16 SetIndex (thiscall, 1 arg, ret 4)
 *   0x19002C2B SetField28 (thiscall, 1 arg, ret 4)
 *   0x19002C39 SetStream (thiscall, 1 arg, ret 4)
 *   0x19002C43 GetItemValue (thiscall, 1 arg, ret 4)
 *
 * The setters return the argument (the listing loads it into eax before the store).
 */
#include <stddef.h>
#include <stdint.h>
#include "s4.h"
#include "SoundPlaylist.hpp"

namespace engine::soundengine {
namespace {

/* the import slots of SoundEngine.dll (the loader writes the target address into them) */
#define SE_IAT(addr) (*reinterpret_cast<void *const *>(addr))

/* _AIL_stream_position@4 (mss32.dll): stdcall, one stream handle */
int32_t AilStreamPosition(uint32_t stream)
{
    return reinterpret_cast<int32_t(CC_STDCALL *)(uint32_t)>(SE_IAT(0x19005118))(stream);
}

/* _AIL_set_stream_position@8 (mss32.dll): stdcall, (stream, position) */
int32_t AilSetStreamPosition(uint32_t stream, int32_t position)
{
    return reinterpret_cast<int32_t(CC_STDCALL *)(uint32_t, int32_t)>(SE_IAT(0x19005158))(stream, position);
}

} // namespace

/* 0x19002BE4 (thiscall, ret): m_position24 = AIL_stream_position(m_stream); eax = the new position. */
int32_t SoundPlaylist::UpdateStreamPosition()
{
    m_position24 = AilStreamPosition(m_stream);
    return m_position24;
}

/* 0x19002C05 (thiscall, ret): push position, push stream, call _AIL_set_stream_position@8; eax = its result. */
int32_t SoundPlaylist::SeekStream()
{
    return AilSetStreamPosition(m_stream, m_position24);
}

/* --- hook targets: the original addresses, thiscall ------------------------------------------------------------------- */

CC_THISCALL const char *S4R_SoundPlaylist_GetCurrentTitle(SoundPlaylist *self) { return self->GetCurrentTitle(); }

CC_THISCALL int32_t S4R_SoundPlaylist_UpdateStreamPosition(SoundPlaylist *self) { return self->UpdateStreamPosition(); }

CC_THISCALL int32_t S4R_SoundPlaylist_SeekStream(SoundPlaylist *self) { return self->SeekStream(); }

CC_THISCALL int32_t S4R_SoundPlaylist_SetIndex(SoundPlaylist *self, int32_t value) { return self->SetIndex(value); }

CC_THISCALL int32_t S4R_SoundPlaylist_SetField28(SoundPlaylist *self, int32_t value) { return self->SetField28(value); }

CC_THISCALL int32_t S4R_SoundPlaylist_SetStream(SoundPlaylist *self, int32_t stream) { return self->SetStream(stream); }

CC_THISCALL uint32_t S4R_SoundPlaylist_GetItemValue(SoundPlaylist *self, int32_t i) { return self->GetItemValue(i); }

} // namespace engine::soundengine
