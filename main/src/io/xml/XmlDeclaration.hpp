/* io/xml/XmlDeclaration.hpp - the XML declaration "<?xml version encoding standalone?>" of a document (guess: the owner
 * object is the document's prolog; its name is a guess from the parser it runs).
 *
 * Layout, from the original 0x58B150 (`this` = the owner, in ecx):
 *   +0x00..+0x2B: not known (the owner's other fields are not used by the functions below)
 *   +0x2C: version, a std::string (MsvcString, 16 bytes) filled by ReadVersionInfo (0x58B1D0)
 *   +0x3C: encoding, a std::string filled by ReadEncodingDecl (0x58B2F0)
 *   +0x4C: standalone, one byte (0 or 1) filled by TextLineReader::ReadStandalone (0x58B400)
 *
 * Functions (all of them in the original's order):
 *   0x58B150 Read (thiscall, one argument; ret 4)                  <- this
 *   0x58B1D0 ReadVersionInfo (stdcall, two arguments; ret 8)       the `ecx` of the original is not used
 *   0x58B240 ReadVersionNumber (stdcall, two arguments; ret 8)     the `ecx` of the original is not used
 *   0x58B2F0 ReadEncodingDecl (stdcall, two arguments; ret 8)      the `ecx` of the original is not used
 *   0x58B360 ReadEncName (stdcall, two arguments; ret 8)           the `ecx` of the original is not used
 */
#ifndef S4R_IO_XML_XMLDECLARATION_HPP
#define S4R_IO_XML_XMLDECLARATION_HPP

#include "msvc6.h"
#include "msvc6_string.h"
#include "io/TextLineReader.hpp"
#include "io/xml/XmlTextWriter.hpp"

namespace io {
namespace xml {

class XmlDeclaration {
public:
    /* 0x5A28D0 (the body of slot 5 of vtable 0x604DF4, the XmlDocument vtable: the entry at 0x604E08 holds it; no object
     * has 0x604E08 as its vptr, so the object is the document, see XmlDocument.hpp; thiscall, one stack argument: the XML
     * text writer; ret 4; returns eax): writes
     * "<?xml version=\"" version "\" encoding=\"" encoding "\"?>", then the writer's line feed (FlushPending), then the child
     * elements of the object (0x5A1A50, the walk of its child vector). No level is entered. Returns the eax of that walk. */
    void **Write(XmlTextWriter *writer);

    /* 0x58B150 (thiscall, one argument: the reader; ret 4): "<?xml", the version (required), the encoding, the standalone
     * declaration, blanks, "?>" (required). Errors 0x11 (version), 0x12 ("?>") through RaiseError. */
    bool Read(TextLineReader *reader);

    /* 0x58B1D0 (stdcall, two arguments: the reader, the output string; ret 8): "version" = quote number quote. */
    static bool ReadVersionInfo(TextLineReader *reader, msvc6::MsvcString *out);

    /* 0x58B240 (stdcall, two arguments: the reader, the output string; ret 8): a run of name characters (letters, digits,
     * '_', '.', ':', '-'); the run is stored in out. False (state kept by one StepBack) when the first character is not one. */
    static bool ReadVersionNumber(TextLineReader *reader, msvc6::MsvcString *out);

    /* 0x58B2F0 (stdcall, two arguments: the reader, the output string; ret 8): "encoding" = quote EncName quote.
     * Errors 0x13 (no quote), 0x14 (no EncName, or a quote mismatch). */
    static bool ReadEncodingDecl(TextLineReader *reader, msvc6::MsvcString *out);

    /* 0x58B360 (stdcall, two arguments: the reader, the output string; ret 8): a letter, then letters, digits, '_', '.', '-'. */
    static bool ReadEncName(TextLineReader *reader, msvc6::MsvcString *out);

    /* +0x00..+0x2B: unknown, not used here */
    uint8_t unknown00[0x2C];
    msvc6::MsvcString version;  /* +0x2C */
    msvc6::MsvcString encoding; /* +0x3C */
    uint8_t standalone;         /* +0x4C: 0 or 1 */
};

static_assert(offsetof(XmlDeclaration, version) == 0x2C, "version");
static_assert(offsetof(XmlDeclaration, encoding) == 0x3C, "encoding");
static_assert(offsetof(XmlDeclaration, standalone) == 0x4C, "standalone");

/* thunks: the original calling conventions */
bool CC_THISCALL S4R_XmlDeclaration_Read(XmlDeclaration *self, TextLineReader *reader);
void **CC_THISCALL S4R_XmlDeclaration_Write(XmlDeclaration *self, XmlTextWriter *writer); /* 0x5A28D0; ret 4; returns eax */
bool CC_STDCALL S4R_XmlDeclaration_ReadVersionInfo(TextLineReader *reader, msvc6::MsvcString *out);
bool CC_STDCALL S4R_XmlDeclaration_ReadVersionNumber(TextLineReader *reader, msvc6::MsvcString *out);
bool CC_STDCALL S4R_XmlDeclaration_ReadEncodingDecl(TextLineReader *reader, msvc6::MsvcString *out);
bool CC_STDCALL S4R_XmlDeclaration_ReadEncName(TextLineReader *reader, msvc6::MsvcString *out);

} // namespace xml
} // namespace io

#endif
