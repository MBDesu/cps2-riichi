#include "app_state.h"
#include "result_chrome.h"
#include "table_overlays.h"
#include "voices.h"

namespace app {
namespace {

constexpr u8 kResultTestCount = 9u;
u8 g_rtScene = 0u;
u8 g_rtVoiceSeat = 0u;
bool g_rtBlueBack = false;
u8 g_rtRevealed = 0u;
bool g_rtScoreShown = true;
u8 g_rtTimer = 0u;
bool g_rtNeedClear = true;
bool g_rtChromeScoreShown = false;

struct RtYakuLine {
  const char *name;
  const char *val;
  u8 namePal;
  u8 valPal;
  bool withHan;
  VoiceCue cue;
};

struct RtPreset {
  const char *label;
  const char *title;
  HandOutcome outcome;
  LimitTier tier;
  u8 totalHan;
  u8 yakumanMult;
  const char *summaryLeft;
  const char *summaryPts;
  u8 hand[14];
  u8 doraInd;
  u8 uraInd;
  bool hasUra;
  RtYakuLine yaku[5];
  u8 yakuCount;
  i32 scores[4];
  i32 deltas[4];
};

constexpr u8 kT(u8 kind) { return static_cast<u8>(kind * 4u); }

constexpr RtPreset kRtPresets[kResultTestCount] = {
    {
        "Standard",
        "RON!",
        HandOutcome::Ron,
        LimitTier::None,
        2u,
        0u,
        "2 HAN 50 FU",
        "3200",
        {kT(3), kT(3), kT(3), kT(5), kT(6), kT(8), kT(8), kT(8), kT(22),
         kT(22), kT(24), kT(25), kT(26), kT(7)},
        1u,
        6u,
        true,
        {
            {"Riichi", "1", kPalWhite, kPalGold, true, VoiceCue::YakuRiichi},
            {"Ura Dora", "1", kPalGold, kPalGold, true, VoiceCue::Dora1},
            {},
            {},
            {},
        },
        2u,
        {21800, 28200, 25000, 25000},
        {-3200, 4200, 0, 0},
    },
    {
        "Mangan",
        "TSUMO!",
        HandOutcome::Tsumo,
        LimitTier::Mangan,
        5u,
        0u,
        "5 HAN",
        "8000",
        {kT(1), kT(2), kT(3), kT(10), kT(11), kT(12), kT(19), kT(20), kT(21),
         kT(21), kT(22), kT(23), kT(14), kT(14)},
        13u,
        20u,
        true,
        {
            {"Riichi", "1", kPalWhite, kPalGold, true, VoiceCue::YakuRiichi},
            {"Menzen Tsumo", "1", kPalWhite, kPalGold, true,
             VoiceCue::YakuTsumo},
            {"Pinfu", "1", kPalWhite, kPalGold, true, VoiceCue::YakuPinfu},
            {"Dora", "2", kPalCyan, kPalCyan, true, VoiceCue::Dora2},
            {},
        },
        4u,
        {34000, 23000, 23000, 20000},
        {9000, -2000, -2000, -4000},
    },
    {
        "Haneman",
        "RON!",
        HandOutcome::Ron,
        LimitTier::Haneman,
        6u,
        0u,
        "6 HAN",
        "12000",
        {kT(2), kT(3), kAka5mId, kT(4), kT(5), kT(14), kT(14), kT(19), kT(20),
         kT(21), kT(24), kT(24), kT(24), kT(3)},
        23u,
        21u,
        true,
        {
            {"Riichi", "1", kPalWhite, kPalGold, true, VoiceCue::YakuRiichi},
            {"Tanyao", "1", kPalWhite, kPalGold, true, VoiceCue::YakuTanyao},
            {"Dora", "3", kPalCyan, kPalCyan, true, VoiceCue::Dora3},
            {"Aka Dora", "1", kPalRed, kPalRed, true, VoiceCue::Dora1},
            {},
        },
        4u,
        {38000, 25000, 25000, 12000},
        {13000, 0, 0, -12000},
    },
    {
        "Baiman",
        "RON!",
        HandOutcome::Ron,
        LimitTier::Baiman,
        8u,
        0u,
        "8 HAN",
        "16000",
        {kT(0), kT(0), kT(0), kT(4), kT(4), kT(4), kT(8), kT(8), kT(8),
         kT(27), kT(27), kT(27), kT(33), kT(33)},
        32u,
        7u,
        true,
        {
            {"Riichi", "1", kPalWhite, kPalGold, true, VoiceCue::YakuRiichi},
            {"Honitsu", "3", kPalWhite, kPalGold, true, VoiceCue::YakuHonitsu},
            {"Toitoi", "2", kPalWhite, kPalGold, true, VoiceCue::YakuToitoi},
            {"Dora", "2", kPalCyan, kPalCyan, true, VoiceCue::Dora2},
            {},
        },
        4u,
        {42000, 9000, 25000, 24000},
        {17000, -16000, 0, 0},
    },
    {
        "Sanbaiman",
        "TSUMO!",
        HandOutcome::Tsumo,
        LimitTier::Sanbaiman,
        11u,
        0u,
        "11 HAN",
        "24000",
        {kT(1), kT(2), kT(3), kT(1), kT(2), kT(3), kT(4), kAka5mId, kT(5),
         kT(5), kT(6), kT(6), kT(7), kT(7)},
        0u,
        3u,
        true,
        {
            {"Riichi", "1", kPalWhite, kPalGold, true, VoiceCue::YakuRiichi},
            {"Chinitsu", "6", kPalWhite, kPalGold, true,
             VoiceCue::YakuChinitsu},
            {"Iipeikou", "1", kPalWhite, kPalGold, true,
             VoiceCue::YakuIipeikou},
            {"Tanyao", "1", kPalWhite, kPalGold, true, VoiceCue::YakuTanyao},
            {"Dora", "2", kPalCyan, kPalCyan, true, VoiceCue::Dora2},
        },
        5u,
        {50000, 19000, 19000, 12000},
        {25000, -6000, -6000, -12000},
    },
    {
        "Yakuman",
        "TSUMO!",
        HandOutcome::Tsumo,
        LimitTier::Yakuman,
        13u,
        1u,
        "YAKUMAN",
        "32000",
        {kT(0), kT(8), kT(9), kT(17), kT(18), kT(26), kT(27), kT(28), kT(29),
         kT(30), kT(31), kT(32), kT(33), kT(0)},
        33u,
        0u,
        false,
        {
            {"Kokushi Musou", "Yakuman", kPalWhite, kPalGold, false,
             VoiceCue::YakuKokushi},
            {},
            {},
            {},
            {},
        },
        1u,
        {58000, 17000, 17000, 8000},
        {33000, -8000, -8000, -16000},
    },
    {
        "Exhaustive Draw",
        "EXHAUSTIVE DRAW - RYUUKYOKU",
        HandOutcome::ExhaustiveDraw,
        LimitTier::None,
        0u,
        0u,
        "",
        "",
        {kT(1), kT(2), kT(3), kT(10), kT(11), kT(12), kT(19), kT(20), kT(21),
         kT(23), kT(24), kT(31), kT(31), 0xffu},
        33u,
        0u,
        false,
        {},
        0u,
        {26500, 26500, 23500, 23500},
        {1500, 1500, -1500, -1500},
    },
    {
        "Nagashi Mangan",
        "NAGASHI MANGAN!",
        HandOutcome::NagashiMangan,
        LimitTier::Mangan,
        5u,
        0u,
        "",
        "",
        {kT(0), kT(8), kT(9), kT(17), kT(18), kT(26), kT(27), kT(28), kT(29),
         kT(30), kT(31), kT(32), kT(33), 0xffu},
        27u,
        0u,
        false,
        {},
        0u,
        {33000, 23000, 23000, 21000},
        {8000, -2000, -2000, -4000},
    },
    {
        "Abortive Draw",
        "DRAW: SUUFON RENDA",
        HandOutcome::AbortiveSuufon,
        LimitTier::None,
        0u,
        0u,
        "",
        "",
        {},
        10u,
        0u,
        false,
        {},
        0u,
        {25000, 25000, 25000, 25000},
        {0, 0, 0, 0},
    },
};

const char *voiceShortName(u8 seat) {
  const char *full = voiceSeatCharacterName(seat);
  const char *p = full;
  while (*p != '\0') {
    if (p[0] == ':' && p[1] == ' ') {
      return p + 2;
    }
    ++p;
  }
  return full;
}

HandResult makeRtDummyResult(const RtPreset &p) {
  HandResult res{};
  res.outcome = p.outcome;
  if (p.outcome == HandOutcome::Ron || p.outcome == HandOutcome::Tsumo) {
    res.winnerCount = 1u;
    res.winners[0].seat = g_rtVoiceSeat;
    res.winners[0].score.tier = p.tier;
    res.winners[0].score.totalHan = p.totalHan;
    res.winners[0].score.yakumanMult = p.yakumanMult;
    res.riichiSticksWon = 1u;
  } else if (p.outcome == HandOutcome::ExhaustiveDraw) {
    res.tenpaiAtDraw[0] = true;
    res.tenpaiAtDraw[1] = true;
    res.tenpaiAtDraw[g_rtVoiceSeat] = true;
  } else if (p.outcome == HandOutcome::NagashiMangan) {
    res.tenpaiAtDraw[g_rtVoiceSeat] = true;
    res.nagashiWinners[g_rtVoiceSeat] = true;
  }
  return res;
}

void showRtSceneImmediate(bool clearScreen) {
  const RtPreset &p = kRtPresets[g_rtScene];
  const HandResult res = makeRtDummyResult(p);
  resetResultChromeState();
  g_rtRevealed = p.yakuCount;
  g_rtScoreShown = true;
  g_rtTimer = 0u;
  if (clearScreen) {
    g_rtNeedClear = true;
  }
  if (res.winnerCount > 0u) {
    playScoreRevealAudio(g_rtVoiceSeat, res.winners[0].score);
    triggerResultRevealAnim(res.winners[0].score);
  } else {
    playDrawResultAudio(res, g_rtVoiceSeat);
  }
  g_screenDirty = true;
  g_spritesDirty = true;
}

void startRtSceneFromBeginning() {
  const RtPreset &p = kRtPresets[g_rtScene];
  const HandResult res = makeRtDummyResult(p);
  resetResultChromeState();
  g_rtNeedClear = true;
  if (res.winnerCount > 0u) {
    g_rtRevealed = 0u;
    g_rtScoreShown = false;
    const bool isTsumo = (p.outcome == HandOutcome::Tsumo);
    const VoiceCue actCue = isTsumo ? VoiceCue::ActTsumo : VoiceCue::ActRon;
    playSfx(isTsumo ? SFX_TSUMO_ID : SFX_RON_ID);
    playSeatVoice(g_rtVoiceSeat, actCue);
    g_rtTimer = voiceHoldFrames(g_rtVoiceSeat, actCue);
  } else {
    g_rtRevealed = 0u;
    g_rtScoreShown = true;
    g_rtTimer = 0u;
    playDrawResultAudio(res, g_rtVoiceSeat);
  }
  g_screenDirty = true;
  g_spritesDirty = true;
}

void tickRtSequence(const RtPreset &p, const HandResult &res) {
  if (g_rtTimer == 0u) {
    return;
  }
  --g_rtTimer;
  if (g_rtTimer > 0u) {
    return;
  }
  if (g_rtRevealed < p.yakuCount) {
    const u8 idx = g_rtRevealed;
    ++g_rtRevealed;
    const VoiceCue vc = p.yaku[idx].cue;
    u8 hold = kResultYakuStepFrames;
    if constexpr (kSoundTestBankCount > 1u) {
      playSfx(SFX_YAKU_POP_ID);
      playSeatVoice(g_rtVoiceSeat, vc);
      hold = voiceHoldFrames(g_rtVoiceSeat, vc);
    } else {
      playSfx(SFX_CLACK_ID);
    }
    const bool bigWin =
        (res.winnerCount > 0u && res.winners[0].score.tier != LimitTier::None);
    if (g_rtRevealed < p.yakuCount) {
      g_rtTimer = hold;
    } else {
      const u8 minEndDelay =
          bigWin ? kResultBigScoreDelayFrames : kResultScoreDelayFrames;
      g_rtTimer = riichi::maxVal(hold, minEndDelay);
    }
    g_screenDirty = true;
    return;
  }
  g_rtScoreShown = true;
  if (res.winnerCount > 0u) {
    playScoreRevealAudio(g_rtVoiceSeat, res.winners[0].score);
    triggerResultRevealAnim(res.winners[0].score);
  }
  g_screenDirty = true;
  g_spritesDirty = true;
}

void drawRtWinnerScoreSummary(const RtPreset &p) {
  const int L = cps2::kScr1Left;
  const int T = cps2::kScr1Top;
  if (p.totalHan < 5u && p.yakumanMult == 0u) {
    static constexpr const char *kFuLbl[5] = {
        "Base", "Closed Ron", "Simple Ankou", "Terminal Ankou", "Round Up"};
    static constexpr const char *kFuVal[5] = {"20", "+10", "+4", "+8", "50"};
    for (int i = 0; i < 5; ++i) {
      cps2::Scroll1.print(L + 2, T + 17 + i, kPalMuted, kFuLbl[i]);
      cps2::Scroll1.print(L + 18, T + 17 + i, i == 4 ? kPalGold : kPalWhite,
                          kFuVal[i]);
    }
    cps2::Scroll1.print(L + 21, T + 21, kPalMuted, "Fu");
  }

  cps2::Scroll1.print(L + 40, T + 10, kPalWhite, "+1000");
  cps2::Scroll1.print(L + 26, T + 17, kPalGold, p.summaryLeft);
  int ptsLen = 0;
  while (p.summaryPts[ptsLen] != '\0') {
    ++ptsLen;
  }
  cps2::Scroll1.print(L + 42 - ptsLen, T + 17, kPalWhite, p.summaryPts);
  cps2::Scroll1.print(L + 43, T + 17, kPalMuted, "PTS");
}

void drawRtWinnerText(const RtPreset &p) {
  const int L = cps2::kScr1Left;
  const int T = cps2::kScr1Top;

  cps2::Scroll1.print(L + 2, T + 1, kPalGold, p.title);
  cps2::Scroll1.print(L + 40, T + 1, kPalGold, "East 1");
  cps2::Scroll1.print(L + 2, T + 2, kPalMuted, "Winner:");
  cps2::Scroll1.print(L + 10, T + 2, kPalGold, "YOU");
  cps2::Scroll1.print(L + 14, T + 2, kPalMuted, "East");
  if (p.outcome == HandOutcome::Ron) {
    cps2::Scroll1.print(L + 22, T + 2, kPalMuted, "From:");
    cps2::Scroll1.print(L + 28, T + 2, kPalWhite, "AI");
    cps2::Scroll1.print(L + 32, T + 2, kPalMuted, "South");
  }

  for (u8 i = 0u; i < p.yakuCount && i < g_rtRevealed; ++i) {
    const RtYakuLine &y = p.yaku[i];
    const int row = T + 8 + static_cast<int>(i);
    cps2::Scroll1.print(L + 2, row, y.namePal, y.name);
    if (y.withHan) {
      cps2::Scroll1.print(L + 18, row, y.valPal, y.val);
      cps2::Scroll1.print(L + 20, row, kPalMuted, "Han");
    } else {
      cps2::Scroll1.print(L + 16, row, y.valPal, y.val);
    }
  }

  cps2::Scroll1.print(L + 26, T + 8, kPalCyan, "Dora");
  cps2::Scroll1.print(L + 26, T + 12, p.hasUra ? kPalGold : kPalMuted,
                      "Ura Dora");

  if (g_rtScoreShown) {
    drawRtWinnerScoreSummary(p);
  }

  static constexpr const char *kWinds[4] = {"E", "S", "W", "N"};
  static constexpr const char *kSeats[4] = {"YOU", "AI ", "AI ", "AI "};
  for (int i = 0; i < 4; ++i) {
    const int row = T + 19 + i;
    const u8 pal = (i == 0) ? kPalGold : kPalWhite;
    cps2::Scroll1.print(L + 26, row, pal, kWinds[i]);
    cps2::Scroll1.print(L + 28, row, pal, kSeats[i]);
    const i32 shownScore =
        g_rtScoreShown ? p.scores[i] : (p.scores[i] - p.deltas[i]);
    printPaddedScore(L + 32, row, kPalWhite, shownScore);
    if (g_rtScoreShown && p.deltas[i] != 0) {
      printSigned(L + 39, row, p.deltas[i] > 0 ? kPalGreen : kPalRed,
                  p.deltas[i], true);
    }
  }
}

void drawRtDrawText(const RtPreset &p) {
  const int L = cps2::kScr1Left;
  const int T = cps2::kScr1Top;

  cps2::Scroll1.print(L + 2, T + 1, kPalGold, p.title);
  cps2::Scroll1.print(L + 2, T + 2, kPalGold, "East 3");
  cps2::Scroll1.print(L + 37, T + 1, kPalCyan, "Dora");

  if (p.outcome == HandOutcome::ExhaustiveDraw) {
    cps2::Scroll1.print(L + 35, T + 5, kPalCyan, "Waits");
    cps2::Scroll1.print(L + 2, T + 7, kPalGold, "E");
    cps2::Scroll1.print(L + 4, T + 7, kPalGold, "YOU");
    cps2::Scroll1.print(L + 2, T + 10, kPalGreen, "S");
    cps2::Scroll1.print(L + 4, T + 10, kPalWhite, "AI");
  } else if (p.outcome == HandOutcome::NagashiMangan) {
    cps2::Scroll1.print(L + 35, T + 5, kPalCyan, "Waits");
    cps2::Scroll1.print(L + 2, T + 7, kPalGold, "E");
    cps2::Scroll1.print(L + 4, T + 7, kPalGold, "YOU");
  }

  static constexpr const char *kWinds[4] = {"E", "S", "W", "N"};
  static constexpr const char *kSeats[4] = {"YOU", "AI ", "AI ", "AI "};
  for (int i = 0; i < 4; ++i) {
    const int row = T + 19 + i;
    const u8 pal = (i == 0) ? kPalGold : kPalWhite;
    cps2::Scroll1.print(L + 2, row, pal, kWinds[i]);
    cps2::Scroll1.print(L + 4, row, pal, kSeats[i]);
    printPaddedScore(L + 10, row, kPalWhite, p.scores[i]);
    if (p.deltas[i] != 0) {
      printSigned(L + 19, row, p.deltas[i] > 0 ? kPalGreen : kPalRed,
                  p.deltas[i], true);
    }
    if (p.outcome == HandOutcome::ExhaustiveDraw ||
        p.outcome == HandOutcome::NagashiMangan) {
      const bool tp = (p.outcome == HandOutcome::ExhaustiveDraw) ? (i < 2)
                                                                 : (i == 0);
      cps2::Scroll1.print(L + 29, row, tp ? kPalGreen : kPalMuted,
                          tp ? "Tenpai" : "Noten");
    }
  }
}

void drawRtFooterBar(const RtPreset &p) {
  const int L = cps2::kScr1Left;
  const int T = cps2::kScr1Top;

  cps2::Scroll1.print(L + 2, T + 25, kPalCyan, "<");
  printPadded(L + 4, T + 25, kPalCyan, p.label, 16);
  cps2::Scroll1.print(L + 20, T + 25, kPalCyan, ">");
  if constexpr (kSoundTestBankCount > 1u) {
    cps2::Scroll1.print(L + 23, T + 25, kPalMuted, "Voice:");
    printPadded(L + 30, T + 25, kPalWhite, voiceShortName(g_rtVoiceSeat), 16);
    cps2::Scroll1.print(L + 2, T + 26, kPalMuted,
                        "L/R:Scene U/D:Voice B1:Play B2:Back B3:Exit");
  } else {
    cps2::Scroll1.print(L + 2, T + 26, kPalMuted,
                        "L/R:Scene  B1:Replay  B2:Tile Back  B3:Exit");
  }
}

void drawRtWinSprites(GameObjBatch &batch, const RtPreset &p) {
  const u8 doraKind = riichi::doraFromIndicator(p.doraInd);
  int16_t x = 12;
  for (u8 i = 0u; i < 14u; ++i) {
    if (i == 13u) {
      x = static_cast<int16_t>(x + 5);
    }
    const u8 tid = p.hand[i];
    drawTallTile(batch, x, 27, tid, 7u);
    if (riichi::tileKind(tid) == doraKind || riichi::isAkaDoraId(tid, true)) {
      drawTallDoraGlint(batch, x, 27, 0u);
    }
    x = static_cast<int16_t>(x + 23);
  }
  for (u8 i = 0u; i < 5u; ++i) {
    const int16_t dx = static_cast<int16_t>(208 + i * 16);
    drawPondUprightOff(batch, dx, 74, i == 0u ? p.doraInd : kSprBackOff, 7u);
    drawPondUprightOff(batch, dx, 105,
                       (p.hasUra && i == 0u) ? p.uraInd : kSprBackOff, 7u);
  }
  if (g_rtScoreShown) {
    batch.draw(304, 76, TILES_FIRST_TILE + kSprTenbou1000, 0u, 7u);
  }
}

void drawRtDrawSprites(GameObjBatch &batch, const RtPreset &p) {
  for (u8 i = 0u; i < 5u; ++i) {
    drawPondUprightOff(batch, static_cast<int16_t>(296 + i * 16), 16,
                       i == 0u ? p.doraInd : kSprBackOff, 7u);
  }
  if (p.outcome == HandOutcome::AbortiveSuufon) {
    return;
  }
  const u8 rows = (p.outcome == HandOutcome::ExhaustiveDraw) ? 2u : 1u;
  const u8 doraKind = riichi::doraFromIndicator(p.doraInd);
  for (u8 r = 0u; r < rows; ++r) {
    const int16_t hy = static_cast<int16_t>(52 + r * 24);
    int16_t hx = 64;
    for (u8 i = 0u; i < 13u; ++i) {
      const u8 tid = p.hand[i];
      drawPondUpright(batch, hx, hy, tid, 7u);
      if (riichi::tileKind(tid) == doraKind ||
          riichi::isAkaDoraId(tid, true)) {
        drawPondDoraGlint(batch, hx, hy, true, 7u);
      }
      hx = static_cast<int16_t>(hx + 14);
    }
    drawPondUprightOff(batch, 280, hy, (r == 0u) ? 22u : 25u, 7u);
    if (r == 0u) {
      drawPondUprightOff(batch, 294, hy, 25u, 7u);
    }
  }
}

} // namespace

void openResultTest() {
  g_rtScene = 0u;
  g_rtVoiceSeat = 0u;
  g_rtBlueBack = g_blueTileBack;
  loadTilePalettes(g_rtBlueBack);
  g_screen = Screen::ResultTest;
  g_scroll2Screen = Screen::MatchOver;
  showRtSceneImmediate(true);
}

void drawResultTest() {
  const RtPreset &p = kRtPresets[g_rtScene];
  const HandResult res = makeRtDummyResult(p);
  const bool fullRedraw =
      g_rtNeedClear || (g_scroll1Screen != Screen::ResultTest);
  if (fullRedraw) {
    clearText();
    g_rtNeedClear = false;
    drawResultChrome(res, 0u, g_rtScoreShown);
    g_rtChromeScoreShown = g_rtScoreShown;
  } else if (g_rtChromeScoreShown != g_rtScoreShown) {
    drawResultChrome(res, 0u, g_rtScoreShown);
    g_rtChromeScoreShown = g_rtScoreShown;
  }
  if (res.winnerCount > 0u) {
    drawRtWinnerText(p);
  } else if (fullRedraw) {
    drawRtDrawText(p);
  }
  drawRtFooterBar(p);
}

void drawResultTestSprites(GameObjBatch &batch) {
  const RtPreset &p = kRtPresets[g_rtScene];
  if (p.outcome == HandOutcome::Ron || p.outcome == HandOutcome::Tsumo) {
    drawRtWinSprites(batch, p);
  } else {
    drawRtDrawSprites(batch, p);
  }
}

void updateResultTest() {
  const RtPreset &p = kRtPresets[g_rtScene];
  const HandResult res = makeRtDummyResult(p);
  tickRtSequence(p, res);
  tickResultChrome(res);
  if (advanceDoraAnimStep()) {
    g_spritesDirty = true;
  }

  if (g_input.pressed(cps2::Button::Left)) {
    g_rtScene = (g_rtScene == 0u) ? static_cast<u8>(kResultTestCount - 1u)
                                  : static_cast<u8>(g_rtScene - 1u);
    showRtSceneImmediate(true);
  } else if (g_input.pressed(cps2::Button::Right)) {
    g_rtScene = static_cast<u8>((g_rtScene + 1u) % kResultTestCount);
    showRtSceneImmediate(true);
  } else if (g_input.pressed(cps2::Button::B1) ||
             g_input.pressed(cps2::Button::Start)) {
    startRtSceneFromBeginning();
  } else if (g_input.pressed(cps2::Button::B2)) {
    g_rtBlueBack = !g_rtBlueBack;
    loadTilePalettes(g_rtBlueBack);
    playSfx(SFX_CLACK_ID);
    g_spritesDirty = true;
  } else if (g_input.pressed(cps2::Button::B3)) {
    loadTilePalettes(g_blueTileBack);
    playSfx(SFX_CANCEL_ID);
    g_screen = Screen::SystemMenu;
    fillFeltBackground(true);
    g_screenDirty = true;
  } else if constexpr (kSoundTestBankCount > 1u) {
    if (g_input.pressed(cps2::Button::Up)) {
      g_rtVoiceSeat =
          (g_rtVoiceSeat == 0u) ? 3u : static_cast<u8>(g_rtVoiceSeat - 1u);
      showRtSceneImmediate(!g_rtScoreShown);
    } else if (g_input.pressed(cps2::Button::Down)) {
      g_rtVoiceSeat = static_cast<u8>((g_rtVoiceSeat + 1u) % 4u);
      showRtSceneImmediate(!g_rtScoreShown);
    }
  }
}

} // namespace app
