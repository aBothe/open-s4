/**
 * @file EntityValue.cpp
 * @brief EntityValue: the quoted value of an entity declaration (see EntityValue.hpp)
 * @details
 *   Function 0x58C7B0 of S4_Main.exe (thiscall, the owner in ecx, one argument: the reader; ret 4; bool in al).
 *   The original keeps the dispatch character in ebp and never updates it: the default branch reads a character only to
 *   test it, and every loop iteration dispatches again on the first character. This port keeps that behavior.
 */

#include "io/xml/EntityValue.hpp"
#include "io/xml/OwnedNodePtr.hpp"
#include "io/xml/ParameterEntityRef.hpp"

namespace io {
namespace xml {

namespace {

/* the document's default owner list (the global at 0x00A32A60, see XmlNode::DefaultOwnerList) */
constexpr uintptr_t kDefaultOwnerListAddr = 0x00A32A60u;
/* 0x58DB90 (cdecl; the reader, the owner list; returns the node or null) */
constexpr uintptr_t kReferenceNodeAddr = 0x0058DB90u;
/* error codes of the branches (raised through RaiseError, which never returns) */
constexpr int kNulError = 1;
constexpr int kControlCharError = 2;
constexpr int kReferenceError = 6;

typedef void *(CC_CDECL *ReferenceNodeFn)(TextLineReader *, void *);

} // namespace

bool EntityValue::Read(void *owner, TextLineReader *reader)
{
    const uint8_t quote = reader->NextChar();
    if (quote != '\'' && quote != '"') {
        reader->StepBack();
        return false;
    }

    const uint8_t first = reader->NextChar();
    if (first == quote) {
        return true;
    }
    /* the dispatch character (movsx of the byte), kept as in the original: it is not updated inside the loop */
    const int dispatch = static_cast<int8_t>(first);
    for (;;) {
        if (dispatch == 0) {
            reader->RaiseError(kNulError);
        } else if (dispatch == '%') {
            reader->StepBack();
            if (!ParameterEntityRef::ReadParameterEntityRef(owner, reader)) {
                reader->RaiseError(kReferenceError);
            }
        } else if (dispatch == '&') {
            reader->StepBack();
            void *const list = *reinterpret_cast<void **>(kDefaultOwnerListAddr);
            OwnedNodePtr node;
            node.Set(reinterpret_cast<ReferenceNodeFn>(kReferenceNodeAddr)(reader, list));
            if (node.node == nullptr) {
                reader->RaiseError(kReferenceError);
            }
            /* the node is deleted at the end of this branch (its owner flag is set by Set) */
        } else {
            /* default: the character is tested; the dispatch character stays the same */
            const uint8_t next = reader->NextChar();
            const int8_t signedNext = static_cast<int8_t>(next);
            if (next == 9 || next == 0xA || next == 0xD || signedNext >= 0x20) {
                continue;
            }
            reader->RaiseError(kControlCharError);
        }
    }
}

bool CC_THISCALL S4R_EntityValue_Read(void *owner, TextLineReader *reader)
{
    const bool result = EntityValue::Read(owner, reader);
    S4R_NO_TAIL_JUMP();
    return result;
}

} // namespace xml
} // namespace io
