/*
 * CPileManager_Load.cpp - CPileManager::Load (0x41AF30, thiscall, ret 4): the pile chunk of a save.
 */
#include "s4.h"
#include "game/simulation/CPileManager.hpp"
#include "game/persistence/CPersistenceRegistry.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "io/CMapFile.hpp"
#include "io/stream/CIStringStream.hpp"
#include "msvc6_stream.h"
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
    io::stream::CIStringStream in;
    const uint32_t oldMask = in.Construct(text);
    msvc6::UnwindGuard destroyStream([&] { in.Destroy(); });

    unsigned version = 0;
    in.Stream() >> &version;
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
    unsigned count = 0;
    in.Stream() >> &count;
    for (unsigned i = 0; i < count; ++i) {
        S4R_PersistenceRegistry_ReadObject(&in.Stream());
        ++creations;
    }
    in.RestoreMask(oldMask);
}

}

/* 0x41AF30 (ret 4) */
void CC_THISCALL S4R_CPileManager_Load(game::simulation::CPileManager *self, io::CMapFile *file)
{
    self->Load(*file);
    S4R_NO_TAIL_JUMP();
}
