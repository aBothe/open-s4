/* util/PointAcceptedForKind.hpp - the point test of the object pool at 0x731EF8 (0x46C1F0; the name is a guess from its uses:
   CWorkshopBuildingRole::CheckPoolPosition and the moving entity's slot 0x40 test). It ignores the ecx of its caller. */
#ifndef S4R_UTIL_POINTACCEPTEDFORKIND_HPP
#define S4R_UTIL_POINTACCEPTEDFORKIND_HPP

#include "msvc6.h"

namespace util {

/* 0x46C1F0 (stdcall, three stack arguments: x, y, index; ret 0xC; the answer is al). x and y must be below the map width
   (the dword at 0x6829A8); index 0 gives 0; index 1 to 3 calls 0x526D40 with the packed point (y << 16) + x; index 4 and 5
   test the word of the cell in the table at 0x9A4128 (a word of 0x8000 or more counts as 0), its 20-byte record at 0x9040FC
   and the cell words of the map at 0x681E08 with its six layer offsets; any other index gives 0. */
uint8_t CC_STDCALL PointAcceptedForKind(uint32_t x, uint32_t y, uint32_t index);

} /* namespace util */

/* the hook entry of util::PointAcceptedForKind (0x46C1F0, stdcall, three stack arguments; ret 0xC; the low byte is the answer) */
uint32_t CC_STDCALL S4R_PointAcceptedForKind46C1F0(uint32_t x, uint32_t y, uint32_t index); /* 0x46C1F0 */

#endif
