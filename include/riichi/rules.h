#pragma once
#ifndef CPS2_RIICHI_RULES_H
#define CPS2_RIICHI_RULES_H

#include "riichi/types.h"

namespace riichi {

enum class MatchLength : u8 {
  EastOnly = 0u,
  EastSouth = 1u,
};

enum class MultiRonMode : u8 {
  DoubleOnly = 0u, // triple ron = sanchahou abort
  AllAllowed = 1u,
  HeadBump = 2u,
};

enum class KanDoraMode : u8 {
  DelayedOpen = 0u, // daiminkan/kakan flip after discard
  Immediate = 1u,
};

enum class RulePreset : u8 {
  Tenhou = 0u,
  MahjongSoul = 1u,
  Wrc = 2u,
  Ema = 3u,
};

enum class OpenRiichiMode : u8 {
  Off = 0u,
  BlockDealIn = 1u,   // non-riichi players cannot deal in unless forced
  YakumanDealIn = 2u, // voluntary non-riichi deal-in allowed, pays yakuman
};

enum class UmaMode : u8 {
  None = 0u,
  Uma5_10 = 1u,
  Uma5_15 = 2u,
  Uma10_20 = 3u,
  Uma10_30 = 4u,
  Uma20_30 = 5u,
};

struct RuleConfig {
  MatchLength matchLength = MatchLength::EastSouth;
  bool start30000 = false;
  UmaMode uma = UmaMode::Uma10_20;
  bool oka = true;
  bool akaDora = true;
  bool kuitan = true;
  bool kiriageMangan = false;
  MultiRonMode multiRon = MultiRonMode::DoubleOnly;
  bool doubleWindPair4Fu = true;
  KanDoraMode kanDora = KanDoraMode::DelayedOpen;
  bool doubleYakuman = false;
  bool kazoeYakuman = true;
  bool kokushiChankanAnkan = true;
  bool abortiveDraws = true;
  bool nagashiMangan = true;
  bool pao = true;
  bool tobi = true;
  bool suddenDeathWest = true;
  bool agariyame = true;
  bool strictRiichiAnkan = true;
  bool ryuuiisouRequireHatsu = false;
  bool fastAi = false;
  bool showWaits = true;
  OpenRiichiMode openRiichi = OpenRiichiMode::Off;
  bool kansaiChiitoi = false;

  constexpr bool openRiichiEnabled() const {
    return openRiichi != OpenRiichiMode::Off;
  }
  constexpr i32 startingScore() const {
    return start30000 ? 30000 : 25000;
  }
  static constexpr i32 targetScore() { return 30000; }

  constexpr bool operator==(const RuleConfig &) const = default;
};

RuleConfig makeRulePreset(RulePreset preset);
Array<i32, kNumPlayers>
computeFinalUmaTenths(const Array<i32, kNumPlayers> &scores,
                      const RuleConfig &rules);

u32 packRuleConfig(const RuleConfig &cfg);
RuleConfig unpackRuleConfig(u32 bits);

// 93C46 EEPROM layout: 64 x 16-bit big-endian words.
struct NvramSaveData {
  static constexpr u16 kMagic = 0x524du; // "RM"
  static constexpr u16 kVersion = 1u;
  static constexpr u8 kYakuSlots = 48u;

  RuleConfig rules{};
  u32 gamesPlayed = 0u;
  u32 firstPlaces = 0u;
  u32 handsWon = 0u;
  u32 yakumanCount = 0u;
  i32 bestScore = 25000;
  Array<u16, kYakuSlots> yakuCounts{};
};

void encodeNvram(const NvramSaveData &data, Array<u16, 64> &outWords);
bool decodeNvram(const Array<u16, 64> &words, NvramSaveData &out);

} // namespace riichi

#endif // CPS2_RIICHI_RULES_H
