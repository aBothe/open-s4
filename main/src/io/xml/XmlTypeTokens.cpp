/**
 * @file XmlTypeTokens.cpp
 * @brief The start-up constructors of the five XML type-token objects (see XmlTypeTokens.hpp)
 * @details
 *   Functions 0x58E3B0, 0x58E4D0, 0x58E940, 0x58E5F0 and 0x58E760 of S4_Main.exe. Each builds a temporary string from the C
 *   string at 0x6829C4 (the original runs strlen on it at every call; the file image holds zeros there, so the value is the
 *   game's run-time content), passes it to the constructor of its object, and releases the temporary. The unwind actions
 *   release the temporaries (the basic_string destructors of the MSVCP60 import).
 */

#include "io/xml/XmlTypeTokens.hpp"
#include "io/xml/XmlRunTimeName.hpp"
#include "io/xml/AttDefaultList.hpp"
#include "io/xml/XmlCDataNode.hpp"
#include "io/xml/XmlComment.hpp"
#include "io/xml/XmlElement.hpp"
#include "io/xml/XmlProcessingInstruction.hpp"
#include "UnwindGuard.hpp"

namespace io {
namespace xml {

namespace {

/* the five token objects (the addresses compared in game/TypeTokenCheck) */
constexpr uintptr_t kAttDefaultListTokenAddr = 0x00A32B30u;
constexpr uintptr_t kXmlElementTokenAddr = 0x00A32AC8u;
constexpr uintptr_t kXmlCDataNodeTokenAddr = 0x00A32A98u;
constexpr uintptr_t kXmlCommentTokenAddr = 0x00A32A68u;
constexpr uintptr_t kXmlProcessingInstructionTokenAddr = 0x00A32B08u;

} // namespace

/* 0x58E3B0 (no arguments; plain ret). The original, in order:
 *   source = string(RunTimeName()); AttDefaultList::Construct at 0xA32B30 (owner 0xA32AC8, source); release source. */
void S4R_XmlTypeToken_ConstructAttDefaultList()
{
    msvc6::MsvcString source;
    source.Init(RunTimeName());
    msvc6::UnwindGuard releaseSource([&] { source.ReleaseShared(); });
    auto *owner = reinterpret_cast<game::COwnedObjectList *>(kXmlElementTokenAddr);
    reinterpret_cast<AttDefaultList *>(kAttDefaultListTokenAddr)->Construct(owner, &source);
    releaseSource.Dismiss();
    source.ReleaseShared();
    S4R_NO_TAIL_JUMP();
}

/* 0x58E4D0 (no arguments; plain ret). The original, in order:
 *   source = string(RunTimeName()); XmlElement::Construct at 0xA32AC8 (owner 0xA32AC8, source); release source. */
void S4R_XmlTypeToken_ConstructXmlElement()
{
    msvc6::MsvcString source;
    source.Init(RunTimeName());
    msvc6::UnwindGuard releaseSource([&] { source.ReleaseShared(); });
    auto *owner = reinterpret_cast<game::COwnedObjectList *>(kXmlElementTokenAddr);
    reinterpret_cast<XmlElement *>(kXmlElementTokenAddr)->Construct(owner, &source);
    releaseSource.Dismiss();
    source.ReleaseShared();
    S4R_NO_TAIL_JUMP();
}

/* 0x58E940 (no arguments; plain ret). The original, in order:
 *   source = string(RunTimeName()); XmlCDataNode::ConstructCDataWithDefaultOwner at 0xA32A98 (source); release source. */
void S4R_XmlTypeToken_ConstructXmlCDataNode()
{
    msvc6::MsvcString source;
    source.Init(RunTimeName());
    msvc6::UnwindGuard releaseSource([&] { source.ReleaseShared(); });
    reinterpret_cast<XmlCDataNode *>(kXmlCDataNodeTokenAddr)->ConstructCDataWithDefaultOwner(&source);
    releaseSource.Dismiss();
    source.ReleaseShared();
    S4R_NO_TAIL_JUMP();
}

/* 0x58E5F0 (no arguments; plain ret). The original, in order:
 *   source = string(RunTimeName()); XmlComment::ConstructCommentWithDefaultOwner at 0xA32A68 (source); release source. */
void S4R_XmlTypeToken_ConstructXmlComment()
{
    msvc6::MsvcString source;
    source.Init(RunTimeName());
    msvc6::UnwindGuard releaseSource([&] { source.ReleaseShared(); });
    reinterpret_cast<XmlComment *>(kXmlCommentTokenAddr)->ConstructCommentWithDefaultOwner(&source);
    releaseSource.Dismiss();
    source.ReleaseShared();
    S4R_NO_TAIL_JUMP();
}

/* 0x58E760 (no arguments; plain ret). The original, in order:
 *   value = string(RunTimeName()); name = string(RunTimeName());
 *   XmlProcessingInstruction::ConstructInstructionWithDefaultOwner at 0xA32B08 (name, value); release name, then value. */
void S4R_XmlTypeToken_ConstructXmlProcessingInstruction()
{
    msvc6::MsvcString value;
    value.Init(RunTimeName());
    msvc6::UnwindGuard releaseValue([&] { value.ReleaseShared(); });
    msvc6::MsvcString name;
    name.Init(RunTimeName());
    msvc6::UnwindGuard releaseName([&] { name.ReleaseShared(); });
    reinterpret_cast<XmlProcessingInstruction *>(kXmlProcessingInstructionTokenAddr)
        ->ConstructInstructionWithDefaultOwner(&name, &value);
    releaseName.Dismiss();
    name.ReleaseShared();
    releaseValue.Dismiss();
    value.ReleaseShared();
    S4R_NO_TAIL_JUMP();
}

} // namespace xml
} // namespace io
