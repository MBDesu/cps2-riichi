#include "riichi/game_state.h"

namespace riichi {

TileCounts PlayerState::closedCounts() const {
  TileCounts c{};
  for (u8 i = 0u; i < handCount; ++i) {
    if (hand[i] < kNumTilesTotal) {
      ++c[tileKind(hand[i])];
    }
  }
  return c;
}

TileCounts PlayerState::ownedCounts() const {
  TileCounts c = closedCounts();
  for (u8 m = 0u; m < meldCount; ++m) {
    for (u8 t = 0u; t < melds[m].tileCount; ++t) {
      if (melds[m].tiles[t] < kNumTilesTotal) {
        ++c[tileKind(melds[m].tiles[t])];
      }
    }
  }
  return c;
}

void PlayerState::sortHand() { sortAscending(hand.data(), handCount); }

bool PlayerState::removeTileId(u8 tileId) {
  for (u8 i = 0u; i < handCount; ++i) {
    if (hand[i] == tileId) {
      for (u8 j = i; static_cast<u8>(j + 1u) < handCount; ++j) {
        hand[j] = hand[j + 1u];
      }
      --handCount;
      hand[handCount] = kInvalidTile;
      return true;
    }
  }
  return false;
}

u32 GameState::nextRand() {
  u32 x = m_rngState;
  if (x == 0u) {
    x = 0x9e3779b9u;
  }
  x ^= x << 13u;
  x ^= x >> 17u;
  x ^= x << 5u;
  m_rngState = x;
  return x;
}

void GameState::startMatch(const RuleConfig &rules, u32 rngSeed) {
  m_rules = rules;
  m_rngState = (rngSeed != 0u) ? rngSeed : 0x6d2b79f5u;
  m_roundWind = Wind::East;
  m_kyoku = 0u;
  m_dealerSeat = 0u;
  m_honba = 0u;
  m_riichiSticks = 0u;
  for (u8 s = 0u; s < kNumPlayers; ++s) {
    m_players[s] = PlayerState{};
    m_players[s].score = m_rules.startingScore();
  }
  dealShuffledHand();
}

void GameState::dealShuffledHand() {
  Array<u8, kNumTilesTotal> deck{};
  for (u8 i = 0u; i < kNumTilesTotal; ++i) {
    deck[i] = i;
  }
  for (u8 i = static_cast<u8>(kNumTilesTotal - 1u); i > 0u; --i) {
    const u8 j = static_cast<u8>(nextRand() % static_cast<u32>(i + 1u));
    const u8 tmp = deck[i];
    deck[i] = deck[j];
    deck[j] = tmp;
  }
  startHandWithWall(deck);
  m_dieA = static_cast<u8>((nextRand() % 6u) + 1u);
  m_dieB = static_cast<u8>((nextRand() % 6u) + 1u);
}

void GameState::startHandWithWall(
    const Array<u8, kNumTilesTotal> &wall) {
  m_wall = wall;
  m_liveIndex = 52u;
  m_liveEnd =
      static_cast<u8>(kNumTilesTotal - kDeadWallSize); // 122 -> 70 draws
  m_rinshanDrawn = 0u;
  m_totalKans = 0u;
  m_playerKans.fill(0u);
  m_revealedDoraCount = 1u;
  m_pendingKanDora = 0u;
  m_dieA = 1u;
  m_dieB = 1u;
  m_anyCallMade = false;
  m_justDrew = false;
  m_justCalledMeld = false;
  m_rinshanTurn = false;
  m_pendingRiichiDeclare = false;
  m_pendingRiichiDouble = false;
  m_pendingRiichiOpen = false;
  m_isChankanWindow = false;
  m_chankanIsAnkan = false;
  m_callFromSeat = 0xffu;
  m_callTileId = kInvalidTile;
  m_lastDiscardSeat = 0xffu;
  m_callNeeded.fill(false);
  m_callSubmitted.fill(false);
  m_lastResult = HandResult{};

  for (u8 s = 0u; s < kNumPlayers; ++s) {
    const i32 savedScore = m_players[s].score;
    m_players[s] = PlayerState{};
    m_players[s].score = savedScore;
  }

  u8 idx = 0u;
  for (u8 offset = 0u; offset < kNumPlayers; ++offset) {
    const u8 s = static_cast<u8>((m_dealerSeat + offset) & 3u);
    for (u8 t = 0u; t < 13u; ++t) {
      m_players[s].hand[t] = m_wall[idx++];
    }
    m_players[s].handCount = 13u;
    m_players[s].sortHand();
    updateWaitMask(s);
  }

  m_activeSeat = m_dealerSeat;
  m_phase = TurnPhase::PlayerAction;
  drawLiveTile(m_dealerSeat);
}

u8 GameState::doraIndicatorKind(u8 idx) const {
  if (idx >= m_revealedDoraCount || idx >= 5u) {
    return kInvalidTile;
  }
  return tileKind(m_wall[static_cast<size_t>(126u + idx)]);
}

u8 GameState::uraDoraIndicatorKind(u8 idx) const {
  if (idx >= m_revealedDoraCount || idx >= 5u) {
    return kInvalidTile;
  }
  return tileKind(m_wall[static_cast<size_t>(131u + idx)]);
}

u8 GameState::wallStackHeight(u8 stackIdx) const {
  if (stackIdx >= 68u) {
    return 0u;
  }
  const u8 topIdx = static_cast<u8>(static_cast<u32>(stackIdx) << 1u);
  const u8 botIdx = static_cast<u8>(topIdx + 1u);
  // live wall draws advance m_liveIndex from 52 up to m_liveEnd; rinshan
  // replacement draws deplete cleanly from the outer break end (135 down to
  // 132).
  const u8 outerEnd = static_cast<u8>(kNumTilesTotal - m_rinshanDrawn);
  const u8 topPresent = (topIdx >= m_liveIndex && topIdx < outerEnd) ? 1u : 0u;
  const u8 botPresent = (botIdx >= m_liveIndex && botIdx < outerEnd) ? 1u : 0u;
  return static_cast<u8>(topPresent + botPresent);
}

bool GameState::isDeadWallStack(u8 stackIdx) const {
  if (stackIdx >= 68u) {
    return false;
  }
  const u8 botIdx = static_cast<u8>((static_cast<u32>(stackIdx) << 1u) + 1u);
  return botIdx >= m_liveEnd;
}

void GameState::updateWaitMask(u8 seat) {
  PlayerState &p = m_players[seat];
  if (static_cast<u8>(p.handCount + p.meldCount * 3u) == 13u) {
    p.waitMask = computeWaitMask(p.closedCounts(), p.meldCount, p.ownedCounts(),
                                 m_rules.kansaiChiitoi);
  } else {
    p.waitMask = 0u;
  }
}

bool GameState::isFuriten(u8 seat) const {
  const PlayerState &p = m_players[seat];
  if (p.tempFuriten || p.riichiFuriten) {
    return true;
  }
  if (p.waitMask == 0u) {
    return false;
  }
  for (u8 i = 0u; i < p.discardCount; ++i) {
    if (waitMaskHas(p.waitMask, tileKind(p.discards[i].tileId))) {
      return true;
    }
  }
  return false;
}

namespace {

void addHandTilesToCounts(const PlayerState &p, TileCounts &vis) {
  for (u8 i = 0u; i < p.handCount; ++i) {
    if (p.hand[i] < kNumTilesTotal) {
      ++vis[tileKind(p.hand[i])];
    }
  }
}

void addPublicTilesToCounts(const PlayerState &p, TileCounts &vis) {
  for (u8 m = 0u; m < p.meldCount; ++m) {
    for (u8 t = 0u; t < p.melds[m].tileCount; ++t) {
      if (p.melds[m].tiles[t] < kNumTilesTotal) {
        ++vis[tileKind(p.melds[m].tiles[t])];
      }
    }
  }
  for (u8 d = 0u; d < p.discardCount; ++d) {
    if (!p.discards[d].called && p.discards[d].tileId < kNumTilesTotal) {
      ++vis[tileKind(p.discards[d].tileId)];
    }
  }
}

} // namespace

TileCounts GameState::visibleCountsFor(u8 observerSeat) const {
  TileCounts vis{};
  addHandTilesToCounts(m_players[observerSeat], vis);
  for (u8 s = 0u; s < kNumPlayers; ++s) {
    const PlayerState &p = m_players[s];
    if (s != observerSeat && p.openRiichi) {
      addHandTilesToCounts(p, vis);
    }
    addPublicTilesToCounts(p, vis);
  }
  for (u8 i = 0u; i < m_revealedDoraCount && i < 5u; ++i) {
    const u8 dk = doraIndicatorKind(i);
    if (dk < kNumTileKinds) {
      ++vis[dk];
    }
  }
  return vis;
}

void GameState::drawLiveTile(u8 seat) {
  PlayerState &p = m_players[seat];
  const u8 tid = m_wall[m_liveIndex++];
  p.hand[p.handCount++] = tid;
  p.drawnTileId = tid;
  p.kuikaeForbidA = kInvalidTile;
  p.kuikaeForbidB = kInvalidTile;
  m_justDrew = true;
  m_justCalledMeld = false;
  m_rinshanTurn = false;
  m_activeSeat = seat;
  m_phase = TurnPhase::PlayerAction;
}

void GameState::drawRinshanTile(u8 seat) {
  PlayerState &p = m_players[seat];
  const u8 tid = m_wall[static_cast<size_t>(122u + m_rinshanDrawn++)];
  if (m_liveEnd > m_liveIndex) {
    --m_liveEnd; // dead wall always remains 14 tiles
  }
  p.hand[p.handCount++] = tid;
  p.drawnTileId = tid;
  p.kuikaeForbidA = kInvalidTile;
  p.kuikaeForbidB = kInvalidTile;
  m_justDrew = true;
  m_justCalledMeld = false;
  m_rinshanTurn = true;
  m_activeSeat = seat;
  m_phase = TurnPhase::PlayerAction;
}

WinContext GameState::buildWinContext(u8 seat, u8 winTileId, bool isTsumo,
                                      bool isChankan) const {
  const PlayerState &p = m_players[seat];
  WinContext ctx{};
  ctx.roundWind = m_roundWind;
  ctx.seatWind = seatWind(seat);
  ctx.winTileId = winTileId;
  ctx.isTsumo = isTsumo;
  ctx.isDealer = (seat == m_dealerSeat);
  ctx.riichi = p.riichi;
  ctx.doubleRiichi = p.doubleRiichi;
  ctx.openRiichi = p.openRiichi;
  ctx.openRiichiDealIn =
      !isTsumo && p.openRiichi &&
      (m_rules.openRiichi == OpenRiichiMode::YakumanDealIn) &&
      m_callFromSeat < kNumPlayers && !m_players[m_callFromSeat].riichi;
  ctx.ippatsu = p.ippatsu;
  ctx.rinshan = isTsumo && m_rinshanTurn;
  ctx.chankan = !isTsumo && isChankan;
  ctx.haitei = isTsumo && !m_rinshanTurn && remainingLiveTiles() == 0u;
  ctx.houtei = !isTsumo && !isChankan && remainingLiveTiles() == 0u;
  ctx.tenhou = isTsumo && !m_anyCallMade && !p.firstTurnDone &&
               seat == m_dealerSeat && !m_rinshanTurn;
  ctx.chiihou = isTsumo && !m_anyCallMade && !p.firstTurnDone &&
                seat != m_dealerSeat && !m_rinshanTurn;
  ctx.doraCount = m_revealedDoraCount;
  ctx.uraDoraCount = m_revealedDoraCount;
  for (u8 i = 0u; i < m_revealedDoraCount && i < 5u; ++i) {
    ctx.doraIndicators[i] = doraIndicatorKind(i);
    ctx.uraDoraIndicators[i] = uraDoraIndicatorKind(i);
  }
  ctx.honba = m_honba;
  return ctx;
}

bool GameState::canSeatRon(u8 seat, u8 tileId, bool isChankan,
                           HandScore *outScore) const {
  const PlayerState &p = m_players[seat];
  const u8 kind = tileKind(tileId);
  if (!waitMaskHas(p.waitMask, kind)) {
    return false;
  }
  if (isFuriten(seat)) {
    return false;
  }
  Array<u8, kMaxHandTiles> tmpHand = p.hand;
  tmpHand[p.handCount] = tileId;
  const u8 cnt = static_cast<u8>(p.handCount + 1u);

  // robbing an ankan is only permitted for kokushi musou when enabled.
  if (isChankan && m_chankanIsAnkan) {
    if (!m_rules.kokushiChankanAnkan || p.meldCount != 0u) {
      return false;
    }
    TileCounts c = p.closedCounts();
    ++c[kind];
    if (!isCompleteKokushi(c, 0u)) {
      return false;
    }
  }

  const WinContext ctx = buildWinContext(seat, tileId, false, isChankan);
  const HandScore sc = evaluateHand(tmpHand.data(), cnt, p.melds.data(),
                                    p.meldCount, ctx, m_rules);
  if (!sc.valid) {
    return false;
  }
  if (outScore != nullptr) {
    *outScore = sc;
  }
  return true;
}

bool GameState::canDeclareRiichiDiscard(u8 seat,
                                        u8 discardTileId) const {
  const PlayerState &p = m_players[seat];
  if (p.riichi || !p.isClosed() || p.score < 1000 ||
      remainingLiveTiles() < 4u || !m_justDrew) {
    return false;
  }
  TileCounts closed = p.closedCounts();
  const u8 dk = tileKind(discardTileId);
  if (closed[dk] == 0u) {
    return false;
  }
  --closed[dk];
  TileCounts owned = p.ownedCounts();
  --owned[dk];
  return computeWaitMask(closed, p.meldCount, owned, m_rules.kansaiChiitoi) !=
         0u;
}

bool GameState::hasNonKuikaeDiscardAfterChii(u8 seat, u8 calledKind, u8 tileA,
                                             u8 tileB) const {
  const PlayerState &p = m_players[seat];
  const u8 kA = tileKind(tileA);
  const u8 kB = tileKind(tileB);
  const u8 minK = minVal(calledKind, minVal(kA, kB));
  const u8 forbidA = calledKind;
  u8 forbidB = kInvalidTile;
  if (calledKind == minK && tileNumber(minK) <= 6u) {
    forbidB = static_cast<u8>(minK + 3u);
  } else if (calledKind == static_cast<u8>(minK + 2u) &&
             tileNumber(minK) >= 2u) {
    forbidB = static_cast<u8>(minK - 1u);
  }
  for (u8 i = 0u; i < p.handCount; ++i) {
    const u8 tid = p.hand[i];
    if (tid == tileA || tid == tileB) {
      continue;
    }
    const u8 k = tileKind(tid);
    if (k != forbidA && k != forbidB) {
      return true;
    }
  }
  return false;
}

void GameState::clearAllIppatsu() {
  for (u8 s = 0u; s < kNumPlayers; ++s) {
    m_players[s].ippatsu = false;
  }
}

void GameState::revealPendingKanDora() {
  while (m_pendingKanDora > 0u && m_revealedDoraCount < 5u) {
    ++m_revealedDoraCount;
    --m_pendingKanDora;
  }
}

void GameState::finalizeRiichiIfPending() {
  if (!m_pendingRiichiDeclare) {
    return;
  }
  PlayerState &p = m_players[m_callFromSeat];
  p.score -= 1000;
  ++m_riichiSticks;
  p.riichi = true;
  p.doubleRiichi = m_pendingRiichiDouble;
  p.openRiichi = m_pendingRiichiOpen;
  p.ippatsu = true;
  m_pendingRiichiDeclare = false;
  m_pendingRiichiDouble = false;
  m_pendingRiichiOpen = false;
}

bool GameState::checkSuufonRenda() const {
  if (!m_rules.abortiveDraws || m_anyCallMade) {
    return false;
  }
  u8 windKind = kInvalidTile;
  for (u8 s = 0u; s < kNumPlayers; ++s) {
    const PlayerState &p = m_players[s];
    if (!p.firstTurnDone || p.discardCount != 1u ||
        !isWind(p.firstDiscardKind)) {
      return false;
    }
    if (windKind == kInvalidTile) {
      windKind = p.firstDiscardKind;
    } else if (p.firstDiscardKind != windKind) {
      return false;
    }
  }
  return windKind != kInvalidTile;
}

bool GameState::checkSuukaikanPending() const {
  if (!m_rules.abortiveDraws || m_totalKans < 4u) {
    return false;
  }
  u8 distinctKanPlayers = 0u;
  for (u8 s = 0u; s < kNumPlayers; ++s) {
    if (m_playerKans[s] > 0u) {
      ++distinctKanPlayers;
    }
  }
  return distinctKanPlayers >= 2u;
}

void GameState::finishByTsumo(u8 seat, const HandScore &score) {
  HandResult res{};
  res.outcome = HandOutcome::Tsumo;
  res.winnerCount = 1u;
  res.winners[0] = WinnerEntry{.seat = seat, .score = score, .paoSeat = 0xffu};
  res.riichiSticksWon = m_riichiSticks;
  res.honbaPaid = m_honba;
  res.dealerRetained = (seat == m_dealerSeat);

  u8 paoSeat = 0xffu;
  if (m_rules.pao) {
    if (hasYaku(score.yakuBits, Yaku::Daisangen) &&
        m_players[seat].paoDaisangenFrom < kNumPlayers) {
      paoSeat = m_players[seat].paoDaisangenFrom;
    } else if (hasYaku(score.yakuBits, Yaku::Daisuushii) &&
               m_players[seat].paoDaisuushiiFrom < kNumPlayers) {
      paoSeat = m_players[seat].paoDaisuushiiFrom;
    }
  }
  res.winners[0].paoSeat = paoSeat;

  const i32 honbaTotal = static_cast<i32>(m_honba) * 300;
  const i32 riichiBonus = static_cast<i32>(m_riichiSticks) * 1000;

  if (paoSeat < kNumPlayers) {
    const i32 pay = score.totalHandPoints + honbaTotal;
    res.scoreDeltas[paoSeat] -= pay;
    res.scoreDeltas[seat] += pay + riichiBonus;
  } else {
    const i32 honbaEach = static_cast<i32>(m_honba) * 100;
    for (u8 s = 0u; s < kNumPlayers; ++s) {
      if (s == seat) {
        continue;
      }
      const i32 pay = ((seat != m_dealerSeat && s == m_dealerSeat)
                           ? score.tsumoDealerPayment
                           : score.tsumoNonDealerPayment) +
                      honbaEach;
      res.scoreDeltas[s] -= pay;
      res.scoreDeltas[seat] += pay;
    }
    res.scoreDeltas[seat] += riichiBonus;
  }

  for (u8 s = 0u; s < kNumPlayers; ++s) {
    m_players[s].score += res.scoreDeltas[s];
  }
  m_riichiSticks = 0u;
  m_lastResult = res;
  m_phase = TurnPhase::HandOver;
}

void GameState::finishByRon(const Array<u8, 3> &winnerSeats,
                            const Array<HandScore, 3> &winnerScores,
                            u8 winnerCount) {
  HandResult res{};
  res.outcome = HandOutcome::Ron;
  res.loserSeat = m_callFromSeat;
  res.winnerCount = winnerCount;
  res.riichiSticksWon = m_riichiSticks;
  res.honbaPaid = m_honba;

  // atamahane (winnerSeats[0]) receives all accumulated riichi sticks & honba.
  const i32 honbaTotal = static_cast<i32>(m_honba) * 300;
  const i32 riichiBonus = static_cast<i32>(m_riichiSticks) * 1000;

  for (u8 i = 0u; i < winnerCount; ++i) {
    const u8 ws = winnerSeats[i];
    const HandScore &sc = winnerScores[i];
    if (ws == m_dealerSeat) {
      res.dealerRetained = true;
    }

    u8 paoSeat = 0xffu;
    if (m_rules.pao) {
      if (hasYaku(sc.yakuBits, Yaku::Daisangen) &&
          m_players[ws].paoDaisangenFrom < kNumPlayers) {
        paoSeat = m_players[ws].paoDaisangenFrom;
      } else if (hasYaku(sc.yakuBits, Yaku::Daisuushii) &&
                 m_players[ws].paoDaisuushiiFrom < kNumPlayers) {
        paoSeat = m_players[ws].paoDaisuushiiFrom;
      }
    }
    res.winners[i] = WinnerEntry{.seat = ws, .score = sc, .paoSeat = paoSeat};

    if (paoSeat < kNumPlayers && paoSeat != m_callFromSeat) {
      const i32 half = sc.ronPayment / 2;
      res.scoreDeltas[paoSeat] -= half;
      res.scoreDeltas[m_callFromSeat] -= (sc.ronPayment - half);
      res.scoreDeltas[ws] += sc.ronPayment;
    } else {
      res.scoreDeltas[m_callFromSeat] -= sc.ronPayment;
      res.scoreDeltas[ws] += sc.ronPayment;
    }

    if (i == 0u) {
      res.scoreDeltas[m_callFromSeat] -= honbaTotal;
      res.scoreDeltas[ws] += honbaTotal + riichiBonus;
    }
  }

  for (u8 s = 0u; s < kNumPlayers; ++s) {
    m_players[s].score += res.scoreDeltas[s];
  }
  m_riichiSticks = 0u;
  m_pendingRiichiDeclare = false;
  m_pendingRiichiDouble = false;
  m_pendingRiichiOpen = false;
  m_lastResult = res;
  m_phase = TurnPhase::HandOver;
}

void GameState::settleNagashiDraw(HandResult &res) const {
  res.outcome = HandOutcome::NagashiMangan;
  for (u8 s = 0u; s < kNumPlayers; ++s) {
    if (!res.nagashiWinners[s]) {
      continue;
    }
    const bool isDealer = (s == m_dealerSeat);
    for (u8 other = 0u; other < kNumPlayers; ++other) {
      if (other == s) {
        continue;
      }
      const i32 pay = (isDealer || other == m_dealerSeat) ? 4000 : 2000;
      res.scoreDeltas[other] -= pay;
      res.scoreDeltas[s] += pay;
    }
  }
}

void GameState::finishExhaustiveDraw() {
  HandResult res{};
  u8 tenpaiCount = 0u;
  u8 nagashiCount = 0u;
  for (u8 s = 0u; s < kNumPlayers; ++s) {
    updateWaitMask(s);
    res.tenpaiAtDraw[s] = (m_players[s].waitMask != 0u);
    if (res.tenpaiAtDraw[s]) {
      ++tenpaiCount;
    }
    if (m_rules.nagashiMangan && m_players[s].nagashiEligible &&
        m_players[s].discardCount > 0u) {
      res.nagashiWinners[s] = true;
      ++nagashiCount;
    }
  }
  res.dealerRetained = res.tenpaiAtDraw[m_dealerSeat];

  if (nagashiCount > 0u) {
    settleNagashiDraw(res);
  } else {
    res.outcome = HandOutcome::ExhaustiveDraw;
    if (tenpaiCount > 0u && tenpaiCount < 4u) {
      const i32 gain = 3000 / static_cast<i32>(tenpaiCount);
      const i32 loss = 3000 / static_cast<i32>(4u - tenpaiCount);
      for (u8 s = 0u; s < kNumPlayers; ++s) {
        res.scoreDeltas[s] = res.tenpaiAtDraw[s] ? gain : -loss;
      }
    }
  }

  for (u8 s = 0u; s < kNumPlayers; ++s) {
    m_players[s].score += res.scoreDeltas[s];
  }
  m_lastResult = res;
  m_phase = TurnPhase::HandOver;
}

void GameState::finishAbortiveDraw(HandOutcome outcome) {
  HandResult res{};
  res.outcome = outcome;
  res.dealerRetained = true;
  m_pendingRiichiDeclare = false;
  m_pendingRiichiDouble = false;
  m_pendingRiichiOpen = false;
  m_lastResult = res;
  m_phase = TurnPhase::HandOver;
}

bool GameState::isInSuddenDeath() const {
  if (m_rules.matchLength == MatchLength::EastOnly) {
    return m_roundWind == Wind::South || m_roundWind == Wind::West;
  }
  return m_roundWind == Wind::West;
}

bool GameState::isAllLast() const {
  if (isInSuddenDeath()) {
    return true;
  }
  if (m_rules.matchLength == MatchLength::EastOnly) {
    return m_roundWind == Wind::East && m_kyoku == 3u;
  }
  return m_roundWind == Wind::South && m_kyoku == 3u;
}

Array<u8, kNumPlayers> GameState::standings() const {
  Array<u8, kNumPlayers> order = {0u, 1u, 2u, 3u};
  for (u8 i = 1u; i < kNumPlayers; ++i) {
    const u8 key = order[i];
    u8 j = i;
    while (j > 0u && m_players[key].score > m_players[order[j - 1u]].score) {
      order[j] = order[j - 1u];
      --j;
    }
    order[j] = key;
  }
  return order;
}

void GameState::finalizeMatchScores() {
  if (m_riichiSticks > 0u) {
    const auto rank = standings();
    m_players[rank[0]].score += static_cast<i32>(m_riichiSticks) * 1000;
    m_riichiSticks = 0u;
  }
  m_phase = TurnPhase::MatchOver;
}

bool GameState::rotateDealerAndRound(bool isDraw,
                                     bool reachedTarget) {
  m_honba = isDraw ? static_cast<u16>(m_honba + 1u) : 0u;
  m_dealerSeat = nextSeat(m_dealerSeat);
  ++m_kyoku;
  if (m_kyoku < 4u) {
    return false;
  }
  m_kyoku = 0u;
  const Wind prevWind = m_roundWind;
  if (m_roundWind == Wind::East) {
    m_roundWind = Wind::South;
  } else if (m_roundWind == Wind::South) {
    m_roundWind = Wind::West;
  } else {
    // completed West 4 sudden death -> match ends unconditionally.
    finalizeMatchScores();
    return true;
  }

  const bool finishedScheduled =
      (m_rules.matchLength == MatchLength::EastOnly &&
       prevWind == Wind::East) ||
      (m_rules.matchLength == MatchLength::EastSouth &&
       prevWind == Wind::South);
  if (finishedScheduled && (!m_rules.suddenDeathWest || reachedTarget)) {
    finalizeMatchScores();
    return true;
  }
  return false;
}

void GameState::advanceAfterHand() {
  if (m_phase != TurnPhase::HandOver) {
    return;
  }

  if (m_rules.tobi) {
    for (u8 s = 0u; s < kNumPlayers; ++s) {
      if (m_players[s].score < 0) {
        finalizeMatchScores();
        return;
      }
    }
  }

  const HandOutcome out = m_lastResult.outcome;
  const bool isAbortive = (out == HandOutcome::AbortiveKyuushuu ||
                           out == HandOutcome::AbortiveSuufon ||
                           out == HandOutcome::AbortiveSuuchaRiichi ||
                           out == HandOutcome::AbortiveSuukaikan ||
                           out == HandOutcome::AbortiveSanchahou);
  if (isAbortive) {
    ++m_honba;
    dealShuffledHand();
    return;
  }

  const auto rank = standings();
  const bool reachedTarget =
      (m_players[rank[0]].score >= RuleConfig::targetScore());
  if (isInSuddenDeath() && reachedTarget) {
    finalizeMatchScores();
    return;
  }

  if (m_lastResult.dealerRetained) {
    if (isAllLast() && m_rules.agariyame && rank[0] == m_dealerSeat &&
        (!m_rules.suddenDeathWest || reachedTarget)) {
      finalizeMatchScores();
      return;
    }
    ++m_honba;
    dealShuffledHand();
    return;
  }

  const bool isDraw =
      (out == HandOutcome::ExhaustiveDraw || out == HandOutcome::NagashiMangan);
  if (rotateDealerAndRound(isDraw, reachedTarget)) {
    return;
  }
  dealShuffledHand();
}

} // namespace riichi
