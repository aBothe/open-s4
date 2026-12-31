/* ObjectFootprint.cpp - 0x4156C0 (stdcall, ret 8). The footprint is read and written by ObjectRecordList. */
#include "objects/ObjectFootprint.hpp"

namespace editor {
namespace objects {

void ObjectFootprint::SetDefault() {
    values[0] = 1;
    for (int32_t index = 1; index < 9; ++index) {
        values[index] = 0;
    }
}

void ObjectFootprint::LoadBytes(const uint8_t *bytes) {
    for (uint32_t row = 0; row < 3; ++row) {
        for (uint32_t column = 0; column < 3; ++column) {
            values[3 * column + row] = bytes[3 * row + column];
        }
    }
}

void ObjectFootprint::StoreBytes(uint8_t *bytes) const {
    for (uint32_t row = 0; row < 3; ++row) {
        for (uint32_t column = 0; column < 3; ++column) {
            bytes[3 * row + column] = static_cast<uint8_t>(values[3 * column + row]);
        }
    }
}

int32_t ObjectFootprint::RowSum(uint32_t row) const { return values[row] + values[row + 3] + values[row + 6]; }

/* 0x4156C0 (stdcall, ret 8). The original tests the sum of the third row first (jle: a positive sum refuses), then
 * compares the first two row sums with bounds that depend on the kind (46 to 48). */
bool ObjectFootprint::FitsKind(const ObjectFootprint *footprint, int32_t kind) {
    int32_t firstRowSum = footprint->RowSum(0);
    int32_t secondRowSum = footprint->RowSum(1);
    int32_t thirdRowSum = footprint->RowSum(2);
    if (thirdRowSum > 0) {
        return false;
    }
    switch (kind) {
    case 46:
        return firstRowSum <= 1 && secondRowSum <= 2;
    case 47:
        return firstRowSum <= 3 && secondRowSum <= 3;
    case 48:
        return firstRowSum <= 4 && secondRowSum <= 5;
    default:
        return false;
    }
}

int32_t CC_STDCALL S4R_ObjectFootprint_FitsKind(const ObjectFootprint *footprint, int32_t kind) {
    return ObjectFootprint::FitsKind(footprint, kind) ? 1 : 0;
}

} // namespace objects
} // namespace editor
