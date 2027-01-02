#pragma once
#ifndef CPS2_RIICHI_TABLE_OVERLAYS_H
#define CPS2_RIICHI_TABLE_OVERLAYS_H

#include "app_state.h"

namespace app {

u32 spriteUpright(u8 tileId);
u32 spriteRotated(u8 tileId);
u32 spriteUprightKind(u8 kind);
void drawQuadSprite(GameObjBatch &batch, int16_t x, int16_t y, u32 baseTile,
                    u8 prio = 7u, u8 pal = 0u);
void drawTallTile(GameObjBatch &batch, int16_t x, int16_t y, u8 tileId,
                  u8 prio = 7u, u8 pal = 0u);
void drawPondUprightOff(GameObjBatch &batch, int16_t x, int16_t y, u32 off,
                        u8 prio = 5u, u8 pal = 0u, bool flip180 = false);
void drawPondUpright(GameObjBatch &batch, int16_t x, int16_t y, u8 tileId,
                     u8 prio = 5u, u8 pal = 0u, bool flip180 = false);
void drawPondRotated(GameObjBatch &batch, int16_t x, int16_t y, u8 tileId,
                     u8 prio = 5u, u8 pal = 0u, bool flip180 = false);
void drawTallDoraGlint(GameObjBatch &batch, int16_t x, int16_t y, u8 pal);
void drawPondDoraGlint(GameObjBatch &batch, int16_t x, int16_t y, bool upright,
                       u8 prio = 5u, bool flip180 = false);
void drawSmallDoraGlint(GameObjBatch &batch, int16_t x, int16_t y, bool upright,
                        u8 prio = 5u, u8 pal = 0u,
                        cps2::SpriteFlip flip = cps2::SpriteFlip::None);
void drawSmallTileWithGlint(GameObjBatch &batch, int16_t x, int16_t y,
                            u8 tileId, bool upright, u8 pal, u8 prio,
                            cps2::SpriteFlip flip = cps2::SpriteFlip::None);

void drawWinnerResultSprites(GameObjBatch &batch, const HandResult &res);
void drawDrawResultSprites(GameObjBatch &batch, const HandResult &res);
void drawCallAndWaitSprites(GameObjBatch &batch, bool myTurn, bool myCall,
                            const Action &hoveredCall);
void drawTileViewerSprites(GameObjBatch &batch);
void drawDiceRollSprites(GameObjBatch &batch);
void drawOpenRiichiSprites(GameObjBatch &batch, u8 sRight, u8 sTop, u8 sLeft,
                           u8 selectedKind);
void drawHudButtons(GameObjBatch &batch);
bool hudRow22Overlaps(int16_t px0, int16_t px1);
void drawHandSlotKeyBadges(GameObjBatch &batch, int16_t x, int16_t y,
                           bool canB1, bool canB3);
void tickDoraAnim();
void tickHandIntro();

} // namespace app

#endif // CPS2_RIICHI_TABLE_OVERLAYS_H
