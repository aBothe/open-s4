/* util/FillDwords.hpp - fills a strided run of dwords with the dword at a pointer (no class owns it: a helper of the game's arrays).
 * The original 0x496EE0 (stdcall, three stack arguments: destination, count, valuePointer; ret 0xc). It runs count times:
 * when the destination is not null, the dword at valuePointer is stored there; the destination then moves on by 4 bytes even when
 * it was null (the address is only added to, never dereferenced). The value is read again on every store that happens. A count of
 * zero does nothing. */
#ifndef S4R_UTIL_FILLDWORDS_HPP
#define S4R_UTIL_FILLDWORDS_HPP

#include "msvc6.h"

namespace util {

void FillDwordsFromPointer(uint32_t destination, uint32_t count, const uint32_t *valuePointer);

} /* namespace util */

/* hook entry (stdcall, three stack arguments; ret 0xc) */
void CC_STDCALL S4R_FillDwords_496EE0(uint32_t destination, uint32_t count, const uint32_t *valuePointer); /* 0x496EE0 */

#endif
