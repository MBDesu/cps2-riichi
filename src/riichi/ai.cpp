#include "riichi/ai.h"

namespace riichi {
namespace {

bool isGenbutsuAgainst(const GameState &state, u8 threatSeat,
                       u8 kind) {
  const PlayerState &opp = state.player(threatSeat);
  for (u8 i = 0u; i < opp.discardCount; ++i) {
    if (tileKind(opp.discards[i].tileId) == kind) {
      return true;
    }
  }
  return false;
}

bool isSujiAgainst(const GameState &state, u8 threatSeat, u8 kind) {
  if (kind >= 27u) {
    return false;
  }
  const u8 base = static_cast<u8>((kind / 9u) * 9u);
  const u8 n = static_cast<u8>(kind - base);
  if (n <= 2u) {
    return isGenbutsuAgainst(state, threatSeat, static_cast<u8>(base + n + 3u));
  }
  if (n >= 6u) {
    return isGenbutsuAgainst(state, threatSeat, static_cast<u8>(base + n - 3u));
  }
  // middle 4/5/6 requires double suji
  return isGenbutsuAgainst(state, threatSeat, static_cast<u8>(base + n - 3u)) &&
         isGenbutsuAgainst(state, threatSeat, static_cast<u8>(base + n + 3u));
}

int kabeEdgeBonus(u8 nearCount, u8 farCount, int wallBonus,
                  int oneChanceBonus) {
  if (nearCount >= 4u || farCount >= 4u) {
    return wallBonus;
  }
  if (nearCount == 3u) {
    return oneChanceBonus;
  }
  return 0;
}

int kabeBonus(u8 kind, const TileCounts &vis) {
  if (kind >= 27u) {
    return 0;
  }
  const u8 base = static_cast<u8>((kind / 9u) * 9u);
  const u8 n = static_cast<u8>(kind - base);
  switch (n) {
  case 0u:
    return kabeEdgeBonus(vis[base + 1u], vis[base + 2u], 130, 45);
  case 1u:
    return kabeEdgeBonus(vis[base + 2u], 0u, 120, 40);
  case 2u:
    return kabeEdgeBonus(vis[base + 3u], 0u, 105, 35);
  case 8u:
    return kabeEdgeBonus(vis[base + 7u], vis[base + 6u], 130, 45);
  case 7u:
    return kabeEdgeBonus(vis[base + 6u], 0u, 120, 40);
  case 6u:
    return kabeEdgeBonus(vis[base + 5u], 0u, 105, 35);
  default:
    return 0;
  }
}

bool isDoraTile(u8 tileId, const GameState &state) {
  if (isAkaDoraId(tileId, state.rules().akaDora)) {
    return true;
  }
  const u8 k = tileKind(tileId);
  for (u8 i = 0u; i < state.revealedDoraCount(); ++i) {
    if (doraFromIndicator(state.doraIndicatorKind(i)) == k) {
      return true;
    }
  }
  return false;
}

int countOwnDora(const GameState &state, u8 seat) {
  const PlayerState &p = state.player(seat);
  int total = 0;
  for (u8 i = 0u; i < p.handCount; ++i) {
    if (isDoraTile(p.hand[i], state)) {
      ++total;
    }
  }
  for (u8 m = 0u; m < p.meldCount; ++m) {
    for (u8 t = 0u; t < p.melds[m].tileCount; ++t) {
      if (isDoraTile(p.melds[m].tiles[t], state)) {
        ++total;
      }
    }
  }
  return total;
}

int tileKeepUtility(u8 tileId, const GameState &state, u8 seat) {
  const u8 k = tileKind(tileId);
  int val = 0;
  if (isAkaDoraId(tileId, state.rules().akaDora)) {
    val += 40;
  }
  for (u8 i = 0u; i < state.revealedDoraCount(); ++i) {
    if (doraFromIndicator(state.doraIndicatorKind(i)) == k) {
      val += 35;
    }
  }
  if (k < 27u) {
    const u8 num = tileNumber(k);
    if (num >= 3u && num <= 7u) {
      val += 12;
    } else if (num == 2u || num == 8u) {
      val += 6;
    }
  } else {
    if (isDragon(k) || k == windToTileKind(state.roundWind()) ||
        k == windToTileKind(state.seatWind(seat))) {
      val += 10;
    }
  }
  return val;
}

bool anyOpponentRiichi(const GameState &state, u8 seat) {
  for (u8 s = 0u; s < kNumPlayers; ++s) {
    if (s != seat && state.player(s).riichi) {
      return true;
    }
  }
  return false;
}

int countMeldDora(const PlayerState &player, const GameState &state) {
  int total = 0;
  for (u8 m = 0u; m < player.meldCount; ++m) {
    for (u8 t = 0u; t < player.melds[m].tileCount; ++t) {
      if (isDoraTile(player.melds[m].tiles[t], state)) {
        ++total;
      }
    }
  }
  return total;
}

bool hasOpenThreat(const GameState &state, u8 seat) {
  for (u8 s = 0u; s < kNumPlayers; ++s) {
    if (s == seat) {
      continue;
    }
    const PlayerState &opp = state.player(s);
    if (opp.meldCount >= 3u) {
      return true;
    }
    if (opp.meldCount >= 2u && countMeldDora(opp, state) >= 1) {
      return true;
    }
  }
  return false;
}

int shapeSafetyScore(const GameState &state, u8 tileId, u8 k,
                     const TileCounts &vis) {
  int score = 0;
  if (isHonor(k)) {
    if (vis[k] >= 3u) {
      score += 210; // last copy of an honor (impossible pair/pon wait)
    } else if (vis[k] == 2u) {
      score += 125;
    } else if (vis[k] == 1u) {
      score += 45;
    } else {
      score -= 20;
    }
  } else {
    score += kabeBonus(k, vis);
    const u8 num = tileNumber(k);
    if (num == 1u || num == 9u) {
      score += 35;
    } else if (num == 2u || num == 8u) {
      score -= 15;
    } else if (num == 3u || num == 7u) {
      score -= 40;
    } else {
      score -= 70; // 4/5/6 middle tiles are highest ryanmen danger
    }
  }
  if (isDoraTile(tileId, state)) {
    score -= 110;
  }
  return score;
}

int threatSafetyDelta(const GameState &state, u8 threatSeat,
                      const PlayerState &opp, u8 k, int weight,
                      bool &safeVsAllThreats) {
  if (opp.openRiichi) {
    if (waitMaskHas(opp.waitMask, k)) {
      safeVsAllThreats = false;
      return -50000;
    }
    return 240 * weight;
  }
  if (isGenbutsuAgainst(state, threatSeat, k)) {
    return 240 * weight;
  }
  safeVsAllThreats = false;
  if (isSujiAgainst(state, threatSeat, k)) {
    return (isTerminal(k) ? 105 : 75) * weight;
  }
  return 0;
}

int safetyScore(const GameState &state, u8 seat, u8 tileId,
                const TileCounts &vis) {
  const u8 k = tileKind(tileId);
  int score = 0;
  bool safeVsAllThreats = true;
  int threatCount = 0;

  for (u8 s = 0u; s < kNumPlayers; ++s) {
    if (s == seat) {
      continue;
    }
    const PlayerState &opp = state.player(s);
    const bool isRiichi = opp.riichi;
    if (!isRiichi && opp.meldCount < 2u) {
      continue;
    }
    ++threatCount;
    const int weight = isRiichi ? 2 : 1;
    score += threatSafetyDelta(state, s, opp, k, weight, safeVsAllThreats);
  }

  if (threatCount > 0 && safeVsAllThreats) {
    score += 400;
  }
  if (!safeVsAllThreats || threatCount == 0) {
    score += shapeSafetyScore(state, tileId, k, vis);
  }
  return score;
}

Action chooseCallAction(const GameState &state, u8 seat,
                        const LegalActions &legal, bool oppRiichi,
                        int ownDora) {
  const PlayerState &p = state.player(seat);
  const bool kansai = state.rules().kansaiChiitoi;
  const TileCounts closed = p.closedCounts();
  const TileCounts owned = p.ownedCounts();
  const int curSh = computeShanten(closed, p.meldCount, owned, kansai);
  if (oppRiichi && curSh >= 2) {
    return Action{.type = ActionType::Pass};
  }

  const u8 ck = tileKind(state.pendingCallTileId());
  const bool isYakuhaiCall = isDragon(ck) ||
                             ck == windToTileKind(state.roundWind()) ||
                             ck == windToTileKind(state.seatWind(seat));

  for (u8 i = 0u; i < legal.count; ++i) {
    const Action &a = legal.items[i];
    if (a.type == ActionType::Pon) {
      if (oppRiichi && curSh >= 1 && ownDora < 2) {
        continue;
      }
      if (isYakuhaiCall || (!p.isClosed() && curSh <= 1)) {
        return a;
      }
    }
    if (a.type == ActionType::Chii && !p.isClosed() && curSh <= 1) {
      if (oppRiichi && ownDora < 1) {
        continue;
      }
      TileCounts after = closed;
      --after[tileKind(a.meldTileA)];
      --after[tileKind(a.meldTileB)];
      if (computeShanten(after, static_cast<u8>(p.meldCount + 1u), owned,
                         kansai) < curSh) {
        return a;
      }
    }
  }
  return Action{.type = ActionType::Pass};
}

bool isOpenRiichiDealInKind(const GameState &state, u8 seat, u8 kind) {
  for (u8 s = 0u; s < kNumPlayers; ++s) {
    if (s != seat && state.player(s).openRiichi &&
        waitMaskHas(state.player(s).waitMask, kind)) {
      return true;
    }
  }
  return false;
}

bool pickSpecialTurnAction(const GameState &state, u8 seat,
                           const LegalActions &legal, const TileCounts &vis,
                           bool oppRiichi, Action &outAction) {
  const PlayerState &p = state.player(seat);
  const bool kansai = state.rules().kansaiChiitoi;

  Action bestRiichi{};
  int bestRiichiUke = -1;
  for (u8 i = 0u; i < legal.count; ++i) {
    if (legal.items[i].type != ActionType::Riichi) {
      continue;
    }
    const u8 k = tileKind(legal.items[i].tileId);
    if (isOpenRiichiDealInKind(state, seat, k)) {
      continue;
    }
    TileCounts c = p.closedCounts();
    TileCounts o = p.ownedCounts();
    --c[k];
    --o[k];
    const int uke = static_cast<int>(
        computeUkeire(c, p.meldCount, o, vis, nullptr, kansai));
    if (uke > bestRiichiUke) {
      bestRiichiUke = uke;
      bestRiichi = legal.items[i];
    }
  }
  if (bestRiichiUke > 0) {
    if (state.rules().openRiichiEnabled() && bestRiichiUke >= 6 &&
        ((state.remainingLiveTiles() + seat) & 3u) == 0u) {
      bestRiichi.type = ActionType::OpenRiichi;
    }
    outAction = bestRiichi;
    return true;
  }

  // never feed extra kan dora into an opponent's riichi
  if (!oppRiichi) {
    for (u8 i = 0u; i < legal.count; ++i) {
      if (legal.items[i].type == ActionType::Ankan) {
        outAction = legal.items[i];
        return true;
      }
    }
  }

  for (u8 i = 0u; i < legal.count; ++i) {
    if (legal.items[i].type == ActionType::KyuushuuKyuuhai) {
      const TileCounts c = p.closedCounts();
      if (shantenKokushi(c, 0u) >= 3 && shantenStandard(c, 0u) >= 4) {
        outAction = legal.items[i];
        return true;
      }
    }
  }
  return false;
}

void collectBestTilePerKind(
    const GameState &state, const LegalActions &legal,
    Array<u8, kNumTileKinds> &bestTileForKind) {
  bestTileForKind.fill(kInvalidTile);
  for (u8 i = 0u; i < legal.count; ++i) {
    if (legal.items[i].type != ActionType::Discard) {
      continue;
    }
    const u8 tid = legal.items[i].tileId;
    const u8 k = tileKind(tid);
    if (bestTileForKind[k] == kInvalidTile ||
        (isAkaDoraId(bestTileForKind[k], state.rules().akaDora) &&
         !isAkaDoraId(tid, state.rules().akaDora))) {
      bestTileForKind[k] = tid;
    }
  }
}

bool shouldFoldHand(const PlayerState &p, bool oppRiichi, bool openThreat,
                    int minDiscardShanten, int ownDora) {
  if (p.riichi) {
    return false;
  }
  if (oppRiichi &&
      (minDiscardShanten >= 2 ||
       (minDiscardShanten == 1 && !p.isClosed() && ownDora == 0))) {
    return true;
  }
  return openThreat && minDiscardShanten >= 3 && ownDora == 0;
}

struct DiscardEvalContext {
  const GameState &state;
  u8 seat = 0u;
  int minDiscardShanten = 99;
  const TileCounts &baseClosed;
  const TileCounts &baseOwned;
  const TileCounts &vis;
  bool oppRiichi = false;
  bool openThreat = false;
  bool foldMode = false;
};

int scoreDiscardCandidate(const DiscardEvalContext &ctx, u8 k, u8 tid,
                          int sh) {
  if (ctx.foldMode) {
    return safetyScore(ctx.state, ctx.seat, tid, ctx.vis) * 10 -
           tileKeepUtility(tid, ctx.state, ctx.seat);
  }
  const PlayerState &p = ctx.state.player(ctx.seat);
  int uke = 0;
  if (sh == ctx.minDiscardShanten && sh <= 1) {
    TileCounts c = ctx.baseClosed;
    TileCounts o = ctx.baseOwned;
    --c[k];
    --o[k];
    uke = static_cast<int>(computeUkeire(c, p.meldCount, o, ctx.vis, nullptr,
                                         ctx.state.rules().kansaiChiitoi));
  }
  int eval =
      (8 - sh) * 1000 + uke * 25 - tileKeepUtility(tid, ctx.state, ctx.seat);
  if (ctx.oppRiichi) {
    eval += safetyScore(ctx.state, ctx.seat, tid, ctx.vis) * 2;
  } else if (ctx.openThreat) {
    eval += safetyScore(ctx.state, ctx.seat, tid, ctx.vis);
  }
  return eval;
}

Action chooseDiscardAction(const GameState &state, u8 seat,
                           const LegalActions &legal, const TileCounts &vis,
                           bool oppRiichi, bool openThreat,
                           int ownDora) {
  const PlayerState &p = state.player(seat);
  const TileCounts baseClosed = p.closedCounts();
  const TileCounts baseOwned = p.ownedCounts();
  Array<u8, kNumTileKinds> bestTileForKind{};
  collectBestTilePerKind(state, legal, bestTileForKind);

  Array<i16, kNumTileKinds> shByKind{};
  shByKind.fill(99);
  int minDiscardShanten = 99;
  for (u8 k = 0u; k < kNumTileKinds; ++k) {
    if (bestTileForKind[k] == kInvalidTile) {
      continue;
    }
    TileCounts c = baseClosed;
    TileCounts o = baseOwned;
    --c[k];
    --o[k];
    const int sh = computeShanten(c, p.meldCount, o, state.rules().kansaiChiitoi);
    shByKind[k] = static_cast<i16>(sh);
    minDiscardShanten = minVal(minDiscardShanten, sh);
  }

  const bool foldMode =
      shouldFoldHand(p, oppRiichi, openThreat, minDiscardShanten, ownDora);
  const DiscardEvalContext evalCtx{
      .state = state,
      .seat = seat,
      .minDiscardShanten = minDiscardShanten,
      .baseClosed = baseClosed,
      .baseOwned = baseOwned,
      .vis = vis,
      .oppRiichi = oppRiichi,
      .openThreat = openThreat,
      .foldMode = foldMode,
  };

  Action bestDiscard = legal.items[0];
  bool hasBest = false;
  int bestScore = 0;
  for (u8 k = 0u; k < kNumTileKinds; ++k) {
    const u8 tid = bestTileForKind[k];
    if (tid == kInvalidTile) {
      continue;
    }
    const int eval =
        scoreDiscardCandidate(evalCtx, k, tid, static_cast<int>(shByKind[k]));
    if (!hasBest || eval > bestScore) {
      hasBest = true;
      bestScore = eval;
      bestDiscard = Action{.type = ActionType::Discard, .tileId = tid};
    }
  }
  return bestDiscard;
}

} // namespace

Action chooseAiAction(const GameState &state, u8 seat) {
  const LegalActions legal = state.legalActions(seat);
  if (legal.count == 0u) {
    return Action{.type = ActionType::Pass};
  }

  for (u8 i = 0u; i < legal.count; ++i) {
    if (legal.items[i].type == ActionType::Tsumo ||
        legal.items[i].type == ActionType::Ron) {
      return legal.items[i];
    }
  }

  const TileCounts vis = state.visibleCountsFor(seat);
  const bool oppRiichi = anyOpponentRiichi(state, seat);
  const bool openThreat = hasOpenThreat(state, seat);
  const int ownDora = countOwnDora(state, seat);

  if (state.phase() == TurnPhase::CallWindow) {
    return chooseCallAction(state, seat, legal, oppRiichi, ownDora);
  }

  Action special{};
  if (pickSpecialTurnAction(state, seat, legal, vis, oppRiichi, special)) {
    return special;
  }

  return chooseDiscardAction(state, seat, legal, vis, oppRiichi, openThreat,
                             ownDora);
}

} // namespace riichi
