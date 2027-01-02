#include "app_state.h"
#include "yaku_help.h"

namespace app {
namespace {

bool isWaitMaskFuriten(const PlayerState &me, WaitMask wm,
                       u8 discardedKind) {
  if (riichi::waitMaskHas(wm, discardedKind) || me.tempFuriten ||
      me.riichiFuriten) {
    return true;
  }
  for (u8 i = 0u; i < me.discardCount; ++i) {
    if (riichi::waitMaskHas(wm, riichi::tileKind(me.discards[i].tileId))) {
      return true;
    }
  }
  return false;
}

void printCompassDiff(int col, int row, i32 diff) {
  cps2::Scroll1.print(col, row, kPalWhite, "      ");
  if (diff == 0) {
    cps2::Scroll1.print(col, row, kPalWhite, "0");
    return;
  }
  const u8 pal = (diff > 0) ? kPalRed : kPalGreen;
  printSigned(col, row, pal, diff, true);
}

const char *rankOrdinalLabel(u8 seat) {
  static constexpr const char *kRanks[4] = {"1ST", "2ND", "3RD", "4TH"};
  const auto order = g_game.standings();
  for (u8 i = 0u; i < kNumPlayers; ++i) {
    if (order[i] == seat) {
      return kRanks[i];
    }
  }
  return "1ST";
}

void drawCompassHud(u8 sBot, u8 sRight, u8 sTop, u8 sLeft, u8 focusSeat,
                    bool hasBannerSeat) {
  const int L = cps2::kScr1Left;
  const int T = cps2::kScr1Top;

  const auto windPal = [focusSeat, hasBannerSeat](u8 seat) -> u8 {
    if (hasBannerSeat && seat == focusSeat) {
      return kPalGold;
    }
    if (g_game.seatWind(seat) == Wind::East) {
      return kPalRed;
    }
    return (focusSeat == seat) ? kPalGold : kPalCyan;
  };
  const auto scorePal = [focusSeat](u8 seat) -> u8 {
    return (focusSeat == seat) ? kPalGold : kPalWhite;
  };

  const i32 myScore = g_game.player(sBot).score;
  cps2::Scroll1.print(L + 20, T + 9, windPal(sTop),
                      windChar(g_game.seatWind(sTop)));
  cps2::Scroll1.print(L + 17, T + 10, windPal(sLeft),
                      windChar(g_game.seatWind(sLeft)));
  cps2::Scroll1.print(L + 30, T + 10, windPal(sRight),
                      windChar(g_game.seatWind(sRight)));
  cps2::Scroll1.print(L + 20, T + 12, windPal(sBot),
                      windChar(g_game.seatWind(sBot)));

  if (g_scoreDiffHeld) {
    printCompassDiff(L + 22, T + 9, g_game.player(sTop).score - myScore);
    printCompassDiff(L + 15, T + 11, g_game.player(sLeft).score - myScore);
    printCompassDiff(L + 28, T + 11, g_game.player(sRight).score - myScore);
    cps2::Scroll1.print(L + 22, T + 12, kPalGold, "      ");
    cps2::Scroll1.print(L + 22, T + 12, kPalGold, rankOrdinalLabel(sBot));
  } else {
    printPaddedScore(L + 22, T + 9, scorePal(sTop), g_game.player(sTop).score);
    printPaddedScore(L + 15, T + 11, scorePal(sLeft),
                     g_game.player(sLeft).score);
    printPaddedScore(L + 28, T + 11, scorePal(sRight),
                     g_game.player(sRight).score);
    printPaddedScore(L + 22, T + 12, scorePal(sBot), myScore);
  }

  if (g_bannerTimer > 0u && g_bannerText != nullptr) {
    cps2::Scroll1.print(L + 21, T + 10, kPalGold, g_bannerText);
  } else {
    const int roundCol =
        (g_game.roundWind() == Wind::South) ? (L + 20) : (L + 21);
    cps2::Scroll1.print(roundCol, T + 10, kPalGold,
                        windFullName(g_game.roundWind()));
    printSigned(L + 26, T + 10, kPalGold,
                static_cast<i32>(g_game.kyoku() + 1u));
  }
  const i32 rem = static_cast<i32>(g_game.remainingLiveTiles());
  cps2::Scroll1.print(L + 22, T + 11, kPalMuted, "x");
  printSigned(L + 24, T + 11, rem <= 10 ? kPalRed : kPalCyan, rem);
}

void drawWaitsHeader(u8 sBot, bool myTurnNow, bool humanCalling) {
  const int L = cps2::kScr1Left;
  const int T = cps2::kScr1Top;
  if (computeOpponentOpenWaits(sBot) != 0u) {
    cps2::Scroll1.print(L + 6, T + 17, kPalRed, "OPEN WAIT:");
  }
  if ((humanCalling && g_callSubMenu != CallSubMenu::None) ||
      (myTurnNow && g_kanSelectMode)) {
    return;
  }
  bool waitFuriten = false;
  const WaitMask dispWaits = computeDisplayedWaits(myTurnNow, waitFuriten);
  if (dispWaits == 0u) {
    return;
  }
  cps2::Scroll1.print(L + 30, T + 16, waitFuriten ? kPalRed : kPalGreen,
                      waitFuriten ? "FURI" : "WAIT");
  const TileCounts vis = g_game.visibleCountsFor(sBot);
  u8 shown = 0u;
  for (u8 k = 0u; k < kNumTileKinds && shown < 7u; ++k) {
    if (!riichi::waitMaskHas(dispWaits, k)) {
      continue;
    }
    const i32 rem = (vis[k] < 4u) ? static_cast<i32>(4u - vis[k]) : 0;
    u8 cPal = (rem > 0) ? kPalCyan : kPalMuted;
    if (waitFuriten && rem > 0) {
      cPal = kPalRed;
    }
    printSigned(L + 30 + static_cast<int>(shown) * 2, T + 17, cPal, rem);
    ++shown;
  }
}

u8 textCols(const char *s) {
  u8 n = 0u;
  while (s[n] != '\0') {
    ++n;
  }
  return n;
}

void emitPill(int col, int row, const char *text, u8 textPal, u8 btnPal,
              u8 len, bool selected = false) {
  cps2::Scroll1.print(col, row, textPal, text);
  pushHudButton(col, row, 0u, len, btnPal, selected);
}

void emitKeyPill(int col, int row, const char *key, const char *label,
                 u8 keyPal, u8 lblPal, u8 btnPal, bool selected = false) {
  const u8 keyLen = textCols(key);
  const u8 lblLen = textCols(label);
  cps2::Scroll1.print(col, row, keyPal, key);
  cps2::Scroll1.print(col + static_cast<int>(keyLen) + 1, row, lblPal, label);
  pushHudButton(col, row, keyLen,
                static_cast<u8>(keyLen + 1u + lblLen), btnPal, selected);
}

void drawFuritenWarning(u8 sBot, bool myTurnNow, bool humanCalling) {
  const int L = cps2::kScr1Left;
  const int T = cps2::kScr1Top;
  const PlayerState &me = g_game.player(sBot);
  if (humanCalling) {
    if (g_callSubMenu == CallSubMenu::None &&
        g_humanLegal.hasType(ActionType::Ron)) {
      const bool perm = (me.riichi || me.doubleRiichi);
      emitPill(L + 15, T + 20,
               perm ? "PASS: PERM FURITEN" : "PASS: TEMP FURITEN", kPalWhite,
               kObjPalBtnAlert, 18u);
    }
    return;
  }
  if (!myTurnNow || g_kanSelectMode || me.riichi || me.doubleRiichi) {
    return;
  }
  bool willFuri = false;
  const WaitMask wm = computeDiscardWaits(true, willFuri);
  if (wm != 0u && willFuri) {
    emitPill(L + 17, T + 20, "FURITEN WAIT", kPalWhite, kObjPalBtnAlert, 12u);
  }
}

void appendOpenDealInHud(u8 sBot, bool myTurnNow, int &hudX) {
  const PlayerState &me = g_game.player(sBot);
  if (!myTurnNow || me.riichi || me.doubleRiichi || me.handCount == 0u ||
      g_handCursor >= me.handCount) {
    return;
  }
  const WaitMask oppOpen = computeOpponentOpenWaits(sBot);
  const u8 tid = me.hand[g_handCursor];
  if (oppOpen == 0u || !riichi::waitMaskHas(oppOpen, riichi::tileKind(tid))) {
    return;
  }
  const int row = cps2::kScr1Top + 22;
  if (g_game.rules().openRiichi == OpenRiichiMode::BlockDealIn &&
      !isActionLegal(g_humanLegal,
                     Action{.type = ActionType::Discard, .tileId = tid})) {
    emitPill(hudX, row, "BLOCKED", kPalWhite, kObjPalBtnAlert, 7u);
    hudX += 8;
    return;
  }
  if (g_game.rules().openRiichi == OpenRiichiMode::YakumanDealIn) {
    const bool armed = (g_dealInConfirmTimer > 0u && g_dealInConfirmTile == tid);
    const bool compact = (hudX > cps2::kScr1Left + 8);
    if (armed) {
      const char *txt = compact ? "AGAIN!" : "PRESS AGAIN!";
      const u8 len = compact ? 6u : 12u;
      emitPill(hudX, row, txt, kPalGold, kObjPalBtnAlert, len, true);
      hudX += static_cast<int>(len) + 1;
    } else {
      emitPill(hudX, row, "DEAL-IN!", kPalWhite, kObjPalBtnAlert, 8u);
      hudX += 9;
    }
  }
}

u8 formatTopCallLabel(ActionType type, char (&label)[6]) {
  switch (type) {
  case ActionType::Ron:
    label[0] = 'R';
    label[1] = 'O';
    label[2] = 'N';
    label[3] = '!';
    return 4u;
  case ActionType::Pon:
    label[0] = 'P';
    label[1] = 'O';
    label[2] = 'N';
    return 3u;
  case ActionType::Daiminkan:
    label[0] = 'K';
    label[1] = 'A';
    label[2] = 'N';
    return 3u;
  case ActionType::Chii:
    label[0] = 'C';
    label[1] = 'H';
    label[2] = 'I';
    label[3] = 'I';
    return 4u;
  default:
    label[0] = 'P';
    label[1] = 'A';
    label[2] = 'S';
    label[3] = 'S';
    return 4u;
  }
}

u8 formatSubCallLabel(const CallSlot &slot, bool compactBack,
                      char (&label)[6]) {
  if (slot.isBack) {
    if (compactBack) {
      label[0] = 'N';
      label[1] = 'O';
      return 2u;
    }
    label[0] = 'B';
    label[1] = 'A';
    label[2] = 'C';
    label[3] = 'K';
    return 4u;
  }
  u8 pair[2] = {slot.action.meldTileA, slot.action.meldTileB};
  riichi::sortAscending(pair, 2u);
  const bool aka = g_game.rules().akaDora;
  const auto tileChar = [aka](u8 tid) -> char {
    if (riichi::isAkaDoraId(tid, aka)) {
      return '0';
    }
    return static_cast<char>('0' + riichi::tileNumber(riichi::tileKind(tid)));
  };
  label[0] = tileChar(pair[0]);
  label[1] = '-';
  label[2] = tileChar(pair[1]);
  return 3u;
}

bool callSlotUsesAka(const CallSlot &slot) {
  if (slot.isBack || slot.opensSubMenu) {
    return false;
  }
  const bool aka = g_game.rules().akaDora;
  return riichi::isAkaDoraId(slot.action.meldTileA, aka) ||
         riichi::isAkaDoraId(slot.action.meldTileB, aka);
}

u8 callButtonPal(const CallSlot &slot) {
  if (slot.isBack || slot.action.type == ActionType::Pass) {
    return kObjPalBtnSlate;
  }
  if (slot.action.type == ActionType::Ron ||
      (g_callSubMenu != CallSubMenu::None && callSlotUsesAka(slot))) {
    return kObjPalBtnCrimson;
  }
  return kObjPalBtnCobalt;
}

u8 callKeyPal(const CallSlot &slot) {
  if (slot.isBack || slot.action.type == ActionType::Pass) {
    return kPalMuted;
  }
  if (slot.action.type == ActionType::Ron ||
      (g_callSubMenu != CallSubMenu::None && callSlotUsesAka(slot))) {
    return kPalGold;
  }
  return kPalCyan;
}

void drawCallPromptBar(bool timerActive) {
  const int L = cps2::kScr1Left;
  const int T = cps2::kScr1Top;

  CallSlot slots[kMaxCallSlots]{};
  const u8 slotCount = buildCallSlots(g_humanLegal, g_callSubMenu, slots);
  const bool compactBack = (slotCount >= 6u && timerActive);
  char labels[kMaxCallSlots][6]{};
  u8 lens[kMaxCallSlots]{};
  int totalW = 0;
  for (u8 i = 0u; i < slotCount; ++i) {
    lens[i] = (g_callSubMenu != CallSubMenu::None)
                  ? formatSubCallLabel(slots[i], compactBack, labels[i])
                  : formatTopCallLabel(slots[i].action.type, labels[i]);
    const int w = static_cast<int>(lens[i]) + 3;
    totalW += (i > 0u ? 1 : 0) + w;
  }

  const int availRight = timerActive ? (L + 41) : (L + 47);
  const int availSpan = availRight - (L + 1);
  int x = (L + 1) + ((totalW < availSpan) ? ((availSpan - totalW) / 2) : 0);
  for (u8 i = 0u; i < slotCount; ++i) {
    const bool highlight =
        (g_callSubMenu == CallSubMenu::None &&
         slots[i].action.type == ActionType::Ron);
    emitKeyPill(x, T + 22, slots[i].keyLabel, labels[i], callKeyPal(slots[i]),
                kPalWhite, callButtonPal(slots[i]), highlight);
    x += static_cast<int>(lens[i]) + 4;
  }
}

void drawDcNoticeRow() {
  if (g_linkedMode && g_slaveHostDisconnected) {
    emitPill(cps2::kScr1Left + 6, cps2::kScr1Top + 22,
             "HOST DC - WAITING (START+B3 EXIT)", kPalWhite, kObjPalBtnAlert,
             33u);
    return;
  }
  if (g_linkedMode && isSeatAutoDiscard(g_localSeat)) {
    emitPill(cps2::kScr1Left + 9, cps2::kScr1Top + 22,
             "AUTO-DISCARD - PRESS ANY BTN", kPalWhite, kObjPalBtnAlert, 28u);
    return;
  }
  if (g_dcNoticeTimer == 0u || g_dcNoticePlayerIdx >= kNumPlayers) {
    return;
  }
  if (g_dcNoticeMode == 1u) {
    static constexpr const char *kBackNotice[4] = {
        "P1 reconnected!",
        "P2 reconnected!",
        "P3 reconnected!",
        "P4 reconnected!",
    };
    emitPill(cps2::kScr1Left + 16, cps2::kScr1Top + 22,
             kBackNotice[g_dcNoticePlayerIdx], kPalWhite, kObjPalBtnJade, 15u);
    return;
  }
  static constexpr const char *kDcNotice[4] = {
      "P1 auto-discarding (can rejoin)",
      "P2 auto-discarding (can rejoin)",
      "P3 auto-discarding (can rejoin)",
      "P4 auto-discarding (can rejoin)",
  };
  emitPill(cps2::kScr1Left + 8, cps2::kScr1Top + 22,
           kDcNotice[g_dcNoticePlayerIdx], kPalWhite, kObjPalBtnAlert, 31u);
}

u8 formatKanKindLabel(u8 kind, char (&label)[6]) {
  static constexpr const char *kHonors[7] = {"E",  "S",  "W", "N",
                                             "WH", "GR", "RD"};
  if (kind < 27u) {
    const u8 suit = static_cast<u8>(kind / 9u);
    const u8 num = static_cast<u8>(kind % 9u);
    static constexpr char kSuitCh[3] = {'m', 'p', 's'};
    label[0] = static_cast<char>('1' + num);
    label[1] = kSuitCh[suit];
    label[2] = '\0';
    return 2u;
  }
  const char *h = (kind < 34u) ? kHonors[kind - 27u] : "?";
  u8 len = 0u;
  while (h[len] != '\0' && len < 5u) {
    label[len] = h[len];
    ++len;
  }
  label[len] = '\0';
  return len;
}

void drawKanSelectPrompt(bool timerActive) {
  const int L = cps2::kScr1Left;
  const int T = cps2::kScr1Top;
  CallSlot slots[kMaxCallSlots]{};
  const u8 slotCount = buildKanSlots(g_humanLegal, slots);
  char labels[kMaxCallSlots][6]{};
  u8 lens[kMaxCallSlots]{};
  int totalW = 0;
  for (u8 i = 0u; i < slotCount; ++i) {
    if (slots[i].isBack) {
      labels[i][0] = 'B';
      labels[i][1] = 'A';
      labels[i][2] = 'C';
      labels[i][3] = 'K';
      labels[i][4] = '\0';
      lens[i] = 4u;
    } else {
      lens[i] = formatKanKindLabel(slots[i].action.tileId, labels[i]);
    }
    totalW += (i > 0u ? 1 : 0) + static_cast<int>(lens[i]) + 3;
  }
  const int availRight = timerActive ? (L + 41) : (L + 47);
  const int availSpan = availRight - (L + 1);
  int x = (L + 1) + ((totalW < availSpan) ? ((availSpan - totalW) / 2) : 0);
  for (u8 i = 0u; i < slotCount; ++i) {
    const u8 keyPal = slots[i].isBack ? kPalMuted : kPalCyan;
    const u8 btnPal = slots[i].isBack ? kObjPalBtnSlate : kObjPalBtnCobalt;
    emitKeyPill(x, T + 22, slots[i].keyLabel, labels[i], keyPal, kPalWhite,
                btnPal);
    x += static_cast<int>(lens[i]) + 4;
  }
}

void drawRiichiSelectPrompt(int rightEdge, int row) {
  if (!g_game.rules().openRiichiEnabled()) {
    int x = rightEdge - 14;
    emitPill(x, row, "RIICHI", kPalWhite, kObjPalBtnCrimson, 6u, true);
    x += 7;
    emitKeyPill(x, row, "B3", "BACK", kPalMuted, kPalWhite, kObjPalBtnSlate);
    return;
  }
  if (g_riichiOpenSelected) {
    int x = rightEdge - 19;
    emitPill(x, row, "OPEN", kPalWhite, kObjPalBtnGold, 4u, true);
    x += 5;
    emitKeyPill(x, row, "B2", "STD", kPalGold, kPalWhite, kObjPalBtnCrimson);
    x += 7;
    emitKeyPill(x, row, "B3", "BACK", kPalMuted, kPalWhite, kObjPalBtnSlate);
  } else {
    int x = rightEdge - 22;
    emitPill(x, row, "RIICHI", kPalWhite, kObjPalBtnCrimson, 6u, true);
    x += 7;
    emitKeyPill(x, row, "B2", "OPEN", kPalGold, kPalWhite, kObjPalBtnGold);
    x += 8;
    emitKeyPill(x, row, "B3", "BACK", kPalMuted, kPalWhite, kObjPalBtnSlate);
  }
}

int turnSpecialPillWidth(TurnSpecialKind kind) {
  switch (kind) {
  case TurnSpecialKind::Tsumo: return 8;
  case TurnSpecialKind::Riichi: return 9;
  case TurnSpecialKind::Kan: return 6;
  case TurnSpecialKind::Kyuushuu: return 5;
  }
  return 6;
}

void emitTurnSpecialPill(int x, int row, const TurnSpecialSlot &slot) {
  switch (slot.kind) {
  case TurnSpecialKind::Tsumo:
    emitKeyPill(x, row, slot.keyLabel, "TSUMO", kPalGold, kPalWhite,
                kObjPalBtnGold, true);
    return;
  case TurnSpecialKind::Riichi:
    emitKeyPill(x, row, slot.keyLabel, "RIICHI", kPalGold, kPalWhite,
                kObjPalBtnCrimson);
    return;
  case TurnSpecialKind::Kan:
    emitKeyPill(x, row, slot.keyLabel, "KAN", kPalCyan, kPalWhite,
                kObjPalBtnCobalt);
    return;
  case TurnSpecialKind::Kyuushuu:
    emitKeyPill(x, row, slot.keyLabel, "9T", kPalGreen, kPalWhite,
                kObjPalBtnJade);
    return;
  }
}

void drawTurnPromptBar(int hudX, bool timerActive) {
  const int L = cps2::kScr1Left;
  const int T = cps2::kScr1Top;
  const int rightEdge = timerActive ? (L + 41) : (L + 47);

  if (g_linkedMode && g_slaveTurnSent) {
    return;
  }
  if (g_riichiSelectMode) {
    drawRiichiSelectPrompt(rightEdge, T + 22);
    return;
  }

  const PlayerState &me = g_game.player(g_localSeat);
  const LegalActions &la = g_humanLegal;
  const bool lockedRiichi = (me.riichi || me.doubleRiichi);
  TurnSpecialSlot specials[kMaxTurnSpecialSlots]{};
  const u8 specialCount = buildTurnSpecialSlots(la, lockedRiichi, specials);
  const bool canTsumo = la.hasType(ActionType::Tsumo);
  const bool canTsumogiri =
      !canTsumo && !lockedRiichi && me.drawnTileId != kInvalidTile &&
      isActionLegal(
          la, Action{.type = ActionType::Discard, .tileId = me.drawnTileId});

  int specialW = 0;
  for (u8 i = 0u; i < specialCount; ++i) {
    specialW += (i > 0u ? 1 : 0) + turnSpecialPillWidth(specials[i].kind);
  }

  const bool showDc =
      (specialW == 0 &&
       (g_dcNoticeTimer > 0u ||
        (g_linkedMode &&
         (g_slaveHostDisconnected || isSeatAutoDiscard(g_localSeat)))));
  if (showDc) {
    drawDcNoticeRow();
  }

  if (specialW == 0) {
    return;
  }

  // keep right-side special pills clear of the drawn tile's [B3] badge when
  // the drawn tile sits at the far right (0 melds) and room permits.
  int pillRight = rightEdge;
  if (canTsumogiri && me.meldCount == 0u && pillRight > L + 40 &&
      (L + 40 - specialW >= hudX + 1)) {
    pillRight = L + 40;
  }

  int x = riichi::maxVal(pillRight - specialW, hudX + 1);
  for (u8 i = 0u; i < specialCount; ++i) {
    emitTurnSpecialPill(x, T + 22, specials[i]);
    x += turnSpecialPillWidth(specials[i].kind) + 1;
  }
}

void drawLinkedCountdown(u8 sBot, bool myTurnNow, bool humanCalling) {
  const bool timerActive =
      myTurnNow || (humanCalling && (g_net.isHead() || g_localCallPolled));
  if (!g_linkedMode || !timerActive || g_linkedTimerSeat != sBot ||
      g_linkedTimerPhase != g_game.phase()) {
    return;
  }
  const int L = cps2::kScr1Left;
  const int T = cps2::kScr1Top;
  const u16 baseSec = framesToSec(g_linkedBaseFrames);
  const u16 bankSec = framesToSec(g_linkedBankFrames[sBot]);
  const u16 totalSec = static_cast<u16>(baseSec + bankSec);
  if (baseSec > 0u) {
    u8 bPal = kPalWhite;
    if (totalSec <= 3u) {
      bPal = kPalRed;
    } else if (baseSec <= 3u) {
      bPal = kPalGold;
    }
    printSigned(L + 42, T + 22, bPal, static_cast<i32>(baseSec));
    cps2::Scroll1.print(L + 43, T + 22, kPalMuted, "+");
    printSigned(L + 44, T + 22, kPalMuted, static_cast<i32>(bankSec));
  } else {
    const u8 kPal = (bankSec <= 3u) ? kPalRed : kPalGold;
    cps2::Scroll1.print(L + 43, T + 22, kPal, "+");
    printSigned(L + 44, T + 22, kPal, static_cast<i32>(bankSec));
  }
}

} // namespace

WaitMask computeDiscardWaits(bool myTurn, bool &outFuriten) {
  outFuriten = false;
  const PlayerState &me = g_game.player(g_localSeat);
  const bool lockedRiichi = (me.riichi || me.doubleRiichi);
  if (!myTurn || lockedRiichi || me.handCount == 0u ||
      g_handCursor >= me.handCount) {
    outFuriten = g_game.isFuriten(g_localSeat);
    return me.waitMask;
  }

  const u8 tid = me.hand[g_handCursor];
  if (g_riichiSelectMode) {
    if (!isLegalRiichiTile(tid)) {
      return 0u;
    }
  } else if (!isActionLegal(g_humanLegal, Action{.type = ActionType::Discard,
                                                 .tileId = tid})) {
    return 0u;
  }

  TileCounts closed = me.closedCounts();
  TileCounts owned = me.ownedCounts();
  const u8 k = riichi::tileKind(tid);
  if (closed[k] > 0u) {
    --closed[k];
  }
  if (owned[k] > 0u) {
    --owned[k];
  }
  const WaitMask wm = riichi::computeWaitMask(
      closed, me.meldCount, owned, g_game.rules().kansaiChiitoi);
  if (wm != 0u) {
    outFuriten = isWaitMaskFuriten(me, wm, k);
  }
  return wm;
}

WaitMask computeDisplayedWaits(bool myTurn, bool &outFuriten) {
  if (!g_game.rules().showWaits) {
    outFuriten = false;
    return 0u;
  }
  return computeDiscardWaits(myTurn, outFuriten);
}

void drawTableChrome(u8 activeRelSeat) {
  constexpr int kCompCol0 = 11;
  constexpr int kCompRow0 = 5;
  for (int r = 0; r < 3; ++r) {
    for (int c = 0; c < 10; ++c) {
      cps2::Scroll2.put(kCompCol0 + c, kCompRow0 + r,
                        static_cast<u16>(COMPASS_FIRST_TILE + kCompBase +
                                         r * kCompSheetCols + c),
                        0u);
    }
  }
  if (activeRelSeat == 0u) {
    for (int i = 0; i < 4; ++i) {
      cps2::Scroll2.put(kCompCol0 + 3 + i, kCompRow0 + 2,
                        static_cast<u16>(COMPASS_FIRST_TILE + kCompLedBot + i),
                        0u);
    }
  } else if (activeRelSeat == 2u) {
    for (int i = 0; i < 4; ++i) {
      cps2::Scroll2.put(kCompCol0 + 3 + i, kCompRow0,
                        static_cast<u16>(COMPASS_FIRST_TILE + kCompLedTop + i),
                        0u);
    }
  } else if (activeRelSeat == 3u) {
    cps2::Scroll2.put(kCompCol0, kCompRow0 + 1,
                      static_cast<u16>(COMPASS_FIRST_TILE + kCompLedLeft), 0u);
  } else if (activeRelSeat == 1u) {
    cps2::Scroll2.put(kCompCol0 + 9, kCompRow0 + 1,
                      static_cast<u16>(COMPASS_FIRST_TILE + kCompLedRight), 0u);
  }

  for (int r = 0; r < 2; ++r) {
    for (int c = 0; c < 6; ++c) {
      cps2::Scroll2.put(22 + c, 1 + r,
                        static_cast<u16>(COMPASS_FIRST_TILE + kCompTrayBase +
                                         r * kCompSheetCols + c),
                        0u);
    }
  }
}

void drawTableText() {
  clearHudButtons();
  if (g_yakuHelpOpen) {
    drawYakuHelpText();
    return;
  }
  const int L = cps2::kScr1Left;
  const int T = cps2::kScr1Top;
  if (g_scroll1Screen != Screen::Table) {
    clearText();
  } else {
    clearScroll1Span(L + 37, T + 3, 10);
    clearScroll1Span(L + 20, T + 9, 8);
    clearScroll1Span(L + 15, T + 10, 18);
    clearScroll1Span(L + 15, T + 11, 19);
    clearScroll1Span(L + 20, T + 12, 8);
    clearScroll1Span(L + 30, T + 16, 4);
    clearScroll1Span(L + 6, T + 17, 12);
    clearScroll1Span(L + 30, T + 17, 15);
    clearScroll1Span(L + 15, T + 20, 20);
    clearScroll1Span(L + 11, T + 21, 36);
    clearScroll1Span(L + 1, T + 22, 46);
  }

  const u8 sBot = g_localSeat;
  const u8 sRight = static_cast<u8>((g_localSeat + 1u) & 3u);
  const u8 sTop = static_cast<u8>((g_localSeat + 2u) & 3u);
  const u8 sLeft = static_cast<u8>((g_localSeat + 3u) & 3u);
  const bool hasBannerSeat = (g_bannerTimer > 0u && g_bannerSeat < kNumPlayers);
  const u8 focusSeat = hasBannerSeat ? g_bannerSeat : g_game.activeSeat();
  const u8 activeRel = static_cast<u8>((focusSeat + 4u - g_localSeat) & 3u);

  drawTableChrome(activeRel);

  cps2::Scroll1.print(L + 39, T + 3, kPalMuted, "x");
  printSigned(L + 40, T + 3, kPalWhite,
              static_cast<i32>(g_game.riichiSticks()));
  cps2::Scroll1.print(L + 44, T + 3, kPalMuted, "x");
  printSigned(L + 45, T + 3, kPalWhite, static_cast<i32>(g_game.honba()));

  const bool inIntro = (g_handIntroFrame < kIntroDone);
  const bool humanCalling = !inIntro && localCallNeedsPrompt();
  drawCompassHud(sBot, sRight, sTop, sLeft, focusSeat, hasBannerSeat);
  if (inIntro) {
    return;
  }

  refreshHumanLegalIfDirty();
  const bool myTurnNow = (g_game.phase() == TurnPhase::PlayerAction &&
                          isSeatActiveHuman(sBot) &&
                          g_game.activeSeat() == sBot &&
                          !(g_linkedMode && g_slaveTurnSent));
  drawWaitsHeader(sBot, myTurnNow, humanCalling);
  drawFuritenWarning(sBot, myTurnNow, humanCalling);

  if (humanCalling) {
    const bool callTimerActive =
        g_linkedMode && (g_net.isHead() || g_localCallPolled) &&
        g_linkedTimerSeat == sBot && g_linkedTimerPhase == g_game.phase();
    drawCallPromptBar(callTimerActive);
    drawLinkedCountdown(sBot, myTurnNow, humanCalling);
    return;
  }
  if (myTurnNow && g_kanSelectMode) {
    const bool turnTimerActive =
        g_linkedMode && g_linkedTimerSeat == sBot &&
        g_linkedTimerPhase == g_game.phase();
    drawKanSelectPrompt(turnTimerActive);
    drawLinkedCountdown(sBot, myTurnNow, humanCalling);
    return;
  }

  const PlayerState &me = g_game.player(sBot);
  int hudX = L + 1;
  if (me.openRiichi) {
    emitPill(hudX, T + 22, "O-RIICHI", kPalWhite, kObjPalBtnGold, 8u);
    hudX += 9;
  } else if (me.riichi) {
    emitPill(hudX, T + 22, "RIICHI", kPalWhite, kObjPalBtnCrimson, 6u);
    hudX += 7;
  } else if (me.waitMask != 0u) {
    emitPill(hudX, T + 22, "TENPAI", kPalWhite, kObjPalBtnJade, 6u);
    hudX += 7;
  }
  if (g_game.isFuriten(sBot)) {
    emitPill(hudX, T + 22, "FURI", kPalWhite, kObjPalBtnAlert, 4u);
    hudX += 5;
  }
  if (g_noCallMode) {
    emitPill(hudX, T + 22, "NOCALL", kPalWhite, kObjPalBtnCobalt, 6u);
    hudX += 7;
  }
  if (g_autoWinMode) {
    emitPill(hudX, T + 22, "AUTOWIN", kPalWhite, kObjPalBtnGold, 7u);
    hudX += 8;
  }
  appendOpenDealInHud(sBot, myTurnNow, hudX);

  if (g_game.phase() == TurnPhase::PlayerAction && isSeatActiveHuman(sBot) &&
      g_game.activeSeat() == sBot) {
    const bool turnTimerActive =
        g_linkedMode && myTurnNow && g_linkedTimerSeat == sBot &&
        g_linkedTimerPhase == g_game.phase();
    drawTurnPromptBar(hudX, turnTimerActive);
  } else {
    drawDcNoticeRow();
  }

  drawLinkedCountdown(sBot, myTurnNow, humanCalling);
}

} // namespace app
