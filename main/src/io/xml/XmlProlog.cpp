/**
 * @file XmlProlog.cpp
 * @brief XmlProlog: the prolog of a document in the XML reader (see XmlProlog.hpp)
 * @details
 *   Function 0x58B120 of S4_Main.exe. Original code (thiscall, the owner in ecx, one argument: the reader; ret 4):
 *     XmlDeclaration::Read(owner, reader)                 (0x58B150; ecx is still the owner)
 *     ReadRepeated(owner, reader)                          (0x58B560)
 *     if DocTypeDeclaration::ReadDocTypeDecl(owner + 0x54, reader)   (0x58B5A0)
 *         ReadRepeated(owner, reader)                      (0x58B560)
 *   The original does not use eax after these calls; BuildFromReader calls it as a plain step.
 */

#include "io/xml/XmlProlog.hpp"
#include "io/xml/DocTypeDeclaration.hpp"
#include "io/xml/XmlDeclaration.hpp"

namespace io {
namespace xml {

namespace {

/* the document-type sub-object of the owner: the original passes owner + 0x54 to 0x58B5A0 (its name is not known) */
constexpr uintptr_t kDocTypeOffset = 0x54u;

} // namespace

void XmlProlog::Read(void *owner, TextLineReader *reader)
{
    /* the XML declaration is read into the owner's first fields (see XmlDeclaration.hpp) */
    reinterpret_cast<XmlDeclaration *>(owner)->Read(reader);

    S4R_TextLineReader_ReadRepeated(owner, reader);

    void *docType = reinterpret_cast<uint8_t *>(owner) + kDocTypeOffset;
    if (DocTypeDeclaration::ReadDocTypeDecl(docType, reader)) {
        S4R_TextLineReader_ReadRepeated(owner, reader);
    }
}

void CC_THISCALL S4R_XmlProlog_Read(void *owner, TextLineReader *reader)
{
    XmlProlog::Read(owner, reader);
    S4R_NO_TAIL_JUMP();
}

} // namespace xml
} // namespace io
