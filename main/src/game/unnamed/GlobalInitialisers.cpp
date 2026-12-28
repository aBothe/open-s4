/* game/unnamed/GlobalInitialisers.cpp - the four static initialisers of GlobalInitialisers.hpp */
#include "msvc6.h"
#include "game/CTextScroller.hpp"
#include "game/unnamed/GlobalInitialisers.hpp"

namespace {

/* the dword at an address of the original's data */
int32_t &Int32At(uintptr_t address)
{
    return GAME_VAR(int32_t, address);
}

/* the two dwords that the entry stores -1 into (the original's 0x4F0820 and 0x4F0840 bodies) */
inline int32_t StoreNegativeOnePair(uintptr_t firstAddress, uintptr_t secondAddress)
{
    int32_t value = -1;
    Int32At(firstAddress) = value;
    Int32At(secondAddress) = value;
    return value;
}

} /* namespace */

/* 0x4F0810 (cdecl, no arguments; ret 0; returns -1 in eax): the entry jumps to the body at 0x4F0820 */
int32_t CC_CDECL S4R_NegativeOnePair_4F0810(void)
{
    return StoreNegativeOnePair(EXE_ADDRESS(0x007B93F8u), EXE_ADDRESS(0x007B93FCu));
}

/* 0x4F0830 (cdecl, no arguments; ret 0; returns -1 in eax): the entry jumps to the body at 0x4F0840 */
int32_t CC_CDECL S4R_NegativeOnePair_4F0830(void)
{
    return StoreNegativeOnePair(EXE_ADDRESS(0x007C5408u), EXE_ADDRESS(0x007C540Cu));
}

/* 0x581BE0 (cdecl, no arguments; ret 0): the thiscall 0x4E3A20 takes one argument and pops it (ret 4) */
void CC_CDECL S4R_NoCdFndInit_581BE0(void)
{
    using CdCheckFunction = void(CC_THISCALL *)(void *self, const char *name);
    reinterpret_cast<CdCheckFunction>(EXE_ADDRESS(0x004E3A20u))(reinterpret_cast<void *>(EXE_ADDRESS(0x00A325ACu)), reinterpret_cast<const char *>(EXE_ADDRESS(0x006545B0u)));
    S4R_NO_TAIL_JUMP();
}

/* 0x52FB30 (cdecl, no arguments; ret 0): CTextScroller::Init (ret 0x14) on the object at 0xA09518, arguments pushed 7, 0x0E, 7,
 * 3, 7, so the callee sees (7, 3, 7, 0x0E, 7) */
void CC_CDECL S4R_TextScrollerInit_52FB30(void)
{
    reinterpret_cast<game::CTextScroller *>(EXE_ADDRESS(0x00A09518u))->Init(7, 3, 7, 0x0E, 7);
    S4R_NO_TAIL_JUMP();
}
