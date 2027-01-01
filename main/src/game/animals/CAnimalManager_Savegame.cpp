/*
 * CAnimalManager_Savegame.cpp - CAnimalManager::Load (0x415050, thiscall, ret 4): the animal chunk of a save.
 */
#include "msvc6.h"
#include "util/Traces.hpp"
#include "game/animals/CAnimalManager.hpp"
#include "game/persistence/CPersistenceRegistry.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "io/CMapFile.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "UnwindGuard.hpp"

namespace game {
namespace animals {

void CAnimalManager::Load(io::CMapFile &file)
{
    ClearBlocks();
    S4R_Trace("DecoObjMgr load"); /* the original's text */

    uint32_t extra = 0;
    const uint8_t *data = file.FindChunk(0xA5, 0, &extra, nullptr);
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
    for (unsigned i = 0; i < count; ++i)
        S4R_PersistenceRegistry_ReadObject(&in);
}

}
}

/* 0x415050 (ret 4) */
void CC_THISCALL S4R_CAnimalManager_Load(game::animals::CAnimalManager *self, io::CMapFile *file)
{
    self->Load(*file);
    S4R_NO_TAIL_JUMP();
}
