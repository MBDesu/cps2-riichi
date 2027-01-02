#include "app_state.h"
#include "result_chrome.h"
#include "voices.h"

namespace app {
namespace {

const char *handResultTitle(const HandResult &res) {
  switch (res.outcome) {
  case HandOutcome::Tsumo: return "TSUMO!";
  case HandOutcome::Ron:
    return (res.winnerCount >= 2u) ? "MULTI RON!" : "RON!";
  case HandOutcome::ExhaustiveDraw: return "EXHAUSTIVE DRAW - RYUUKYOKU";
  case HandOutcome::NagashiMangan: return "NAGASHI MANGAN!";
  case HandOutcome::AbortiveKyuushuu: return "DRAW: KYUUSHUU KYUUHAI";
  case HandOutcome::AbortiveSuufon: return "DRAW: SUUFON RENDA";
  case HandOutcome::AbortiveSuuchaRiichi: return "DRAW: SUUCHA RIICHI";
  case HandOutcome::AbortiveSuukaikan: return "DRAW: SUUKAIKAN";
  case HandOutcome::AbortiveSanchahou: return "DRAW: SANCHAHOU - 3 RON";
  default: return "HAND OVER";
  }
}

void drawWinnerYakuLines(const WinnerEntry &w, bool closed) {
  const int col = cps2::kScr1Left + 2;
  const int T = cps2::kScr1Top;
  const bool dblYkm = g_game.rules().doubleYakuman;
  int row = T + 8;
  u8 shown = 0u;

  for (u8 y = 0u; y < static_cast<u8>(Yaku::Count) && row < T + 16 &&
                  shown < g_resultRevealed;
       ++y) {
    const Yaku yk = static_cast<Yaku>(y);
    if (!riichi::hasYaku(w.score.yakuBits, yk)) {
      continue;
    }
    cps2::Scroll1.print(col, row, kPalWhite, riichi::yakuName(yk));
    const u8 ym = riichi::yakumanValue(yk, dblYkm);
    if (w.score.yakumanMult > 0u || ym > 0u) {
      cps2::Scroll1.print(col + 14, row, kPalGold,
                          ym >= 2u ? " 2x Ykm" : "Yakuman");
    } else {
      printSigned(col + 16, row, kPalGold, riichi::yakuHanValue(yk, closed));
      cps2::Scroll1.print(col + 18, row, kPalMuted, "Han");
    }
    ++row;
    ++shown;
  }

  if (w.score.yakumanMult != 0u) {
    return;
  }
  const auto printDoraRow = [&](const char *lbl, u8 pal, u8 han) {
    if (han > 0u && row < T + 16 && shown < g_resultRevealed) {
      cps2::Scroll1.print(col, row, pal, lbl);
      printSigned(col + 16, row, pal, han);
      cps2::Scroll1.print(col + 18, row, kPalMuted, "Han");
      ++row;
      ++shown;
    }
  };
  printDoraRow("Dora", kPalCyan, w.score.doraHan);
  printDoraRow("Aka Dora", kPalRed, w.score.akaDoraHan);
  printDoraRow("Ura Dora", kPalGold, w.score.uraDoraHan);
}

int countDigits(i32 val) {
  u32 mag = (val < 0) ? static_cast<u32>(-val) : static_cast<u32>(val);
  int digits = (val < 0) ? 1 : 0;
  do {
    ++digits;
    mag /= 10u;
  } while (mag > 0u);
  return digits;
}

void drawWinnerScoreSummary(const HandResult &res, u8 wIdx,
                            const WinnerEntry &w) {
  const int L = cps2::kScr1Left;
  const int T = cps2::kScr1Top;
  const int rightCol = L + 26;

  if (wIdx == 0u && (res.honbaPaid > 0u || res.riichiSticksWon > 0u)) {
    int row = T + 10;
    if (res.riichiSticksWon > 0u) {
      printSigned(L + 40, row, kPalWhite,
                  static_cast<i32>(res.riichiSticksWon) * 1000, true);
      row = T + 14;
    }
    if (res.honbaPaid > 0u) {
      printSigned(L + 40, row, kPalWhite,
                  static_cast<i32>(res.honbaPaid) * 300, true);
    }
  }

  if (w.score.yakumanMult > 0u) {
    if (w.score.yakumanMult == 1u) {
      cps2::Scroll1.print(rightCol, T + 17, kPalGold, "YAKUMAN");
    } else {
      printSigned(rightCol, T + 17, kPalGold, w.score.yakumanMult);
      cps2::Scroll1.print(rightCol + 1, T + 17, kPalGold, "X YAKUMAN");
    }
  } else if (w.score.totalHan >= 5u) {
    const int hanDigits = countDigits(w.score.totalHan);
    printSigned(rightCol, T + 17, kPalGold, w.score.totalHan);
    cps2::Scroll1.print(rightCol + hanDigits + 1, T + 17, kPalGold, "HAN");
  } else {
    printSigned(rightCol, T + 17, kPalGold, w.score.totalHan);
    cps2::Scroll1.print(rightCol + 2, T + 17, kPalGold, "HAN");
    const int fuDigits = countDigits(w.score.fu);
    printSigned(rightCol + 6, T + 17, kPalGold, w.score.fu);
    cps2::Scroll1.print(rightCol + 6 + fuDigits + 1, T + 17, kPalGold, "FU");
    const char *tn = riichi::limitTierName(w.score.tier);
    if (tn[0] != '\0') {
      printUpper(L + 38, T + 12, kPalRed, tn);
    }
  }

  const int ptsDigits = countDigits(w.score.totalHandPoints);
  const int ptsCol = L + 42 - ptsDigits;
  printSigned(ptsCol, T + 17, kPalWhite, w.score.totalHandPoints);
  cps2::Scroll1.print(L + 43, T + 17, kPalMuted, "PTS");
}

const char *waitFuLabel(riichi::WaitType wt) {
  switch (wt) {
  case riichi::WaitType::Tanki: return "Pair Wait";
  case riichi::WaitType::Kanchan: return "Closed Wait";
  case riichi::WaitType::Penchan: return "Edge Wait";
  default: return "Wait";
  }
}

const char *meldFuLabel(const riichi::FuMeldEntry &e) {
  const bool isOpen = (e.flags & riichi::FuBreakdown::kMeldOpen) != 0u;
  const bool isKan = (e.flags & riichi::FuBreakdown::kMeldKan) != 0u;
  const bool isHon = (e.flags & riichi::FuBreakdown::kMeldHonor) != 0u;
  const bool isTerm = (e.flags & riichi::FuBreakdown::kMeldTerminal) != 0u;
  u8 kindIdx = 0u;
  if (isHon) {
    kindIdx = 2u;
  } else if (isTerm) {
    kindIdx = 1u;
  }
  const u8 tableIdx =
      static_cast<u8>((isKan ? 6u : 0u) + (isOpen ? 0u : 3u) + kindIdx);
  static constexpr const char *kLabels[12] = {
      "Simple Pon",
      "Terminal Pon",
      "Honor Pon",
      "Simple Ankou",
      "Terminal Ankou",
      "Honor Ankou",
      "Simple Minkan",
      "Terminal Minkan",
      "Honor Minkan",
      "Simple Ankan",
      "Terminal Ankan",
      "Honor Ankan",
  };
  return kLabels[tableIdx];
}

void drawFuValueLine(int col, int row, const char *label, u8 fu, bool plusSign,
                     bool withUnit, u8 labelPal, u8 valPal) {
  cps2::Scroll1.print(col, row, labelPal, label);
  const int digits = countDigits(fu) + (plusSign ? 1 : 0);
  const int valCol = (withUnit && digits >= 3) ? (col + 15) : (col + 16);
  printSigned(valCol, row, valPal, fu, plusSign);
  if (withUnit) {
    cps2::Scroll1.print(valCol + digits + 1, row, kPalMuted, "Fu");
  }
}

u8 countStandardFuRows(const HandScore &sc, bool hasRoundUp) {
  const riichi::FuBreakdown &fd = sc.fuDetail;
  u8 rows = 1u; // base
  if (fd.menzenRon > 0u) {
    ++rows;
  }
  if (fd.tsumo > 0u) {
    ++rows;
  }
  rows = static_cast<u8>(rows + fd.meldEntryCount);
  if (fd.pair > 0u) {
    ++rows;
  }
  if (fd.wait > 0u) {
    ++rows;
  }
  if (hasRoundUp) {
    ++rows;
  }
  return rows;
}

void drawFuBreakdownRow(const HandScore &sc) {
  if (sc.yakumanMult > 0u || sc.totalHan >= 5u) {
    return;
  }
  const int col = cps2::kScr1Left + 2;
  const int T = cps2::kScr1Top;
  const riichi::FuBreakdown &fd = sc.fuDetail;
  if (fd.base == 25u) {
    drawFuValueLine(col, T + 17, "Chiitoitsu", 25u, false, true, kPalMuted,
                    kPalWhite);
    return;
  }
  if (fd.pinfuTsumo) {
    drawFuValueLine(col, T + 17, "Pinfu Tsumo", 20u, false, true, kPalMuted,
                    kPalWhite);
    return;
  }
  if (fd.openPinfuPromote) {
    drawFuValueLine(col, T + 17, "Open Pinfu", 30u, false, true, kPalMuted,
                    kPalWhite);
    return;
  }

  const u8 raw = static_cast<u8>(fd.base + fd.menzenRon + fd.tsumo + fd.melds +
                                 fd.pair + fd.wait);
  const bool hasRoundUp = (raw != sc.fu);
  const u8 totalRows = countStandardFuRows(sc, hasRoundUp);
  int row = (totalRows > 6u) ? (T + 23 - static_cast<int>(totalRows))
                             : (T + 17);

  drawFuValueLine(col, row++, "Base", fd.base, false, false, kPalMuted,
                  kPalWhite);
  const auto addTerm = [&](u8 v, const char *lbl) {
    if (v > 0u && row <= T + 22) {
      drawFuValueLine(col, row++, lbl, v, true, false, kPalMuted, kPalWhite);
    }
  };
  addTerm(fd.menzenRon, "Closed Ron");
  addTerm(fd.tsumo, "Tsumo");
  for (u8 i = 0u; i < fd.meldEntryCount && i < 4u; ++i) {
    addTerm(fd.meldEntries[i].fu, meldFuLabel(fd.meldEntries[i]));
  }
  addTerm(fd.pair, "Valued Pair");
  addTerm(fd.wait, waitFuLabel(sc.waitType));
  if (hasRoundUp && row <= T + 22) {
    drawFuValueLine(col, row, "Round Up", sc.fu, false, true, kPalMuted,
                    kPalGold);
  }
}

void drawHandResultRoundTag(bool isDraw) {
  const int L = cps2::kScr1Left;
  const int T = cps2::kScr1Top;
  const char *wind = windFullName(g_game.roundWind());
  const i32 kyoku = static_cast<i32>(g_game.kyoku() + 1u);
  int windLen = 0;
  while (wind[windLen] != '\0') {
    ++windLen;
  }
  const int totalCols = windLen + 2;
  const int row = isDraw ? (T + 2) : (T + 1);
  const int col = isDraw ? (L + 2) : (L + 46 - totalCols);

  cps2::Scroll1.print(col, row, kPalGold, wind);
  printSigned(col + windLen + 1, row, kPalGold, kyoku);
}

void drawHandResultWinnerBody(const HandResult &res) {
  const int L = cps2::kScr1Left;
  const int T = cps2::kScr1Top;
  const u8 wIdx =
      (g_resultWinnerIdx < res.winnerCount) ? g_resultWinnerIdx : 0u;
  const WinnerEntry &w = res.winners[wIdx];
  const PlayerState &wp = g_game.player(w.seat);

  if (res.winnerCount >= 2u) {
    printSigned(L + 14, T + 1, kPalCyan, static_cast<i32>(wIdx + 1u));
    cps2::Scroll1.print(L + 15, T + 1, kPalMuted, "/");
    printSigned(L + 16, T + 1, kPalCyan, static_cast<i32>(res.winnerCount));
  }

  cps2::Scroll1.print(L + 2, T + 2, kPalMuted, "Winner:");
  cps2::Scroll1.print(L + 10, T + 2,
                      (w.seat == g_localSeat) ? kPalGold : kPalWhite,
                      seatLabel(w.seat));
  cps2::Scroll1.print(L + 14, T + 2, kPalMuted,
                      windFullName(g_game.seatWind(w.seat)));
  if (res.outcome == HandOutcome::Ron && res.loserSeat < kNumPlayers) {
    cps2::Scroll1.print(L + 22, T + 2, kPalMuted, "From:");
    cps2::Scroll1.print(L + 28, T + 2,
                        (res.loserSeat == g_localSeat) ? kPalGold : kPalWhite,
                        seatLabel(res.loserSeat));
    cps2::Scroll1.print(L + 32, T + 2, kPalMuted,
                        windFullName(g_game.seatWind(res.loserSeat)));
  }

  drawWinnerYakuLines(w, wp.isClosed());

  cps2::Scroll1.print(L + 26, T + 8, kPalCyan, "Dora");
  cps2::Scroll1.print(L + 26, T + 12,
                      (wp.riichi || wp.doubleRiichi) ? kPalGold : kPalMuted,
                      "Ura Dora");
  if (g_resultScoreShown) {
    drawWinnerScoreSummary(res, wIdx, w);
    drawFuBreakdownRow(w.score);
  }
}

void drawHandResultDrawBody(const HandResult &res) {
  const int L = cps2::kScr1Left;
  const int T = cps2::kScr1Top;
  cps2::Scroll1.print(L + 37, T + 1, kPalCyan, "Dora");
  if (res.outcome != HandOutcome::ExhaustiveDraw &&
      res.outcome != HandOutcome::NagashiMangan) {
    return;
  }
  u8 shownTenpai = 0u;
  for (u8 s = 0u; s < kNumPlayers; ++s) {
    if (!res.tenpaiAtDraw[s]) {
      continue;
    }
    const int r = T + 7 + static_cast<int>(shownTenpai) * 3;
    cps2::Scroll1.print(L + 2, r, s == g_localSeat ? kPalGold : kPalGreen,
                        windChar(g_game.seatWind(s)));
    cps2::Scroll1.print(L + 4, r, s == g_localSeat ? kPalGold : kPalWhite,
                        seatLabel(s));
    ++shownTenpai;
  }
  if (shownTenpai > 0u) {
    cps2::Scroll1.print(L + 37, T + 5, kPalCyan, "Waits");
  } else {
    cps2::Scroll1.print(L + 2, T + 6, kPalMuted, "All Noten");
  }
}

void drawLinkedReadyStatus(int col, int row, u8 seat, bool compact) {
  if (!g_linkedMode || !isSeatHuman(seat)) {
    return;
  }
  if (isSeatAutoDiscard(seat)) {
    cps2::Scroll1.print(col, row, kPalMuted, compact ? "DC" : "Auto ");
    return;
  }
  const bool ready = ((g_resultReadyMask & (1u << seat)) != 0u);
  const u8 pal = ready ? kPalGreen : kPalMuted;
  const char *okText = compact ? "OK" : "Ready";
  const char *waitText = compact ? ".." : "Wait ";
  cps2::Scroll1.print(col, row, pal, ready ? okText : waitText);
}

void drawHandResultScoreRow(const HandResult &res, u8 s, int r,
                            bool showTenpai, bool showUpdated) {
  const int L = cps2::kScr1Left;
  const bool isWinnerLayout = (res.winnerCount > 0u);
  const int baseCol = isWinnerLayout ? (L + 26) : (L + 2);
  const int col = isWinnerLayout ? (baseCol + 6) : (L + 10);
  const int deltaCol = isWinnerLayout ? (baseCol + 13) : (L + 19);
  const u8 seatPal = (s == g_localSeat) ? kPalGold : kPalWhite;

  cps2::Scroll1.print(baseCol, r, seatPal, windChar(g_game.seatWind(s)));
  cps2::Scroll1.print(baseCol + 2, r, seatPal, seatLabel(s));
  const i32 d = res.scoreDeltas[s];
  const i32 pts =
      showUpdated ? g_game.player(s).score : (g_game.player(s).score - d);
  printPaddedScore(col, r, kPalWhite, pts);
  if (showUpdated && d != 0) {
    printSigned(deltaCol, r, d > 0 ? kPalGreen : kPalRed, d, true);
  }
  if (!isWinnerLayout && showTenpai) {
    const bool tenpai = res.tenpaiAtDraw[s];
    cps2::Scroll1.print(L + 29, r, tenpai ? kPalGreen : kPalMuted,
                        tenpai ? "Tenpai" : "Noten");
  }
  if (showUpdated) {
    drawLinkedReadyStatus(isWinnerLayout ? (baseCol + 19) : (L + 37), r, s,
                          isWinnerLayout);
  }
}

void drawHandResultFooter(const HandResult &res, bool showUpdated) {
  const int L = cps2::kScr1Left;
  const int T = cps2::kScr1Top;
  const bool showTenpai = (res.outcome == HandOutcome::ExhaustiveDraw ||
                           res.outcome == HandOutcome::NagashiMangan);
  for (u8 s = 0u; s < kNumPlayers; ++s) {
    drawHandResultScoreRow(res, s, T + 19 + s, showTenpai, showUpdated);
  }
  if (!showUpdated) {
    return;
  }

  if (res.winnerCount >= 2u &&
      static_cast<u8>(g_resultWinnerIdx + 1u) < res.winnerCount) {
    printPadded(L + 8, T + 25, kPalCyan,
                "Press B1 / Start for next winner", 36);
  } else if (g_linkedMode && g_slaveHostDisconnected) {
    printPadded(L + 5, T + 25, kPalRed,
                "HOST DC - Waiting (Start+B3 Exit)", 38);
  } else if (g_linkedMode) {
    const u16 sec = framesToSec(g_resultReadyTimer);
    if (g_resultLocalReady) {
      cps2::Scroll1.print(L + 8, T + 25, kPalMuted,
                          "Ready! Waiting for players (");
      printSigned(L + 36, T + 25, kPalMuted, static_cast<i32>(sec));
      printPadded(L + 37 + (sec >= 10u ? 1 : 0), T + 25, kPalMuted, "s)", 4);
    } else {
      cps2::Scroll1.print(L + 8, T + 25, kPalMuted, "   ");
      cps2::Scroll1.print(L + 11, T + 25, kPalCyan,
                          "Press B1 / Start: Ready (");
      printSigned(L + 36, T + 25, kPalCyan, static_cast<i32>(sec));
      printPadded(L + 37 + (sec >= 10u ? 1 : 0), T + 25, kPalCyan, "s)", 4);
    }
  } else {
    printPadded(L + 10, T + 25, kPalCyan,
                "Press B1 / Start to continue", 32);
  }
}

void tickHandResultReveal(const HandResult &res, u8 curWIdx,
                          bool skipOrContinue) {
  if (skipOrContinue) {
    g_resultRevealed = g_resultTotalYaku;
    g_resultScoreShown = true;
    g_resultTimer = 0u;
    if (res.winnerCount > 0u) {
      const WinnerEntry &w = res.winners[curWIdx];
      playScoreRevealAudio(w.seat, w.score);
      triggerResultRevealAnim(w.score);
    }
    g_screenDirty = true;
    return;
  }
  if (g_resultTimer == 0u) {
    return;
  }
  --g_resultTimer;
  if (g_resultTimer > 0u) {
    return;
  }
  if (g_resultRevealed < g_resultTotalYaku) {
    const u8 rowIdx = g_resultRevealed;
    ++g_resultRevealed;
    const RevealAudioCue cue =
        (res.winnerCount > 0u)
            ? revealCueForWinnerRow(
                  res.winners[curWIdx], rowIdx,
                  g_game.seatWind(res.winners[curWIdx].seat),
                  g_game.roundWind())
            : RevealAudioCue{SFX_CLACK_ID, kResultYakuStepFrames, false};
    if (cue.hasVoice) {
      playSfx(SFX_YAKU_POP_ID);
    }
    playSfx(cue.sfxId);
    const bool bigWin =
        (res.winnerCount > 0u && isBigWinScore(res.winners[curWIdx].score));
    if (g_resultRevealed < g_resultTotalYaku) {
      g_resultTimer = cue.holdFrames;
    } else {
      const u8 minEndDelay =
          bigWin ? kResultBigScoreDelayFrames : kResultScoreDelayFrames;
      g_resultTimer = riichi::maxVal(cue.holdFrames, minEndDelay);
    }
    g_screenDirty = true;
    return;
  }
  g_resultScoreShown = true;
  if (res.winnerCount > 0u) {
    const WinnerEntry &w = res.winners[curWIdx];
    playScoreRevealAudio(w.seat, w.score);
    triggerResultRevealAnim(w.score);
  }
  g_screenDirty = true;
}

bool pumpHandResultLinkedEvents() {
  g_net.tick(packRuleConfig(g_game.rules()));
  NetEvent ev{};
  while (g_net.popEvent(ev)) {
    if (ev.type == NetEventType::ReturnTitle) {
      exitLinkedToTitle();
      return true;
    }
    if (!g_net.isHead() && ev.type == NetEventType::SeatAiTakeover) {
      applySeatAiTakeover(ev.seat);
    } else if (!g_net.isHead() && ev.type == NetEventType::SeatAutoMode) {
      applySeatAutoMode(ev.seat, ev.extra != 0u);
    } else if (!g_net.isHead() && ev.type == NetEventType::HostBeacon) {
      if (ev.extra != g_autoDiscardMask) {
        g_autoDiscardMask = ev.extra;
        g_net.setSuppressAutoPong(isSeatAutoDiscard(g_localSeat));
        g_screenDirty = true;
      }
    } else if (g_net.isHead() && ev.type == NetEventType::Pong) {
      if (ev.seat < kNumPlayers) {
        g_headRejoinProbePongMask = static_cast<u8>(
            g_headRejoinProbePongMask | (1u << ev.seat));
        if (isSeatAutoDiscard(ev.seat) &&
            ((g_seatAfkMask & (1u << ev.seat)) == 0u)) {
          restoreHeadSeatHuman(ev.seat);
        }
      }
    } else if (g_net.isHead() && ev.type == NetEventType::SeatBack) {
      if (ev.seat < kNumPlayers && isSeatAutoDiscard(ev.seat)) {
        restoreHeadSeatHuman(ev.seat);
      }
    } else if (g_net.isHead() && ev.type == NetEventType::RejoinReq) {
      handleHeadRejoinReq();
    } else if (g_net.isHead() && ev.type == NetEventType::RejoinAck) {
      if (g_headRejoinStreaming && ev.seat == g_headRejoinSeat) {
        g_headRejoinStreaming = false;
        g_headRejoinSeat = 0xffu;
        g_headRejoinCab = 0xffu;
      }
      if (ev.seat < kNumPlayers && isSeatAutoDiscard(ev.seat)) {
        restoreHeadSeatHuman(ev.seat);
      }
    } else if (!g_net.isHead() && ev.type == NetEventType::AdvanceHand &&
               ev.seq == g_netSeq) {
      ++g_netSeq;
      advanceHandCommon();
      return true;
    } else if (!g_net.isHead() && ev.type == NetEventType::PollResultReady &&
               ev.seq == g_netSeq) {
      const u8 merged = static_cast<u8>(
          ev.humanMask | (g_resultLocalReady ? (1u << g_localSeat) : 0u));
      if (merged != g_resultReadyMask) {
        g_resultReadyMask = merged;
        g_screenDirty = true;
      }
      if (ev.seat == g_localSeat && g_resultLocalReady) {
        g_net.sendResultReadyReply(ev.seq, g_localSeat);
      }
    } else if (g_net.isHead() && ev.type == NetEventType::ResultReadyReply &&
               ev.seq == g_netSeq && ev.seat < kNumPlayers) {
      const u8 nextMask =
          static_cast<u8>(g_resultReadyMask | (1u << ev.seat));
      if (nextMask != g_resultReadyMask) {
        g_resultReadyMask = nextMask;
        g_resultPollCooldown = 0u;
        g_screenDirty = true;
      }
    }
  }
  if (g_net.isHead()) {
    (void)tickHeadLinkMaintenance();
  } else if (tickSlaveLinkMaintenance()) {
    return true;
  }
  return false;
}

u8 nextUnreadyRemoteSeat() {
  const u8 start = (g_resultPollSeat < kNumPlayers)
                       ? static_cast<u8>((g_resultPollSeat + 1u) & 3u)
                       : 0u;
  for (u8 i = 0u; i < kNumPlayers; ++i) {
    const u8 s = static_cast<u8>((start + i) & 3u);
    if (s != g_localSeat && isSeatActiveHuman(s) &&
        ((g_resultReadyMask & (1u << s)) == 0u)) {
      return s;
    }
  }
  return 0xffu;
}

void tickLinkedHandResultReady(bool confirmPressed) {
  if (confirmPressed && !g_resultLocalReady) {
    g_resultLocalReady = true;
    g_resultReadyMask =
        static_cast<u8>(g_resultReadyMask | (1u << g_localSeat));
    g_resultPollCooldown = 0u;
    playSfx(SFX_CALL_ID);
    g_screenDirty = true;
  }

  if (g_resultReadyTimer > 0u) {
    const u16 prevSec = framesToSec(g_resultReadyTimer);
    --g_resultReadyTimer;
    if (framesToSec(g_resultReadyTimer) != prevSec) {
      g_screenDirty = true;
    }
  }

  if (!g_net.isHead() || g_headRejoinStreaming) {
    return;
  }
  const u8 activeHumans = static_cast<u8>(g_humanMask & ~g_autoDiscardMask);
  const bool allHumansReady =
      ((g_resultReadyMask & activeHumans) == activeHumans);
  if (allHumansReady || g_resultReadyTimer == 0u) {
    g_net.sendAdvanceHand(g_netSeq++);
    advanceHandCommon();
    return;
  }
  if (g_resultPollCooldown > 0u) {
    --g_resultPollCooldown;
    return;
  }
  const u8 target = nextUnreadyRemoteSeat();
  g_resultPollSeat = target;
  g_net.sendPollResultReady(g_netSeq, target, g_resultReadyMask);
  g_resultPollCooldown = kResultPollIntervalFrames;
}

void recordLocalWinnerStats(const HandResult &res) {
  bool recorded = false;
  for (u8 i = 0u; i < res.winnerCount; ++i) {
    if (res.winners[i].seat != g_localSeat) {
      continue;
    }
    recorded = true;
    ++g_nvram.handsWon;
    if (res.winners[i].score.yakumanMult > 0u) {
      ++g_nvram.yakumanCount;
    }
    const u8 maxYaku = riichi::minVal(static_cast<u8>(Yaku::Count),
                                      NvramSaveData::kYakuSlots);
    for (u8 y = 0u; y < maxYaku; ++y) {
      if (riichi::hasYaku(res.winners[i].score.yakuBits, static_cast<Yaku>(y)) &&
          g_nvram.yakuCounts[y] < 65535u) {
        ++g_nvram.yakuCounts[y];
      }
    }
  }
  if (recorded) {
    saveNvram();
  }
}

void printSignedTenths(int col, int row, i32 tenths) {
  u8 pal = kPalWhite;
  if (tenths > 0) {
    pal = kPalGreen;
  } else if (tenths < 0) {
    pal = kPalRed;
  }
  char buf[12]{};
  int pos = 0;
  u32 mag = 0u;
  if (tenths < 0) {
    buf[pos++] = '-';
    mag = static_cast<u32>(-tenths);
  } else {
    if (tenths > 0) {
      buf[pos++] = '+';
    }
    mag = static_cast<u32>(tenths);
  }
  const u32 whole = mag / 10u;
  const u32 frac = mag % 10u;
  char rev[8]{};
  int r = 0;
  u32 w = whole;
  do {
    rev[r++] = static_cast<char>('0' + (w % 10u));
    w /= 10u;
  } while (w > 0u);
  while (r > 0) {
    buf[pos++] = rev[--r];
  }
  buf[pos++] = '.';
  buf[pos++] = static_cast<char>('0' + frac);
  buf[pos] = '\0';
  cps2::Scroll1.print(col, row, pal, buf);
}

} // namespace

void onHandTransition() {
  if (g_game.phase() == TurnPhase::HandOver) {
    g_yakuHelpOpen = false;
    g_scoreDiffHeld = false;
    g_dealInConfirmTile = kInvalidTile;
    g_dealInConfirmTimer = 0u;
    g_callSubMenu = CallSubMenu::None;
    g_bannerTimer = 0u;
    g_bannerSeat = 0xffu;
    g_bannerText = nullptr;
    g_handIntroFrame = kIntroDone;
    g_resultReadyMask = 0u;
    g_resultLocalReady = false;
    g_resultReadyTimer = kResultReadyTimeoutFrames;
    g_resultPollSeat = 0xffu;
    g_resultPollCooldown = 0u;
    const HandResult &res = g_game.lastResult();
    if (res.winnerCount > 0u) {
      recordLocalWinnerStats(res);
      startWinnerReveal(0u);
      const bool isTsumo = (res.outcome == HandOutcome::Tsumo);
      playSfx(isTsumo ? SFX_TSUMO_ID : SFX_RON_ID);
      playSeatVoice(res.winners[0].seat,
                    isTsumo ? VoiceCue::ActTsumo : VoiceCue::ActRon);
    } else {
      g_resultWinnerIdx = 0u;
      g_resultTotalYaku = 0u;
      g_resultRevealed = 0u;
      g_resultScoreShown = true;
      g_resultTimer = 0u;
      playDrawResultAudio(res, g_localSeat);
    }
    g_screen = Screen::HandResult;
    fillFeltBackground(true);
    g_screenDirty = true;
  } else if (g_game.phase() == TurnPhase::MatchOver) {
    g_yakuHelpOpen = false;
    g_scoreDiffHeld = false;
    g_noCallMode = false;
  g_autoWinMode = false;
    g_dealInConfirmTile = kInvalidTile;
    g_dealInConfirmTimer = 0u;
    g_callSubMenu = CallSubMenu::None;
    g_bannerTimer = 0u;
    g_bannerSeat = 0xffu;
    g_bannerText = nullptr;
    g_handIntroFrame = kIntroDone;
    ++g_nvram.gamesPlayed;
    const auto rank = g_game.standings();
    if (rank[0] == g_localSeat) {
      ++g_nvram.firstPlaces;
    }
    g_nvram.bestScore =
        riichi::maxVal(g_nvram.bestScore, g_game.player(g_localSeat).score);
    saveNvram();
    g_screen = Screen::MatchOver;
    fillFeltBackground(true);
    g_screenDirty = true;
    playSfx((rank[0] == g_localSeat) ? SFX_RANK1_ID : SFX_RANK234_ID);
  }
}

void advanceHandCommon() {
  g_game.advanceAfterHand();
  if (g_game.phase() == TurnPhase::MatchOver) {
    onHandTransition();
    return;
  }
  g_blueTileBack = !g_blueTileBack;
  loadTilePalettes(g_blueTileBack);
  selectDefaultHandCursor();
  g_riichiSelectMode = false;
  g_riichiOpenSelected = false;
  g_kanSelectMode = false;
  g_scoreDiffHeld = false;
  g_noCallMode = false;
  g_autoWinMode = false;
  g_dealInConfirmTile = kInvalidTile;
  g_dealInConfirmTimer = 0u;
  g_callSubMenu = CallSubMenu::None;
  g_bannerTimer = 0u;
  g_bannerSeat = 0xffu;
  g_bannerText = nullptr;
  g_aiWaitFrames = 14u;
  g_riichiAutoDiscardFrames = g_game.rules().fastAi ? 6u : 18u;
  resetNetTurnFlags();
  if (g_linkedMode) {
    resetLinkedHandTimers();
  }
  g_yakuHelpOpen = false;
  g_handIntroFrame = 0u;
  g_screen = Screen::Table;
  fillFeltBackground(false);
  g_humanLegalDirty = true;
  g_screenDirty = true;
  playSfx(SFX_SHUFFLE_ID);
}

void startWinnerReveal(u8 idx) {
  const HandResult &res = g_game.lastResult();
  g_resultWinnerIdx = idx;
  g_resultTotalYaku = countWinnerYakuRows(res.winners[idx]);
  g_resultRevealed = 0u;
  g_resultScoreShown = false;
  g_scroll1Screen = Screen::MatchOver;
  resetResultChromeState();
  const VoiceCue openCue = (res.outcome == HandOutcome::Tsumo)
                               ? VoiceCue::ActTsumo
                               : VoiceCue::ActRon;
  g_resultTimer = voiceHoldFrames(res.winners[idx].seat, openCue);
}

void updateHandResultScreen() {
  if (g_linkedMode && pumpHandResultLinkedEvents()) {
    return;
  }

  const bool skipOrContinue =
      g_input.pressed(cps2::Button::B1) || g_input.pressed(cps2::Button::Start);
  const HandResult &res = g_game.lastResult();
  const u8 curWIdx =
      (g_resultWinnerIdx < res.winnerCount) ? g_resultWinnerIdx : 0u;

  tickResultChrome(res);
  if (advanceDoraAnimStep()) {
    g_spritesDirty = true;
  }

  if (!g_resultScoreShown) {
    tickHandResultReveal(res, curWIdx, skipOrContinue);
    return;
  }
  if (res.winnerCount >= 2u &&
      static_cast<u8>(g_resultWinnerIdx + 1u) < res.winnerCount) {
    if (skipOrContinue) {
      const u8 nextIdx = static_cast<u8>(g_resultWinnerIdx + 1u);
      startWinnerReveal(nextIdx);
      playSfx(SFX_RON_ID);
      playSeatVoice(res.winners[nextIdx].seat, VoiceCue::ActRon);
      g_screenDirty = true;
    }
    return;
  }
  if (g_linkedMode) {
    tickLinkedHandResultReady(skipOrContinue);
  } else if (skipOrContinue) {
    advanceHandCommon();
  }
}

void updateMatchOverScreen() {
  if (!g_input.pressed(cps2::Button::B1) &&
      !g_input.pressed(cps2::Button::Start)) {
    return;
  }
  if (g_linkedMode) {
    exitLinkedToTitle();
  } else {
    g_screen = Screen::Title;
    fillFeltBackground(false);
    g_screenDirty = true;
  }
}

void drawHandResultText() {
  static bool s_drawnScoreShown = false;
  const int L = cps2::kScr1Left;
  const int T = cps2::kScr1Top;
  const HandResult &res = g_game.lastResult();

  const u8 wIdx =
      (g_resultWinnerIdx < res.winnerCount) ? g_resultWinnerIdx : 0u;
  const bool fullRedraw = (g_scroll1Screen != Screen::HandResult);
  if (fullRedraw) {
    clearText();
    drawResultChrome(res, wIdx, g_resultScoreShown);
    s_drawnScoreShown = g_resultScoreShown;
    cps2::Scroll1.print(L + 2, T + 1, kPalGold, handResultTitle(res));
    drawHandResultRoundTag(res.winnerCount == 0u);
  } else if (g_resultScoreShown != s_drawnScoreShown) {
    drawResultChrome(res, wIdx, g_resultScoreShown);
    s_drawnScoreShown = g_resultScoreShown;
  }

  if (res.winnerCount > 0u) {
    drawHandResultWinnerBody(res);
  } else if (fullRedraw) {
    drawHandResultDrawBody(res);
  }
  if (g_resultScoreShown || fullRedraw) {
    drawHandResultFooter(res, g_resultScoreShown);
  }
}

void drawMatchOverText() {
  clearText();
  const int L = cps2::kScr1Left;
  const int T = cps2::kScr1Top;

  cps2::Scroll1.print(L + 15, T + 4, kPalGold, "MATCH COMPLETE");
  const RuleConfig &rules = g_game.rules();
  const bool showUma =
      (rules.uma != UmaMode::None) || (rules.oka && !rules.start30000);
  Array<i32, kNumPlayers> scores{};
  for (u8 s = 0u; s < kNumPlayers; ++s) {
    scores[s] = g_game.player(s).score;
  }
  const auto uma = riichi::computeFinalUmaTenths(scores, rules);
  const auto rank = g_game.standings();
  static constexpr const char *kOrd[4] = {"1ST", "2ND", "3RD", "4TH"};

  if (showUma) {
    cps2::Scroll1.print(L + 7, T + 7, kPalMuted, "Rank");
    cps2::Scroll1.print(L + 13, T + 7, kPalMuted, "Player");
    cps2::Scroll1.print(L + 21, T + 7, kPalMuted, "Score");
    cps2::Scroll1.print(L + 31, T + 7, kPalMuted, "Final");
  }
  for (u8 i = 0u; i < kNumPlayers; ++i) {
    const u8 s = rank[i];
    const int r = T + 9 + i * 2;
    const u8 pal = (i == 0u || s == g_localSeat) ? kPalGold : kPalWhite;
    if (showUma) {
      cps2::Scroll1.print(L + 7, r, pal, kOrd[i]);
      cps2::Scroll1.print(L + 13, r, pal, seatLabel(s));
      printPaddedScore(L + 21, r, pal, scores[s]);
      printSignedTenths(L + 31, r, uma[s]);
    } else {
      cps2::Scroll1.print(L + 10, r, pal, kOrd[i]);
      cps2::Scroll1.print(L + 15, r, pal, seatLabel(s));
      printPaddedScore(L + 22, r, pal, scores[s]);
    }
  }
  cps2::Scroll1.print(L + 9, T + 22, kPalCyan, "Press B1 / Start for Title");
}

void startNewMatch() {
  g_linkedMode = false;
  g_localSeat = 0u;
  g_humanMask = 0x01u;
  g_autoDiscardMask = 0u;
  g_seatAfkMask = 0u;
  g_slaveHostSilenceFrames = 0u;
  g_slaveHostDisconnected = false;
  g_headRejoinStreaming = false;
  g_headRejoinProbeFrames = 0u;
  g_netSeq = 0u;
  resetNetTurnFlags();

  const u32 seed = g_vblankCount ^ 0x9e3779b9u;
  g_game.startMatch(g_nvram.rules, seed);
  g_blueTileBack = false;
  loadTilePalettes(g_blueTileBack);
  selectDefaultHandCursor();
  g_riichiSelectMode = false;
  g_riichiOpenSelected = false;
  g_kanSelectMode = false;
  g_scoreDiffHeld = false;
  g_noCallMode = false;
  g_autoWinMode = false;
  g_dealInConfirmTile = kInvalidTile;
  g_dealInConfirmTimer = 0u;
  g_callSubMenu = CallSubMenu::None;
  g_bannerTimer = 0u;
  g_bannerSeat = 0xffu;
  g_bannerText = nullptr;
  g_aiWaitFrames = 14u;
  g_riichiAutoDiscardFrames = g_game.rules().fastAi ? 6u : 18u;
  g_bannerTimer = 0u;
  g_bannerSeat = 0xffu;
  g_bannerText = nullptr;
  g_yakuHelpOpen = false;
  g_handIntroFrame = 0u;
  g_screen = Screen::Table;
  fillFeltBackground(false);
  g_humanLegalDirty = true;
  g_screenDirty = true;
  playSfx(SFX_SHUFFLE_ID);
}

void startLinkedMatch(u32 ruleBits, u32 seed, u8 humanMask, u8 localSeat,
                      u8 seatMap) {
  g_linkedMode = true;
  g_localSeat = localSeat;
  g_humanMask = humanMask;
  g_autoDiscardMask = 0u;
  g_seatAfkMask = 0u;
  g_seatMap = seatMap;
  g_netSeq = 0u;
  for (u8 &timeout : g_linkedConsecTimeouts) {
    timeout = 0u;
  }
  g_dcNoticeTimer = 0u;
  g_dcNoticePlayerIdx = 0xffu;
  g_dcNoticeMode = 0u;
  g_headBeaconTimer = 0u;
  g_slaveHostSilenceFrames = 0u;
  g_slaveHostDisconnected = false;
  g_headRejoinStreaming = false;
  g_headRejoinSeat = 0xffu;
  g_headRejoinCab = 0xffu;
  g_headRejoinOffset = 0u;
  g_headRejoinWaitAckFrames = 0u;
  g_headRejoinProbeFrames = 0u;
  g_headRejoinProbePongMask = 0u;
  g_net.setSuppressAutoPong(false);
  resetNetTurnFlags();
  resetLinkedHandTimers();

  g_game.startMatch(riichi::unpackRuleConfig(ruleBits), seed);
  g_blueTileBack = false;
  loadTilePalettes(g_blueTileBack);
  selectDefaultHandCursor();
  g_riichiSelectMode = false;
  g_riichiOpenSelected = false;
  g_kanSelectMode = false;
  g_scoreDiffHeld = false;
  g_noCallMode = false;
  g_autoWinMode = false;
  g_dealInConfirmTile = kInvalidTile;
  g_dealInConfirmTimer = 0u;
  g_callSubMenu = CallSubMenu::None;
  g_bannerTimer = 0u;
  g_bannerSeat = 0xffu;
  g_bannerText = nullptr;
  g_aiWaitFrames = 14u;
  g_riichiAutoDiscardFrames = g_game.rules().fastAi ? 6u : 18u;
  g_bannerTimer = 0u;
  g_bannerSeat = 0xffu;
  g_bannerText = nullptr;
  g_yakuHelpOpen = false;
  g_handIntroFrame = 0u;
  g_screen = Screen::Table;
  fillFeltBackground(false);
  g_humanLegalDirty = true;
  g_screenDirty = true;
  playSfx(SFX_SHUFFLE_ID);
}

void applyRejoinSnapshot(const NetEvent &ev) {
  u8 *dst = reinterpret_cast<u8 *>(&g_game);
  for (u16 i = 0u; i < static_cast<u16>(sizeof(GameState)); ++i) {
    dst[i] = g_snapBuf[i];
  }
  g_linkedMode = true;
  g_localSeat = ev.seat;
  g_humanMask = ev.humanMask;
  g_seatMap = ev.seatMap;
  g_autoDiscardMask =
      static_cast<u8>(ev.lobbyFlags & ~(1u << g_localSeat));
  g_seatAfkMask = 0u;
  g_netSeq = ev.seq;
  for (u8 &timeout : g_linkedConsecTimeouts) {
    timeout = 0u;
  }
  g_dcNoticeTimer = 0u;
  g_dcNoticePlayerIdx = 0xffu;
  g_dcNoticeMode = 0u;
  g_slaveHostSilenceFrames = 0u;
  g_slaveHostDisconnected = false;
  g_net.setSuppressAutoPong(false);
  resetNetTurnFlags();
  resetLinkedHandTimers();

  g_blueTileBack = false;
  loadTilePalettes(g_blueTileBack);
  selectDefaultHandCursor();
  g_riichiSelectMode = false;
  g_riichiOpenSelected = false;
  g_kanSelectMode = false;
  g_scoreDiffHeld = false;
  g_noCallMode = false;
  g_autoWinMode = false;
  g_dealInConfirmTile = kInvalidTile;
  g_dealInConfirmTimer = 0u;
  g_callSubMenu = CallSubMenu::None;
  g_aiWaitFrames = 14u;
  g_riichiAutoDiscardFrames = g_game.rules().fastAi ? 6u : 18u;
  g_yakuHelpOpen = false;
  g_handIntroFrame = kIntroDone;
  setBanner("REJOINED!", g_localSeat, 150u);

  if (ev.extra == 1u && g_game.phase() == TurnPhase::HandOver) {
    g_resultWinnerIdx = 0u;
    g_resultScoreShown = true;
    g_resultReadyMask = static_cast<u8>(ev.ruleBits & 0x0fu);
    g_resultLocalReady = false;
    g_resultReadyTimer = kResultReadyTimeoutFrames;
    g_screen = Screen::HandResult;
  } else {
    g_screen = Screen::Table;
    fillFeltBackground(false);
  }
  g_humanLegalDirty = true;
  g_screenDirty = true;
  g_net.sendRejoinAck(g_localSeat);
  playSfx(SFX_CALL_ID);
}

} // namespace app
