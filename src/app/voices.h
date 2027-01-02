#pragma once
#ifndef CPS2_RIICHI_VOICES_H
#define CPS2_RIICHI_VOICES_H

#include "riichi/game_state.h"
#include "riichi/hand_eval.h"
#include "riichi/types.h"

namespace app {

using riichi::HandResult;
using riichi::HandScore;
using riichi::u16;
using riichi::u8;
using riichi::Wind;
using riichi::WinnerEntry;
using riichi::Yaku;
using riichi::YakuBitset;

inline constexpr u8 kVoiceCueCount = 89u;

// seat 0 (East) = Miki Nikaidou, seat 1 (South) = Iwao Washizu,
// seat 2 (West) = Mirai, seat 3 (North) = Shigeru Akagi
enum class VoiceCue : u8 {
  ActChii = 0u,
  ActPon,
  ActKan,
  ActRiichi,
  ActDoubleRiichi,
  ActRon,
  ActTsumo,
  YakuRiichi,
  YakuDoubleRiichi,
  YakuIppatsu,
  YakuTsumo,
  YakuTanyao,
  YakuPinfu,
  YakuIipeikou,
  YakuRinshan,
  YakuChankan,
  YakuHaitei,
  YakuHoutei,
  YakuEast,
  YakuSouth,
  YakuWest,
  YakuNorth,
  YakuEastRepeat,
  YakuSouthRepeat,
  YakuWestRepeat,
  YakuNorthRepeat,
  YakuHaku,
  YakuHatsu,
  YakuChun,
  YakuChiitoitsu,
  YakuSanshokuDoujun,
  YakuIkkitsuukan,
  YakuChanta,
  YakuToitoi,
  YakuSanankou,
  YakuSanshokuDoukou,
  YakuSankantsu,
  YakuShousangen,
  YakuHonroutou,
  YakuRyanpeikou,
  YakuJunchan,
  YakuHonitsu,
  YakuChinitsu,
  YakuNagashiMangan,
  YakuTenhou,
  YakuChiihou,
  YakuKokushi,
  YakuKokushi13,
  YakuSuuankou,
  YakuSuuankouTanki,
  YakuDaisangen,
  YakuShousuushii,
  YakuDaisuushii,
  YakuTsuuiisou,
  YakuChinroutou,
  YakuRyuuiisou,
  YakuChuuren,
  YakuJunseiChuuren,
  YakuSuukantsu,
  Dora1,
  Dora2,
  Dora3,
  Dora4,
  Dora5,
  Dora6,
  Dora7,
  Dora8,
  Dora9,
  Dora10,
  Dora11,
  Dora12,
  DoraLots,
  LimMangan,
  LimHaneman,
  LimBaiman,
  LimSanbaiman,
  LimKazoeYakuman,
  LimYakuman,
  LimDoubleYakuman,
  LimTripleYakuman,
  LimQuadYakuman,
  LimQuintYakuman,
  LimSextYakuman,
  DrawTenpai,
  DrawNoten,
  AbortFourKan,
  AbortFourRiichi,
  AbortFourWind,
  AbortNineTerminals,
  Count
};

static_assert(static_cast<u8>(VoiceCue::Count) == kVoiceCueCount);

struct RevealAudioCue {
  u16 sfxId = 0u;
  u8 holdFrames = 22u;
  bool hasVoice = false;
};

const char *voiceSeatCharacterName(u8 seat);
const char *voiceCueLabel(u8 cueIdx);

u16 voiceSfxId(u8 seat, VoiceCue cue);
u8 voiceHoldFrames(u8 seat, VoiceCue cue);
void playSeatVoice(u8 seat, VoiceCue cue);

VoiceCue doraCountToVoiceCue(u8 count);
VoiceCue yakuToVoiceCue(Yaku y, Wind seatWind, Wind roundWind,
                        YakuBitset yakuBits);
RevealAudioCue revealCueForWinnerRow(const WinnerEntry &w, u8 rowIdx,
                                     Wind seatWind, Wind roundWind);

void playScoreRevealAudio(u8 winnerSeat, const HandScore &sc);
void playDrawResultAudio(const HandResult &res, u8 localSeat);

} // namespace app

#endif // CPS2_RIICHI_VOICES_H
