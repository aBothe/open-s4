/* config/CConfigVarString.cpp - CConfigVarString, see CConfigVarString.hpp (a guess at the class; vtable 0x604E5C) */
#include "config/CConfigVarString.hpp"

namespace config {

/* 0x599B40: releases the std::string at +8 (the release of 0x594380 / ReleaseShared: the reference count byte before the
 * buffer, or the buffer itself is freed), then the base destructor runs */
CConfigVarString::~CConfigVarString()
{
    m_text.ReleaseShared();
}

}

/* thiscall thunks of the members above */
void CC_THISCALL S4R_CConfigVarString_DestructBody(config::CConfigVarString *self)
{
    self->CConfigVarString::~CConfigVarString();
    S4R_NO_TAIL_JUMP();
}

config::CConfigVarString *CC_THISCALL S4R_CConfigVarString_DeletingDestructor(config::CConfigVarString *self, uint32_t flags)
{
    self->CConfigVarString::~CConfigVarString();
    if (flags & 1)
        operator delete(self);
    S4R_NO_TAIL_JUMP();
    return self;
}
