/* util/GameHeap.hpp - typed allocation on the game's heap (game_new / game_delete of s4.h, the original operator new/delete).
 * Alloc<T>() takes sizeof(T) from the type, so the size cannot drift from the class; it returns the block without running
 * a constructor, as the original factories do (they allocate, then construct). Free() is the partner of Alloc(); a block
 * from game_new must be freed with game_delete, never with the MSVCRT heap. */
#ifndef S4R_GAMEHEAP_HPP
#define S4R_GAMEHEAP_HPP

#include "s4.h"

namespace util {

template <class T> T *Alloc() { return static_cast<T *>(game_new(sizeof(T))); }

template <class T> void Free(T *p) { game_delete(p); }

}

#endif
