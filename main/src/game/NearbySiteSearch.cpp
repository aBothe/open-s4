/* game/NearbySiteSearch.cpp - 0x424940, thiscall (this = building lists), six stack arguments, ret 0x18.
 *
 * Listing in short (0x424940 .. 0x424A37):
 *   index = arg6 < 0 ? 0x18 : (arg6 >= 0x4B ? 0x4A : arg6); count = uint16 at 0x66E5BE + 4 * index.
 *   flag = 0x4262E0(arg4) (cdecl, bool); delta = flag ? 2 : 0.
 *   for i in 0 .. count-1: x = arg1 + int8 at 0x66E6EC + 4i; y = arg2 + int8 at 0x66E6ED + 4i;
 *     if (uint)x < limit and (uint)y < limit (limit = int32 at 0x6829A8):
 *       if 0x427610(this, x, y, arg3, arg4, delta) != 0:
 *         result = 0x424750(this, x, y, arg3, arg4, 0); if flag: 0x426C20(this, result, 0); return result.
 *   return 0.
 * arg5 is never read. The callees are called at their addresses with the original conventions. */
#include "s4.h"
#include "game/NearbySiteSearch.hpp"

namespace {

constexpr uintptr_t kLimitAddress = 0x006829A8u;       /* int32: map limit, compared unsigned */
constexpr uintptr_t kCountTableAddress = 0x0066E5BEu;  /* uint16 per index, index stride 4 */
constexpr uintptr_t kOffsetTableAddress = 0x0066E6ECu; /* int8 x at +0, int8 y at +1, entry stride 4 */

constexpr uintptr_t kFlagCallee = 0x004262E0u;         /* cdecl (index): 1 for two building-kind codes, else 0 */
constexpr uintptr_t kProbeCallee = 0x00427610u;        /* thiscall (x, y, a3, a4, delta), ret 0x14 */
constexpr uintptr_t kPlaceCallee = 0x00424750u;        /* thiscall (x, y, a3, a4, zero), ret 0x14 */
constexpr uintptr_t kMarkCallee = 0x00426C20u;         /* thiscall (index, zero), ret 8 */

typedef uint8_t (CC_CDECL *NearbyFlagFn)(int32_t index);
typedef int32_t (CC_THISCALL *NearbyProbeFn)(void *self, int32_t x, int32_t y, int32_t a3, int32_t a4, int32_t delta);
typedef int32_t (CC_THISCALL *NearbyPlaceFn)(void *self, int32_t x, int32_t y, int32_t a3, int32_t a4, int32_t zero);
typedef void (CC_THISCALL *NearbyMarkFn)(void *self, int32_t index, int32_t zero);

} /* namespace */

int32_t CC_THISCALL S4R_SearchNearbySites_424940(game::buildings::CBuildingLists *self, int32_t arg1, int32_t arg2, int32_t arg3, int32_t arg4,
                                                 int32_t arg5, int32_t arg6)
{
    (void)arg5;

    int32_t index = arg6;
    if (index < 0) {
        index = 0x18;
    } else if (index >= 0x4B) {
        index = 0x4A;
    }

    const bool flag = reinterpret_cast<NearbyFlagFn>(kFlagCallee)(arg4) != 0;
    const int32_t delta = flag ? 2 : 0;

    const uint32_t count = *reinterpret_cast<const uint16_t *>(kCountTableAddress + 4u * static_cast<uint32_t>(index));
    for (uint32_t i = 0; i < count; ++i) {
        const uintptr_t entry = kOffsetTableAddress + 4u * static_cast<uintptr_t>(i);
        const int32_t x = static_cast<int32_t>(*reinterpret_cast<const int8_t *>(entry)) + arg1;
        const int32_t y = static_cast<int32_t>(*reinterpret_cast<const int8_t *>(entry + 1u)) + arg2;

        const uint32_t limit = static_cast<uint32_t>(GAME_VAR(int32_t, kLimitAddress));
        if (static_cast<uint32_t>(x) >= limit || static_cast<uint32_t>(y) >= limit) {
            continue;
        }

        if (reinterpret_cast<NearbyProbeFn>(kProbeCallee)(self, x, y, arg3, arg4, delta) != 0) {
            const int32_t result = reinterpret_cast<NearbyPlaceFn>(kPlaceCallee)(self, x, y, arg3, arg4, 0);
            if (flag) {
                reinterpret_cast<NearbyMarkFn>(kMarkCallee)(self, result, 0);
            }
            return result;
        }
    }
    return 0;
}
