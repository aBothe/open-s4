/* msvc6/SharedMapNil.hpp - the nil node word that the persistence map and the supply kind table share (0x77985C in the
 * original: two instances of one tree code with one static) */
#ifndef S4R_MSVC6_SHAREDMAPNIL_HPP
#define S4R_MSVC6_SHAREDMAPNIL_HPP

inline void *&S4R_SharedMapNil()
{
    static void *node;
    return node;
}

#endif
