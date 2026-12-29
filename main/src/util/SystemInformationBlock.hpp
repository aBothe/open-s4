/* util/SystemInformationBlock.hpp - the system information block CheckSystem clears and fills (0x7B8AD8, 0x17 dwords in the
 * original). The accessors with their meanings are in util::SSystemInfo. */
#ifndef S4R_UTIL_SYSTEMINFORMATIONBLOCK_HPP
#define S4R_UTIL_SYSTEMINFORMATIONBLOCK_HPP

#include "msvc6.h"

namespace util {

struct SystemInformationBlock {
    int             osType;
    DWORD           platformId;
    DWORD           major;
    DWORD           minor;
    msvc6::MsvcString csd;
    uint8_t         unknown20[4];
    char            hasMMX;
    uint8_t         unknown25[3];
    DWORD           numberOfProcessors;
    DWORD           cpuSpeed;
    DWORD           totalPhysical;
    DWORD           totalPage;
    DWORD           freePhysical;
    DWORD           freePage;
    uint8_t         unknown40[4];
    msvc6::MsvcString unknownString;
    uint8_t         unknown54[4];
    char            hasWinsock2;
    uint8_t         unknown59[3];
};

static_assert(sizeof(SystemInformationBlock) == 0x5C, "SystemInformationBlock size");
static_assert(offsetof(SystemInformationBlock, csd) == 0x10, "csd");
static_assert(offsetof(SystemInformationBlock, hasMMX) == 0x24, "hasMMX");
static_assert(offsetof(SystemInformationBlock, unknownString) == 0x44, "unknownString");
static_assert(offsetof(SystemInformationBlock, hasWinsock2) == 0x58, "hasWinsock2");

}

#endif
