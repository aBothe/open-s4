/* config/CEncodedTextFile.hpp - the 0x18-byte object that CConfigManager::LoadFileImpl builds from a path (constructor 0x5A2D50,
   not rebuilt): the path and the decoded text of the file. The original class name is not known (no vtable); the name is a
   guess from the constructor. */
#ifndef S4R_CENCODEDTEXTFILE_HPP
#define S4R_CENCODEDTEXTFILE_HPP

#include "msvc6.h"
#include "msvc6_string.h"

namespace config {

struct CEncodedTextFile {
    msvc6::MsvcString path;   /* +0x00 */
    char             *text;   /* +0x10: the file's text, or null */
    int               length; /* +0x14: its length */

    /* 0x5A2FC0 (thiscall, no arguments; ret 0): the destructor: frees the text, releases the path */
    void Destruct();
};
static_assert(sizeof(CEncodedTextFile) == 0x18, "CEncodedTextFile is 0x18 bytes");

}

void CC_THISCALL S4R_CEncodedTextFile_Destruct(config::CEncodedTextFile *self); /* 0x5A2FC0 */

#endif
