/**
 * @file GeneralEntry.cpp
 * @brief GeneralEntry (namespace game::savegame): one of the eight entries of the GENERAL chunk.
 * @details
 *   The loader 0x407750 reads the entry from the save stream. It is thiscall with one stack argument (the stream),
 *   ret 4. The entry is read only when its version dword is 1; any other version leaves the entry as it is.
 */

/*
 * GeneralEntry.cpp - GeneralEntry::Load (0x407750), called by the GENERAL chunk's loader (CGameChunkGeneral::Load) for
 * each of the eight entries. The stream's slot 0 reads bytes: (stream, buffer, count), stdcall.
 */
#include "msvc6.h"
#include "game/savegame/GeneralEntry.hpp"
#include "io/stream/CMemStream.hpp"

using game::savegame::GeneralEntry;

/* stream slot 0: read n bytes into p (stdcall: the stream, the buffer, the count) */
static void ReadBytes(void *s, void *p, uint32_t n)
{
    reinterpret_cast<io::stream::CMemStream *>(s)->Read(p, n);
}

/* 0x407750: the version dword, then (only for version 1) the tag, the 0x40 text bytes, d44, d48, d4c and the byte b50 */
void GeneralEntry::Load(void *s)
{
    uint32_t version = 0;
    ReadBytes(s, &version, 4);
    if (version != 1)
        return;
    ReadBytes(s, &tag, 4);
    ReadBytes(s, text, 0x40);
    ReadBytes(s, &d44, 4);
    ReadBytes(s, &d48, 4);
    ReadBytes(s, &d4c, 4);
    ReadBytes(s, &b50, 1);
}

/* stream slot 4: write n bytes from p (stdcall: the stream, the buffer, the count) */
static void WriteStreamBytes(void *s, const void *p, uint32_t n)
{
    reinterpret_cast<io::stream::CMemStream *>(s)->WriteBytes(p, n);
}

/* 0x4076E0: the version dword 1, then the tag, the 0x40 text bytes, d44, d48, d4c and the byte b50 (thiscall, one stack argument: the stream; ret 4) */
void GeneralEntry::Save(void *s)
{
    uint32_t version = 1;
    WriteStreamBytes(s, &version, 4);
    WriteStreamBytes(s, &tag, 4);
    WriteStreamBytes(s, text, 0x40);
    WriteStreamBytes(s, &d44, 4);
    WriteStreamBytes(s, &d48, 4);
    WriteStreamBytes(s, &d4c, 4);
    WriteStreamBytes(s, &b50, 1);
}

void CC_THISCALL S4R_GeneralEntry_Save(GeneralEntry *self, void *stream)
{
    self->Save(stream);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_GeneralEntry_Load(GeneralEntry *self, void *stream)
{
    self->Load(stream);
    S4R_NO_TAIL_JUMP();
}
