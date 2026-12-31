/* MapGeneratorImports.cpp - generated from the import table of S4Editor.exe: each accessor resolves its export by name (ImportResolution.hpp). */
#include "imports/MapGeneratorImports.hpp"

#include "imports/ImportResolution.hpp"

namespace editor::imports::mapgenerator {

namespace {
constexpr const char kModuleName[] = "MapGenerator.dll";
} // namespace

InterfaceVersionFunction InterfaceVersion()
{
    static uintptr_t address = 0;
    return ResolvedFunction<InterfaceVersionFunction>(address, kModuleName, "?GetRandomMapGeneratorInterfaceVersion@@YGHXZ");
}

InitRandomMapFunction InitRandomMap()
{
    static uintptr_t address = 0;
    return ResolvedFunction<InitRandomMapFunction>(address, kModuleName, "?InitRandomMap@@YGXPAVIMapGeneratorHost@@PAUSRandomMapParams@@@Z");
}

GenerateRandomMapFunction GenerateRandomMap()
{
    static uintptr_t address = 0;
    return ResolvedFunction<GenerateRandomMapFunction>(address, kModuleName, "?GenerateRandomMap@@YG_NPAVIMapGeneratorHost@@@Z");
}

} // namespace editor::imports::mapgenerator
