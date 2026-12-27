/* game/names/NameValuePair.cpp - NameValuePair::CopyInto, the original 0x497240 (thiscall, one argument: the source pair; ret 4;
 * returns self).
 *
 * The listing is VC6's inline copy of basic_string::assign(source, 0, npos) into a string that is empty, followed by the copy
 * of the value. CNameValueMap releases the pair's string before this call, so the fields are cleared first (the old buffer is
 * not freed here). The steps and the imports are kept in the original's order. A buffer of the source is shared when it is
 * whole and its reference count (the byte at ptr[-1]) is below 0xFE; otherwise the text is copied.
 * The self-assignment branch (source == self) follows the listing as well: the cleared length makes it an empty result.
 */
#include "game/names/NameValuePair.hpp"
#include "msvc6.h"
#include "msvc6_crt.h"
#include "msvc6_msvcp.h"
#include "msvc6_string.h"

namespace game::names {

NameValuePair *NameValuePair::CopyInto(const NameValuePair *source)
{
    msvc6::MsvcString *self = &name;
    self->allocator = source->name.allocator;
    self->ptr = nullptr;
    self->len = 0;
    self->res = 0;

    /* the count is the source length, limited by npos (the offset is 0) */
    const unsigned npos = MSVCP60_npos;
    unsigned count = source->name.len;
    if (npos < count)
        count = npos;

    if (this == source) {
        /* the source is this pair, cleared above: the count is 0 */
        if (count > 0)
            msvcp_xran();
        msvcp_string_split(self);
        unsigned remainingAfterCount = self->len - count;
        unsigned copyCount = remainingAfterCount;
        if (npos < copyCount)
            copyCount = npos;
        if (copyCount != 0) {
            char *text = self->ptr;
            crt_memmove(text + count, text + count + copyCount, remainingAfterCount - copyCount);
            unsigned newLength = self->len - copyCount;
            /* the original calls _Eos only when _Grow succeeds */
            if (msvcp_string_grow(self, newLength, false))
                msvcp_string_eos(self, newLength);
        }
        msvcp_string_split(self);
    } else {
        bool shared = false;
        if (count > 0 && count == source->name.len) {
            /* the whole source: share its buffer when the reference count allows it */
            char *sharedText = source->name.ptr;
            if (sharedText == nullptr)
                sharedText = const_cast<char *>(msvcp_string_nullstr);
            uint8_t &referenceCount = reinterpret_cast<uint8_t *>(sharedText)[-1];
            if (referenceCount < 0xFE) {
                msvcp_string_tidy(self, true);
                sharedText = source->name.ptr;
                if (sharedText == nullptr)
                    sharedText = const_cast<char *>(msvcp_string_nullstr);
                self->ptr = sharedText;
                self->len = source->name.len;
                self->res = source->name.res;
                reinterpret_cast<uint8_t *>(sharedText)[-1]++;
                shared = true;
            }
        }
        if (!shared && msvcp_string_grow(self, count, true)) {
            /* copy the characters of the source (or the empty string) */
            const char *from = source->name.ptr;
            if (from == nullptr)
                from = msvcp_string_nullstr;
            __builtin_memcpy(self->ptr, from, count);
            self->len = count;
            self->ptr[count] = 0;
        }
    }

    value = source->value;
    return this;
}

} // namespace game::names

/* the hook thunk: the original's convention (this in ecx, one stack argument, ret 4) */
namespace game::names {

NameValuePair *CC_THISCALL S4R_NameValuePair_CopyInto(NameValuePair *self, const NameValuePair *source)
{
    NameValuePair *result = self->CopyInto(source);
    S4R_NO_TAIL_JUMP();
    return result;
}

} // namespace game::names
