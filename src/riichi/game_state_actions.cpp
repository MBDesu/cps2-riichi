#include "riichi/game_state.h"

namespace riichi {

namespace {

WaitMask computeBlockedOpenRiichiWaits(const Array<PlayerState, kNumPlayers> &players,
                                       u8 seat, bool justCalledMeld,
                                       OpenRiichiMode mode) {
  const PlayerState &p = players[seat];
  if (mode != OpenRiichiMode::BlockDealIn || p.riichi) {
    return 0u;
  }
  WaitMask oppOpen = 0u;
  for (u8 s = 0u; s < kNumPlayers; ++s) {
    if (s != seat && players[s].openRiichi) {
      oppOpen |= players[s].waitMask;
    }
  }
  if (oppOpen == 0u) {
    return 0u;
  }
  for (u8 i = 0u; i < p.handCount; ++i) {
    const u8 k = tileKind(p.hand[i]);
    if (justCalledMeld && (k == p.kuikaeForbidA || k == p.kuikaeForbidB)) {
      continue;
    }
    if (!waitMaskHas(oppOpen, k)) {
      return oppOpen;
    }
  }
  return 0u;
}

} // namespace

void GameState::collectAnkanAndKakanActions(u8 seat, const TileCounts &closed,
                                            LegalActions &out) const {
  if (!m_justDrew || m_totalKans >= kMaxKansPerHand ||
      remainingLiveTiles() == 0u) {
    return;
  }
  const PlayerState &p = m_players[seat];
  for (u8 k = 0u; k < kNumTileKinds; ++k) {
    if (closed[k] != 4u) {
      continue;
    }
    bool ok = true;
    if (p.riichi) {
      if (p.drawnTileId == kInvalidTile || tileKind(p.drawnTileId) != k) {
        ok = false;
      } else {
        TileCounts beforeDraw = closed;
        --beforeDraw[k];
        ok = canAnkanAfterRiichi(beforeDraw, k, p.melds.data(), p.meldCount,
                                 m_rules.strictRiichiAnkan,
                                 m_rules.kansaiChiitoi);
      }
    }
    if (ok) {
      out.push(Action{.type = ActionType::Ankan, .tileId = k});
    }
  }
  if (p.riichi) {
    return;
  }
  for (u8 m = 0u; m < p.meldCount; ++m) {
    if (p.melds[m].type == MeldType::Pon && closed[p.melds[m].baseKind] >= 1u) {
      out.push(
          Action{.type = ActionType::Kakan, .tileId = p.melds[m].baseKind});
    }
  }
}

void GameState::collectRiichiActions(u8 seat, const TileCounts &closed,
                                     LegalActions &out) const {
  const PlayerState &p = m_players[seat];
  if (!m_justDrew || p.riichi || !p.isClosed() || p.score < 1000 ||
      remainingLiveTiles() < 4u) {
    return;
  }
  const WaitMask blockedMask = computeBlockedOpenRiichiWaits(
      m_players, seat, false, m_rules.openRiichi);
  int rawSh14 = shantenStandard(closed, p.meldCount);
  if (p.meldCount == 0u) {
    rawSh14 =
        minVal(rawSh14, shantenChiitoitsu(closed, 0u, m_rules.kansaiChiitoi));
    rawSh14 = minVal(rawSh14, shantenKokushi(closed, 0u));
  }
  if (rawSh14 > 0) {
    return;
  }
  Array<i16, kNumTileKinds> riichiOk{};
  riichiOk.fill(-1);
  for (u8 i = 0u; i < p.handCount; ++i) {
    const u8 k = tileKind(p.hand[i]);
    if (waitMaskHas(blockedMask, k)) {
      continue;
    }
    if (riichiOk[k] < 0) {
      riichiOk[k] = canDeclareRiichiDiscard(seat, p.hand[i]) ? 1 : 0;
    }
    if (riichiOk[k] > 0) {
      out.push(Action{.type = ActionType::Riichi, .tileId = p.hand[i]});
      if (m_rules.openRiichiEnabled()) {
        out.push(Action{.type = ActionType::OpenRiichi, .tileId = p.hand[i]});
      }
    }
  }
}

void GameState::collectPlayerActions(u8 seat,
                                     LegalActions &out) const {
  if (seat != m_activeSeat) {
    return;
  }
  const PlayerState &p = m_players[seat];
  const TileCounts closed = p.closedCounts();

  // fast shape check before full hand_eval
  if (m_justDrew && p.drawnTileId != kInvalidTile &&
      isCompleteHand(closed, p.meldCount, m_rules.kansaiChiitoi)) {
    const WinContext ctx = buildWinContext(seat, p.drawnTileId, true, false);
    const HandScore sc = evaluateHand(p.hand.data(), p.handCount,
                                      p.melds.data(), p.meldCount, ctx, m_rules);
    if (sc.valid) {
      out.push(Action{.type = ActionType::Tsumo, .tileId = p.drawnTileId});
    }
  }

  if (m_rules.abortiveDraws && m_justDrew && !m_anyCallMade &&
      !p.firstTurnDone) {
    u8 uniqueTH = 0u;
    for (u8 k = 0u; k < kNumTileKinds; ++k) {
      if (isTerminalOrHonor(k) && closed[k] > 0u) {
        ++uniqueTH;
      }
    }
    if (uniqueTH >= 9u) {
      out.push(Action{.type = ActionType::KyuushuuKyuuhai});
    }
  }

  collectAnkanAndKakanActions(seat, closed, out);

  collectRiichiActions(seat, closed, out);

  if (p.riichi) {
    if (p.drawnTileId != kInvalidTile) {
      out.push(Action{.type = ActionType::Discard, .tileId = p.drawnTileId});
    }
    return;
  }
  const WaitMask blockedOpenWaits = computeBlockedOpenRiichiWaits(
      m_players, seat, m_justCalledMeld, m_rules.openRiichi);
  for (u8 i = 0u; i < p.handCount; ++i) {
    const u8 tid = p.hand[i];
    const u8 k = tileKind(tid);
    if (m_justCalledMeld && (k == p.kuikaeForbidA || k == p.kuikaeForbidB)) {
      continue;
    }
    if (waitMaskHas(blockedOpenWaits, k)) {
      continue;
    }
    out.push(Action{.type = ActionType::Discard, .tileId = tid});
  }
}

void GameState::collectPonActions(u8 seat, const TileCounts &c,
                                  LegalActions &out) const {
  const u8 ck = tileKind(m_callTileId);
  if (c[ck] < 2u) {
    return;
  }
  const PlayerState &p = m_players[seat];
  bool hasOther = false;
  Array<u8, 3> copies{};
  u8 copyCnt = 0u;
  for (u8 i = 0u; i < p.handCount; ++i) {
    if (tileKind(p.hand[i]) == ck) {
      if (copyCnt < 3u) {
        copies[copyCnt++] = p.hand[i];
      }
    } else {
      hasOther = true;
    }
  }
  if (!hasOther || copyCnt < 2u) {
    return;
  }
  out.push(Action{.type = ActionType::Pon,
                  .tileId = m_callTileId,
                  .meldTileA = copies[0],
                  .meldTileB = copies[1]});
  if (copyCnt == 3u && m_rules.akaDora && isAkaDoraId(copies[0], true) &&
      !isAkaDoraId(copies[2], true)) {
    out.push(Action{.type = ActionType::Pon,
                    .tileId = m_callTileId,
                    .meldTileA = copies[1],
                    .meldTileB = copies[2]});
  }
}

void GameState::collectChiiShape(u8 seat, const TileCounts &c, u8 kA, u8 kB,
                                 LegalActions &out) const {
  if (c[kA] == 0u || c[kB] == 0u) {
    return;
  }
  const PlayerState &p = m_players[seat];
  const u8 ck = tileKind(m_callTileId);
  u8 aNormal = kInvalidTile;
  u8 aAka = kInvalidTile;
  u8 bNormal = kInvalidTile;
  u8 bAka = kInvalidTile;
  for (u8 i = 0u; i < p.handCount; ++i) {
    const u8 tid = p.hand[i];
    if (tileKind(tid) == kA) {
      if (isAkaDoraId(tid, m_rules.akaDora)) {
        aAka = tid;
      } else if (aNormal == kInvalidTile) {
        aNormal = tid;
      }
    } else if (tileKind(tid) == kB) {
      if (isAkaDoraId(tid, m_rules.akaDora)) {
        bAka = tid;
      } else if (bNormal == kInvalidTile) {
        bNormal = tid;
      }
    }
  }
  const auto emitPair = [&](u8 tA, u8 tB) {
    if (tA != kInvalidTile && tB != kInvalidTile &&
        hasNonKuikaeDiscardAfterChii(seat, ck, tA, tB)) {
      out.push(Action{.type = ActionType::Chii,
                      .tileId = m_callTileId,
                      .meldTileA = tA,
                      .meldTileB = tB});
    }
  };
  emitPair(aNormal, bNormal);
  emitPair(aAka, bNormal);
  emitPair(aNormal, bAka);
  emitPair(aAka, bAka);
}

void GameState::collectChiiActions(u8 seat, const TileCounts &c,
                                   LegalActions &out) const {
  const u8 ck = tileKind(m_callTileId);
  if (seat != nextSeat(m_callFromSeat) || ck >= 27u) {
    return;
  }
  const u8 num = tileNumber(ck);
  if (num >= 3u) {
    collectChiiShape(seat, c, static_cast<u8>(ck - 2u),
                     static_cast<u8>(ck - 1u), out);
  }
  if (num >= 2u && num <= 8u) {
    collectChiiShape(seat, c, static_cast<u8>(ck - 1u),
                     static_cast<u8>(ck + 1u), out);
  }
  if (num <= 7u) {
    collectChiiShape(seat, c, static_cast<u8>(ck + 1u),
                     static_cast<u8>(ck + 2u), out);
  }
}

void GameState::collectCallActions(u8 seat, LegalActions &out) const {
  if (!callPendingForSeat(seat)) {
    return;
  }
  out.push(Action{.type = ActionType::Pass});

  if (canSeatRon(seat, m_callTileId, m_isChankanWindow)) {
    out.push(Action{.type = ActionType::Ron, .tileId = m_callTileId});
  }
  if (m_isChankanWindow || remainingLiveTiles() == 0u ||
      m_players[seat].riichi) {
    return;
  }

  const u8 ck = tileKind(m_callTileId);
  const TileCounts c = m_players[seat].closedCounts();
  collectPonActions(seat, c, out);
  if (c[ck] == 3u && m_totalKans < kMaxKansPerHand) {
    out.push(Action{.type = ActionType::Daiminkan, .tileId = m_callTileId});
  }
  collectChiiActions(seat, c, out);
}

LegalActions GameState::legalActions(u8 seat) const {
  LegalActions out{};
  if (seat >= kNumPlayers) {
    return out;
  }
  if (m_phase == TurnPhase::PlayerAction) {
    collectPlayerActions(seat, out);
  } else if (m_phase == TurnPhase::CallWindow) {
    collectCallActions(seat, out);
  }
  return out;
}

bool GameState::applyAnkanAction(u8 seat, u8 kind) {
  PlayerState &p = m_players[seat];
  revealPendingKanDora();
  Meld meld{};
  meld.type = MeldType::Ankan;
  meld.baseKind = kind;
  meld.fromRelative = 0u;
  for (u8 copy = 0u; copy < 4u; ++copy) {
    const u8 tid = makeTileId(kind, copy);
    if (p.removeTileId(tid)) {
      meld.tiles[meld.tileCount++] = tid;
    }
  }
  p.melds[p.meldCount++] = meld;
  p.drawnTileId = kInvalidTile;
  p.sortHand();
  ++m_totalKans;
  ++m_playerKans[seat];
  if (m_revealedDoraCount < 5u) {
    ++m_revealedDoraCount;
  }
  enterCallWindow(seat, meld.tiles[0], true, true);
  return true;
}

bool GameState::applyKakanAction(u8 seat, u8 kind) {
  PlayerState &p = m_players[seat];
  revealPendingKanDora();
  u8 addedTid = kInvalidTile;
  for (u8 i = 0u; i < p.handCount; ++i) {
    if (tileKind(p.hand[i]) == kind) {
      addedTid = p.hand[i];
      break;
    }
  }
  if (addedTid == kInvalidTile) {
    return false;
  }
  p.removeTileId(addedTid);
  for (u8 m = 0u; m < p.meldCount; ++m) {
    if (p.melds[m].type == MeldType::Pon && p.melds[m].baseKind == kind) {
      p.melds[m].type = MeldType::Kakan;
      p.melds[m].tiles[3] = addedTid;
      p.melds[m].tileCount = 4u;
      break;
    }
  }
  p.drawnTileId = kInvalidTile;
  p.sortHand();
  ++m_totalKans;
  ++m_playerKans[seat];
  if (m_rules.kanDora == KanDoraMode::Immediate) {
    if (m_revealedDoraCount < 5u) {
      ++m_revealedDoraCount;
    }
  } else {
    ++m_pendingKanDora;
  }
  enterCallWindow(seat, addedTid, true, false);
  return true;
}

bool GameState::applyDiscardOrRiichi(u8 seat, const Action &act) {
  PlayerState &p = m_players[seat];
  const bool isOpenRiichi = (act.type == ActionType::OpenRiichi);
  const bool isRiichi = (act.type == ActionType::Riichi) || isOpenRiichi;
  const bool tsumogiri = (m_justDrew && act.tileId == p.drawnTileId);
  if (!p.removeTileId(act.tileId)) {
    return false;
  }
  p.drawnTileId = kInvalidTile;
  p.sortHand();

  p.tempFuriten = false;
  if (p.riichi) {
    p.ippatsu = false;
  }
  if (!p.firstTurnDone) {
    p.firstTurnDone = true;
    p.firstDiscardKind = tileKind(act.tileId);
  }
  if (!isTerminalOrHonor(tileKind(act.tileId))) {
    p.nagashiEligible = false;
  }

  const bool markSideways = isRiichi || p.riichiSidewaysPending;
  p.riichiSidewaysPending = false;
  p.discards[p.discardCount++] = DiscardTile{
      .tileId = act.tileId,
      .tsumogiri = tsumogiri,
      .riichiDeclare = markSideways,
      .called = false,
  };
  m_lastDiscardSeat = seat;
  p.kuikaeForbidA = kInvalidTile;
  p.kuikaeForbidB = kInvalidTile;
  m_justDrew = false;
  m_justCalledMeld = false;
  m_rinshanTurn = false;

  if (isRiichi) {
    m_pendingRiichiDeclare = true;
    m_pendingRiichiDouble = (!m_anyCallMade && p.discardCount == 1u);
    m_pendingRiichiOpen = isOpenRiichi;
  }
  revealPendingKanDora();
  updateWaitMask(seat);
  enterCallWindow(seat, act.tileId, false, false);
  return true;
}

bool GameState::applyPlayerAction(const Action &act) {
  if (m_phase != TurnPhase::PlayerAction) {
    return false;
  }
  const u8 seat = m_activeSeat;
  const LegalActions legal = legalActions(seat);
  bool found = false;
  for (u8 i = 0u; i < legal.count; ++i) {
    if (legal.items[i].type == act.type &&
        legal.items[i].tileId == act.tileId) {
      found = true;
      break;
    }
  }
  if (!found) {
    return false;
  }

  const PlayerState &p = m_players[seat];
  if (act.type == ActionType::Tsumo) {
    const WinContext ctx = buildWinContext(seat, p.drawnTileId, true, false);
    const HandScore sc = evaluateHand(p.hand.data(), p.handCount,
                                      p.melds.data(), p.meldCount, ctx, m_rules);
    if (!sc.valid) {
      return false;
    }
    finishByTsumo(seat, sc);
    return true;
  }
  if (act.type == ActionType::KyuushuuKyuuhai) {
    finishAbortiveDraw(HandOutcome::AbortiveKyuushuu);
    return true;
  }
  if (act.type == ActionType::Ankan) {
    return applyAnkanAction(seat, act.tileId);
  }
  if (act.type == ActionType::Kakan) {
    return applyKakanAction(seat, act.tileId);
  }
  return applyDiscardOrRiichi(seat, act);
}

void GameState::enterCallWindow(u8 fromSeat, u8 tileId, bool isChankan,
                                 bool chankanIsAnkan) {
  m_phase = TurnPhase::CallWindow;
  m_isChankanWindow = isChankan;
  m_chankanIsAnkan = chankanIsAnkan;
  m_callFromSeat = fromSeat;
  m_callTileId = tileId;
  m_callNeeded.fill(false);
  m_callSubmitted.fill(false);
  for (u8 s = 0u; s < kNumPlayers; ++s) {
    m_callActions[s] = Action{.type = ActionType::Pass};
  }

  bool anyNeeded = false;
  for (u8 s = 0u; s < kNumPlayers; ++s) {
    if (s == fromSeat) {
      continue;
    }
    m_callNeeded[s] = true;
    const LegalActions la = legalActions(s);
    if (la.count <= 1u) {
      m_callNeeded[s] = false;
    } else {
      anyNeeded = true;
    }
  }
  if (!anyNeeded) {
    resolveCallWindow();
  }
}

bool GameState::callSeatCanRon(u8 seat) const {
  return callPendingForSeat(seat) &&
         canSeatRon(seat, m_callTileId, m_isChankanWindow);
}

void GameState::cancelSupersededCallsOnRon(u8 seat) {
  const u8 seatDist = static_cast<u8>((seat + 4u - m_callFromSeat) & 3u);
  for (u8 other = 0u; other < kNumPlayers; ++other) {
    if (!m_callNeeded[other] || m_callSubmitted[other]) {
      continue;
    }
    if (!canSeatRon(other, m_callTileId, m_isChankanWindow)) {
      m_callNeeded[other] = false;
      continue;
    }
    if (m_rules.multiRon == MultiRonMode::HeadBump) {
      const u8 otherDist =
          static_cast<u8>((other + 4u - m_callFromSeat) & 3u);
      if (otherDist > seatDist) {
        m_callNeeded[other] = false;
      }
    }
  }
}

bool GameState::submitCall(u8 seat, const Action &act) {
  if (!callPendingForSeat(seat)) {
    return false;
  }
  const LegalActions legal = legalActions(seat);
  bool ok = false;
  for (u8 i = 0u; i < legal.count; ++i) {
    const Action &li = legal.items[i];
    const bool needsMeldTiles =
        (act.type == ActionType::Chii || act.type == ActionType::Pon);
    if (li.type == act.type && li.tileId == act.tileId &&
        (!needsMeldTiles ||
         (li.meldTileA == act.meldTileA && li.meldTileB == act.meldTileB))) {
      ok = true;
      break;
    }
  }
  if (!ok) {
    return false;
  }
  m_callActions[seat] = act;
  m_callSubmitted[seat] = true;

  if (act.type == ActionType::Ron) {
    cancelSupersededCallsOnRon(seat);
  }
  for (u8 s = 0u; s < kNumPlayers; ++s) {
    if (m_callNeeded[s] && !m_callSubmitted[s]) {
      return true;
    }
  }
  resolveCallWindow();
  return true;
}

u8 GameState::collectRonCalls(Array<u8, 3> &ronSeats,
                              Array<HandScore, 3> &ronScores) const {
  u8 ronCount = 0u;
  for (u8 off = 1u; off <= 3u; ++off) {
    const u8 s = static_cast<u8>((m_callFromSeat + off) & 3u);
    if (m_callSubmitted[s] && m_callActions[s].type == ActionType::Ron) {
      HandScore sc{};
      if (canSeatRon(s, m_callTileId, m_isChankanWindow, &sc)) {
        ronSeats[ronCount] = s;
        ronScores[ronCount] = sc;
        ++ronCount;
      }
    }
  }
  return ronCount;
}

void GameState::markMissedRonFuriten(u8 callKind, const Array<u8, 3> &ronSeats,
                                     u8 ronCount) {
  for (u8 s = 0u; s < kNumPlayers; ++s) {
    if (s == m_callFromSeat) {
      continue;
    }
    bool wonHere = false;
    for (u8 r = 0u; r < ronCount; ++r) {
      if (ronSeats[r] == s) {
        wonHere = true;
        break;
      }
    }
    if (!wonHere && waitMaskHas(m_players[s].waitMask, callKind)) {
      m_players[s].tempFuriten = true;
      if (m_players[s].riichi) {
        m_players[s].riichiFuriten = true;
      }
    }
  }
}

bool GameState::handleDiscardAbortiveDraws() {
  if (!m_rules.abortiveDraws) {
    return false;
  }
  u8 riichiCount = 0u;
  for (u8 s = 0u; s < kNumPlayers; ++s) {
    if (m_players[s].riichi) {
      ++riichiCount;
    }
  }
  if (riichiCount == 4u) {
    finishAbortiveDraw(HandOutcome::AbortiveSuuchaRiichi);
    return true;
  }
  if (checkSuufonRenda()) {
    finishAbortiveDraw(HandOutcome::AbortiveSuufon);
    return true;
  }
  if (checkSuukaikanPending()) {
    finishAbortiveDraw(HandOutcome::AbortiveSuukaikan);
    return true;
  }
  return false;
}

void GameState::resolveCallWindow() {
  Array<u8, 3> ronSeats{};
  Array<HandScore, 3> ronScores{};
  u8 ronCount = collectRonCalls(ronSeats, ronScores);
  markMissedRonFuriten(tileKind(m_callTileId), ronSeats, ronCount);

  if (ronCount > 0u) {
    if (ronCount == 3u && m_rules.multiRon == MultiRonMode::DoubleOnly &&
        m_rules.abortiveDraws) {
      finishAbortiveDraw(HandOutcome::AbortiveSanchahou);
      return;
    }
    if (m_rules.multiRon == MultiRonMode::HeadBump) {
      ronCount = 1u;
    }
    finishByRon(ronSeats, ronScores, ronCount);
    return;
  }

  if (m_isChankanWindow) {
    m_isChankanWindow = false;
    m_chankanIsAnkan = false;
    m_anyCallMade = true;
    clearAllIppatsu();
    drawRinshanTile(m_callFromSeat);
    return;
  }

  finalizeRiichiIfPending();
  if (handleDiscardAbortiveDraws()) {
    return;
  }

  for (u8 off = 1u; off <= 3u; ++off) {
    const u8 s = static_cast<u8>((m_callFromSeat + off) & 3u);
    if (!m_callSubmitted[s]) {
      continue;
    }
    if (m_callActions[s].type == ActionType::Pon) {
      executePon(s, m_callActions[s]);
      return;
    }
    if (m_callActions[s].type == ActionType::Daiminkan) {
      executeDaiminkan(s);
      return;
    }
  }

  const u8 shimo = nextSeat(m_callFromSeat);
  if (m_callSubmitted[shimo] &&
      m_callActions[shimo].type == ActionType::Chii) {
    executeChii(shimo, m_callActions[shimo]);
    return;
  }

  if (remainingLiveTiles() == 0u) {
    finishExhaustiveDraw();
    return;
  }
  drawLiveTile(shimo);
}

void GameState::markLastDiscardCalled() {
  m_lastDiscardSeat = 0xffu;
  PlayerState &discarder = m_players[m_callFromSeat];
  if (discarder.discardCount == 0u) {
    return;
  }
  auto &d = discarder.discards[discarder.discardCount - 1u];
  d.called = true;
  if (d.riichiDeclare) {
    discarder.riichiSidewaysPending = true;
  }
  discarder.nagashiEligible = false;
}

void GameState::trackPaoForOpenMeld(PlayerState &p,
                                    u8 calledKind) const {
  if (!m_rules.pao) {
    return;
  }
  u8 openDragons = 0u;
  u8 openWinds = 0u;
  for (u8 m = 0u; m < p.meldCount; ++m) {
    if (!p.melds[m].isTripletOrKan()) {
      continue;
    }
    if (isDragon(p.melds[m].baseKind)) {
      ++openDragons;
    } else if (isWind(p.melds[m].baseKind)) {
      ++openWinds;
    }
  }
  if (isDragon(calledKind) && openDragons == 3u &&
      p.paoDaisangenFrom == 0xffu) {
    p.paoDaisangenFrom = m_callFromSeat;
  }
  if (isWind(calledKind) && openWinds == 4u && p.paoDaisuushiiFrom == 0xffu) {
    p.paoDaisuushiiFrom = m_callFromSeat;
  }
}

void GameState::executeChii(u8 seat, const Action &act) {
  markLastDiscardCalled();
  PlayerState &p = m_players[seat];
  p.removeTileId(act.meldTileA);
  p.removeTileId(act.meldTileB);
  p.sortHand();

  const u8 calledK = tileKind(m_callTileId);
  const u8 kA = tileKind(act.meldTileA);
  const u8 kB = tileKind(act.meldTileB);
  const u8 minK = minVal(calledK, minVal(kA, kB));

  Meld meld{};
  meld.type = MeldType::Chii;
  meld.baseKind = minK;
  meld.tiles = {act.meldTileA, act.meldTileB, m_callTileId, kInvalidTile};
  sortAscending(meld.tiles.data(), 3u);
  meld.tileCount = 3u;
  meld.calledTile = m_callTileId;
  meld.fromRelative = relativeSeat(seat, m_callFromSeat);
  p.melds[p.meldCount++] = meld;

  p.kuikaeForbidA = calledK;
  p.kuikaeForbidB = kInvalidTile;
  if (calledK == minK && tileNumber(minK) <= 6u) {
    p.kuikaeForbidB = static_cast<u8>(minK + 3u);
  } else if (calledK == static_cast<u8>(minK + 2u) && tileNumber(minK) >= 2u) {
    p.kuikaeForbidB = static_cast<u8>(minK - 1u);
  }

  m_anyCallMade = true;
  clearAllIppatsu();
  p.drawnTileId = kInvalidTile;
  m_justDrew = false;
  m_justCalledMeld = true;
  m_rinshanTurn = false;
  m_activeSeat = seat;
  m_phase = TurnPhase::PlayerAction;
}

void GameState::executePon(u8 seat, const Action &act) {
  markLastDiscardCalled();
  PlayerState &p = m_players[seat];
  p.removeTileId(act.meldTileA);
  p.removeTileId(act.meldTileB);
  p.sortHand();

  const u8 k = tileKind(m_callTileId);
  Meld meld{};
  meld.type = MeldType::Pon;
  meld.baseKind = k;
  meld.tiles = {act.meldTileA, act.meldTileB, m_callTileId, kInvalidTile};
  meld.tileCount = 3u;
  meld.calledTile = m_callTileId;
  meld.fromRelative = relativeSeat(seat, m_callFromSeat);
  p.melds[p.meldCount++] = meld;

  trackPaoForOpenMeld(p, k);
  p.kuikaeForbidA = k;
  p.kuikaeForbidB = kInvalidTile;
  m_anyCallMade = true;
  clearAllIppatsu();
  p.drawnTileId = kInvalidTile;
  m_justDrew = false;
  m_justCalledMeld = true;
  m_rinshanTurn = false;
  m_activeSeat = seat;
  m_phase = TurnPhase::PlayerAction;
}

void GameState::executeDaiminkan(u8 seat) {
  markLastDiscardCalled();
  PlayerState &p = m_players[seat];
  const u8 k = tileKind(m_callTileId);
  Meld meld{};
  meld.type = MeldType::Daiminkan;
  meld.baseKind = k;
  meld.calledTile = m_callTileId;
  meld.fromRelative = relativeSeat(seat, m_callFromSeat);
  for (u8 copy = 0u; copy < 4u; ++copy) {
    const u8 tid = makeTileId(k, copy);
    if (tid == m_callTileId || p.removeTileId(tid)) {
      meld.tiles[meld.tileCount++] = tid;
    }
  }
  p.sortHand();
  p.melds[p.meldCount++] = meld;
  ++m_totalKans;
  ++m_playerKans[seat];

  trackPaoForOpenMeld(p, k);
  if (m_rules.kanDora == KanDoraMode::Immediate) {
    if (m_revealedDoraCount < 5u) {
      ++m_revealedDoraCount;
    }
  } else {
    ++m_pendingKanDora;
  }

  m_anyCallMade = true;
  clearAllIppatsu();
  drawRinshanTile(seat);
}

} // namespace riichi
