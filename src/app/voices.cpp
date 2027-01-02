#include "voices.h"
#include "app_state.h"

#ifdef VO_E_ACT_CHII_ID
#define RIICHI_HAS_VOICES 1
#else
#define RIICHI_HAS_VOICES 0
#endif

namespace app {

#if RIICHI_HAS_VOICES
static_assert(VO_S_ACT_CHII_ID - VO_E_ACT_CHII_ID == kVoiceCueCount);
static_assert(VO_W_ACT_CHII_ID - VO_S_ACT_CHII_ID == kVoiceCueCount);
static_assert(VO_N_ACT_CHII_ID - VO_W_ACT_CHII_ID == kVoiceCueCount);
#endif

namespace {

#if RIICHI_HAS_VOICES
constexpr u8 kVoiceHoldFrames[kNumPlayers][kVoiceCueCount] = {
    // seat 0 (East): Miki Nikaidou
    {
        28u, 42u, 52u, 63u, 62u, 102u, 138u, 44u, 50u, 45u, 30u, 44u,
        37u, 57u, 48u, 45u, 47u, 46u, 27u, 29u, 36u, 27u, 44u, 45u,
        51u, 48u, 31u, 32u, 28u, 43u, 79u, 48u, 40u, 40u, 63u, 81u,
        57u, 63u, 58u, 68u, 48u, 49u, 50u, 64u, 44u, 47u, 61u, 100u,
        59u, 87u, 57u, 71u, 72u, 60u, 60u, 61u, 75u, 93u, 59u, 29u,
        40u, 45u, 44u, 39u, 45u, 47u, 48u, 45u, 44u, 61u, 56u, 72u,
        45u, 42u, 44u, 57u, 61u, 42u, 57u, 61u, 62u, 59u, 66u, 66u,
        75u, 88u, 88u, 94u, 96u,
    },
    // seat 1 (South): Iwao Washizu
    {
        49u, 33u, 47u, 74u, 99u, 171u, 171u, 55u, 69u, 53u, 37u, 61u,
        51u, 81u, 66u, 65u, 67u, 68u, 34u, 33u, 44u, 34u, 62u, 58u,
        63u, 60u, 37u, 40u, 39u, 60u, 121u, 71u, 53u, 60u, 87u, 117u,
        74u, 85u, 82u, 84u, 69u, 69u, 67u, 80u, 55u, 55u, 74u, 122u,
        75u, 99u, 66u, 78u, 75u, 67u, 72u, 77u, 89u, 117u, 73u, 37u,
        55u, 54u, 53u, 53u, 66u, 58u, 67u, 66u, 58u, 89u, 90u, 87u,
        57u, 52u, 52u, 78u, 87u, 67u, 76u, 116u, 133u, 119u, 132u, 58u,
        59u, 82u, 171u, 113u, 103u,
    },
    // seat 2 (West): Mirai
    {
        34u, 27u, 30u, 41u, 63u, 33u, 35u, 43u, 51u, 52u, 32u, 47u,
        42u, 64u, 50u, 46u, 48u, 49u, 28u, 32u, 41u, 32u, 49u, 46u,
        53u, 51u, 33u, 33u, 31u, 49u, 84u, 54u, 41u, 45u, 66u, 92u,
        58u, 58u, 65u, 65u, 54u, 50u, 53u, 71u, 50u, 52u, 67u, 108u,
        71u, 114u, 59u, 76u, 65u, 63u, 66u, 67u, 88u, 103u, 66u, 41u,
        45u, 51u, 55u, 53u, 54u, 50u, 51u, 54u, 61u, 72u, 67u, 69u,
        46u, 45u, 46u, 61u, 68u, 47u, 70u, 77u, 70u, 68u, 77u, 171u,
        167u, 68u, 66u, 74u, 75u,
    },
    // seat 3 (North): Shigeru Akagi
    {
        30u, 24u, 28u, 39u, 59u, 24u, 29u, 44u, 42u, 50u, 28u, 41u,
        36u, 56u, 39u, 42u, 43u, 45u, 24u, 27u, 36u, 25u, 38u, 37u,
        43u, 43u, 35u, 38u, 28u, 44u, 80u, 47u, 37u, 39u, 65u, 82u,
        61u, 58u, 55u, 59u, 46u, 48u, 49u, 58u, 44u, 43u, 61u, 110u,
        58u, 83u, 48u, 62u, 60u, 56u, 58u, 56u, 74u, 91u, 64u, 29u,
        35u, 40u, 42u, 36u, 45u, 44u, 49u, 48u, 50u, 69u, 59u, 77u,
        38u, 41u, 38u, 54u, 56u, 41u, 56u, 133u, 145u, 137u, 165u, 35u,
        35u, 66u, 66u, 60u, 65u,
    },
};

constexpr const char *kCharacterNames[kNumPlayers] = {
    "East: Miki Nikaidou",
    "South: Iwao Washizu",
    "West: Mirai",
    "North: Shigeru Akagi",
};
#endif

constexpr const char *kCueLabels[kVoiceCueCount] = {
    "Act: Chii",           "Act: Pon",           "Act: Kan",
    "Act: Riichi",         "Act: Double Riichi", "Act: Ron",
    "Act: Tsumo",          "Yaku: Riichi",       "Yaku: Double Riichi",
    "Yaku: Ippatsu",       "Yaku: Menzen Tsumo", "Yaku: Tanyao",
    "Yaku: Pinfu",         "Yaku: Iipeikou",     "Yaku: Rinshan",
    "Yaku: Chankan",       "Yaku: Haitei",       "Yaku: Houtei",
    "Yaku: East Wind",     "Yaku: South Wind",   "Yaku: West Wind",
    "Yaku: North Wind",    "Yaku: Double East",  "Yaku: Double South",
    "Yaku: Double West",   "Yaku: Double North", "Yaku: Haku",
    "Yaku: Hatsu",         "Yaku: Chun",         "Yaku: Chiitoitsu",
    "Yaku: Sanshoku",      "Yaku: Ikkitsuukan",  "Yaku: Chanta",
    "Yaku: Toitoi",        "Yaku: Sanankou",     "Yaku: Sanshoku Doukou",
    "Yaku: Sankantsu",     "Yaku: Shousangen",   "Yaku: Honroutou",
    "Yaku: Ryanpeikou",    "Yaku: Junchan",      "Yaku: Honitsu",
    "Yaku: Chinitsu",      "Yaku: Nagashi Mgn",  "Ykm: Tenhou",
    "Ykm: Chiihou",        "Ykm: Kokushi",       "Ykm: Kokushi 13-Wait",
    "Ykm: Suuankou",       "Ykm: Suuankou Tanki","Ykm: Daisangen",
    "Ykm: Shousuushii",    "Ykm: Daisuushii",    "Ykm: Tsuuiisou",
    "Ykm: Chinroutou",     "Ykm: Ryuuiisou",     "Ykm: Chuuren",
    "Ykm: Junsei Chuuren", "Ykm: Suukantsu",     "Dora 1",
    "Dora 2",              "Dora 3",             "Dora 4",
    "Dora 5",              "Dora 6",             "Dora 7",
    "Dora 8",              "Dora 9",             "Dora 10",
    "Dora 11",             "Dora 12",            "Lots of Dora",
    "End: Mangan",         "End: Haneman",       "End: Baiman",
    "End: Sanbaiman",      "End: Kazoe Yakuman", "End: Yakuman",
    "End: 2x Yakuman",     "End: 3x Yakuman",    "End: 4x Yakuman",
    "End: 5x Yakuman",     "End: 6x Yakuman",    "End: Tenpai",
    "End: Noten",          "Draw: Four Kans",    "Draw: Four Riichi",
    "Draw: Four Winds",    "Draw: 9 Terminals",
};

constexpr VoiceCue windVoiceCue(Wind w, bool isDouble) {
  switch (w) {
  case Wind::East:
    return isDouble ? VoiceCue::YakuEastRepeat : VoiceCue::YakuEast;
  case Wind::South:
    return isDouble ? VoiceCue::YakuSouthRepeat : VoiceCue::YakuSouth;
  case Wind::West:
    return isDouble ? VoiceCue::YakuWestRepeat : VoiceCue::YakuWest;
  case Wind::North:
    return isDouble ? VoiceCue::YakuNorthRepeat : VoiceCue::YakuNorth;
  }
  return VoiceCue::YakuEast;
}

constexpr VoiceCue yakumanMultCue(u8 mult) {
  switch (mult) {
  case 1u: return VoiceCue::LimYakuman;
  case 2u: return VoiceCue::LimDoubleYakuman;
  case 3u: return VoiceCue::LimTripleYakuman;
  case 4u: return VoiceCue::LimQuadYakuman;
  case 5u: return VoiceCue::LimQuintYakuman;
  default: return VoiceCue::LimSextYakuman;
  }
}

bool limitTierVoiceCue(const HandScore &sc, VoiceCue &outCue) {
  switch (sc.tier) {
  case LimitTier::Mangan: outCue = VoiceCue::LimMangan; return true;
  case LimitTier::Haneman: outCue = VoiceCue::LimHaneman; return true;
  case LimitTier::Baiman: outCue = VoiceCue::LimBaiman; return true;
  case LimitTier::Sanbaiman: outCue = VoiceCue::LimSanbaiman; return true;
  case LimitTier::KazoeYakuman: outCue = VoiceCue::LimKazoeYakuman; return true;
  case LimitTier::Yakuman:
    outCue = yakumanMultCue(sc.yakumanMult > 0u ? sc.yakumanMult : 1u);
    return true;
  case LimitTier::None:
  default: return false;
  }
}

#if RIICHI_HAS_VOICES
u8 doraRowCountForIndex(const HandScore &sc, u8 doraIdx) {
  u8 idx = 0u;
  if (sc.doraHan > 0u) {
    if (idx == doraIdx) {
      return sc.doraHan;
    }
    ++idx;
  }
  if (sc.akaDoraHan > 0u) {
    if (idx == doraIdx) {
      return sc.akaDoraHan;
    }
    ++idx;
  }
  if (sc.uraDoraHan > 0u && idx == doraIdx) {
    return sc.uraDoraHan;
  }
  return 0u;
}
#endif

} // namespace

const char *voiceSeatCharacterName(u8 seat) {
#if RIICHI_HAS_VOICES
  return kCharacterNames[seat & 3u];
#else
  (void)seat;
  return "VOICES DISABLED";
#endif
}

const char *voiceCueLabel(u8 cueIdx) {
  return (cueIdx < kVoiceCueCount) ? kCueLabels[cueIdx] : "";
}

u16 voiceSfxId(u8 seat, VoiceCue cue) {
#if RIICHI_HAS_VOICES
  u16 base = VO_E_ACT_CHII_ID;
  switch (seat & 3u) {
  case 1u: base = VO_S_ACT_CHII_ID; break;
  case 2u: base = VO_W_ACT_CHII_ID; break;
  case 3u: base = VO_N_ACT_CHII_ID; break;
  default: break;
  }
  return static_cast<u16>(base + static_cast<u16>(cue));
#else
  (void)seat;
  (void)cue;
  return 0u;
#endif
}

u8 voiceHoldFrames(u8 seat, VoiceCue cue) {
#if RIICHI_HAS_VOICES
  const u8 idx = static_cast<u8>(cue);
  if (idx >= kVoiceCueCount) {
    return kResultYakuStepFrames;
  }
  const u8 hold = kVoiceHoldFrames[seat & 3u][idx];
  if (cue == VoiceCue::ActRon || cue == VoiceCue::ActTsumo) {
    constexpr u8 kMinWinIntroFrames = 56u;
    return (hold < kMinWinIntroFrames) ? kMinWinIntroFrames : hold;
  }
  return hold;
#else
  (void)seat;
  return (cue == VoiceCue::ActRon || cue == VoiceCue::ActTsumo)
             ? kResultInitialDelay
             : kResultYakuStepFrames;
#endif
}

void playSeatVoice(u8 seat, VoiceCue cue) {
#if RIICHI_HAS_VOICES
  playSfx(voiceSfxId(seat, cue));
#else
  (void)seat;
  (void)cue;
#endif
}

VoiceCue doraCountToVoiceCue(u8 count) {
  if (count <= 1u) {
    return VoiceCue::Dora1;
  }
  if (count <= 12u) {
    return static_cast<VoiceCue>(static_cast<u8>(VoiceCue::Dora1) + count - 1u);
  }
  return VoiceCue::DoraLots;
}

VoiceCue yakuToVoiceCue(Yaku y, Wind seatWind, Wind roundWind,
                        YakuBitset yakuBits) {
  const bool doubleWind = (seatWind == roundWind) &&
                          riichi::hasYaku(yakuBits, Yaku::YakuhaiSeatWind) &&
                          riichi::hasYaku(yakuBits, Yaku::YakuhaiRoundWind);
  switch (y) {
  case Yaku::Riichi: return VoiceCue::YakuRiichi;
  case Yaku::Ippatsu: return VoiceCue::YakuIppatsu;
  case Yaku::MenzenTsumo: return VoiceCue::YakuTsumo;
  case Yaku::Tanyao: return VoiceCue::YakuTanyao;
  case Yaku::Pinfu: return VoiceCue::YakuPinfu;
  case Yaku::Iipeikou: return VoiceCue::YakuIipeikou;
  case Yaku::YakuhaiSeatWind: return windVoiceCue(seatWind, doubleWind);
  case Yaku::YakuhaiRoundWind: return windVoiceCue(roundWind, false);
  case Yaku::YakuhaiHaku: return VoiceCue::YakuHaku;
  case Yaku::YakuhaiHatsu: return VoiceCue::YakuHatsu;
  case Yaku::YakuhaiChun: return VoiceCue::YakuChun;
  case Yaku::RinshanKaihou: return VoiceCue::YakuRinshan;
  case Yaku::Chankan: return VoiceCue::YakuChankan;
  case Yaku::HaiteiRaoyue: return VoiceCue::YakuHaitei;
  case Yaku::HouteiRaoyui: return VoiceCue::YakuHoutei;
  case Yaku::DoubleRiichi: return VoiceCue::YakuDoubleRiichi;
  case Yaku::Chiitoitsu: return VoiceCue::YakuChiitoitsu;
  case Yaku::SanshokuDoujun: return VoiceCue::YakuSanshokuDoujun;
  case Yaku::Ikkitsuukan: return VoiceCue::YakuIkkitsuukan;
  case Yaku::Chanta: return VoiceCue::YakuChanta;
  case Yaku::Toitoi: return VoiceCue::YakuToitoi;
  case Yaku::Sanankou: return VoiceCue::YakuSanankou;
  case Yaku::SanshokuDoukou: return VoiceCue::YakuSanshokuDoukou;
  case Yaku::Sankantsu: return VoiceCue::YakuSankantsu;
  case Yaku::Shousangen: return VoiceCue::YakuShousangen;
  case Yaku::Honroutou: return VoiceCue::YakuHonroutou;
  case Yaku::Ryanpeikou: return VoiceCue::YakuRyanpeikou;
  case Yaku::Junchan: return VoiceCue::YakuJunchan;
  case Yaku::Honitsu: return VoiceCue::YakuHonitsu;
  case Yaku::Chinitsu: return VoiceCue::YakuChinitsu;
  case Yaku::Tenhou: return VoiceCue::YakuTenhou;
  case Yaku::Chiihou: return VoiceCue::YakuChiihou;
  case Yaku::KokushiMusou: return VoiceCue::YakuKokushi;
  case Yaku::Kokushi13Wait: return VoiceCue::YakuKokushi13;
  case Yaku::Suuankou: return VoiceCue::YakuSuuankou;
  case Yaku::SuuankouTanki: return VoiceCue::YakuSuuankouTanki;
  case Yaku::Daisangen: return VoiceCue::YakuDaisangen;
  case Yaku::Shousuushii: return VoiceCue::YakuShousuushii;
  case Yaku::Daisuushii: return VoiceCue::YakuDaisuushii;
  case Yaku::Tsuuiisou: return VoiceCue::YakuTsuuiisou;
  case Yaku::Chinroutou: return VoiceCue::YakuChinroutou;
  case Yaku::Ryuuiisou: return VoiceCue::YakuRyuuiisou;
  case Yaku::ChuurenPoutou: return VoiceCue::YakuChuuren;
  case Yaku::JunseiChuurenPoutou: return VoiceCue::YakuJunseiChuuren;
  case Yaku::Suukantsu: return VoiceCue::YakuSuukantsu;
  case Yaku::OpenRiichi: return VoiceCue::YakuRiichi;
  case Yaku::DoubleOpenRiichi: return VoiceCue::YakuDoubleRiichi;
  case Yaku::Count:
  default: return VoiceCue::YakuRiichi;
  }
}

RevealAudioCue revealCueForWinnerRow(const WinnerEntry &w, u8 rowIdx,
                                     Wind seatWind, Wind roundWind) {
#if RIICHI_HAS_VOICES
  u8 idx = 0u;
  for (u8 y = 0u; y < static_cast<u8>(Yaku::Count) && idx < 8u; ++y) {
    const Yaku yk = static_cast<Yaku>(y);
    if (!riichi::hasYaku(w.score.yakuBits, yk)) {
      continue;
    }
    if (idx == rowIdx) {
      const VoiceCue vc =
          yakuToVoiceCue(yk, seatWind, roundWind, w.score.yakuBits);
      return {voiceSfxId(w.seat, vc), voiceHoldFrames(w.seat, vc), true};
    }
    ++idx;
  }
  if (w.score.yakumanMult == 0u && rowIdx >= idx) {
    const u8 doraCount = doraRowCountForIndex(w.score, static_cast<u8>(rowIdx - idx));
    if (doraCount > 0u) {
      const VoiceCue vc = doraCountToVoiceCue(doraCount);
      return {voiceSfxId(w.seat, vc), voiceHoldFrames(w.seat, vc), true};
    }
  }
#else
  (void)w;
  (void)rowIdx;
  (void)seatWind;
  (void)roundWind;
#endif
  return {SFX_CLACK_ID, kResultYakuStepFrames, false};
}

void playScoreRevealAudio(u8 winnerSeat, const HandScore &sc) {
  if (sc.yakumanMult > 0u || sc.tier == LimitTier::Yakuman ||
      sc.tier == LimitTier::KazoeYakuman) {
    playSfx(SFX_YAKUMAN_ID);
  } else if (sc.tier == LimitTier::Baiman || sc.tier == LimitTier::Sanbaiman) {
    playSfx(SFX_BAIMAN_ID);
  } else if (sc.tier == LimitTier::Mangan || sc.tier == LimitTier::Haneman) {
    playSfx(SFX_MANGAN_ID);
  } else {
    playSfx(SFX_WIN_ID);
  }

  VoiceCue limCue = VoiceCue::LimMangan;
  if (limitTierVoiceCue(sc, limCue)) {
    playSeatVoice(winnerSeat, limCue);
  }
}

void playDrawResultAudio(const HandResult &res, u8 localSeat) {
  playSfx(SFX_DRAW_ID);
  switch (res.outcome) {
  case HandOutcome::NagashiMangan:
    for (u8 s = 0u; s < kNumPlayers; ++s) {
      if (res.nagashiWinners[s]) {
        playSeatVoice(s, VoiceCue::YakuNagashiMangan);
        return;
      }
    }
    return;
  case HandOutcome::AbortiveSuukaikan:
    playSeatVoice(localSeat, VoiceCue::AbortFourKan);
    return;
  case HandOutcome::AbortiveSuuchaRiichi:
    playSeatVoice(localSeat, VoiceCue::AbortFourRiichi);
    return;
  case HandOutcome::AbortiveSuufon:
    playSeatVoice(localSeat, VoiceCue::AbortFourWind);
    return;
  case HandOutcome::AbortiveKyuushuu:
    playSeatVoice(localSeat, VoiceCue::AbortNineTerminals);
    return;
  case HandOutcome::ExhaustiveDraw: {
    bool anyTenpai = false;
    for (u8 s = 0u; s < kNumPlayers; ++s) {
      anyTenpai = anyTenpai || res.tenpaiAtDraw[s];
    }
    if (anyTenpai) {
      playSfx(SFX_SHOWTILE_ID);
    }
    playSeatVoice(localSeat, res.tenpaiAtDraw[localSeat] ? VoiceCue::DrawTenpai
                                                         : VoiceCue::DrawNoten);
    return;
  }
  default: return;
  }
}

} // namespace app
