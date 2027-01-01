/*
 * CPileManager_Load.cpp - CPileManager::Load (0x41AF30, thiscall, ret 4): the pile chunk of a save.
 */
#include "msvc6.h"
#include "game/simulation/CPileManager.hpp"
#include "game/persistence/CPersistenceRegistry.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "io/CMapFile.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "UnwindGuard.hpp"

namespace game::simulation {

void CPileManager::Load(io::CMapFile &file)
{
    uint32_t extra = 0;
    const uint8_t *data = file.FindChunk(0xA3, 0, &extra, nullptr);
    if (data == nullptr)
        return;

    msvc6::MsvcString text;
    text.Init(reinterpret_cast<const char *>(data));
    msvc6::UnwindGuard freeText([&] { text.Free(); });
    io::stream::TextReader in(text.ptr, text.len);

    unsigned version = 0;
    in >> &version;
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
    unsigned count = 0;
    in >> &count;
    for (unsigned i = 0; i < count; ++i) {
        S4R_PersistenceRegistry_ReadObject(&in);
        ++creations;
    }
}

}

/* 0x41AF30 (ret 4) */
void CC_THISCALL S4R_CPileManager_Load(game::simulation::CPileManager *self, io::CMapFile *file)
{
    self->Load(*file);
    S4R_NO_TAIL_JUMP();
}
