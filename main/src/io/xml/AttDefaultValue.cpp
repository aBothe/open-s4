/**
 * @file AttDefaultValue.cpp
 * @brief AttDefaultValue: the default part of an attribute definition (see AttDefaultValue.hpp)
 * @details
 *   Function 0x58C340 of S4_Main.exe (thiscall, the owner in ecx unused, one argument: the reader; ret 4; bool in al).
 *   The literal at 0x6829C4 is the empty string (length 0), so the built string has length 0.
 */

#include "io/xml/AttDefaultValue.hpp"
#include "game/COwnedObjectList.hpp"
#include "msvc6_string.h"
#include "msvc6_msvcp.h"
#include "UnwindGuard.hpp"

namespace io {
namespace xml {

namespace {

/* the document's default owner list (the global at 0x00A32A60, see XmlNode::DefaultOwnerList) */
constexpr uintptr_t kDefaultOwnerListAddr = 0x00A32A60u;
/* the derived list constructor (thiscall, the owner and the source string; ret 8; it calls 0x58F6E0 and sets vtable 0x604D30) */
constexpr uintptr_t kListConstructorAddr = 0x00590490u;
/* the list's destructor body (0x58F740, thiscall, ret 0); the derived destructor 0x58C4B0 is a jump to it */
constexpr uintptr_t kListDestructorAddr = 0x0058F740u;
/* the member of the list that reads the quoted default value (0x58D9F0, thiscall, the reader; ret 4; bool in al) */
constexpr uintptr_t kQuotedValueReaderAddr = 0x0058D9F0u;
/* the literal 0x6829C4 is the empty string: its length is 0 */
constexpr unsigned kEmptyLiteralLength = 0u;
/* the error code raised when #FIXED is not followed by blanks */
constexpr int kFixedWithoutBlanksError = 0x25;

typedef void(CC_THISCALL *ListConstructFn)(void *, game::COwnedObjectList *, const msvc6::MsvcString *);
typedef void(CC_THISCALL *ListDestructFn)(void *);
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
    game::COwnedObjectList *const list = reinterpret_cast<game::COwnedObjectList *>(listStorage);
    game::COwnedObjectList *const owner = *reinterpret_cast<game::COwnedObjectList **>(kDefaultOwnerListAddr);
    reinterpret_cast<ListConstructFn>(kListConstructorAddr)(list, owner, &text);
    /* the list's destructor runs on the normal path (after the decision) and when a throw passes */
    msvc6::UnwindGuard listGuard([&] { reinterpret_cast<ListDestructFn>(kListDestructorAddr)(list); });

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
