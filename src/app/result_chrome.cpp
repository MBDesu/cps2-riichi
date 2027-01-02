#include "result_chrome.h"
#include "table_overlays.h"
#include "voices.h"

namespace app {
namespace {

constexpr int kScr2Left = 4;
constexpr int kScr2Top = 1;
constexpr u8 kResultPalSlot = 1u;

// tile indices inside RESULT_BG_FIRST_TILE (16 cols x 17 rows)
constexpr u16 kTileHdrTop = 1u;
constexpr u16 kTileHdrBot = 2u;
constexpr u16 kTileRailTop = 3u;
constexpr u16 kTileRailTopStud = 4u;
constexpr u16 kTileRailMid = 5u;
constexpr u16 kTileRailBot = 6u;
constexpr u16 kTileRailBotStud = 7u;
constexpr u16 kTileVDivTop = 8u;
constexpr u16 kTileVDivMid = 9u;
constexpr u16 kTileVDivBot = 10u;
constexpr u16 kTileHDivLeft = 11u;
constexpr u16 kTileHDivMid = 12u;
constexpr u16 kTileCrossBadge = 13u;
constexpr u16 kTileBadgeTopMid = 14u;
constexpr u16 kTileBadgeTopRight = 15u;
constexpr u16 kTileBadgeBotLeft = 16u;
constexpr u16 kTileBadgeBotMid = 17u;
constexpr u16 kTileBadgeBotRight = 18u;
constexpr u16 kTileFooterTop = 19u;
constexpr u16 kTileCrossPlain = 20u;
constexpr u16 kTileHDivRight = 21u;
constexpr u16 kTileDrawHdrBot = 22u;

constexpr u16 kEmblemTileBase[5] = {32u, 80u, 128u, 176u, 224u};

constexpr u16 kSakuraTileBase = 8u; // 4x4 (128x128) macro-tile in wagara.png

struct TierTheme {
  u8 wagaraTile; // 1..7 single tile, or 0xffu for 4x4 Yakuman Sakura macro-tile
  u16 bg[3];     // Scroll3 indices 1..3
  u16 fg[14];    // Scroll2 indices 1..14
};

constexpr TierTheme kThemes[7] = {
    // 0: standard (seigaiha, jade)
    {
        1u,
        {cps2::rgb(0, 1, 1), cps2::rgb(0, 2, 2), cps2::rgb(1, 3, 2)},
        {
            cps2::rgb(0, 0, 0),   cps2::rgb(0, 1, 1),   cps2::rgb(0, 1, 1),
            cps2::rgb(0, 2, 1),   cps2::rgb(1, 3, 2),   cps2::rgb(2, 4, 3),
            cps2::rgb(7, 5, 1),   cps2::rgb(12, 10, 3), cps2::rgb(15, 15, 9),
            cps2::rgb(15, 15, 13), cps2::rgb(15, 14, 7), cps2::rgb(15, 12, 3),
            cps2::rgb(13, 8, 1),  cps2::rgb(10, 5, 0),
        },
    },
    // 1: mangan (asanoha, emerald)
    {
        2u,
        {cps2::rgb(0, 2, 1), cps2::rgb(1, 3, 2), cps2::rgb(1, 4, 2)},
        {
            cps2::rgb(0, 0, 0),   cps2::rgb(0, 1, 1),   cps2::rgb(0, 1, 1),
            cps2::rgb(1, 2, 1),   cps2::rgb(1, 3, 2),   cps2::rgb(2, 5, 4),
            cps2::rgb(9, 6, 1),   cps2::rgb(14, 12, 3), cps2::rgb(15, 15, 10),
            cps2::rgb(15, 15, 13), cps2::rgb(15, 14, 7), cps2::rgb(15, 12, 3),
            cps2::rgb(13, 8, 1),  cps2::rgb(10, 5, 0),
        },
    },
    // 2: haneman (yagasuri, blue)
    {
        5u,
        {cps2::rgb(0, 1, 2), cps2::rgb(1, 1, 3), cps2::rgb(1, 2, 4)},
        {
            cps2::rgb(0, 0, 1),   cps2::rgb(0, 0, 1),   cps2::rgb(0, 1, 2),
            cps2::rgb(1, 2, 4),   cps2::rgb(1, 3, 5),   cps2::rgb(2, 4, 7),
            cps2::rgb(4, 7, 11),  cps2::rgb(14, 12, 4), cps2::rgb(15, 15, 10),
            cps2::rgb(14, 15, 15), cps2::rgb(8, 14, 15), cps2::rgb(4, 11, 15),
            cps2::rgb(2, 7, 13),  cps2::rgb(1, 4, 10),
        },
    },
    // 3: baiman (kikkou, crimson)
    {
        3u,
        {cps2::rgb(2, 0, 1), cps2::rgb(3, 1, 1), cps2::rgb(4, 1, 2)},
        {
            cps2::rgb(1, 0, 0),   cps2::rgb(1, 0, 0),   cps2::rgb(2, 0, 1),
            cps2::rgb(3, 1, 1),   cps2::rgb(4, 1, 2),   cps2::rgb(6, 2, 2),
            cps2::rgb(11, 3, 3),  cps2::rgb(15, 13, 4), cps2::rgb(15, 15, 11),
            cps2::rgb(15, 15, 12), cps2::rgb(15, 10, 6), cps2::rgb(15, 4, 3),
            cps2::rgb(12, 2, 2),  cps2::rgb(8, 1, 1),
        },
    },
    // 4: sanbaiman (sayagata, violet)
    {
        4u,
        {cps2::rgb(1, 0, 2), cps2::rgb(2, 1, 3), cps2::rgb(3, 1, 5)},
        {
            cps2::rgb(0, 0, 1),   cps2::rgb(1, 0, 1),   cps2::rgb(1, 0, 2),
            cps2::rgb(3, 1, 4),   cps2::rgb(3, 2, 5),   cps2::rgb(5, 3, 7),
            cps2::rgb(9, 5, 12),  cps2::rgb(15, 14, 7), cps2::rgb(15, 15, 12),
            cps2::rgb(15, 15, 15), cps2::rgb(14, 11, 15), cps2::rgb(12, 7, 15),
            cps2::rgb(8, 3, 13),  cps2::rgb(5, 2, 9),
        },
    },
    // 5: yakuman (sakura, black/gold)
    {
        0xffu,
        {cps2::rgb(0, 0, 1), cps2::rgb(4, 3, 1), cps2::rgb(9, 7, 2)},
        {
            cps2::rgb(0, 0, 0),   cps2::rgb(0, 0, 0),   cps2::rgb(1, 1, 0),
            cps2::rgb(2, 1, 1),   cps2::rgb(4, 3, 1),   cps2::rgb(8, 6, 1),
            cps2::rgb(12, 8, 2),  cps2::rgb(15, 14, 6), cps2::rgb(15, 15, 13),
            cps2::rgb(15, 15, 15), cps2::rgb(15, 15, 9), cps2::rgb(15, 13, 3),
            cps2::rgb(14, 9, 1),  cps2::rgb(12, 6, 0),
        },
    },
    // 6: draw (kagome, slate)
    {
        6u,
        {cps2::rgb(0, 1, 1), cps2::rgb(1, 2, 2), cps2::rgb(2, 3, 3)},
        {
            cps2::rgb(0, 0, 0),   cps2::rgb(0, 1, 1),   cps2::rgb(1, 1, 2),
            cps2::rgb(1, 2, 2),   cps2::rgb(2, 3, 3),   cps2::rgb(3, 4, 5),
            cps2::rgb(6, 7, 7),   cps2::rgb(9, 10, 10), cps2::rgb(12, 13, 13),
            cps2::rgb(15, 15, 15), cps2::rgb(13, 14, 14), cps2::rgb(11, 12, 13),
            cps2::rgb(9, 10, 11), cps2::rgb(7, 8, 9),
        },
    },
};

u8 g_activeTier = 0u;
bool g_animActive = false;
bool g_animHasEmblem = false;
u8 g_animFrame = 0u;
u8 g_emblemColsDrawn = 0u;
u16 g_scrollTick = 0u;
u8 g_appliedWagaraTile = 0xfeu;
u8 g_titlePatternIdx = 0xffu;
u8 g_titlePalIdx = 0xffu;
u32 g_titlePickSeq = 0u;

struct TitleBgPalette {
  u16 bg[3];
  u16 sakuraLo;
  u16 sakuraHi;
};

constexpr u8 kTitlePatterns[7] = {1u, 2u, 3u, 4u, 5u, 6u, 0xffu};

constexpr TitleBgPalette kTitlePalettes[8] = {
    // 0: indigo
    {{cps2::rgb(0, 0, 2), cps2::rgb(0, 1, 3), cps2::rgb(1, 2, 5)},
     cps2::rgb(1, 3, 5),
     cps2::rgb(5, 8, 11)},
    // 1: burgundy
    {{cps2::rgb(2, 0, 1), cps2::rgb(3, 0, 2), cps2::rgb(5, 1, 3)},
     cps2::rgb(4, 1, 3),
     cps2::rgb(11, 5, 7)},
    // 2: pine
    {{cps2::rgb(0, 1, 0), cps2::rgb(1, 2, 1), cps2::rgb(2, 4, 2)},
     cps2::rgb(1, 4, 2),
     cps2::rgb(6, 10, 7)},
    // 3: bronze
    {{cps2::rgb(2, 1, 0), cps2::rgb(3, 2, 0), cps2::rgb(5, 3, 1)},
     cps2::rgb(4, 3, 1),
     cps2::rgb(11, 8, 3)},
    // 4: teal
    {{cps2::rgb(0, 1, 2), cps2::rgb(0, 2, 3), cps2::rgb(1, 4, 4)},
     cps2::rgb(1, 4, 5),
     cps2::rgb(5, 10, 11)},
    // 5: wisteria
    {{cps2::rgb(1, 1, 2), cps2::rgb(2, 1, 3), cps2::rgb(3, 2, 5)},
     cps2::rgb(3, 3, 6),
     cps2::rgb(9, 7, 11)},
    // 6: charcoal
    {{cps2::rgb(1, 1, 1), cps2::rgb(2, 2, 2), cps2::rgb(3, 3, 3)},
     cps2::rgb(3, 3, 4),
     cps2::rgb(9, 9, 10)},
    // 7: vermilion
    {{cps2::rgb(2, 1, 1), cps2::rgb(3, 1, 1), cps2::rgb(5, 2, 1)},
     cps2::rgb(5, 2, 1),
     cps2::rgb(11, 6, 4)},
};

u16 sakuraShimmerColor(u8 phase16) {
  static constexpr u8 kR[16] = {
      5u, 6u, 7u, 9u, 11u, 13u, 14u, 15u, 14u, 13u, 11u, 9u, 7u, 6u, 5u, 5u};
  static constexpr u8 kG[16] = {
      3u, 4u, 5u, 7u, 8u, 10u, 11u, 12u, 11u, 10u, 8u, 7u, 5u, 4u, 3u, 3u};
  static constexpr u8 kB[16] = {
      1u, 1u, 1u, 2u, 2u, 3u, 4u, 5u, 4u, 3u, 2u, 2u, 1u, 1u, 1u, 1u};
  const u8 idx = static_cast<u8>(phase16 & 15u);
  return cps2::rgb(kR[idx], kG[idx], kB[idx]);
}

void applyWagaraTilemap(u8 wagTile) {
  if (g_appliedWagaraTile == wagTile) {
    return;
  }
  g_appliedWagaraTile = wagTile;
  if (wagTile == 0xffu) {
    for (int r = 0; r < 64; ++r) {
      for (int c = 0; c < 64; ++c) {
        const u16 sub = static_cast<u16>(((r & 3) << 2) | (c & 3));
        cps2::Scroll3.put(
            c, r, static_cast<u16>(WAGARA_FIRST_TILE + kSakuraTileBase + sub),
            kResultPalSlot);
      }
    }
    return;
  }
  cps2::Scroll3.clear(static_cast<u16>(WAGARA_FIRST_TILE + wagTile),
                      kResultPalSlot);
}

u8 tierIndexForScore(const HandScore &sc) {
  if (sc.yakumanMult > 0u) {
    return 5u;
  }
  switch (sc.tier) {
  case LimitTier::Mangan: return 1u;
  case LimitTier::Haneman: return 2u;
  case LimitTier::Baiman: return 3u;
  case LimitTier::Sanbaiman: return 4u;
  case LimitTier::KazoeYakuman:
  case LimitTier::Yakuman: return 5u;
  default: return 0u;
  }
}

u16 blendRgb12(u16 base, u16 target, u8 weight8) {
  const u8 br = static_cast<u8>((base >> 8u) & 0x0fu);
  const u8 bg = static_cast<u8>((base >> 4u) & 0x0fu);
  const u8 bb = static_cast<u8>(base & 0x0fu);
  const u8 tr = static_cast<u8>((target >> 8u) & 0x0fu);
  const u8 tg = static_cast<u8>((target >> 4u) & 0x0fu);
  const u8 tb = static_cast<u8>(target & 0x0fu);
  const u8 r = static_cast<u8>(br + (((tr - br) * weight8) >> 3u));
  const u8 g = static_cast<u8>(bg + (((tg - bg) * weight8) >> 3u));
  const u8 b = static_cast<u8>(bb + (((tb - bb) * weight8) >> 3u));
  return cps2::rgb(r, g, b);
}

void loadTierPalettes(u8 tier, u8 flash8, u8 sheenBand, u8 twinkleStep) {
  const TierTheme &th = kThemes[(tier < 7u) ? tier : 0u];
  constexpr u16 kFlashCol = cps2::rgb(15, 15, 12);
  constexpr u16 kSheenCol = cps2::rgb(15, 15, 14);

  u16 s3Pal[16]{};
  for (u8 i = 0u; i < 3u; ++i) {
    u16 c = th.bg[i];
    if (flash8 > 0u) {
      c = blendRgb12(c, kFlashCol, flash8);
    }
    s3Pal[i + 1u] = c;
  }
  if (tier == 5u) {
    for (u8 g = 0u; g < 3u; ++g) {
      u16 c = sakuraShimmerColor(static_cast<u8>(twinkleStep + g * 5u));
      if (flash8 > 0u) {
        c = blendRgb12(c, kFlashCol, flash8);
      }
      s3Pal[3u + g] = c;
    }
  }
  cps2::palette::load(cps2::PalPage::Scroll3, kResultPalSlot, s3Pal);

  u16 s2Pal[16]{};
  for (u8 i = 0u; i < 14u; ++i) {
    u16 c = th.fg[i];
    if (sheenBand < 5u && i >= 9u) {
      const u8 letterRow = static_cast<u8>(i - 9u);
      if (letterRow == sheenBand) {
        c = kSheenCol;
      } else {
        c = blendRgb12(c, cps2::rgb(0, 0, 0), 3u);
      }
    }
    if (flash8 > 0u) {
      c = blendRgb12(c, kFlashCol, flash8);
    }
    s2Pal[i + 1u] = c;
  }
  cps2::palette::load(cps2::PalPage::Scroll2, kResultPalSlot, s2Pal);
}

void putResultEmblemSlice(u8 tier, u8 halfWidth) {
  if (tier < 1u || tier > 5u) {
    return;
  }
  const u16 base =
      static_cast<u16>(RESULT_BG_FIRST_TILE + kEmblemTileBase[tier - 1u]);
  const int cMin = (halfWidth >= 5u) ? 0 : (5 - static_cast<int>(halfWidth));
  const int cMax = (halfWidth >= 5u) ? 10 : (5 + static_cast<int>(halfWidth));
  for (int r = 0; r < 3; ++r) {
    for (int c = cMin; c <= cMax; ++c) {
      cps2::Scroll2.put(kScr2Left + 1 + c, kScr2Top + 9 + r,
                        static_cast<u16>(base + r * 16 + c), kResultPalSlot);
    }
  }
}

void drawDrawScroll2Layout() {
  cps2::Scroll2.clear_transparent();
  const u16 base = static_cast<u16>(RESULT_BG_FIRST_TILE);
  for (int c = -1; c <= 24; ++c) {
    cps2::Scroll2.put(kScr2Left + c, kScr2Top + 0,
                      static_cast<u16>(base + kTileHdrTop), kResultPalSlot);
    cps2::Scroll2.put(kScr2Left + c, kScr2Top + 1,
                      static_cast<u16>(base + kTileHdrBot), kResultPalSlot);
    cps2::Scroll2.put(kScr2Left + c, kScr2Top + 2,
                      static_cast<u16>(base + kTileDrawHdrBot), kResultPalSlot);
    cps2::Scroll2.put(kScr2Left + c, kScr2Top + 12,
                      static_cast<u16>(base + kTileFooterTop), kResultPalSlot);
    cps2::Scroll2.put(kScr2Left + c, kScr2Top + 13,
                      static_cast<u16>(base + kTileHdrBot), kResultPalSlot);
  }
  cps2::Scroll2.put(kScr2Left + 1, kScr2Top + 9,
                    static_cast<u16>(base + kTileHDivLeft), kResultPalSlot);
  for (int c = 2; c <= 22; ++c) {
    cps2::Scroll2.put(kScr2Left + c, kScr2Top + 9,
                      static_cast<u16>(base + kTileHDivMid), kResultPalSlot);
  }
  cps2::Scroll2.put(kScr2Left + 23, kScr2Top + 9,
                    static_cast<u16>(base + kTileHDivRight), kResultPalSlot);
}

void drawResultScroll2Layout(bool showBadge, u8 emblemTier, u8 emblemHalfW) {
  cps2::Scroll2.clear_transparent();
  const u16 base = static_cast<u16>(RESULT_BG_FIRST_TILE);

  for (int c = -1; c <= 24; ++c) {
    const bool stud = ((c & 1) != 0);
    cps2::Scroll2.put(kScr2Left + c, kScr2Top - 1,
                      static_cast<u16>(base + kTileHdrTop), kResultPalSlot);
    cps2::Scroll2.put(kScr2Left + c, kScr2Top + 0,
                      static_cast<u16>(base + kTileHdrTop), kResultPalSlot);
    cps2::Scroll2.put(
        kScr2Left + c, kScr2Top + 1,
        static_cast<u16>(base + (stud ? kTileRailTopStud : kTileRailTop)),
        kResultPalSlot);
    cps2::Scroll2.put(kScr2Left + c, kScr2Top + 2,
                      static_cast<u16>(base + kTileRailMid), kResultPalSlot);
    cps2::Scroll2.put(
        kScr2Left + c, kScr2Top + 3,
        static_cast<u16>(base + (stud ? kTileRailBotStud : kTileRailBot)),
        kResultPalSlot);
    cps2::Scroll2.put(kScr2Left + c, kScr2Top + 12,
                      static_cast<u16>(base + kTileFooterTop), kResultPalSlot);
    cps2::Scroll2.put(kScr2Left + c, kScr2Top + 13,
                      static_cast<u16>(base + kTileHdrBot), kResultPalSlot);
    cps2::Scroll2.put(kScr2Left + c, kScr2Top + 14,
                      static_cast<u16>(base + kTileHdrBot), kResultPalSlot);
  }

  cps2::Scroll2.put(kScr2Left + 12, kScr2Top + 4,
                    static_cast<u16>(base + kTileVDivTop), kResultPalSlot);
  for (int r = 5; r <= 7; ++r) {
    cps2::Scroll2.put(kScr2Left + 12, kScr2Top + r,
                      static_cast<u16>(base + kTileVDivMid), kResultPalSlot);
  }
  cps2::Scroll2.put(
      kScr2Left + 12, kScr2Top + 9,
      static_cast<u16>(base + (showBadge ? kTileBadgeBotLeft : kTileVDivMid)),
      kResultPalSlot);
  cps2::Scroll2.put(kScr2Left + 12, kScr2Top + 10,
                    static_cast<u16>(base + kTileVDivMid), kResultPalSlot);
  cps2::Scroll2.put(kScr2Left + 12, kScr2Top + 11,
                    static_cast<u16>(base + kTileVDivBot), kResultPalSlot);

  cps2::Scroll2.put(kScr2Left + 1, kScr2Top + 8,
                    static_cast<u16>(base + kTileHDivLeft), kResultPalSlot);
  for (int c = 2; c <= 11; ++c) {
    cps2::Scroll2.put(kScr2Left + c, kScr2Top + 8,
                      static_cast<u16>(base + kTileHDivMid), kResultPalSlot);
  }
  cps2::Scroll2.put(
      kScr2Left + 12, kScr2Top + 8,
      static_cast<u16>(base + (showBadge ? kTileCrossBadge : kTileCrossPlain)),
      kResultPalSlot);
  for (int c = 13; c <= 22; ++c) {
    cps2::Scroll2.put(
        kScr2Left + c, kScr2Top + 8,
        static_cast<u16>(base + (showBadge ? kTileBadgeTopMid : kTileHDivMid)),
        kResultPalSlot);
    if (showBadge) {
      cps2::Scroll2.put(kScr2Left + c, kScr2Top + 9,
                        static_cast<u16>(base + kTileBadgeBotMid),
                        kResultPalSlot);
    }
  }
  cps2::Scroll2.put(
      kScr2Left + 23, kScr2Top + 8,
      static_cast<u16>(base +
                       (showBadge ? kTileBadgeTopRight : kTileHDivRight)),
      kResultPalSlot);
  if (showBadge) {
    cps2::Scroll2.put(kScr2Left + 23, kScr2Top + 9,
                      static_cast<u16>(base + kTileBadgeBotRight),
                      kResultPalSlot);
  }

  if (emblemTier >= 1u && emblemTier <= 5u) {
    putResultEmblemSlice(emblemTier, emblemHalfW);
  }
}

} // namespace

bool handShowsLimitEmblem(const HandScore &sc) {
  return sc.yakumanMult > 0u || sc.totalHan >= 5u;
}

void resetResultChromeScroll() {
  cps2::set_scroll1_pos(0, 0);
  cps2::set_scroll2_pos(0, 0);
  cps2::set_scroll3_pos(0, 0);
  g_scrollTick = 0u;
  g_appliedWagaraTile = 0xfeu;
}

void resetResultChromeState() {
  g_activeTier = 0u;
  g_animActive = false;
  g_animHasEmblem = false;
  g_animFrame = 0u;
  g_emblemColsDrawn = 0u;
  g_appliedWagaraTile = 0xfeu;
  cps2::set_scroll1_pos(0, 0);
  cps2::set_scroll2_pos(0, 0);
}

void triggerResultRevealAnim(const HandScore &sc) {
  g_activeTier = tierIndexForScore(sc);
  g_animHasEmblem = handShowsLimitEmblem(sc);
  g_animFrame = 0u;
  g_emblemColsDrawn = 0u;
  g_animActive = (g_activeTier > 0u);
  if (g_animActive) {
    loadTierPalettes(g_activeTier, 7u, 0xffu, 0u);
  } else {
    loadTierPalettes(0u, 0u, 0xffu, 0u);
  }
}

void drawResultChrome(const HandResult &res, u8 wIdx, bool scoreShown) {
  if (res.winnerCount == 0u) {
    const u8 tier = (res.outcome == HandOutcome::NagashiMangan) ? 1u : 6u;
    g_activeTier = tier;
    applyWagaraTilemap(kThemes[tier].wagaraTile);
    loadTierPalettes(tier, 0u, 0xffu, 0u);
    drawDrawScroll2Layout();
    return;
  }
  const WinnerEntry &w = res.winners[wIdx];
  const u8 tier = scoreShown ? tierIndexForScore(w.score) : 0u;
  g_activeTier = tier;

  applyWagaraTilemap(kThemes[tier].wagaraTile);

  const u8 flash8 = (g_animActive && g_animFrame < 8u)
                        ? static_cast<u8>(7u - g_animFrame)
                        : 0u;
  loadTierPalettes(tier, flash8, 0xffu, static_cast<u8>(g_scrollTick >> 2u));

  const bool hasEmblem = (scoreShown && handShowsLimitEmblem(w.score));
  const u8 emblemTier = hasEmblem ? tier : 0u;
  const u8 halfW = (hasEmblem && g_animActive && g_animFrame < 8u)
                       ? static_cast<u8>(1u + (g_animFrame >> 1u))
                       : 5u;
  g_emblemColsDrawn = halfW;
  drawResultScroll2Layout(scoreShown, emblemTier, halfW);
}

void tickResultChrome(const HandResult &res) {
  ++g_scrollTick;
  if (res.winnerCount == 0u) {
    cps2::set_scroll3_pos(static_cast<int16_t>(g_scrollTick >> 3u),
                          static_cast<int16_t>(g_scrollTick >> 4u));
    return;
  }
  if (g_activeTier == 5u) {
    cps2::set_scroll3_pos(static_cast<int16_t>(g_scrollTick >> 2u),
                          static_cast<int16_t>(-(g_scrollTick >> 2u)));
  } else {
    cps2::set_scroll3_pos(static_cast<int16_t>(g_scrollTick >> 2u),
                          static_cast<int16_t>(g_scrollTick >> 3u));
  }

  if (g_animActive) {
    ++g_animFrame;
    const u8 shakeLen = (g_activeTier == 5u) ? 8u : 6u;
    if (g_animFrame <= shakeLen) {
      static constexpr int8_t kShakeX[8] = {0, 2, -2, 2, -1, 1, -1, 0};
      static constexpr int8_t kShakeY[8] = {-2, 1, 1, -1, 1, -1, 0, 0};
      const u8 si = static_cast<u8>(g_animFrame - 1u);
      cps2::set_scroll1_pos(kShakeX[si], kShakeY[si]);
      cps2::set_scroll2_pos(kShakeX[si], kShakeY[si]);
    } else if (g_animFrame == static_cast<u8>(shakeLen + 1u)) {
      cps2::set_scroll1_pos(0, 0);
      cps2::set_scroll2_pos(0, 0);
    }

    if (g_animHasEmblem && g_animFrame <= 8u) {
      const u8 halfW = static_cast<u8>(1u + (g_animFrame >> 1u));
      if (halfW > g_emblemColsDrawn) {
        g_emblemColsDrawn = halfW;
        putResultEmblemSlice(g_activeTier, halfW);
      }
    }

    const u8 flash8 =
        (g_animFrame < 8u) ? static_cast<u8>(7u - g_animFrame) : 0u;
    u8 sheenBand = 0xffu;
    if (g_animHasEmblem && g_animFrame >= 10u && g_animFrame < 30u) {
      sheenBand = static_cast<u8>((g_animFrame - 10u) >> 2u);
    }
    loadTierPalettes(g_activeTier, flash8, sheenBand,
                     static_cast<u8>(g_scrollTick >> 2u));

    if (g_animFrame >= 31u) {
      g_animActive = false;
      cps2::set_scroll1_pos(0, 0);
      cps2::set_scroll2_pos(0, 0);
      loadTierPalettes(g_activeTier, 0u, 0xffu,
                       static_cast<u8>(g_scrollTick >> 2u));
    }
    return;
  }

  if (g_activeTier == 5u && (g_scrollTick & 3u) == 0u) {
    loadTierPalettes(5u, 0u, 0xffu, static_cast<u8>(g_scrollTick >> 2u));
  }
}

namespace {

void loadTitleWagaraPalette(u8 palIdx, u8 twinkleStep) {
  const TitleBgPalette &pal = kTitlePalettes[palIdx & 7u];
  u16 s3Pal[16]{};
  s3Pal[1] = pal.bg[0];
  s3Pal[2] = pal.bg[1];
  s3Pal[3] = pal.bg[2];
  if (g_titlePatternIdx < 7u && kTitlePatterns[g_titlePatternIdx] == 0xffu) {
    static constexpr u8 kWave8[16] = {
        0u, 1u, 2u, 4u, 5u, 7u, 8u, 8u, 8u, 7u, 5u, 4u, 2u, 1u, 0u, 0u};
    for (u8 g = 0u; g < 3u; ++g) {
      const u8 w = kWave8[static_cast<u8>(twinkleStep + g * 5u) & 15u];
      s3Pal[3u + g] = blendRgb12(pal.sakuraLo, pal.sakuraHi, w);
    }
  }
  cps2::palette::load(cps2::PalPage::Scroll3, kResultPalSlot, s3Pal);
}

} // namespace

void initTitleWagaraBg(u32 seed) {
  ++g_titlePickSeq;
  u32 rng = seed ^ (g_titlePickSeq * 0x9e3779b9u);
  rng = rng * 1664525u + 1013904223u;
  u8 nextPat = static_cast<u8>((rng >> 16u) % 7u);
  if (nextPat == g_titlePatternIdx) {
    nextPat = static_cast<u8>((nextPat + 1u) % 7u);
  }
  rng = rng * 1664525u + 1013904223u;
  u8 nextPal = static_cast<u8>((rng >> 16u) & 7u);
  if (nextPal == g_titlePalIdx) {
    nextPal = static_cast<u8>((nextPal + 1u) & 7u);
  }

  g_titlePatternIdx = nextPat;
  g_titlePalIdx = nextPal;
  g_scrollTick = 0u;
  g_appliedWagaraTile = 0xfeu;

  cps2::set_scroll1_pos(0, 0);
  cps2::set_scroll2_pos(0, 0);
  cps2::set_scroll3_pos(0, 0);
  applyWagaraTilemap(kTitlePatterns[g_titlePatternIdx]);
  loadTitleWagaraPalette(g_titlePalIdx, 0u);
}

void tickTitleWagaraBg() {
  if (g_titlePatternIdx >= 7u) {
    return;
  }
  ++g_scrollTick;
  if (kTitlePatterns[g_titlePatternIdx] == 0xffu) {
    cps2::set_scroll3_pos(static_cast<int16_t>(g_scrollTick >> 2u),
                          static_cast<int16_t>(-(g_scrollTick >> 2u)));
    if ((g_scrollTick & 3u) == 0u) {
      loadTitleWagaraPalette(g_titlePalIdx,
                             static_cast<u8>(g_scrollTick >> 2u));
    }
  } else {
    cps2::set_scroll3_pos(static_cast<int16_t>(g_scrollTick >> 2u),
                          static_cast<int16_t>(g_scrollTick >> 3u));
  }
}

} // namespace app
