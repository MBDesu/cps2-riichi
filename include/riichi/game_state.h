#pragma once
#ifndef CPS2_RIICHI_GAME_STATE_H
#define CPS2_RIICHI_GAME_STATE_H

#include "riichi/hand_eval.h"
#include "riichi/rules.h"
#include "riichi/shanten.h"
#include "riichi/types.h"

namespace riichi {

enum class TurnPhase : u8 {
  PlayerAction = 0u,
  CallWindow = 1u,
  HandOver = 2u,
  MatchOver = 3u,
};

enum class ActionType : u8 {
  Pass = 0u,
  Discard = 1u,
  Riichi = 2u,
  Tsumo = 3u,
  Ankan = 4u,
  Kakan = 5u,
  KyuushuuKyuuhai = 6u,
  Ron = 7u,
  Pon = 8u,
  Daiminkan = 9u,
  Chii = 10u,
  OpenRiichi = 11u,
};

struct Action {
  ActionType type = ActionType::Pass;
  u8 tileId = kInvalidTile; // for discard/riichi (tile to discard), or kind for
                            // ankan/kakan
  u8 meldTileA = kInvalidTile;
  u8 meldTileB = kInvalidTile;
};

struct LegalActions {
  static constexpr u8 kMaxActions = 56u;
  Array<Action, kMaxActions> items{};
  u8 count = 0u;

  void clear() { count = 0u; }
  void push(const Action &a) {
    if (count < kMaxActions) {
      items[count++] = a;
    }
  }
  bool hasType(ActionType t) const {
    for (u8 i = 0u; i < count; ++i) {
      if (items[i].type == t) {
        return true;
      }
    }
    return false;
  }
};

enum class HandOutcome : u8 {
  None = 0u,
  Tsumo = 1u,
  Ron = 2u,
  ExhaustiveDraw = 3u,
  NagashiMangan = 4u,
  AbortiveKyuushuu = 5u,
  AbortiveSuufon = 6u,
  AbortiveSuuchaRiichi = 7u,
  AbortiveSuukaikan = 8u,
  AbortiveSanchahou = 9u,
};

struct WinnerEntry {
  u8 seat = 0u;
  HandScore score{};
  u8 paoSeat = 0xffu;
};

struct HandResult {
  HandOutcome outcome = HandOutcome::None;
  u8 loserSeat = 0xffu;
  u8 winnerCount = 0u;
  Array<WinnerEntry, 3> winners{};
  Array<bool, kNumPlayers> tenpaiAtDraw{};
  Array<bool, kNumPlayers> nagashiWinners{};
  Array<i32, kNumPlayers> scoreDeltas{};
  u16 riichiSticksWon = 0u;
  u16 honbaPaid = 0u;
  bool dealerRetained = false;
};

struct PlayerState {
  i32 score = 25000;
  Array<u8, kMaxHandTiles> hand{};
  u8 handCount = 0u;
  u8 drawnTileId =
      kInvalidTile; // most recently drawn tile (also present in hand)
  Array<Meld, kMaxMelds> melds{};
  u8 meldCount = 0u;
  Array<DiscardTile, kMaxDiscardsPerPlayer> discards{};
  u8 discardCount = 0u;

  bool riichi = false;
  bool doubleRiichi = false;
  bool openRiichi = false;
  bool ippatsu = false;
  bool riichiSidewaysPending =
      false; // next discard rotates sideways if riichi tile was called
  bool tempFuriten = false;
  bool riichiFuriten = false;
  bool nagashiEligible =
      true; // false if any non-terminal/honor discarded or any discard called
  bool firstTurnDone = false;
  u8 firstDiscardKind = kInvalidTile;

  u8 kuikaeForbidA = kInvalidTile;
  u8 kuikaeForbidB = kInvalidTile;

  u8 paoDaisangenFrom = 0xffu;
  u8 paoDaisuushiiFrom = 0xffu;

  // cached 13-tile wait mask (updated after every discard/meld).
  WaitMask waitMask = 0u;

