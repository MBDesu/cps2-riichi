#pragma once
#ifndef CPS2_RIICHI_RESULT_CHROME_H
#define CPS2_RIICHI_RESULT_CHROME_H

#include "app_state.h"

namespace app {

bool handShowsLimitEmblem(const HandScore &sc);
void drawResultChrome(const HandResult &res, u8 wIdx, bool scoreShown);
void triggerResultRevealAnim(const HandScore &sc);
void resetResultChromeState();
void tickResultChrome(const HandResult &res);
void resetResultChromeScroll();
void initTitleWagaraBg(u32 seed);
void tickTitleWagaraBg();
void drawResultTestSprites(GameObjBatch &batch);

} // namespace app

#endif // CPS2_RIICHI_RESULT_CHROME_H
