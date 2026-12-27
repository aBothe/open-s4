/* game/unnamed/EmptyVectorRecords.hpp - empty msvc6::Vector constructors of the owners that the sources do not name (the record
   layout is what is known). Each allocator byte of the original is the top byte of the entry ecx (`[esp+3]` after its `push ecx`);
   no code reads an empty allocator, so it is written as 0 here. The owners are not known: the vectors are the objects' own fields.
     0x49FDD0 (thiscall, no arguments; ret 0; eax = 0): one empty vector at this.
     0x4206B0 (thiscall, no arguments; ret 0; returns this): nine empty vectors at +0x2C0, 0x10 bytes apart. */
#ifndef S4R_GAME_UNNAMED_EMPTYVECTORRECORDS_HPP
#define S4R_GAME_UNNAMED_EMPTYVECTORRECORDS_HPP

#include "msvc6.h"

/* 0x49FDD0 (thiscall; ret 0; the original leaves eax = 0) */
void *CC_THISCALL S4R_EmptyVector_Construct49FDD0(void *self);
/* 0x4206B0 (thiscall; ret 0; returns this) */
void *CC_THISCALL S4R_NineEmptyVectors_Construct4206B0(void *self);

#endif
