/* CClipboard.hpp - part of the address map of S4_Main.exe, see s4.h
 *
 * The clipboard text helper of the game (RTTI name .?AVCClipboard@@, vtable 0x5DBF30). Its three virtual functions are the
 * vtable slots of the original, in this order:
 *   slot 0 SetFromString 0x4E2350 (thiscall, one stack argument, ret 4)
 *   slot 1 SetText       0x4E22D0 (thiscall, one stack argument, ret 4)
 *   slot 2 GetText       0x4E2370 (thiscall, two stack arguments, ret 8)
 * The class has no fields: the object is the vptr only (size 4). The object is kept in DLL storage (Instance()) and is
 * constructed by the start-up code (ConstructInstance); the game's pointer 0x653FA8 is read through Instance().
 */
#ifndef S4R_CCLIPBOARD_HPP
#define S4R_CCLIPBOARD_HPP

#include "msvc6.h"
#include "msvc6_string.h"

class CClipboard {
public:
    /* 0x4E2350 (virtual, slot 0; thiscall, one stack argument (const std::string &), ret 4; returns int): an empty string returns
     * the argument's address; otherwise SetText (slot 1) is called with the string's c_str (or the empty string at the null
     * buffer) and its result is returned. */
    virtual int32_t SetFromString(const msvc6::MsvcString *text);

    /* 0x4E22D0 (virtual, slot 1; thiscall, one stack argument (const char *), ret 4; returns int): puts the text (1 to 0x4000
     * characters) on the clipboard as CF_TEXT. Returns 0 when the text is out of range or the clipboard does not open, else the
     * result of CloseClipboard. */
    virtual int32_t SetText(const char *text);

    /* 0x4E2370 (virtual, slot 2; thiscall, two stack arguments (std::string &out, int maxLen), ret 8; returns int): copies the
     * CF_TEXT clipboard data into out, at most maxLen characters (0x4000 when maxLen is below 0 or above 0x4000).
     * Bug of the original kept: the clipboard handle returned by GetClipboardData is used as a char pointer without
     * GlobalLock. */
    virtual int32_t GetText(msvc6::MsvcString *out, int32_t maxLen);

    /* the object the game's pointer 0x653FA8 designates (DLL storage, not an address of the exe) */
    static CClipboard *Instance()
    {
        alignas(8) static uint8_t storage[sizeof(CClipboard)]{};
        return reinterpret_cast<CClipboard *>(storage);
    }

    /* 0x4E2590 (cdecl, no arguments; ret 0): constructs the object at Instance() (the start-up code runs it once) */
    static void ConstructInstance();
};

int32_t CC_THISCALL S4R_CClipboard_SetFromString(CClipboard *self, const msvc6::MsvcString *text); /* 0x4E2350 */
int32_t CC_THISCALL S4R_CClipboard_SetText(CClipboard *self, const char *text); /* 0x4E22D0 */
int32_t CC_THISCALL S4R_CClipboard_GetText(CClipboard *self, msvc6::MsvcString *out, int32_t maxLen); /* 0x4E2370 */
void CC_CDECL S4R_CClipboard_ConstructInstance(); /* 0x4E2590 */

static_assert(sizeof(CClipboard) == 4, "CClipboard is the vptr only");

#endif
