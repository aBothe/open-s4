/**
 * @file ContentText.cpp
 * @brief ContentText: the character loop of the element content (see ContentText.hpp)
 * @details
 *   Function 0x58D470 of S4_Main.exe (thiscall, the node in ecx, one argument: the reader; ret 4). The jump table of the
 *   original dispatches on the character: 0 (error 1), '&' (0x26), '<' (0x3C), ']' (0x5D) and every other character (default).
 *   The mark is a copy of the reader (reader, pos, line, column) taken on entry and again after a '&' or '<' step.
 */

#include "io/xml/ContentText.hpp"

namespace io {
namespace xml {

namespace {

/* 0x58FBA0 (thiscall, the node; the mark pointer and a zero; ret 8) */
typedef void(CC_THISCALL *ReferenceMarkFn)(void *, uint32_t *, uint32_t);
/* 0x58D710 (thiscall, the node; the reader; ret 4) */
typedef void(CC_THISCALL *ReferenceFn)(void *, TextLineReader *);
/* 0x58D780 (thiscall, the node; the reader; ret 4; bool in al) */
typedef bool(CC_THISCALL *MarkupFn)(void *, TextLineReader *);

/* error codes of the branches (raised through RaiseError, which never returns) */
constexpr int kNulError = 1;
constexpr int kControlCharError = 2;
constexpr int kCdataEndError = 0x0F;

constexpr uintptr_t kReferenceMarkAddr = 0x0058FBA0u;
constexpr uintptr_t kReferenceAddr = 0x0058D710u;
constexpr uintptr_t kMarkupAddr = 0x0058D780u;

/* the keyword after the first ']' of "]]>" */
const char kCdataEnd[] = "]>";

/* a copy of the reader's state: the reader, its position, line and column */
void TakeMark(uint32_t *mark, TextLineReader *reader)
{
    mark[0] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(reader));
    mark[1] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(reader->pos));
    mark[2] = reader->line;
    mark[3] = reader->column;
}

} // namespace

void ContentText::ReadContentText(void *node, TextLineReader *reader)
{
    uint32_t mark[4];
    TakeMark(mark, reader);
    for (;;) {
        const uint8_t c = reader->NextChar();
        const int8_t signedC = static_cast<int8_t>(c);
        if (c == 0) {
            reader->RaiseError(kNulError);
        } else if (c == '&') {
            reader->StepBack();
            reinterpret_cast<ReferenceMarkFn>(kReferenceMarkAddr)(node, mark, 0u);
            reinterpret_cast<ReferenceFn>(kReferenceAddr)(node, reader);
            TakeMark(mark, reader);
        } else if (c == '<') {
            reader->StepBack();
            reinterpret_cast<ReferenceMarkFn>(kReferenceMarkAddr)(node, mark, 0u);
            if (reinterpret_cast<MarkupFn>(kMarkupAddr)(node, reader)) {
                return;
            }
            TakeMark(mark, reader);
        } else if (c == ']') {
            if (reader->MatchKeyword(kCdataEnd)) {
                reader->RaiseError(kCdataEndError);
            }
        } else if (c == 9 || c == 0xA || c == 0xD || signedC >= 0x20) {
            /* a blank or a printable character: the loop goes on */
        } else {
            reader->RaiseError(kControlCharError);
        }
    }
}

void CC_THISCALL S4R_ContentText_ReadContentText(void *node, TextLineReader *reader)
{
    ContentText::ReadContentText(node, reader);
    S4R_NO_TAIL_JUMP();
}

} // namespace xml
} // namespace io
