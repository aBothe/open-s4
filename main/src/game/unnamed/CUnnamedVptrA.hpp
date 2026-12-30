/* game/unnamed/CUnnamedVptrA.hpp - a class without a known name (dummy name, see the notes). Its vtable is 0x00604CD4 (no RTTI).
   The destructor at 0x58A890 calls the base-part store below before it frees the object. */
#ifndef S4R_CUNNAMEDVPTRA_HPP
#define S4R_CUNNAMEDVPTRA_HPP

#include "msvc6.h"

namespace game::unnamed {
class CUnnamedVptrA {
public:
    /* our copy of the one-slot vtable: slot 0 is ScalarDeletingDtor */
    static const void *Vtable();

    /* 0x0058A8B0 (thiscall, no arguments; ret 0): stores the vptr 0x00604CD4 at +0x00 and nothing else */
    void SetVtableOnly();

    /* 0x0058A870 (thiscall, no arguments; ret 0; guess: the constructor part): stores the vptr 0x00604CD4 at +0x00 and the fields
       +0x04 = 0, +0x10 = 1, +0x14 = 0, +0x18 = 0; returns this in eax */
    void *Construct();

    /* 0x0058A890 (thiscall, one argument: flags; ret 4; guess: the scalar deleting destructor): SetVtableOnly, then operator
       delete (0x5AFEF6) of the object when bit 0 of flags is set; returns this in eax */
    void *ScalarDeletingDtor(uint32_t flags);

    uint32_t vtable00;  /* +0x00: the vptr (see SetVtableOnly) */
    /* The fields below are a text reader's state (guess from the listing of 0x58AAB0 GetChar, 0x58AB50 match and
       0x58AFD0 SetText): the text range, the read position, and the line and column (1-based, LF resets the column). */
    uint32_t textBegin;             /* +0x04: first byte of the text (SetText, copied with the range by 0x58AA20) */
    uint32_t textCursor;            /* +0x08: next byte to read (SetText starts it at textBegin; GetChar advances it) */
    uint32_t textEnd;               /* +0x0C: one past the last byte (SetText: begin + length; GetChar stops there) */
    uint32_t lineNumber;            /* +0x10: line of the cursor, starts at 1 (GetChar: +1 after LF) */
    uint32_t columnNumber;          /* +0x14: column of the cursor, starts at 1 (GetChar: 0 after LF, else +1) */
    uint32_t previousColumnNumber;  /* +0x18: column before the last GetChar (saved for the match rollback) */
};
static_assert(offsetof(CUnnamedVptrA, textBegin) == 0x04, "CUnnamedVptrA::textBegin");
static_assert(offsetof(CUnnamedVptrA, textCursor) == 0x08, "CUnnamedVptrA::textCursor");
static_assert(offsetof(CUnnamedVptrA, textEnd) == 0x0C, "CUnnamedVptrA::textEnd");
static_assert(offsetof(CUnnamedVptrA, lineNumber) == 0x10, "CUnnamedVptrA::lineNumber");
static_assert(offsetof(CUnnamedVptrA, columnNumber) == 0x14, "CUnnamedVptrA::columnNumber");
static_assert(offsetof(CUnnamedVptrA, previousColumnNumber) == 0x18, "CUnnamedVptrA::previousColumnNumber");
}

/* hook thunk of CUnnamedVptrA::SetVtableOnly (0x0058A8B0) */
void CC_THISCALL S4R_CUnnamedVptrA_SetVtableOnly(game::unnamed::CUnnamedVptrA *self);
void *CC_THISCALL S4R_CUnnamedVptrA_Construct(game::unnamed::CUnnamedVptrA *self);                /* 0x58A870 */
void *CC_THISCALL S4R_CUnnamedVptrA_ScalarDeletingDtor(game::unnamed::CUnnamedVptrA *self, uint32_t flags); /* 0x58A890 */

#endif
