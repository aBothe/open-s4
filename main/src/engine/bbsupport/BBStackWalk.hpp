/*
 * BBStackWalk.hpp - engine::bbsupport::BBStackWalk (BB_Support.dll, image base 0x18000000): the stack walk object of the stack dump.
 * The constructor 0x18002477 (thiscall, ret 0xC) keeps the process and thread handles, copies the CONTEXT (0x2CC bytes) and fills the
 * STACKFRAME (0xA4 bytes) from it; the original's helper 0x180024AE does the fill and is not hooked (only the constructor calls it).
 * Next (0x180024F1, thiscall, plain ret) runs one StackWalk step into the text buffer at +0x378 through
 * RebuiltBBSupport::WalkFrame and returns that buffer, or null when the step gives no frame.
 * Layout: process +0x00, thread +0x04, context +0x08 (0x2CC bytes), frame +0x2D4 (0xA4 bytes), text buffer +0x378. The caller reserves
 * the object in its own frame (lea ecx,[ebp-0x1248]); the size of the text buffer is the caller's.
 */
#ifndef S4R_ENGINE_BBSUPPORT_BBSTACKWALK_HPP
#define S4R_ENGINE_BBSUPPORT_BBSTACKWALK_HPP

#include <stdint.h>
#include <stddef.h>

namespace engine {
namespace bbsupport {

class BBStackWalk {
public:
    /* ADDRESS of a STACKFRAME: the offset, the segment and the mode (3 is AddrModeFlat) */
    struct Address {
        uint32_t offset;  /* +0x00 */
        uint16_t segment; /* +0x04 */
        uint32_t mode;    /* +0x08 */
    };
    static_assert(sizeof(Address) == 12, "BBStackWalk::Address size");

    /* the CONTEXT fields the walk reads (Ebp +0xB4, Eip +0xB8, SegCs +0xBC, Esp +0xC4); the other bytes are copied, not read */
    struct Context {
        unsigned char head[0xB4];         /* +0x00: flags, debug and segment registers, edi to eax */
        uint32_t ebp;                     /* +0xB4 */
        uint32_t eip;                     /* +0xB8 */
        uint32_t segCs;                   /* +0xBC */
        unsigned char eflags[4];          /* +0xC0 */
        uint32_t esp;                     /* +0xC4 */
        unsigned char tail[0x2CC - 0xC8]; /* +0xC8: SegSs and the extended registers */
    };
    static_assert(sizeof(Context) == 0x2CC, "BBStackWalk::Context size");
    static_assert(offsetof(Context, ebp) == 0xB4, "BBStackWalk::Context::ebp");
    static_assert(offsetof(Context, eip) == 0xB8, "BBStackWalk::Context::eip");
    static_assert(offsetof(Context, segCs) == 0xBC, "BBStackWalk::Context::segCs");
    static_assert(offsetof(Context, esp) == 0xC4, "BBStackWalk::Context::esp");

    /* STACKFRAME: the three addresses the walk sets (the frame is zeroed first); the tail holds FuncTableEntry and Params[4] (+0x34) */
    struct Frame {
        Address addrPc;                  /* +0x00 */
        Address addrReturn;              /* +0x0C: zeroed, StackWalk fills it */
        Address addrFrame;               /* +0x18 */
        Address addrStack;               /* +0x24 */
        unsigned char tail[0xA4 - 0x30]; /* +0x30 */
    };
    static_assert(sizeof(Frame) == 0xA4, "BBStackWalk::Frame size");
    static_assert(offsetof(Frame, addrFrame) == 0x18, "BBStackWalk::Frame::addrFrame");
    static_assert(offsetof(Frame, addrStack) == 0x24, "BBStackWalk::Frame::addrStack");

    /* 0x18002477 (thiscall, ret 0xC; eax = this): stores process and thread, copies the context and fills the frame */
    BBStackWalk *Construct(void *processHandle, void *threadHandle, const Context *source);
    /* 0x180024F1 (thiscall, plain ret): one walk step into the text buffer; returns the buffer when the step gives a frame, else null */
    char *Next();

    /* the text buffer of the object (+0x378) */
    char *Text() { return reinterpret_cast<char *>(this) + kTextOffset; }

    static const uintptr_t kTextOffset = 0x378;

    void *process;   /* +0x00: the process handle (the duplicate made by the symbol handler) */
    void *thread;    /* +0x04: the thread handle */
    Context context; /* +0x08 */
    Frame frame;     /* +0x2D4 */
};

static_assert(offsetof(BBStackWalk, process) == 0x00, "BBStackWalk::process");
static_assert(offsetof(BBStackWalk, thread) == 0x04, "BBStackWalk::thread");
static_assert(offsetof(BBStackWalk, context) == 0x08, "BBStackWalk::context");
static_assert(offsetof(BBStackWalk, frame) == 0x2D4, "BBStackWalk::frame");

} /* namespace bbsupport */
} /* namespace engine */

#endif
