/* files/PackedDecoderMembers.cpp: the thiscall entry points of io::PackedDecoder (see PackedDecoderMembers.hpp) */
#include "files/PackedDecoderMembers.hpp"

namespace editor {

/* 0x4325A0 = S4_Main.exe 0x5A0C10 */
io::PackedDecoder *CC_THISCALL PackedDecoderConstruct(io::PackedDecoder *self)
{
    self->Construct();
    return self;
}

/* 0x432610 = S4_Main.exe 0x5A0C80 */
void CC_THISCALL PackedDecoderDestruct(io::PackedDecoder *self)
{
    self->Destruct();
}

} // namespace editor
