#include "riichi/hand_eval.h"

#include "hand_eval_internal.h"
#include "riichi/shanten.h"

namespace riichi {
namespace {

using detail::DoraTotals;
using detail::EvalGroup;
using detail::EvalInput;
using detail::GroupKind;
using detail::HandDecomp;
using detail::groupContains;
using detail::isBetterScore;
using detail::scoreChiitoitsu;
using detail::scoreKokushi;
using detail::scoreStandardAssignment;

DoraTotals countDora(const u8 *handTileIds, u8 handCount, const Meld *melds,
                     u8 meldCount, const WinContext &ctx,
                     const RuleConfig &rules) {
  DoraTotals d{};
  const auto tallyTile = [&](u8 tid) {
    if (tid == kInvalidTile) {
      return;
    }
    const u8 kind = tileKind(tid);
    if (isAkaDoraId(tid, rules.akaDora)) {
      ++d.aka;
    }
    for (u8 i = 0u; i < ctx.doraCount && i < 5u; ++i) {
      if (doraFromIndicator(ctx.doraIndicators[i]) == kind) {
        ++d.regular;
      }
    }
    if (ctx.riichi || ctx.doubleRiichi) {
      for (u8 i = 0u; i < ctx.uraDoraCount && i < 5u; ++i) {
        if (doraFromIndicator(ctx.uraDoraIndicators[i]) == kind) {
          ++d.ura;
        }
      }
    }
  };

  for (u8 i = 0u; i < handCount; ++i) {
    tallyTile(handTileIds[i]);
  }
  for (u8 m = 0u; m < meldCount; ++m) {
    for (u8 t = 0u; t < melds[m].tileCount; ++t) {
      tallyTile(melds[m].tiles[t]);
    }
  }
  return d;
}

template <typename Callback>
void enumerateClosedGroups(TileCounts &work, u8 startIdx, u8 needed,
                           Array<EvalGroup, 4> &groups, u8 depth,
                           const Callback &cb) {
  if (depth == needed) {
    cb(groups);
    return;
  }
  u8 idx = startIdx;
  while (idx < kNumTileKinds && work[idx] == 0u) {
    ++idx;
  }
  if (idx >= kNumTileKinds) {
    return;
  }
  if (work[idx] >= 3u) {
    work[idx] = static_cast<u8>(work[idx] - 3u);
    groups[depth] = EvalGroup{
        .kind = GroupKind::Triplet, .baseKind = idx, .isOpen = false};
    enumerateClosedGroups(work, idx, needed, groups,
                          static_cast<u8>(depth + 1u), cb);
    work[idx] = static_cast<u8>(work[idx] + 3u);
  }
  if (idx < 27u && (idx % 9u) <= 6u && work[idx] >= 1u &&
      work[idx + 1u] >= 1u && work[idx + 2u] >= 1u) {
    --work[idx];
    --work[idx + 1u];
    --work[idx + 2u];
    groups[depth] = EvalGroup{
        .kind = GroupKind::Sequence, .baseKind = idx, .isOpen = false};
    enumerateClosedGroups(work, idx, needed, groups,
                          static_cast<u8>(depth + 1u), cb);
    ++work[idx];
    ++work[idx + 1u];
    ++work[idx + 2u];
  }
}

EvalGroup meldToEvalGroup(const Meld &m) {
  EvalGroup g{};
  g.baseKind = m.baseKind;
  g.isOpen = m.isOpen();
  if (m.type == MeldType::Chii) {
    g.kind = GroupKind::Sequence;
  } else if (m.isKan()) {
    g.kind = GroupKind::Kan;
  } else {
    g.kind = GroupKind::Triplet;
  }
  return g;
}

bool tallyClosedAndAllCounts(const u8 *handTileIds, u8 handCount,
                             const Meld *melds, u8 meldCount, u8 winTileId,
                             TileCounts &closedCounts, TileCounts &allCounts,
                             bool &isClosed) {
  bool foundWinTile = false;
  for (u8 i = 0u; i < handCount; ++i) {
    const u8 tid = handTileIds[i];
    if (tid >= kNumTilesTotal) {
      return false;
    }
    if (tid == winTileId) {
      foundWinTile = true;
    }
    ++closedCounts[tileKind(tid)];
  }
  if (!foundWinTile) {
    return false;
  }
  allCounts = closedCounts;
  isClosed = true;
  for (u8 m = 0u; m < meldCount; ++m) {
    if (melds[m].isOpen()) {
      isClosed = false;
    }
    for (u8 t = 0u; t < melds[m].tileCount; ++t) {
      if (melds[m].tiles[t] < kNumTilesTotal) {
        ++allCounts[tileKind(melds[m].tiles[t])];
      }
    }
  }
  return true;
}

void scoreDecompAssignments(const HandDecomp &decomp, u8 winKind,
                            const EvalInput &in, HandScore &best) {
  if (decomp.pairKind == winKind) {
    const HandScore cand = scoreStandardAssignment(decomp, -1, in);
    if (isBetterScore(cand, best)) {
      best = cand;
    }
  }
  for (u8 g = 0u; g < decomp.closedCount; ++g) {
    if (!groupContains(decomp.groups[g], winKind)) {
      continue;
    }
    const HandScore cand =
        scoreStandardAssignment(decomp, static_cast<int>(g), in);
    if (isBetterScore(cand, best)) {
      best = cand;
    }
  }
}

void evaluateStandardDecompositions(const EvalInput &in, const Meld *melds,
                                    HandScore &best) {
  const u8 winKind = tileKind(in.ctx.winTileId);
  const u8 closedNeeded = static_cast<u8>(4u - in.meldCount);
  TileCounts work = in.closedCounts;

  for (u8 pairKind = 0u; pairKind < kNumTileKinds; ++pairKind) {
    if (work[pairKind] < 2u) {
      continue;
    }
    work[pairKind] = static_cast<u8>(work[pairKind] - 2u);
    Array<EvalGroup, 4> groups{};
    for (u8 m = 0u; m < in.meldCount; ++m) {
      groups[static_cast<size_t>(closedNeeded + m)] = meldToEvalGroup(melds[m]);
    }
    enumerateClosedGroups(
        work, 0u, closedNeeded, groups, 0u,
        [&](const Array<EvalGroup, 4> &filled) {
          HandDecomp decomp{};
          decomp.pairKind = pairKind;
          decomp.groups = filled;
          decomp.closedCount = closedNeeded;
          scoreDecompAssignments(decomp, winKind, in, best);
        });
    work[pairKind] = static_cast<u8>(work[pairKind] + 2u);
  }
}

bool decompKeepsAnkanAsTriplet(const Array<EvalGroup, 4> &filled,
                               u8 closedNeeded, u8 pairKind,
                               u8 drawnKind) {
  if (pairKind == drawnKind) {
    return false;
  }
  bool sawAsTriplet = false;
  for (u8 g = 0u; g < closedNeeded; ++g) {
    if (filled[g].kind == GroupKind::Sequence &&
        groupContains(filled[g], drawnKind)) {
      return false;
    }
    if (filled[g].kind == GroupKind::Triplet &&
        filled[g].baseKind == drawnKind) {
      sawAsTriplet = true;
    }
  }
  return sawAsTriplet;
}

bool checkWaitPreservesAnkanDecomp(const TileCounts &closedBeforeDraw,
                                   u8 meldCount, u8 drawnKind, u8 w,
                                   bool kansaiChiitoi) {
  TileCounts hand14 = closedBeforeDraw;
  ++hand14[w];
  if (isCompleteChiitoitsu(hand14, meldCount, kansaiChiitoi) ||
      isCompleteKokushi(hand14, meldCount)) {
    return false;
  }
  const u8 closedNeeded = static_cast<u8>(4u - meldCount);
  bool allValid = true;
  TileCounts work = hand14;
  for (u8 pairKind = 0u; pairKind < kNumTileKinds && allValid; ++pairKind) {
    if (work[pairKind] < 2u) {
      continue;
    }
    work[pairKind] = static_cast<u8>(work[pairKind] - 2u);
    Array<EvalGroup, 4> groups{};
    enumerateClosedGroups(
        work, 0u, closedNeeded, groups, 0u,
        [&](const Array<EvalGroup, 4> &filled) {
          if (allValid && !decompKeepsAnkanAsTriplet(filled, closedNeeded,
                                                     pairKind, drawnKind)) {
            allValid = false;
          }
        });
    work[pairKind] = static_cast<u8>(work[pairKind] + 2u);
  }
  return allValid;
}

} // namespace

HandScore evaluateHand(const u8 *handTileIds, u8 handCount, const Meld *melds,
                       u8 meldCount, const WinContext &ctx,
                       const RuleConfig &rules) {
  HandScore best{};
  if (handTileIds == nullptr || ctx.winTileId == kInvalidTile ||
      meldCount > 4u || static_cast<u8>(handCount + meldCount * 3u) != 14u) {
    return best;
  }

  TileCounts closedCounts{};
  TileCounts allCounts{};
  bool isClosed = true;
  if (!tallyClosedAndAllCounts(handTileIds, handCount, melds, meldCount,
                               ctx.winTileId, closedCounts, allCounts,
                               isClosed)) {
    return best;
  }

  if (isCompleteKokushi(closedCounts, meldCount)) {
    return scoreKokushi(closedCounts, ctx, rules);
  }

  const DoraTotals dora =
      countDora(handTileIds, handCount, melds, meldCount, ctx, rules);

  // chiitoitsu check (compare against standard below in case hand is also
  // ryanpeikou, which scores higher).
  if (isCompleteChiitoitsu(closedCounts, meldCount, rules.kansaiChiitoi)) {
    const HandScore chii = scoreChiitoitsu(allCounts, dora, ctx, rules);
    if (isBetterScore(chii, best)) {
      best = chii;
    }
  }

  if (isCompleteStandard(closedCounts, meldCount)) {
    const EvalInput evalIn{
        .allCounts = allCounts,
        .closedCounts = closedCounts,
        .meldCount = meldCount,
        .isClosed = isClosed,
        .dora = dora,
        .ctx = ctx,
        .rules = rules,
    };
    evaluateStandardDecompositions(evalIn, melds, best);
  }
  return best;
}

bool canAnkanAfterRiichi(const TileCounts &closedBeforeDraw, u8 drawnKind,
                         const Meld *melds, u8 meldCount,
                         bool strictDecomposition, bool kansaiChiitoi) {
  if (drawnKind >= kNumTileKinds || meldCount >= 4u ||
      closedBeforeDraw[drawnKind] != 3u) {
    return false;
  }

  TileCounts ownedBefore = closedBeforeDraw;
  for (u8 m = 0u; m < meldCount; ++m) {
    for (u8 t = 0u; t < melds[m].tileCount; ++t) {
      if (melds[m].tiles[t] < kNumTilesTotal) {
        ++ownedBefore[tileKind(melds[m].tiles[t])];
      }
    }
  }
  const WaitMask waitsBefore =
      computeWaitMask(closedBeforeDraw, meldCount, ownedBefore, kansaiChiitoi);
  if (waitsBefore == 0u) {
    return false;
  }

  TileCounts closedAfter = closedBeforeDraw;
  closedAfter[drawnKind] = 0u;
  TileCounts ownedAfter = ownedBefore;
  ++ownedAfter[drawnKind];
  const WaitMask waitsAfter = computeWaitMask(
      closedAfter, static_cast<u8>(meldCount + 1u), ownedAfter, kansaiChiitoi);
  if (waitsAfter != waitsBefore) {
    return false;
  }
  if (!strictDecomposition) {
    return true;
  }

  // strict traditional / riichi.wiki rule: for every winning tile w in the wait
  // set, no valid decomposition of (closedBeforeDraw + w) may use drawnKind
  // as part of a sequence, pair, chiitoitsu, or kokushi.
  for (u8 w = 0u; w < kNumTileKinds; ++w) {
    if (waitMaskHas(waitsBefore, w) &&
        !checkWaitPreservesAnkanDecomp(closedBeforeDraw, meldCount, drawnKind,
                                       w, kansaiChiitoi)) {
      return false;
    }
  }
  return true;
}

} // namespace riichi
