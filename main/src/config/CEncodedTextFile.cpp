/* config/CEncodedTextFile.cpp - CEncodedTextFile (CEncodedTextFile.hpp) */
#include "config/CEncodedTextFile.hpp"
#include "msvc6_runtime.hpp"

void config::CEncodedTextFile::Destruct()
{
    if (text != nullptr)
        msvc6::OperatorDelete(text);
    path.ReleaseShared();
}

void CC_THISCALL S4R_CEncodedTextFile_Destruct(config::CEncodedTextFile *self)
{
    self->Destruct();
    S4R_NO_TAIL_JUMP();
}
