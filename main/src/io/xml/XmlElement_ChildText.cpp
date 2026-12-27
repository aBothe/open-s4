/**
 * @file XmlElement_ChildText.cpp
 * @brief GatherChildText* bodies (0x5904F0, 0x593E00, 0x591730; see XmlElement.hpp for the owner of each)
 * @details
 *   The three functions share one body (a thiscall with one stack argument, the result by pointer, ret 4; returns the result).
 *   They are slot 2 of AttDefaultList (0x5904F0), XmlDocument (0x593E00) and XmlElement (0x591730), not three XmlElement slots:
 *     result.InitEmpty();
 *     for (slot in begin..end):                               (the children, COwnedObjectList +0x1C .. +0x20)
 *         scratch.InitEmpty();
 *         piece = child->vtable[2](scratch)                    (virtual slot 2 of the child; returns the text)
 *         result += piece                                     (_Grow to the new length, copy the piece's characters)
 *         scratch.ReleaseShared();
 *     trim(result)                                            (0x5904F0: TrimRight only; 0x593E00: both ends;
 *                                                              0x591730: both ends when this->flag3C == 0)
 *     out.InitEmpty(); out.Assign(result)                     (assign(out, result, 0, npos))
 *     result.Free();
 *     return out
 *   The original writes the scratch and the result as the same MSVC6 string temporaries. The copy of the piece is the
 *   original's loop of memmove; here it is a loop of byte copies.
 *   Not reproduced: the length_error check of append (0x5AFEF6 is the operator delete the original calls for the release).
 *   Such a check cannot fire here: the total length is a few characters per child.
 */

#include "io/xml/XmlElement.hpp"
#include "io/xml/XmlWhitespace.hpp"
#include "msvc6_msvcp.h"

namespace io {
namespace xml {

namespace {
/* the virtual slot of a child that returns its text (thiscall, one stack argument: the scratch string; ret 4; returns the text) */
constexpr uint32_t kChildTextSlot = 2u;
using ChildTextFn = msvc6::MsvcString *(CC_THISCALL *)(void *child, msvc6::MsvcString *scratch);

/* result += piece: the original's append of min(npos, piece.len) characters */
void AppendPiece(msvc6::MsvcString *result, const msvc6::MsvcString *piece)
{
    const unsigned count = piece->len;
    if (count == 0) {
        return;
    }
    const unsigned oldLength = result->len;
    const unsigned newLength = oldLength + count;
    msvcp_string_grow(result, newLength, false);
    char *destination = result->ptr + oldLength;
    const char *source = piece->CStr();
    for (unsigned index = 0; index < count; ++index) {
        destination[index] = source[index];
    }
    result->len = newLength;
    result->ptr[newLength] = '\0';
}

/* the concatenation of the children's text into result (the loop of the three functions) */
void ConcatenateChildText(XmlElement *self, msvc6::MsvcString *result)
{
    for (void **child = self->begin; child < self->end; ++child) {
        void *const element = *child;
        msvc6::MsvcString scratch;
        scratch.InitEmpty();
        msvc6::MsvcString *const piece =
            reinterpret_cast<ChildTextFn>(VFUNC(element, kChildTextSlot))(element, &scratch);
        AppendPiece(result, piece);
        scratch.ReleaseShared();
    }
}

/* out = result (assign(out, result, 0, npos)); the caller frees result */
msvc6::MsvcString *AssignResult(msvc6::MsvcString *out, const msvc6::MsvcString *result)
{
    out->InitEmpty();
    out->Assign(*result);
    return out;
}
} // namespace

/* 0x5904F0 (thiscall, one stack argument: the result; ret 4; returns the result): the trailing whitespace only */
msvc6::MsvcString *XmlElement::GatherChildTextTrimRight(msvc6::MsvcString *result)
{
    msvc6::MsvcString text;
    text.InitEmpty();
    ConcatenateChildText(this, &text);
    TrimXmlTrailingWhitespace(&text);
    AssignResult(result, &text);
    text.Free();
    return result;
}

/* 0x593E00 (thiscall, one stack argument: the result; ret 4; returns the result): both ends */
msvc6::MsvcString *XmlElement::GatherChildTextTrimmed(msvc6::MsvcString *result)
{
    msvc6::MsvcString text;
    text.InitEmpty();
    ConcatenateChildText(this, &text);
    TrimXmlWhitespace(&text);
    AssignResult(result, &text);
    text.Free();
    return result;
}

/* 0x591730 (thiscall, one stack argument: the result; ret 4; returns the result): both ends unless flag3C is set */
msvc6::MsvcString *XmlElement::GatherChildTextTrimmedUnlessFlag(msvc6::MsvcString *result)
{
    msvc6::MsvcString text;
    text.InitEmpty();
    ConcatenateChildText(this, &text);
    if (flag3C == 0) {
        TrimXmlWhitespace(&text);
    }
    AssignResult(result, &text);
    text.Free();
    return result;
}

} // namespace xml
} // namespace io

namespace io::xml {

msvc6::MsvcString *CC_THISCALL S4R_XmlElement_GatherChildTextTrimRight(io::xml::XmlElement *self, msvc6::MsvcString *result)
{
    msvc6::MsvcString *const out = self->GatherChildTextTrimRight(result);
    S4R_NO_TAIL_JUMP();
    return out;
}

msvc6::MsvcString *CC_THISCALL S4R_XmlElement_GatherChildTextTrimmed(io::xml::XmlElement *self, msvc6::MsvcString *result)
{
    msvc6::MsvcString *const out = self->GatherChildTextTrimmed(result);
    S4R_NO_TAIL_JUMP();
    return out;
}

msvc6::MsvcString *CC_THISCALL S4R_XmlElement_GatherChildTextTrimmedUnlessFlag(io::xml::XmlElement *self,
                                                                               msvc6::MsvcString *result)
{
    msvc6::MsvcString *const out = self->GatherChildTextTrimmedUnlessFlag(result);
    S4R_NO_TAIL_JUMP();
    return out;
}

} // namespace io::xml
