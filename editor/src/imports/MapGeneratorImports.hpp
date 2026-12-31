/* MapGeneratorImports.hpp - the exports of MapGenerator.dll that the editor calls (the DLL's C++ names as the importing exe
 * spells them). Each accessor returns the export's function pointer, resolved by name once (ImportResolution.hpp). The host
 * is an IMapGeneratorHost of the DLL, passed as an opaque pointer. */
#pragma once

#include <stdint.h>

#include "msvc6.h"
#include "views/RandomMapParameters.hpp"

namespace editor::imports::mapgenerator {

using InterfaceVersionFunction = int32_t(CC_STDCALL *)();
using InitRandomMapFunction = void(CC_STDCALL *)(void *host, views::RandomMapParameters *parameters);
using GenerateRandomMapFunction = bool(CC_STDCALL *)(void *host);

InterfaceVersionFunction InterfaceVersion();
InitRandomMapFunction InitRandomMap();
GenerateRandomMapFunction GenerateRandomMap();

} // namespace editor::imports::mapgenerator
