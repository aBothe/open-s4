/* GfxImports.cpp - see GfxImports.hpp. */
#include <windows.h>
#include "engine/gfxengine/GfxImports.hpp"
#include "engine/gfxengine/opengl/DirectDrawBackend.hpp"

namespace engine::gfxengine {

namespace {

template <class Function> bool Find(Function &function, const char *library, const char *name)
{
    const HMODULE module = GetModuleHandleA(library);
    function = module ? reinterpret_cast<Function>(GetProcAddress(module, name)) : nullptr;
    return function != nullptr;
}

} /* namespace */

bool GfxImports::Load()
{
    if (!Find(directDrawCreate, "ddraw.dll", "DirectDrawCreate"))
        return false;
    directDrawCreate = opengl::DirectDrawBackend::Create(directDrawCreate);
    return Find(trace, "BB_Support.dll", "?BBSupportTracePrintF@@YAXIPBDZZ")
        && Find(operatorNew, "msvcrt.dll", "??2@YAPAXI@Z")
        && Find(free, "msvcrt.dll", "free")
        && Find(rand, "msvcrt.dll", "rand")
        && Find(srand, "msvcrt.dll", "srand")
        && Find(controlfp, "msvcrt.dll", "_controlfp");
}

} /* namespace engine::gfxengine */
