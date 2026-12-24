/*
 * BBStackWalk.cpp - bodies of the rebuilt BBStackWalk members (BB_Support.dll). See BBStackWalk.hpp.
 */
#include "msvc6.h"
#include "engine/bbsupport/BBSupportImports.hpp"
#include "engine/bbsupport/BBStackWalk.hpp"
#include "engine/bbsupport/RebuiltBBSupport.hpp"

namespace engine {
namespace bbsupport {

namespace {

const uint32_t kAddrModeFlat = 3;

/* 0x180024AE (stdcall(dst, context), ret 8), not hooked: zeroes the 0xA4 bytes of the frame, then sets the PC (Eip), the frame
   (Ebp) and the stack (Esp) addresses, each in flat mode (3). The original reads the context through the same offsets. */
void FillFrameFromContext(BBStackWalk::Frame *dst, const BBStackWalk::Context *ctx)
{
    BB_memset(dst, 0, sizeof *dst);
    dst->addrPc.offset = ctx->eip;
    dst->addrPc.mode = kAddrModeFlat;
    dst->addrFrame.offset = ctx->ebp;
    dst->addrFrame.mode = kAddrModeFlat;
    dst->addrStack.offset = ctx->esp;
    dst->addrStack.mode = kAddrModeFlat;
}

} /* namespace */

/* 0x18002477 (thiscall, ret 0xC; eax = this): process = a1 (+0), thread = a2 (+4), the 0x2CC context bytes of a3 are copied to +8
   (rep movsd of 0xB3 dwords), then 0x180024AE (dst = +0x2D4, src = +8) fills the frame; returns this */
BBStackWalk *BBStackWalk::Construct(void *processHandle, void *threadHandle, const Context *source)
{
    process = processHandle;
    thread = threadHandle;
    context = *source;
    FillFrameFromContext(&frame, &context);
    return this;
}

/* 0x180024F1 (thiscall, plain ret): WalkFrame(out = +0x378, process, thread, frame = +0x2D4, context = +8); the buffer when the
   result is greater than 0 (signed jle), else null */
char *BBStackWalk::Next()
{
    char *text = Text();
    if (RebuiltBBSupport::WalkFrame(text, process, thread, &frame, &context) > 0) {
        return text;
    }
    return nullptr;
}

} /* namespace bbsupport */
} /* namespace engine */
