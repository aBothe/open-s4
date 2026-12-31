/* ViewScaledValues.cpp - 0x424F80, 0x425250 and 0x426740 (cdecl, no arguments). The listings are
 *   fld dword [constant]; fmul dword [0x4455A0]; call 0x44455C (float to int, truncating); mov dword [global], eax
 * The product of two floats is exact in a double (the x87 keeps 53 bits), so it is formed in double here. */
#include "views/ViewScaledValues.hpp"

#include "Original.hpp"

namespace editor {
namespace views {

namespace {

constexpr float kScale = 256.0f; /* the factor that all three multiply by */

/* the truncation of 0x44455C: the low 32 bits of the 64 bit truncated value, which is what eax receives */
int32_t TruncateScaledValue(float factor)
{
    const double product = static_cast<double>(factor) * static_cast<double>(kScale);
    return static_cast<int32_t>(static_cast<int64_t>(product));
}

} // namespace

/* 0x424F80 */
void StoreScaledValueAt48DB38() { OriginalGlobal<int32_t>(0x48DB38) = TruncateScaledValue(1.65f); }

/* 0x425250 */
void StoreScaledValueAt48DB40() { OriginalGlobal<int32_t>(0x48DB40) = TruncateScaledValue(1.65f); }

/* 0x426740 */
void StoreScaledValueAt48F58C() { OriginalGlobal<int32_t>(0x48F58C) = TruncateScaledValue(1.65f); }

/* hook entries */
void S4R_StoreScaledValueAt48DB38() { StoreScaledValueAt48DB38(); }

void S4R_StoreScaledValueAt48DB40() { StoreScaledValueAt48DB40(); }

void S4R_StoreScaledValueAt48F58C() { StoreScaledValueAt48F58C(); }

} // namespace views
} // namespace editor
