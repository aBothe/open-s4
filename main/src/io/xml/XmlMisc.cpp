/**
 * @file XmlMisc.cpp
 * @brief XmlMisc: the Misc production of the XML reader (see XmlMisc.hpp)
 * @details
 *   Function 0x58B490 of S4_Main.exe. Original code (thiscall, the owner in ecx, one argument: the reader; ret 4):
 *     node1 = ReadComment(reader, owner)           (0x58CAF0, cdecl)
 *     if node1 != 0: node1 is handed to the owner list (0x58F8A0), return true
 *     node2 = ReadProcessingInstruction(reader, owner)   (0x58CCA0, cdecl)
 *     if node2 != 0: node2 is handed to the owner list, return true
 *     return SkipBlanks(reader)                    (0x58AD90)
 *   node1 and node2 are owned until they are handed over; the destructors of the original delete an owned node on unwinding.
 */

#include "io/xml/XmlMisc.hpp"
#include "io/xml/OwnedNodePtr.hpp"

namespace io {
namespace xml {

namespace {

/* 0x58CAF0 (comment) and 0x58CCA0 (processing instruction): cdecl, two arguments (the reader, the owner); the node is in eax */
using ReadNodeFn = void *(CC_CDECL *)(TextLineReader *, void *);
/* 0x58F8A0 (the owner list's push): thiscall (the owner in ecx), one stack argument (the node); ret 4 */
using PushNodeFn = void(CC_THISCALL *)(void *, void *);

void *CallReadComment(TextLineReader *reader, void *owner)
{
    return reinterpret_cast<ReadNodeFn>(0x0058CAF0u)(reader, owner);
}

void *CallReadProcessingInstruction(TextLineReader *reader, void *owner)
{
    return reinterpret_cast<ReadNodeFn>(0x0058CCA0u)(reader, owner);
}

void CallPushNode(void *owner, void *node)
{
    reinterpret_cast<PushNodeFn>(0x0058F8A0u)(owner, node);
}

} // namespace

bool XmlMisc::ReadMisc(void *owner, TextLineReader *reader)
{
    OwnedNodePtr comment;
    comment.Set(CallReadComment(reader, owner));
    if (comment.node != nullptr) {
        comment.Release();
        CallPushNode(owner, comment.node);
        return true;
    }

    OwnedNodePtr processingInstruction;
    processingInstruction.Set(CallReadProcessingInstruction(reader, owner));
    if (processingInstruction.node != nullptr) {
        processingInstruction.Release();
        CallPushNode(owner, processingInstruction.node);
        return true;
    }

    return reader->SkipBlanks();
}

uint32_t CC_THISCALL S4R_XmlMisc_ReadMisc(void *owner, TextLineReader *reader)
{
    const bool result = XmlMisc::ReadMisc(owner, reader);
    S4R_NO_TAIL_JUMP();
    return result ? 1u : 0u;
}

} // namespace xml
} // namespace io
