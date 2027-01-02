#pragma once
#ifndef CPS2_RIICHI_APP_STATE_H
#define CPS2_RIICHI_APP_STATE_H

#include "assets.h"
#include "cps2.h"

#include "riichi/ai.h"
#include "riichi/game_state.h"
#include "riichi/net_link.h"
#include "riichi/rules.h"

namespace app {

using riichi::Action;
using riichi::ActionType;
using riichi::Array;
using riichi::CommRoute;
using riichi::GameState;
using riichi::HandOutcome;
using riichi::HandResult;
using riichi::HandScore;
using riichi::i32;
using riichi::KanDoraMode;
using riichi::kAka5mId;
using riichi::kAka5pId;
using riichi::kAka5sId;
using riichi::kInvalidTile;
using riichi::kMaxDiscardsPerPlayer;
using riichi::kNumPlayers;
using riichi::kNumTileKinds;
using riichi::kNumTilesTotal;
using riichi::LegalActions;
using riichi::LimitTier;
using riichi::MatchLength;
using riichi::Meld;
using riichi::MeldType;
using riichi::MultiRonMode;
using riichi::NetEvent;
using riichi::NetEventType;
using riichi::NetLink;
using riichi::NvramSaveData;
using riichi::OpenRiichiMode;
using riichi::PlayerState;
using riichi::RuleConfig;
using riichi::RulePreset;
using riichi::TileCounts;
using riichi::TurnPhase;
using riichi::UmaMode;
using riichi::u16;
using riichi::u32;
using riichi::u8;
using riichi::WaitMask;
using riichi::Wind;
using riichi::WinnerEntry;
using riichi::Yaku;

// sprite sheet indices inside TILES_FIRST_TILE (16x29 grid of 16x16 blocks)
inline constexpr u32 kSprSheetCols = 16u;
inline constexpr u32 kSprUprightBase = 0u;
inline constexpr u32 kSprRotBase = 48u;
inline constexpr u32 kSprTallBase = 96u;
inline constexpr u32 kSprAka5mOff = 34u;
inline constexpr u32 kSprAka5pOff = 35u;
inline constexpr u32 kSprAka5sOff = 36u;
inline constexpr u32 kSprBackOff = 37u;
inline constexpr u32 kSprTallCursorBase = 236u;
inline constexpr u32 kSprRiichiCandBase = 238u;
inline constexpr u32 kSprPondUpBase = 256u;
inline constexpr u32 kSprPondLastUpBase = 326u;
inline constexpr u32 kSprRiichiVT = 327u;
inline constexpr u32 kSprRiichiVB = 343u;
inline constexpr u32 kSprPondRotBase = 352u;
inline constexpr u32 kSprPondLastRotBase = 428u;
inline constexpr u32 kSprRiichiHL = 430u;
inline constexpr u32 kSprRiichiHR = 431u;
inline constexpr u32 kSprUprightCursor = 432u;
inline constexpr u32 kSprLastDiscUp = 433u;
inline constexpr u32 kSprLastDiscRot = 434u;
inline constexpr u32 kSprRiichiArrow = 435u;
inline constexpr u32 kSprTenbou1000 = 436u;
inline constexpr u32 kSprTenbou100 = 437u;
inline constexpr u32 kSprWallH2 = 438u;
inline constexpr u32 kSprWallH1 = 439u;
inline constexpr u32 kSprDeadWallH2 = 440u;
inline constexpr u32 kSprDeadWallH1 = 441u;
inline constexpr u32 kSprWallV2 = 442u;
inline constexpr u32 kSprWallV1 = 443u;
inline constexpr u32 kSprDeadWallV2 = 444u;
inline constexpr u32 kSprDeadWallV1 = 445u;
inline constexpr u32 kSprWallH2Slim = 446u;
inline constexpr u32 kSprWallH1Slim = 447u;
inline constexpr u32 kSprDeadWallH2Slim = 448u;
inline constexpr u32 kSprDeadWallH1Slim = 449u;
inline constexpr u32 kSprDoraGlint0 = 328u;
inline constexpr u32 kSprDoraSmallUpGlint0 = 450u;
inline constexpr u32 kSprDoraSmallRotGlint0 = 86u;
inline constexpr u32 kSprDoraPondUpGlint0 = 454u;
inline constexpr u32 kSprDoraPondRotGlint0 = 458u;
inline constexpr u32 kSprWallH2SlimFlip = 462u;
inline constexpr u32 kSprWallV2Flip = 463u;
inline constexpr u32 kSprDiceBase = 464u;
inline constexpr u32 kSprDiceTumble0 = 470u;
inline constexpr u32 kSprDiceTumble1 = 471u;
inline constexpr u32 kSprMiniDiceBase = 472u;
inline constexpr u32 kSprBtnLeft = 480u;
inline constexpr u32 kSprBtnMid = 481u;
inline constexpr u32 kSprBtnRight = 482u;
inline constexpr u32 kSprBtnKeyLeft = 483u;
inline constexpr u32 kSprBtnKeyMid = 484u;
inline constexpr u32 kSprBtnKeyJoin = 485u;
inline constexpr u32 kSprBtnSelLeft = 486u;
inline constexpr u32 kSprBtnSelMid = 487u;
inline constexpr u32 kSprBtnSelRight = 488u;
inline constexpr u32 kSprBtnSelKeyJoin = 489u;
inline constexpr u32 kSprBtnSelKeyLeft = 490u;
inline constexpr u32 kSprMiniKeyB1 = 491u;
inline constexpr u32 kSprMiniKeyB3 = 492u;

// toggle between large 15x20/20x15 discard ponds (with 8px top/bottom walls and
// compass-bezel riichi sticks) and the original compact 14x16/16x12 pond layout.
inline constexpr bool kUseLargeDiscardPonds = true;

// Scroll2 compass, dora tray & title plaque offsets inside COMPASS_FIRST_TILE (14x8 grid)
inline constexpr u16 kCompSheetCols = 14u;
inline constexpr u16 kCompBase = 0u;
inline constexpr u16 kCompLedTop = 10u;
inline constexpr u16 kCompLedBot = 24u;
inline constexpr u16 kCompLedLeft = 38u;
inline constexpr u16 kCompLedRight = 39u;
inline constexpr u16 kCompTrayBase = 42u;
inline constexpr u16 kCompTitleBase = 70u;

inline constexpr u8 kPalWhite = 0u;
inline constexpr u8 kPalGold = 1u;
inline constexpr u8 kPalGreen = 2u;
inline constexpr u8 kPalRed = 3u;
inline constexpr u8 kPalCyan = 4u;
inline constexpr u8 kPalMuted = 5u;

inline constexpr u8 kObjPalNormal = 0u;
inline constexpr u8 kObjPalDimmed = 1u;
inline constexpr u8 kObjPalTsumogiri = 2u;
inline constexpr u8 kObjPalHighlight = 3u;
inline constexpr u8 kObjPalBtnCrimson = 4u;
inline constexpr u8 kObjPalBtnCobalt = 5u;
inline constexpr u8 kObjPalBtnGold = 6u;
inline constexpr u8 kObjPalBtnJade = 7u;
inline constexpr u8 kObjPalBtnSlate = 8u;
inline constexpr u8 kObjPalBtnAlert = 9u;

enum class CallSubMenu : u8 {
  None = 0u,
  Chii = 1u,
  Pon = 2u,
};

struct CallSlot {
  Action action{};
  cps2::Button button = cps2::Button::None;
  const char *keyLabel = "";
  bool opensSubMenu = false;
  bool isBack = false;
};

inline constexpr u8 kMaxCallSlots = 6u;

struct HudButton {
  int16_t col = 0;      // Scroll1 column (including kScr1Left)
  int16_t row = 0;      // Scroll1 row (including kScr1Top)
  u8 keyCols = 0u;      // leading keycap chars (0 = plain pill, 2 = e.g. "B3")
  u8 totalCols = 0u;
  u8 pal = kObjPalBtnSlate;
  bool selected = false;
};

inline constexpr u8 kMaxHudButtons = 10u;

enum class Screen : u8 {
  BootCheck = 0u,
  Title = 1u,
  RulesMenu = 2u,
  LinkLobby = 3u,
  Table = 4u,
  HandResult = 5u,
  MatchOver = 6u,
  SystemMenu = 7u,
  SoundTest = 8u,
  InputTest = 9u,
  TileViewer = 10u,
  YakuStats = 11u,
  ResultTest = 12u,
};

inline constexpr u8 kRuleMenuItems = 25u;
inline constexpr u8 kLocalRuleMenuItems = 3u;
inline constexpr u8 kSystemMenuItems = 7u;

struct SoundTestEntry {
  u16 sfxId;
  const char *code;
  const char *name;
};

inline constexpr SoundTestEntry kSoundTestEntries[] = {
    {SFX_CLACK_ID, "01", "Tile Discard Clack"},
    {SFX_MOVE_ID, "02", "Tile Select / Move"},
    {SFX_SHUFFLE_ID, "03", "Hand Shuffle / Deal"},
    {SFX_RIICHI_BET_ID, "04", "Riichi Stick"},
    {SFX_RIICHI_ID, "05", "Riichi Sting"},
    {SFX_MELD_PLACE_ID, "06", "Open Meld Slap"},
    {SFX_KAN_ID, "07", "Kan Slam"},
    {SFX_DORA_ID, "08", "New Kan Dora"},
    {SFX_YAKU_POP_ID, "09", "Yaku Line Chime"},
    {SFX_WIN_ID, "10", "Score Reveal"},
    {SFX_MANGAN_ID, "11", "Mangan / Haneman"},
    {SFX_BAIMAN_ID, "12", "Baiman / Sanbaiman"},
    {SFX_YAKUMAN_ID, "13", "Yakuman Fanfare"},
    {SFX_RON_ID, "14", "Ron Impact"},
    {SFX_TSUMO_ID, "15", "Tsumo Impact"},
    {SFX_SHOWTILE_ID, "16", "Hand Reveal"},
    {SFX_CALL_ID, "17", "Call Prompt / OK"},
    {SFX_CANCEL_ID, "18", "Cancel / Back"},
    {SFX_COUNTDOWN_ID, "19", "Low Timer Tick"},
    {SFX_DRAW_ID, "20", "Round Draw"},
    {SFX_RANK1_ID, "21", "Match 1st Place"},
    {SFX_RANK234_ID, "22", "Match 2nd-4th Place"},
};
inline constexpr u8 kSoundTestCount =
    static_cast<u8>(sizeof(kSoundTestEntries) / sizeof(kSoundTestEntries[0]));
#ifdef VO_E_ACT_CHII_ID
inline constexpr u8 kSoundTestBankCount = 5u;
#else
inline constexpr u8 kSoundTestBankCount = 1u;
#endif

inline constexpr u16 kLinkedBaseFrames = 8u * 60u;
inline constexpr u16 kLinkedBankFrames = 20u * 60u;
inline constexpr u16 kHeadRemoteGraceFrames = 12u;

inline constexpr u16 kHeadPingIntervalFrames = 60u;
inline constexpr u16 kHeadDisconnectFrames = 720u;
inline constexpr u16 kHeadBeaconIntervalFrames = 60u;
inline constexpr u16 kSlaveHostWarnFrames = 360u;
inline constexpr u16 kRejoinStreamTimeoutFrames = 120u;
inline constexpr u8 kAfkTakeoverTimeouts = 3u;
inline constexpr u16 kDcNoticeFrames = 210u;

inline constexpr u8 kCursorDasFrames = 12u;
inline constexpr u8 kCursorArrFrames = 3u;
inline constexpr u16 kIntroWallDropFrame = 26u;
inline constexpr u16 kIntroDealStartFrame = 46u;
inline constexpr u16 kIntroDealStepFrames = 15u;
inline constexpr u16 kIntroDoraFlipFrame = 286u;
inline constexpr u16 kIntroDone = 302u;

inline constexpr u8 kResultInitialDelay = 36u;
inline constexpr u8 kResultYakuStepFrames = 22u;
inline constexpr u8 kResultScoreDelayFrames = 26u;
inline constexpr u8 kResultBigScoreDelayFrames = 34u;
inline constexpr u16 kResultReadyTimeoutFrames = 8u * 60u;
inline constexpr u8 kResultPollIntervalFrames = 8u;

struct Cps2CommTransport final : riichi::IByteTransport {
  void initHardware() override { cps2::comm::init(false); }
  void setRoute(CommRoute mode) override {
    cps2::comm::set_route(static_cast<cps2::comm::RouteMode>(mode), false);
  }
  bool txReady() override { return cps2::comm::tx_ready(); }
  bool rxReady() override { return cps2::comm::rx_ready(); }
  void writeByte(u8 b) override { cps2::comm::write_byte(b); }
  u8 readByte() override { return cps2::comm::read_byte(); }
};

struct OrderedMeld {
  u8 tiles[4]{};
  bool sideways[4]{};
  bool faceDown[4]{};
  u8 count = 0u;
};

using GameObjBatch = cps2::ObjBatch<512>;

extern volatile u32 g_vblankCount;
extern volatile bool g_frameTick;
extern cps2::Input g_input;

extern GameState g_game;
extern NvramSaveData g_nvram;
extern RuleConfig g_editRules;
extern LegalActions g_humanLegal;
extern bool g_humanLegalDirty;
extern GameObjBatch g_objBatch;
extern bool g_spritesDirty;
extern volatile bool g_objCommitPending;

extern Cps2CommTransport g_commTransport;
extern NetLink g_net;
extern bool g_linkedMode;
extern u8 g_localSeat;
extern u8 g_humanMask;
extern u8 g_autoDiscardMask;
extern u8 g_seatAfkMask;
extern u8 g_seatMap;
extern bool g_lobbyRandomSeats;
extern u16 g_netSeq;
extern bool g_slaveTurnSent;
extern bool g_localCallReady;
extern Action g_localCallAction;
extern bool g_localCallPolled;
extern u16 g_localCallPollSeq;
extern u8 g_headPollSeat;
extern u8 g_headPollRetryFrames;

extern u16 g_linkedBankFrames[kNumPlayers];
extern u16 g_linkedBaseFrames;
extern u16 g_linkedGraceFrames;
extern u8 g_linkedTimerSeat;
extern TurnPhase g_linkedTimerPhase;
extern u16 g_linkedTimerSeq;

extern u8 g_headPingSeat;
extern TurnPhase g_headPingPhase;
extern u16 g_headPingSeq;
extern u16 g_headPingInterval;
extern u16 g_headPingMissFrames;
extern u8 g_linkedConsecTimeouts[kNumPlayers];
extern u16 g_dcNoticeTimer;
extern u8 g_dcNoticePlayerIdx;
extern u8 g_dcNoticeMode; // 0 = auto-discarding, 1 = reconnected
extern u16 g_headBeaconTimer;
extern u16 g_slaveHostSilenceFrames;
extern bool g_slaveHostDisconnected;

extern u8 g_snapBuf[sizeof(GameState)];
extern bool g_headRejoinStreaming;
extern u8 g_headRejoinSeat;
extern u8 g_headRejoinCab;
extern u16 g_headRejoinOffset;
extern u16 g_headRejoinWaitAckFrames;
extern u8 g_headRejoinProbeFrames;
extern u8 g_headRejoinProbePongMask;
extern u8 g_slaveRejoinReqCooldown;

extern Screen g_screen;
extern Screen g_rulesReturnScreen;
extern Screen g_sysMenuReturnScreen;
extern bool g_screenDirty;

extern u8 g_titleCursor;
extern u8 g_rulesCursor;
extern u8 g_rulesScroll;
extern u8 g_rulesPage;
extern u8 g_presetIdx;
extern u8 g_sysMenuCursor;
extern u8 g_soundTestBank;
extern u8 g_soundTestCursor;
extern u8 g_soundTestScroll;
extern u8 g_soundTestLastBank;
extern u8 g_soundTestLastPlayed;
extern u16 g_inputTestPrevHeld;
extern u8 g_inputTestPrevSys;
extern u8 g_tileViewMode;
extern u8 g_tileViewPal;
extern bool g_tileViewBlueBack;
extern bool g_tileViewDora;

extern u8 g_handCursor;
extern int16_t g_cursorDasDir;
extern u8 g_cursorDasTimer;
extern bool g_riichiSelectMode;
extern bool g_riichiOpenSelected;
extern bool g_kanSelectMode;
extern bool g_scoreDiffHeld;
extern bool g_noCallMode;
extern bool g_autoWinMode;
extern u8 g_dealInConfirmTile;
extern u8 g_dealInConfirmTimer;
extern HudButton g_hudButtons[kMaxHudButtons];
extern u8 g_hudButtonCount;
extern CallSubMenu g_callSubMenu;
extern u8 g_aiWaitFrames;
extern u8 g_riichiAutoDiscardFrames;
extern u8 g_bannerTimer;
extern u8 g_bannerSeat;
extern const char *g_bannerText;
extern Screen g_scroll2Screen;
extern Screen g_scroll1Screen;
extern bool g_blueTileBack;
extern bool g_yakuHelpOpen;
extern u8 g_yakuHelpPage;
extern u8 g_yakuStatsPage;
extern u8 g_bootCheckFrame;
extern bool g_bootNvramValid;
extern bool g_bootWorkRamOk;
extern bool g_bootGfxRamOk;
extern bool g_bootSoundOk;
extern u8 g_doraAnimStep;
extern u16 g_handIntroFrame;

extern u8 g_resultWinnerIdx;
extern u8 g_resultTotalYaku;
extern u8 g_resultRevealed;
extern bool g_resultScoreShown;
extern u8 g_resultTimer;
extern u8 g_resultReadyMask;
extern bool g_resultLocalReady;
extern u16 g_resultReadyTimer;
extern u8 g_resultPollSeat;
extern u8 g_resultPollCooldown;

u16 framesToSec(u16 frames);
void resetLinkedHandTimers();
bool isBigWinScore(const HandScore &sc);
u8 countWinnerYakuRows(const WinnerEntry &w);
bool isSeatHuman(u8 seat);
bool isSeatAutoDiscard(u8 seat);
inline bool isSeatActiveHuman(u8 seat) {
  return isSeatHuman(seat) && !isSeatAutoDiscard(seat);
}
inline bool localCallNeedsPrompt() {
  if (g_game.phase() != TurnPhase::CallWindow ||
      !isSeatActiveHuman(g_localSeat) ||
      !g_game.callPendingForSeat(g_localSeat) ||
      (g_linkedMode && g_localCallReady)) {
    return false;
  }
  const bool canRon = g_game.callSeatCanRon(g_localSeat);
  if (g_autoWinMode && canRon) {
    return false;
  }
  if (g_noCallMode && !canRon) {
    return false;
  }
  return true;
}
u8 playerIndexForSeat(u8 seat);
const char *seatLabel(u8 seat);
bool isActionLegal(const LegalActions &la, const Action &want);
bool isLegalRiichiTile(u8 tileId);
WaitMask computeOpponentOpenWaits(u8 localSeat);
void clearHudButtons();
void pushHudButton(int col, int row, u8 keyCols, u8 totalCols, u8 pal,
                   bool selected = false);
u8 buildCallSlots(const LegalActions &la, CallSubMenu subMenu,
                  CallSlot (&out)[kMaxCallSlots]);
u8 buildKanSlots(const LegalActions &la, CallSlot (&out)[kMaxCallSlots]);

enum class TurnSpecialKind : u8 {
  Tsumo = 0u,
  Riichi = 1u,
  Kan = 2u,
  Kyuushuu = 3u,
};

struct TurnSpecialSlot {
  TurnSpecialKind kind = TurnSpecialKind::Tsumo;
  cps2::Button button = cps2::Button::B2;
  const char *keyLabel = "B2";
};

inline constexpr u8 kMaxTurnSpecialSlots = 3u;
u8 buildTurnSpecialSlots(const LegalActions &la, bool lockedRiichi,
                         TurnSpecialSlot (&out)[kMaxTurnSpecialSlots]);
bool isHandTileDora(u8 tileId);
bool advanceDoraAnimStep();
void printUpper(int col, int row, u8 pal, const char *str);
void printSigned(int col, int row, u8 pal, i32 val, bool forcePlus = false);
void printPaddedScore(int col, int row, u8 pal, i32 score);
const char *windChar(Wind w);
const char *windFullName(Wind w);
void loadNvram();
void saveNvram();
void refreshHumanLegalIfDirty();
void setBanner(const char *msg, u8 seat = 0xffu, u8 frames = 65u);
void playSfx(u16 sfxId);
void clearVisibleScroll1Fast();
void clearScroll1Span(int col, int row, int len);
void printPadded(int col, int row, u8 pal, const char *str, int width);
void clearText(bool clearScroll2IfChanged = true);
void fillFeltBackground(bool darkMode);
void loadTilePalettes(bool blueDeck);
const char *presetLabel(u8 idx);
u8 detectPresetIndex(const RuleConfig &r);
OrderedMeld orderMeldForDisplay(const Meld &m);
void resetNetTurnFlags();
void resetCursorDas();
void clampHandCursor();
void selectDefaultHandCursor();
[[noreturn]] void triggerHardwareReset();

void drawBootCheckScreen();
void updateBootCheckScreen();
void drawYakuStats();
void updateYakuStats();
void openResultTest();
void drawResultTest();
void updateResultTest();
void drawTitleScreen();
void drawLinkLobbyScreen();
void drawRulesMenu();
void drawSystemMenu();
void drawSoundTest();
void drawInputTest();
void drawTileViewer();
void openLinkLobby();
void exitLinkedToTitle();
void openSystemMenu(Screen returnTo);
void exitSystemMenu();
void openRulesMenu(Screen returnTo);
void updateTitleScreen();
void updateLinkLobby();
void updateRulesMenu();
void updateSystemMenu();
void updateSoundTest();
void updateInputTest();
void updateTileViewer();

WaitMask computeDiscardWaits(bool myTurn, bool &outFuriten);
WaitMask computeDisplayedWaits(bool myTurn, bool &outFuriten);
void drawTableChrome(u8 activeRelSeat);
void drawTableText();
void drawHandResultText();
void drawMatchOverText();

void rebuildSprites();

bool pollLocalCallChoice(Action &outAct);
void pollHandCursorMove(bool myTurnNow);
bool pollLocalTurnAction(Action &outAct);
void startNewMatch();
void startLinkedMatch(u32 ruleBits, u32 seed, u8 humanMask, u8 localSeat,
                      u8 seatMap);
void startWinnerReveal(u8 idx);
void onHandTransition();
void applySyncedPlayerAction(const Action &a);
void applySyncedCall(u8 seat, const Action &a);
void advanceHandCommon();
void applySeatAiTakeover(u8 seat);
void applySeatAutoMode(u8 seat, bool enabled);
void triggerHeadSeatAutoDiscard(u8 seat, bool isAfk);
void restoreHeadSeatHuman(u8 seat);
void handleHeadRejoinReq();
bool tickHeadLinkMaintenance();
bool tickSlaveLinkMaintenance();
void applyRejoinSnapshot(const NetEvent &ev);
void updateTableLogic();
void updateHandResultScreen();
void updateMatchOverScreen();

} // namespace app

#endif // CPS2_RIICHI_APP_STATE_H
