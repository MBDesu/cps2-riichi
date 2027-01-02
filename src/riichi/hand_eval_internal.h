#pragma once
#ifndef CPS2_RIICHI_HAND_EVAL_INTERNAL_H
#define CPS2_RIICHI_HAND_EVAL_INTERNAL_H

#include "riichi/hand_eval.h"

namespace riichi::detail {

enum class GroupKind : u8 {
  Sequence = 0u,
  Triplet = 1u,
  Kan = 2u,
};

struct EvalGroup {
  GroupKind kind = GroupKind::Sequence;
  u8 baseKind = 0u;
  bool isOpen = false; // for standard scoring, ron-completed triplet becomes open
};

struct HandDecomp {
  u8 pairKind = 0u;
  Array<EvalGroup, 4> groups{};
  u8 closedCount = 0u; // number of closed groups in groups[0..closedCount-1]
};

struct DoraTotals {
  u8 regular = 0u;
  u8 aka = 0u;
  u8 ura = 0u;
};

constexpr bool groupContains(const EvalGroup &g, u8 k) {
  if (g.kind == GroupKind::Sequence) {
    return k >= g.baseKind && k <= static_cast<u8>(g.baseKind + 2u);
  }
  return k == g.baseKind;
}

constexpr bool groupHasTerminal(const EvalGroup &g) {
  if (g.kind == GroupKind::Sequence) {
    const u8 n = tileNumber(g.baseKind);
    return n == 1u || n == 7u;
  }
  return isTerminal(g.baseKind);
}

constexpr bool groupHasTerminalOrHonor(const EvalGroup &g) {
  if (g.kind == GroupKind::Sequence) {
    return groupHasTerminal(g);
  }
  return isTerminalOrHonor(g.baseKind);
}

struct EvalInput {
  const TileCounts &allCounts;
  const TileCounts &closedCounts;
  u8 meldCount = 0u;
  bool isClosed = true;
  DoraTotals dora{};
  const WinContext &ctx;
  const RuleConfig &rules;
};

bool isBetterScore(const HandScore &cand, const HandScore &best);

HandScore scoreStandardAssignment(const HandDecomp &decomp, int winGroupIdx,
                                  const EvalInput &in);

HandScore scoreChiitoitsu(const TileCounts &allCounts, const DoraTotals &dora,
                          const WinContext &ctx,
                          const RuleConfig &rules);

HandScore scoreKokushi(const TileCounts &closedCounts, const WinContext &ctx,
                       const RuleConfig &rules);

} // namespace riichi::detail

#endif // CPS2_RIICHI_HAND_EVAL_INTERNAL_H
