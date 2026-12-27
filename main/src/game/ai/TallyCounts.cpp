/**
 * @file TallyCounts.cpp
 * @brief game::ai::TallyCounts (TallyCounts.hpp): Score 0x50DEB0, Add 0x50DEF0, Covers 0x50DF40. Owner not identified.
 */

#include "msvc6.h"
#include "util/Ftol.hpp"
#include "game/ai/TallyCounts.hpp"

namespace game::ai {

namespace {

/* the x87 instructions of 0x50DEB0 (fild; fsqrt), then _ftol truncates st(0) to eax and pops it */
#define TALLY_X87_CLOBBERS "eax", "ecx", "edx", "st", "st(1)", "st(2)", "memory"

/* 0x50DEB0: fild dword [value]; fsqrt; call _ftol (the original's sequence; the square root of an int is truncated) */
int32_t SquareRootTruncated(int32_t value)
{
    int32_t result;
    __asm__ volatile("fildl  %[value]\n\t"
                     "fsqrt\n\t"
                     "calll  *%[ftol]\n\t"
                     "movl   %%eax, %[result]\n\t"
                     : [result] "=m"(result)
                     : [value] "m"(value), [ftol] "m"(kFtol)
                     : TALLY_X87_CLOBBERS);
    return result;
}

}

/* 0x50DEB0 (thiscall, no argument; ret 0; eax = the score):
 *   push ecx; push ebx; push ebp; push esi; mov ebp, ecx; push edi; xor ebx, ebx; mov esi, ebp; mov edi, 8
 *   loop: eax = [esi]; if eax > 0 (jle skips): st(0) = sqrt(eax) (fild; fsqrt); _ftol; ebx += eax + 100
 *   after the loop: eax = [ebp+0x48]; eax = ebx + 2 * (5 * eax)   (= ebx + 10 * count)
 * The two loads of the same dword (the test and the fild) read the same count. */
int32_t TallyCounts::Score() const
{
    uint32_t total = 0;
    for (int index = 0; index < 8; ++index) {
        int32_t value = counts[index];
        if (value > 0)
            total += static_cast<uint32_t>(SquareRootTruncated(value)) + 100u;
    }
    return static_cast<int32_t>(total + 10u * static_cast<uint32_t>(count));
}

/* 0x50DEF0 (thiscall, one stack argument: the contribution; ret 4; eax = this):
 *   edi = the contribution; eax = ecx (this); edx = eax; esi = edi; ecx = 8
 *   loop: ebp = [edx] + (zero-extended word at [esi]); store [edx]; esi += 2; edx += 4; ecx--
 *   ebx = [this+0x40] | byte [edi+0x27]; esi = [this+0x44] | byte [edi+0x28]; ecx = [this+0x48]
 *   store ebx to [this+0x40], esi to [this+0x44]; [this+0x48] = ecx + 1; eax = this. */
TallyCounts *TallyCounts::Add(const TallyContribution *contribution)
{
    for (int index = 0; index < 8; ++index)
        counts[index] = static_cast<int32_t>(static_cast<uint32_t>(counts[index]) + contribution->counts[index]);
    flagsA |= contribution->flagsA;
    flagsB |= contribution->flagsB;
    count = static_cast<int32_t>(static_cast<uint32_t>(count) + 1u);
    return this;
}

/* 0x50DF40 (thiscall, one stack argument: the required counts; ret 4; returns al):
 *   for k in 0..7: if this->counts[k] < required->counts[k] (jl, signed): return false (xor al, al; ret 4)
 *   dl = this->count >= required->count (setge, signed)
 *   dl &= ((this->flagsA & required->flagsA) == required->flagsA)
 *   dl &= ((this->flagsB & required->flagsB) == required->flagsB); al = dl.
 * On the false path the original's eax still holds the loop pointer, so only al is set; callers read al. */
bool TallyCounts::Covers(const TallyCounts *required) const
{
    for (int index = 0; index < 8; ++index) {
        if (counts[index] < required->counts[index])
            return false;
    }
    bool countCovers = count >= required->count;
    bool flagsACovers = (flagsA & required->flagsA) == required->flagsA;
    bool flagsBCovers = (flagsB & required->flagsB) == required->flagsB;
    return countCovers && flagsACovers && flagsBCovers;
}

} /* namespace game::ai */

/* 0x50DEB0 (thiscall, no argument; ret 0; returns eax) */
int32_t CC_THISCALL S4R_TallyCounts_Score(game::ai::TallyCounts *self)
{
    int32_t r = self->Score();
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x50DEF0 (thiscall, one stack argument; ret 4; returns eax = this) */
game::ai::TallyCounts *CC_THISCALL S4R_TallyCounts_Add(game::ai::TallyCounts *self, game::ai::TallyContribution *contribution)
{
    game::ai::TallyCounts *r = self->Add(contribution);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x50DF40 (thiscall, one stack argument; ret 4; returns al) */
uint8_t CC_THISCALL S4R_TallyCounts_Covers(game::ai::TallyCounts *self, game::ai::TallyCounts *required)
{
    uint8_t r = self->Covers(required) ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return r;
}
