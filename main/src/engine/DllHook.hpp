#ifndef S4R_ENGINE_DLLHOOK_HPP
#define S4R_ENGINE_DLLHOOK_HPP

#include <stdint.h>

namespace engine {

/* one hook into an engine DLL (the DLLs are rebuilt at their preferred image base) */
struct DllHook {
    uintptr_t addr;    /* original entry */
    uint8_t expect[5]; /* the first 5 bytes of the original, checked before anything is written */
    void *replacement; /* the rebuilt function */
    const char *tag;   /* the S4REBUILD_SKIP name */
};

} /* namespace engine */

#endif
