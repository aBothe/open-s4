/* GfxImports.cpp - see GfxImports.hpp. */
#include <float.h>
#include <stdlib.h>
#include <windows.h>

#include "msvc6.h"
#include "engine/gfxengine/GfxImports.hpp"
#include "BBSupportImports.h"
#include "engine/gfxengine/opengl/DirectDrawBackend.hpp"

namespace engine::gfxengine {

bool GfxImports::Load()
{
    directDrawCreate = &opengl::DirectDrawBackend::Create;
    /* BB_Support.dll's BBSupportTracePrintF: the lines go to S4Rebuild.log */
    trace = &BBSupportTracePrintF;
    operatorNew = &msvc6::OperatorNew;
    free = &msvc6::OperatorDelete;
    rand = reinterpret_cast<decltype(rand)>(&::rand);
    srand = reinterpret_cast<decltype(srand)>(&::srand);
    controlfp = &::_controlfp;
    return true;
}

} /* namespace engine::gfxengine */
