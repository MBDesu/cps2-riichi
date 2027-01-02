#include "yaku_help.h"

#include "table_overlays.h"

namespace app {
namespace {

constexpr u8 kEnd = 0xffu;
constexpr u8 kGap = 0xfeu;
constexpr u8 kBack = 0xfdu;
constexpr u8 kMaxEntryTiles = 24u;

constexpr u8 k1m = 0u, k2m = 1u, k3m = 2u, k4m = 3u, k5m = 4u, k6m = 5u,
             k7m = 6u, k8m = 7u, k9m = 8u;
constexpr u8 k1p = 9u, k2p = 10u, k3p = 11u, k4p = 12u, k5p = 13u, k6p = 14u,
             k7p = 15u, k8p = 16u, k9p = 17u;
constexpr u8 k1s = 18u, k2s = 19u, k3s = 20u, k4s = 21u, k5s = 22u, k6s = 23u,
             k7s = 24u, k8s = 25u, k9s = 26u;
constexpr u8 kE = 27u, kS = 28u, kW = 29u, kN = 30u;
constexpr u8 kWh = 31u, kGr = 32u, kRd = 33u;

struct YakuHelpEntry {
  const char *name;
  const char *enName;
  const char *han;
  const char *desc;
  u8 tiles[kMaxEntryTiles];
};

struct YakuHelpPage {
  const char *title;
  u8 count;
  YakuHelpEntry entries[4];
};

bool g_englishNames = false;

constexpr YakuHelpPage kPages[kYakuHelpPages] = {
    {
        "1 Han (1/2)",
        4u,
        {
            {
                "Riichi",
                "Ready Hand (Riichi)",
                "1 Han Closed",
                "Declare tenpai closed (1000 pt bet)",
                {k2m, k3m, k4m, kGap, k4p, k5p, k6p, kGap, k6s, k7s, k8s, kGap,
                 k2p, k2p, kGap, k5m, k6m, kEnd},
            },
            {
                "Yakuhai",
                "Value Honor Triplet",
                "1 Han Open OK",
                "Triplet of dragons or seat/round wind",
                {kWh, kWh, kWh, kGap, kGr, kGr, kGr, kGap, kRd, kRd, kRd, kGap,
                 kE, kE, kE, kEnd},
            },
            {
                "Tanyao",
                "All Simples",
                "1 Han Open OK",
                "Only 2-8 tiles (no 1, 9, or honors)",
                {k2m, k3m, k4m, kGap, k4p, k5p, k6p, kGap, k6s, k7s, k8s, kGap,
                 k5p, k5p, k5p, kGap, k3s, k3s, kEnd},
            },
            {
                "Pinfu",
                "All Runs / No Fu",
                "1 Han Closed",
                "4 runs, non-value pair, 2-sided wait",
                {k1m, k2m, k3m, kGap, k4m, k5m, k6m, kGap, k2p, k3p, k4p, kGap,
                 k6s, k7s, k8s, kGap, k5p, k5p, kEnd},
            },
        },
    },
    {
        "1 Han (2/2)",
        4u,
        {
            {
                "Menzen Tsumo",
                "Fully Concealed Self-Draw",
                "1 Han Closed",
                "Self-draw win with a closed hand",
                {k1m, k2m, k3m, kGap, k3p, k4p, k5p, kGap, k4s, k5s, k6s, kGap,
                 k7s, k8s, k9s, kGap, k8m, k8m, kEnd},
            },
            {
                "Iipeikou",
                "Pure Double Sequence",
                "1 Han Closed",
                "Two identical runs in the same suit",
                {k2m, k3m, k4m, kGap, k2m, k3m, k4m, kGap, k5p, k6p, k7p, kGap,
                 k7s, k8s, k9s, kGap, k4s, k4s, kEnd},
            },
            {
                "Ippatsu / Haitei / Houtei",
                "One-Shot / Sea / River",
                "1 Han",
                "Win in 1 turn of riichi or on last tile",
                {kBack, kBack, kBack, kGap, k1p, k2p, k3p, kGap, k7m, k8m, k9m,
                 kGap, k5s, k5s, kEnd},
            },
            {
                "Rinshan / Chankan",
                "After a Kan / Robbing a Kan",
                "1 Han Open OK",
                "Win on dead-wall kan draw or rob a kan",
                {k4m, k4m, k4m, k4m, kGap, k2p, k3p, k4p, kGap, k6s, k7s, k8s,
                 kGap, k9p, k9p, kEnd},
            },
        },
    },
    {
        "2 Han (1/3)",
        4u,
        {
            {
                "Chiitoitsu",
                "Seven Pairs",
                "2 Han Closed",
                "Seven different pairs",
                {k1m, k1m, kGap, k5m, k5m, kGap, k2p, k2p, kGap, k8p, k8p, kGap,
                 k4s, k4s, kGap, kE, kE, kGap, kRd, kRd, kEnd},
            },
            {
                "Toitoi",
                "All Triplets",
                "2 Han Open OK",
                "Four triplets and a pair",
                {k2m, k2m, k2m, kGap, k7p, k7p, k7p, kGap, k3s, k3s, k3s, kGap,
                 kE, kE, kE, kGap, kWh, kWh, kEnd},
            },
            {
                "Sanshoku Doujun",
                "Mixed Triple Sequence",
                "2/1 Han",
                "Same number run in all three suits",
                {k4m, k5m, k6m, kGap, k4p, k5p, k6p, kGap, k4s, k5s, k6s, kGap,
                 k7m, k8m, k9m, kGap, k2p, k2p, kEnd},
            },
            {
                "Ikkitsuukan",
                "Pure Straight",
                "2/1 Han",
                "1-2-3, 4-5-6, 7-8-9 in one suit",
                {k1m, k2m, k3m, kGap, k4m, k5m, k6m, kGap, k7m, k8m, k9m, kGap,
                 k3p, k4p, k5p, kGap, k6s, k6s, kEnd},
            },
        },
    },
    {
        "2 Han (2/3)",
        4u,
        {
            {
                "Chanta",
                "Half Outside Hand",
                "2/1 Han",
                "Every group has a 1, 9, or honor",
                {k1m, k2m, k3m, kGap, k7p, k8p, k9p, kGap, k7s, k8s, k9s, kGap,
                 kE, kE, kE, kGap, k1s, k1s, kEnd},
            },
            {
                "Sanankou",
                "Three Concealed Triplets",
                "2 Han Open OK",
                "Three concealed triplets",
                {k3m, k3m, k3m, kGap, k6p, k6p, k6p, kGap, k8s, k8s, k8s, kGap,
                 k4s, k5s, k6s, kGap, k2m, k2m, kEnd},
            },
            {
                "Shousangen",
                "Little Three Dragons",
                "2 Han Open OK",
                "Two dragon triplets + dragon pair",
                {kWh, kWh, kWh, kGap, kGr, kGr, kGr, kGap, kRd, kRd, kGap, k2m,
                 k3m, k4m, kGap, k6p, k7p, k8p, kEnd},
            },
            {
                "Honroutou",
                "All Terminals and Honors",
                "2 Han Open OK",
                "All tiles are 1, 9, or honors",
                {k1m, k1m, k1m, kGap, k9p, k9p, k9p, kGap, k1s, k1s, k1s, kGap,
                 kE, kE, kE, kGap, kRd, kRd, kEnd},
            },
        },
    },
    {
        "2 Han (3/3)",
        3u,
        {
            {
                "Sanshoku Doukou",
                "Triple Triplets",
                "2 Han Open OK",
                "Same number triplet in all 3 suits",
                {k5m, k5m, k5m, kGap, k5p, k5p, k5p, kGap, k5s, k5s, k5s, kGap,
                 k2p, k3p, k4p, kGap, k8s, k8s, kEnd},
            },
            {
                "Sankantsu",
                "Three Quads",
                "2 Han Open OK",
                "Three quads (kans) in one hand",
                {k2m, k2m, k2m, k2m, kGap, k6p, k6p, k6p, k6p, kGap, k9s, k9s,
                 k9s, k9s, kGap, k3s, k4s, k5s, kGap, kE, kE, kEnd},
            },
            {
                "Double Riichi",
                "Double Ready Hand",
                "2 Han Closed",
                "Riichi on uninterrupted first turn",
                {k1m, k2m, k3m, kGap, k4p, k5p, k6p, kGap, k7s, k8s, k9s, kGap,
                 k3m, k3m, kGap, k5s, k6s, kEnd},
            },
            {"", "", "", "", {kEnd}},
        },
    },
    {
        "3-6 Han",
        4u,
        {
            {
                "Honitsu",
                "Half Flush",
                "3/2 Han",
                "One suit plus honors",
                {k1m, k2m, k3m, kGap, k5m, k6m, k7m, kGap, k8m, k8m, k8m, kGap,
                 kE, kE, kE, kGap, kWh, kWh, kEnd},
            },
            {
                "Junchan",
                "Fully Outside Hand",
                "3/2 Han",
                "Every group has a 1 or 9 (no honors)",
                {k1m, k2m, k3m, kGap, k7m, k8m, k9m, kGap, k1p, k2p, k3p, kGap,
                 k7s, k8s, k9s, kGap, k9s, k9s, kEnd},
            },
            {
                "Ryanpeikou",
                "Twice Pure Double Sequence",
                "3 Han Closed",
                "Two pairs of identical runs",
                {k2m, k3m, k4m, kGap, k2m, k3m, k4m, kGap, k6p, k7p, k8p, kGap,
                 k6p, k7p, k8p, kGap, k5s, k5s, kEnd},
            },
            {
                "Chinitsu",
                "Full Flush",
                "6/5 Han",
                "All tiles from a single suit",
                {k1p, k1p, k1p, kGap, k2p, k3p, k4p, kGap, k4p, k5p, k6p, kGap,
                 k7p, k8p, k9p, kGap, k9p, k9p, kEnd},
            },
        },
    },
    {
        "Yakuman (1/2)",
        4u,
        {
            {
                "Kokushi Musou",
                "Thirteen Orphans",
                "Yakuman Closed",
                "All 13 terminals & honors + 1 pair",
                {k1m, k9m, k1p, k9p, k1s, k9s, kE, kS, kW, kN, kWh, kGr, kRd,
                 kGap, k1m, kEnd},
            },
            {
                "Suuankou",
                "Four Concealed Triplets",
                "Yakuman Closed",
                "Four concealed triplets",
                {k2m, k2m, k2m, kGap, k5p, k5p, k5p, kGap, k7s, k7s, k7s, kGap,
                 k9s, k9s, k9s, kGap, k1m, k1m, kEnd},
            },
            {
                "Daisangen",
                "Big Three Dragons",
                "Yakuman Open OK",
                "Triplets of all three dragons",
                {kWh, kWh, kWh, kGap, kGr, kGr, kGr, kGap, kRd, kRd, kRd, kGap,
                 k4m, k5m, k6m, kGap, k2p, k2p, kEnd},
            },
            {
                "Tsuuiisou / Chinroutou",
                "All Honors / All Terminals",
                "Yakuman",
                "All honors or all 1/9 terminals",
                {kE, kE, kE, kGap, kS, kS, kS, kGap, kW, kW, kW, kGap, kWh, kWh,
                 kWh, kGap, kRd, kRd, kEnd},
            },
        },
    },
    {
        "Yakuman (2/2)",
        4u,
        {
            {
                "Shou / Daisuushii",
                "Four Little / Big Winds",
                "Yakuman Open OK",
                "3 winds + wind pair, or all 4 winds",
                {kE, kE, kE, kGap, kS, kS, kS, kGap, kW, kW, kW, kGap, kN, kN,
                 kN, kGap, k5m, k5m, kEnd},
            },
            {
                "Ryuuiisou",
                "All Green",
                "Yakuman Open OK",
                "Only 2s 3s 4s 6s 8s and green dragon",
                {k2s, k3s, k4s, kGap, k2s, k3s, k4s, kGap, k6s, k6s, k6s, kGap,
                 k8s, k8s, k8s, kGap, kGr, kGr, kEnd},
            },
            {
                "Chuuren Poutou",
                "Nine Gates",
                "Yakuman Closed",
                "1112345678999 + any in one suit",
                {k1m, k1m, k1m, k2m, k3m, k4m, k5m, k6m, k7m, k8m, k9m, k9m, k9m,
                 kGap, k5m, kEnd},
            },
            {
                "Tenhou / Chiihou / Suukantsu",
                "Heaven / Earth / Four Quads",
                "Yakuman",
                "First-draw win or four quads",
                {k1s, k1s, k1s, k1s, kGap, k5m, k5m, k5m, k5m, kGap, k9p, k9p,
                 k9p, k9p, kGap, kE, kE, kE, kE, kGap, kWh, kWh, kEnd},
            },
        },
    },
    {
        "Local Yaku - Optional",
        2u,
        {
            {
                "Open Riichi",
                "Exposed Ready Hand",
                "2 Han / Ykm",
                "Reveal hand; no voluntary deal-in",
                {k2m, k3m, k4m, kGap, k4p, k5p, k6p, kGap, k6s, k7s, k8s, kGap,
                 kWh, kWh, kEnd},
            },
            {
                "Kansai Chiitoi",
                "Quad Seven Pairs",
                "2 Han Closed",
                "Allows 4 identical tiles as 2 pairs",
                {k1m, k1m, k1m, k1m, kGap, k2m, k2m, kGap, k3p, k3p, kGap, k4p,
                 k4p, kGap, k5s, k5s, kGap, k6s, k6s, kEnd},
            },
        },
    },
};

u32 helpTileOffset(u8 code) {
  return (code >= kNumTileKinds) ? kSprBackOff : static_cast<u32>(code);
}

} // namespace

void openYakuHelp() {
  resetCursorDas();
  g_scoreDiffHeld = false;
  g_yakuHelpOpen = true;
  fillFeltBackground(true);
  cps2::Scroll2.clear_transparent();
  g_scroll2Screen = Screen::MatchOver;
  g_scroll1Screen = Screen::MatchOver;
  g_screenDirty = true;
  playSfx(SFX_CALL_ID);
}

void closeYakuHelp() {
  g_yakuHelpOpen = false;
  fillFeltBackground(false);
  g_scroll2Screen = Screen::MatchOver;
  g_scroll1Screen = Screen::MatchOver;
  g_screenDirty = true;
  playSfx(SFX_CANCEL_ID);
}

void updateYakuHelpInput() {
  if (g_input.pressed(cps2::Button::Start) ||
      g_input.pressed(cps2::Button::B3)) {
    closeYakuHelp();
    return;
  }
  if (g_input.pressed(cps2::Button::B2)) {
    g_englishNames = !g_englishNames;
    playSfx(SFX_MOVE_ID);
    g_screenDirty = true;
    return;
  }
  if (g_input.pressed(cps2::Button::Left) ||
      g_input.pressed(cps2::Button::Up)) {
    g_yakuHelpPage = (g_yakuHelpPage == 0u)
                         ? static_cast<u8>(kYakuHelpPages - 1u)
                         : static_cast<u8>(g_yakuHelpPage - 1u);
    playSfx(SFX_MOVE_ID);
    g_screenDirty = true;
  } else if (g_input.pressed(cps2::Button::Right) ||
             g_input.pressed(cps2::Button::Down)) {
    g_yakuHelpPage = static_cast<u8>((g_yakuHelpPage + 1u) % kYakuHelpPages);
    playSfx(SFX_MOVE_ID);
    g_screenDirty = true;
  }
}

void drawYakuHelpText() {
  clearText();
  const int L = cps2::kScr1Left;
  const int T = cps2::kScr1Top;
  const u8 pIdx =
      (g_yakuHelpPage < kYakuHelpPages) ? g_yakuHelpPage : 0u;
  const YakuHelpPage &pg = kPages[pIdx];

  cps2::Scroll1.print(L + 2, T + 1, kPalGold, "YAKU GUIDE:");
  cps2::Scroll1.print(L + 14, T + 1, kPalCyan, pg.title);
  cps2::Scroll1.print(L + 38, T + 1, kPalMuted, "Pg");
  const u8 curPg = static_cast<u8>(pIdx + 1u);
  printSigned(L + 41, T + 1, kPalWhite, static_cast<i32>(curPg));
  const int slashCol = (curPg >= 10u) ? (L + 43) : (L + 42);
  cps2::Scroll1.print(slashCol, T + 1, kPalMuted, "/");
  printSigned(slashCol + 1, T + 1, kPalMuted,
              static_cast<i32>(kYakuHelpPages));

  for (u8 i = 0u; i < pg.count && i < 4u; ++i) {
    const YakuHelpEntry &e = pg.entries[i];
    const int row = T + 3 + static_cast<int>(i) * 6;
    cps2::Scroll1.print(L + 2, row, kPalGold,
                        g_englishNames ? e.enName : e.name);
    cps2::Scroll1.print(L + 31, row, kPalCyan, e.han);
    cps2::Scroll1.print(L + 2, row + 1, kPalWhite, e.desc);
  }

  cps2::Scroll1.print(L + 6, T + 26, kPalMuted,
                      g_englishNames ? "L/R:Page  B2:JP Names  Start/B3:Back"
                                     : "L/R:Page  B2:EN Names  Start/B3:Back");
}

void drawYakuHelpSprites(GameObjBatch &batch) {
  const u8 pIdx =
      (g_yakuHelpPage < kYakuHelpPages) ? g_yakuHelpPage : 0u;
  const YakuHelpPage &pg = kPages[pIdx];

  for (u8 i = 0u; i < pg.count && i < 4u; ++i) {
    const YakuHelpEntry &e = pg.entries[i];
    const int16_t y = static_cast<int16_t>(42 + static_cast<int>(i) * 48);
    int16_t x = 16;
    for (const u8 code : e.tiles) {
      if (code == kEnd) {
        break;
      }
      if (code == kGap) {
        x = static_cast<int16_t>(x + 5);
        continue;
      }
      drawPondUprightOff(batch, x, y, helpTileOffset(code), 7u);
      x = static_cast<int16_t>(x + 14);
    }
  }
}

} // namespace app
