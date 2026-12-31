/* game/DialogCategoryButton.hpp - DialogCategoryButton: one of the four category buttons of a goods dialog (8 bytes) */
#pragma once

#include <stdint.h>

namespace game {

struct DialogCategoryButton {
    uint8_t hidden;  /* 1 while the category has no active row */
    uint8_t variant; /* 5 to 8 by race, written by the table fill; its reader is not known */
    int32_t control;
};

} // namespace game
