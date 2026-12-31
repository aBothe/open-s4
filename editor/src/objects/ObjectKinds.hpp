/* ObjectKinds.hpp - classification of object kinds as the editor's object code tests them (static, no object state).
 * The meaning of the ranges is a guess from their use; the numbers are the original's. */
#ifndef EDITOR_OBJECTS_OBJECTKINDS_HPP
#define EDITOR_OBJECTS_OBJECTKINDS_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace objects {

class ObjectKinds {
public:
    /* 0x415560 (stdcall, one argument: the kind; ret 4; returns 1 or 0 in eax): kinds 14 to 18 (signed compare). */
    static bool IsKindFrom14To18(int32_t kind);

    /* 0x416860 (stdcall, one argument: the kind; ret 4; returns the amount in eax): kind 46 gives 3500 (0xDAC),
     * 47 gives 4000 (0xFA0), 48 gives 5000 (0x1388), any other kind gives 0. Guess: a per-kind amount. */
    static int32_t KindAmount(int32_t kind);

    /* 0x416890 (stdcall, one argument: the kind; ret 4; returns 1 or 0 in eax): kinds 46 to 48 (signed compare). */
    static bool IsKindFrom46To48(int32_t kind);
};

/* Hook entries (the original's convention, stdcall with one argument). */
int32_t CC_STDCALL S4R_ObjectKinds_IsKindFrom14To18(int32_t kind); /* 0x415560 */
int32_t CC_STDCALL S4R_ObjectKinds_KindAmount(int32_t kind);       /* 0x416860 */
int32_t CC_STDCALL S4R_ObjectKinds_IsKindFrom46To48(int32_t kind); /* 0x416890 */

} // namespace objects
} // namespace editor

#endif
