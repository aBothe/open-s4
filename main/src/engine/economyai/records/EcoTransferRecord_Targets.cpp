/*
 * EcoTransferRecord_Targets.cpp - the pending points of EcoTransferRecord: 0x19808A00 and 0x19808BC0.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/records/EcoTransferRecord.hpp"
#include "engine/economyai/records/EcoAllocatedRecord.hpp"
#include "engine/economyai/records/EcoRateRecord.hpp"
#include "engine/economyai/planning/EcoTaskRecord.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/records/EcoProductionTable.hpp"

namespace engine::economyai {

namespace {

/* the cells taken around a target, on each axis: from centre - 6 up to centre + 5 */
constexpr int32_t kCellReach = 6;
/* a node farther than this from the target point is skipped (only when the target point is above 0) */
constexpr int32_t kMaximumTargetDistance = 0x50;

int32_t Magnitude(int32_t value)
{
    return value < 0 ? static_cast<int32_t>(0u - static_cast<uint32_t>(value)) : value;
}

/* the distance of the listing: the sum when the signs of dx and dy differ, else the larger magnitude */
int32_t HexDistance(int32_t dx, int32_t dy)
{
    const int32_t absoluteX = Magnitude(dx);
    const int32_t absoluteY = Magnitude(dy);
    if ((dx ^ dy) < 0)
        return static_cast<int32_t>(static_cast<uint32_t>(absoluteX) + static_cast<uint32_t>(absoluteY));
    return absoluteX < absoluteY ? absoluteY : absoluteX;
}

uint32_t PackCell(int32_t x, int32_t y)
{
    return (static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x);
}

} /* namespace */

/* 0x19808A00 (thiscall, one argument; ret 4; al 1): completedByte = 0, then the inlined push_back of the MSVC6 vector */
bool EcoTransferRecord::AppendPendingPoint(uint32_t packedPoint)
{
    completedByte = 0;
    pendingPoints.PushBack(packedPoint);
    return true;
}

/* 0x19808BC0 (thiscall, two arguments; ret 8) */
int32_t EcoTransferRecord::QueueCellsAroundTargets(int32_t code, int32_t targetPoint)
{
    int32_t taken = 0;
    completionFlag = 1;
    switch (code) {
    case 1:
    case 4:
    case 6:
    case 14:
    case 16:
    case 17:
    case 18: {
        const int32_t key = EcoProductionTable::SearchKeyOfProduct(code, owner->kind);
        const EcoTaskRecord *const record = static_cast<EcoTaskRecord *>(owner->FindKind5ByKey2C(key));
        if (record == nullptr)
            break;
        for (int32_t index = 0; index < static_cast<int32_t>(record->ownedObject54->zeroedFieldA); ++index) {
            const EcoRateRecord *const node =
                static_cast<const EcoRateRecord *>(record->ownedObject54->NodeAtPosition(index));
            if (node == nullptr)
                continue;
            /* the node's position in sixteenths of a cell, at the middle of its cell */
            const uint32_t point = ((static_cast<uint32_t>(node->secondValue) << 16) + static_cast<uint32_t>(node->firstValue))
                                       * 16u + 0x80008u;
            if (targetPoint > 0) {
                const int32_t dx = static_cast<int32_t>((static_cast<uint32_t>(targetPoint) & 0xFFFFu) - (point & 0xFFFFu));
                const int32_t dy = (targetPoint >> 16) - (static_cast<int32_t>(point) >> 16);
                if (HexDistance(dx, dy) > kMaximumTargetDistance)
                    continue;
            }
            ++taken;
            const int32_t centreX = static_cast<int32_t>((point >> 4) & 0xFFFu);
            const int32_t centreY = (static_cast<int32_t>(point) >> 16) / 16;
            for (int32_t x = centreX - kCellReach; x < centreX + kCellReach; ++x) {
                for (int32_t y = centreY - kCellReach; y < centreY + kCellReach; ++y) {
                    if (x >= 0 && y >= 0)
                        AppendPendingPoint(PackCell(x, y));
                }
            }
        }
        break;
    }
    case 5:
    case 15:
    case 43:
    case 44:
        break;
    default: {
        if (targetPoint == 0)
            break;
        const int32_t centreX = static_cast<int32_t>((static_cast<uint32_t>(targetPoint) >> 4) & 0xFFFu);
        const int32_t centreY = (targetPoint >> 16) / 16;
        /* unlike the node case above, negative cells are not skipped (as in the original) */
        for (int32_t x = centreX - kCellReach; x < centreX + kCellReach; ++x) {
            for (int32_t y = centreY - kCellReach; y < centreY + kCellReach; ++y)
                AppendPendingPoint(PackCell(x, y));
        }
        taken = 1;
        break;
    }
    }
    return taken;
}

} /* namespace engine::economyai */
