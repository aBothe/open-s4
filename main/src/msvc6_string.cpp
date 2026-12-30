/* msvc6_string.cpp - the members of msvc6::BasicString<C> as MSVCP60.DLL implements them, and the hook thunk for
 * BasicString<char>::ReleaseShared (the inlined std::string release at 0x4961E0 and 0x496040). The addresses are those in
 * MSVCP60.DLL, std::string first, std::wstring second. */
#include "msvc6_string.h"
#include "msvc6/LengthError.hpp"
#include "msvc6/OutOfRangeError.hpp"

namespace msvc6 {

namespace {

/* char_traits::compare: -1, 0 or 1, the elements compared unsigned (memcmp of MSVCRT, 0x780C34D9 for wchar_t) */
template <class C> int CompareElements(const C *left, const C *right, unsigned count)
{
    for (unsigned i = 0; i < count; ++i) {
        const unsigned a = sizeof(C) == 1 ? static_cast<uint8_t>(left[i]) : static_cast<uint16_t>(left[i]);
        const unsigned b = sizeof(C) == 1 ? static_cast<uint8_t>(right[i]) : static_cast<uint16_t>(right[i]);
        if (a != b)
            return a < b ? -1 : 1;
    }
    return 0;
}

/* the block of _Copy: one element for the reference count, the capacity and the terminator */
template <class C> C *AllocateBlock(unsigned capacity)
{
    unsigned elements = capacity + 2;
    if (static_cast<int>(elements) < 0)
        elements = 0;
    return static_cast<C *>(OperatorNew(elements * sizeof(C)));
}

} /* namespace */

template <class C> const C *BasicString<C>::Nullstr()
{
    static const C empty[1] = {0};
    return empty;
}

template <> unsigned BasicString<char>::Length(const char *text) { return static_cast<unsigned>(strlen(text)); }
template <> unsigned BasicString<wchar_t>::Length(const wchar_t *text) { return static_cast<unsigned>(crt_wcslen(text)); }

/* 0x780C1A60 / 0x780C2532 */
template <class C> void BasicString<C>::Tidy(bool built)
{
    if (built && ptr != nullptr) {
        uint8_t &count = ReferenceCount();
        if (count == 0 || count == kFrozen)
            OperatorDelete(ptr - 1);
        else
            --count;
    }
    ptr = nullptr;
    len = 0;
    res = 0;
}

/* 0x780C1AD3 / 0x780C25AC */
template <class C> bool BasicString<C>::Grow(unsigned size, bool trim)
{
    if (size > kMaxSize)
        msvc6::ThrowLengthError();
    if (ptr != nullptr && ReferenceCount() != 0 && ReferenceCount() != kFrozen) {
        if (size == 0) {
            --ReferenceCount();
            Tidy(false);
            return false;
        }
        Copy(size);
        return true;
    }
    if (size == 0) {
        if (trim)
            Tidy(true);
        else if (ptr != nullptr) {
            len = 0;
            ptr[0] = 0;
        }
        return false;
    }
    if (trim) {
        if (res > 31 || res < size) {
            Tidy(true);
            Copy(size);
        }
    } else if (res < size) {
        Copy(size);
    }
    return true;
}

/* 0x780C1B2F / 0x780C2603. The catch (...) of the original (0x780C87B7) asks for the exact size when the rounded one
 * cannot be had (the game's new handler throws). */
template <class C> void BasicString<C>::Copy(unsigned size)
{
    unsigned capacity = size | 31;
    if (capacity > kMaxSize)
        capacity = size;
    C *block;
    try {
        block = AllocateBlock<C>(capacity);
    } catch (...) {
        capacity = size;
        block = AllocateBlock<C>(capacity);
    }
    if (len > 0)
        __builtin_memcpy(block + 1, ptr, (len > capacity ? capacity : len) * sizeof(C));
    const unsigned oldLength = len;
    Tidy(true);
    ptr = block + 1;
    ReferenceCount() = 0;
    res = capacity;
    Eos(oldLength > capacity ? capacity : oldLength);
}

/* 0x780C88CC / 0x780C9EDA: _Tidy only counts the shared buffer down, so it can still be read */
template <class C> void BasicString<C>::Split()
{
    if (ptr != nullptr && ReferenceCount() != 0 && ReferenceCount() != kFrozen) {
        const C *shared = ptr;
        Tidy(true);
        Assign(shared, Length(shared));
    }
}

/* 0x780C880E */
template <class C> void BasicString<C>::Freeze()
{
    if (ptr != nullptr && ReferenceCount() != 0 && ReferenceCount() != kFrozen)
        Grow(len, false);
    if (ptr != nullptr)
        ReferenceCount() |= kFrozen;
}

/* 0x780C1A9E / 0x780C256A */
template <class C> BasicString<C> &BasicString<C>::Assign(const C *text, unsigned count)
{
    if (Grow(count, true)) {
        __builtin_memmove(ptr, text, count * sizeof(C)); /* memcpy of MSVCRT: the text may lie in this buffer */
        Eos(count);
    }
    return *this;
}

/* 0x780C7714 / 0x780C8C39: the whole of another string is shared instead of copied, unless its count is 254 or frozen */
template <class C> BasicString<C> &BasicString<C>::Assign(const BasicString &other, unsigned position, unsigned count)
{
    if (other.len < position)
        msvc6::ThrowOutOfRange();
    unsigned number = other.len - position;
    if (count < number)
        number = count;
    if (this == &other) {
        Erase(position + number, npos);
        Erase(0, position);
    } else if (number > 0 && number == other.len && reinterpret_cast<const uint8_t *>(other.CStr())[-1] < kFrozen - 1) {
        Tidy(true);
        ptr = const_cast<C *>(other.CStr());
        len = other.len;
        res = other.res;
        ++ReferenceCount();
    } else if (Grow(number, true)) {
        __builtin_memcpy(ptr, other.CStr() + position, number * sizeof(C));
        Eos(number);
    }
    return *this;
}

/* 0x780C75F8 */
template <class C> BasicString<C> &BasicString<C>::Append(const C *text, unsigned count)
{
    if (npos - len <= count)
        msvc6::ThrowLengthError();
    if (count > 0) {
        const unsigned newLength = len + count;
        if (Grow(newLength, false)) {
            __builtin_memmove(ptr + len, text, count * sizeof(C));
            Eos(newLength);
        }
    }
    return *this;
}

/* 0x780C7572 / 0x780C8A73: the source is read after _Grow, so a string can be appended to itself */
template <class C> BasicString<C> &BasicString<C>::Append(const BasicString &other, unsigned position, unsigned count)
{
    if (other.len < position)
        msvc6::ThrowOutOfRange();
    if (other.len - position < count)
        count = other.len - position;
    if (npos - len <= count)
        msvc6::ThrowLengthError();
    if (count > 0) {
        const unsigned newLength = len + count;
        if (Grow(newLength, false)) {
            __builtin_memmove(ptr + len, other.CStr() + position, count * sizeof(C));
            Eos(newLength);
        }
    }
    return *this;
}

/* 0x780C8B7D (wchar_t) */
template <class C> BasicString<C> &BasicString<C>::AppendRepeated(unsigned count, C character)
{
    if (npos - len <= count)
        msvc6::ThrowLengthError();
    if (count > 0) {
        const unsigned newLength = len + count;
        if (Grow(newLength, false)) {
            for (unsigned i = len; i < newLength; ++i)
                ptr[i] = character;
            Eos(newLength);
        }
    }
    return *this;
}

/* 0x780C7ACD / 0x780C9058: a shared buffer is split before the count is computed (and can get shorter by it) */
template <class C> BasicString<C> &BasicString<C>::Erase(unsigned position, unsigned count)
{
    if (len < position)
        msvc6::ThrowOutOfRange();
    Split();
    if (len - position < count)
        count = len - position;
    if (count > 0) {
        __builtin_memmove(ptr + position, ptr + position + count, (len - position - count) * sizeof(C));
        const unsigned newLength = len - count;
        if (Grow(newLength, false))
            Eos(newLength);
    }
    return *this;
}

/* 0x780C8207 */
template <class C> unsigned BasicString<C>::Find(const C *text, unsigned position, unsigned count) const
{
    if (count == 0 && position <= len)
        return position;
    if (position < len && count <= len - position) {
        for (unsigned at = position; at <= len - count; ++at) {
            if (ptr[at] == text[0] && CompareElements(ptr + at, text, count) == 0)
                return at;
        }
    }
    return npos;
}

/* 0x780C873A / 0x780C9D24: a string with no buffer compares no elements */
template <class C> int BasicString<C>::Compare(unsigned position, unsigned count, const C *text, unsigned textLength) const
{
    if (len < position)
        msvc6::ThrowOutOfRange();
    if (len - position < count)
        count = len - position;
    const int result = CompareElements(ptr != nullptr ? ptr + position : ptr, text, count < textLength ? count : textLength);
    if (result != 0)
        return result;
    return count < textLength ? -1 : count != textLength;
}

/* 0x780C7426 */
template <class C> void BasicString<C>::InitCopy(const BasicString &other)
{
    allocator = other.allocator;
    Tidy(false);
    Assign(other, 0, npos);
}

/* 0x780C744C */
template <class C> void BasicString<C>::InitSubstring(const BasicString &other, unsigned position, unsigned count, uint8_t allocatorByte)
{
    allocator = allocatorByte;
    Tidy(false);
    Assign(other, position, count);
}

/* 0x780C8623 (the allocator byte of the result has no value in the original) */
template <class C> BasicString<C> *BasicString<C>::Substring(BasicString *result, unsigned position, unsigned count) const
{
    result->InitSubstring(*this, position, count, 0);
    return result;
}

/* std::operator+ (0x780DCF8E, 0x780DD102, 0x780DD008, 0x780DD69A): a local sum, copied into the result and destroyed */
template <class C>
BasicString<C> *BasicString<C>::Concatenate(BasicString *result, const BasicString *left, const BasicString *right)
{
    BasicString sum;
    sum.InitCopy(*left);
    sum.Append(*right, 0, npos);
    result->InitCopy(sum);
    sum.Tidy(true);
    return result;
}

template <class C> BasicString<C> *BasicString<C>::Concatenate(BasicString *result, const BasicString *left, const C *right)
{
    BasicString sum;
    sum.InitCopy(*left);
    sum.Append(right, Length(right));
    result->InitCopy(sum);
    sum.Tidy(true);
    return result;
}

template <class C> BasicString<C> *BasicString<C>::Concatenate(BasicString *result, const C *left, const BasicString *right)
{
    BasicString sum;
    sum.allocator = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(right) >> 24); /* the original copies a stray byte */
    sum.Tidy(false);
    sum.Assign(left, Length(left));
    sum.Append(*right, 0, npos);
    result->InitCopy(sum);
    sum.Tidy(true);
    return result;
}

template <class C> void CC_THISCALL BasicString<C>::ConstructElement(void *string)
{
    static_cast<BasicString *>(string)->InitEmpty();
}

template <class C> void CC_THISCALL BasicString<C>::DestroyElement(void *string)
{
    static_cast<BasicString *>(string)->Tidy(true);
}

template struct BasicString<char>;
template struct BasicString<wchar_t>;

} /* namespace msvc6 */

/* thiscall thunk: the string at self, no argument, plain ret in the original */
void CC_THISCALL S4R_MsvcString_ReleaseShared(msvc6::MsvcString *self)
{
    self->ReleaseShared();
    S4R_NO_TAIL_JUMP();
}
