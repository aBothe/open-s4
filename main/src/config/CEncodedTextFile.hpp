/* config/CEncodedTextFile.hpp - the 0x18-byte object that CConfigManager::LoadFileImpl builds from a path (constructor 0x5A2D50,
   rebuilt as Construct; destructor 0x5A2FC0, Destruct): the path and the decoded text of the file. The original class name is
   not known (no vtable); the name is a guess from the constructor. */
#ifndef S4R_CENCODEDTEXTFILE_HPP
#define S4R_CENCODEDTEXTFILE_HPP

#include "msvc6.h"
#include "msvc6_string.h"

namespace config {

struct CEncodedTextFile {
    msvc6::MsvcString path;   /* +0x00 */
    char             *text;   /* +0x10: the file's text, or null */
    int               length; /* +0x14: its length */

    /* 0x5A2D50 (thiscall, one argument: the path; ret 4; returns this): the constructor. Copies the path, opens the file
       (throws the game's exception when it cannot be opened), reads its whole text. The text is not freed when a later step
       throws (the original leaks it). */
    CEncodedTextFile *Construct(const char *pathText);

    /* 0x5A2FC0 (thiscall, no arguments; ret 0): the destructor: frees the text, releases the path */
    void Destruct();
};
static_assert(sizeof(CEncodedTextFile) == 0x18, "CEncodedTextFile is 0x18 bytes");

}

config::CEncodedTextFile *CC_THISCALL S4R_CEncodedTextFile_Construct(config::CEncodedTextFile *self, const char *pathText); /* 0x5A2D50 */
void CC_THISCALL S4R_CEncodedTextFile_Destruct(config::CEncodedTextFile *self); /* 0x5A2FC0 */

#endif
