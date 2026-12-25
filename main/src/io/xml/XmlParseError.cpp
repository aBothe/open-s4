/**
 * @file XmlParseError.cpp
 * @brief XmlParseError: the parse error object of the XML reader (guess; see XmlParseError.hpp)
 * @details
 *   Functions 0x58DFA0 (constructor) and 0x58DFD0 (scalar deleting destructor) of S4_Main.exe.
 *   The base vptr store of the original (0x594060 / 0x4105D0 -> 0x594070, vtable 0x604CDC) is written with StoreVtable;
 *   the constructor stores 0x604CDC first and 0x604CD8 after it, so only the final value is written here.
 */

#include "io/xml/XmlParseError.hpp"
#include "StoreVtable.hpp"

namespace io {
namespace xml {

namespace {

/* the vtable of XmlParseError (stored by the constructor, after the base vtable 0x604CDC) */
constexpr uint32_t kXmlParseErrorVtable = 0x00604CD8u;
/* the base vtable (stored by the base part of the destructor, game::unnamed::CUnnamedVptrB) */
constexpr uint32_t kBaseVtable = 0x00604CDCu;

} // namespace

/* 0x58DFA0 (thiscall, three arguments: code, line, column; ret 0xC; returns this in eax) */
void *XmlParseError::Construct(uint32_t code, uint32_t line, uint32_t column)
{
    this->code = code;
    this->line = line;
    this->column = column;
    this->vptr = kXmlParseErrorVtable;
    return this;
}

/*
 * Original code (0x58AA50, thiscall, one argument: the source; ret 4; eax = this at the ret):
 *   mov eax, ecx
 *   mov ecx, [esp+4]              ; source
 *   mov [eax], 0x604CDC           ; base vptr
 *   mov edx, [ecx+4]  ; mov [eax+4], edx   (code)
 *   mov edx, [ecx+8]  ; mov [eax+8], edx   (line)
 *   mov ecx, [ecx+0xc]; mov [eax+0xc], ecx (column)
 *   mov [eax], 0x604CD8
 *   ret 4
 */
void *XmlParseError::CopyConstruct(const XmlParseError *other)
{
    StoreVtable<kBaseVtable>(this);
    this->code = other->code;
    this->line = other->line;
    this->column = other->column;
    this->vptr = kXmlParseErrorVtable;
    return this;
}

/* 0x58DFD0 (thiscall, one argument: flags; ret 4; returns this in eax) */
void *XmlParseError::ScalarDeletingDtor(uint32_t flags)
{
    StoreVtable<kBaseVtable>(this);
    if (flags & 1u) {
        msvc6::OperatorDelete(this);
    }
    return this;
}

} // namespace xml
} // namespace io

void *CC_THISCALL S4R_XmlParseError_Construct(io::xml::XmlParseError *self, uint32_t code, uint32_t line, uint32_t column)
{
    void *r = self->Construct(code, line, column);
    S4R_NO_TAIL_JUMP();
    return r;
}

void *CC_THISCALL S4R_XmlParseError_CopyConstruct(io::xml::XmlParseError *self, const io::xml::XmlParseError *other)
{
    void *r = self->CopyConstruct(other);
    S4R_NO_TAIL_JUMP();
    return r;
}

void *CC_THISCALL S4R_XmlParseError_ScalarDeletingDtor(io::xml::XmlParseError *self, uint32_t flags)
{
    void *r = self->ScalarDeletingDtor(flags);
    S4R_NO_TAIL_JUMP();
    return r;
}
