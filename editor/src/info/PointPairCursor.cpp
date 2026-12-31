/* PointPairCursor.cpp - 0x425550 and 0x425560 (thiscall). */
#include "info/PointPairCursor.hpp"

namespace editor {
namespace info {

namespace {

constexpr uintptr_t kPairIndexOffset = 0x7D00;
constexpr uintptr_t kSecondValueNextOffset = 0x7D04;

} // namespace

uint32_t &PointPairCursor::PairIndex() {
    return *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + kPairIndexOffset);
}

uint32_t &PointPairCursor::SecondValueNext() {
    return *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + kSecondValueNextOffset);
}

/* Byte arithmetic on this: a pair is 4 bytes, so the element is addressed through uint8_t *. */
int16_t *PointPairCursor::Pair(uint32_t index) {
    return reinterpret_cast<int16_t *>(reinterpret_cast<uint8_t *>(this) + index * 4u);
}

int32_t PointPairCursor::Rewind() {
    PairIndex() = 0;
    SecondValueNext() = 0;
    return 0; /* the original leaves 0 in eax */
}

int32_t PointPairCursor::NextValue() {
    if (SecondValueNext() != 0) {
        uint32_t index = PairIndex();
        SecondValueNext() = 0;
        int32_t value = Pair(index)[1];
        PairIndex() = index + 1;
        return value;
    }
    SecondValueNext() = 1;
    return Pair(PairIndex())[0];
}

int32_t CC_THISCALL S4R_PointPairCursor_Rewind(PointPairCursor *self) { return self->Rewind(); }

int32_t CC_THISCALL S4R_PointPairCursor_NextValue(PointPairCursor *self) { return self->NextValue(); }

} // namespace info
} // namespace editor
