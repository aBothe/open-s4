/**
 * @file msvc6_vector.h
 * @brief -
 * @details
 *   `src/msvc6_vector.h`, `src/msvc6_list.h`, `src/msvc6_map.h`, `src/msvc6_string.h`, `src/msvc6_deque.h`, `src/msvc6_exception.h`
 *   the VC6 layouts of the standard containers, strings, deques and exception type names, as templates shared by the rebuilt classes: `msvc6::Vector<T>` (0x10 bytes; `util::SUShortVector` = `Vector<uint16_t>`), `msvc6::List<T>` (0xC), `msvc6::Tree<Node>` and `TreeNode<V>` (map and set, 0x10 bytes), `BasicString<C>` (`MsvcString`, `MsvcWString`, with the MSVCP60 imports and `MSVCP60_Concat` / `MSVCP60_WConcat`), `DequeIterator<T>` and `DequeRecord<T>`, and the `MSVC_TYPE_*` names for `CATCH_TYPE_TRY`
 */

/* msvc6_vector.h - std::vector<T> as VC6 lays it out (for objects of the original that hold one)
 *
 * VC6 layout (0x10 bytes): the allocator object (1 byte, padded to 4), then _First, _Last and _End (the end of the
 * capacity). Only the layout and the growth rule are reproduced: the rebuilt code keeps the same objects, and the
 * original code reads _Last and _End. Memory comes from the game's heap (game_new / game_delete), as the original's
 * operator new does. There is no Init/Free of the standard library: the owner sets the pointers (as the original does).
 *
 * Growth (VC6 _Insert_n): when the new count does not fit into the capacity, the new capacity is size + max(size, count).
 */
#ifndef S4R_MSVC6_VECTOR_H
#define S4R_MSVC6_VECTOR_H

#include "msvc6.h"
#include "util/GameHeap.hpp"

namespace msvc6 {

template <class T> struct Vector {
    uint8_t alloc;   /* +0x00: the allocator object, not read by the rebuilt code (padded to 4 bytes) */
    uint8_t pad1[3]; /* +0x01 */
    T      *first;   /* +0x04: _First, the begin of the elements */
    T      *last;    /* +0x08: _Last, the end of the elements */
    T      *end;     /* +0x0C: _End, the end of the capacity */

    unsigned Size() const { return first ? (unsigned)(last - first) : 0; }

    /* the fill insert of VC6 (_Insert_n): count copies of *value at pos; reallocates when the capacity is too small
     * (the body is below the struct). */
    void InsertN(T *pos, unsigned count, const T *value);

    /* 0x5015F0 (thiscall, the address of the allocator byte as the stack argument; ret 4; returns this): the constructor of an
     * empty vector. Only the allocator byte is stored (its upper three bytes are not written), then first, last and end are null. */
    Vector *Construct(const uint8_t *allocByte)
    {
        alloc = *allocByte;
        first = nullptr;
        last = nullptr;
        end = nullptr;
        return this;
    }

    /* the index of the first element equal to value, -1 when there is none (a linear search over Size() elements) */
    int32_t IndexOf(const T &value) const
    {
        const unsigned n = Size();
        for (unsigned i = 0; i < n; ++i) {
            if (first[i] == value)
                return static_cast<int32_t>(i);
        }
        return -1;
    }

    /* operator= as VC6 compiles it: the elements are copied into the buffer when they fit into its size or capacity,
     * else it is replaced by one of exactly the source's size */
    Vector &Assign(const Vector &source)
    {
        if (this == &source)
            return *this;
        const unsigned count = source.Size();
        unsigned constructed = Size(); /* the elements of the buffer that exist and are assigned over */
        if (count > Size() && count > (first ? static_cast<unsigned>(end - first) : 0u)) {
            if (first != nullptr)
                game_delete(first);
            first = util::NewArray<T>(count);
            end = first + count;
            constructed = 0;
        }
        for (unsigned i = 0; i < count; ++i) {
            if (i < constructed)
                first[i] = source.first[i];
            else
                CopyConstruct(first + i, source.first[i]);
        }
        last = first + count;
        return *this;
    }

    /* the usual push_back: insert one element at the end */
    void PushBack(const T &value) { InsertN(last, 1, &value); }

    /* 0x442240 (VC6 insert of one element; thiscall, pos and the value's address as stack arguments, ret 8): inserts *value at
     * pos (the growth and the moves are those of InsertN with count 1) and returns the position of the new element. */
    T *Insert(T *pos, const T *value)
    {
        const unsigned index = (unsigned)(pos - first);
        InsertN(pos, 1, value);
        return first + index;
    }

    /* 0x4632A0 and 0x4635C0 (thiscall, dest and src as stack arguments; ret 8): copies the elements from src up to last to
     * dest, sets last after the copied ones, and returns dest. With dest = first and src = last the list is emptied. */
    T *CopyDown(T *dest, const T *src);

private:
    /* copy constructs an element in raw memory (a class with a vptr gets it here; assignment does not write it) */
    static void CopyConstruct(T *place, const T &value) { ::new (static_cast<void *>(place)) T(value); }
};

static_assert(sizeof(Vector<uint16_t>) == 0x10, "msvc6::Vector is 0x10 bytes");
static_assert(offsetof(Vector<uint16_t>, first) == 0x04, "Vector::first");
static_assert(offsetof(Vector<uint16_t>, last) == 0x08, "Vector::last");
static_assert(offsetof(Vector<uint16_t>, end) == 0x0C, "Vector::end");

template <class T> T *Vector<T>::CopyDown(T *dest, const T *src)
{
    T *out = dest;
    for (const T *p = src; p != last; p++, out++)
        *out = *p;
    last = out;
    return dest;
}

template <class T> void Vector<T>::InsertN(T *pos, unsigned count, const T *value)
{
    T *oldEnd = last;
    if (count <= (unsigned)(end - last)) {
        unsigned after = (unsigned)(oldEnd - pos);
        if (after < count) {
            /* fewer elements after pos than count: move them forward by count, fill the new tail and the gap */
            if (pos != oldEnd) {
                T *dst = pos + count;
                for (T *src = pos; src != oldEnd; src++, dst++)
                    CopyConstruct(dst, *src);
            }
            T *tail = oldEnd;
            for (unsigned i = count - after; i != 0; i--)
                CopyConstruct(tail++, *value);
            for (T *p = pos; p != oldEnd; p++)
                *p = *value;
        } else {
            /* the last count elements go to the new tail; the rest moves backward; then the gap is filled */
            if (count != 0) {
                T *dst = last;
                for (T *src = last - count; src != last; src++, dst++)
                    CopyConstruct(dst, *src);
            }
            T *dst = last;
            for (T *src = last - count; src != pos;) {
                src--;
                dst--;
                *dst = *src;
            }
            for (T *p = pos; p != pos + count; p++)
                *p = *value;
        }
        last = oldEnd + count;
        return;
    }

    /* reallocation: the new capacity is size + max(size, count) */
    unsigned size = Size();
    unsigned grow = (size > count) ? size : count;
    unsigned newCap = size + grow;
    T *block = util::NewArray<T>(newCap);
    T *out = block;
    for (T *src = first; src != pos; src++)
        CopyConstruct(out++, *src);
    for (unsigned i = count; i != 0; i--)
        CopyConstruct(out++, *value);
    for (T *src = pos; src != last; src++)
        CopyConstruct(out++, *src);
    if (first != 0)
        game_delete(first);
    end = block + newCap;
    first = block;
    last = block + size + count;
}

}

#endif
