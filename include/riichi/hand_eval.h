#pragma once
#ifndef CPS2_RIICHI_HAND_EVAL_H
#define CPS2_RIICHI_HAND_EVAL_H

#include "riichi/rules.h"
#include "riichi/types.h"

namespace riichi {

enum class Yaku : u8 {
  Riichi = 0u,
  Ippatsu,
  MenzenTsumo,
  Tanyao,
  Pinfu,
  Iipeikou,
  YakuhaiSeatWind,
  YakuhaiRoundWind,
  YakuhaiHaku,
  YakuhaiHatsu,
  YakuhaiChun,
  RinshanKaihou,
  Chankan,
  HaiteiRaoyue,
  HouteiRaoyui,
  DoubleRiichi,
  OpenRiichi,
  Chiitoitsu,
  SanshokuDoujun,
  Ikkitsuukan,
  Chanta,
  Toitoi,
  Sanankou,
  SanshokuDoukou,
  Sankantsu,
  Shousangen,
  Honroutou,
  DoubleOpenRiichi,
  Ryanpeikou,
  Junchan,
  Honitsu,
  Chinitsu,
  Tenhou,
  Chiihou,
  KokushiMusou,
  Kokushi13Wait,
  Suuankou,
  SuuankouTanki,
  Daisangen,
  Shousuushii,
  Daisuushii,
  Tsuuiisou,
  Chinroutou,
  Ryuuiisou,
  ChuurenPoutou,
  JunseiChuurenPoutou,
  Suukantsu,
  Count
};

using YakuBitset = uint64_t;

constexpr YakuBitset yakuBit(Yaku y) {
  return YakuBitset{1u} << static_cast<u8>(y);
}
constexpr bool hasYaku(YakuBitset bits, Yaku y) {
  return (bits & yakuBit(y)) != 0u;
}

const char *yakuName(Yaku y);
u8 yakuHanValue(Yaku y, bool isClosed);
u8 yakumanValue(Yaku y, bool doubleYakuman);

enum class WaitType : u8 {
  Ryanmen = 0u,
  Shanpon = 1u,
  Kanchan = 2u,
  Penchan = 3u,
  Tanki = 4u,
  Special = 5u, // chiitoitsu / kokushi
};

enum class LimitTier : u8 {
  None = 0u,
  Mangan = 1u,
  Haneman = 2u,
  Baiman = 3u,
  Sanbaiman = 4u,
  KazoeYakuman = 5u,
  Yakuman = 6u,
};

const char *limitTierName(LimitTier tier, u8 yakumanMult = 1u);

struct WinContext {
  Wind roundWind = Wind::East;
  Wind seatWind = Wind::East;
  u8 winTileId = kInvalidTile;
  bool isTsumo = false;
  bool isDealer = false;
  bool riichi = false;
  bool doubleRiichi = false;
  bool openRiichi = false;
  bool openRiichiDealIn = false; // non-riichi player voluntarily dealt into open riichi
  bool ippatsu = false;
  bool rinshan = false;
  bool chankan = false;
  bool haitei = false;
  bool houtei = false;
  bool tenhou = false;
  bool chiihou = false;
  Array<u8, 5> doraIndicators{};
  u8 doraCount = 0u;
  Array<u8, 5> uraDoraIndicators{};
  u8 uraDoraCount = 0u;
  u16 honba = 0u;
};

struct FuMeldEntry {
  u8 fu = 0u;
  u8 flags = 0u;
};

struct FuBreakdown {
  static constexpr u8 kMeldOpen = 1u << 0u;
  static constexpr u8 kMeldKan = 1u << 1u;
  static constexpr u8 kMeldTerminal = 1u << 2u;
  static constexpr u8 kMeldHonor = 1u << 3u;

  u8 base = 0u;
  u8 menzenRon = 0u;
  u8 tsumo = 0u;
  u8 melds = 0u;
  u8 pair = 0u;
  u8 wait = 0u;
  u8 meldEntryCount = 0u;
  Array<FuMeldEntry, 4> meldEntries{};
  bool pinfuTsumo = false;
  bool openPinfuPromote = false;
};

struct HandScore {
  bool valid = false;
  YakuBitset yakuBits = 0u;
  u8 yakuHan = 0u;
  u8 doraHan = 0u;
  u8 akaDoraHan = 0u;
  u8 uraDoraHan = 0u;
  u8 totalHan = 0u;
  u8 fu = 0u;
  FuBreakdown fuDetail{};
  u8 yakumanMult = 0u;
  LimitTier tier = LimitTier::None;
  WaitType waitType = WaitType::Ryanmen;
  i32 basePoints = 0;
  // base payments before honba/riichi sticks
  i32 ronPayment = 0;
  i32 tsumoDealerPayment = 0;
  i32 tsumoNonDealerPayment = 0;
  i32 totalHandPoints = 0;
};

HandScore evaluateHand(const u8 *handTileIds, u8 handCount, const Meld *melds,
                       u8 meldCount, const WinContext &ctx,
                       const RuleConfig &rules);

bool canAnkanAfterRiichi(const TileCounts &closedBeforeDraw, u8 drawnKind,
                         const Meld *melds, u8 meldCount,
                         bool strictDecomposition,
                         bool kansaiChiitoi = false);

constexpr i32 ceil100(i32 pts) {
  return ((pts + 99) / 100) * 100;
}

void computePayments(HandScore &score, bool isDealer, bool isTsumo,
                     const RuleConfig &rules);

} // namespace riichi

#endif // CPS2_RIICHI_HAND_EVAL_H
