#include "hand_eval_internal.h"

namespace riichi {
namespace detail {
namespace {

struct StandardStats {
  u8 seqCount = 0u;
  u8 tripOrKanCount = 0u;
  u8 concealedTripletCount = 0u;
  u8 kanCount = 0u;
  u8 dragonTriplets = 0u;
  u8 windTriplets = 0u;
  Array<u8, 4> seqBases{};
};

void addYakuman(HandScore &out, Yaku y, u8 mult) {
  out.yakuBits |= yakuBit(y);
  out.yakumanMult = static_cast<u8>(out.yakumanMult + mult);
}

void addYaku(HandScore &out, Yaku y, u8 han) {
  out.yakuBits |= yakuBit(y);
  out.yakuHan = static_cast<u8>(out.yakuHan + han);
}

bool checkAllGreen(const TileCounts &allCounts, bool requireHatsu) {
  bool sawHatsu = false;
  for (u8 k = 0u; k < kNumTileKinds; ++k) {
    if (allCounts[k] > 0u) {
      if (!isGreenTile(k)) {
        return false;
      }
      if (k == kTileHatsu) {
        sawHatsu = true;
      }
    }
  }
  return !requireHatsu || sawHatsu;
}

bool checkAllHonors(const TileCounts &allCounts) {
  for (u8 k = 0u; k < 27u; ++k) {
    if (allCounts[k] > 0u) {
      return false;
    }
  }
  return true;
}

bool checkAllTerminals(const TileCounts &allCounts) {
  for (u8 k = 0u; k < kNumTileKinds; ++k) {
    if (allCounts[k] > 0u && !isTerminal(k)) {
      return false;
    }
  }
  return true;
}

bool checkAllTerminalsAndHonors(const TileCounts &allCounts) {
  for (u8 k = 0u; k < kNumTileKinds; ++k) {
    if (allCounts[k] > 0u && !isTerminalOrHonor(k)) {
      return false;
    }
  }
  return true;
}

bool checkTanyao(const TileCounts &allCounts) {
  for (u8 k = 0u; k < kNumTileKinds; ++k) {
    if (allCounts[k] > 0u && !isSimple(k)) {
      return false;
    }
  }
  return true;
}

// returns 2 for chinitsu, 1 for honitsu, 0 for neither.
u8 checkFlush(const TileCounts &allCounts) {
  u8 suitMask = 0u;
  bool hasHonor = false;
  for (u8 k = 0u; k < kNumTileKinds; ++k) {
    if (allCounts[k] == 0u) {
      continue;
    }
    if (k >= 27u) {
      hasHonor = true;
    } else {
      suitMask |= static_cast<u8>(1u << (k / 9u));
    }
  }
  if (suitMask == 1u || suitMask == 2u || suitMask == 4u) {
    return hasHonor ? 1u : 2u;
  }
  return 0u;
}

// returns 0 = not chuuren, 1 = chuuren poutou, 2 = junsei chuuren poutou.
u8 checkChuuren(const TileCounts &closedCounts, u8 meldCount,
                u8 winKind) {
  if (meldCount != 0u || winKind >= 27u) {
    return 0u;
  }
  const u8 suitBase = static_cast<u8>((winKind / 9u) * 9u);
  for (u8 k = 0u; k < kNumTileKinds; ++k) {
    if (closedCounts[k] > 0u && (k < suitBase || k >= suitBase + 9u)) {
      return 0u;
    }
  }
  static constexpr Array<u8, 9> kNeed = {3u, 1u, 1u, 1u, 1u,
                                         1u, 1u, 1u, 3u};
  u8 extraCount = 0u;
  u8 extraPos = 0xffu;
  for (u8 i = 0u; i < 9u; ++i) {
    const u8 c = closedCounts[suitBase + i];
    if (c < kNeed[i]) {
      return 0u;
    }
    const u8 diff = static_cast<u8>(c - kNeed[i]);
    if (diff > 0u) {
      extraCount = static_cast<u8>(extraCount + diff);
      extraPos = i;
    }
  }
  if (extraCount != 1u) {
    return 0u;
  }
  const u8 winPos = static_cast<u8>(winKind - suitBase);
  return (winPos == extraPos) ? 2u : 1u;
}

WaitType classifySequenceWait(u8 baseKind, u8 winKind) {
  if (winKind == static_cast<u8>(baseKind + 1u)) {
    return WaitType::Kanchan;
  }
  const u8 num = tileNumber(baseKind);
  if ((num == 1u && winKind == static_cast<u8>(baseKind + 2u)) ||
      (num == 7u && winKind == baseKind)) {
    return WaitType::Penchan;
  }
  return WaitType::Ryanmen;
}

bool isYakuhaiTile(u8 kind, Wind roundWind, Wind seatWind) {
  return isDragon(kind) || kind == windToTileKind(roundWind) ||
         kind == windToTileKind(seatWind);
}

StandardStats gatherStandardStats(const Array<EvalGroup, 4> &groups) {
  StandardStats st{};
  for (u8 i = 0u; i < 4u; ++i) {
    const EvalGroup &g = groups[i];
    if (g.kind == GroupKind::Sequence) {
      st.seqBases[st.seqCount++] = g.baseKind;
      continue;
    }
    ++st.tripOrKanCount;
    if (!g.isOpen) {
      ++st.concealedTripletCount;
    }
    if (g.kind == GroupKind::Kan) {
      ++st.kanCount;
    }
    if (isDragon(g.baseKind)) {
      ++st.dragonTriplets;
    } else if (isWind(g.baseKind)) {
      ++st.windTriplets;
    }
  }
  return st;
}

void evaluateStandardYakuman(HandScore &out, const StandardStats &st,
                             u8 pairKind, WaitType waitType, u8 winKind,
                             const EvalInput &in) {
  const WinContext &ctx = in.ctx;
  const RuleConfig &rules = in.rules;
  if (ctx.tenhou && in.isClosed && ctx.isTsumo && ctx.isDealer) {
    addYakuman(out, Yaku::Tenhou, 1u);
  }
  if (ctx.chiihou && in.isClosed && ctx.isTsumo && !ctx.isDealer) {
    addYakuman(out, Yaku::Chiihou, 1u);
  }
  if (st.concealedTripletCount == 4u) {
    if (waitType == WaitType::Tanki) {
      addYakuman(out, Yaku::SuuankouTanki, rules.doubleYakuman ? 2u : 1u);
    } else {
      addYakuman(out, Yaku::Suuankou, 1u);
    }
  }
  if (st.dragonTriplets == 3u) {
    addYakuman(out, Yaku::Daisangen, 1u);
  }
  if (st.windTriplets == 4u) {
    addYakuman(out, Yaku::Daisuushii, rules.doubleYakuman ? 2u : 1u);
  } else if (st.windTriplets == 3u && isWind(pairKind)) {
    addYakuman(out, Yaku::Shousuushii, 1u);
  }
  if (checkAllHonors(in.allCounts)) {
    addYakuman(out, Yaku::Tsuuiisou, 1u);
  }
  if (checkAllTerminals(in.allCounts)) {
    addYakuman(out, Yaku::Chinroutou, 1u);
  }
  if (checkAllGreen(in.allCounts, rules.ryuuiisouRequireHatsu)) {
    addYakuman(out, Yaku::Ryuuiisou, 1u);
  }
  const u8 chuuren = checkChuuren(in.closedCounts, in.meldCount, winKind);
  if (chuuren == 2u) {
    addYakuman(out, Yaku::JunseiChuurenPoutou, rules.doubleYakuman ? 2u : 1u);
  } else if (chuuren == 1u) {
    addYakuman(out, Yaku::ChuurenPoutou, 1u);
  }
  if (st.kanCount == 4u) {
    addYakuman(out, Yaku::Suukantsu, 1u);
  }
}

void addPeikouYaku(HandScore &out, const StandardStats &st,
                   bool isClosed) {
  if (!isClosed || st.seqCount < 2u) {
    return;
  }
  Array<u8, 4> sortedSeq = st.seqBases;
  sortAscending(sortedSeq.data(), st.seqCount);
  u8 identPairs = 0u;
  for (u8 i = 0u; static_cast<u8>(i + 1u) < st.seqCount;) {
    if (sortedSeq[i] == sortedSeq[i + 1u]) {
      ++identPairs;
      i = static_cast<u8>(i + 2u);
    } else {
      ++i;
    }
  }
  if (identPairs == 2u) {
    addYaku(out, Yaku::Ryanpeikou, 3u);
  } else if (identPairs == 1u) {
    addYaku(out, Yaku::Iipeikou, 1u);
  }
}

void addSequenceYaku(HandScore &out, const StandardStats &st,
                     bool isClosed) {
  addPeikouYaku(out, st, isClosed);
  if (st.seqCount < 3u) {
    return;
  }

  Array<u8, 7> suitMasks{};
  Array<u8, 3> ittsuuMasks{};
  for (u8 i = 0u; i < st.seqCount; ++i) {
    const u8 suit = static_cast<u8>(st.seqBases[i] / 9u);
    const u8 off = static_cast<u8>(st.seqBases[i] % 9u);
    if (off < 7u) {
      suitMasks[off] |= static_cast<u8>(1u << suit);
    }
    if (off == 0u) {
      ittsuuMasks[suit] |= 1u;
    } else if (off == 3u) {
      ittsuuMasks[suit] |= 2u;
    } else if (off == 6u) {
      ittsuuMasks[suit] |= 4u;
    }
  }
  const u8 han = isClosed ? 2u : 1u;
  for (u8 off = 0u; off < 7u; ++off) {
    if (suitMasks[off] == 7u) {
      addYaku(out, Yaku::SanshokuDoujun, han);
      break;
    }
  }
  if (ittsuuMasks[0] == 7u || ittsuuMasks[1] == 7u || ittsuuMasks[2] == 7u) {
    addYaku(out, Yaku::Ikkitsuukan, han);
  }
}

void addTripletAndYakuhaiYaku(HandScore &out, const Array<EvalGroup, 4> &groups,
                              const StandardStats &st, u8 pairKind,
                              const WinContext &ctx) {
  const u8 seatKind = windToTileKind(ctx.seatWind);
  const u8 roundKind = windToTileKind(ctx.roundWind);
  Array<u8, 9> numMasks{};

  for (u8 i = 0u; i < 4u; ++i) {
    if (groups[i].kind == GroupKind::Sequence) {
      continue;
    }
    const u8 k = groups[i].baseKind;
    if (k == seatKind) {
      addYaku(out, Yaku::YakuhaiSeatWind, 1u);
    }
    if (k == roundKind) {
      addYaku(out, Yaku::YakuhaiRoundWind, 1u);
    }
    if (k == kTileHaku) {
      addYaku(out, Yaku::YakuhaiHaku, 1u);
    } else if (k == kTileHatsu) {
      addYaku(out, Yaku::YakuhaiHatsu, 1u);
    } else if (k == kTileChun) {
      addYaku(out, Yaku::YakuhaiChun, 1u);
    } else if (k < 27u) {
      const u8 suit = static_cast<u8>(k / 9u);
      const u8 num = static_cast<u8>(k % 9u);
      numMasks[num] |= static_cast<u8>(1u << suit);
    }
  }

  if (st.tripOrKanCount == 4u) {
    addYaku(out, Yaku::Toitoi, 2u);
  }
  if (st.concealedTripletCount == 3u) {
    addYaku(out, Yaku::Sanankou, 2u);
  }
  if (st.tripOrKanCount >= 3u) {
    for (u8 n = 0u; n < 9u; ++n) {
      if (numMasks[n] == 7u) {
        addYaku(out, Yaku::SanshokuDoukou, 2u);
        break;
      }
    }
  }
  if (st.kanCount == 3u) {
    addYaku(out, Yaku::Sankantsu, 2u);
  }
  if (st.dragonTriplets == 2u && isDragon(pairKind)) {
    addYaku(out, Yaku::Shousangen, 2u);
  }
}

void addTerminalAndFlushYaku(HandScore &out, const Array<EvalGroup, 4> &groups,
                             u8 seqCount, u8 pairKind,
                             const TileCounts &allCounts,
                             bool isClosed) {
  if (checkAllTerminalsAndHonors(allCounts)) {
    addYaku(out, Yaku::Honroutou, 2u);
  } else if (seqCount > 0u) {
    bool allHaveTerm = isTerminal(pairKind);
    bool allHaveTermOrHonor = isTerminalOrHonor(pairKind);
    for (u8 i = 0u; i < 4u; ++i) {
      allHaveTerm = allHaveTerm && groupHasTerminal(groups[i]);
      allHaveTermOrHonor =
          allHaveTermOrHonor && groupHasTerminalOrHonor(groups[i]);
    }
    if (allHaveTerm) {
      addYaku(out, Yaku::Junchan, isClosed ? 3u : 2u);
    } else if (allHaveTermOrHonor) {
      addYaku(out, Yaku::Chanta, isClosed ? 2u : 1u);
    }
  }

  const u8 flush = checkFlush(allCounts);
  if (flush == 2u) {
    addYaku(out, Yaku::Chinitsu, isClosed ? 6u : 5u);
  } else if (flush == 1u) {
    addYaku(out, Yaku::Honitsu, isClosed ? 3u : 2u);
  }
}

void addContextualYaku(HandScore &out, bool isClosed,
                       const WinContext &ctx) {
  if (isClosed) {
    if (ctx.openRiichi) {
      if (ctx.doubleRiichi) {
        addYaku(out, Yaku::DoubleOpenRiichi, 3u);
      } else {
        addYaku(out, Yaku::OpenRiichi, 2u);
      }
    } else if (ctx.doubleRiichi) {
      addYaku(out, Yaku::DoubleRiichi, 2u);
    } else if (ctx.riichi) {
      addYaku(out, Yaku::Riichi, 1u);
    }
    if (ctx.ippatsu && (ctx.riichi || ctx.doubleRiichi)) {
      addYaku(out, Yaku::Ippatsu, 1u);
    }
    if (ctx.isTsumo) {
      addYaku(out, Yaku::MenzenTsumo, 1u);
    }
  }
  if (ctx.rinshan && ctx.isTsumo) {
    addYaku(out, Yaku::RinshanKaihou, 1u);
  }
  if (ctx.chankan && !ctx.isTsumo) {
    addYaku(out, Yaku::Chankan, 1u);
  }
  if (ctx.haitei && ctx.isTsumo && !ctx.rinshan) {
    addYaku(out, Yaku::HaiteiRaoyue, 1u);
  }
  if (ctx.houtei && !ctx.isTsumo) {
    addYaku(out, Yaku::HouteiRaoyui, 1u);
  }
}

u8 buildMeldFuFlags(const EvalGroup &g) {
  u8 flags = 0u;
  if (g.isOpen) {
    flags = static_cast<u8>(flags | FuBreakdown::kMeldOpen);
  }
  if (g.kind == GroupKind::Kan) {
    flags = static_cast<u8>(flags | FuBreakdown::kMeldKan);
  }
  if (isHonor(g.baseKind)) {
    flags = static_cast<u8>(flags | FuBreakdown::kMeldHonor);
  } else if (isTerminal(g.baseKind)) {
    flags = static_cast<u8>(flags | FuBreakdown::kMeldTerminal);
  }
  return flags;
}

u16 accumulateMeldFu(const Array<EvalGroup, 4> &groups,
                     FuBreakdown &outDetail) {
  u16 meldFu = 0u;
  for (u8 i = 0u; i < 4u; ++i) {
    const EvalGroup &g = groups[i];
    if (g.kind == GroupKind::Sequence) {
      continue;
    }
    u16 base = (g.kind == GroupKind::Kan) ? 8u : 2u;
    if (!g.isOpen) {
      base = static_cast<u16>(base * 2u);
    }
    if (isTerminalOrHonor(g.baseKind)) {
      base = static_cast<u16>(base * 2u);
    }
    if (outDetail.meldEntryCount < 4u) {
      outDetail.meldEntries[outDetail.meldEntryCount++] = FuMeldEntry{
          .fu = static_cast<u8>(base),
          .flags = buildMeldFuFlags(g),
      };
    }
    meldFu = static_cast<u16>(meldFu + base);
  }
  return meldFu;
}

u8 computeStandardFu(const Array<EvalGroup, 4> &groups, u8 pairKind,
                     WaitType waitType, bool isClosed, bool isPinfu,
                     const WinContext &ctx, const RuleConfig &rules,
                     FuBreakdown &outDetail) {
  outDetail = FuBreakdown{};
  outDetail.base = 20u;
  if (isPinfu && ctx.isTsumo) {
    outDetail.pinfuTsumo = true;
    return 20u;
  }
  u16 rawFu = 20u;
  if (isClosed && !ctx.isTsumo) {
    outDetail.menzenRon = 10u;
    rawFu = static_cast<u16>(rawFu + 10u);
  }
  if (ctx.isTsumo && !isPinfu) {
    outDetail.tsumo = 2u;
    rawFu = static_cast<u16>(rawFu + 2u);
  }
  const u16 meldFu = accumulateMeldFu(groups, outDetail);
  outDetail.melds = static_cast<u8>(meldFu);
  rawFu = static_cast<u16>(rawFu + meldFu);
  const u8 seatKind = windToTileKind(ctx.seatWind);
  const u8 roundKind = windToTileKind(ctx.roundWind);
  if (pairKind == seatKind && pairKind == roundKind) {
    const u8 pf = rules.doubleWindPair4Fu ? 4u : 2u;
    outDetail.pair = pf;
    rawFu = static_cast<u16>(rawFu + pf);
  } else if (isDragon(pairKind) || pairKind == seatKind ||
             pairKind == roundKind) {
    outDetail.pair = 2u;
    rawFu = static_cast<u16>(rawFu + 2u);
  }
  if (waitType == WaitType::Tanki || waitType == WaitType::Kanchan ||
      waitType == WaitType::Penchan) {
    outDetail.wait = 2u;
    rawFu = static_cast<u16>(rawFu + 2u);
  }
  // open pinfu-shape ron (20 base + 0 = 20 fu) promotes to 30 fu.
  if (!isClosed && !ctx.isTsumo && rawFu == 20u) {
    outDetail.openPinfuPromote = true;
    return 30u;
  }
  return static_cast<u8>(((rawFu + 9u) / 10u) * 10u);
}

} // namespace

bool isBetterScore(const HandScore &cand, const HandScore &best) {
  if (!cand.valid) {
    return false;
  }
  if (!best.valid) {
    return true;
  }
  if (cand.totalHandPoints != best.totalHandPoints) {
    return cand.totalHandPoints > best.totalHandPoints;
  }
  if (cand.yakumanMult != best.yakumanMult) {
    return cand.yakumanMult > best.yakumanMult;
  }
  if (cand.totalHan != best.totalHan) {
    return cand.totalHan > best.totalHan;
  }
  return cand.fu > best.fu;
}

HandScore scoreStandardAssignment(const HandDecomp &decomp, int winGroupIdx,
                                  const EvalInput &in) {
  HandScore out{};
  const WinContext &ctx = in.ctx;
  const RuleConfig &rules = in.rules;
  const u8 winKind = tileKind(ctx.winTileId);
  Array<EvalGroup, 4> groups = decomp.groups;
  WaitType waitType = WaitType::Ryanmen;
  if (winGroupIdx < 0) {
    waitType = WaitType::Tanki;
  } else {
    EvalGroup &wg = groups[static_cast<size_t>(winGroupIdx)];
    if (wg.kind == GroupKind::Sequence) {
      waitType = classifySequenceWait(wg.baseKind, winKind);
    } else {
      waitType = WaitType::Shanpon;
      if (!ctx.isTsumo) {
        wg.isOpen = true;
      }
    }
  }
  out.waitType = waitType;

  const StandardStats st = gatherStandardStats(groups);
  evaluateStandardYakuman(out, st, decomp.pairKind, waitType, winKind, in);
  if (out.yakumanMult == 0u && in.isClosed && ctx.openRiichi &&
      ctx.openRiichiDealIn) {
    addYakuman(out, Yaku::OpenRiichi, 1u);
  }
  if (out.yakumanMult > 0u) {
    out.valid = true;
    computePayments(out, ctx.isDealer, ctx.isTsumo, rules);
    return out;
  }

  addContextualYaku(out, in.isClosed, ctx);
  if (checkTanyao(in.allCounts) && (in.isClosed || rules.kuitan)) {
    addYaku(out, Yaku::Tanyao, 1u);
  }
  const bool isPinfu = in.isClosed && st.seqCount == 4u &&
                       !isYakuhaiTile(decomp.pairKind, ctx.roundWind,
                                      ctx.seatWind) &&
                       waitType == WaitType::Ryanmen;
  if (isPinfu) {
    addYaku(out, Yaku::Pinfu, 1u);
  }
  addSequenceYaku(out, st, in.isClosed);
  addTripletAndYakuhaiYaku(out, groups, st, decomp.pairKind, ctx);
  addTerminalAndFlushYaku(out, groups, st.seqCount, decomp.pairKind,
                          in.allCounts, in.isClosed);

  if (out.yakuHan == 0u) {
    return out;
  }

  out.fu = computeStandardFu(groups, decomp.pairKind, waitType, in.isClosed,
                             isPinfu, ctx, rules, out.fuDetail);
  out.doraHan = in.dora.regular;
  out.akaDoraHan = in.dora.aka;
  out.uraDoraHan = in.dora.ura;
  out.totalHan = static_cast<u8>(out.yakuHan + out.doraHan + out.akaDoraHan +
                                 out.uraDoraHan);
  out.valid = true;
  computePayments(out, ctx.isDealer, ctx.isTsumo, rules);
  return out;
}

HandScore scoreChiitoitsu(const TileCounts &allCounts, const DoraTotals &dora,
                          const WinContext &ctx,
                          const RuleConfig &rules) {
  HandScore out{};
  out.waitType = WaitType::Special;

  if (ctx.tenhou && ctx.isTsumo && ctx.isDealer) {
    addYakuman(out, Yaku::Tenhou, 1u);
  }
  if (ctx.chiihou && ctx.isTsumo && !ctx.isDealer) {
    addYakuman(out, Yaku::Chiihou, 1u);
  }
  if (checkAllHonors(allCounts)) {
    addYakuman(out, Yaku::Tsuuiisou, 1u);
  }
  if (out.yakumanMult == 0u && ctx.openRiichi && ctx.openRiichiDealIn) {
    addYakuman(out, Yaku::OpenRiichi, 1u);
  }
  if (out.yakumanMult > 0u) {
    out.valid = true;
    computePayments(out, ctx.isDealer, ctx.isTsumo, rules);
    return out;
  }

  addYaku(out, Yaku::Chiitoitsu, 2u);
  addContextualYaku(out, true, ctx);
  if (checkTanyao(allCounts)) {
    addYaku(out, Yaku::Tanyao, 1u);
  }
  if (checkAllTerminalsAndHonors(allCounts)) {
    addYaku(out, Yaku::Honroutou, 2u);
  }
  const u8 flush = checkFlush(allCounts);
  if (flush == 2u) {
    addYaku(out, Yaku::Chinitsu, 6u);
  } else if (flush == 1u) {
    addYaku(out, Yaku::Honitsu, 3u);
  }

  out.fu = 25u;
  out.fuDetail = FuBreakdown{.base = 25u};
  out.doraHan = dora.regular;
  out.akaDoraHan = dora.aka;
  out.uraDoraHan = dora.ura;
  out.totalHan = static_cast<u8>(out.yakuHan + out.doraHan + out.akaDoraHan +
                                 out.uraDoraHan);
  out.valid = true;
  computePayments(out, ctx.isDealer, ctx.isTsumo, rules);
  return out;
}

HandScore scoreKokushi(const TileCounts &closedCounts, const WinContext &ctx,
                       const RuleConfig &rules) {
  HandScore out{};
  out.waitType = WaitType::Special;
  const u8 winKind = tileKind(ctx.winTileId);
  const bool is13Wait = (closedCounts[winKind] == 2u);

  if (ctx.tenhou && ctx.isTsumo && ctx.isDealer) {
    addYakuman(out, Yaku::Tenhou, 1u);
  }
  if (ctx.chiihou && ctx.isTsumo && !ctx.isDealer) {
    addYakuman(out, Yaku::Chiihou, 1u);
  }
  if (is13Wait) {
    addYakuman(out, Yaku::Kokushi13Wait, rules.doubleYakuman ? 2u : 1u);
  } else {
    addYakuman(out, Yaku::KokushiMusou, 1u);
  }
  out.valid = true;
  computePayments(out, ctx.isDealer, ctx.isTsumo, rules);
  return out;
}

} // namespace detail

const char *yakuName(Yaku y) {
  switch (y) {
  case Yaku::Riichi: return "Riichi";
  case Yaku::Ippatsu: return "Ippatsu";
  case Yaku::MenzenTsumo: return "Menzen Tsumo";
  case Yaku::Tanyao: return "Tanyao";
  case Yaku::Pinfu: return "Pinfu";
  case Yaku::Iipeikou: return "Iipeikou";
  case Yaku::YakuhaiSeatWind: return "Seat Wind";
  case Yaku::YakuhaiRoundWind: return "Round Wind";
  case Yaku::YakuhaiHaku: return "Haku";
  case Yaku::YakuhaiHatsu: return "Hatsu";
  case Yaku::YakuhaiChun: return "Chun";
  case Yaku::RinshanKaihou: return "Rinshan Kaihou";
  case Yaku::Chankan: return "Chankan";
  case Yaku::HaiteiRaoyue: return "Haitei Raoyue";
  case Yaku::HouteiRaoyui: return "Houtei Raoyui";
  case Yaku::DoubleRiichi: return "Double Riichi";
  case Yaku::Chiitoitsu: return "Chiitoitsu";
  case Yaku::SanshokuDoujun: return "Sanshoku Doujun";
  case Yaku::Ikkitsuukan: return "Ikkitsuukan";
  case Yaku::Chanta: return "Chanta";
  case Yaku::Toitoi: return "Toitoi";
  case Yaku::Sanankou: return "Sanankou";
  case Yaku::SanshokuDoukou: return "Sanshoku Doukou";
  case Yaku::Sankantsu: return "Sankantsu";
  case Yaku::Shousangen: return "Shousangen";
  case Yaku::Honroutou: return "Honroutou";
  case Yaku::Ryanpeikou: return "Ryanpeikou";
  case Yaku::Junchan: return "Junchan";
  case Yaku::Honitsu: return "Honitsu";
  case Yaku::Chinitsu: return "Chinitsu";
  case Yaku::Tenhou: return "Tenhou";
  case Yaku::Chiihou: return "Chiihou";
  case Yaku::KokushiMusou: return "Kokushi Musou";
  case Yaku::Kokushi13Wait: return "Kokushi 13-Wait";
  case Yaku::Suuankou: return "Suuankou";
  case Yaku::SuuankouTanki: return "Suuankou Tanki";
  case Yaku::Daisangen: return "Daisangen";
  case Yaku::Shousuushii: return "Shousuushii";
  case Yaku::Daisuushii: return "Daisuushii";
  case Yaku::Tsuuiisou: return "Tsuuiisou";
  case Yaku::Chinroutou: return "Chinroutou";
  case Yaku::Ryuuiisou: return "Ryuuiisou";
  case Yaku::ChuurenPoutou: return "Chuuren Poutou";
  case Yaku::JunseiChuurenPoutou: return "Junsei Chuuren";
  case Yaku::Suukantsu: return "Suukantsu";
  case Yaku::OpenRiichi: return "Open Riichi";
  case Yaku::DoubleOpenRiichi: return "Dbl Open Riichi";
  case Yaku::Count: break;
  }
  return "Unknown";
}

u8 yakuHanValue(Yaku y, bool isClosed) {
  switch (y) {
  case Yaku::Riichi:
  case Yaku::Ippatsu:
  case Yaku::MenzenTsumo:
  case Yaku::Tanyao:
  case Yaku::Pinfu:
  case Yaku::Iipeikou:
  case Yaku::YakuhaiSeatWind:
  case Yaku::YakuhaiRoundWind:
  case Yaku::YakuhaiHaku:
  case Yaku::YakuhaiHatsu:
  case Yaku::YakuhaiChun:
  case Yaku::RinshanKaihou:
  case Yaku::Chankan:
  case Yaku::HaiteiRaoyue:
  case Yaku::HouteiRaoyui:
    return 1u;
  case Yaku::DoubleRiichi:
  case Yaku::OpenRiichi:
  case Yaku::Chiitoitsu:
  case Yaku::Toitoi:
  case Yaku::Sanankou:
  case Yaku::SanshokuDoukou:
  case Yaku::Sankantsu:
  case Yaku::Shousangen:
  case Yaku::Honroutou:
    return 2u;
  case Yaku::SanshokuDoujun:
  case Yaku::Ikkitsuukan:
  case Yaku::Chanta:
    return isClosed ? 2u : 1u;
  case Yaku::Ryanpeikou:
  case Yaku::DoubleOpenRiichi:
    return 3u;
  case Yaku::Junchan:
  case Yaku::Honitsu:
    return isClosed ? 3u : 2u;
  case Yaku::Chinitsu:
    return isClosed ? 6u : 5u;
  default:
    return 0u;
  }
}

u8 yakumanValue(Yaku y, bool doubleYakuman) {
  switch (y) {
  case Yaku::Tenhou:
  case Yaku::Chiihou:
  case Yaku::KokushiMusou:
  case Yaku::Suuankou:
  case Yaku::Daisangen:
  case Yaku::Shousuushii:
  case Yaku::Tsuuiisou:
  case Yaku::Chinroutou:
  case Yaku::Ryuuiisou:
  case Yaku::ChuurenPoutou:
  case Yaku::Suukantsu:
    return 1u;
  case Yaku::Kokushi13Wait:
  case Yaku::SuuankouTanki:
  case Yaku::Daisuushii:
  case Yaku::JunseiChuurenPoutou:
    return doubleYakuman ? 2u : 1u;
  default:
    return 0u;
  }
}

const char *limitTierName(LimitTier tier, u8 yakumanMult) {
  switch (tier) {
  case LimitTier::None: return "";
  case LimitTier::Mangan: return "Mangan";
  case LimitTier::Haneman: return "Haneman";
  case LimitTier::Baiman: return "Baiman";
  case LimitTier::Sanbaiman: return "Sanbaiman";
  case LimitTier::KazoeYakuman: return "Kazoe Yakuman";
  case LimitTier::Yakuman:
    if (yakumanMult >= 3u) {
      return "Triple Yakuman";
    }
    if (yakumanMult == 2u) {
      return "Double Yakuman";
    }
    return "Yakuman";
  }
  return "";
}

void computePayments(HandScore &score, bool isDealer, bool isTsumo,
                     const RuleConfig &rules) {
  if (score.yakumanMult > 0u) {
    score.tier = LimitTier::Yakuman;
    score.basePoints = 8000 * static_cast<i32>(score.yakumanMult);
  } else if (score.totalHan >= 13u && rules.kazoeYakuman) {
    score.tier = LimitTier::KazoeYakuman;
    score.basePoints = 8000;
  } else if (score.totalHan >= 11u) {
    score.tier = LimitTier::Sanbaiman;
    score.basePoints = 6000;
  } else if (score.totalHan >= 8u) {
    score.tier = LimitTier::Baiman;
    score.basePoints = 4000;
  } else if (score.totalHan >= 6u) {
    score.tier = LimitTier::Haneman;
    score.basePoints = 3000;
  } else if (score.totalHan == 5u) {
    score.tier = LimitTier::Mangan;
    score.basePoints = 2000;
  } else {
    const i32 rawBase =
        static_cast<i32>(score.fu) * (1 << (score.totalHan + 2u));
    const bool isKiriage =
        rules.kiriageMangan &&
        ((score.totalHan == 4u && score.fu == 30u) ||
         (score.totalHan == 3u && score.fu == 60u));
    if (rawBase >= 2000 || isKiriage) {
      score.tier = LimitTier::Mangan;
      score.basePoints = 2000;
    } else {
      score.tier = LimitTier::None;
      score.basePoints = rawBase;
    }
  }

  if (isTsumo) {
    score.ronPayment = 0;
    if (isDealer) {
      score.tsumoDealerPayment = 0;
      score.tsumoNonDealerPayment = ceil100(score.basePoints * 2);
      score.totalHandPoints = score.tsumoNonDealerPayment * 3;
    } else {
      score.tsumoDealerPayment = ceil100(score.basePoints * 2);
      score.tsumoNonDealerPayment = ceil100(score.basePoints);
      score.totalHandPoints =
          score.tsumoDealerPayment + score.tsumoNonDealerPayment * 2;
    }
  } else {
    score.tsumoDealerPayment = 0;
    score.tsumoNonDealerPayment = 0;
    score.ronPayment = ceil100(score.basePoints * (isDealer ? 6 : 4));
    score.totalHandPoints = score.ronPayment;
  }
}

} // namespace riichi
