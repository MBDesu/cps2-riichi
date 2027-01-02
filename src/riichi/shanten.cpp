#include "riichi/shanten.h"

namespace riichi {
namespace {

constexpr Array<u8, 13> kOrphanKinds = {{
    kTile1m, kTile9m, kTile1p,  kTile9p,   kTile1s,   kTile9s,  kTileEast,
    kTileSouth, kTileWest, kTileNorth, kTileHaku, kTileHatsu, kTileChun,
}};

bool canExtractMeldsSuit(Array<u8, 9> &c, u8 idx) {
  while (idx < 9u && c[idx] == 0u) {
    ++idx;
  }
  if (idx >= 9u) {
    return true;
  }
  if (c[idx] >= 3u) {
    c[idx] = static_cast<u8>(c[idx] - 3u);
    if (canExtractMeldsSuit(c, idx)) {
      c[idx] = static_cast<u8>(c[idx] + 3u);
      return true;
    }
    c[idx] = static_cast<u8>(c[idx] + 3u);
  }
  if (idx <= 6u && c[idx] >= 1u && c[idx + 1u] >= 1u && c[idx + 2u] >= 1u) {
    --c[idx];
    --c[idx + 1u];
    --c[idx + 2u];
    const bool ok = canExtractMeldsSuit(c, idx);
    ++c[idx];
    ++c[idx + 1u];
    ++c[idx + 2u];
    return ok;
  }
  return false;
}

bool checkSuitMelds(const TileCounts &c, u8 suit) {
  Array<u8, 9> s{};
  const u8 base = static_cast<u8>(suit * 9u);
  u8 sum = 0u;
  for (u8 i = 0u; i < 9u; ++i) {
    s[i] = c[base + i];
    sum = static_cast<u8>(sum + s[i]);
  }
  if (sum == 0u) {
    return true;
  }
  return canExtractMeldsSuit(s, 0u);
}

// fast mod-3 table for 0..14 (avoids 68000 division in hot loops).
constexpr Array<u8, 16> kMod3 = {{
    0u, 1u, 2u, 0u, 1u, 2u, 0u, 1u, 2u, 0u, 1u, 2u, 0u, 1u, 2u, 0u,
}};

// per-suit exact (melds, taatsu) summary for O(1) cross-suit shanten merge.
// t[p][m] = max taatsu achievable in this suit using p pairs (0 or 1) and
// m melds (0..4), or -1 if impossible.
struct SuitSummary {
  i16 t[2][5];
  u8 maxM[2];

  void clear() {
    maxM[0] = 0u;
    maxM[1] = 0u;
    for (auto &row : t) {
      for (i16 &cell : row) {
        cell = -1;
      }
    }
  }
};

struct SingleSuitSearch {
  Array<u8, 9> s{};
  i16 bestTaatsu = 0;

  void dfsTaatsu(u8 idx, i16 cur, i16 remTiles) {
    bestTaatsu = maxVal(bestTaatsu, cur);
    if (cur + (remTiles >> 1) <= bestTaatsu) {
      return;
    }
    while (idx < 9u && s[idx] == 0u) {
      ++idx;
    }
    if (idx >= 9u) {
      return;
    }

    if (s[idx] >= 2u) {
      s[idx] = static_cast<u8>(s[idx] - 2u);
      dfsTaatsu(idx, static_cast<i16>(cur + 1),
                static_cast<i16>(remTiles - 2));
      s[idx] = static_cast<u8>(s[idx] + 2u);
    }
    if (idx <= 7u && s[idx + 1u] >= 1u) {
      --s[idx];
      --s[idx + 1u];
      dfsTaatsu(idx, static_cast<i16>(cur + 1),
                static_cast<i16>(remTiles - 2));
      ++s[idx];
      ++s[idx + 1u];
    }
    if (idx <= 6u && s[idx + 2u] >= 1u) {
      --s[idx];
      --s[idx + 2u];
      dfsTaatsu(idx, static_cast<i16>(cur + 1),
                static_cast<i16>(remTiles - 2));
      ++s[idx];
      ++s[idx + 2u];
    }
    // skip all remaining copies at idx (after trying pair/adj/gap starting here)
    const i16 nextRem = static_cast<i16>(remTiles - static_cast<i16>(s[idx]));
    dfsTaatsu(static_cast<u8>(idx + 1u), cur, nextRem);
  }

