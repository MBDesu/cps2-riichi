#include "app/app_state.h"
#include "app/result_chrome.h"

namespace app {

// all large state lives in static BSS (never on the 68000 stack).
volatile u32 g_vblankCount = 0u;
volatile bool g_frameTick = false;
cps2::Input g_input;

GameState g_game;
NvramSaveData g_nvram;
RuleConfig g_editRules;
LegalActions g_humanLegal;
bool g_humanLegalDirty = true;
GameObjBatch g_objBatch;
bool g_spritesDirty = true;
volatile bool g_objCommitPending = false;

Cps2CommTransport g_commTransport;
NetLink g_net;
bool g_linkedMode = false;
u8 g_localSeat = 0u;
u8 g_humanMask = 0x01u;
u8 g_autoDiscardMask = 0u;
u8 g_seatAfkMask = 0u;
u8 g_seatMap = NetLink::kIdentitySeatMap;
bool g_lobbyRandomSeats = false;
u16 g_netSeq = 0u;
bool g_slaveTurnSent = false;
bool g_localCallReady = false;
Action g_localCallAction{};
bool g_localCallPolled = false;
u16 g_localCallPollSeq = 0u;
u8 g_headPollSeat = 0xffu;
u8 g_headPollRetryFrames = 0u;

u16 g_linkedBankFrames[kNumPlayers]{};
u16 g_linkedBaseFrames = 0u;
u16 g_linkedGraceFrames = 0u;
u8 g_linkedTimerSeat = 0xffu;
TurnPhase g_linkedTimerPhase = TurnPhase::MatchOver;
u16 g_linkedTimerSeq = 0xffffu;

u8 g_headPingSeat = 0xffu;
TurnPhase g_headPingPhase = TurnPhase::MatchOver;
u16 g_headPingSeq = 0xffffu;
u16 g_headPingInterval = 0u;
u16 g_headPingMissFrames = 0u;
u8 g_linkedConsecTimeouts[kNumPlayers]{};
u16 g_dcNoticeTimer = 0u;
u8 g_dcNoticePlayerIdx = 0xffu;
u8 g_dcNoticeMode = 0u;
u16 g_headBeaconTimer = 0u;
u16 g_slaveHostSilenceFrames = 0u;
bool g_slaveHostDisconnected = false;

u8 g_snapBuf[sizeof(GameState)]{};
bool g_headRejoinStreaming = false;
u8 g_headRejoinSeat = 0xffu;
u8 g_headRejoinCab = 0xffu;
u16 g_headRejoinOffset = 0u;
u16 g_headRejoinWaitAckFrames = 0u;
u8 g_headRejoinProbeFrames = 0u;
u8 g_headRejoinProbePongMask = 0u;
u8 g_slaveRejoinReqCooldown = 0u;

Screen g_screen = Screen::Title;
Screen g_rulesReturnScreen = Screen::Title;
Screen g_sysMenuReturnScreen = Screen::Title;
bool g_screenDirty = true;

u8 g_titleCursor = 0u;
u8 g_rulesCursor = 0u;
u8 g_rulesScroll = 0u;
u8 g_rulesPage = 0u;
u8 g_presetIdx = 0u;
u8 g_sysMenuCursor = 0u;
u8 g_soundTestBank = 0u;
u8 g_soundTestCursor = 0u;
u8 g_soundTestScroll = 0u;
u8 g_soundTestLastBank = 0xffu;
u8 g_soundTestLastPlayed = 0xffu;
u16 g_inputTestPrevHeld = 0xffffu;
u8 g_inputTestPrevSys = 0xffu;
u8 g_tileViewMode = 0u;
u8 g_tileViewPal = 0u;
bool g_tileViewBlueBack = false;
bool g_tileViewDora = false;

u8 g_handCursor = 0u;
int16_t g_cursorDasDir = 0;
u8 g_cursorDasTimer = 0u;
bool g_riichiSelectMode = false;
bool g_riichiOpenSelected = false;
bool g_kanSelectMode = false;
bool g_scoreDiffHeld = false;
bool g_noCallMode = false;
bool g_autoWinMode = false;
u8 g_dealInConfirmTile = kInvalidTile;
u8 g_dealInConfirmTimer = 0u;
HudButton g_hudButtons[kMaxHudButtons]{};
u8 g_hudButtonCount = 0u;
CallSubMenu g_callSubMenu = CallSubMenu::None;
u8 g_aiWaitFrames = 0u;
u8 g_riichiAutoDiscardFrames = 0u;
u8 g_bannerTimer = 0u;
u8 g_bannerSeat = 0xffu;
const char *g_bannerText = nullptr;
Screen g_scroll2Screen = Screen::MatchOver;
Screen g_scroll1Screen = Screen::MatchOver;
bool g_blueTileBack = false;
bool g_yakuHelpOpen = false;
u8 g_yakuHelpPage = 0u;
u8 g_yakuStatsPage = 0u;
u8 g_bootCheckFrame = 0u;
bool g_bootNvramValid = false;
bool g_bootWorkRamOk = true;
bool g_bootGfxRamOk = true;
bool g_bootSoundOk = false;
u8 g_doraAnimStep = 0u;
u16 g_handIntroFrame = kIntroDone;

u8 g_resultWinnerIdx = 0u;
u8 g_resultTotalYaku = 0u;
u8 g_resultRevealed = 0u;
bool g_resultScoreShown = true;
u8 g_resultTimer = 0u;
u8 g_resultReadyMask = 0u;
bool g_resultLocalReady = false;
u16 g_resultReadyTimer = 0u;
u8 g_resultPollSeat = 0xffu;
u8 g_resultPollCooldown = 0u;

u16 framesToSec(u16 frames) {
  if (frames == 0u) {
    return 0u;
  }
  const u16 x = static_cast<u16>(frames + 59u);
  return static_cast<u16>((static_cast<u32>(x) * static_cast<u32>(1093u)) >>
                          16u);
}

void resetLinkedHandTimers() {
  for (u16 &bank : g_linkedBankFrames) {
    bank = kLinkedBankFrames;
  }
  g_linkedBaseFrames = kLinkedBaseFrames;
  g_linkedGraceFrames = 0u;
  g_linkedTimerSeat = 0xffu;
  g_linkedTimerPhase = TurnPhase::MatchOver;
  g_linkedTimerSeq = 0xffffu;
  g_headPingSeat = 0xffu;
  g_headPingPhase = TurnPhase::MatchOver;
  g_headPingSeq = 0xffffu;
  g_headPingInterval = 0u;
  g_headPingMissFrames = 0u;
}

bool isBigWinScore(const HandScore &sc) {
  return sc.yakumanMult > 0u || sc.totalHan >= 5u || sc.tier != LimitTier::None;
}

u8 countWinnerYakuRows(const WinnerEntry &w) {
  u8 count = 0u;
  for (u8 y = 0u; y < static_cast<u8>(Yaku::Count) && count < 8u; ++y) {
    if (riichi::hasYaku(w.score.yakuBits, static_cast<Yaku>(y))) {
      ++count;
    }
  }
  if (w.score.yakumanMult == 0u) {
    if (w.score.doraHan > 0u && count < 8u) {
      ++count;
    }
    if (w.score.akaDoraHan > 0u && count < 8u) {
      ++count;
    }
    if (w.score.uraDoraHan > 0u && count < 8u) {
      ++count;
    }
  }
  return count;
}

bool isSeatHuman(u8 seat) {
  return seat < kNumPlayers && ((g_humanMask & (1u << seat)) != 0u);
}

bool isSeatAutoDiscard(u8 seat) {
  return seat < kNumPlayers && ((g_autoDiscardMask & (1u << seat)) != 0u);
}

u8 playerIndexForSeat(u8 seat) {
  for (u8 cab = 0u; cab < kNumPlayers; ++cab) {
    if (NetLink::seatForCabinet(g_seatMap, cab) == seat) {
      return cab;
    }
  }
  return seat & 3u;
}

const char *seatLabel(u8 seat) {
  if (seat == g_localSeat && isSeatHuman(seat)) {
    return "YOU";
  }
  if (isSeatHuman(seat)) {
    switch (playerIndexForSeat(seat)) {
    case 0u: return "P1 ";
    case 1u: return "P2 ";
    case 2u: return "P3 ";
    default: return "P4 ";
    }
  }
  return "AI ";
}

bool isActionLegal(const LegalActions &la, const Action &want) {
  for (u8 i = 0u; i < la.count; ++i) {
    const Action &a = la.items[i];
    if (a.type == want.type && a.tileId == want.tileId &&
        a.meldTileA == want.meldTileA && a.meldTileB == want.meldTileB) {
      return true;
    }
  }
  return false;
}

bool isLegalRiichiTile(u8 tileId) {
  const ActionType wantType =
      g_riichiOpenSelected ? ActionType::OpenRiichi : ActionType::Riichi;
  for (u8 i = 0u; i < g_humanLegal.count; ++i) {
    if (g_humanLegal.items[i].type == wantType &&
        g_humanLegal.items[i].tileId == tileId) {
      return true;
    }
  }
  return false;
}

WaitMask computeOpponentOpenWaits(u8 localSeat) {
  WaitMask mask = 0u;
  for (u8 s = 0u; s < kNumPlayers; ++s) {
    if (s != localSeat && g_game.player(s).openRiichi) {
      mask |= g_game.player(s).waitMask;
    }
  }
  return mask;
}

void clearHudButtons() { g_hudButtonCount = 0u; }

void pushHudButton(int col, int row, u8 keyCols, u8 totalCols, u8 pal,
                   bool selected) {
  if (g_hudButtonCount >= kMaxHudButtons || totalCols == 0u) {
    return;
  }
  g_hudButtons[g_hudButtonCount++] = HudButton{
      .col = static_cast<int16_t>(col),
      .row = static_cast<int16_t>(row),
      .keyCols = keyCols,
      .totalCols = totalCols,
      .pal = pal,
      .selected = selected,
  };
}

namespace {

constexpr cps2::Button kCallActButtons[5] = {
    cps2::Button::B1, cps2::Button::B2, cps2::Button::B4,
    cps2::Button::B5, cps2::Button::B6,
};
constexpr const char *kCallActKeys[5] = {"B1", "B2", "B4", "B5", "B6"};

u8 buildSubCallSlots(const LegalActions &la, CallSubMenu subMenu,
                     CallSlot (&out)[kMaxCallSlots]) {
  const ActionType want =
      (subMenu == CallSubMenu::Chii) ? ActionType::Chii : ActionType::Pon;
  u8 count = 0u;
  for (u8 i = 0u; i < la.count && count < 5u; ++i) {
    if (la.items[i].type == want) {
      out[count] = CallSlot{
          .action = la.items[i],
          .button = kCallActButtons[count],
          .keyLabel = kCallActKeys[count],
          .opensSubMenu = false,
          .isBack = false,
      };
      ++count;
    }
  }
  if (count < kMaxCallSlots) {
    out[count++] = CallSlot{
        .action = Action{.type = ActionType::Pass},
        .button = cps2::Button::B3,
        .keyLabel = "B3",
        .opensSubMenu = false,
        .isBack = true,
    };
  }
  return count;
}

u8 findCallType(const LegalActions &la, ActionType t, Action &firstOut) {
  u8 typeCnt = 0u;
  for (u8 i = 0u; i < la.count; ++i) {
    if (la.items[i].type == t) {
      if (typeCnt == 0u) {
        firstOut = la.items[i];
      }
      ++typeCnt;
    }
  }
  return typeCnt;
}

u8 buildTopCallSlots(const LegalActions &la, CallSlot (&out)[kMaxCallSlots]) {
  static constexpr ActionType kOrder[4] = {
      ActionType::Ron,
      ActionType::Pon,
      ActionType::Daiminkan,
      ActionType::Chii,
  };
  u8 count = 0u;
  for (const ActionType t : kOrder) {
    Action first{};
    const u8 typeCnt = findCallType(la, t, first);
    if (typeCnt > 0u && count < 5u) {
      const bool multiAllowed =
          (t == ActionType::Chii) || (t == ActionType::Pon);
      out[count] = CallSlot{
          .action = first,
          .button = kCallActButtons[count],
          .keyLabel = kCallActKeys[count],
          .opensSubMenu = (typeCnt > 1u) && multiAllowed,
          .isBack = false,
      };
      ++count;
    }
  }
  if (la.hasType(ActionType::Pass) && count < kMaxCallSlots) {
    out[count++] = CallSlot{
        .action = Action{.type = ActionType::Pass},
        .button = cps2::Button::B3,
        .keyLabel = "B3",
        .opensSubMenu = false,
        .isBack = false,
    };
  }
  return count;
}

} // namespace

u8 buildCallSlots(const LegalActions &la, CallSubMenu subMenu,
                  CallSlot (&out)[kMaxCallSlots]) {
  if (subMenu != CallSubMenu::None) {
    return buildSubCallSlots(la, subMenu, out);
  }
  return buildTopCallSlots(la, out);
}

u8 buildKanSlots(const LegalActions &la, CallSlot (&out)[kMaxCallSlots]) {
  u8 count = 0u;
  for (u8 i = 0u; i < la.count && count < 5u; ++i) {
    if (la.items[i].type == ActionType::Ankan ||
        la.items[i].type == ActionType::Kakan) {
      out[count] = CallSlot{
          .action = la.items[i],
          .button = kCallActButtons[count],
          .keyLabel = kCallActKeys[count],
          .opensSubMenu = false,
          .isBack = false,
      };
      ++count;
    }
  }
  if (count > 0u && count < kMaxCallSlots) {
    out[count++] = CallSlot{
        .action = Action{.type = ActionType::Pass},
        .button = cps2::Button::B3,
        .keyLabel = "B3",
        .opensSubMenu = false,
        .isBack = true,
    };
  }
  return count;
}

u8 buildTurnSpecialSlots(const LegalActions &la, bool lockedRiichi,
                         TurnSpecialSlot (&out)[kMaxTurnSpecialSlots]) {
  static constexpr cps2::Button kSpecialBtns[kMaxTurnSpecialSlots] = {
      cps2::Button::B2,
      cps2::Button::B4,
      cps2::Button::B5,
  };
  static constexpr const char *kSpecialKeys[kMaxTurnSpecialSlots] = {
      "B2",
      "B4",
      "B5",
  };
  u8 count = 0u;
  const auto push = [&](TurnSpecialKind k) {
    if (count < kMaxTurnSpecialSlots) {
      out[count] = TurnSpecialSlot{
          .kind = k,
          .button = kSpecialBtns[count],
          .keyLabel = kSpecialKeys[count],
      };
      ++count;
    }
  };
  if (la.hasType(ActionType::Tsumo)) {
    push(TurnSpecialKind::Tsumo);
  }
  if (!lockedRiichi && la.hasType(ActionType::Riichi)) {
    push(TurnSpecialKind::Riichi);
  }
  if (la.hasType(ActionType::Ankan) || la.hasType(ActionType::Kakan)) {
    push(TurnSpecialKind::Kan);
  }
  if (la.hasType(ActionType::KyuushuuKyuuhai)) {
    push(TurnSpecialKind::Kyuushuu);
  }
  return count;
}

bool isHandTileDora(u8 tileId) {
  if (tileId >= kNumTilesTotal) {
    return false;
  }
  if (riichi::isAkaDoraId(tileId, g_game.rules().akaDora)) {
    return true;
  }
  const u8 kind = riichi::tileKind(tileId);
  const u8 cnt = g_game.revealedDoraCount();
  for (u8 i = 0u; i < cnt; ++i) {
    if (riichi::doraFromIndicator(g_game.doraIndicatorKind(i)) == kind) {
      return true;
    }
  }
  return false;
}

bool advanceDoraAnimStep() {
  static u8 counter = 0u;
  if (++counter >= 120u) {
    counter = 0u;
  }
  const u8 step =
      (counter < 16u) ? static_cast<u8>((counter >> 2u) + 1u) : 0u;
  if (step == g_doraAnimStep) {
    return false;
  }
  g_doraAnimStep = step;
  return true;
}

void printUpper(int col, int row, u8 pal, const char *str) {
  while (*str != '\0') {
    char ch = *str++;
    if (ch >= 'a' && ch <= 'z') {
      ch = static_cast<char>(ch - ('a' - 'A'));
    }
    cps2::Scroll1.put(col++, row,
                      static_cast<uint16_t>(static_cast<uint8_t>(ch)), pal);
  }
}

void printSigned(int col, int row, u8 pal, i32 val, bool forcePlus) {
  char buf[16]{};
  int pos = 0;
  u32 mag = 0u;
  if (val < 0) {
    buf[pos++] = '-';
    mag = static_cast<u32>(-val);
  } else {
    if (forcePlus && val > 0) {
      buf[pos++] = '+';
    }
    mag = static_cast<u32>(val);
  }
  char rev[12]{};
  int r = 0;
  do {
    rev[r++] = static_cast<char>('0' + (mag % 10u));
    mag /= 10u;
  } while (mag > 0u);
  while (r > 0) {
    buf[pos++] = rev[--r];
  }
  buf[pos] = '\0';
  cps2::Scroll1.print(col, row, pal, buf);
}

void printPaddedScore(int col, int row, u8 pal, i32 score) {
  char buf[12]{};
  int pos = 0;
  u32 mag = 0u;
  if (score < 0) {
    buf[pos++] = '-';
    mag = static_cast<u32>(-score);
  } else {
    mag = static_cast<u32>(score);
  }
  char rev[10]{};
  int r = 0;
  do {
    rev[r++] = static_cast<char>('0' + (mag % 10u));
    mag /= 10u;
  } while (mag > 0u);
  while (r > 0) {
    buf[pos++] = rev[--r];
  }
  buf[pos] = '\0';
  printPadded(col, row, pal, buf, 6);
}

const char *windChar(Wind w) {
  switch (w) {
  case Wind::East: return "E";
  case Wind::South: return "S";
  case Wind::West: return "W";
  case Wind::North: return "N";
  }
  return "?";
}

const char *windFullName(Wind w) {
  switch (w) {
  case Wind::East: return "East";
  case Wind::South: return "South";
  case Wind::West: return "West";
  case Wind::North: return "North";
  }
  return "?";
}

void loadNvram() {
  Array<u16, 64> words{};
  cps2::nvram::read_words(0u, words.data(), 64u);
  g_bootNvramValid = riichi::decodeNvram(words, g_nvram);
  if (!g_bootNvramValid) {
    g_nvram = NvramSaveData{};
    g_nvram.rules = riichi::makeRulePreset(RulePreset::Tenhou);
  }
}

void saveNvram() {
  Array<u16, 64> words{};
  riichi::encodeNvram(g_nvram, words);
  cps2::nvram::write_words(0u, words.data(), 64u);
}

void refreshHumanLegalIfDirty() {
  if (g_humanLegalDirty) {
    g_humanLegalDirty = false;
    g_humanLegal = g_game.legalActions(g_localSeat);
  }
}

void setBanner(const char *msg, u8 seat, u8 frames) {
  g_bannerText = msg;
  g_bannerSeat = seat;
  g_bannerTimer = frames;
  g_screenDirty = true;
}

void playSfx(u16 sfxId) { cps2::sound::play_sfx_async(sfxId, 0x10u, 0x70u); }

// fast column-major Scroll1 clear (28 contiguous u32s per visible column
// completes inside VBlank with zero mid-frame tearing).
void clearVisibleScroll1Fast() {
  constexpr uint32_t kBlankEntry =
      static_cast<uint32_t>(cps2::tile::kTransparent8) << 16u;
  volatile uint32_t *const scr1Base =
      reinterpret_cast<volatile uint32_t *>(cps2::gfx_ram() + 0x2000u);
  for (int col = cps2::kScr1Left; col < cps2::kScr1Left + cps2::kScr1Cols;
       ++col) {
    volatile uint32_t *p = scr1Base + (static_cast<uint32_t>(col) << 5u) +
                           static_cast<uint32_t>(cps2::kScr1Top);
    for (int i = 0; i < 7; ++i) {
      p[0] = kBlankEntry;
      p[1] = kBlankEntry;
      p[2] = kBlankEntry;
      p[3] = kBlankEntry;
      p += 4;
    }
  }
}

void clearScroll1Span(int col, int row, int len) {
  constexpr uint32_t kBlankEntry =
      static_cast<uint32_t>(cps2::tile::kTransparent8) << 16u;
  volatile uint32_t *const scr1Base =
      reinterpret_cast<volatile uint32_t *>(cps2::gfx_ram() + 0x2000u);
  const uint32_t rowWordOff =
      ((static_cast<uint32_t>(row) & 0x20u) << 6u) |
      (static_cast<uint32_t>(row) & 0x1fu);
  for (int i = 0; i < len; ++i) {
    const uint32_t colWordOff =
        (static_cast<uint32_t>(col + i) & 0x3fu) << 5u;
    scr1Base[colWordOff + rowWordOff] = kBlankEntry;
  }
}

void printPadded(int col, int row, u8 pal, const char *str, int width) {
  int i = 0;
  while (i < width && str[i] != '\0') {
    cps2::Scroll1.put(col + i, row, static_cast<uint8_t>(str[i]), pal);
    ++i;
  }
  while (i < width) {
    cps2::Scroll1.put(col + i, row, cps2::tile::kTransparent8, 0u);
    ++i;
  }
}

void clearText(bool clearScroll2IfChanged) {
  clearVisibleScroll1Fast();
  g_scroll1Screen = g_screen;
  if (clearScroll2IfChanged && g_scroll2Screen != g_screen) {
    cps2::Scroll2.clear_transparent();
    g_scroll2Screen = g_screen;
  }
}

void fillFeltBackground(bool darkMode) {
  resetResultChromeScroll();
  const u16 tile = static_cast<u16>(FELT_FIRST_TILE + (darkMode ? 1u : 0u));
  cps2::Scroll3.clear(tile, 0u);
}

void loadTilePalettes(bool blueDeck) {
  const u16 backLight =
      blueDeck ? cps2::rgb(0x02, 0x07, 0x0d) : cps2::rgb(0x0e, 0x0b, 0x02);
  const u16 backDark =
      blueDeck ? cps2::rgb(0x01, 0x04, 0x09) : cps2::rgb(0x0a, 0x07, 0x01);

  uint16_t basePal[16]{};
  uint16_t dimmedTilesPal[16]{};
  uint16_t tsumogiriPal[16]{};
  uint16_t highlightPal[16]{};

  for (u8 i = 0u; i < 16u; ++i) {
    u16 w = TILES_PALETTE[i];
    const u16 origR = (w >> 8u) & 0x0fu;
    const u16 origG = (w >> 4u) & 0x0fu;
    const u16 origB = w & 0x0fu;
    if (origR == 1u && origG == 9u && origB == 6u) {
      w = backLight;
    } else if (origR == 0u && origG == 5u && origB == 3u) {
      w = backDark;
    }
    basePal[i] = w;

    const u16 br = (w >> 12u) & 0x0fu;
    const u16 r = (w >> 8u) & 0x0fu;
    const u16 g = (w >> 4u) & 0x0fu;
    const u16 b = w & 0x0fu;

    const u16 dr = static_cast<u16>((r * 10u) >> 4u);
    const u16 dg = static_cast<u16>((g * 10u) >> 4u);
    const u16 db = static_cast<u16>((b * 10u) >> 4u);
    dimmedTilesPal[i] =
        static_cast<u16>((br << 12u) | (dr << 8u) | (dg << 4u) | db);

    const u16 cmin = riichi::minVal(r, riichi::minVal(g, b));
    const u16 cmax = riichi::maxVal(r, riichi::maxVal(g, b));
    const bool isIvory = (cmin >= 9u && static_cast<u16>(cmax - cmin) <= 3u);

    if (isIvory) {
      const u16 gr = static_cast<u16>((g * 12u + 4u) >> 4u);
      const u16 gb = (gr < 15u) ? static_cast<u16>(gr + 1u) : gr;
      tsumogiriPal[i] =
          static_cast<u16>((br << 12u) | (gr << 8u) | (gr << 4u) | gb);

      const u16 hr = static_cast<u16>((r * 7u) >> 4u);
      const u16 hg = (g >= 14u) ? 15u : static_cast<u16>(g + 2u);
      const u16 hb = (b >= 12u) ? 15u : static_cast<u16>(b + 4u);
      highlightPal[i] =
          static_cast<u16>((br << 12u) | (hr << 8u) | (hg << 4u) | hb);
    } else {
      const u16 tr = static_cast<u16>((r * 14u + 4u) >> 4u);
      const u16 tg = static_cast<u16>((g * 14u + 4u) >> 4u);
      const u16 tb = static_cast<u16>((b * 14u + 4u) >> 4u);
      tsumogiriPal[i] =
          static_cast<u16>((br << 12u) | (tr << 8u) | (tg << 4u) | tb);
      highlightPal[i] = w;
    }
  }
  cps2::palette::load(cps2::PalPage::Obj, kObjPalNormal, basePal);
  cps2::palette::load(cps2::PalPage::Obj, kObjPalDimmed, dimmedTilesPal);
  cps2::palette::load(cps2::PalPage::Obj, kObjPalTsumogiri, tsumogiriPal);
  cps2::palette::load(cps2::PalPage::Obj, kObjPalHighlight, highlightPal);

  const auto loadBtnPal = [](u8 slot, u16 cOut, u16 cDark, u16 cHi, u16 cUp,
                             u16 cLo, u16 cKey, u16 cAccent, u16 cTxtHi = 0u,
                             u16 cTxtMid = 0u) {
    u16 pal[16]{};
    pal[1] = cDark;
    pal[2] = cTxtHi;
    pal[3] = cHi;
    pal[4] = cUp;
    pal[5] = cLo;
    pal[6] = cOut;
    pal[7] = cTxtMid;
    pal[8] = cKey;
    pal[11] = cAccent;
    cps2::palette::load(cps2::PalPage::Obj, slot, pal);
  };
  loadBtnPal(kObjPalBtnCrimson, cps2::rgb(2, 0, 0), cps2::rgb(5, 1, 1),
             cps2::rgb(15, 7, 6), cps2::rgb(11, 2, 2), cps2::rgb(8, 1, 1),
             cps2::rgb(4, 0, 0), cps2::rgb(15, 7, 6));
  loadBtnPal(kObjPalBtnCobalt, cps2::rgb(0, 1, 3), cps2::rgb(1, 3, 6),
             cps2::rgb(6, 12, 15), cps2::rgb(2, 5, 11), cps2::rgb(1, 3, 8),
             cps2::rgb(1, 2, 4), cps2::rgb(5, 13, 15));
  loadBtnPal(kObjPalBtnGold, cps2::rgb(2, 1, 0), cps2::rgb(6, 4, 0),
             cps2::rgb(15, 15, 9), cps2::rgb(11, 7, 1), cps2::rgb(8, 5, 0),
             cps2::rgb(3, 2, 0), cps2::rgb(15, 13, 4), cps2::rgb(15, 15, 12),
             cps2::rgb(14, 10, 1));
  loadBtnPal(kObjPalBtnJade, cps2::rgb(0, 2, 1), cps2::rgb(1, 5, 2),
             cps2::rgb(6, 14, 8), cps2::rgb(1, 8, 3), cps2::rgb(1, 6, 2),
             cps2::rgb(1, 3, 1), cps2::rgb(5, 15, 6));
  loadBtnPal(kObjPalBtnSlate, cps2::rgb(0, 0, 1), cps2::rgb(2, 3, 4),
             cps2::rgb(8, 10, 11), cps2::rgb(3, 4, 5), cps2::rgb(2, 3, 4),
             cps2::rgb(1, 2, 3), cps2::rgb(12, 10, 3), cps2::rgb(13, 14, 15),
             cps2::rgb(10, 11, 13));
  loadBtnPal(kObjPalBtnAlert, cps2::rgb(2, 0, 0), cps2::rgb(6, 0, 0),
             cps2::rgb(15, 5, 4), cps2::rgb(9, 1, 1), cps2::rgb(6, 0, 0),
             cps2::rgb(3, 0, 0), cps2::rgb(15, 4, 4));
}

const char *presetLabel(u8 idx) {
  switch (idx) {
  case 0u: return "Tenhou";
  case 1u: return "Mahjong Soul";
  case 2u: return "WRC";
  case 3u: return "EMA";
  default: return "Custom";
  }
}

u8 detectPresetIndex(const RuleConfig &r) {
  if (r == riichi::makeRulePreset(RulePreset::Tenhou)) {
    return 0u;
  }
  if (r == riichi::makeRulePreset(RulePreset::MahjongSoul)) {
    return 1u;
  }
  if (r == riichi::makeRulePreset(RulePreset::Wrc)) {
    return 2u;
  }
  if (r == riichi::makeRulePreset(RulePreset::Ema)) {
    return 3u;
  }
  return 4u;
}

OrderedMeld orderMeldForDisplay(const Meld &m) {
  OrderedMeld out{};
  out.count = m.tileCount;
  if (m.tileCount == 0u) {
    return out;
  }
  if (!m.isOpen()) {
    for (u8 t = 0u; t < m.tileCount; ++t) {
      out.tiles[t] = m.tiles[t];
      out.faceDown[t] = (m.type == MeldType::Ankan && (t == 0u || t == 3u));
    }
    return out;
  }

  u8 handTiles[4]{};
  u8 handCnt = 0u;
  bool foundCalled = false;
  for (u8 t = 0u; t < m.tileCount; ++t) {
    if (!foundCalled && m.tiles[t] == m.calledTile) {
      foundCalled = true;
    } else if (handCnt < 4u) {
      handTiles[handCnt++] = m.tiles[t];
    }
  }
  riichi::sortAscending(handTiles, handCnt);

  u8 sideIdx = static_cast<u8>(m.tileCount - 1u);
  if (m.fromRelative == 3u) {
    sideIdx = 0u;
  } else if (m.fromRelative == 2u) {
    sideIdx = 1u;
  }

  u8 hi = 0u;
  for (u8 slot = 0u; slot < m.tileCount; ++slot) {
    if (slot == sideIdx && foundCalled) {
      out.tiles[slot] = m.calledTile;
      out.sideways[slot] = true;
    } else if (hi < handCnt) {
      out.tiles[slot] = handTiles[hi++];
      out.sideways[slot] = false;
    }
  }
  return out;
}

void resetNetTurnFlags() {
  g_slaveTurnSent = false;
  g_localCallReady = false;
  g_localCallPolled = false;
  g_headPollSeat = 0xffu;
  g_headPollRetryFrames = 0u;
}

void resetCursorDas() {
  g_cursorDasDir = 0;
  g_cursorDasTimer = 0u;
}

void clampHandCursor() {
  const PlayerState &me = g_game.player(g_localSeat);
  if (me.handCount == 0u) {
    g_handCursor = 0u;
  } else if (g_handCursor >= me.handCount) {
    g_handCursor = static_cast<u8>(me.handCount - 1u);
  }
}

void selectDefaultHandCursor() {
  resetCursorDas();
  const PlayerState &me = g_game.player(g_localSeat);
  if (me.handCount == 0u) {
    g_handCursor = 0u;
    return;
  }
  if (me.drawnTileId != kInvalidTile) {
    for (u8 i = me.handCount; i > 0u; --i) {
      if (me.hand[i - 1u] == me.drawnTileId) {
        g_handCursor = static_cast<u8>(i - 1u);
        return;
      }
    }
  }
  g_handCursor = static_cast<u8>(me.handCount - 1u);
}

[[noreturn]] void triggerHardwareReset() {
  // mask IRQs, assert Z80/QSound reset on CPS2 latch ($804040), reload SSP
  // from vector 0 ($000000) and jump through the M68K reset vector ($000004).
  asm volatile("move.w #0x2700, %%sr\n\t"
               "clr.w  0x804040\n\t"
               "movea.l 0x000000, %%sp\n\t"
               "movea.l 0x000004, %%a0\n\t"
               "jmp    (%%a0)\n\t"
               :
               :
               : "a0", "memory");
  __builtin_unreachable();
}

namespace {

void tickFrame() {
  g_input.poll();

  if (g_input.sys_pressed(cps2::SysButton::Test) && !g_linkedMode) {
    if (g_screen == Screen::SystemMenu || g_screen == Screen::SoundTest ||
        g_screen == Screen::InputTest || g_screen == Screen::TileViewer ||
        g_screen == Screen::YakuStats || g_screen == Screen::ResultTest) {
      exitSystemMenu();
    } else {
      cps2::palette::set_backdrop(cps2::rgb(0x01, 0x05, 0x03));
      cps2::palette::commit();
      openSystemMenu(g_screen);
      playSfx(SFX_MOVE_ID);
    }
    return;
  }

  switch (g_screen) {
  case Screen::BootCheck: updateBootCheckScreen(); break;
  case Screen::Title: updateTitleScreen(); break;
  case Screen::LinkLobby: updateLinkLobby(); break;
  case Screen::RulesMenu: updateRulesMenu(); break;
  case Screen::SystemMenu: updateSystemMenu(); break;
  case Screen::SoundTest: updateSoundTest(); break;
  case Screen::InputTest: updateInputTest(); break;
  case Screen::TileViewer: updateTileViewer(); break;
  case Screen::YakuStats: updateYakuStats(); break;
  case Screen::ResultTest: updateResultTest(); break;
  case Screen::Table: updateTableLogic(); break;
  case Screen::HandResult: updateHandResultScreen(); break;
  case Screen::MatchOver: updateMatchOverScreen(); break;
  }
}

void redrawIfDirty() {
  if (g_screenDirty) {
    g_screenDirty = false;
    g_spritesDirty = true;
    switch (g_screen) {
    case Screen::BootCheck: drawBootCheckScreen(); break;
    case Screen::Title: drawTitleScreen(); break;
    case Screen::LinkLobby: drawLinkLobbyScreen(); break;
    case Screen::RulesMenu: drawRulesMenu(); break;
    case Screen::Table: drawTableText(); break;
    case Screen::HandResult: drawHandResultText(); break;
    case Screen::MatchOver: drawMatchOverText(); break;
    case Screen::SystemMenu: drawSystemMenu(); break;
    case Screen::SoundTest: drawSoundTest(); break;
    case Screen::InputTest: drawInputTest(); break;
    case Screen::TileViewer: drawTileViewer(); break;
    case Screen::YakuStats: drawYakuStats(); break;
    case Screen::ResultTest: drawResultTest(); break;
    }
  }
  if (g_spritesDirty && !g_objCommitPending) {
    g_spritesDirty = false;
    rebuildSprites();
    g_objCommitPending = true;
  }
}

} // namespace
} // namespace app

