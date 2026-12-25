/**
 * @file AttDefaultValue.cpp
 * @brief AttDefaultValue: the default part of an attribute definition (see AttDefaultValue.hpp)
 * @details
 *   Function 0x58C340 of S4_Main.exe (thiscall, the owner in ecx unused, one argument: the reader; ret 4; bool in al).
 *   The literal at 0x6829C4 is the empty string (length 0), so the built string has length 0.
 */

#include "io/xml/AttDefaultValue.hpp"
#include "io/xml/AttDefaultList.hpp"
#include "game/COwnedObjectList.hpp"
#include "msvc6_string.h"
#include "msvc6_msvcp.h"
#include "UnwindGuard.hpp"

namespace io {
namespace xml {

namespace {

/* the document's default owner list (the global at 0x00A32A60, see XmlNode::DefaultOwnerList) */
constexpr uintptr_t kDefaultOwnerListAddr = 0x00A32A60u;
/* the member of the list that reads the quoted default value (0x58D9F0, thiscall, the reader; ret 4; bool in al) */
constexpr uintptr_t kQuotedValueReaderAddr = 0x0058D9F0u;
/* the literal 0x6829C4 is the empty string: its length is 0 */
constexpr unsigned kEmptyLiteralLength = 0u;
/* the error code raised when #FIXED is not followed by blanks */
constexpr int kFixedWithoutBlanksError = 0x25;

typedef bool(CC_THISCALL *QuotedValueFn)(void *, TextLineReader *);

} // namespace

bool AttDefaultValue::Read(TextLineReader *reader)
{
    if (reader->MatchKeyword("#REQUIRED")) {
        return true;
    }
    if (reader->MatchKeyword("#IMPLIED")) {
        return true;
    }
    if (reader->MatchKeyword("#FIXED")) {
        if (!reader->SkipBlanks()) {
            reader->RaiseError(kFixedWithoutBlanksError);
        }
    }

    /* the string: the allocator byte is the low byte of the reader (not read by anything), the buffer is empty */
    msvc6::MsvcString text;
    text.allocator = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(reader) & 0xFFu);
    text.ptr = nullptr;
    text.len = 0;
    text.res = 0;
    /* releases the buffer when a throw leaves this scope before the explicit release below */
    msvc6::UnwindGuard textGuard([&] { text.ReleaseShared(); });
    if (msvcp_string_grow(&text, kEmptyLiteralLength, true)) {
        msvcp_string_eos(&text, kEmptyLiteralLength);
    }

    /* the list takes its own name from the string; the string is released afterwards */
    uint32_t listStorage[0x2C / sizeof(uint32_t)];
    AttDefaultList *const list = reinterpret_cast<AttDefaultList *>(listStorage);
    game::COwnedObjectList *const owner = *reinterpret_cast<game::COwnedObjectList **>(kDefaultOwnerListAddr);
    list->Construct(owner, &text);
    /* the list's destructor runs on the normal path (after the decision) and when a throw passes */
    msvc6::UnwindGuard listGuard([&] { list->DestroyBody(); });

    text.ReleaseShared();
    textGuard.Dismiss();

    const bool result = reinterpret_cast<QuotedValueFn>(kQuotedValueReaderAddr)(list, reader);
    return result;
}

bool CC_THISCALL S4R_AttDefaultValue_Read(void *unusedOwner, TextLineReader *reader)
{
    (void)unusedOwner;
    const bool result = AttDefaultValue::Read(reader);
    S4R_NO_TAIL_JUMP();
    return result;
}

} // namespace xml
} // namespace io
