/* io/xml/XmlTypeTokens.hpp - the five start-up constructors of the XML type-token objects (namespace io::xml; the name is a guess).
 *
 * Each function builds one global object at a fixed address, the object that game/TypeTokenCheck compares by address (0xA32B30,
 * 0xA32AC8, 0xA32A68, 0xA32B08, 0xA32A98). Each one is called by a stub that then registers the object's destructor through
 * atexit (0x5B0204). The functions take no arguments and return nothing that the callers read (the stub ignores eax).
 *
 * Ported here (no class owns these functions: each builds an object of another class, so they stay free functions):
 *   0x58E3B0 S4R_XmlTypeToken_ConstructAttDefaultList: AttDefaultList at 0xA32B30 (owner 0xA32AC8, empty name)
 *   0x58E4D0 S4R_XmlTypeToken_ConstructXmlElement: XmlElement at 0xA32AC8 (owner 0xA32AC8, empty name)
 *   0x58E940 S4R_XmlTypeToken_ConstructXmlCDataNode: XmlCDataNode at 0xA32A98 (empty value, default owner)
 *   0x58E5F0 S4R_XmlTypeToken_ConstructXmlComment: XmlComment at 0xA32A68 (empty value, default owner)
 *   0x58E760 S4R_XmlTypeToken_ConstructXmlProcessingInstruction: XmlProcessingInstruction at 0xA32B08 (empty name and value)
 */
#ifndef S4R_IO_XML_XMLTYPETOKENS_HPP
#define S4R_IO_XML_XMLTYPETOKENS_HPP

namespace io {
namespace xml {

/* thunks (no arguments; plain ret; the callers clean nothing) */
void S4R_XmlTypeToken_ConstructAttDefaultList();                  /* 0x58E3B0 */
void S4R_XmlTypeToken_ConstructXmlElement();                      /* 0x58E4D0 */
void S4R_XmlTypeToken_ConstructXmlCDataNode();                    /* 0x58E940 */
void S4R_XmlTypeToken_ConstructXmlComment();                      /* 0x58E5F0 */
void S4R_XmlTypeToken_ConstructXmlProcessingInstruction();        /* 0x58E760 */

} // namespace xml
} // namespace io

#endif
