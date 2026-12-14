/* game/LoadObjectByKind.cpp - see the header (0x41B4D0). The reader is the rebuilt 0x4088D0; the cast and the throw are the original's
   runtime imports (0x5B03B0 __RTDynamicCast, cdecl; 0x5B0280 _CxxThrowException, stdcall, does not return). */
#include "msvc6.h"
#include "game/CPersistenceRegistry.hpp"
#include "game/LoadObjectByKind.hpp"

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
