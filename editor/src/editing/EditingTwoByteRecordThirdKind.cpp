/* EditingTwoByteRecordThirdKind.cpp - the slots of the third kind (vtable 0x448568). */
#include "editing/EditingTwoByteRecordThirdKind.hpp"

#include "views/ScaledBlit.hpp"

namespace editor {
namespace editing {

/* 0x426810 (thiscall, the request by value, ret 0x38): copies the pixels */
void EditingTwoByteRecordThirdKind::BlitPicture(views::BlitRequest request) { views::BlitCopy(request); }

/* 0x4270E0 (thiscall, the request by value, ret 0x38): greys a 565 picture */
void EditingTwoByteRecordThirdKind::BlitGreyPicture(views::BlitRequest request) { views::BlitGrey565(request); }

} // namespace editing
} // namespace editor
