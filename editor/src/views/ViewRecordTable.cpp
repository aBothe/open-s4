/* ViewRecordTable.cpp - 0x425850 (thiscall, three stack arguments; ret 0xC). */
#include "views/ViewRecordTable.hpp"

namespace editor {
namespace views {

namespace {

constexpr int32_t kMembersPerGroup = 84;
constexpr uint32_t kRecordDwords = 199;       /* 0xC7 dwords are copied */
constexpr uint32_t kRecordBytes = kRecordDwords * 4u;

} // namespace

/* 0x425850: record index = member + 84 * group (the listing computes 199 * index dwords from this) */
void ViewRecordTable::CopyRecord(uint32_t *destination, int32_t group, int32_t member)
{
    const int32_t record = member + kMembersPerGroup * group;
    const uint8_t *source = reinterpret_cast<const uint8_t *>(this) + static_cast<uint32_t>(record) * kRecordBytes;
    __builtin_memcpy(destination, source, kRecordBytes);
}

void CC_THISCALL S4R_ViewRecordTable_CopyRecord(ViewRecordTable *self, uint32_t *destination, int32_t group, int32_t member)
{
    self->CopyRecord(destination, group, member);
}

} // namespace views
} // namespace editor
