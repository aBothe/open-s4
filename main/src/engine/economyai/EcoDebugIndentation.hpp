/*
 * EcoDebugIndentation.hpp - a debug output helper of EconomyAI.dll that writes the indentation string to std::cout. A free
 * function: no object is involved. The name is a guess from the string (0x19818020 is two spaces).
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECODEBUGINDENTATION_HPP
#define S4R_ENGINE_ECONOMYAI_ECODEBUGINDENTATION_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine {
namespace economyai {

/* 0x198011F0 (stdcall, one stack argument: levels; ret 4): writes the two-space string levels + 1 times to std::cout
 * (nothing when levels + 1 is not positive). The imports are read at each write, as the original does (0x19816018 is
 * ostream::operator<<(const char *), 0x1981601C the address of cout). */
void CC_STDCALL S4R_PrintEconomyIndentation(int32_t levels);

} /* namespace economyai */
} /* namespace engine */

#endif
