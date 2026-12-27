/**
 * @file XmlTextNode_Write.cpp
 * @brief io::xml::XmlTextNode::Write (0x5A17A0): the text node's writer (vtable 0x604D00, slot 5 at 0x604D14)
 */

#include "io/xml/XmlTextNode.hpp"
#include "UnwindGuard.hpp"

namespace io {
namespace xml {

namespace {
/* 0x5918E0 (cdecl, one argument: the temporary copy of the value; ret 0). It calls 0x58EAA0 and 0x58ED20 on the string; what
 * the step does is not decided yet, so it stays an original call by its address. */
using TextPrepareFn = void(CC_CDECL *)(msvc6::MsvcString *);
constexpr uintptr_t kTextPrepareAddr = 0x005918E0u;
/* the character searched for, and the entity that the original writes in its place */
constexpr char kQuote[] = "\"";
constexpr char kQuoteEntity[] = "&quote;";
} // namespace

/* 0x5A17A0 (thiscall, one stack argument: the XML text writer; ret 4). The original, in order:
 *   temp = empty; when the writer is not suspended (suspended bit 0 clear): temp = value, 0x5918E0(temp), and the source is temp
 *   when the writer is still not suspended, else the value. A suspended writer uses the value itself.
 *   Each quote character of the source is written as "&quote;": the text before it is appended to the output, then the entity.
 *   After the last quote, the rest of the source is appended, unless the source is a single space and the writer is not
 *   suspended. The temporary is released last. The pieces are freed on a throw (the unwind actions 0x5C0690, 0x5C0699, 0x5C06A2).
 * Writer's flag at +0x11 is cleared before every append, as the other writers do. */
void XmlTextNode::Write(XmlTextWriter *writer)
{
    msvc6::MsvcString temporary;
    temporary.InitEmpty();
    msvc6::UnwindGuard freeTemporary([&] { temporary.Free(); });

    const msvc6::MsvcString *source = &value;
    if ((writer->suspended & 1) == 0) {
        temporary.Assign(value);
        reinterpret_cast<TextPrepareFn>(kTextPrepareAddr)(&temporary);
        if ((writer->suspended & 1) == 0)
            source = &temporary;
    }

    unsigned start = 0;
    unsigned quotePosition = msvcp_string_find(source, kQuote, start, 1);
    while (quotePosition != MSVCP60_npos) {
        msvc6::MsvcString piece;
        msvcp_string_substr(source, &piece, start, quotePosition - start);
        msvc6::UnwindGuard freePiece([&] { piece.Free(); });
        writer->flag11 = 0;
        msvcp_string_append_substr(writer->output, &piece, 0, MSVCP60_npos);
        freePiece.Dismiss();
        piece.Free();

        writer->flag11 = 0;
        msvcp_string_append(writer->output, kQuoteEntity, sizeof(kQuoteEntity) - 1);
        start = quotePosition + 1;
        quotePosition = msvcp_string_find(source, kQuote, start, 1);
    }

    // The original compares the source with the single space " " (operator!=); equal means the rest is skipped.
    const bool isSingleSpace = source->len == 1 && source->CStr()[0] == ' ';
    if ((writer->suspended & 1) != 0 || !isSingleSpace) {
        msvc6::MsvcString rest;
        msvcp_string_substr(source, &rest, start, MSVCP60_npos);
        msvc6::UnwindGuard freeRest([&] { rest.Free(); });
        writer->flag11 = 0;
        if (rest.len != 0)
            msvcp_string_append(writer->output, rest.CStr(), rest.len);
        freeRest.Dismiss();
        rest.ReleaseShared();
    }

    temporary.ReleaseShared();
    freeTemporary.Dismiss();
}

} // namespace xml
} // namespace io

namespace io::xml {

void CC_THISCALL S4R_XmlTextNode_Write(io::xml::XmlTextNode *self, io::xml::XmlTextWriter *writer)
{
    self->Write(writer);
    S4R_NO_TAIL_JUMP();
}

} // namespace io::xml
