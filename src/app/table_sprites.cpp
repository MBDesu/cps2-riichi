#include "app_state.h"
#include "result_chrome.h"
#include "table_overlays.h"
#include "yaku_help.h"

namespace app {
namespace {

u32 tileOffsetForId(u8 tileId) {
  if (tileId >= kNumTilesTotal) {
    return kSprBackOff;
  }
  if (g_game.rules().akaDora) {
    if (tileId == kAka5mId) {
      return kSprAka5mOff;
    }
    if (tileId == kAka5pId) {
      return kSprAka5pOff;
    }
    if (tileId == kAka5sId) {
      return kSprAka5sOff;
    }
  }
  return static_cast<u32>(riichi::tileKind(tileId));
}

} // namespace

u32 spriteUpright(u8 tileId) {
  return TILES_FIRST_TILE + kSprUprightBase + tileOffsetForId(tileId);
}

u32 spriteRotated(u8 tileId) {
  return TILES_FIRST_TILE + kSprRotBase + tileOffsetForId(tileId);
}

u32 spriteUprightKind(u8 kind) {
  if (kind >= kNumTileKinds) {
    return TILES_FIRST_TILE + kSprUprightBase + kSprBackOff;
  }
  return TILES_FIRST_TILE + kSprUprightBase + static_cast<u32>(kind);
}

void drawQuadSprite(GameObjBatch &batch, int16_t x, int16_t y, u32 baseTile,
                    u8 prio, u8 pal) {
  batch.draw(x, y, baseTile, pal, prio);
  batch.draw(static_cast<int16_t>(x + 16), y, baseTile + 1u, pal, prio);
  batch.draw(x, static_cast<int16_t>(y + 16), baseTile + kSprSheetCols, pal,
             prio);
  batch.draw(static_cast<int16_t>(x + 16), static_cast<int16_t>(y + 16),
             baseTile + kSprSheetCols + 1u, pal, prio);
}

void drawTallTile(GameObjBatch &batch, int16_t x, int16_t y, u8 tileId, u8 prio,
                  u8 pal) {
  const u32 off = tileOffsetForId(tileId);
  const u32 idx = TILES_FIRST_TILE + kSprTallBase + ((off >> 3u) << 5u) +
                  ((off & 7u) << 1u);
  drawQuadSprite(batch, x, y, idx, prio, pal);
}

void drawPondUprightOff(GameObjBatch &batch, int16_t x, int16_t y, u32 off,
                        u8 prio, u8 pal, bool flip180) {
  const u32 idx =
      TILES_FIRST_TILE + kSprPondUpBase + ((off >> 4u) << 5u) + (off & 15u);
  if (flip180) {
    batch.draw(static_cast<int16_t>(x - 1), static_cast<int16_t>(y - 12),
               idx + kSprSheetCols, pal, prio, 1u, 1u, cps2::SpriteFlip::XY);
    batch.draw(static_cast<int16_t>(x - 1), static_cast<int16_t>(y + 4), idx,
               pal, prio, 1u, 1u, cps2::SpriteFlip::XY);
  } else {
    batch.draw(x, y, idx, pal, prio);
    batch.draw(x, static_cast<int16_t>(y + 16), idx + kSprSheetCols, pal, prio);
  }
}

void drawPondUpright(GameObjBatch &batch, int16_t x, int16_t y, u8 tileId,
                     u8 prio, u8 pal, bool flip180) {
  drawPondUprightOff(batch, x, y, tileOffsetForId(tileId), prio, pal, flip180);
}

void drawPondRotated(GameObjBatch &batch, int16_t x, int16_t y, u8 tileId,
                     u8 prio, u8 pal, bool flip180) {
  const u32 idx =
      TILES_FIRST_TILE + kSprPondRotBase + (tileOffsetForId(tileId) << 1u);
  if (flip180) {
    batch.draw(static_cast<int16_t>(x - 12), static_cast<int16_t>(y - 1),
               idx + 1u, pal, prio, 1u, 1u, cps2::SpriteFlip::XY);
    batch.draw(static_cast<int16_t>(x + 4), static_cast<int16_t>(y - 1), idx,
               pal, prio, 1u, 1u, cps2::SpriteFlip::XY);
  } else {
    batch.draw(x, y, idx, pal, prio);
    batch.draw(static_cast<int16_t>(x + 16), y, idx + 1u, pal, prio);
  }
}

namespace {

void drawTallCursor(GameObjBatch &batch, int16_t x, int16_t y, u8 prio = 7u) {
  drawQuadSprite(batch, x, y, TILES_FIRST_TILE + kSprTallCursorBase, prio);
}

void drawTallRiichiCand(GameObjBatch &batch, int16_t x, int16_t y,
                        u8 prio = 7u) {
  drawQuadSprite(batch, x, y, TILES_FIRST_TILE + kSprRiichiCandBase, prio);
}

void drawPondLastDiscUp(GameObjBatch &batch, int16_t x, int16_t y,
                        u8 prio = 5u) {
  batch.draw(x, y, TILES_FIRST_TILE + kSprPondLastUpBase, 0u, prio);
  batch.draw(x, static_cast<int16_t>(y + 16),
             TILES_FIRST_TILE + kSprPondLastUpBase + kSprSheetCols, 0u, prio);
}

void drawPondLastDiscRot(GameObjBatch &batch, int16_t x, int16_t y,
                         u8 prio = 5u) {
  batch.draw(x, y, TILES_FIRST_TILE + kSprPondLastRotBase, 0u, prio);
  batch.draw(static_cast<int16_t>(x + 16), y,
             TILES_FIRST_TILE + kSprPondLastRotBase + 1u, 0u, prio);
}

void drawRiichiStickH(GameObjBatch &batch, int16_t x, int16_t y, u8 prio = 5u) {
  batch.draw(x, y, TILES_FIRST_TILE + kSprRiichiHL, 0u, prio);
  batch.draw(static_cast<int16_t>(x + 16), y, TILES_FIRST_TILE + kSprRiichiHR,
             0u, prio);
}

void drawRiichiStickV(GameObjBatch &batch, int16_t x, int16_t y, u8 prio = 5u) {
  batch.draw(x, y, TILES_FIRST_TILE + kSprRiichiVT, 0u, prio);
  batch.draw(x, static_cast<int16_t>(y + 16), TILES_FIRST_TILE + kSprRiichiVB,
             0u, prio);
}

u8 poolTilePalette(u8 selectedKind, u8 kind, bool tsumogiri) {
  if (selectedKind != kInvalidTile && kind == selectedKind) {
    return kObjPalHighlight;
  }
  return tsumogiri ? kObjPalTsumogiri : kObjPalNormal;
}

void drawDoraTraySprites(GameObjBatch &batch, u8 selectedKind) {
  const bool doraVisible = (g_handIntroFrame >= kIntroDoraFlipFrame);
  for (u8 i = 0u; i < 5u; ++i) {
    const int16_t dx = static_cast<int16_t>(296 + i * 16);
    const bool revealed = (doraVisible && i < g_game.revealedDoraCount());
    const u8 indKind = revealed ? g_game.doraIndicatorKind(i) : kInvalidTile;
    const u32 off = revealed ? static_cast<u32>(indKind) : kSprBackOff;
    const u8 pal =
        revealed ? poolTilePalette(selectedKind, indKind, false) : kObjPalNormal;
    drawPondUprightOff(batch, dx, 2, off, 5u, pal);
  }
  batch.draw(294, 20, TILES_FIRST_TILE + kSprTenbou1000, 0u, 5u);
  batch.draw(334, 20, TILES_FIRST_TILE + kSprTenbou100, 0u, 5u);
}

u32 wallStackSprite(bool horizontal, u8 h, bool flipped) {
  if (horizontal) {
    if constexpr (kUseLargeDiscardPonds) {
      if (flipped) {
        return TILES_FIRST_TILE + kSprWallH2SlimFlip;
      }
      return TILES_FIRST_TILE + (h >= 2u ? kSprWallH2Slim : kSprWallH1Slim);
    } else {
      return TILES_FIRST_TILE + (h >= 2u ? kSprWallH2 : kSprWallH1);
    }
  }
  if (flipped) {
    return TILES_FIRST_TILE + kSprWallV2Flip;
  }
  return TILES_FIRST_TILE + (h >= 2u ? kSprWallV2 : kSprWallV1);
}

void drawWallStack(GameObjBatch &batch, u8 side, u8 pos, u8 h, bool dead,
                   bool flipped) {
  const int16_t gap = dead ? static_cast<int16_t>(4) : static_cast<int16_t>(0);
  int16_t wx = 0;
  int16_t wy = 0;
  const bool horizontal = (side == 0u || side == 2u);
  const u32 spr = wallStackSprite(horizontal, h, flipped);

  if (side == 0u) {
    wx = static_cast<int16_t>(296 - pos * 12 - gap);
    wy = kUseLargeDiscardPonds ? static_cast<int16_t>(169)
                               : static_cast<int16_t>(162);
  } else if (side == 1u) {
    wx = 8;
    wy = static_cast<int16_t>(164 - (pos << 3) - gap);
  } else if (side == 2u) {
    wx = static_cast<int16_t>(76 + pos * 12 + gap);
    wy = kUseLargeDiscardPonds ? static_cast<int16_t>(0)
                               : static_cast<int16_t>(2);
  } else {
    wx = 362;
    wy = static_cast<int16_t>(34 + (pos << 3) + gap);
  }
  batch.draw(wx, wy, spr, 0u, 3u);
}

u8 introDealStep() {
  if (g_handIntroFrame < kIntroDealStartFrame) {
    return 0xffu;
  }
  u16 rem = static_cast<u16>(g_handIntroFrame - kIntroDealStartFrame);
  u8 step = 0u;
  while (rem >= kIntroDealStepFrames && step < 17u) {
    rem = static_cast<u16>(rem - kIntroDealStepFrames);
    ++step;
  }
  return step;
}

u8 introDealtTiles() {
  if (g_handIntroFrame >= kIntroDoraFlipFrame) {
    return 53u;
  }
  const u8 step = introDealStep();
  if (step == 0xffu) {
    return 0u;
  }
  if (step < 12u) {
    return static_cast<u8>((step + 1u) * 4u);
  }
  if (step < 16u) {
    return static_cast<u8>(49u + (step - 12u));
  }
  return 53u;
}

u8 introVisibleHandCount(u8 fullCount) {
  if (g_handIntroFrame >= kIntroDoraFlipFrame) {
    return fullCount;
  }
  const u8 step = introDealStep();
  if (step == 0xffu) {
    return 0u;
  }
  const u8 relToDealer =
      static_cast<u8>((g_localSeat + 4u - g_game.dealerSeat()) & 3u);
  if (step < relToDealer) {
    return 0u;
  }
  const u8 roundsDone = static_cast<u8>(((step - relToDealer) >> 2u) + 1u);
  if (roundsDone >= 4u) {
    return (fullCount > 13u) ? 13u : fullCount;
  }
  const u8 dealt = static_cast<u8>(roundsDone * 4u);
  return (dealt < fullCount) ? dealt : fullCount;
}

u8 introWallStackHeight(u8 sIdx, u8 dealtTiles) {
  const u8 topIdx = static_cast<u8>(sIdx << 1u);
  const u8 botIdx = static_cast<u8>(topIdx + 1u);
  const u8 topPresent = (topIdx >= dealtTiles) ? 1u : 0u;
  const u8 botPresent = (botIdx >= dealtTiles) ? 1u : 0u;
  return static_cast<u8>(topPresent + botPresent);
}

void drawTableWalls(GameObjBatch &batch) {
  if (g_handIntroFrame < kIntroWallDropFrame) {
    return;
  }
  const u8 sum = g_game.diceSum();
  const u8 breakSeat =
      static_cast<u8>((g_game.dealerSeat() + sum - 1u) & 3u);
  const u8 breakRelSeat =
      static_cast<u8>((breakSeat + 4u - g_localSeat) & 3u);
  const u8 breakSide = static_cast<u8>((4u - breakRelSeat) & 3u);
  const u8 breakTablePos = static_cast<u8>(breakSide * 17u + sum);
  const bool inIntro = (g_handIntroFrame < kIntroDone);
  const u8 dealtTiles = inIntro ? introDealtTiles() : 0u;
  const u8 revDora =
      (g_handIntroFrame >= kIntroDoraFlipFrame) ? g_game.revealedDoraCount()
                                                : 0u;

  for (u8 side = 0u; side < 4u; ++side) {
    const u8 sideSeat =
        (side == 0u) ? g_localSeat
                     : static_cast<u8>((g_localSeat + 4u - side) & 3u);
    if (side != 0u && g_game.player(sideSeat).openRiichi) {
      continue;
    }
    for (u8 pos = 0u; pos < 17u; ++pos) {
      const u8 tablePos = static_cast<u8>(side * 17u + pos);
      u8 sIdx = static_cast<u8>(tablePos + 68u - breakTablePos);
      if (sIdx >= 68u) {
        sIdx = static_cast<u8>(sIdx - 68u);
      }
      const u8 h = inIntro ? introWallStackHeight(sIdx, dealtTiles)
                           : g_game.wallStackHeight(sIdx);
      if (h > 0u) {
        const bool flipped =
            (h >= 2u && revDora > 0u && sIdx <= 65u &&
             sIdx > static_cast<u8>(65u - revDora));
        drawWallStack(batch, side, pos, h, g_game.isDeadWallStack(sIdx),
                      flipped);
      }
    }
  }
}

struct PondDrawItem {
  int16_t x = 0;
  int16_t y = 0;
  u8 tileId = kInvalidTile;
  u8 row = 0u;
  bool upright = true;
  bool tsumogiri = false;
};

void drawPondTile(GameObjBatch &batch, int16_t x, int16_t y, u8 tileId,
                  bool upright, u8 pal, bool flip180 = false) {
  if constexpr (kUseLargeDiscardPonds) {
    if (upright) {
      drawPondUpright(batch, x, y, tileId, 5u, pal, flip180);
    } else {
      drawPondRotated(batch, x, y, tileId, 5u, pal, flip180);
    }
    if (isHandTileDora(tileId)) {
      drawPondDoraGlint(batch, x, y, upright, 5u, flip180);
    }
  } else {
    const cps2::SpriteFlip flip =
        flip180 ? cps2::SpriteFlip::XY : cps2::SpriteFlip::None;
    drawSmallTileWithGlint(batch, x, y, tileId, upright, pal, 5u, flip);
  }
}

void drawPondLastMarker(GameObjBatch &batch, int16_t x, int16_t y,
                        bool lastRot) {
  if constexpr (kUseLargeDiscardPonds) {
    if (lastRot) {
      drawPondLastDiscRot(batch, x, y, 5u);
    } else {
      drawPondLastDiscUp(batch, x, y, 5u);
    }
  } else {
    batch.draw(x, y,
               TILES_FIRST_TILE + (lastRot ? kSprLastDiscRot : kSprLastDiscUp),
               0u, 5u);
  }
}

void drawBottomPond(GameObjBatch &batch, const PlayerState &p, bool isLastSeat,
                    u8 selectedKind) {
  constexpr int16_t kStartX = kUseLargeDiscardPonds ? 149 : 152;
  constexpr int16_t kStartY = kUseLargeDiscardPonds ? 111 : 118;
  constexpr int16_t kRowStep = kUseLargeDiscardPonds ? 19 : 14;
  constexpr int16_t kRotDy = kUseLargeDiscardPonds ? 5 : 2;
  constexpr int16_t kRotStep = kUseLargeDiscardPonds ? 19 : 16;
  constexpr int16_t kUpStep = kUseLargeDiscardPonds ? 14 : 13;

  u8 col = 0u;
  u8 row = 0u;
  int16_t curX = kStartX;
  int16_t lastX = -1;
  int16_t lastY = -1;
  bool lastRot = false;
  for (u8 i = 0u; i < p.discardCount; ++i) {
    if (p.discards[i].called) {
      continue;
    }
    const bool rot = p.discards[i].riichiDeclare;
    const int16_t dx = curX;
    const int16_t dy =
        static_cast<int16_t>(kStartY + row * kRowStep + (rot ? kRotDy : 0));
    const u8 pal = poolTilePalette(
        selectedKind, riichi::tileKind(p.discards[i].tileId),
        p.discards[i].tsumogiri);
    drawPondTile(batch, dx, dy, p.discards[i].tileId, !rot, pal, rot);
    lastX = dx;
    lastY = dy;
    lastRot = rot;
    curX = static_cast<int16_t>(curX + (rot ? kRotStep : kUpStep));
    if (++col == 6u && row < 2u) {
      col = 0u;
      ++row;
      curX = kStartX;
    }
  }
  if (isLastSeat && lastX >= 0) {
    drawPondLastMarker(batch, lastX, lastY, lastRot);
  }
  if (p.riichi) {
    drawRiichiStickH(batch, 176, kUseLargeDiscardPonds ? 100 : 106, 5u);
  }
}

constexpr int16_t kTopPondStartX = 219;
constexpr int16_t kTopPondStartY = kUseLargeDiscardPonds ? 45 : 42;
constexpr int16_t kTopPondRowStep = kUseLargeDiscardPonds ? 19 : 14;
constexpr int16_t kTopPondRotDx = kUseLargeDiscardPonds ? 5 : 3;
constexpr int16_t kTopPondRotDy = kUseLargeDiscardPonds ? 0 : 2;
constexpr int16_t kTopPondRotStep = kUseLargeDiscardPonds ? 19 : 16;
constexpr int16_t kTopPondUpStep = kUseLargeDiscardPonds ? 14 : 13;

void drawTopPond(GameObjBatch &batch, const PlayerState &p, bool isLastSeat,
                 u8 selectedKind) {
  PondDrawItem items[kMaxDiscardsPerPlayer]{};
  u8 count = 0u;
  u8 col = 0u;
  u8 row = 0u;
  int16_t curX = kTopPondStartX;
  int16_t lastX = -1;
  int16_t lastY = -1;
  bool lastRot = false;
  for (u8 i = 0u; i < p.discardCount; ++i) {
    if (p.discards[i].called) {
      continue;
    }
    const bool rot = p.discards[i].riichiDeclare;
    const int16_t dx = static_cast<int16_t>(curX - (rot ? kTopPondRotDx : 0));
    const int16_t dy = static_cast<int16_t>(
        kTopPondStartY - row * kTopPondRowStep + (rot ? kTopPondRotDy : 0));
    if (count < kMaxDiscardsPerPlayer) {
      items[count++] = PondDrawItem{dx, dy, p.discards[i].tileId, row, !rot,
                                    p.discards[i].tsumogiri};
    }
    lastX = dx;
    lastY = dy;
    lastRot = rot;
    curX = static_cast<int16_t>(curX - (rot ? kTopPondRotStep : kTopPondUpStep));
    if (++col == 6u && row < 2u) {
      col = 0u;
      ++row;
      curX = kTopPondStartX;
    }
  }
  for (int r = 2; r >= 0; --r) {
    for (u8 idx = 0u; idx < count; ++idx) {
      if (items[idx].row != static_cast<u8>(r)) {
        continue;
      }
      const u8 pal = poolTilePalette(
          selectedKind, riichi::tileKind(items[idx].tileId),
          items[idx].tsumogiri);
      drawPondTile(batch, items[idx].x, items[idx].y, items[idx].tileId,
                   items[idx].upright, pal, items[idx].upright);
    }
  }
  if (isLastSeat && lastX >= 0) {
    drawPondLastMarker(batch, lastX, lastY, lastRot);
  }
  if (p.riichi) {
    drawRiichiStickH(batch, 176, kUseLargeDiscardPonds ? 59 : 52, 5u);
  }
}

void drawLeftPond(GameObjBatch &batch, const PlayerState &p, bool isLastSeat,
                  u8 selectedKind) {
  constexpr int16_t kStartX = kUseLargeDiscardPonds ? 85 : 90;
  constexpr int16_t kStartY = kUseLargeDiscardPonds ? 46 : 56;
  constexpr int16_t kColStep = kUseLargeDiscardPonds ? 19 : 16;
  constexpr int16_t kUpDx = 0;
  constexpr int16_t kUpStep = kUseLargeDiscardPonds ? 19 : 15;
  constexpr int16_t kRotStep = kUseLargeDiscardPonds ? 14 : 11;

  u8 col = 0u;
  u8 row = 0u;
  int16_t curY = kStartY;
  int16_t lastX = -1;
  int16_t lastY = -1;
  bool lastRot = true;
  for (u8 i = 0u; i < p.discardCount; ++i) {
    if (p.discards[i].called) {
      continue;
    }
    const bool upright = p.discards[i].riichiDeclare;
    const int16_t dx =
        static_cast<int16_t>(kStartX - row * kColStep + (upright ? kUpDx : 0));
    const int16_t dy = curY;
    const u8 pal = poolTilePalette(
        selectedKind, riichi::tileKind(p.discards[i].tileId),
        p.discards[i].tsumogiri);
    drawPondTile(batch, dx, dy, p.discards[i].tileId, upright, pal, false);
    lastX = dx;
    lastY = dy;
    lastRot = !upright;
    curY = static_cast<int16_t>(curY + (upright ? kUpStep : kRotStep));
    if (++col == 6u && row < 2u) {
      col = 0u;
      ++row;
      curY = kStartY;
    }
  }
  if (isLastSeat && lastX >= 0) {
    drawPondLastMarker(batch, lastX, lastY, lastRot);
  }
  if (p.riichi) {
    drawRiichiStickV(batch, 100, 72, 5u);
  }
}

constexpr int16_t kRightPondStartX = kUseLargeDiscardPonds ? 279 : 278;
constexpr int16_t kRightPondStartY = kUseLargeDiscardPonds ? 130 : 111;
constexpr int16_t kRightPondColStep = kUseLargeDiscardPonds ? 19 : 16;
constexpr int16_t kRightPondUpDx = kUseLargeDiscardPonds ? 5 : 0;
constexpr int16_t kRightPondUpOffset = kUseLargeDiscardPonds ? 19 : 4;
constexpr int16_t kRightPondRotOffset = kUseLargeDiscardPonds ? 14 : 0;
constexpr int16_t kRightPondUpStep = kUseLargeDiscardPonds ? 19 : 15;
constexpr int16_t kRightPondRotStep = kUseLargeDiscardPonds ? 14 : 11;

void drawRightPond(GameObjBatch &batch, const PlayerState &p, bool isLastSeat,
                   u8 selectedKind) {
  PondDrawItem items[kMaxDiscardsPerPlayer]{};
  u8 count = 0u;
  u8 col = 0u;
  u8 row = 0u;
  int16_t botY = kRightPondStartY;
  int16_t lastX = -1;
  int16_t lastY = -1;
  bool lastRot = true;
  for (u8 i = 0u; i < p.discardCount; ++i) {
    if (p.discards[i].called) {
      continue;
    }
    const bool upright = p.discards[i].riichiDeclare;
    const int16_t dx = static_cast<int16_t>(
        kRightPondStartX + row * kRightPondColStep +
        (upright ? kRightPondUpDx : 0));
    const int16_t dy = static_cast<int16_t>(
        botY - (upright ? kRightPondUpOffset : kRightPondRotOffset));
    if (count < kMaxDiscardsPerPlayer) {
      items[count++] = PondDrawItem{dx, dy, p.discards[i].tileId, row, upright,
                                    p.discards[i].tsumogiri};
    }
    lastX = dx;
    lastY = dy;
    lastRot = !upright;
    botY = static_cast<int16_t>(
        botY - (upright ? kRightPondUpStep : kRightPondRotStep));
    if (++col == 6u && row < 2u) {
      col = 0u;
      ++row;
      botY = kRightPondStartY;
    }
  }
  for (int idx = static_cast<int>(count) - 1; idx >= 0; --idx) {
    const PondDrawItem &it = items[idx];
    const u8 pal =
        poolTilePalette(selectedKind, riichi::tileKind(it.tileId), it.tsumogiri);
    drawPondTile(batch, it.x, it.y, it.tileId, it.upright, pal, true);
  }
  if (isLastSeat && lastX >= 0) {
    drawPondLastMarker(batch, lastX, lastY, lastRot);
  }
  if (p.riichi) {
    drawRiichiStickV(batch, 267, 72, 5u);
  }
}

void drawTopMelds(GameObjBatch &batch, const PlayerState &p2, u8 selectedKind) {
  int16_t vx = 10;
  int16_t my = 10;
  for (u8 m = 0u; m < p2.meldCount; ++m) {
    const OrderedMeld om = orderMeldForDisplay(p2.melds[m]);
    const cps2::SpriteFlip sideFlip =
        (p2.melds[m].fromRelative == 3u) ? cps2::SpriteFlip::None
                                         : cps2::SpriteFlip::XY;
    int16_t meldW = 1;
    for (u8 t = 0u; t < om.count; ++t) {
      meldW = static_cast<int16_t>(meldW + (om.sideways[t] ? 15 : 13));
    }
    if (m > 0u && vx + meldW > 144) {
      vx = 24;
      my = 28;
    }
    for (int t = static_cast<int>(om.count) - 1; t >= 0; --t) {
      const u8 idx = static_cast<u8>(t);
      if (om.faceDown[idx]) {
        batch.draw(static_cast<int16_t>(vx - 1), my,
                   TILES_FIRST_TILE + kSprUprightBase + kSprBackOff, 0u, 5u, 1u,
                   1u, cps2::SpriteFlip::XY);
        vx = static_cast<int16_t>(vx + 13);
        continue;
      }
      const u8 pal =
          poolTilePalette(selectedKind, riichi::tileKind(om.tiles[idx]), false);
      if (om.sideways[idx]) {
        drawSmallTileWithGlint(batch, vx, static_cast<int16_t>(my - 2),
                               om.tiles[idx], false, pal, 5u, sideFlip);
        vx = static_cast<int16_t>(vx + 15);
      } else {
        drawSmallTileWithGlint(batch, static_cast<int16_t>(vx - 1), my,
                               om.tiles[idx], true, pal, 5u,
                               cps2::SpriteFlip::XY);
        vx = static_cast<int16_t>(vx + 13);
      }
    }
    vx = static_cast<int16_t>(vx + 3);
  }
}

void drawLeftMelds(GameObjBatch &batch, const PlayerState &p3,
                   u8 selectedKind) {
  int16_t colX = 25;
  int16_t botEdge = 170;
  for (u8 m = 0u; m < p3.meldCount; ++m) {
    const OrderedMeld om = orderMeldForDisplay(p3.melds[m]);
    const cps2::SpriteFlip sideFlip =
        (p3.melds[m].fromRelative == 3u) ? cps2::SpriteFlip::None
                                         : cps2::SpriteFlip::XY;
    int16_t meldH = 1;
    for (u8 t = 0u; t < om.count; ++t) {
      meldH = static_cast<int16_t>(meldH + (om.sideways[t] ? 15 : 11));
    }
    int16_t vy = static_cast<int16_t>(botEdge - meldH);
    if (vy < 50 && colX == 25) {
      colX = 45;
      botEdge = 170;
      vy = static_cast<int16_t>(botEdge - meldH);
    }
    botEdge = static_cast<int16_t>(vy - 2);
    for (u8 t = 0u; t < om.count; ++t) {
      if (om.faceDown[t]) {
        batch.draw(colX, static_cast<int16_t>(vy - 2),
                   TILES_FIRST_TILE + kSprRotBase + kSprBackOff, 0u, 5u);
        vy = static_cast<int16_t>(vy + 11);
        continue;
      }
      const u8 pal =
          poolTilePalette(selectedKind, riichi::tileKind(om.tiles[t]), false);
      if (om.sideways[t]) {
        drawSmallTileWithGlint(batch, static_cast<int16_t>(colX - 1), vy,
                               om.tiles[t], true, pal, 5u, sideFlip);
        vy = static_cast<int16_t>(vy + 15);
      } else {
        drawSmallTileWithGlint(batch, colX, static_cast<int16_t>(vy - 2),
                               om.tiles[t], false, pal, 5u);
        vy = static_cast<int16_t>(vy + 11);
      }
    }
  }
}

void drawRightMelds(GameObjBatch &batch, const PlayerState &p1,
                    u8 selectedKind) {
  constexpr int16_t kColX = 342;
  int16_t vy = 33;
  for (u8 m = 0u; m < p1.meldCount; ++m) {
    const OrderedMeld om = orderMeldForDisplay(p1.melds[m]);
    const cps2::SpriteFlip sideFlip =
        (p1.melds[m].fromRelative == 3u) ? cps2::SpriteFlip::XY
                                         : cps2::SpriteFlip::None;
    for (int t = static_cast<int>(om.count) - 1; t >= 0; --t) {
      const u8 idx = static_cast<u8>(t);
      if (om.faceDown[idx]) {
        batch.draw(kColX, static_cast<int16_t>(vy - 2),
                   TILES_FIRST_TILE + kSprRotBase + kSprBackOff, 0u, 5u, 1u, 1u,
                   cps2::SpriteFlip::XY);
        vy = static_cast<int16_t>(vy + 11);
        continue;
      }
      const u8 pal =
          poolTilePalette(selectedKind, riichi::tileKind(om.tiles[idx]), false);
      if (om.sideways[idx]) {
        drawSmallTileWithGlint(batch, static_cast<int16_t>(kColX + 1), vy,
                               om.tiles[idx], true, pal, 5u, sideFlip);
        vy = static_cast<int16_t>(vy + 15);
      } else {
        drawSmallTileWithGlint(batch, kColX, static_cast<int16_t>(vy - 2),
                               om.tiles[idx], false, pal, 5u,
                               cps2::SpriteFlip::XY);
        vy = static_cast<int16_t>(vy + 11);
      }
    }
    vy = static_cast<int16_t>(vy + 2);
  }
}

bool isTileHighlightedForCall(const Action &hoveredCall, u8 callKanKind,
                               u8 tid) {
  if ((hoveredCall.type == ActionType::Chii ||
       hoveredCall.type == ActionType::Pon) &&
      (tid == hoveredCall.meldTileA || tid == hoveredCall.meldTileB)) {
    return true;
  }
  return callKanKind != kInvalidTile && riichi::tileKind(tid) == callKanKind;
}

int16_t computeHandTileY(bool highlight, bool offTurnBrowse,
                         bool riichiCand) {
  if (highlight) {
    return 187;
  }
  if (offTurnBrowse) {
    return 188;
  }
  if (riichiCand) {
    return 189;
  }
  return 191;
}

struct HandSlotDraw {
  int16_t x = 0;
  int16_t y = 0;
  u8 tileId = kInvalidTile;
  u8 pal = kObjPalNormal;
  bool highlight = false;
  bool offTurnBrowse = false;
  bool riichiCand = false;
  bool canB1 = false;
  bool canB3 = false;
};

void drawHandTilesPass(GameObjBatch &batch, const HandSlotDraw *slots,
                       u8 visCount, bool raisedPass, bool showDora) {
  for (u8 i = 0u; i < visCount; ++i) {
    const HandSlotDraw &s = slots[i];
    const bool isRaised = (s.highlight || s.offTurnBrowse);
    if (isRaised != raisedPass) {
      continue;
    }
    drawTallTile(batch, s.x, s.y, s.tileId, 7u, s.pal);
    if (showDora && isHandTileDora(s.tileId)) {
      drawTallDoraGlint(batch, s.x, s.y, s.pal);
    }
  }
}

void drawHandSelectorPass(GameObjBatch &batch, const HandSlotDraw *slots,
                          u8 visCount) {
  for (u8 i = 0u; i < visCount; ++i) {
    const HandSlotDraw &s = slots[i];
    if (s.riichiCand && !s.highlight) {
      drawTallRiichiCand(batch, s.x, s.y, 7u);
      const int16_t ax = static_cast<int16_t>(s.x + 4);
      if (!hudRow22Overlaps(ax, static_cast<int16_t>(ax + 8))) {
        batch.draw(ax, static_cast<int16_t>(s.y - 6),
                   TILES_FIRST_TILE + kSprRiichiArrow, 0u, 7u);
      }
    } else if (s.offTurnBrowse) {
      drawTallRiichiCand(batch, s.x, s.y, 7u);
    }
    if (s.highlight) {
      drawTallCursor(batch, s.x, s.y, 7u);
    }
    drawHandSlotKeyBadges(batch, s.x, s.y, s.canB1, s.canB3);
  }
}

void drawLocalHand(GameObjBatch &batch, const PlayerState &p0, bool myTurn,
                   bool myCall, u8 activeCursor, const Action &hoveredCall) {
  const bool lockedRiichi = (p0.riichi || p0.doubleRiichi);
  const bool tsumoAvail = myTurn && g_humanLegal.hasType(ActionType::Tsumo);
  const u8 callKanKind =
      (myCall && hoveredCall.type == ActionType::Daiminkan)
          ? riichi::tileKind(hoveredCall.tileId)
          : kInvalidTile;
  const int16_t handStartX = (p0.meldCount == 0u) ? static_cast<int16_t>(26)
                                                  : static_cast<int16_t>(8);

  const u8 visCount = introVisibleHandCount(p0.handCount);
  const bool inIntro = (g_handIntroFrame < kIntroDone);
  const bool showDrawnGap = (g_handIntroFrame >= kIntroDoraFlipFrame);
  HandSlotDraw slots[riichi::kMaxHandTiles]{};
  for (u8 i = 0u; i < visCount; ++i) {
    const u8 tid = p0.hand[i];
    const bool isDrawn = (showDrawnGap && p0.drawnTileId != kInvalidTile &&
                          i == static_cast<u8>(p0.handCount - 1u) &&
                          tid == p0.drawnTileId);
    const bool highlight =
        !inIntro &&
        ((myTurn && !g_kanSelectMode && i == activeCursor) ||
         (myCall && isTileHighlightedForCall(hoveredCall, callKanKind, tid)));
    const bool offTurnBrowse =
        !inIntro &&
        (!myTurn && !myCall && isSeatHuman(g_localSeat) && i == activeCursor);
    const bool riichiCand =
        !inIntro && (myTurn && g_riichiSelectMode && isLegalRiichiTile(tid));
    const bool legalDiscard =
        isActionLegal(g_humanLegal,
                      Action{.type = ActionType::Discard, .tileId = tid});
    const bool blockedTile =
        !inIntro && myTurn && !lockedRiichi && !g_riichiSelectMode &&
        !legalDiscard;
    const bool dimTile = (lockedRiichi && !isDrawn) || blockedTile ||
                         (!inIntro && myTurn && g_riichiSelectMode &&
                          !riichiCand);
    const bool canB1 =
        !inIntro && myTurn && !g_kanSelectMode && highlight && !dimTile;
    const bool canB3 = !inIntro && myTurn && !g_kanSelectMode && isDrawn &&
                       !g_riichiSelectMode && !tsumoAvail && legalDiscard;
    slots[i] = HandSlotDraw{
        static_cast<int16_t>(handStartX + i * 23 + (isDrawn ? 6 : 0)),
        computeHandTileY(highlight, offTurnBrowse, riichiCand),
        tid,
        dimTile ? kObjPalDimmed : kObjPalNormal,
        highlight,
        offTurnBrowse,
        riichiCand,
        canB1,
        canB3,
    };
  }

  drawHandTilesPass(batch, slots, visCount, false, !inIntro);
  drawHandTilesPass(batch, slots, visCount, true, !inIntro);
  if (!inIntro) {
    drawHandSelectorPass(batch, slots, visCount);
  }
}

void drawLocalMelds(GameObjBatch &batch, const PlayerState &p0,
                    u8 selectedKind) {
  int16_t rightEdge = 380;
  for (u8 m = 0u; m < p0.meldCount; ++m) {
    const OrderedMeld om = orderMeldForDisplay(p0.melds[m]);
    const cps2::SpriteFlip sideFlip =
        (p0.melds[m].fromRelative == 3u) ? cps2::SpriteFlip::XY
                                         : cps2::SpriteFlip::None;
    int16_t meldW = 1;
    for (u8 t = 0u; t < om.count; ++t) {
      meldW = static_cast<int16_t>(meldW + (om.sideways[t] ? 15 : 13));
    }
    int16_t vx = static_cast<int16_t>(rightEdge - meldW);
    for (u8 t = 0u; t < om.count; ++t) {
      if (om.faceDown[t]) {
        batch.draw(static_cast<int16_t>(vx - 1), 204,
                   TILES_FIRST_TILE + kSprUprightBase + kSprBackOff, 0u, 7u);
        vx = static_cast<int16_t>(vx + 13);
        continue;
      }
      const u8 pal =
          poolTilePalette(selectedKind, riichi::tileKind(om.tiles[t]), false);
      if (om.sideways[t]) {
        drawSmallTileWithGlint(batch, vx, 206, om.tiles[t], false, pal, 7u,
                               sideFlip);
        vx = static_cast<int16_t>(vx + 15);
      } else {
        drawSmallTileWithGlint(batch, static_cast<int16_t>(vx - 1), 204,
                               om.tiles[t], true, pal, 7u);
        vx = static_cast<int16_t>(vx + 13);
      }
    }
    rightEdge = static_cast<int16_t>(rightEdge - meldW - 4);
  }
}

u8 resolveActiveCursor(const PlayerState &p0, bool myTurn) {
  u8 activeCursor = g_handCursor;
  if (myTurn && (p0.riichi || p0.doubleRiichi) &&
      p0.drawnTileId != kInvalidTile) {
    for (u8 i = p0.handCount; i > 0u; --i) {
      if (p0.hand[i - 1u] == p0.drawnTileId) {
        activeCursor = static_cast<u8>(i - 1u);
        break;
      }
    }
  }
  if (p0.handCount > 0u && activeCursor >= p0.handCount) {
    activeCursor = static_cast<u8>(p0.handCount - 1u);
  }
  return activeCursor;
}

} // namespace

void rebuildSprites() {
  auto &batch = g_objBatch;
  batch.clear();

  if (g_screen == Screen::Title) {
    static constexpr u8 kKokushiTileIds[13] = {
        0u * 4u,  8u * 4u,  9u * 4u,  17u * 4u, 18u * 4u, 26u * 4u, 27u * 4u,
        28u * 4u, 29u * 4u, 30u * 4u, 31u * 4u, 32u * 4u, 33u * 4u,
    };
    for (u8 i = 0u; i < 13u; ++i) {
      const int16_t tx = static_cast<int16_t>(42 + i * 23);
      drawTallTile(batch, tx, 68, kKokushiTileIds[i], 7u, 0u);
      drawTallDoraGlint(batch, tx, 68, 0u);
    }
    return;
  }

  if (g_screen == Screen::TileViewer) {
    drawTileViewerSprites(batch);
    return;
  }

  if (g_screen == Screen::ResultTest) {
    drawResultTestSprites(batch);
    return;
  }

  if (g_screen == Screen::HandResult) {
    const HandResult &res = g_game.lastResult();
    if (res.winnerCount > 0u) {
      drawWinnerResultSprites(batch, res);
    } else {
      drawDrawResultSprites(batch, res);
    }
    return;
  }

  if (g_screen != Screen::Table) {
    return;
  }

  if (g_yakuHelpOpen) {
    drawYakuHelpSprites(batch);
    return;
  }

  const u8 sBot = g_localSeat;
  const u8 sRight = static_cast<u8>((g_localSeat + 1u) & 3u);
  const u8 sTop = static_cast<u8>((g_localSeat + 2u) & 3u);
  const u8 sLeft = static_cast<u8>((g_localSeat + 3u) & 3u);
  const PlayerState &p0 = g_game.player(sBot);
  const PlayerState &p1 = g_game.player(sRight);
  const PlayerState &p2 = g_game.player(sTop);
  const PlayerState &p3 = g_game.player(sLeft);

  const bool inIntro = (g_handIntroFrame < kIntroDone);
  const bool myTurn = !inIntro && (g_game.phase() == TurnPhase::PlayerAction &&
                                   isSeatHuman(sBot) &&
                                   g_game.activeSeat() == sBot &&
                                   !(g_linkedMode && g_slaveTurnSent));
  const bool myCall = !inIntro && localCallNeedsPrompt();
  const u8 activeCursor = resolveActiveCursor(p0, myTurn);
  const u8 selectedKind =
      (!inIntro && !myCall && isSeatHuman(sBot) && p0.handCount > 0u)
          ? riichi::tileKind(p0.hand[activeCursor])
          : kInvalidTile;

  drawDoraTraySprites(batch, selectedKind);
  drawTableWalls(batch);

  const u8 lastSeat = g_game.lastDiscardSeat();
  drawBottomPond(batch, p0, lastSeat == sBot, selectedKind);
  drawTopPond(batch, p2, lastSeat == sTop, selectedKind);
  drawLeftPond(batch, p3, lastSeat == sLeft, selectedKind);
  drawRightPond(batch, p1, lastSeat == sRight, selectedKind);

  drawTopMelds(batch, p2, selectedKind);
  drawLeftMelds(batch, p3, selectedKind);
  drawRightMelds(batch, p1, selectedKind);

  Action primaryCall{};
  if (myCall && g_callSubMenu == CallSubMenu::None) {
    CallSlot slots[kMaxCallSlots]{};
    const u8 cnt = buildCallSlots(g_humanLegal, CallSubMenu::None, slots);
    if (cnt > 0u && cnt <= 2u && !slots[0].opensSubMenu &&
        slots[0].action.type != ActionType::Pass) {
      primaryCall = slots[0].action;
    }
  }
  drawLocalHand(batch, p0, myTurn, myCall, activeCursor, primaryCall);
  drawLocalMelds(batch, p0, selectedKind);
  if (!inIntro) {
    drawOpenRiichiSprites(batch, sRight, sTop, sLeft, selectedKind);
    drawCallAndWaitSprites(batch, myTurn, myCall, primaryCall);
    drawHudButtons(batch);
  }
  drawDiceRollSprites(batch);
}

} // namespace app
