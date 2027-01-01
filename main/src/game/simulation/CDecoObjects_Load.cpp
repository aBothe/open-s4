/*
 * CDecoObjects_Load.cpp - CDecoObjects::Load (0x40E370, thiscall, ret 4): the deco object chunk of a save.
 */
#include "msvc6.h"
#include "game/simulation/CDecoObjects.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "io/CMapFile.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "UnwindGuard.hpp"

namespace game::simulation {

void CDecoObjects::Load(io::CMapFile &file)
{
    ClearCells();
    uint32_t extra = 0;
    const uint8_t *data = file.FindChunk(0xA4, 0, &extra, nullptr);
    if (data == nullptr)
        return;

    msvc6::MsvcString text;
    text.Init(reinterpret_cast<const char *>(data));
    msvc6::UnwindGuard freeText([&] { text.Free(); });
    io::stream::TextReader in(text.ptr, text.len);

    unsigned version; /* the stream writes it */
    in >> &version;
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
    in >> reinterpret_cast<bool *>(&isObjectInfoLoaded);

    unsigned count = 0;
    in >> &count;
    for (unsigned i = 0; i < count; ++i) {
        bool pooled = false;
        in >> &pooled;
        unsigned long header; /* a leading dword of the record, read and not used */
        in >> &header;

        /* the record is peeked: its fields are read here for the arguments, then the stream goes back and CreateObject
           reads them again */
        const long recordStart = in.Position();
        unsigned unused;
        uint16_t id;
        uint16_t kind;
        int position; /* x: the low word, y: the high word (signed) */
        short variant;
        int unused2;
        in >> &unused;
        in >> &id;
        in >> &kind;
        in >> &position;
        in >> &variant;
        in >> &unused2;
        in.Seek(recordStart);

        CreateObjectByteFlag(position & 0xFFFF, position >> 16, kind, variant & 0xFF, id,
                             static_cast<uint8_t>(pooled), &in);
    }
}

}

/* 0x40E370 (ret 4) */
void CC_THISCALL S4R_CDecoObjects_Load(game::simulation::CDecoObjects *self, io::CMapFile *file)
{
    self->Load(*file);
    S4R_NO_TAIL_JUMP();
}
