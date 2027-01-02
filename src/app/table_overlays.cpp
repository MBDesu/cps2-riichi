#include "table_overlays.h"

namespace app {
namespace {

void drawWinnerMeldRow(GameObjBatch &batch, const Meld *melds, u8 meldCount,
                       int16_t &x, int16_t uprightY, int16_t rotY,
                       int16_t meldGap) {
  for (u8 m = 0u; m < meldCount; ++m) {
    const OrderedMeld om = orderMeldForDisplay(melds[m]);
    const bool sideFlip180 = (melds[m].fromRelative == 3u);
    for (u8 t = 0u; t < om.count; ++t) {
      if (om.faceDown[t]) {
        drawPondUprightOff(batch, x, uprightY, kSprBackOff, 7u, 0u, false);
        x = static_cast<int16_t>(x + 14);
      } else if (om.sideways[t]) {
        drawPondRotated(batch, x, rotY, om.tiles[t], 7u, 0u, sideFlip180);
        if (isHandTileDora(om.tiles[t])) {
          drawPondDoraGlint(batch, x, rotY, false, 7u, sideFlip180);
        }
        x = static_cast<int16_t>(x + 19);
      } else {
        drawPondUpright(batch, x, uprightY, om.tiles[t], 7u, 0u, false);
        if (isHandTileDora(om.tiles[t])) {
          drawPondDoraGlint(batch, x, uprightY, true, 7u, false);
        }
        x = static_cast<int16_t>(x + 14);
      }
    }
    x = static_cast<int16_t>(x + meldGap);
  }
}

void drawViewerTileOffset(GameObjBatch &batch, int16_t x, int16_t y, u32 off,
                          u8 mode, u8 pal) {
  const bool showDora = (g_tileViewDora && off < kSprBackOff);
  if (mode == 0u) {
    const u32 idx = TILES_FIRST_TILE + kSprTallBase + ((off >> 3u) << 5u) +
                    ((off & 7u) << 1u);
    drawQuadSprite(batch, x, y, idx, 7u, pal);
    if (showDora) {
      drawTallDoraGlint(batch, x, y, pal);
    }
  } else if (mode == 1u) {
    const u32 idx =
        TILES_FIRST_TILE + kSprPondUpBase + ((off >> 4u) << 5u) + (off & 15u);
    batch.draw(x, static_cast<int16_t>(y + 6), idx, pal, 7u);
    batch.draw(x, static_cast<int16_t>(y + 22), idx + kSprSheetCols, pal, 7u);
    if (showDora) {
      drawPondDoraGlint(batch, x, static_cast<int16_t>(y + 6), true, 7u);
    }
  } else if (mode == 2u) {
    const u32 idx = TILES_FIRST_TILE + kSprPondRotBase + (off << 1u);
    batch.draw(x, static_cast<int16_t>(y + 8), idx, pal, 7u);
    batch.draw(static_cast<int16_t>(x + 16), static_cast<int16_t>(y + 8),
               idx + 1u, pal, 7u);
    if (showDora) {
      drawPondDoraGlint(batch, x, static_cast<int16_t>(y + 8), false, 7u);
    }
  } else if (mode == 3u) {
    batch.draw(x, static_cast<int16_t>(y + 8),
               TILES_FIRST_TILE + kSprUprightBase + off, pal, 7u);
    if (showDora) {
      drawSmallDoraGlint(batch, x, static_cast<int16_t>(y + 8), true, 7u, pal);
    }
  } else {
    batch.draw(x, static_cast<int16_t>(y + 8),
               TILES_FIRST_TILE + kSprRotBase + off, pal, 7u);
    if (showDora) {
      drawSmallDoraGlint(batch, x, static_cast<int16_t>(y + 8), false, 7u, pal);
    }
  }
}

u32 diceAnimSprite(u8 finalVal, u8 elapsed, u8 phaseOffset) {
  if (elapsed >= kIntroWallDropFrame) {
    const u8 face = (finalVal >= 1u && finalVal <= 6u)
                        ? static_cast<u8>(finalVal - 1u)
                        : 0u;
    return TILES_FIRST_TILE + kSprDiceBase + face;
  }
  const u8 tick = static_cast<u8>((elapsed >> 1u) + phaseOffset);
  if ((tick & 1u) == 0u) {
    return TILES_FIRST_TILE +
           (((tick >> 1u) & 1u) == 0u ? kSprDiceTumble0 : kSprDiceTumble1);
  }
  const u8 face = static_cast<u8>((tick + finalVal) % 6u);
  return TILES_FIRST_TILE + kSprDiceBase + face;
}

} // namespace

void drawTallDoraGlint(GameObjBatch &batch, int16_t x, int16_t y, u8 pal) {
  if (g_doraAnimStep < 1u || g_doraAnimStep > 4u) {
    return;
  }
  const u8 idx = static_cast<u8>(g_doraAnimStep - 1u);
  batch.draw(x, y,
             TILES_FIRST_TILE + kSprDoraGlint0 + (static_cast<u32>(idx) << 1u),
             pal, 7u, 2u, 2u);
}

void drawPondDoraGlint(GameObjBatch &batch, int16_t x, int16_t y, bool upright,
                       u8 prio, bool flip180) {
  if (g_doraAnimStep < 1u || g_doraAnimStep > 4u) {
    return;
  }
  const u8 idx = static_cast<u8>(g_doraAnimStep - 1u);
  const cps2::SpriteFlip flip =
      flip180 ? cps2::SpriteFlip::XY : cps2::SpriteFlip::None;
  if (upright) {
    batch.draw(static_cast<int16_t>(flip180 ? (x - 1) : x),
               static_cast<int16_t>(y + 2),
               TILES_FIRST_TILE + kSprDoraPondUpGlint0 + idx, 0u, prio, 1u, 1u,
               flip);
  } else {
    batch.draw(static_cast<int16_t>(x + 2),
               static_cast<int16_t>(flip180 ? (y - 1) : y),
               TILES_FIRST_TILE + kSprDoraPondRotGlint0 + idx, 0u, prio, 1u, 1u,
               flip);
  }
}

void drawSmallDoraGlint(GameObjBatch &batch, int16_t x, int16_t y, bool upright,
                        u8 prio, u8 pal, cps2::SpriteFlip flip) {
  if (g_doraAnimStep < 1u || g_doraAnimStep > 4u) {
    return;
  }
  const u8 idx = static_cast<u8>(g_doraAnimStep - 1u);
  const u32 base = upright ? kSprDoraSmallUpGlint0 : kSprDoraSmallRotGlint0;
  batch.draw(x, y, TILES_FIRST_TILE + base + idx, pal, prio, 1u, 1u, flip);
}

void drawSmallTileWithGlint(GameObjBatch &batch, int16_t x, int16_t y,
                            u8 tileId, bool upright, u8 pal, u8 prio,
                            cps2::SpriteFlip flip) {
  batch.draw(x, y, upright ? spriteUpright(tileId) : spriteRotated(tileId), pal,
             prio, 1u, 1u, flip);
  if (isHandTileDora(tileId)) {
    drawSmallDoraGlint(batch, x, y, upright, prio, 0u, flip);
  }
}

void drawWinnerResultSprites(GameObjBatch &batch, const HandResult &res) {
  const u8 wIdx =
      (g_resultWinnerIdx < res.winnerCount) ? g_resultWinnerIdx : 0u;
  const u8 ws = res.winners[wIdx].seat;
  const PlayerState &wp = g_game.player(ws);
  int16_t x = 12;
  for (u8 i = 0u; i < wp.handCount; ++i) {
    const bool isTsumoTile = (res.outcome == HandOutcome::Tsumo &&
                              i == static_cast<u8>(wp.handCount - 1u));
    if (isTsumoTile) {
      x = static_cast<int16_t>(x + 5);
    }
    drawTallTile(batch, x, 27, wp.hand[i], 7u);
    if (isHandTileDora(wp.hand[i])) {
      drawTallDoraGlint(batch, x, 27, 0u);
    }
    x = static_cast<int16_t>(x + 23);
  }
  if (res.outcome == HandOutcome::Ron &&
      g_game.pendingCallTileId() != kInvalidTile) {
    x = static_cast<int16_t>(x + 5);
    drawTallTile(batch, x, 27, g_game.pendingCallTileId(), 7u);
    if (isHandTileDora(g_game.pendingCallTileId())) {
      drawTallDoraGlint(batch, x, 27, 0u);
    }
    x = static_cast<int16_t>(x + 23);
  }
  x = static_cast<int16_t>(x + 6);
  drawWinnerMeldRow(batch, wp.melds.data(), wp.meldCount, x, 39, 44, 5);

  const bool showUra = (wp.riichi || wp.doubleRiichi);
  for (u8 i = 0u; i < 5u; ++i) {
    const int16_t dx = static_cast<int16_t>(208 + i * 16);
    const u32 doraOff = (i < g_game.revealedDoraCount())
                            ? static_cast<u32>(g_game.doraIndicatorKind(i))
                            : kSprBackOff;
    drawPondUprightOff(batch, dx, 74, doraOff, 7u);

    const u32 uraOff = (showUra && i < g_game.revealedDoraCount())
                           ? static_cast<u32>(g_game.uraDoraIndicatorKind(i))
                           : kSprBackOff;
    drawPondUprightOff(batch, dx, 105, uraOff, 7u);
  }
  if (g_resultScoreShown && wIdx == 0u &&
      (res.honbaPaid > 0u || res.riichiSticksWon > 0u)) {
    int16_t by = 76;
    if (res.riichiSticksWon > 0u) {
      batch.draw(304, by, TILES_FIRST_TILE + kSprTenbou1000, 0u, 7u);
      by = 108;
    }
    if (res.honbaPaid > 0u) {
      batch.draw(304, by, TILES_FIRST_TILE + kSprTenbou100, 0u, 7u);
    }
  }
}

void drawDrawResultSprites(GameObjBatch &batch, const HandResult &res) {
  for (u8 i = 0u; i < 5u; ++i) {
    const int16_t dx = static_cast<int16_t>(296 + i * 16);
    const u32 doraOff = (i < g_game.revealedDoraCount())
                            ? static_cast<u32>(g_game.doraIndicatorKind(i))
                            : kSprBackOff;
    drawPondUprightOff(batch, dx, 16, doraOff, 7u);
  }
  if (res.outcome != HandOutcome::ExhaustiveDraw &&
      res.outcome != HandOutcome::NagashiMangan) {
    return;
  }
  int16_t rowY[kNumPlayers]{};
  u8 rowSeat[kNumPlayers]{};
  u8 shownTenpai = 0u;
  int16_t waitColX = 296;
  for (u8 s = 0u; s < kNumPlayers; ++s) {
    if (!res.tenpaiAtDraw[s]) {
      continue;
    }
    const PlayerState &tp = g_game.player(s);
    const int16_t hy = static_cast<int16_t>(52 + shownTenpai * 24);
    int16_t hx = 64;
    for (u8 i = 0u; i < tp.handCount; ++i) {
      drawPondUpright(batch, hx, hy, tp.hand[i], 7u);
      if (isHandTileDora(tp.hand[i])) {
        drawPondDoraGlint(batch, hx, hy, true, 7u);
      }
      hx = static_cast<int16_t>(hx + 14);
    }
    hx = static_cast<int16_t>(hx + 4);
    drawWinnerMeldRow(batch, tp.melds.data(), tp.meldCount, hx, hy,
                      static_cast<int16_t>(hy + 5), 4);
    if (hx + 4 > waitColX) {
      waitColX = static_cast<int16_t>(hx + 4);
    }
    rowSeat[shownTenpai] = s;
    rowY[shownTenpai] = hy;
    ++shownTenpai;
  }
  for (u8 r = 0u; r < shownTenpai; ++r) {
    const PlayerState &tp = g_game.player(rowSeat[r]);
    int16_t wx = waitColX;
    u8 drawnW = 0u;
    for (u8 k = 0u; k < kNumTileKinds && drawnW < 6u && wx <= 368; ++k) {
      if (!riichi::waitMaskHas(tp.waitMask, k)) {
        continue;
      }
      drawPondUprightOff(batch, wx, rowY[r], static_cast<u32>(k), 7u);
      wx = static_cast<int16_t>(wx + 14);
      ++drawnW;
    }
  }
}

void drawTileViewerSprites(GameObjBatch &batch) {
  static constexpr u8 kRows[4][10] = {
      {0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 34u},
      {9u, 10u, 11u, 12u, 13u, 14u, 15u, 16u, 17u, 35u},
      {18u, 19u, 20u, 21u, 22u, 23u, 24u, 25u, 26u, 36u},
      {27u, 28u, 29u, 30u, 31u, 32u, 33u, 37u, 0xffu, 0xffu},
  };
  const u8 mode = (g_tileViewMode < 5u) ? g_tileViewMode : 0u;
  const u8 pal = (g_tileViewPal < 4u) ? g_tileViewPal : 0u;
  const int16_t stepX = (mode == 0u) ? static_cast<int16_t>(26)
                                     : static_cast<int16_t>(24);

  for (u8 r = 0u; r < 4u; ++r) {
    const int16_t y = static_cast<int16_t>(40 + static_cast<int>(r) * 40);
    int16_t x = 56;
    for (u8 c = 0u; c < 10u; ++c) {
      const u8 off = kRows[r][c];
      if (off == 0xffu) {
        break;
      }
      if ((r < 3u && c == 9u) || (r == 3u && (c == 4u || c == 7u))) {
        x = static_cast<int16_t>(x + 8);
      }
      drawViewerTileOffset(batch, x, y, off, mode, pal);
      x = static_cast<int16_t>(x + stepX);
    }
  }
}

static void drawCompassMiniDice(GameObjBatch &batch) {
  const u8 dieA = g_game.dieA();
  const u8 dieB = g_game.dieB();
  const u32 sprA =
      TILES_FIRST_TILE + kSprMiniDiceBase + ((dieA >= 1u && dieA <= 6u) ? (dieA - 1u) : 0u);
  const u32 sprB =
      TILES_FIRST_TILE + kSprMiniDiceBase + ((dieB >= 1u && dieB <= 6u) ? (dieB - 1u) : 0u);
  static constexpr int16_t kCornerPos[4][2] = {
      {246, 98}, // bottom-right corner
      {246, 69}, // top-right corner
      {118, 69}, // top-left corner
      {118, 98}, // bottom-left corner
  };
  const u8 relDealer =
      static_cast<u8>((g_game.dealerSeat() + 4u - g_localSeat) & 3u);
  const int16_t x = kCornerPos[relDealer][0];
  const int16_t y = kCornerPos[relDealer][1];
  batch.draw(x, y, sprA, 0u, 5u);
  batch.draw(static_cast<int16_t>(x + 11), y, sprB, 0u, 5u);
}

void drawDiceRollSprites(GameObjBatch &batch) {
  if (g_handIntroFrame >= kIntroDoraFlipFrame) {
    drawCompassMiniDice(batch);
    return;
  }
  static constexpr u8 kEase32[kIntroWallDropFrame + 1u] = {
      0u,  3u,  6u,  9u,  12u, 14u, 17u, 19u, 21u, 23u, 24u, 26u, 27u, 28u,
      29u, 30u, 30u, 31u, 31u, 31u, 32u, 32u, 32u, 32u, 32u, 32u, 32u,
  };
  static constexpr int16_t kBounceY[kIntroWallDropFrame + 1u] = {
      0,  -4, -7, -9, -10, -9, -7, -4, -1, 0, -4, -6, -7, -6,
      -4, -2, 0,  -2, -3,  -3, -2, -1, 0,  0, 0,  0,  0,
  };

  const u8 elapsed = (g_handIntroFrame < kIntroWallDropFrame)
                         ? static_cast<u8>(g_handIntroFrame)
                         : static_cast<u8>(kIntroWallDropFrame);
  const u8 t = elapsed;
  const int16_t ease = static_cast<int16_t>(kEase32[t]);
  const int16_t hopA = kBounceY[t];
  const u8 tB = (t >= 2u) ? static_cast<u8>(t - 2u) : 0u;
  const int16_t hopB = kBounceY[tB];

  const u8 dieA = g_game.dieA();
  const u8 dieB = g_game.dieB();
  const int16_t jx = static_cast<int16_t>(((dieA + dieB) & 3u) * 2 - 3);
  const int16_t jy = static_cast<int16_t>(((dieA ^ dieB) & 3u) * 2 - 3);

  struct DieTrack {
    int16_t sx;
    int16_t sy;
    int16_t ex;
    int16_t ey;
  };
  static constexpr DieTrack kTracks[4][2] = {
      {{164, 174, 174, 128}, {204, 178, 196, 134}},
      {{340, 66, 290, 76}, {344, 104, 298, 96}},
      {{164, 10, 174, 42}, {204, 8, 196, 36}},
      {{34, 66, 76, 76}, {38, 104, 84, 96}},
  };
  const u8 relDealer =
      static_cast<u8>((g_game.dealerSeat() + 4u - g_localSeat) & 3u);
  const DieTrack &trA = kTracks[relDealer][0];
  const DieTrack &trB = kTracks[relDealer][1];

  const int16_t ax =
      static_cast<int16_t>(trA.sx + (((trA.ex + jx - trA.sx) * ease) >> 5));
  const int16_t ay = static_cast<int16_t>(
      trA.sy + (((trA.ey + jy - trA.sy) * ease) >> 5) + hopA);
  const int16_t bx =
      static_cast<int16_t>(trB.sx + (((trB.ex - jx - trB.sx) * ease) >> 5));
  const int16_t by = static_cast<int16_t>(
      trB.sy + (((trB.ey - jy - trB.sy) * ease) >> 5) + hopB);

  batch.draw(ax, ay, diceAnimSprite(dieA, elapsed, 0u), 0u, 7u);
  batch.draw(bx, by, diceAnimSprite(dieB, elapsed, 2u), 0u, 7u);
}

static bool playerHasVisibleDora(const PlayerState &p, bool showHand) {
  if (showHand) {
    for (u8 i = 0u; i < p.handCount; ++i) {
      if (isHandTileDora(p.hand[i])) {
        return true;
      }
    }
  }
  for (u8 i = 0u; i < p.discardCount; ++i) {
    if (!p.discards[i].called && isHandTileDora(p.discards[i].tileId)) {
      return true;
    }
  }
  for (u8 m = 0u; m < p.meldCount; ++m) {
    const Meld &meld = p.melds[m];
    for (u8 t = 0u; t < meld.tileCount; ++t) {
      if (isHandTileDora(meld.tiles[t])) {
        return true;
      }
    }
  }
  return false;
}

void tickDoraAnim() {
  if (!advanceDoraAnimStep()) {
    return;
  }
  for (u8 s = 0u; s < kNumPlayers; ++s) {
    const PlayerState &p = g_game.player(s);
    if (playerHasVisibleDora(p, s == g_localSeat || p.openRiichi)) {
      g_spritesDirty = true;
      return;
    }
  }
}

namespace {

struct OpenRiichiHandLayout {
  int16_t x0 = 0;
  int16_t y0 = 0;
  int16_t dx = 0;
  int16_t dy = 0;
  bool upright = false;
  cps2::SpriteFlip flip = cps2::SpriteFlip::None;
};

void drawOpenRiichiHand(GameObjBatch &batch, const PlayerState &p,
                        const OpenRiichiHandLayout &lay, u8 selectedKind) {
  if (!p.openRiichi) {
    return;
  }
  for (u8 i = 0u; i < p.handCount; ++i) {
    const u8 tid = p.hand[i];
    const u8 pal =
        (selectedKind != kInvalidTile && riichi::tileKind(tid) == selectedKind)
            ? kObjPalHighlight
            : kObjPalNormal;
    drawSmallTileWithGlint(batch, static_cast<int16_t>(lay.x0 + i * lay.dx),
                           static_cast<int16_t>(lay.y0 + i * lay.dy), tid,
                           lay.upright, pal, 6u, lay.flip);
  }
}

} // namespace

void drawOpenRiichiSprites(GameObjBatch &batch, u8 sRight, u8 sTop, u8 sLeft,
                           u8 selectedKind) {
  drawOpenRiichiHand(batch, g_game.player(sTop),
                     {107, 0, 13, 0, true, cps2::SpriteFlip::XY}, selectedKind);
  drawOpenRiichiHand(batch, g_game.player(sLeft),
                     {6, 24, 0, 11, false, cps2::SpriteFlip::None},
                     selectedKind);
  drawOpenRiichiHand(batch, g_game.player(sRight),
                     {362, 30, 0, 11, false, cps2::SpriteFlip::XY},
                     selectedKind);

  const WaitMask oppOpen = computeOpponentOpenWaits(g_localSeat);
  if (oppOpen == 0u) {
    return;
  }
  const TileCounts vis = g_game.visibleCountsFor(g_localSeat);
  u8 drawn = 0u;
  for (u8 k = 0u; k < kNumTileKinds && drawn < 6u; ++k) {
    if (!riichi::waitMaskHas(oppOpen, k)) {
      continue;
    }
    u8 wPal = (vis[k] >= 4u) ? kObjPalDimmed : kObjPalNormal;
    if (selectedKind != kInvalidTile && k == selectedKind) {
      wPal = kObjPalHighlight;
    }
    drawPondUprightOff(batch, static_cast<int16_t>(48 + drawn * 14), 144,
                       static_cast<u32>(k), 6u, wPal, false);
    ++drawn;
  }
}

bool hudRow22Overlaps(int16_t px0, int16_t px1) {
  for (u8 i = 0u; i < g_hudButtonCount; ++i) {
    if (g_hudButtons[i].row != cps2::kScr1Top + 22) {
      continue;
    }
    const int16_t bx0 =
        static_cast<int16_t>((g_hudButtons[i].col - cps2::kScr1Left) * 8 - 3);
    const int16_t bx1 = static_cast<int16_t>(
        bx0 + static_cast<int16_t>(g_hudButtons[i].totalCols) * 8 + 6);
    if (px0 < bx1 && px1 > bx0) {
      return true;
    }
  }
  return false;
}

void drawHandSlotKeyBadges(GameObjBatch &batch, int16_t x, int16_t y,
                           bool canB1, bool canB3) {
  if (!canB1 && !canB3) {
    return;
  }
  const int16_t ky = static_cast<int16_t>(y - 16);
  const int16_t b1x = static_cast<int16_t>(canB3 ? (x - 4) : (x + 4));
  const int16_t b3x = static_cast<int16_t>(canB1 ? (x + 11) : (x + 4));
  if (canB1 && !hudRow22Overlaps(b1x, static_cast<int16_t>(b1x + 16))) {
    batch.draw(b1x, ky, TILES_FIRST_TILE + kSprMiniKeyB1, kObjPalBtnGold, 7u);
  }
  if (canB3 && !hudRow22Overlaps(b3x, static_cast<int16_t>(b3x + 16))) {
    batch.draw(b3x, ky, TILES_FIRST_TILE + kSprMiniKeyB3, kObjPalBtnSlate, 7u);
  }
}

static void drawHudButtonPill(GameObjBatch &batch, const HudButton &btn) {
  const int16_t textX =
      static_cast<int16_t>((btn.col - cps2::kScr1Left) * 8);
  const int16_t textY =
      static_cast<int16_t>((btn.row - cps2::kScr1Top) * 8);
  const int16_t px0 = static_cast<int16_t>(textX - 3);
  const int16_t px1 =
      static_cast<int16_t>(textX + static_cast<int16_t>(btn.totalCols) * 8 + 3);
  const int16_t py = static_cast<int16_t>(textY - 3);
  const u8 pal = btn.pal;

  const u32 midSpr =
      TILES_FIRST_TILE + (btn.selected ? kSprBtnSelMid : kSprBtnMid);
  const u32 rightSpr =
      TILES_FIRST_TILE + (btn.selected ? kSprBtnSelRight : kSprBtnRight);
  const int16_t rightX = static_cast<int16_t>(px1 - 16);

  int16_t fillStart = static_cast<int16_t>(px0 + 16);
  if (btn.keyCols > 0u) {
    const u32 keyLeftSpr =
        TILES_FIRST_TILE + (btn.selected ? kSprBtnSelKeyLeft : kSprBtnKeyLeft);
    const u32 joinSpr =
        TILES_FIRST_TILE + (btn.selected ? kSprBtnSelKeyJoin : kSprBtnKeyJoin);
    const int16_t joinX =
        static_cast<int16_t>(textX + static_cast<int16_t>(btn.keyCols) * 8 - 5);
    batch.draw(px0, py, keyLeftSpr, pal, 5u);
    for (int16_t kx = static_cast<int16_t>(px0 + 16); kx < joinX;
         kx = static_cast<int16_t>(kx + 16)) {
      batch.draw(kx, py, TILES_FIRST_TILE + kSprBtnKeyMid, pal, 5u);
    }
    batch.draw(joinX, py, joinSpr, pal, 5u);
    fillStart = static_cast<int16_t>(joinX + 16);
  } else {
    const u32 leftSpr =
        TILES_FIRST_TILE + (btn.selected ? kSprBtnSelLeft : kSprBtnLeft);
    batch.draw(px0, py, leftSpr, pal, 5u);
  }

  for (int16_t x = fillStart; x < rightX; x = static_cast<int16_t>(x + 16)) {
    const int16_t drawX =
        (x > static_cast<int16_t>(rightX - 2)) ? static_cast<int16_t>(rightX - 2)
                                               : x;
    batch.draw(drawX, py, midSpr, pal, 5u);
  }
  batch.draw(rightX, py, rightSpr, pal, 5u);
}

static void drawSubMenuPairPreviews(GameObjBatch &batch) {
  CallSlot slots[kMaxCallSlots]{};
  const u8 slotCount = buildCallSlots(g_humanLegal, g_callSubMenu, slots);
  u8 btnIdx = 0u;
  for (u8 i = 0u; i < g_hudButtonCount && btnIdx < slotCount; ++i) {
    if (g_hudButtons[i].row != cps2::kScr1Top + 22) {
      continue;
    }
    const CallSlot &s = slots[btnIdx++];
    if (s.isBack) {
      continue;
    }
    u8 pair[2] = {s.action.meldTileA, s.action.meldTileB};
    riichi::sortAscending(pair, 2u);
    const int16_t textX =
        static_cast<int16_t>((g_hudButtons[i].col - cps2::kScr1Left) * 8);
    const int16_t pillW =
        static_cast<int16_t>(g_hudButtons[i].totalCols * 8);
    const int16_t px = static_cast<int16_t>(textX + (pillW - 29) / 2);
    drawPondUpright(batch, px, 151, pair[0], 6u, 0u, false);
    drawPondUpright(batch, static_cast<int16_t>(px + 14), 151, pair[1], 6u, 0u,
                    false);
  }
}

static void drawKanSelectTilePreviews(GameObjBatch &batch) {
  CallSlot slots[kMaxCallSlots]{};
  const u8 slotCount = buildKanSlots(g_humanLegal, slots);
  u8 btnIdx = 0u;
  for (u8 i = 0u; i < g_hudButtonCount && btnIdx < slotCount; ++i) {
    if (g_hudButtons[i].row != cps2::kScr1Top + 22) {
      continue;
    }
    const CallSlot &s = slots[btnIdx++];
    if (s.isBack) {
      continue;
    }
    const int16_t textX =
        static_cast<int16_t>((g_hudButtons[i].col - cps2::kScr1Left) * 8);
    const int16_t pillW =
        static_cast<int16_t>(g_hudButtons[i].totalCols * 8);
    const int16_t px = static_cast<int16_t>(textX + (pillW - 15) / 2);
    drawPondUprightOff(batch, px, 151, static_cast<u32>(s.action.tileId), 6u,
                       0u, false);
  }
}

static int16_t firstRow22ButtonCenterX() {
  for (u8 i = 0u; i < g_hudButtonCount; ++i) {
    if (g_hudButtons[i].row == cps2::kScr1Top + 22) {
      const int16_t textX =
          static_cast<int16_t>((g_hudButtons[i].col - cps2::kScr1Left) * 8);
      const int16_t pillW =
          static_cast<int16_t>(g_hudButtons[i].totalCols * 8);
      return static_cast<int16_t>(textX + pillW / 2);
    }
  }
  return 192;
}

static void drawTopCallPreview(GameObjBatch &batch, const Action &hoveredCall) {
  if (g_humanLegal.hasType(ActionType::Ron)) {
    // keep clear of the centered PASS: FURITEN warning pill on T+20
    drawPondUpright(batch, 96, 151, g_game.pendingCallTileId(), 7u, 0u, false);
    batch.draw(96, 151, TILES_FIRST_TILE + kSprPondLastUpBase, 0u, 7u);
    batch.draw(96, 167, TILES_FIRST_TILE + kSprPondLastUpBase + kSprSheetCols,
               0u, 7u);
    return;
  }
  const int16_t cx = firstRow22ButtonCenterX();
  if (hoveredCall.type == ActionType::Chii ||
      hoveredCall.type == ActionType::Pon) {
    u8 pair[2] = {hoveredCall.meldTileA, hoveredCall.meldTileB};
    riichi::sortAscending(pair, 2u);
    const int16_t x0 =
        riichi::maxVal<int16_t>(static_cast<int16_t>(cx - 24), 8);
    drawPondRotated(batch, x0, 156, hoveredCall.tileId, 7u, 0u, true);
    drawPondUpright(batch, static_cast<int16_t>(x0 + 19), 151, pair[0], 7u, 0u,
                    false);
    drawPondUpright(batch, static_cast<int16_t>(x0 + 33), 151, pair[1], 7u, 0u,
                    false);
  } else {
    const int16_t x0 = static_cast<int16_t>(cx - 8);
    drawPondUpright(batch, x0, 151, g_game.pendingCallTileId(), 7u, 0u, false);
    batch.draw(x0, 151, TILES_FIRST_TILE + kSprPondLastUpBase, 0u, 7u);
    batch.draw(x0, 167, TILES_FIRST_TILE + kSprPondLastUpBase + kSprSheetCols,
               0u, 7u);
  }
}

void drawCallAndWaitSprites(GameObjBatch &batch, bool myTurn, bool myCall,
                            const Action &hoveredCall) {
  if (myTurn && g_kanSelectMode) {
    drawKanSelectTilePreviews(batch);
    return;
  }
  if (myCall) {
    if (g_callSubMenu != CallSubMenu::None) {
      drawSubMenuPairPreviews(batch);
      return;
    }
    drawTopCallPreview(batch, hoveredCall);
  }

  bool waitFuriten = false;
  const WaitMask dispWaits = computeDisplayedWaits(myTurn, waitFuriten);
  if (dispWaits == 0u) {
    return;
  }
  const TileCounts vis = g_game.visibleCountsFor(g_localSeat);
  u8 drawnWaits = 0u;
  for (u8 k = 0u; k < kNumTileKinds && drawnWaits < 7u; ++k) {
    if (!riichi::waitMaskHas(dispWaits, k)) {
      continue;
    }
    const u8 wPal = (vis[k] >= 4u) ? 1u : 0u;
    drawPondUprightOff(batch, static_cast<int16_t>(240 + drawnWaits * 16), 144,
                       static_cast<u32>(k), 5u, wPal, false);
    ++drawnWaits;
  }
}

void drawHudButtons(GameObjBatch &batch) {
  for (u8 i = 0u; i < g_hudButtonCount; ++i) {
    drawHudButtonPill(batch, g_hudButtons[i]);
  }
}

void tickHandIntro() {
  if (g_handIntroFrame >= kIntroDone) {
    return;
  }
  const u16 f = g_handIntroFrame;
  ++g_handIntroFrame;

  if (f == 9u || f == 16u) {
    playSfx(SFX_CLACK_ID);
  } else if (f == kIntroWallDropFrame) {
    playSfx(SFX_MELD_PLACE_ID);
  } else if (f >= kIntroDealStartFrame && f < kIntroDoraFlipFrame) {
    u16 rem = static_cast<u16>(f - kIntroDealStartFrame);
    u8 step = 0u;
    while (rem >= kIntroDealStepFrames) {
      rem = static_cast<u16>(rem - kIntroDealStepFrames);
      ++step;
    }
    if (rem == 0u) {
      const u8 dealSeat =
          static_cast<u8>((g_game.dealerSeat() + (step & 3u)) & 3u);
      playSfx((dealSeat == g_localSeat) ? SFX_CLACK_ID : SFX_MOVE_ID);
      g_spritesDirty = true;
    }
  } else if (f == kIntroDoraFlipFrame) {
    playSfx(SFX_DORA_ID);
    g_spritesDirty = true;
  }

  if (f <= kIntroWallDropFrame) {
    g_spritesDirty = true;
  }
  if (g_handIntroFrame >= kIntroDone) {
    g_screenDirty = true;
  }
}

} // namespace app