  bool isClosed() const {
    for (u8 i = 0u; i < meldCount; ++i) {
      if (melds[i].isOpen()) {
        return false;
      }
    }
    return true;
  }

  TileCounts closedCounts() const;
  TileCounts ownedCounts() const;
  void sortHand();
  bool removeTileId(u8 tileId);
};

class GameState {
public:
  GameState() = default;

  void startMatch(const RuleConfig &rules, u32 rngSeed);
  void startHandWithWall(const Array<u8, kNumTilesTotal> &wall);

  LegalActions legalActions(u8 seat) const;
  bool applyPlayerAction(const Action &act);
  bool submitCall(u8 seat, const Action &act);
  void advanceAfterHand();

  const RuleConfig &rules() const { return m_rules; }
  TurnPhase phase() const { return m_phase; }
  Wind roundWind() const { return m_roundWind; }
  u8 kyoku() const { return m_kyoku; } // 0..3 (East 1..4, etc.)
  u8 dealerSeat() const { return m_dealerSeat; }
  Wind seatWind(u8 seat) const {
    return static_cast<Wind>((seat + 4u - m_dealerSeat) & 3u);
  }
  u8 activeSeat() const { return m_activeSeat; }
  u16 honba() const { return m_honba; }
  u16 riichiSticks() const { return m_riichiSticks; }
  u8 remainingLiveTiles() const {
    return (m_liveEnd > m_liveIndex) ? static_cast<u8>(m_liveEnd - m_liveIndex)
                                     : 0u;
  }
  u8 totalKans() const { return m_totalKans; }
  u8 revealedDoraCount() const { return m_revealedDoraCount; }
  u8 dieA() const { return m_dieA; }
  u8 dieB() const { return m_dieB; }
  u8 diceSum() const { return static_cast<u8>(m_dieA + m_dieB); }
  u8 doraIndicatorKind(u8 idx) const;
  u8 uraDoraIndicatorKind(u8 idx) const;
  // wall stack height (0..2) for stack 0..67 (17 per side); dead wall is 14 tiles.
  u8 wallStackHeight(u8 stackIdx) const;
  bool isDeadWallStack(u8 stackIdx) const;
  u8 lastDiscardSeat() const { return m_lastDiscardSeat; }
  bool isChankanWindow() const { return m_isChankanWindow; }
  u8 pendingCallTileId() const { return m_callTileId; }
  u8 pendingCallFromSeat() const { return m_callFromSeat; }
  bool callPendingForSeat(u8 seat) const {
    return m_phase == TurnPhase::CallWindow && seat < kNumPlayers &&
           m_callNeeded[seat] && !m_callSubmitted[seat];
  }
  bool callSeatCanRon(u8 seat) const;

  const PlayerState &player(u8 seat) const { return m_players[seat]; }
  PlayerState &mutablePlayer(u8 seat) { return m_players[seat]; }
  const HandResult &lastResult() const { return m_lastResult; }

