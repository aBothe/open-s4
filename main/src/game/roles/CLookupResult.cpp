/* game/roles/CLookupResult.cpp - CLookupResult::TakeFrom (0x4580B0). */
#include "msvc6.h"
#include "game/roles/CLookupResult.hpp"

namespace game::roles {

/* 0x4580B0 (thiscall, the source as the stack argument; ret 4) */
void CLookupResult::TakeFrom(CLookupResult *src)
{
    found = src->found;
    src->found = 0;
    object = src->object;
}

}

void CC_THISCALL S4R_CLookupResult_TakeFrom(game::roles::CLookupResult *self, game::roles::CLookupResult *src)
{
    self->TakeFrom(src);
}