  void dfsMelds(u8 idx, u8 melds, i16 remTiles, i16 (&outT)[5]) {
    while (idx < 9u && s[idx] == 0u) {
      ++idx;
    }
    if (idx >= 9u) {
      if (remTiles < 2) {
        outT[melds] = maxVal(outT[melds], static_cast<i16>(0));
        return;
      }
      bestTaatsu = maxVal(outT[melds], static_cast<i16>(0));
      dfsTaatsu(0u, 0, remTiles);
      outT[melds] = maxVal(outT[melds], bestTaatsu);
      return;
    }

    bool branched = false;
    if (s[idx] >= 3u) {
      branched = true;
      s[idx] = static_cast<u8>(s[idx] - 3u);
      dfsMelds(idx, static_cast<u8>(melds + 1u),
               static_cast<i16>(remTiles - 3), outT);
      s[idx] = static_cast<u8>(s[idx] + 3u);
    }
    if (idx <= 6u && s[idx] >= 1u && s[idx + 1u] >= 1u && s[idx + 2u] >= 1u) {
      branched = true;
      --s[idx];
      --s[idx + 1u];
      --s[idx + 2u];
      dfsMelds(idx, static_cast<u8>(melds + 1u),
               static_cast<i16>(remTiles - 3), outT);
      ++s[idx];
      ++s[idx + 1u];
      ++s[idx + 2u];
    }
    if (branched || s[idx] > 0u) {
      dfsMelds(static_cast<u8>(idx + 1u), melds, remTiles, outT);
    }
  }

