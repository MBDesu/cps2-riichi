#pragma once
#ifndef CPS2_RIICHI_AI_H
#define CPS2_RIICHI_AI_H

#include "riichi/game_state.h"

namespace riichi {

Action chooseAiAction(const GameState &state, u8 seat);

} // namespace riichi

#endif // CPS2_RIICHI_AI_H
