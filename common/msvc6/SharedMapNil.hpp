/* msvc6/SharedMapNil.hpp - the nil node word that the persistence map and the supply kind table share (0x77985C in the
 * original: two instances of one tree code with one static) */
#pragma once

inline void *&S4R_SharedMapNil()
{
    static void *node;
    return node;
}
