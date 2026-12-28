/*
 * FlyingEntityBuckets_Load.cpp - FlyingEntityBuckets::Load (0x46F030, thiscall, ret 4): the flying entities chunk (0xA8) of a save.
 * The original's trace "CFlyingMgr load" comes first, then ClearBuckets (0x46EDE0). The chunk is read through an istrstream
 * (CIStrStream, the exception mask is badbit | failbit while it lives). The try block starts at the version read and catches
 * std::ios_base::failure; the catch traces "output defect" and the mask is restored after it.
 *
 * Layout of the chunk, as the original reads it: version (must be 1), count, then count objects (each read by the registry;
 * the object goes into the bucket Insert(owner = high nibble of +0x20, sub = word +0x0C, id = word +0x08) and lastSpawnedId gets its id),
 * then the 18 heads (ints, +4) and the 18 counts (ints, +0x4C). The count of each bucket is not changed by the loop.
 */
#include "s4.h"
#include "game/simulation/FlyingEntityBuckets.hpp"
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

constexpr uint32_t kChunkFlyingEntities = 0xA8;
constexpr int kBucketCount = 18; /* the heads at +4 and the counts at +0x4C */

/* the body of the try block: the version, the objects, the heads and the counts */
__attribute__((noinline)) void ReadFlyingEntities(FlyingEntityBuckets &list, msvc6::IStream &in)
{
    unsigned version = 0;
    in >> &version;
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
    unsigned count = 0;
    in >> &count;
    for (unsigned i = 0; i < count; ++i) {
        ObjectBase *object = static_cast<ObjectBase *>(S4R_PersistenceRegistry_ReadObject(&in));
        list.Insert(static_cast<int>(object->Player()), static_cast<int>(object->type), static_cast<uint32_t>(object->id));
        list.lastSpawnedId = static_cast<uint32_t>(object->id);
    }
    for (int i = 0; i < kBucketCount; ++i)
        in >> reinterpret_cast<int *>(&list.heads[i]);
    for (int i = 0; i < kBucketCount; ++i)
        in >> reinterpret_cast<int *>(&list.counts[i]);
}

/* false when a stream failure was caught */
__attribute__((noinline)) bool TryReadFlyingEntities(FlyingEntityBuckets &list, msvc6::IStream &in)
{
    volatile msvc6::CatchTypeFrame frame;
    if (CATCH_TYPE_TRY(frame, MSVC_TYPE_IOS_FAILURE)) {
        ReadFlyingEntities(list, in);
        CatchType_End(frame);
        return true;
    }
    return false;
}

}

/* 0x46F030 (thiscall, one stack argument: the CMapFile; ret 4). See the header. */
void FlyingEntityBuckets::Load(io::CMapFile &file)
{
    S4R_Trace("CFlyingMgr load");
    ClearBuckets();

    uint32_t extra = 0;
    const uint8_t *data = file.FindChunk(kChunkFlyingEntities, 0, &extra, nullptr);
    if (data == nullptr)
        return;

    io::stream::CIStrStream in;
    const uint32_t oldMask = in.Construct(reinterpret_cast<const char *>(data));
    msvc6::UnwindGuard destroyStream([&] { in.Destroy(); });
    if (!TryReadFlyingEntities(*this, in.Stream()))
        S4R_Trace("output defect");
    in.RestoreMask(oldMask);
}

}

/* hook entry: 0x46F030 (see FlyingEntityBuckets::Load); ret 4 */
void CC_THISCALL S4R_FlyingEntityBuckets_Load(game::simulation::FlyingEntityBuckets *self, io::CMapFile *file)
{
    self->Load(*file);
    S4R_NO_TAIL_JUMP();
}
