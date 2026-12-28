/*
 * CEcoSectorManager_Load.cpp - CEcoSectorManager::Load (0x4A0530, thiscall, ret 4): the eco sector manager chunk of a save.
 *
 * The original's handlers: `catch (std::ios_base::failure&)` around everything after the version read up to the restore of
 * the exception mask (it throws the invalid-map exception), and `catch (...)` around the loop of the id vectors (it is
 * swallowed and the load goes on).
 */
#include "s4.h"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/persistence/CPersistenceRegistry.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "io/CMapFile.hpp"
#include "io/stream/CIStringStream.hpp"
#include "msvc6_heap.h"
#include "msvc6_stream.h"
#include "UnwindGuard.hpp"

using game::ecosector::CEcoSectorManager;
using msvc6::CatchAllFrame;
using msvc6::CatchTypeFrame;

namespace {

constexpr int kBaseCount = 9;

void __attribute__((noinline)) ReadIds(CEcoSectorManager &manager, msvc6::IStream &in, int players)
{
    for (int player = 0; player < players; ++player) {
        int idCount = 0;
        in >> &idCount;
        for (int i = 0; i < idCount; ++i) {
            uint16_t id;
            in >> &id;
            manager.ids[player].PushBack(id);
        }
    }
}

/* catch (...) around the id vectors */
void __attribute__((noinline)) TryReadIds(CEcoSectorManager &manager, msvc6::IStream &in, int players)
{
    volatile CatchAllFrame frame;
    if (CATCH_ALL_TRY(frame)) {
        ReadIds(manager, in, players);
        CatchAll_End(frame);
    }
}

void __attribute__((noinline)) ReadFields(CEcoSectorManager &manager, msvc6::IStream &in)
{
    in >> &manager.sectorMergeInProgress;
    in >> &manager.minCleared;
    in >> &manager.count;
    in >> &manager.maxIndex;
    in >> reinterpret_cast<int *>(&manager.serial);

    int objectCount = 0;
    in >> &objectCount;
    for (int i = 0; i < objectCount; ++i)
        S4R_PersistenceRegistry_ReadObject(&in);
    in >> &manager.tickCounter;

    unsigned unused = 0;
    unsigned baseCount = 0;
    in >> &unused;
    in >> &baseCount;
    if (baseCount > kBaseCount) {
        /* the saved array is longer than base: read it whole and keep the front. The original leaks it on a throw. */
        int *const saved = static_cast<int *>(game_new(baseCount * sizeof(int)));
        for (unsigned i = 0; i < baseCount; ++i)
            in >> &saved[i];
        for (int i = 0; i < kBaseCount; ++i)
            manager.base[i] = saved[i];
        game_delete(saved);
    } else {
        for (unsigned i = 0; i < baseCount; ++i)
            in >> &manager.base[i];
        /* the original's loop that clears the rest runs from baseCount to baseCount: it does nothing */
    }

    int players = 0;
    in >> &players;
    TryReadIds(manager, in, players);
}

/* catch (std::ios_base::failure&): false when it was caught */
bool __attribute__((noinline)) TryReadFields(CEcoSectorManager &manager, msvc6::IStream &in, unsigned version)
{
    volatile CatchTypeFrame frame;
    if (CATCH_TYPE_TRY(frame, ".?AVfailure@ios_base@std@@")) {
        if (version != 3)
            game::persistence::ThrowInvalidEntityVersion();
        ReadFields(manager, in);
        CatchType_End(frame);
        return true;
    }
    return false;
}

}

namespace game::ecosector {

void CEcoSectorManager::Load(io::CMapFile &file)
{
    uint32_t extra = 0;
    const uint8_t *data = file.FindChunk(0xB4, 0, &extra, nullptr);
    if (data == nullptr)
        return;

    msvc6::MsvcString text;
    text.Init(reinterpret_cast<const char *>(data));
    msvc6::UnwindGuard freeText([&] { text.Free(); });
    io::stream::CIStringStream in;
    const uint32_t oldMask = in.Construct(text);
    msvc6::UnwindGuard destroyStream([&] { in.Destroy(); });

    unsigned version; /* the stream writes it */
    in.Stream() >> &version;
    if (!TryReadFields(*this, in.Stream(), version))
        game::persistence::ThrowInvalidEntityVersion();
    in.RestoreMask(oldMask);
}

}

/* 0x4A0530 (ret 4) */
void CC_THISCALL S4R_CEcoSectorManager_Load(game::ecosector::CEcoSectorManager *self, io::CMapFile *file)
{
    self->Load(*file);
    S4R_NO_TAIL_JUMP();
}