void cps2::on_vblank() {
  app::g_vblankCount = app::g_vblankCount + 1u;
  if (app::g_objCommitPending) {
    volatile uint32_t *dst =
        reinterpret_cast<volatile uint32_t *>(cps2::obj_ram());
    const uint16_t cnt = app::g_objBatch.size();
    if (cnt > 0u) {
      cps2::sprite::write_packed(dst, app::g_objBatch.data(), cnt);
    }
    cps2::sprite::end(cnt, cps2::ObjBuffer::Front);
    app::g_objCommitPending = false;
  }
  cps2::palette::commit();
  app::g_frameTick = true;
}

int main() {
  cps2::video::init(cps2::LayerMask::All);
  // layer priority stack:
  //   Scroll3 (1) = woven felt
  //   Obj (3)     = physical 4-side walls
  //   Scroll2 (4) = AMOS center compass console + top-left dora tray
  //   Obj (5)     = dora indicators, ponds, melds, riichi sticks
  //   Scroll1 (6) = compass LCD scores/winds/round + action prompts
  //   Obj (7)     = large 24x32 P1 standing hand + cursors + call preview
  cps2::video::set_layer_priorities(cps2::LayerPriorities{
      .obj = 0u,
      .scroll1 = 6u,
      .scroll2 = 4u,
      .scroll3 = 1u,
  });
  cps2::sprite::clear_all();

  cps2::palette::set_backdrop(cps2::rgb(0x00, 0x00, 0x00));
  app::g_blueTileBack = false;
  app::loadTilePalettes(app::g_blueTileBack);
  cps2::palette::load(cps2::PalPage::Scroll2, 0u, COMPASS_PALETTE);
  cps2::palette::load(cps2::PalPage::Scroll3, 0u, FELT_PALETTE);

  static_assert(FONT_FIRST_TILE == 0u,
                "Custom Scroll1 font must start at tile 0");
  const auto loadFontPal = [](uint8_t slot, uint16_t r0, uint16_t r1,
                              uint16_t r2, uint16_t r3, uint16_t r4,
                              uint16_t r5) {
    uint16_t pal[16]{};
    pal[1] = r0; // row 0 (top highlight) + kSolid8 / kChecker8
    pal[2] = cps2::rgb(0x00, 0x00, 0x00); // 1px black drop shadow
    pal[3] = r1;
    pal[4] = r2;
    pal[7] = r3;
    pal[5] = r4;
    pal[6] = r5;
    cps2::palette::load(cps2::PalPage::Scroll1, slot, pal);
  };
  loadFontPal(app::kPalWhite, cps2::rgb(15, 15, 15), cps2::rgb(15, 15, 15),
              cps2::rgb(14, 14, 15), cps2::rgb(12, 13, 14),
              cps2::rgb(10, 11, 13), cps2::rgb(9, 10, 12));
  loadFontPal(app::kPalGold, cps2::rgb(15, 15, 11), cps2::rgb(15, 14, 6),
              cps2::rgb(15, 12, 2), cps2::rgb(14, 9, 1), cps2::rgb(12, 6, 0),
              cps2::rgb(11, 7, 1));
  loadFontPal(app::kPalGreen, cps2::rgb(12, 15, 12), cps2::rgb(7, 15, 8),
              cps2::rgb(3, 14, 5), cps2::rgb(2, 11, 4), cps2::rgb(1, 8, 3),
              cps2::rgb(3, 10, 5));
  loadFontPal(app::kPalRed, cps2::rgb(15, 12, 11), cps2::rgb(15, 8, 6),
              cps2::rgb(15, 4, 3), cps2::rgb(13, 2, 2), cps2::rgb(10, 1, 1),
              cps2::rgb(12, 3, 3));
  loadFontPal(app::kPalCyan, cps2::rgb(12, 15, 15), cps2::rgb(7, 14, 15),
              cps2::rgb(3, 12, 15), cps2::rgb(2, 9, 14), cps2::rgb(1, 6, 12),
              cps2::rgb(3, 8, 13));
  loadFontPal(app::kPalMuted, cps2::rgb(11, 12, 13), cps2::rgb(10, 11, 12),
              cps2::rgb(8, 9, 10), cps2::rgb(7, 8, 9), cps2::rgb(6, 7, 8),
              cps2::rgb(7, 8, 9));
  cps2::palette::commit();

  cps2::Scroll1.clear_transparent();
  cps2::Scroll2.clear_transparent();
  cps2::Scroll3.clear_transparent();
  volatile uint16_t wramProbe = 0u;
  wramProbe = 0x5aa5u;
  const bool wramPass1 = (wramProbe == 0x5aa5u);
  wramProbe = 0xa55au;
  app::g_bootWorkRamOk = wramPass1 && (wramProbe == 0xa55au);
  volatile uint16_t *const gfxProbe = cps2::gfx_ram() + 0x1ffeu;
  const uint16_t savedGfx = *gfxProbe;
  *gfxProbe = 0xa55au;
  app::g_bootGfxRamOk = (*gfxProbe == 0xa55au);
  *gfxProbe = savedGfx;

  app::loadNvram();
  app::g_net.attach(&app::g_commTransport);
  app::g_net.attachSnapBuffer(app::g_snapBuf,
                              static_cast<riichi::u16>(sizeof(app::g_snapBuf)));

  cps2::sound::init();
  cps2::sound::set_volume(0x7fu);

  app::g_bootCheckFrame = 0u;
  app::g_bootSoundOk = false;
  app::g_screen = app::Screen::BootCheck;
  app::g_titleCursor = cps2::comm::present() ? 1u : 0u;
  app::g_screenDirty = true;
  app::redrawIfDirty();

  for (;;) {
    cps2::halt_until_vblank();
    if (app::g_frameTick) {
      app::g_frameTick = false;
      app::redrawIfDirty();
      app::tickFrame();
    }
  }
}
