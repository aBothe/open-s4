/**
 * @file EntityDeclaration.cpp
 * @brief EntityDeclaration: the definitions of an <!ENTITY> declaration (guess; see EntityDeclaration.hpp)
 * @details
 *   Functions 0x58C670 and 0x58C780 of S4_Main.exe. The keyword and reader helpers are the rebuilt TextLineReader members.
 *   Still original, called by their address: 0x58C7B0 (quoted entity value, thiscall owner + one argument) and 0x58C6B0 (NDATA
 *   declaration, thiscall owner + one argument, ret 4; not rebuilt).
 */

#include "io/xml/EntityDeclaration.hpp"
#include "io/TextLineReader.hpp"
#include "io/xml/EntityValue.hpp"
#include "io/xml/NDataDeclaration.hpp"

namespace io {
namespace xml {

namespace {

/* 0x58C7B0 (thiscall, one argument: the reader; ret 4; bool in al): the rebuilt EntityValue::Read */
bool ReadEntityValue(void *owner, TextLineReader *reader)
{
    return S4R_EntityValue_Read(owner, reader);
}

/* 0x58C6B0 (ret 4; one argument: the reader, the owner in ecx is passed on as the original does): the rebuilt NDataDeclaration::ReadNDataDecl.
 * Its result is not used by ReadEntityDef. */
void ReadNDataDecl(void *owner, TextLineReader *reader)
{
    S4R_NDataDeclaration_ReadNDataDecl(owner, reader);
}

} // namespace

/*
 * Original code (0x58C670, thiscall, one argument: the reader; ret 4):
 *   if ReadEntityValue(reader) return true
 *   if !ReadExternalId(reader) return false       (0x58CA00, the owner is passed and not read)
 *   ReadNDataDecl(owner, reader)                  (0x58C6B0)
 *   return true
 */
bool EntityDeclaration::ReadEntityDef(void *owner, TextLineReader *reader)
{
    if (ReadEntityValue(owner, reader)) {
        return true;
    }
    if (!TextLineReader::ReadExternalId(reader)) {
        return false;
    }
    ReadNDataDecl(owner, reader);
    return true;
}

/*
 * Original code (0x58C780, thiscall, one argument: the reader; ret 4):
 *   if ReadEntityValue(reader) return true
 *   return ReadExternalId(reader)                 (0x58CA00, the owner is passed and not read)
 */
bool EntityDeclaration::ReadParameterEntityDef(void *owner, TextLineReader *reader)
{
    if (ReadEntityValue(owner, reader)) {
        return true;
    }
    return TextLineReader::ReadExternalId(reader);
}

bool CC_THISCALL S4R_EntityDeclaration_ReadEntityDef(void *owner, TextLineReader *reader)
{
    const bool result = EntityDeclaration::ReadEntityDef(owner, reader);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EntityDeclaration_ReadParameterEntityDef(void *owner, TextLineReader *reader)
{
    const bool result = EntityDeclaration::ReadParameterEntityDef(owner, reader);
    S4R_NO_TAIL_JUMP();
    return result;
}

} // namespace xml
} // namespace io