  bool isFuriten(u8 seat) const;
  TileCounts visibleCountsFor(u8 observerSeat) const;
  Array<u8, kNumPlayers> standings() const;

private:
  u32 nextRand();
  void dealShuffledHand();
  void drawLiveTile(u8 seat);
  void drawRinshanTile(u8 seat);
  void updateWaitMask(u8 seat);
  WinContext buildWinContext(u8 seat, u8 winTileId, bool isTsumo,
                             bool isChankan) const;
  bool canSeatRon(u8 seat, u8 tileId, bool isChankan,
                  HandScore *outScore = nullptr) const;
  bool canDeclareRiichiDiscard(u8 seat, u8 discardTileId) const;
  bool hasNonKuikaeDiscardAfterChii(u8 seat, u8 calledKind, u8 tileA,
                                    u8 tileB) const;
  void collectPlayerActions(u8 seat, LegalActions &out) const;
  void collectAnkanAndKakanActions(u8 seat, const TileCounts &closed,
                                   LegalActions &out) const;
  void collectRiichiActions(u8 seat, const TileCounts &closed,
                            LegalActions &out) const;
  void collectCallActions(u8 seat, LegalActions &out) const;
  void collectPonActions(u8 seat, const TileCounts &c,
                         LegalActions &out) const;
  void collectChiiShape(u8 seat, const TileCounts &c, u8 kA, u8 kB,
                        LegalActions &out) const;
  void collectChiiActions(u8 seat, const TileCounts &c,
                          LegalActions &out) const;
  bool applyAnkanAction(u8 seat, u8 kind);
  bool applyKakanAction(u8 seat, u8 kind);
  bool applyDiscardOrRiichi(u8 seat, const Action &act);
  void cancelSupersededCallsOnRon(u8 seat);
  u8 collectRonCalls(Array<u8, 3> &ronSeats,
                     Array<HandScore, 3> &ronScores) const;
  void markMissedRonFuriten(u8 callKind, const Array<u8, 3> &ronSeats,
                            u8 ronCount);
  bool handleDiscardAbortiveDraws();
  void markLastDiscardCalled();
  void trackPaoForOpenMeld(PlayerState &p, u8 calledKind) const;
  void enterCallWindow(u8 fromSeat, u8 tileId, bool isChankan,
                       bool chankanIsAnkan);
  void resolveCallWindow();
  void finalizeRiichiIfPending();
  void revealPendingKanDora();
  void executeChii(u8 seat, const Action &act);
  void executePon(u8 seat, const Action &act);
  void executeDaiminkan(u8 seat);
  void finishByTsumo(u8 seat, const HandScore &score);
  void finishByRon(const Array<u8, 3> &winnerSeats,
                   const Array<HandScore, 3> &winnerScores,
                   u8 winnerCount);
  void settleNagashiDraw(HandResult &res) const;
  void finishExhaustiveDraw();
  void finishAbortiveDraw(HandOutcome outcome);
  void clearAllIppatsu();
  bool checkSuufonRenda() const;
  bool checkSuukaikanPending() const;
  bool isAllLast() const;
  bool isInSuddenDeath() const;
  bool rotateDealerAndRound(bool isDraw, bool reachedTarget);
  void finalizeMatchScores();

  RuleConfig m_rules{};
  u32 m_rngState = 0x12345678u;

  TurnPhase m_phase = TurnPhase::MatchOver;
  Wind m_roundWind = Wind::East;
  u8 m_kyoku = 0u;
  u8 m_dealerSeat = 0u;
  u8 m_activeSeat = 0u;
  u16 m_honba = 0u;
  u16 m_riichiSticks = 0u;

  Array<u8, kNumTilesTotal> m_wall{};
  u8 m_liveIndex = 0u;
  u8 m_liveEnd = 0u;
  u8 m_rinshanDrawn = 0u;
  u8 m_totalKans = 0u;
  Array<u8, kNumPlayers> m_playerKans{};
  u8 m_revealedDoraCount = 1u;
  u8 m_pendingKanDora = 0u;
  u8 m_dieA = 1u;
  u8 m_dieB = 1u;

  bool m_anyCallMade = false;
  bool m_justDrew = false;
  bool m_justCalledMeld = false;
  bool m_rinshanTurn = false;
  bool m_pendingRiichiDeclare = false;
  bool m_pendingRiichiDouble = false;
  bool m_pendingRiichiOpen = false;

  bool m_isChankanWindow = false;
  bool m_chankanIsAnkan = false;
  u8 m_callFromSeat = 0xffu;
  u8 m_callTileId = kInvalidTile;
  u8 m_lastDiscardSeat = 0xffu;
  Array<bool, kNumPlayers> m_callNeeded{};
  Array<bool, kNumPlayers> m_callSubmitted{};
  Array<Action, kNumPlayers> m_callActions{};

  Array<PlayerState, kNumPlayers> m_players{};
  HandResult m_lastResult{};
};

} // namespace riichi

#endif // CPS2_RIICHI_GAME_STATE_H
