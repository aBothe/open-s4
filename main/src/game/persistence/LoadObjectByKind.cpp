/* game/persistence/LoadObjectByKind.cpp - LoadObjectByKind (0x41B4D0, cdecl, stream and kind; ret 0): the object load by kind. Names are guesses
   from the use.
   Kinds 0 to 5 (unsigned compare) read the object with the rebuilt persistence reader (S4R_PersistenceRegistry_ReadObject, 0x4088D0)
   and check that it is the pile role of the kind (0 production, 1 deliver, 2 storage, 3 anywhere, 4 trade, 5 building site).
   The original checks with __RTDynamicCast (0x5B03B0, a failure throws); the rebuilt classes have no runtime type data, so the
   role's type id is compared, and a wrong one throws the same object as a kind above 5.
   A kind above 5 throws an exception object (vtable 0x5C1B88, as 0x404200 writes it) through _CxxThrowException (0x5B0280, stdcall,
   throw info 0x60C650) and does not return. The throw is the original's runtime import; the reader is the rebuilt 0x4088D0.
   Checked: checkrets 0 mismatches (checkrets stops its sweep at a call to 0x5B0280, which never returns); romans1 identical with the
   hook skipped and on (6 of 6); random-map runs through; 0 access violations. Not confirmed by a test: the load runs only on a save
   load, which the seed runs do not exercise. */
#include "msvc6.h"
#include "engine/bbsupport/CBBException.hpp"
#include "game/roles/IPileRole.hpp"
#include "game/roles/piles/CAnyWherePileRole.hpp"
#include "game/roles/piles/CBuildingSitePileRole.hpp"
#include "game/roles/piles/CDeliverPileRole.hpp"
#include "game/roles/piles/CProductionPileRole.hpp"
#include "game/roles/piles/CStoragePileRole.hpp"
#include "game/roles/piles/CTradePileRole.hpp"
#include "game/persistence/CPersistenceRegistry.hpp"
#include "game/persistence/LoadObjectByKind.hpp"

namespace game::persistence {

namespace {

#define LOAD_THROW msvc6::CxxThrowException

const uint32_t kExcVtable = 0x005C1B88u;

int TypeIdOfKind(uint32_t kind)
{
    using namespace game::roles::piles;
    switch (kind) {
    case 0: return CProductionPileRole::GlobalTypeId();
    case 1: return CDeliverPileRole::GlobalTypeId();
    case 2: return CStoragePileRole::GlobalTypeId();
    case 3: return CAnyWherePileRole::GlobalTypeId();
    case 4: return CTradePileRole::GlobalTypeId();
    default: return CBuildingSitePileRole::GlobalTypeId();
    }
}

void ThrowWrongKind()
{
    /* the exception object is only its vtable */
    void *exc[1];
    exc[0] = reinterpret_cast<void *>(kExcVtable);
    LOAD_THROW(exc, engine::bbsupport::CBBException::ThrowInfo());
}

}

void *LoadObjectByKind(void *stream, uint32_t kind)
{
    if (kind > 5) {
        ThrowWrongKind(); /* the original's default */
        return nullptr;   /* not reached: _CxxThrowException does not return */
    }
    void *obj = S4R_PersistenceRegistry_ReadObject(stream);
    if (obj != nullptr && static_cast<game::roles::IPileRole *>(obj)->TypeId() != TypeIdOfKind(kind))
        ThrowWrongKind();
    return obj;
}

}

void *CC_CDECL S4R_LoadObjectByKind(void *stream, uint32_t kind)
{
    return game::persistence::LoadObjectByKind(stream, kind);
}
