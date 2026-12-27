/*
 * OwnerTables_LoadVehicles.cpp - OwnerTables::LoadVehicles (0x46B990; thiscall, one stack argument: the map file; ret 4):
 * the vehicle chunk (0xA6) of a save. The original, in order:
 *   1. ClearOwnerTables (0x46BCD0) on this, before the chunk is looked up: the tables are cleared even without a chunk.
 *   2. FindChunk(0xA6, 0, &extra, null); no chunk: return.
 *   3. The chunk's text becomes a std::istringstream (io::stream::CIStringStream), its exception mask is badbit | failbit.
 *   4. try {
 *        version (must be 1, else the invalid-map exception); count; for each object:
 *          the persistence reader 0x4088D0 gives the object (null: the invalid-map exception);
 *          flags lose 0x200; its vtable slot 3 is called;
 *          InsertIntoBucket(this, owner, kind, id); the owner's counter 3 * (kind + 6 * owner) + weight goes up,
 *          weight 1 when flags has 0x1000000, else 2;
 *          a kind-2 object whose cell word (ship word table) is not 0xC000 under mask 0xC300 loses 0x100 and gets
 *          its vtable slot 8 (SubHealth) with 0x4000.
 *      } catch (std::ios_base::failure &): the invalid-map exception (the same object and throw info as
 *      game::persistence::ThrowInvalidEntityVersion, which is also the version exit).
 *   5. The exception mask is restored (normal path only); the stream and the text are destroyed on every path.
 */
#include "s4.h"
#include "game/simulation/OwnerTables.hpp"
#include "game/simulation/BucketUnlink.hpp"
#include "game/simulation/RemoveFromOwnerBucket.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/ObjectFlags.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/map/Landscape.hpp"
#include "game/persistence/CPersistenceRegistry.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "io/CMapFile.hpp"
#include "io/stream/CIStringStream.hpp"
#include "msvc6_stream.h"
#include "UnwindGuard.hpp"

using msvc6::CatchTypeFrame;

namespace game::simulation {

namespace {

/* the original's throw for a null object: the invalid-map exception (vtable 0x5C1B88, throw info 0x60C650), the same
   bits as game::persistence::ThrowInvalidEntityVersion. Never returns. */
__attribute__((noinline)) void ThrowInvalidMapException()
{
    void *exception = INVALID_MAP_EXCEPTION_VTBL;
    CXX_THROW_CALL(&exception, engine::bbsupport::CBBException::ThrowInfo());
    for (;;) {
    } /* not reached: _CxxThrowException does not return */
}

/* one object of the chunk (the loop body of the original) */
void __attribute__((noinline)) ReadVehicle(OwnerTables &tables, msvc6::IStream &in)
{
    ObjectBase *const vehicle = static_cast<ObjectBase *>(S4R_PersistenceRegistry_ReadObject(&in));
    if (vehicle == nullptr)
        ThrowInvalidMapException();

    /* bit 0x200 (ObjectFlags::Selected) is cleared before the slot-3 call (a guess: the bit's meaning is not known) */
    vehicle->RemoveFlag(ObjectFlags::Selected);
    reinterpret_cast<void (CC_THISCALL *)(ObjectBase *)>(VFUNC(vehicle, 3))(vehicle);

    /* the fields are read again after the call, as the original does */
    InsertIntoBucket(&tables, vehicle->Player(), vehicle->type, vehicle->id);

    /* counter index 3 * (kind + 6 * owner) + weight (see RemoveFromOwnerBucket.hpp). The weight bit 0x1000000 is
       ObjectFlags::UnderConstruction in the enum; its use here is the weight rule, not the name */
    const unsigned owner = vehicle->Player();
    const unsigned kind = vehicle->type;
    const unsigned weight = vehicle->HasFlag(ObjectFlags::UnderConstruction) ? 1u : 2u;
    ++reinterpret_cast<uint16_t *>(tables.counters1C)[3 * (kind + 6 * owner) + weight];

    if (vehicle->kind == ObjectKind::Vehicle) {
        const unsigned cell = vehicle->CellIndex();
        const uint16_t shipWord = game::map::Landscape::Get().ShipWords()[cell];
        if ((shipWord & 0xC300) != 0xC000) {
            /* bit 0x100 (ObjectFlags::Visible) is cleared before SubHealth (a guess: the bit's meaning is not known) */
            vehicle->RemoveFlag(ObjectFlags::Visible);
            vehicle->CallSubHealth(0x4000);
        }
    }
}

/* the try block of the original: the version, the count and the objects. false when an ios_base::failure was caught */
bool __attribute__((noinline)) TryReadVehicles(OwnerTables &tables, msvc6::IStream &in)
{
    volatile CatchTypeFrame frame;
    if (CATCH_TYPE_TRY(frame, ".?AVfailure@ios_base@std@@")) {
        unsigned version = 0;
        in >> &version;
        if (version != 1)
            game::persistence::ThrowInvalidEntityVersion();
        unsigned count = 0;
        in >> &count;
        for (unsigned i = 0; i < count; ++i)
            ReadVehicle(tables, in);
        CatchType_End(frame);
        return true;
    }
    return false;
}

}

/* 0x46B990 (thiscall, one stack argument: the map file; ret 4) */
void OwnerTables::LoadVehicles(io::CMapFile &file)
{
    ClearOwnerTables(this);

    uint32_t extra = 0;
    const uint8_t *data = file.FindChunk(0xA6, 0, &extra, nullptr);
    if (data == nullptr)
        return;

    msvc6::MsvcString text;
    text.Init(reinterpret_cast<const char *>(data));
    msvc6::UnwindGuard freeText([&] { text.Free(); });
    io::stream::CIStringStream in;
    const uint32_t oldMask = in.Construct(text);
    msvc6::UnwindGuard destroyStream([&] { in.Destroy(); });

    if (!TryReadVehicles(*this, in.Stream()))
        game::persistence::ThrowInvalidEntityVersion();
    in.RestoreMask(oldMask);
}

}

/* 0x46B990 (thiscall, one stack argument: the map file; ret 4) */
void CC_THISCALL S4R_OwnerTables_LoadVehicles(game::simulation::OwnerTables *self, io::CMapFile *file)
{
    self->LoadVehicles(*file);
    S4R_NO_TAIL_JUMP();
}
