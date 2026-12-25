/* config/CConfigVarString.hpp - a configuration variable derived from CConfigVar that owns a std::string at +8.
 *
 * GUESS: the name comes from its job. The destructor body 0x599B40 releases a std::string at +8 (the allocator byte at +8, the
 * buffer pointer at +0xC, len at +0x10, res at +0x14; the same release as msvc6::MsvcString::ReleaseShared) and then stores the
 * CConfigVar vtable 0x5C5A40. Its own vtable is 0x604E5C (no RTTI record found in S4_Main.exe). The constructor and the other
 * virtual slots are not rebuilt yet. Rename when the real class is known.
 */
#ifndef S4R_CCONFIGVARSTRING_HPP
#define S4R_CCONFIGVARSTRING_HPP

#include "msvc6.h"
#include "config/CConfigVar.hpp"

namespace config {
class CConfigVarString : public CConfigVar { /* vtable 0x604E5C (no RTTI); the object holds a std::string at +8 */
public:
    /* 0x599B40 (thiscall, no argument, plain ret): the destructor body of this class. Stores this vtable, releases the string
     * at +8, clears its pointer, length and capacity, then stores the CConfigVar vtable (0x5C5A40). */
    void DestructBody();
    /* 0x599B20 (slot 9 of the vtable, thiscall, ret 4): the scalar deleting destructor. Runs DestructBody, then deletes the
     * object when flags bit 0 is set (test byte [esp+8], 1). Returns this. */
    CConfigVarString *DeletingDestructor(uint32_t flags);

    msvc6::MsvcString m_text; /* +8: the std::string, released by the destructor */

    /* 0x5997F0 (virtual slot 2 of 0x604E5C; thiscall, one stack argument: out; ret 4; returns out): out = a copy of the text */
    msvc6::MsvcString *Value(msvc6::MsvcString *out);
    /* 0x5999E0 (virtual slot 5; thiscall, one stack argument: the source; ret 4): the text = *src */
    void SetString(const msvc6::MsvcString *src);
    /* 0x599930 (virtual slot 6; thiscall, one stack argument: the text; ret 4): the text = text (a C string) */
    void SetText(const char *text);
};
}

/* hook thunks of the members above */
void CC_THISCALL S4R_CConfigVarString_DestructBody(config::CConfigVarString *self);
config::CConfigVarString *CC_THISCALL S4R_CConfigVarString_DeletingDestructor(config::CConfigVarString *self, uint32_t flags);
/* hook thunks of Value (0x5997F0), SetString (0x5999E0) and SetText (0x599930) (CConfigVarStringText.cpp) */
msvc6::MsvcString *CC_THISCALL S4R_CConfigVarString_Value(config::CConfigVarString *self, msvc6::MsvcString *out);
void CC_THISCALL S4R_CConfigVarString_SetString(config::CConfigVarString *self, const msvc6::MsvcString *src);
void CC_THISCALL S4R_CConfigVarString_SetText(config::CConfigVarString *self, const char *text);

#endif
