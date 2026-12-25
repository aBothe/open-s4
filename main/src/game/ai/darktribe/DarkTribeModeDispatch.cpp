/* game/ai/darktribe/DarkTribeModeDispatch.cpp - the hook thunk of 0x581260 (stdcall, two arguments, ret 8).
 *
 * Listing (the original, to its last ret):
 *   mov eax, [0x7D2814]        ; CAIDarkTribe::Current()
 *   test eax, eax / jne        ; no object: ret 8 with eax = 0
 *   mov ecx, [0xA325A4]; dec ecx; cmp ecx, 4; ja default   (unsigned: mode 1..5 are cases 0..4)
 *   jmp [ecx*4 + 0x5812F4]     ; case 0 -> 0x4FF4D0, 1 -> 0x4FF560, 2 -> 0x4FF5B0, 3 -> 0x4FF5F0, 4 -> 0x4FF630
 *   default -> 0x4FF4C0: xor eax, eax; ret 0xC (no other effect, so it is the value 0 here)
 *   each case pushes arg2, arg1 and the object and calls the block function (stdcall, object, x, y; ret 0xC); its eax is
 *   the result of the dispatcher.
 */
#include "msvc6.h"
#include "game/ai/darktribe/CAIDarkTribe.hpp"
#include "game/ai/darktribe/DarkTribeModeDispatch.hpp"

namespace {

/* 0xA325A4: the mode of the in-game state, a signed dword (its name is not known; see CellProperty.cpp) */
inline int32_t &InGameMode() { return GAME_VAR(int32_t, 0x00A325A4); }

} /* namespace */

int32_t CC_STDCALL S4R_DarkTribeDispatchByMode_581260(int32_t x, int32_t y)
{
    game::ai::darktribe::CAIDarkTribe *self = game::ai::darktribe::CAIDarkTribe::Current();
    if (self == nullptr)
        return 0;

    /* the original takes mode - 1 as an unsigned value, so modes 1..5 are the cases 0..4 and every other mode is the default */
    const uint32_t index = static_cast<uint32_t>(InGameMode()) - 1u;
    void *object = self;
    switch (index) {
    case 0:
        return S4R_CAIDarkTribe_BlockRecordFlagIs1Or2_4FF4D0(object, x, y);
    case 1:
        return S4R_CAIDarkTribe_BlockIndexOfSlot_4FF560(object, x, y);
    case 2:
        return S4R_CAIDarkTribe_BlockIndexOfWord_4FF5B0(object, x, y);
    case 3:
        return S4R_CAIDarkTribe_BlockIndexOfValue_4FF5F0(object, x, y);
    case 4:
        return S4R_CAIDarkTribe_BlockRecordFlagIs4_4FF630(object, x, y);
    default:
        /* 0x4FF4C0: xor eax, eax; ret 0xC */
        return 0;
    }
}
