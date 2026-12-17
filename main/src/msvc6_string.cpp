/* msvc6_string.cpp - hook thunk for BasicString<char>::ReleaseShared (the inlined std::string release at 0x4961E0 and 0x496040) */
#include "msvc6_string.h"

/* thiscall thunk: the string at self, no argument, plain ret in the original */
void CC_THISCALL S4R_MsvcString_ReleaseShared(msvc6::MsvcString *self)
{
    self->ReleaseShared();
    S4R_NO_TAIL_JUMP();
}
