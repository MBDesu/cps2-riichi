#include "app_state.h"
#include "table_overlays.h"
#include "voices.h"
#include "yaku_help.h"

namespace app {
namespace {

bool tryAutoLocalCall(Action &outAct) {
  if (g_autoWinMode && g_game.callSeatCanRon(g_localSeat)) {
    outAct =
        Action{.type = ActionType::Ron, .tileId = g_game.pendingCallTileId()};
    return true;
  }
  if (g_noCallMode && !g_game.callSeatCanRon(g_localSeat)) {
    outAct = Action{.type = ActionType::Pass};
    return true;
  }
  return false;
}

void syncLocalAutoModes() {
  const PlayerState &me = g_game.player(g_localSeat);
  const bool inRiichi = (me.riichi || me.doubleRiichi);
  const bool inTenpai = (me.waitMask != 0u);
  bool changed = false;
  if (inRiichi && g_noCallMode) {
    g_noCallMode = false;
    changed = true;
  }
  if (!inRiichi && !inTenpai && g_autoWinMode) {
    g_autoWinMode = false;
    changed = true;
  }
  if (changed) {
    g_screenDirty = true;
  }
}

void cycleLocalAutoModes() {
  const PlayerState &me = g_game.player(g_localSeat);
  const bool inRiichi = (me.riichi || me.doubleRiichi);
  const bool inTenpai = (me.waitMask != 0u);
  if (inRiichi) {
    g_noCallMode = false;
    g_autoWinMode = !g_autoWinMode;
  } else if (inTenpai) {
    const u8 cur =
        static_cast<u8>((g_noCallMode ? 1u : 0u) | (g_autoWinMode ? 2u : 0u));
    const u8 next = static_cast<u8>((cur + 1u) & 3u);
    g_noCallMode = (next & 1u) != 0u;
    g_autoWinMode = (next & 2u) != 0u;
  } else {
    g_autoWinMode = false;
    g_noCallMode = !g_noCallMode;
  }
  playSfx(SFX_MOVE_ID);
  g_screenDirty = true;
}

void ensureLinkedTimerFor(u8 seat, TurnPhase phase,
                          bool isRemoteSlave) {
  if (seat != g_linkedTimerSeat || phase != g_linkedTimerPhase ||
      g_netSeq != g_linkedTimerSeq) {
    g_linkedTimerSeat = seat;
    g_linkedTimerPhase = phase;
    g_linkedTimerSeq = g_netSeq;
    g_linkedBaseFrames = kLinkedBaseFrames;
    g_linkedGraceFrames = isRemoteSlave ? kHeadRemoteGraceFrames : 0u;
    if (seat == g_localSeat) {
      g_screenDirty = true;
    }
  }
}

Action chooseForcedTimeoutDiscard(u8 seat) {
  const PlayerState &p = g_game.player(seat);
  const LegalActions la = g_game.legalActions(seat);
  if (p.drawnTileId != kInvalidTile) {
    for (u8 i = 0u; i < la.count; ++i) {
      if (la.items[i].type == ActionType::Discard &&
          la.items[i].tileId == p.drawnTileId) {
        return la.items[i];
      }
    }
  }
  for (u8 i = la.count; i > 0u; --i) {
    if (la.items[i - 1u].type == ActionType::Discard) {
      return la.items[i - 1u];
    }
  }
  return Action{.type = ActionType::Pass};
}

bool tickLinkedTimer(u8 seat, bool localDisplay) {
  const u16 prevBase = framesToSec(g_linkedBaseFrames);
  const u16 prevBank = framesToSec(g_linkedBankFrames[seat]);
  if (g_linkedBaseFrames > 0u) {
    --g_linkedBaseFrames;
  } else if (g_linkedBankFrames[seat] > 0u) {
    --g_linkedBankFrames[seat];
  } else if (g_linkedGraceFrames > 0u) {
    --g_linkedGraceFrames;
  } else {
    return true;
  }
  if (localDisplay) {
    const u16 nextBase = framesToSec(g_linkedBaseFrames);
    const u16 nextBank = framesToSec(g_linkedBankFrames[seat]);
    if (nextBase != prevBase || nextBank != prevBank) {
      g_screenDirty = true;
      const u16 totalRem = static_cast<u16>(nextBase + nextBank);
      if (totalRem >= 1u && totalRem <= 5u) {
        playSfx(SFX_COUNTDOWN_ID);
      }
    }
  }
  return false;
}

bool pollHeadRemoteHeartbeat(u8 seat, TurnPhase phase) {
  if (seat != g_headPingSeat || phase != g_headPingPhase ||
      g_netSeq != g_headPingSeq) {
    g_headPingSeat = seat;
    g_headPingPhase = phase;
    g_headPingSeq = g_netSeq;
    g_headPingInterval = 0u;
    g_headPingMissFrames = 0u;
  }
  if (g_headPingInterval == 0u) {
    g_net.sendPing(seat);
    g_headPingInterval = kHeadPingIntervalFrames;
  } else {
    --g_headPingInterval;
  }
  ++g_headPingMissFrames;
  return g_headPingMissFrames >= kHeadDisconnectFrames;
}

void beginHeadRejoinStreamForCab(u8 cab) {
  if (cab == 0u || cab >= kNumPlayers) {
    return;
  }
  const u8 seat = NetLink::seatForCabinet(g_seatMap, cab);
  if (!isSeatHuman(seat)) {
    return;
  }
  const u8 *src = reinterpret_cast<const u8 *>(&g_game);
  for (u16 i = 0u; i < static_cast<u16>(sizeof(GameState)); ++i) {
    g_snapBuf[i] = src[i];
  }
  g_headRejoinStreaming = true;
  g_headRejoinCab = cab;
  g_headRejoinSeat = seat;
  g_headRejoinOffset = 0u;
  g_headRejoinWaitAckFrames = 0u;
  const u8 snapScreen = (g_screen == Screen::HandResult) ? 1u : 0u;
  g_net.sendRejoinAssign(cab, g_seatMap, g_humanMask, g_autoDiscardMask,
                         g_netSeq, static_cast<u16>(sizeof(GameState)),
                         snapScreen, g_resultReadyMask);
}

u8 findLowestDisconnectedCab() {
  for (u8 cab = 1u; cab < kNumPlayers; ++cab) {
    const u8 seat = NetLink::seatForCabinet(g_seatMap, cab);
    if (isSeatHuman(seat) && isSeatAutoDiscard(seat)) {
      return cab;
    }
  }
  return 0xffu;
}

bool handleHeadNetEvent(const NetEvent &ev) {
  if (ev.type == NetEventType::Pong) {
    if (ev.seat < kNumPlayers) {
      g_headRejoinProbePongMask = static_cast<u8>(
          g_headRejoinProbePongMask | (1u << ev.seat));
    }
    if (ev.seat == g_headPingSeat) {
      g_headPingMissFrames = 0u;
    }
    if (ev.seat < kNumPlayers && isSeatAutoDiscard(ev.seat) &&
        ((g_seatAfkMask & (1u << ev.seat)) == 0u)) {
      restoreHeadSeatHuman(ev.seat);
    }
    return false;
  }
  if (ev.type == NetEventType::SeatBack) {
    if (ev.seat < kNumPlayers && isSeatAutoDiscard(ev.seat)) {
      restoreHeadSeatHuman(ev.seat);
    }
    return false;
  }
  if (ev.type == NetEventType::RejoinReq) {
    handleHeadRejoinReq();
    return false;
  }
  if (ev.type == NetEventType::RejoinAck) {
    if (g_headRejoinStreaming && ev.seat == g_headRejoinSeat) {
      g_headRejoinStreaming = false;
      g_headRejoinSeat = 0xffu;
      g_headRejoinCab = 0xffu;
    }
    if (ev.seat < kNumPlayers && isSeatAutoDiscard(ev.seat)) {
      restoreHeadSeatHuman(ev.seat);
    }
    return false;
  }
  if (ev.type == NetEventType::SlaveTurnAct &&
      g_game.phase() == TurnPhase::PlayerAction &&
      ev.seat == g_game.activeSeat() && ev.seq == g_netSeq) {
    if (isSeatAutoDiscard(ev.seat)) {
      restoreHeadSeatHuman(ev.seat);
    }
    const bool wasTimeout =
        (g_linkedTimerSeat == ev.seat && g_linkedBaseFrames == 0u &&
         g_linkedBankFrames[ev.seat] == 0u);
    g_linkedConsecTimeouts[ev.seat] =
        wasTimeout ? static_cast<u8>(g_linkedConsecTimeouts[ev.seat] + 1u) : 0u;
    g_net.sendApplyAction(g_netSeq++, ev.seat, ev.action);
    applySyncedPlayerAction(ev.action);
    if (g_linkedConsecTimeouts[ev.seat] >= kAfkTakeoverTimeouts) {
      triggerHeadSeatAutoDiscard(ev.seat, true);
    }
    return g_screen != Screen::Table;
  }
  if (ev.type == NetEventType::CallReply &&
      g_game.phase() == TurnPhase::CallWindow &&
      ev.seat == g_headPollSeat && ev.seq == g_netSeq) {
    if (isSeatAutoDiscard(ev.seat)) {
      restoreHeadSeatHuman(ev.seat);
    }
    g_net.sendApplyCall(g_netSeq++, ev.seat, ev.action);
    applySyncedCall(ev.seat, ev.action);
    return g_screen != Screen::Table;
  }
  return false;
}

bool handleSlaveNetEvent(const NetEvent &ev) {
  if (ev.type == NetEventType::SeatAiTakeover) {
    applySeatAiTakeover(ev.seat);
    return false;
  }
  if (ev.type == NetEventType::SeatAutoMode) {
    applySeatAutoMode(ev.seat, ev.extra != 0u);
    return false;
  }
  if (ev.type == NetEventType::HostBeacon) {
    if (ev.extra != g_autoDiscardMask) {
      g_autoDiscardMask = ev.extra;
      g_net.setSuppressAutoPong(isSeatAutoDiscard(g_localSeat));
      g_humanLegalDirty = true;
      g_screenDirty = true;
    }
    return false;
  }
  if (ev.type == NetEventType::ApplyAction && ev.seq == g_netSeq) {
    ++g_netSeq;
    applySyncedPlayerAction(ev.action);
    return g_screen != Screen::Table;
  }
  if (ev.type == NetEventType::ApplyCall && ev.seq == g_netSeq) {
    ++g_netSeq;
    applySyncedCall(ev.seat, ev.action);
    return g_screen != Screen::Table;
  }
  if (ev.type == NetEventType::PollCall && isSeatActiveHuman(g_localSeat) &&
      ev.seat == g_localSeat && g_game.phase() == TurnPhase::CallWindow &&
      g_game.callPendingForSeat(g_localSeat)) {
    if (g_localCallReady) {
      g_net.sendCallReply(ev.seq, g_localSeat, g_localCallAction);
    } else {
      g_localCallPolled = true;
      g_localCallPollSeq = ev.seq;
    }
  }
  return false;
}

bool pumpLinkedTableEvents() {
  NetEvent ev{};
  while (g_net.popEvent(ev)) {
    if (ev.type == NetEventType::ReturnTitle) {
      exitLinkedToTitle();
      return true;
    }
    const bool leaveTable =
        g_net.isHead() ? handleHeadNetEvent(ev) : handleSlaveNetEvent(ev);
    if (leaveTable) {
      return true;
    }
  }
  return false;
}

bool submitNextAiCallHead(u8 fromSeat) {
  for (u8 pass = 0u; pass < 2u; ++pass) {
    for (u8 off = 1u; off <= 3u; ++off) {
      const u8 s = static_cast<u8>((fromSeat + off) & 3u);
      if (isSeatAutoDiscard(s) && g_game.callPendingForSeat(s)) {
        const Action autoPass{.type = ActionType::Pass};
        g_net.sendApplyCall(g_netSeq++, s, autoPass);
        applySyncedCall(s, autoPass);
        return true;
      }
      if (!isSeatHuman(s) && g_game.callPendingForSeat(s) &&
          (pass == 1u || g_game.callSeatCanRon(s))) {
        const Action a = riichi::chooseAiAction(g_game, s);
        g_net.sendApplyCall(g_netSeq++, s, a);
        applySyncedCall(s, a);
        return true;
      }
    }
  }
  return false;
}

u8 findNextHumanCallSeat(u8 fromSeat) {
  for (u8 pass = 0u; pass < 2u; ++pass) {
    for (u8 off = 1u; off <= 3u; ++off) {
      const u8 s = static_cast<u8>((fromSeat + off) & 3u);
      if (isSeatActiveHuman(s) && g_game.callPendingForSeat(s) &&
          (pass == 1u || g_game.callSeatCanRon(s))) {
        return s;
      }
    }
  }
  return 0xffu;
}

void preStageHeadLocalCall() {
  if (!g_game.callPendingForSeat(g_localSeat) || g_localCallReady) {
    return;
  }
  Action autoAct{};
  if (tryAutoLocalCall(autoAct)) {
    g_localCallAction = autoAct;
    g_localCallReady = true;
    g_screenDirty = true;
    return;
  }
  Action pre{};
  if (pollLocalCallChoice(pre)) {
    g_localCallAction = pre;
    g_localCallReady = true;
    g_screenDirty = true;
  }
}

void updateHeadCallWindow() {
  const u8 fromSeat = g_game.pendingCallFromSeat();
  if (submitNextAiCallHead(fromSeat)) {
    return;
  }
  const u8 nextHuman = findNextHumanCallSeat(fromSeat);
  if (nextHuman == g_localSeat) {
    Action autoAct{};
    if (tryAutoLocalCall(autoAct)) {
      g_net.sendApplyCall(g_netSeq++, g_localSeat, autoAct);
      applySyncedCall(g_localSeat, autoAct);
      return;
    }
    if (g_localCallReady) {
      const Action chosen = g_localCallAction;
      g_net.sendApplyCall(g_netSeq++, g_localSeat, chosen);
      applySyncedCall(g_localSeat, chosen);
      return;
    }
    ensureLinkedTimerFor(g_localSeat, TurnPhase::CallWindow, false);
    Action chosen{};
    const bool picked = pollLocalCallChoice(chosen);
    const bool expired = !picked && tickLinkedTimer(g_localSeat, true);
    if (picked || expired) {
      if (expired) {
        chosen = Action{.type = ActionType::Pass};
      }
      g_net.sendApplyCall(g_netSeq++, g_localSeat, chosen);
      applySyncedCall(g_localSeat, chosen);
    }
    return;
  }
  if (nextHuman == 0xffu) {
    return;
  }
  preStageHeadLocalCall();
  ensureLinkedTimerFor(nextHuman, TurnPhase::CallWindow, true);
  if (g_headPollSeat != nextHuman || g_headPollRetryFrames == 0u) {
    g_headPollSeat = nextHuman;
    g_headPollRetryFrames = 30u;
    g_net.sendPollCall(g_netSeq, nextHuman);
  } else {
    --g_headPollRetryFrames;
  }
  if (pollHeadRemoteHeartbeat(nextHuman, TurnPhase::CallWindow)) {
    triggerHeadSeatAutoDiscard(nextHuman, false);
    return;
  }
  if (tickLinkedTimer(nextHuman, false)) {
    const Action autoPass{.type = ActionType::Pass};
    g_net.sendApplyCall(g_netSeq++, nextHuman, autoPass);
    applySyncedCall(nextHuman, autoPass);
  }
}

void updateSlaveCallWindow() {
  if (!isSeatActiveHuman(g_localSeat) ||
      !g_game.callPendingForSeat(g_localSeat) || g_localCallReady) {
    return;
  }
  Action autoAct{};
  if (tryAutoLocalCall(autoAct)) {
    g_localCallAction = autoAct;
    g_localCallReady = true;
    g_screenDirty = true;
    if (g_localCallPolled) {
      g_net.sendCallReply(g_localCallPollSeq, g_localSeat, autoAct);
    }
    return;
  }
  Action chosen{};
  const bool picked = pollLocalCallChoice(chosen);
  bool expired = false;
  if (!picked && g_localCallPolled) {
    ensureLinkedTimerFor(g_localSeat, TurnPhase::CallWindow, false);
    expired = tickLinkedTimer(g_localSeat, true);
  }
  if (picked || expired) {
    if (expired) {
      chosen = Action{.type = ActionType::Pass};
    }
    g_localCallAction = chosen;
    g_localCallReady = true;
    g_screenDirty = true;
    if (g_localCallPolled) {
      g_net.sendCallReply(g_localCallPollSeq, g_localSeat, chosen);
    }
  }
}

void updateHeadPlayerAction(u8 actor) {
  if (isSeatAutoDiscard(actor)) {
    if (g_aiWaitFrames > 0u) {
      --g_aiWaitFrames;
      return;
    }
    // disconnected or AFK human: tsumogiri (auto-discard drawn tile) instead of
    // AI takeover so their hand stays intact until they reconnect/rejoin.
    const Action forced = chooseForcedTimeoutDiscard(actor);
    g_net.sendApplyAction(g_netSeq++, actor, forced);
    applySyncedPlayerAction(forced);
    return;
  }
  if (!isSeatHuman(actor)) {
    if (g_aiWaitFrames > 0u) {
      --g_aiWaitFrames;
      return;
    }
    const Action a = riichi::chooseAiAction(g_game, actor);
    g_net.sendApplyAction(g_netSeq++, actor, a);
    applySyncedPlayerAction(a);
    return;
  }
  if (actor == g_localSeat) {
    ensureLinkedTimerFor(g_localSeat, TurnPhase::PlayerAction, false);
    Action chosen{};
    const bool picked = pollLocalTurnAction(chosen);
    const bool expired = !picked && tickLinkedTimer(g_localSeat, true);
    if (picked || expired) {
      if (expired) {
        chosen = chooseForcedTimeoutDiscard(g_localSeat);
      }
      g_net.sendApplyAction(g_netSeq++, g_localSeat, chosen);
      applySyncedPlayerAction(chosen);
    }
    return;
  }
  ensureLinkedTimerFor(actor, TurnPhase::PlayerAction, true);
  if (pollHeadRemoteHeartbeat(actor, TurnPhase::PlayerAction)) {
    triggerHeadSeatAutoDiscard(actor, false);
    return;
  }
  if (tickLinkedTimer(actor, false)) {
    ++g_linkedConsecTimeouts[actor];
    const Action forced = chooseForcedTimeoutDiscard(actor);
    g_net.sendApplyAction(g_netSeq++, actor, forced);
    applySyncedPlayerAction(forced);
    if (g_linkedConsecTimeouts[actor] >= kAfkTakeoverTimeouts) {
      triggerHeadSeatAutoDiscard(actor, true);
    }
  }
}

void updateTableLogicLinked() {
  g_net.tick(packRuleConfig(g_game.rules()));
  if (pumpLinkedTableEvents()) {
    return;
  }
  if (g_net.isHead()) {
    if (tickHeadLinkMaintenance()) {
      return;
    }
  } else {
    if (tickSlaveLinkMaintenance()) {
      return;
    }
  }

  if (g_game.phase() == TurnPhase::CallWindow) {
    if (g_net.isHead()) {
      updateHeadCallWindow();
    } else {
      updateSlaveCallWindow();
    }
    return;
  }

  if (g_game.phase() != TurnPhase::PlayerAction) {
    return;
  }
  const u8 actor = g_game.activeSeat();
  if (g_net.isHead()) {
    updateHeadPlayerAction(actor);
  } else if (isSeatActiveHuman(g_localSeat) && actor == g_localSeat &&
             !g_slaveTurnSent) {
    ensureLinkedTimerFor(g_localSeat, TurnPhase::PlayerAction, false);
    Action chosen{};
    const bool picked = pollLocalTurnAction(chosen);
    const bool expired = !picked && tickLinkedTimer(g_localSeat, true);
    if (picked || expired) {
      if (expired) {
        chosen = chooseForcedTimeoutDiscard(g_localSeat);
      }
      g_net.sendSlaveTurnAct(g_netSeq, g_localSeat, chosen);
      g_slaveTurnSent = true;
      g_screenDirty = true;
    }
  }
}

void updateTableLogicStandalone() {
  if (g_game.phase() == TurnPhase::CallWindow) {
    for (u8 s = 1u; s < kNumPlayers; ++s) {
      if (!g_game.callPendingForSeat(s)) {
        continue;
      }
      applySyncedCall(s, riichi::chooseAiAction(g_game, s));
      if (g_game.phase() != TurnPhase::CallWindow) {
        return;
      }
    }
    if (g_game.callPendingForSeat(g_localSeat)) {
      Action autoAct{};
      if (tryAutoLocalCall(autoAct)) {
        applySyncedCall(g_localSeat, autoAct);
        return;
      }
      Action chosen{};
      if (pollLocalCallChoice(chosen)) {
        applySyncedCall(g_localSeat, chosen);
      }
    }
    return;
  }

  if (g_game.phase() != TurnPhase::PlayerAction) {
    return;
  }
  const u8 seat = g_game.activeSeat();
  if (seat != g_localSeat) {
    if (g_aiWaitFrames > 0u) {
      --g_aiWaitFrames;
      return;
    }
    applySyncedPlayerAction(riichi::chooseAiAction(g_game, seat));
    return;
  }
  Action chosen{};
  if (pollLocalTurnAction(chosen)) {
    applySyncedPlayerAction(chosen);
  }
}

bool isUninterruptedFirstTurn(u8 actorSeat) {
  if (g_game.player(actorSeat).discardCount != 0u) {
    return false;
  }
  for (u8 s = 0u; s < kNumPlayers; ++s) {
    if (g_game.player(s).meldCount > 0u) {
      return false;
    }
  }
  return true;
}

} // namespace

void applySyncedPlayerAction(const Action &a) {
  g_handIntroFrame = kIntroDone;
  const u8 actorSeat = g_game.activeSeat();
  const u8 prevDoraCount = g_game.revealedDoraCount();
  if (a.type == ActionType::Riichi || a.type == ActionType::OpenRiichi) {
    const bool isDouble = isUninterruptedFirstTurn(actorSeat);
    const char *banner = isDouble ? "D-RIICHI" : "RIICHI!";
    if (a.type == ActionType::OpenRiichi) {
      banner = isDouble ? "D-OPEN!" : "OPEN!";
    }
    setBanner(banner, actorSeat);
    playSfx(SFX_RIICHI_ID);
    playSfx(SFX_RIICHI_BET_ID);
    playSeatVoice(actorSeat, isDouble ? VoiceCue::ActDoubleRiichi
                                      : VoiceCue::ActRiichi);
  } else if (a.type == ActionType::Ankan || a.type == ActionType::Kakan) {
    setBanner("KAN!", actorSeat);
    playSfx(SFX_KAN_ID);
    playSeatVoice(actorSeat, VoiceCue::ActKan);
  } else if (a.type == ActionType::Discard) {
    playSfx(SFX_CLACK_ID);
  }
  (void)g_game.applyPlayerAction(a);
  if (g_game.revealedDoraCount() > prevDoraCount) {
    playSfx(SFX_DORA_ID);
  }
  g_riichiSelectMode = false;
  g_riichiOpenSelected = false;
  g_kanSelectMode = false;
  g_dealInConfirmTile = kInvalidTile;
  g_dealInConfirmTimer = 0u;
  g_aiWaitFrames = g_game.rules().fastAi ? 4u : 14u;
  g_riichiAutoDiscardFrames = g_game.rules().fastAi ? 6u : 18u;
  g_callSubMenu = CallSubMenu::None;
  clampHandCursor();
  resetNetTurnFlags();
  g_humanLegalDirty = true;
  g_screenDirty = true;
  onHandTransition();
}

void applySyncedCall(u8 seat, const Action &a) {
  g_handIntroFrame = kIntroDone;
  const u8 prevDoraCount = g_game.revealedDoraCount();
  if (a.type == ActionType::Pon) {
    setBanner("PON!", seat);
    playSfx(SFX_MELD_PLACE_ID);
    playSeatVoice(seat, VoiceCue::ActPon);
  } else if (a.type == ActionType::Chii) {
    setBanner("CHII!", seat);
    playSfx(SFX_MELD_PLACE_ID);
    playSeatVoice(seat, VoiceCue::ActChii);
  } else if (a.type == ActionType::Daiminkan) {
    setBanner("KAN!", seat);
    playSfx(SFX_KAN_ID);
    playSeatVoice(seat, VoiceCue::ActKan);
  }
  (void)g_game.submitCall(seat, a);
  if (g_game.revealedDoraCount() > prevDoraCount) {
    playSfx(SFX_DORA_ID);
  }
  g_headPollSeat = 0xffu;
  g_headPollRetryFrames = 0u;
  if (seat == g_localSeat) {
    g_localCallReady = false;
    g_localCallPolled = false;
    g_callSubMenu = CallSubMenu::None;
  }
  if (g_game.phase() != TurnPhase::CallWindow) {
    resetNetTurnFlags();
    g_callSubMenu = CallSubMenu::None;
    g_riichiAutoDiscardFrames = g_game.rules().fastAi ? 6u : 18u;
    clampHandCursor();
  }
  g_humanLegalDirty = true;
  g_screenDirty = true;
  onHandTransition();
}

void applySeatAiTakeover(u8 seat) {
  if (seat >= kNumPlayers || !isSeatHuman(seat)) {
    return;
  }
  const u8 pIdx = playerIndexForSeat(seat);
  g_humanMask = static_cast<u8>(g_humanMask & ~(1u << seat));
  g_autoDiscardMask = static_cast<u8>(g_autoDiscardMask & ~(1u << seat));
  g_seatAfkMask = static_cast<u8>(g_seatAfkMask & ~(1u << seat));
  g_linkedConsecTimeouts[seat] = 0u;
  if (g_headPollSeat == seat) {
    g_headPollSeat = 0xffu;
  }
  if (g_headPingSeat == seat) {
    g_headPingSeat = 0xffu;
  }
  static constexpr const char *kDcBanner[4] = {
      "P1->AI", "P2->AI", "P3->AI", "P4->AI",
  };
  setBanner(kDcBanner[pIdx & 3u], seat, 150u);
  g_dcNoticePlayerIdx = pIdx;
  g_dcNoticeMode = 0u;
  g_dcNoticeTimer = kDcNoticeFrames;
  g_aiWaitFrames = 14u;
  g_humanLegalDirty = true;
  g_screenDirty = true;
  playSfx(SFX_CALL_ID);
}

void applySeatAutoMode(u8 seat, bool enabled) {
  if (seat >= kNumPlayers || !isSeatHuman(seat)) {
    return;
  }
  const bool wasEnabled = isSeatAutoDiscard(seat);
  if (wasEnabled == enabled) {
    return;
  }
  const u8 pIdx = playerIndexForSeat(seat);
  if (enabled) {
    g_autoDiscardMask = static_cast<u8>(g_autoDiscardMask | (1u << seat));
    g_linkedConsecTimeouts[seat] = 0u;
    if (g_headPollSeat == seat) {
      g_headPollSeat = 0xffu;
    }
    if (g_headPingSeat == seat) {
      g_headPingSeat = 0xffu;
    }
    static constexpr const char *kAutoBanner[4] = {
        "P1 AUTO", "P2 AUTO", "P3 AUTO", "P4 AUTO",
    };
    setBanner(kAutoBanner[pIdx & 3u], seat, 150u);
    g_dcNoticePlayerIdx = pIdx;
    g_dcNoticeMode = 0u;
    g_dcNoticeTimer = kDcNoticeFrames;
    g_aiWaitFrames = 12u;
  } else {
    g_autoDiscardMask = static_cast<u8>(g_autoDiscardMask & ~(1u << seat));
    g_seatAfkMask = static_cast<u8>(g_seatAfkMask & ~(1u << seat));
    g_linkedConsecTimeouts[seat] = 0u;
    static constexpr const char *kBackBanner[4] = {
        "P1 BACK", "P2 BACK", "P3 BACK", "P4 BACK",
    };
    setBanner(kBackBanner[pIdx & 3u], seat, 150u);
    g_dcNoticePlayerIdx = pIdx;
    g_dcNoticeMode = 1u;
    g_dcNoticeTimer = kDcNoticeFrames;
  }
  if (!g_net.isHead() && seat == g_localSeat) {
    g_net.setSuppressAutoPong(enabled);
  }
  g_humanLegalDirty = true;
  g_screenDirty = true;
  playSfx(SFX_CALL_ID);
}

void triggerHeadSeatAutoDiscard(u8 seat, bool isAfk) {
  if (seat >= kNumPlayers || seat == g_localSeat || !isSeatHuman(seat)) {
    return;
  }
  if (isAfk) {
    g_seatAfkMask = static_cast<u8>(g_seatAfkMask | (1u << seat));
  } else {
    g_seatAfkMask = static_cast<u8>(g_seatAfkMask & ~(1u << seat));
  }
  if (!isSeatAutoDiscard(seat)) {
    g_net.sendSeatAutoMode(seat, true);
    applySeatAutoMode(seat, true);
  }
}

void restoreHeadSeatHuman(u8 seat) {
  if (seat >= kNumPlayers || !isSeatHuman(seat) || !isSeatAutoDiscard(seat)) {
    return;
  }
  g_net.sendSeatAutoMode(seat, false);
  applySeatAutoMode(seat, false);
}

void handleHeadRejoinReq() {
  if (!g_net.isHead() || g_headRejoinStreaming) {
    return;
  }
  const u8 cab = findLowestDisconnectedCab();
  if (cab != 0xffu) {
    beginHeadRejoinStreamForCab(cab);
    return;
  }
  // no seat marked auto-discard yet (fast crash+rejoin < 12s): probe all
  // remote human seats for 30 frames to identify the missing cabinet.
  if (g_headRejoinProbeFrames == 0u) {
    g_headRejoinProbeFrames = 30u;
    g_headRejoinProbePongMask = 0u;
    for (u8 s = 0u; s < kNumPlayers; ++s) {
      if (s != g_localSeat && isSeatHuman(s)) {
        g_net.sendPing(s);
      }
    }
  }
}

bool tickHeadLinkMaintenance() {
  if (!g_net.isHead()) {
    return false;
  }
  if (g_headBeaconTimer == 0u) {
    g_net.sendHostBeacon(g_autoDiscardMask);
    // ping any disconnected (non-AFK) seats so a seamless WS reattach resumes
    // human control automatically on the next Pong.
    const u8 dcMask = static_cast<u8>(g_autoDiscardMask & ~g_seatAfkMask);
    for (u8 s = 0u; s < kNumPlayers; ++s) {
      if (s != g_localSeat && ((dcMask & (1u << s)) != 0u)) {
        g_net.sendPing(s);
      }
    }
    g_headBeaconTimer = kHeadBeaconIntervalFrames;
  } else {
    --g_headBeaconTimer;
  }

  if (g_headRejoinProbeFrames > 0u) {
    --g_headRejoinProbeFrames;
    if (g_headRejoinProbeFrames == 0u) {
      for (u8 cab = 1u; cab < kNumPlayers; ++cab) {
        const u8 seat = NetLink::seatForCabinet(g_seatMap, cab);
        if (seat != g_localSeat && isSeatHuman(seat) &&
            ((g_headRejoinProbePongMask & (1u << seat)) == 0u)) {
          triggerHeadSeatAutoDiscard(seat, false);
          beginHeadRejoinStreamForCab(cab);
          break;
        }
      }
    }
  }

  if (!g_headRejoinStreaming) {
    return false;
  }
  constexpr u16 kTotal = static_cast<u16>(sizeof(GameState));
  if (g_headRejoinOffset < kTotal) {
    // stream 2 chunks (64 bytes) per frame (~0.3s total) while pausing turn
    // progression so g_netSeq stays frozen during the snapshot transfer.
    for (u8 burst = 0u; burst < 2u && g_headRejoinOffset < kTotal; ++burst) {
      const u16 rem = static_cast<u16>(kTotal - g_headRejoinOffset);
      const u8 len = (rem > 32u) ? 32u : static_cast<u8>(rem);
      g_net.sendSnapChunk(g_headRejoinOffset, g_snapBuf + g_headRejoinOffset,
                          len);
      g_headRejoinOffset = static_cast<u16>(g_headRejoinOffset + len);
    }
    if (g_headRejoinOffset >= kTotal) {
      const u16 crc = NetLink::computeCrc16(g_snapBuf, kTotal);
      const u8 snapScreen = (g_screen == Screen::HandResult) ? 1u : 0u;
      g_net.sendSnapDone(g_netSeq, crc, snapScreen, g_resultReadyMask);
      g_headRejoinWaitAckFrames = kRejoinStreamTimeoutFrames;
    }
    return true;
  }
  if (g_headRejoinWaitAckFrames > 0u) {
    --g_headRejoinWaitAckFrames;
    return true;
  }
  // timeout waiting for RejoinAck: resume match so a dead peer never stalls it.
  g_headRejoinStreaming = false;
  g_headRejoinSeat = 0xffu;
  g_headRejoinCab = 0xffu;
  return false;
}

bool tickSlaveLinkMaintenance() {
  if (g_net.isHead()) {
    return false;
  }
  if (g_net.consumeHeadPacketSeen()) {
    g_slaveHostSilenceFrames = 0u;
    if (g_slaveHostDisconnected) {
      g_slaveHostDisconnected = false;
      setBanner("HOST BACK", g_localSeat, 120u);
      g_screenDirty = true;
      playSfx(SFX_CALL_ID);
    }
  } else if (g_slaveHostSilenceFrames < kSlaveHostWarnFrames) {
    ++g_slaveHostSilenceFrames;
    if (g_slaveHostSilenceFrames >= kSlaveHostWarnFrames &&
        !g_slaveHostDisconnected) {
      g_slaveHostDisconnected = true;
      g_screenDirty = true;
      playSfx(SFX_CANCEL_ID);
    }
  }

  if (g_slaveHostDisconnected && g_input.held(cps2::Button::Start) &&
      g_input.pressed(cps2::Button::B3)) {
    playSfx(SFX_CANCEL_ID);
    exitLinkedToTitle();
    return true;
  }

  if (isSeatAutoDiscard(g_localSeat)) {
    const bool anyPressed =
        g_input.pressed(cps2::Button::B1) ||
        g_input.pressed(cps2::Button::B2) ||
        g_input.pressed(cps2::Button::B3) ||
        g_input.pressed(cps2::Button::B4) ||
        g_input.pressed(cps2::Button::Left) ||
        g_input.pressed(cps2::Button::Right) ||
        g_input.pressed(cps2::Button::Up) ||
        g_input.pressed(cps2::Button::Down);
    if (anyPressed) {
      g_net.sendSeatBack(g_localSeat);
    }
  }
  return false;
}

static void tickTableHudTimers() {
  if (g_bannerTimer > 0u) {
    --g_bannerTimer;
    if (g_bannerTimer == 0u) {
      g_bannerSeat = 0xffu;
      g_screenDirty = true;
    }
  }
  if (g_dcNoticeTimer > 0u) {
    --g_dcNoticeTimer;
    if (g_dcNoticeTimer == 0u) {
      g_dcNoticePlayerIdx = 0xffu;
      g_screenDirty = true;
    }
  }
  const bool diffHeld = g_input.held(cps2::Button::Up);
  if (diffHeld != g_scoreDiffHeld) {
    g_scoreDiffHeld = diffHeld;
    g_screenDirty = true;
  }
  if (g_dealInConfirmTimer > 0u) {
    --g_dealInConfirmTimer;
    if (g_dealInConfirmTimer == 0u) {
      g_dealInConfirmTile = kInvalidTile;
      g_screenDirty = true;
    }
  }
}

void updateTableLogic() {
  if (g_yakuHelpOpen) {
    updateYakuHelpInput();
    if (g_yakuHelpOpen && g_linkedMode) {
      updateTableLogicLinked();
    }
    return;
  }
  if (g_input.pressed(cps2::Button::Start)) {
    openYakuHelp();
    return;
  }
  if (g_handIntroFrame < kIntroDone) {
    tickHandIntro();
    if (g_linkedMode) {
      g_net.tick(packRuleConfig(g_game.rules()));
      (void)pumpLinkedTableEvents();
    }
    return;
  }
  tickDoraAnim();
  tickTableHudTimers();

  const bool humanCalling = localCallNeedsPrompt();
  const bool myTurnNow = (g_game.phase() == TurnPhase::PlayerAction &&
                          isSeatActiveHuman(g_localSeat) &&
                          g_game.activeSeat() == g_localSeat &&
                          !(g_linkedMode && g_slaveTurnSent));
  syncLocalAutoModes();
  if (humanCalling || (myTurnNow && g_kanSelectMode)) {
    resetCursorDas();
  } else {
    if (g_input.pressed(cps2::Button::Down)) {
      cycleLocalAutoModes();
    }
    pollHandCursorMove(myTurnNow);
  }

  if (g_linkedMode) {
    updateTableLogicLinked();
  } else {
    updateTableLogicStandalone();
  }
}

} // namespace app
