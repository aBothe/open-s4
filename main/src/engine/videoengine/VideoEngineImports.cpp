/* VideoEngineImports.cpp - looks up the functions of binkw32.dll */
#include <windows.h>

#include "engine/videoengine/VideoEngineImports.hpp"
#include "util/Log.hpp"

namespace engine {
namespace videoengine {

void *VideoEngineImports::Address(const char *name)
{
    static HMODULE bink;
    if (bink == nullptr)
        bink = LoadLibraryA("binkw32.dll");
    void *address = reinterpret_cast<void *>(GetProcAddress(bink, name));
    if (address == nullptr)
        S4R_Log("videos: a function of binkw32.dll is missing");
    return address;
}

} /* namespace videoengine */
} /* namespace engine */