  void compute(const TileCounts &in, u8 suit, SuitSummary &out) {
    out.clear();
    const u8 base = static_cast<u8>(suit * 9u);
    i16 total = 0;
    for (u8 i = 0u; i < 9u; ++i) {
      s[i] = in[base + i];
      total = static_cast<i16>(total + static_cast<i16>(s[i]));
    }
    if (total == 0) {
      out.t[0][0] = 0;
      return;
    }
    dfsMelds(0u, 0u, total, out.t[0]);
    for (u8 m = 4u; m > 0u; --m) {
      if (out.t[0][m] >= 0) {
        out.maxM[0] = m;
        break;
      }
    }
    if (total >= 2) {
      for (u8 i = 0u; i < 9u; ++i) {
        if (s[i] >= 2u) {
          s[i] = static_cast<u8>(s[i] - 2u);
          dfsMelds(0u, 0u, static_cast<i16>(total - 2), out.t[1]);
          s[i] = static_cast<u8>(s[i] + 2u);
        }
      }
      for (u8 m = 4u; m > 0u; --m) {
        if (out.t[1][m] >= 0) {
          out.maxM[1] = m;
          break;
        }
      }
    }
  }
};

void computeHonorsSummary(const TileCounts &in, SuitSummary &out) {
  out.clear();
  u8 m0 = 0u;
  i16 t0 = 0;
  for (u8 k = 27u; k < kNumTileKinds; ++k) {
    if (in[k] >= 3u) {
      ++m0;
    } else if (in[k] == 2u) {
      ++t0;
    }
  }
  out.t[0][m0] = t0;
  out.maxM[0] = m0;

  for (u8 p = 27u; p < kNumTileKinds; ++p) {
    if (in[p] < 2u) {
      continue;
    }
    u8 m1 = 0u;
    i16 t1 = 0;
    for (u8 k = 27u; k < kNumTileKinds; ++k) {
      const u8 cnt = (k == p) ? static_cast<u8>(in[k] - 2u) : in[k];
      if (cnt >= 3u) {
        ++m1;
      } else if (cnt == 2u) {
        ++t1;
      }
    }
    if (t1 > out.t[1][m1]) {
      out.t[1][m1] = t1;
      out.maxM[1] = maxVal(out.maxM[1], m1);
    }
  }
}

void mergePairRow(const SuitSummary &a, const SuitSummary &b, u8 pa, u8 pb,
                  SuitSummary &c) {
  const u8 pc = static_cast<u8>(pa + pb);
  const u8 maxMa = a.maxM[pa];
  const u8 maxMb = b.maxM[pb];
  for (u8 ma = 0u; ma <= maxMa; ++ma) {
    const i16 ta = a.t[pa][ma];
    if (ta < 0) {
      continue;
    }
    const u8 limMb = minVal(maxMb, static_cast<u8>(4u - ma));
    for (u8 mb = 0u; mb <= limMb; ++mb) {
      const i16 tb = b.t[pb][mb];
      if (tb < 0) {
        continue;
      }
      const i16 tc = static_cast<i16>(ta + tb);
      const u8 mc = static_cast<u8>(ma + mb);
      if (tc > c.t[pc][mc]) {
        c.t[pc][mc] = tc;
        c.maxM[pc] = maxVal(c.maxM[pc], mc);
      }
    }
  }
}

SuitSummary mergeSummaries(const SuitSummary &a, const SuitSummary &b) {
  SuitSummary c{};
  c.clear();
  mergePairRow(a, b, 0u, 0u, c);
  mergePairRow(a, b, 0u, 1u, c);
  mergePairRow(a, b, 1u, 0u, c);
  return c;
}

int shantenFromSummary(const SuitSummary &all, int maxGroups) {
  int best = 2 * maxGroups;
  for (u8 p = 0u; p < 2u; ++p) {
    for (u8 m = 0u; m <= static_cast<u8>(maxGroups); ++m) {
      const i16 tRaw = all.t[p][m];
      if (tRaw < 0) {
        continue;
      }
      int t = static_cast<int>(tRaw);
      const int mInt = static_cast<int>(m);
      if (mInt + t > maxGroups) {
        t = maxGroups - mInt;
      }
      const int val = 2 * maxGroups - 2 * mInt - t - static_cast<int>(p);
      best = minVal(best, val);
    }
  }
  return best;
}

bool countGroupsAndValidateMax4(const TileCounts &closed, u8 meldCount,
                                Array<u8, 4> &grpSum) {
  u8 total = static_cast<u8>(meldCount * 3u);
  for (u8 suit = 0u; suit < 3u; ++suit) {
    const u8 base = static_cast<u8>(suit * 9u);
    u8 sum = 0u;
    for (u8 i = 0u; i < 9u; ++i) {
      const u8 v = closed[base + i];
      if (v > 4u) {
        return false;
      }
      sum = static_cast<u8>(sum + v);
    }
    grpSum[suit] = sum;
    total = static_cast<u8>(total + sum);
  }
  u8 honorSum = 0u;
  for (u8 k = 27u; k < kNumTileKinds; ++k) {
    const u8 v = closed[k];
    if (v > 4u) {
      return false;
    }
    honorSum = static_cast<u8>(honorSum + v);
  }
  grpSum[3] = honorSum;
  total = static_cast<u8>(total + honorSum);
  return total == 14u;
}

u8 findSinglePairGroup(const Array<u8, 4> &grpSum) {
  u8 pairGrp = 0xffu;
  for (u8 g = 0u; g < 4u; ++g) {
    const u8 r = kMod3[grpSum[g]];
    if (r == 1u) {
      return 0xffu;
    }
    if (r == 2u) {
      if (pairGrp != 0xffu) {
        return 0xffu;
      }
      pairGrp = g;
    }
  }
  return pairGrp;
}

bool checkHonorsWithPair(const TileCounts &closed) {
  u8 pairFound = 0u;
  for (u8 k = 27u; k < kNumTileKinds; ++k) {
    if (closed[k] == 2u) {
      ++pairFound;
    } else if (closed[k] != 0u && closed[k] != 3u) {
      return false;
    }
  }
  return pairFound == 1u;
}

bool checkSuitWithPair(const TileCounts &closed, u8 pairGrp) {
  const u8 base = static_cast<u8>(pairGrp * 9u);
  Array<u8, 9> s{};
  for (u8 i = 0u; i < 9u; ++i) {
    s[i] = closed[base + i];
  }
  for (u8 i = 0u; i < 9u; ++i) {
    if (s[i] >= 2u) {
      s[i] = static_cast<u8>(s[i] - 2u);
      const bool ok = canExtractMeldsSuit(s, 0u);
      s[i] = static_cast<u8>(s[i] + 2u);
      if (ok) {
        return true;
      }
    }
  }
  return false;
}

bool isNearAnyTile(const TileCounts &c, u8 k) {
  if (c[k] > 0u) {
    return true;
  }
  if (k >= 27u) {
    return false;
  }
  const u8 pos = tileSuitOffset(k);
  if (pos >= 1u && c[k - 1u] > 0u) {
    return true;
  }
  if (pos >= 2u && c[k - 2u] > 0u) {
    return true;
  }
  if (pos <= 7u && c[k + 1u] > 0u) {
    return true;
  }
  if (pos <= 6u && c[k + 2u] > 0u) {
    return true;
  }
  return false;
}

bool isAdjacentToAnyTile(const TileCounts &c, u8 k) {
  if (c[k] > 0u) {
    return true;
  }
  if (k >= 27u) {
    return false;
  }
  const u8 pos = tileSuitOffset(k);
  if (pos >= 1u && c[k - 1u] > 0u) {
    return true;
  }
  if (pos <= 7u && c[k + 1u] > 0u) {
    return true;
  }
  return false;
}

} // namespace

bool isCompleteStandard(const TileCounts &closed, u8 meldCount) {
  if (meldCount > 4u) {
    return false;
  }
  Array<u8, 4> grpSum{};
  if (!countGroupsAndValidateMax4(closed, meldCount, grpSum)) {
    return false;
  }
  const u8 pairGrp = findSinglePairGroup(grpSum);
  if (pairGrp == 0xffu) {
    return false;
  }

  if (pairGrp != 3u) {
    for (u8 k = 27u; k < kNumTileKinds; ++k) {
      if (closed[k] != 0u && closed[k] != 3u) {
        return false;
      }
    }
  }
  for (u8 suit = 0u; suit < 3u; ++suit) {
    if (suit != pairGrp && grpSum[suit] > 0u && !checkSuitMelds(closed, suit)) {
      return false;
    }
  }
  if (pairGrp == 3u) {
    return checkHonorsWithPair(closed);
  }
  return checkSuitWithPair(closed, pairGrp);
}

bool isCompleteChiitoitsu(const TileCounts &closed, u8 meldCount,
                          bool kansaiChiitoi) {
  if (meldCount != 0u) {
    return false;
  }
  u8 pairs = 0u;
  for (u8 k = 0u; k < kNumTileKinds; ++k) {
    if (closed[k] == 2u) {
      ++pairs;
    } else if (kansaiChiitoi && closed[k] == 4u) {
      pairs = static_cast<u8>(pairs + 2u);
    } else if (closed[k] != 0u) {
      return false;
    }
  }
  return pairs == 7u;
}

bool isCompleteKokushi(const TileCounts &closed, u8 meldCount) {
  if (meldCount != 0u) {
    return false;
  }
  u8 total = 0u;
  u8 pairCount = 0u;
  for (u8 k = 0u; k < kNumTileKinds; ++k) {
    total = static_cast<u8>(total + closed[k]);
    if (!isTerminalOrHonor(k)) {
      if (closed[k] != 0u) {
        return false;
      }
    } else {
      if (closed[k] == 0u || closed[k] > 2u) {
        return false;
      }
      if (closed[k] == 2u) {
        ++pairCount;
      }
    }
  }
  return total == 14u && pairCount == 1u;
}

bool isCompleteHand(const TileCounts &closed, u8 meldCount,
                    bool kansaiChiitoi) {
  return isCompleteStandard(closed, meldCount) ||
         isCompleteChiitoitsu(closed, meldCount, kansaiChiitoi) ||
         isCompleteKokushi(closed, meldCount);
}

int shantenStandard(const TileCounts &closed, u8 meldCount) {
  const int maxGroups = 4 - static_cast<int>(meldCount);
  if (maxGroups <= 0) {
    for (u8 k = 0u; k < kNumTileKinds; ++k) {
      if (closed[k] >= 2u) {
        return -1;
      }
    }
    return 0;
  }

  SingleSuitSearch solver;
  SuitSummary s0{};
  SuitSummary s1{};
  SuitSummary s2{};
  SuitSummary sh{};
  solver.compute(closed, 0u, s0);
  solver.compute(closed, 1u, s1);
  solver.compute(closed, 2u, s2);
  computeHonorsSummary(closed, sh);

  const SuitSummary c01 = mergeSummaries(s0, s1);
  const SuitSummary c23 = mergeSummaries(s2, sh);
  const SuitSummary all = mergeSummaries(c01, c23);
  return shantenFromSummary(all, maxGroups);
}

int shantenChiitoitsu(const TileCounts &closed, u8 meldCount,
                      bool kansaiChiitoi) {
  if (meldCount != 0u) {
    return 99;
  }
  int pairs = 0;
  int kinds = 0;
  for (u8 k = 0u; k < kNumTileKinds; ++k) {
    if (kansaiChiitoi) {
      pairs += static_cast<int>(closed[k] >> 1u);
    } else if (closed[k] >= 2u) {
      ++pairs;
    }
    if (closed[k] >= 1u) {
      ++kinds;
    }
  }
  if (kansaiChiitoi) {
    return 6 - minVal(pairs, 7);
  }
  const int deficit = (kinds < 7) ? (7 - kinds) : 0;
  return 6 - pairs + deficit;
}

int shantenKokushi(const TileCounts &closed, u8 meldCount) {
  if (meldCount != 0u) {
    return 99;
  }
  int uniqueOrphans = 0;
  bool hasPair = false;
  for (const u8 k : kOrphanKinds) {
    if (closed[k] >= 1u) {
      ++uniqueOrphans;
      if (closed[k] >= 2u) {
        hasPair = true;
      }
    }
  }
  return 13 - uniqueOrphans - (hasPair ? 1 : 0);
}

namespace {

WaitMask computeSpecialWaits(const TileCounts &closed,
                             const TileCounts &ownedCounts,
                             bool kansaiChiitoi) {
  WaitMask mask = 0u;
  TileCounts probe = closed;
  if (shantenKokushi(closed, 0u) == 0) {
    for (const u8 k : kOrphanKinds) {
      if (ownedCounts[k] < 4u && probe[k] < 4u) {
        ++probe[k];
        if (isCompleteKokushi(probe, 0u)) {
          mask |= (WaitMask{1u} << k);
        }
        --probe[k];
      }
    }
  }
  if (shantenChiitoitsu(closed, 0u, kansaiChiitoi) == 0) {
    for (u8 k = 0u; k < kNumTileKinds; ++k) {
      const bool pairCandidate =
          (probe[k] == 1u) || (kansaiChiitoi && probe[k] == 3u);
      if (pairCandidate && ownedCounts[k] < 4u) {
        ++probe[k];
        if (isCompleteChiitoitsu(probe, 0u, kansaiChiitoi)) {
          mask |= (WaitMask{1u} << k);
        }
        --probe[k];
      }
    }
  }
  return mask;
}

struct UkeireContext {
  bool checkStd = false;
  bool checkChii = false;
  bool checkKok = false;
  int maxGroups = 4;
  SingleSuitSearch solver{};
  SuitSummary otherSuits[4]{};
};

void buildUkeireContext(const TileCounts &closed, u8 meldCount, int cur,
                        int shStd, int shChii, int shKok,
                        UkeireContext &ctx) {
  ctx.checkStd = (shStd <= cur + 1);
  ctx.checkChii = (meldCount == 0u && shChii <= cur + 1);
  ctx.checkKok = (meldCount == 0u && shKok <= cur + 1);
  ctx.maxGroups = 4 - static_cast<int>(meldCount);
  if (!ctx.checkStd || ctx.maxGroups <= 0) {
    return;
  }
  SuitSummary baseSuit[4]{};
  ctx.solver.compute(closed, 0u, baseSuit[0]);
  ctx.solver.compute(closed, 1u, baseSuit[1]);
  ctx.solver.compute(closed, 2u, baseSuit[2]);
  computeHonorsSummary(closed, baseSuit[3]);
  const SuitSummary m01 = mergeSummaries(baseSuit[0], baseSuit[1]);
  const SuitSummary m23 = mergeSummaries(baseSuit[2], baseSuit[3]);
  ctx.otherSuits[0] = mergeSummaries(baseSuit[1], m23);
  ctx.otherSuits[1] = mergeSummaries(baseSuit[0], m23);
  ctx.otherSuits[2] = mergeSummaries(m01, baseSuit[3]);
  ctx.otherSuits[3] = mergeSummaries(m01, baseSuit[2]);
}

int evalNextShantenAfterDraw(UkeireContext &ctx, const TileCounts &probe,
                             const TileCounts &probeOwned, u8 meldCount, u8 k,
                             bool nearTile, bool kansaiChiitoi) {
  int nextSh = 99;
  if (nearTile) {
    if (ctx.maxGroups <= 0) {
      nextSh = (probe[k] >= 2u) ? -1 : 0;
    } else {
      const u8 sIdx = static_cast<u8>(tileSuit(k));
      SuitSummary updated{};
      if (sIdx < 3u) {
        ctx.solver.compute(probe, sIdx, updated);
      } else {
        computeHonorsSummary(probe, updated);
      }
      nextSh = shantenFromSummary(mergeSummaries(updated, ctx.otherSuits[sIdx]),
                                  ctx.maxGroups);
    }
  }
  if (ctx.checkChii) {
    nextSh = minVal(nextSh, shantenChiitoitsu(probe, 0u, kansaiChiitoi));
  }
  if (ctx.checkKok) {
    nextSh = minVal(nextSh, shantenKokushi(probe, 0u));
  }
  if (nextSh == 0 &&
      computeWaitMask(probe, meldCount, probeOwned, kansaiChiitoi) == 0u) {
    nextSh = 1;
  }
  return nextSh;
}

u8 countVisibleMaskTiles(WaitMask mask,
                         const TileCounts &visibleCounts) {
  u8 totalTiles = 0u;
  for (u8 k = 0u; k < kNumTileKinds; ++k) {
    if (waitMaskHas(mask, k) && visibleCounts[k] < 4u) {
      totalTiles = static_cast<u8>(totalTiles + (4u - visibleCounts[k]));
    }
  }
  return totalTiles;
}

} // namespace

WaitMask computeWaitMask(const TileCounts &closed, u8 meldCount,
                         const TileCounts &ownedCounts, bool kansaiChiitoi) {
  WaitMask mask =
      (meldCount == 0u)
          ? computeSpecialWaits(closed, ownedCounts, kansaiChiitoi)
          : 0u;
  TileCounts probe = closed;

  // standard hand waits: only tiles adjacent to (distance <= 1) or equal to
  // an existing closed tile can possibly complete a standard hand.
  for (u8 k = 0u; k < kNumTileKinds; ++k) {
    if (waitMaskHas(mask, k) || ownedCounts[k] >= 4u || probe[k] >= 4u) {
      continue;
    }
    if (!isAdjacentToAnyTile(closed, k)) {
      continue;
    }
    ++probe[k];
    if (isCompleteStandard(probe, meldCount)) {
      mask |= (WaitMask{1u} << k);
    }
    --probe[k];
  }
  return mask;
}

WaitMask computeWaitMask(const TileCounts &closed, u8 meldCount) {
  return computeWaitMask(closed, meldCount, closed, false);
}

int computeShanten(const TileCounts &closed, u8 meldCount,
                   const TileCounts &ownedCounts, bool kansaiChiitoi) {
  int best = shantenStandard(closed, meldCount);
  if (meldCount == 0u) {
    best = minVal(best, shantenChiitoitsu(closed, meldCount, kansaiChiitoi));
    best = minVal(best, shantenKokushi(closed, meldCount));
  }
  if (best == 0 &&
      computeWaitMask(closed, meldCount, ownedCounts, kansaiChiitoi) == 0u) {
    // verify at least one wait tile is not already 4-of-4 in the player's own
    // hand/melds (holding all 4 copies yourself is not tenpai).
    best = 1;
  }
  return best;
}

int computeShanten(const TileCounts &closed, u8 meldCount) {
  return computeShanten(closed, meldCount, closed, false);
}

u8 computeUkeire(const TileCounts &closed, u8 meldCount,
                 const TileCounts &ownedCounts,
                 const TileCounts &visibleCounts,
                 WaitMask *outAcceptMask, bool kansaiChiitoi) {
  const int shStd = shantenStandard(closed, meldCount);
  const int shChii =
      (meldCount == 0u) ? shantenChiitoitsu(closed, 0u, kansaiChiitoi) : 99;
  const int shKok = (meldCount == 0u) ? shantenKokushi(closed, 0u) : 99;
  int cur = minVal(shStd, minVal(shChii, shKok));
  if (cur == 0 &&
      computeWaitMask(closed, meldCount, ownedCounts, kansaiChiitoi) == 0u) {
    cur = 1;
  }

  if (cur <= 0) {
    const WaitMask accept =
        computeWaitMask(closed, meldCount, ownedCounts, kansaiChiitoi);
    if (outAcceptMask != nullptr) {
      *outAcceptMask = accept;
    }
    return countVisibleMaskTiles(accept, visibleCounts);
  }

  UkeireContext ctx{};
  buildUkeireContext(closed, meldCount, cur, shStd, shChii, shKok, ctx);

  WaitMask accept = 0u;
  u8 totalTiles = 0u;
  TileCounts probe = closed;
  TileCounts probeOwned = ownedCounts;
  for (u8 k = 0u; k < kNumTileKinds; ++k) {
    if (probeOwned[k] >= 4u || probe[k] >= 4u || visibleCounts[k] >= 4u) {
      continue;
    }
    const bool nearTile = ctx.checkStd && isNearAnyTile(closed, k);
    const bool mayHelp =
        nearTile ||
        (ctx.checkChii && closed[k] <= (kansaiChiitoi ? 3u : 1u)) ||
        (ctx.checkKok && isTerminalOrHonor(k));
    if (!mayHelp) {
      continue;
    }
    ++probe[k];
    ++probeOwned[k];
    const int nextSh = evalNextShantenAfterDraw(
        ctx, probe, probeOwned, meldCount, k, nearTile, kansaiChiitoi);
    if (nextSh < cur) {
      accept |= (WaitMask{1u} << k);
      totalTiles = static_cast<u8>(totalTiles + (4u - visibleCounts[k]));
    }
    --probe[k];
    --probeOwned[k];
  }
  if (outAcceptMask != nullptr) {
    *outAcceptMask = accept;
  }
  return totalTiles;
}

} // namespace riichi
