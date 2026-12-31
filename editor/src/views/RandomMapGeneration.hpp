/* RandomMapGeneration.hpp - 0x424490: runs MapGenerator.dll with the parameters of the dialog. A free function. */
#ifndef S4E_VIEWS_RANDOMMAPGENERATION_HPP
#define S4E_VIEWS_RANDOMMAPGENERATION_HPP

#include <stdint.h>

#include "msvc6.h"
#include "views/RandomMapParameters.hpp"

namespace editor {
namespace views {

/* 0x424490 (cdecl, the parameters by value; ret). Returns what eax holds at the end: the result of the message box, 0
 * when the host object cannot be allocated, else what operator delete leaves. A caller reads it. */
uint32_t CC_CDECL S4R_GenerateRandomMap(RandomMapParameters parameters);

} // namespace views
} // namespace editor

#endif
