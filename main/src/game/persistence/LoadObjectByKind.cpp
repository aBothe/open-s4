/* game/persistence/LoadObjectByKind.cpp - LoadObjectByKind (0x41B4D0, cdecl, stream and kind; ret 0): the object load by kind. Names are guesses
   from the use.
   Kinds 0 to 5 (unsigned compare) read the object with the rebuilt persistence reader (S4R_PersistenceRegistry_ReadObject, 0x4088D0)
   and return the __RTDynamicCast (0x5B03B0) of it from the base type descriptor 0x626890 to the kind target (0x6279C8, 0x627730,
   0x6279F0, 0x6276E0, 0x627AB0, 0x627708), called as (object, 0, base, target, 1).
   A kind above 5 throws an exception object (vtable 0x5C1B88, as 0x404200 writes it) through _CxxThrowException (0x5B0280, stdcall,
   throw info 0x60C650) and does not return. The cast and the throw are the original's runtime imports; the reader is the rebuilt 0x4088D0.
   Checked: checkrets 0 mismatches (checkrets stops its sweep at a call to 0x5B0280, which never returns); romans1 identical with the
   hook skipped and on (6 of 6); random-map runs through; 0 access violations. Not confirmed by a test: the load runs only on a save
   load, which the seed runs do not exercise. */
#include "msvc6.h"
#include "game/persistence/CPersistenceRegistry.hpp"
#include "game/persistence/LoadObjectByKind.hpp"

namespace game::persistence {

namespace {

#define LOAD_RTDYNAMICCAST ((void *(CC_CDECL *)(void *, int, const void *, const void *, int))0x005B03B0)
#define LOAD_THROW ((void(CC_STDCALL *)(void *, const void *))0x005B0280)

/* the case targets, in kind order */
const uint32_t kTargets[6] = {0x006279C8, 0x00627730, 0x006279F0, 0x006276E0, 0x00627AB0, 0x00627708};
const uint32_t kBaseType = 0x00626890;
const uint32_t kThrowInfo = 0x0060C650;
const uint32_t kExcVtable = 0x005C1B88;

}

void *LoadObjectByKind(void *stream, uint32_t kind)
{
    if (kind > 5) {
        /* the original's default: the exception object is only its vtable */
        void *exc[1];
        exc[0] = reinterpret_cast<void *>(kExcVtable);
        LOAD_THROW(exc, reinterpret_cast<const void *>(kThrowInfo));
        return nullptr; /* not reached: _CxxThrowException does not return */
    }
    void *obj = S4R_PersistenceRegistry_ReadObject(stream);
    return LOAD_RTDYNAMICCAST(obj, 0, reinterpret_cast<const void *>(kBaseType),
                              reinterpret_cast<const void *>(kTargets[kind]), 1);
}

}

void *CC_CDECL S4R_LoadObjectByKind(void *stream, uint32_t kind)
{
    return game::persistence::LoadObjectByKind(stream, kind);
}
