#include "app_state.h"

namespace app {
namespace {

void clearDealInConfirm() {
  if (g_dealInConfirmTimer > 0u || g_dealInConfirmTile != kInvalidTile) {
    g_dealInConfirmTile = kInvalidTile;
    g_dealInConfirmTimer = 0u;
    g_screenDirty = true;
  }
}

bool checkOpenRiichiDealInGuard(const PlayerState &me, u8 tid) {
  if (g_game.rules().openRiichi != OpenRiichiMode::YakumanDealIn || me.riichi ||
      me.doubleRiichi) {
    return true;
  }
  const WaitMask oppOpen = computeOpponentOpenWaits(g_localSeat);
  if (oppOpen == 0u || !riichi::waitMaskHas(oppOpen, riichi::tileKind(tid))) {
    return true;
  }
  if (g_dealInConfirmTile == tid && g_dealInConfirmTimer > 0u) {
    g_dealInConfirmTile = kInvalidTile;
    g_dealInConfirmTimer = 0u;
    return true;
  }
  g_dealInConfirmTile = tid;
  g_dealInConfirmTimer = 120u;
  playSfx(SFX_CANCEL_ID);
  g_screenDirty = true;
  return false;
}

int16_t pollDasStep(bool &allowWrap) {
  const bool leftPressed = g_input.pressed(cps2::Button::Left);
  const bool rightPressed = g_input.pressed(cps2::Button::Right);
  const bool leftHeld = g_input.held(cps2::Button::Left);
  const bool rightHeld = g_input.held(cps2::Button::Right);

  allowWrap = false;
  if (leftPressed && !rightPressed) {
    g_cursorDasDir = -1;
    g_cursorDasTimer = kCursorDasFrames;
    allowWrap = true;
    return -1;
  }
  if (rightPressed && !leftPressed) {
    g_cursorDasDir = 1;
    g_cursorDasTimer = kCursorDasFrames;
    allowWrap = true;
    return 1;
  }
  const bool holdingSameDir = (g_cursorDasDir < 0 && leftHeld && !rightHeld) ||
                              (g_cursorDasDir > 0 && rightHeld && !leftHeld);
  if (!holdingSameDir) {
    resetCursorDas();
    return 0;
  }
  if (g_cursorDasTimer > 0u) {
    --g_cursorDasTimer;
  }
  if (g_cursorDasTimer == 0u) {
    g_cursorDasTimer = kCursorArrFrames;
    return g_cursorDasDir;
  }
  return 0;
}

u8 stepRiichiCursor(const PlayerState &me, int16_t moveDir,
                    bool allowWrap) {
  refreshHumanLegalIfDirty();
  for (u8 step = 1u; step <= me.handCount; ++step) {
    if (moveDir < 0) {
      if (!allowWrap && step > g_handCursor) {
        break;
      }
      const u8 idx =
          static_cast<u8>((g_handCursor + me.handCount - step) % me.handCount);
      if (isLegalRiichiTile(me.hand[idx])) {
        return idx;
      }
    } else {
      if (!allowWrap && static_cast<u8>(g_handCursor + step) >= me.handCount) {
        break;
      }
      const u8 idx = static_cast<u8>((g_handCursor + step) % me.handCount);
      if (isLegalRiichiTile(me.hand[idx])) {
        return idx;
      }
    }
  }
  return g_handCursor;
}

u8 stepNormalCursor(u8 handCount, int16_t moveDir, bool allowWrap) {
  if (moveDir < 0) {
    if (g_handCursor > 0u) {
      return static_cast<u8>(g_handCursor - 1u);
    }
    return allowWrap ? static_cast<u8>(handCount - 1u) : g_handCursor;
  }
  if (static_cast<u8>(g_handCursor + 1u) < handCount) {
    return static_cast<u8>(g_handCursor + 1u);
  }
  return allowWrap ? 0u : g_handCursor;
}

void toggleRiichiSelectMode(const PlayerState &me) {
  clearDealInConfirm();
  if (!g_riichiSelectMode) {
    g_riichiSelectMode = true;
    g_riichiOpenSelected = false;
  } else if (g_game.rules().openRiichiEnabled()) {
    g_riichiOpenSelected = !g_riichiOpenSelected;
  } else {
    g_riichiSelectMode = false;
    g_riichiOpenSelected = false;
  }
  if (g_riichiSelectMode && me.handCount > 0u &&
      !isLegalRiichiTile(me.hand[g_handCursor])) {
    for (u8 i = me.handCount; i > 0u; --i) {
      if (isLegalRiichiTile(me.hand[i - 1u])) {
        g_handCursor = static_cast<u8>(i - 1u);
        break;
      }
    }
  }
  playSfx(SFX_MOVE_ID);
  g_screenDirty = true;
}

bool tryRiichiAutoDiscard(const PlayerState &me, const LegalActions &la,
                          Action &outAct) {
  if ((!me.riichi && !me.doubleRiichi) || me.drawnTileId == kInvalidTile) {
    return false;
  }
  if (la.hasType(ActionType::Tsumo) || la.hasType(ActionType::Ankan)) {
    return false;
  }
  if (g_riichiAutoDiscardFrames > 0u) {
    --g_riichiAutoDiscardFrames;
    return false;
  }
  const Action want{.type = ActionType::Discard, .tileId = me.drawnTileId};
  if (!isActionLegal(la, want)) {
    return false;
  }
  if (!checkOpenRiichiDealInGuard(me, me.drawnTileId)) {
    return false;
  }
  outAct = want;
  return true;
}

bool handleLocalB3Press(const PlayerState &me, const LegalActions &la,
                        Action &outAct) {
  if (g_riichiSelectMode) {
    g_riichiSelectMode = false;
    g_riichiOpenSelected = false;
    playSfx(SFX_CANCEL_ID);
    g_screenDirty = true;
    return false;
  }
  if (me.drawnTileId == kInvalidTile) {
    return false;
  }
  const Action want{.type = ActionType::Discard, .tileId = me.drawnTileId};
  if (!isActionLegal(la, want)) {
    return false;
  }
  if (!checkOpenRiichiDealInGuard(me, me.drawnTileId)) {
    return false;
  }
  outAct = want;
  return true;
}

bool executeTurnSpecial(TurnSpecialKind kind, const PlayerState &me,
                        const LegalActions &la, Action &outAct) {
  if (kind == TurnSpecialKind::Tsumo) {
    outAct = Action{.type = ActionType::Tsumo, .tileId = me.drawnTileId};
    return true;
  }
  if (kind == TurnSpecialKind::Riichi) {
    toggleRiichiSelectMode(me);
    return false;
  }
  if (kind == TurnSpecialKind::Kan) {
    CallSlot kanSlots[kMaxCallSlots]{};
    const u8 kanCount = buildKanSlots(la, kanSlots);
    if (kanCount == 2u) {
      outAct = kanSlots[0].action;
      return true;
    }
    if (kanCount >= 3u) {
      g_kanSelectMode = true;
      playSfx(SFX_MOVE_ID);
      g_screenDirty = true;
    }
    return false;
  }
  if (kind == TurnSpecialKind::Kyuushuu) {
    outAct = Action{.type = ActionType::KyuushuuKyuuhai};
    return true;
  }
  return false;
}

bool handleLocalB1Press(const PlayerState &me, const LegalActions &la,
                        Action &outAct) {
  if (me.handCount == 0u) {
    return false;
  }
  ActionType actType = ActionType::Discard;
  if (g_riichiSelectMode) {
    actType =
        g_riichiOpenSelected ? ActionType::OpenRiichi : ActionType::Riichi;
  }
  const Action want{.type = actType, .tileId = me.hand[g_handCursor]};
  if (!isActionLegal(la, want) || !checkOpenRiichiDealInGuard(me, want.tileId)) {
    return false;
  }
  outAct = want;
  return true;
}

bool pollKanSelectAction(const LegalActions &la, Action &outAct) {
  CallSlot slots[kMaxCallSlots]{};
  const u8 slotCount = buildKanSlots(la, slots);
  if (slotCount <= 1u) {
    g_kanSelectMode = false;
    g_screenDirty = true;
    return false;
  }
  for (u8 i = 0u; i < slotCount; ++i) {
    if (!g_input.pressed(slots[i].button)) {
      continue;
    }
    if (slots[i].isBack) {
      g_kanSelectMode = false;
      playSfx(SFX_CANCEL_ID);
      g_screenDirty = true;
      return false;
    }
    g_kanSelectMode = false;
    outAct = slots[i].action;
    return true;
  }
  return false;
}

} // namespace

bool pollLocalCallChoice(Action &outAct) {
  if (g_yakuHelpOpen) {
    return false;
  }
  refreshHumanLegalIfDirty();
  CallSlot slots[kMaxCallSlots]{};
  const u8 count = buildCallSlots(g_humanLegal, g_callSubMenu, slots);
  for (u8 i = 0u; i < count; ++i) {
    if (!g_input.pressed(slots[i].button)) {
      continue;
    }
    if (slots[i].isBack) {
      g_callSubMenu = CallSubMenu::None;
      playSfx(SFX_CANCEL_ID);
      g_screenDirty = true;
      return false;
    }
    if (slots[i].opensSubMenu) {
      g_callSubMenu = (slots[i].action.type == ActionType::Chii)
                          ? CallSubMenu::Chii
                          : CallSubMenu::Pon;
      playSfx(SFX_MOVE_ID);
      g_screenDirty = true;
      return false;
    }
    g_callSubMenu = CallSubMenu::None;
    outAct = slots[i].action;
    return true;
  }
  return false;
}

void pollHandCursorMove(bool myTurnNow) {
  const PlayerState &me = g_game.player(g_localSeat);
  if (!isSeatHuman(g_localSeat) || me.handCount == 0u) {
    resetCursorDas();
    return;
  }
  if (myTurnNow && (me.riichi || me.doubleRiichi)) {
    selectDefaultHandCursor();
    return;
  }
  clampHandCursor();

  bool allowWrap = false;
  const int16_t moveDir = pollDasStep(allowWrap);
  if (moveDir == 0) {
    return;
  }
  const u8 nextIdx =
      (myTurnNow && g_riichiSelectMode)
          ? stepRiichiCursor(me, moveDir, allowWrap)
          : stepNormalCursor(me.handCount, moveDir, allowWrap);
  if (nextIdx == g_handCursor) {
    return;
  }

  bool prevFuri = false;
  const WaitMask prevWaits =
      myTurnNow ? computeDiscardWaits(true, prevFuri) : 0u;
  const WaitMask oppOpen =
      myTurnNow ? computeOpponentOpenWaits(g_localSeat) : 0u;
  const bool prevDealIn =
      (oppOpen != 0u &&
       riichi::waitMaskHas(oppOpen, riichi::tileKind(me.hand[g_handCursor])));
  clearDealInConfirm();
  g_handCursor = nextIdx;
  if (myTurnNow) {
    bool nextFuri = false;
    const WaitMask nextWaits = computeDiscardWaits(true, nextFuri);
    const bool nextDealIn =
        (oppOpen != 0u &&
         riichi::waitMaskHas(oppOpen, riichi::tileKind(me.hand[g_handCursor])));
    if (nextWaits != prevWaits || nextFuri != prevFuri ||
        nextDealIn != prevDealIn) {
      g_screenDirty = true;
    } else {
      g_spritesDirty = true;
    }
  } else {
    g_spritesDirty = true;
  }
  playSfx(SFX_MOVE_ID);
}

bool pollLocalTurnAction(Action &outAct) {
  if (g_yakuHelpOpen) {
    return false;
  }
  const PlayerState &me = g_game.player(g_localSeat);
  const bool lockedRiichi = (me.riichi || me.doubleRiichi);
  if (lockedRiichi) {
    selectDefaultHandCursor();
  } else {
    clampHandCursor();
  }
  refreshHumanLegalIfDirty();
  const LegalActions &la = g_humanLegal;

  if (g_kanSelectMode) {
    return pollKanSelectAction(la, outAct);
  }
  if (g_autoWinMode && la.hasType(ActionType::Tsumo)) {
    outAct = Action{.type = ActionType::Tsumo, .tileId = me.drawnTileId};
    return true;
  }
  if (g_input.pressed(cps2::Button::B3)) {
    return handleLocalB3Press(me, la, outAct);
  }
  if (g_riichiSelectMode) {
    if (g_input.pressed(cps2::Button::B2) && la.hasType(ActionType::Riichi)) {
      toggleRiichiSelectMode(me);
      return false;
    }
    if (g_input.pressed(cps2::Button::B1)) {
      return handleLocalB1Press(me, la, outAct);
    }
    return false;
  }
  TurnSpecialSlot specials[kMaxTurnSpecialSlots]{};
  const u8 specialCount = buildTurnSpecialSlots(la, lockedRiichi, specials);
  for (u8 i = 0u; i < specialCount; ++i) {
    if (g_input.pressed(specials[i].button)) {
      return executeTurnSpecial(specials[i].kind, me, la, outAct);
    }
  }
  if (g_input.pressed(cps2::Button::B1)) {
    return handleLocalB1Press(me, la, outAct);
  }
  return tryRiichiAutoDiscard(me, la, outAct);
}

} // namespace app
