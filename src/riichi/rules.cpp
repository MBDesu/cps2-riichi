#include "riichi/rules.h"

namespace riichi {
namespace {

u16 computeNvramChecksum(const Array<u16, 64> &words) {
  u32 acc = 0x5a3cu;
  for (u8 i = 0u; i < 63u; ++i) {
    acc = (acc * 33u) ^ words[i];
  }
  return static_cast<u16>((acc ^ (acc >> 16u)) & 0xffffu);
}

void writeU32(Array<u16, 64> &w, u8 idx, u32 v) {
  w[idx] = static_cast<u16>((v >> 16u) & 0xffffu);
  w[idx + 1u] = static_cast<u16>(v & 0xffffu);
}

u32 readU32(const Array<u16, 64> &w, u8 idx) {
  return (static_cast<u32>(w[idx]) << 16u) | static_cast<u32>(w[idx + 1u]);
}

} // namespace

RuleConfig makeRulePreset(RulePreset preset) {
  RuleConfig cfg{};
  switch (preset) {
  case RulePreset::Tenhou:
    cfg.matchLength = MatchLength::EastSouth;
    cfg.start30000 = false;
    cfg.uma = UmaMode::Uma10_20;
    cfg.oka = true;
    cfg.akaDora = true;
    cfg.kuitan = true;
    cfg.kiriageMangan = false;
    cfg.multiRon = MultiRonMode::DoubleOnly;
    cfg.doubleWindPair4Fu = true;
    cfg.kanDora = KanDoraMode::DelayedOpen;
    cfg.doubleYakuman = false;
    cfg.kazoeYakuman = true;
    cfg.kokushiChankanAnkan = false;
    cfg.abortiveDraws = true;
    cfg.nagashiMangan = true;
    cfg.pao = true;
    cfg.tobi = true;
    cfg.suddenDeathWest = true;
    cfg.agariyame = true;
    cfg.strictRiichiAnkan = false;
    cfg.ryuuiisouRequireHatsu = false;
    break;
  case RulePreset::MahjongSoul:
    cfg = makeRulePreset(RulePreset::Tenhou);
    cfg.uma = UmaMode::Uma5_15;
    cfg.oka = true;
    cfg.kiriageMangan = false;
    cfg.multiRon = MultiRonMode::AllAllowed;
    cfg.doubleYakuman = true;
    cfg.kokushiChankanAnkan = true;
    break;
  case RulePreset::Wrc:
    cfg.matchLength = MatchLength::EastSouth;
    cfg.start30000 = true;
    cfg.uma = UmaMode::Uma5_15;
    cfg.oka = false;
    cfg.akaDora = false;
    cfg.kuitan = true;
    cfg.kiriageMangan = true;
    cfg.multiRon = MultiRonMode::AllAllowed;
    cfg.doubleWindPair4Fu = false;
    cfg.kanDora = KanDoraMode::Immediate;
    cfg.doubleYakuman = false;
    cfg.kazoeYakuman = false;
    cfg.kokushiChankanAnkan = false;
    cfg.abortiveDraws = false;
    cfg.nagashiMangan = false;
    cfg.pao = true;
    cfg.tobi = false;
    cfg.suddenDeathWest = false;
    cfg.agariyame = false;
    cfg.strictRiichiAnkan = true;
    cfg.ryuuiisouRequireHatsu = false;
    break;
  case RulePreset::Ema:
    cfg = makeRulePreset(RulePreset::Wrc);
    cfg.kiriageMangan = false;
    cfg.kokushiChankanAnkan = true;
    cfg.pao = false;
    break;
  }
  return cfg;
}

Array<i32, kNumPlayers>
computeFinalUmaTenths(const Array<i32, kNumPlayers> &scores,
                      const RuleConfig &rules) {
  static constexpr Array<Array<i32, kNumPlayers>, 6> kUmaTables = {{
      {0, 0, 0, 0},
      {100, 50, -50, -100},
      {150, 50, -50, -150},
      {200, 100, -100, -200},
      {300, 100, -100, -300},
      {300, 200, -200, -300},
  }};
  const u8 umaIdx =
      (static_cast<u8>(rules.uma) <= static_cast<u8>(UmaMode::Uma20_30))
          ? static_cast<u8>(rules.uma)
          : 0u;
  Array<i32, kNumPlayers> slotBonus = kUmaTables[umaIdx];
  const bool applyOka = (rules.oka && !rules.start30000);
  const i32 returnScore = applyOka ? 30000 : rules.startingScore();
  if (applyOka) {
    slotBonus[0] += 200;
  }

  Array<u8, kNumPlayers> order = {0u, 1u, 2u, 3u};
  for (u8 i = 1u; i < kNumPlayers; ++i) {
    const u8 key = order[i];
    u8 j = i;
    while (j > 0u && scores[key] > scores[order[j - 1u]]) {
      order[j] = order[j - 1u];
      --j;
    }
    order[j] = key;
  }

  Array<i32, kNumPlayers> out{};
  for (u8 i = 0u; i < kNumPlayers;) {
    u8 end = static_cast<u8>(i + 1u);
    while (end < kNumPlayers && scores[order[end]] == scores[order[i]]) {
      ++end;
    }
    i32 bonusSum = 0;
    for (u8 k = i; k < end; ++k) {
      bonusSum += slotBonus[k];
    }
    const i32 cnt = static_cast<i32>(end - i);
    const i32 baseShare = bonusSum / cnt;
    i32 rem = bonusSum - baseShare * cnt;
    for (u8 k = i; k < end; ++k) {
      i32 share = baseShare;
      if (rem > 0) {
        ++share;
        --rem;
      } else if (rem < 0) {
        --share;
        ++rem;
      }
      const u8 seat = order[k];
      out[seat] = ((scores[seat] - returnScore) / 100) + share;
    }
    i = end;
  }
  return out;
}

u32 packRuleConfig(const RuleConfig &cfg) {
  u32 bits = 0u;
  const auto setBit = [&](u8 shift, bool v) {
    if (v) {
      bits |= (u32{1u} << shift);
    }
  };
  setBit(0u, cfg.matchLength == MatchLength::EastSouth);
  setBit(1u, cfg.start30000);
  setBit(2u, cfg.akaDora);
  setBit(3u, cfg.kuitan);
  setBit(4u, cfg.kiriageMangan);
  bits |= (static_cast<u32>(cfg.multiRon) & 3u) << 5u;
  setBit(7u, cfg.doubleWindPair4Fu);
  setBit(8u, cfg.kanDora == KanDoraMode::Immediate);
  setBit(9u, cfg.doubleYakuman);
  setBit(10u, cfg.kazoeYakuman);
  setBit(11u, cfg.kokushiChankanAnkan);
  setBit(12u, cfg.abortiveDraws);
  setBit(13u, cfg.nagashiMangan);
  setBit(14u, cfg.pao);
  setBit(15u, cfg.tobi);
  setBit(16u, cfg.suddenDeathWest);
  setBit(17u, cfg.agariyame);
  setBit(18u, cfg.strictRiichiAnkan);
  setBit(19u, cfg.ryuuiisouRequireHatsu);
  setBit(20u, cfg.fastAi);
  setBit(21u, !cfg.showWaits); // 0 = show waits on by default (backwards compatible)
  const u8 orBits = static_cast<u8>(cfg.openRiichi);
  setBit(22u, (orBits & 1u) != 0u);
  setBit(23u, cfg.kansaiChiitoi);
  bits |= (static_cast<u32>(cfg.uma) & 7u) << 24u;
  setBit(27u, cfg.oka);
  setBit(28u, (orBits & 2u) != 0u);
  return bits;
}

RuleConfig unpackRuleConfig(u32 bits) {
  const auto getBit = [&](u8 shift) { return ((bits >> shift) & 1u) != 0u; };
  RuleConfig cfg{};
  cfg.matchLength =
      getBit(0u) ? MatchLength::EastSouth : MatchLength::EastOnly;
  cfg.start30000 = getBit(1u);
  cfg.akaDora = getBit(2u);
  cfg.kuitan = getBit(3u);
  cfg.kiriageMangan = getBit(4u);
  const u8 mr = static_cast<u8>((bits >> 5u) & 3u);
  cfg.multiRon = (mr <= static_cast<u8>(MultiRonMode::HeadBump))
                     ? static_cast<MultiRonMode>(mr)
                     : MultiRonMode::DoubleOnly;
  cfg.doubleWindPair4Fu = getBit(7u);
  cfg.kanDora =
      getBit(8u) ? KanDoraMode::Immediate : KanDoraMode::DelayedOpen;
  cfg.doubleYakuman = getBit(9u);
  cfg.kazoeYakuman = getBit(10u);
  cfg.kokushiChankanAnkan = getBit(11u);
  cfg.abortiveDraws = getBit(12u);
  cfg.nagashiMangan = getBit(13u);
  cfg.pao = getBit(14u);
  cfg.tobi = getBit(15u);
  cfg.suddenDeathWest = getBit(16u);
  cfg.agariyame = getBit(17u);
  cfg.strictRiichiAnkan = getBit(18u);
  cfg.ryuuiisouRequireHatsu = getBit(19u);
  cfg.fastAi = getBit(20u);
  cfg.showWaits = !getBit(21u);
  const u8 orMode =
      static_cast<u8>((getBit(22u) ? 1u : 0u) | (getBit(28u) ? 2u : 0u));
  cfg.openRiichi = (orMode <= static_cast<u8>(OpenRiichiMode::YakumanDealIn))
                       ? static_cast<OpenRiichiMode>(orMode)
                       : OpenRiichiMode::Off;
  cfg.kansaiChiitoi = getBit(23u);
  const u8 umaRaw = static_cast<u8>((bits >> 24u) & 7u);
  cfg.uma = (umaRaw <= static_cast<u8>(UmaMode::Uma20_30))
                ? static_cast<UmaMode>(umaRaw)
                : UmaMode::None;
  cfg.oka = getBit(27u);
  return cfg;
}

void encodeNvram(const NvramSaveData &data,
                 Array<u16, 64> &outWords) {
  outWords.fill(0u);
  outWords[0] = NvramSaveData::kMagic;
  outWords[1] = NvramSaveData::kVersion;
  writeU32(outWords, 2u, packRuleConfig(data.rules));
  writeU32(outWords, 4u, data.gamesPlayed);
  writeU32(outWords, 6u, data.firstPlaces);
  writeU32(outWords, 8u, data.handsWon);
  writeU32(outWords, 10u, data.yakumanCount);
  writeU32(outWords, 12u, static_cast<u32>(data.bestScore));
  for (u8 i = 0u; i < NvramSaveData::kYakuSlots; ++i) {
    outWords[14u + i] = data.yakuCounts[i];
  }
  outWords[63] = computeNvramChecksum(outWords);
}

bool decodeNvram(const Array<u16, 64> &words, NvramSaveData &out) {
  if (words[0] != NvramSaveData::kMagic ||
      words[1] != NvramSaveData::kVersion ||
      words[63] != computeNvramChecksum(words)) {
    out = NvramSaveData{};
    return false;
  }
  out.rules = unpackRuleConfig(readU32(words, 2u));
  out.gamesPlayed = readU32(words, 4u);
  out.firstPlaces = readU32(words, 6u);
  out.handsWon = readU32(words, 8u);
  out.yakumanCount = readU32(words, 10u);
  out.bestScore = static_cast<i32>(readU32(words, 12u));
  for (u8 i = 0u; i < NvramSaveData::kYakuSlots; ++i) {
    out.yakuCounts[i] = words[14u + i];
  }
  return true;
}

} // namespace riichi
