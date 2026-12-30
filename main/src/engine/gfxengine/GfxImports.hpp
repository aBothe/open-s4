/*
 * GfxImports.hpp - the functions of other DLLs that the rebuilt GfxEngine calls, looked up here instead of through the
 * import table of GfxEngine.dll. rand and srand must be the game's C runtime's: the object draws seed and read its generator.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXIMPORTS_HPP
#define S4R_ENGINE_GFXENGINE_GFXIMPORTS_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine {

class GfxImports {
public:
    /* BBSupportTracePrintF (BB_Support.dll): level, format, ... */
    static inline void(CC_CDECL *trace)(unsigned level, const char *fmt, ...);
    static inline uint32_t(CC_STDCALL *directDrawCreate)(void *guid, void **directDraw, void *outer);
    /* the C runtime: operator new, free, rand, srand, _controlfp */
    static inline void *(CC_CDECL *operatorNew)(uint32_t size);
    static inline void(CC_CDECL *free)(void *block);
    static inline int32_t(CC_CDECL *rand)();
    static inline void(CC_CDECL *srand)(int32_t seed);
    static inline unsigned(CC_CDECL *controlfp)(unsigned value, unsigned mask);

    /* before the engine object is made (GfxStaticInit::RunOnce): msvcrt.dll is loaded as an import of this program;
     * false when one of the functions is missing */
    static bool Load();
};

} /* namespace engine::gfxengine */

#endif
