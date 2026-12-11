/* util/GameHeap.hpp - typed allocation on the game's heap (game_new / game_delete of s4.h, the original operator new/delete).
 * Alloc<T>() takes sizeof(T) from the type, so the size cannot drift from the class; it returns the block without running
 * a constructor, as the original factories do (they allocate, then construct). Free() is the partner of Alloc(); a block
 * from game_new must be freed with game_delete, never with the MSVCRT heap. */
#ifndef S4R_GAMEHEAP_HPP
#define S4R_GAMEHEAP_HPP

#include "s4.h"

namespace util {

template <class T> T *Alloc() { return static_cast<T *>(game_new(sizeof(T))); }

/* a block of `bytes` bytes, typed as T (the cast of the original's game_new callers); T is the element type */
template <class T> T *NewBytes(size_t bytes) { return static_cast<T *>(game_new(bytes)); }

/* an array of `count` elements of T (count * sizeof(T) bytes); the elements are not constructed */
template <class T> T *NewArray(size_t count) { return NewBytes<T>(count * sizeof(T)); }

template <class T> void Free(T *p) { game_delete(p); }

/* operator new + the constructor of the original (T::Construct, a member that is not a C++ constructor): the block is
 * allocated first, and Construct runs only when the allocation succeeded. For plain structs and classes without a
 * vtable only; the state classes are created by their factories and destroyed by their deleting destructor. */
template <class T> T *New()
{
    T *p = Alloc<T>();
    if (p)
        p->Construct();
    return p;
}

/* the destructor of the original (T::Destruct) and operator delete, the partner of New(); NULL is ignored. */
template <class T> void Delete(T *p)
{
    if (p) {
        p->Destruct();
        Free(p);
    }
}

}

#endif
