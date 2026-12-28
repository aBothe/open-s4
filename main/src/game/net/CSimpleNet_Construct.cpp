/**
 * @file CSimpleNet_Construct.cpp
 * @brief game::net::CSimpleNet: the constructor body (0x57EA30).
 * @details
 *   The listing (thiscall, no stack argument, plain ret, returns this) runs on the block that CreateEngine allocates. It stores the
 *   vtable, makes the two list sentinels (0xAC and 0x81C bytes, each linked to itself), sets the message to an empty string built
 *   from the literal at 0x6829C4, zeroes the fields listed in CSimpleNet.hpp, and then calls StartWinsock, CollectLocalAddresses
 *   and OpenSockets in turn, each one only while the previous one returned true. Its value is this.
 *
 *   The writes the original makes from uninitialised stack bytes (the unknown0 word of each list and the allocator byte of the
 *   message) are written as zero here. Nothing reads them. Fields the listing does not write (for example +0xB0, +0xC8, +0xE0)
 *   are not written here either.
 *
 *   The unwind actions of the original's SEH frame (FuncInfo 0x61BF18) are kept as guards: the address list (state 0, FreeList),
 *   the resend list (state 1, FreeList), the message (state 2, ReleaseShared) and the temporary string (state 3, destructor).
 */
#include "engine/ExeImage.hpp"
#include "game/net/CSimpleNet.hpp"
#include "UnwindGuard.hpp"
#include "msvc6_msvcp.h"

namespace game::net {

namespace {

/* the vtable stored first by the constructor (a base part; nothing reads the vtable before it is replaced) */
const void *const kBaseVtable = reinterpret_cast<const void *>(EXE_ADDRESS(0x00604518));
/* the class vtable, stored once the sentinels and the message are set */
const void *const kCSimpleNetVtable = reinterpret_cast<const void *>(EXE_ADDRESS(0x006044AC));
/* the text the message starts from: the zero-filled tail of .data, see CSimpleNet.hpp (read at run time, not assumed empty) */
const char *const kLiteralText = reinterpret_cast<const char *>(EXE_ADDRESS(0x006829C4));
/* the sizes of the nodes of the two list sentinels: the address list's node, and the resend list's node (a SendBlock and its links) */
constexpr uint32_t kAddressListSentinelBytes = 0xAC;
constexpr uint32_t kResendListSentinelBytes = 0x81C;

/* operator new of a sentinel node, whose next and previous links point to itself (the empty circular list) */
void *NewSelfLinkedNode(uint32_t bytes)
{
    void *node = msvc6::OperatorNew(bytes);
    *static_cast<void **>(node) = node;
    *reinterpret_cast<void **>(static_cast<uint8_t *>(node) + 4) = node;
    return node;
}

} /* namespace */

/* 0x57EA30 (thiscall, no stack argument; plain ret; returns this): see the file header */
CSimpleNet *CSimpleNet::Construct()
{
    vtable = kBaseVtable;

    addressList.unknown0 = 0;
    addressList.sentinel = NewSelfLinkedNode(kAddressListSentinelBytes);
    addressList.count = 0;
    msvc6::UnwindGuard freeAddressList([this] { FreeList(&addressList); });

    resendList.unknown0 = 0;
    resendList.sentinel = NewSelfLinkedNode(kResendListSentinelBytes);
    resendList.count = 0;
    msvc6::UnwindGuard freeResendList([this] { FreeList(&resendList); });

    message.allocator = 0;
    message.ptr = nullptr;
    message.len = 0;
    message.res = 0;
    msvc6::UnwindGuard releaseMessage([this] { message.ReleaseShared(); });

    vtable = kCSimpleNetVtable;
    sendSequence = 0;
    __builtin_memset(unknown194, 0, sizeof unknown194);
    sentCount18C = 0;
    sentCount190 = 0;
    dword198 = 0;
    receivedLength = 0;
    __builtin_memset(&receivedFrom, 0, sizeof receivedFrom);

    currentKey = 0;
    {
        /* the temporary: _Tidy(false), _Grow(length, true) and a copy of the literal with its terminator when the grow succeeds */
        msvc6::MsvcString literalCopy;
        literalCopy.InitEmpty();
        msvc6::UnwindGuard freeLiteralCopy([&literalCopy] { literalCopy.Free(); });
        const unsigned length = msvc6::StringOps<char>::Length(kLiteralText);
        if (MSVCP60_Grow(&literalCopy, length, true)) {
            __builtin_memcpy(literalCopy.ptr, kLiteralText, length);
            literalCopy.len = length;
            literalCopy.ptr[length] = 0;
        }
        /* message.assign(literalCopy, 0, npos), then the temporary's destructor (inlined in the listing) */
        message.Assign(literalCopy);
        literalCopy.ReleaseShared();
        freeLiteralCopy.Dismiss();
    }

    messageFlag = 0;
    /* the three steps run in turn while each returns true (the low byte is tested, as the listing does) */
    if (static_cast<uint8_t>(StartWinsock()) != 0) {
        if (CollectLocalAddresses())
            OpenSockets();
    }

    freeAddressList.Dismiss();
    freeResendList.Dismiss();
    releaseMessage.Dismiss();
    return this;
}

} /* namespace game::net */

/* 0x57EA30: the thunk; the constructor's result is this, returned in eax */
void *CC_THISCALL S4R_CSimpleNet_Construct(game::net::CSimpleNet *self)
{
    void *const result = self->Construct();
    S4R_NO_TAIL_JUMP();
    return result;
}
