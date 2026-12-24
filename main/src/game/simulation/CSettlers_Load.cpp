/*
 * CSettlers_Load.cpp - CSettlers::Load (0x454DD0, thiscall, ret 4): the settler chunk of a save. The original's try block
 * starts at the version read and catches std::ios_base::failure.
 */
#include "s4.h"
#include "game/simulation/CSettlers.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/persistence/CPersistenceRegistry.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "io/CMapFile.hpp"
#include "io/stream/CIStrStream.hpp"
#include "msvc6_exception.h"
#include "msvc6_stream.h"
#include "UnwindGuard.hpp"

using msvc6::CatchTypeFrame;

namespace game::simulation {

namespace {

/* the body of the try block: the version, the settlers and the three grids */
__attribute__((noinline)) void ReadSettlers(CSettlers &settlers, msvc6::IStream &in)
{
    unsigned version = 0;
    in >> &version;
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
    unsigned count = 0;
    in >> &count;
    for (unsigned i = 0; i < count; ++i) {
        ObjectBase *settler = static_cast<ObjectBase *>(S4R_PersistenceRegistry_ReadObject(&in));
        ++settlers.settlerCount;
        settler->RemoveFlag(ObjectFlags::Selected);
    }
    for (int t = 0; t < 3; ++t) {
        for (int k = 0; k < 9 * 67; ++k)
            in >> reinterpret_cast<int *>(&settlers.grids[t][k]);
    }
}

/* false when a stream failure was caught */
__attribute__((noinline)) bool TryReadSettlers(CSettlers &settlers, msvc6::IStream &in)
{
    volatile msvc6::CatchTypeFrame frame;
    if (CATCH_TYPE_TRY(frame, MSVC_TYPE_IOS_FAILURE)) {
        ReadSettlers(settlers, in);
        CatchType_End(frame);
        return true;
    }
    return false;
}

}

void CSettlers::Load(io::CMapFile &file)
{
    S4R_Trace("CSettlerMgr load");
    ClearGrids();
    settlerCount = 0;

    uint32_t extra = 0;
    const uint8_t *data = file.FindChunk(0xA1, 0, &extra, nullptr);
    if (data == nullptr)
        return;

    io::stream::CIStrStream in;
    const uint32_t oldMask = in.Construct(reinterpret_cast<const char *>(data));
    msvc6::UnwindGuard destroyStream([&] { in.Destroy(); });
    if (!TryReadSettlers(*this, in.Stream()))
        S4R_Trace("output defect");
    in.RestoreMask(oldMask);
}

}

/* 0x454DD0 (ret 4) */
void CC_THISCALL S4R_CSettlers_Load(game::simulation::CSettlers *self, io::CMapFile *file)
{
    self->Load(*file);
    S4R_NO_TAIL_JUMP();
}
