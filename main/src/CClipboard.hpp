/* CClipboard.hpp - part of the address map of S4_Main.exe, see s4.h
 *
 * The clipboard text helper of the game (RTTI name .?AVCClipboard@@, vtable 0x5DBF30). Its three virtual functions do not
 * touch the object: they only call each other through the vtable of the object they are given (slot 0 calls slot 1).
 *   slot 0 SetFromString 0x4E2350 (thiscall, one stack argument, ret 4)
 *   slot 1 SetText       0x4E22D0 (thiscall, one stack argument, ret 4)
 *   slot 2 GetText       0x4E2370 (thiscall, two stack arguments, ret 8)
 * The class has no fields here: the object's own layout is the game's.
 */
#ifndef S4R_CCLIPBOARD_HPP
#define S4R_CCLIPBOARD_HPP

#include "msvc6.h"
#include "msvc6_string.h"
#include "WrapperTrace.hpp"

class CClipboard {
public:
    /* 0x4E2350 (vtable slot 0 of 0x5DBF30; thiscall, one stack argument (const std::string &), ret 4; returns int): an empty
     * string returns the argument's address; otherwise the object's slot 1 (SetText) is called with the string's c_str (or the
     * empty string at the null buffer) and its result is returned. */
    __attribute__((noinline)) int32_t SetFromString(const msvc6::MsvcString *text);

    /* 0x4E22D0 (vtable slot 1 of 0x5DBF30; thiscall, one stack argument (const char *), ret 4; returns int): puts the text
     * (1 to 0x4000 characters) on the clipboard as CF_TEXT. Returns 0 when the text is out of range or the clipboard does not
     * open, else the result of CloseClipboard. */
    __attribute__((noinline)) int32_t SetText(const char *text);

    /* 0x4E2370 (vtable slot 2 of 0x5DBF30; thiscall, two stack arguments (std::string &out, int maxLen), ret 8; returns int):
     * copies the CF_TEXT clipboard data into out, at most maxLen characters (0x4000 when maxLen is below 0 or above 0x4000).
     * Bug of the original kept: the clipboard handle returned by GetClipboardData is used as a char pointer without
     * GlobalLock. */
    __attribute__((noinline)) int32_t GetText(msvc6::MsvcString *out, int32_t maxLen);

    static inline const uint32_t kVtable = 0x005DBF30u;   /* CClipboard's vtable, stored at +0x00 */
    static void *Instance() { static const void *vtablePointer = nullptr; return &vtablePointer; } /* 0x007B8A18: the global object the store at 0x4E2590 writes (its owner is a guess: the only user of the vtable) */

    /* 0x4E2590 (cdecl, no arguments; ret 0): stores the vptr at the global object, and nothing else */
    static void SetVtableOnly();

    /* The three slots as calls, one wrapper each (WrapperTrace.hpp): the vtable slot of the same number is called when
     * S4R_WRAPPER_VIRTUAL is set for the wrapper; otherwise the member above is called. The callers read no result. */
    /* vtable slot 0 (SetFromString; thiscall, one stack argument; no result is read) */
    void CallSetFromString(const msvc6::MsvcString *text)
    {
        S4R_COUNT_WRAPPER(CClipboard_SetFromString);
        if (S4R_WRAPPER_VIRTUAL(CClipboard_SetFromString)) {
            reinterpret_cast<void (CC_THISCALL *)(void *, const msvc6::MsvcString *)>(VFUNC(this, 0))(this, text);
            return;
        }
        SetFromString(text);
    }
    /* vtable slot 1 (SetText; thiscall, one stack argument; no result is read) */
    void CallSetText(const char *text)
    {
        S4R_COUNT_WRAPPER(CClipboard_SetText);
        if (S4R_WRAPPER_VIRTUAL(CClipboard_SetText)) {
            reinterpret_cast<void (CC_THISCALL *)(void *, const char *)>(VFUNC(this, 1))(this, text);
            return;
        }
        SetText(text);
    }
    /* vtable slot 2 (GetText; thiscall, two stack arguments; no result is read) */
    void CallGetText(msvc6::MsvcString *out, int32_t maxLen)
    {
        S4R_COUNT_WRAPPER(CClipboard_GetText);
        if (S4R_WRAPPER_VIRTUAL(CClipboard_GetText)) {
            reinterpret_cast<void (CC_THISCALL *)(void *, msvc6::MsvcString *, int32_t)>(VFUNC(this, 2))(this, out, maxLen);
            return;
        }
        GetText(out, maxLen);
    }
};

int32_t CC_THISCALL S4R_CClipboard_SetFromString(CClipboard *self, const msvc6::MsvcString *text); /* 0x4E2350 */
int32_t CC_THISCALL S4R_CClipboard_SetText(CClipboard *self, const char *text); /* 0x4E22D0 */
int32_t CC_THISCALL S4R_CClipboard_GetText(CClipboard *self, msvc6::MsvcString *out, int32_t maxLen); /* 0x4E2370 */
void CC_CDECL S4R_CClipboard_SetVtableOnly(); /* 0x4E2590 */

#endif
