#pragma once
#ifndef CPS2_RIICHI_YAKU_HELP_H
#define CPS2_RIICHI_YAKU_HELP_H

#include "app_state.h"

namespace app {

inline constexpr u8 kYakuHelpPages = 9u;

void openYakuHelp();
void closeYakuHelp();
void updateYakuHelpInput();
void drawYakuHelpText();
void drawYakuHelpSprites(GameObjBatch &batch);

} // namespace app

#endif // CPS2_RIICHI_YAKU_HELP_H
