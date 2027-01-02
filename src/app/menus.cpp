#include "app_state.h"
#include "result_chrome.h"
#include "voices.h"

namespace app {
namespace {

void drawTitleLogoChrome() {
  // 14x3 Scroll2 title plaque at x=80..303, y=16..63
  constexpr int kLogoCol0 = 9;
  constexpr int kLogoRow0 = 2;
  for (int r = 0; r < 3; ++r) {
    for (int c = 0; c < 14; ++c) {
      cps2::Scroll2.put(kLogoCol0 + c, kLogoRow0 + r,
                        static_cast<u16>(COMPASS_FIRST_TILE + kCompTitleBase +
                                         r * 14 + c),
                        0u);
    }
  }
}

const char *multiRonLabel(MultiRonMode mode) {
  if (mode == MultiRonMode::DoubleOnly) {
    return "Double/3-Draw";
  }
  if (mode == MultiRonMode::AllAllowed) {
    return "All Allowed";
  }
  return "Head Bump";
}

const char *umaLabel(UmaMode mode) {
  switch (mode) {
  case UmaMode::None: return "Off";
  case UmaMode::Uma5_10: return "5 / 10";
  case UmaMode::Uma5_15: return "5 / 15";
  case UmaMode::Uma10_20: return "10 / 20";
  case UmaMode::Uma10_30: return "10 / 30";
  case UmaMode::Uma20_30: return "20 / 30";
  }
  return "Off";
}

const char *openRiichiLabel(OpenRiichiMode mode) {
  switch (mode) {
  case OpenRiichiMode::Off: return "Off";
  case OpenRiichiMode::BlockDealIn: return "No Deal-In";
  case OpenRiichiMode::YakumanDealIn: return "Ykm Penalty";
  }
  return "Off";
}

void getRuleMenuRow(u8 idx, const char *&outLabel, const char *&outVal) {
  const auto onOff = [](bool b) { return b ? "On" : "Off"; };
  switch (idx) {
  case 0u:
    outLabel = "Preset";
    outVal = presetLabel(detectPresetIndex(g_editRules));
    return;
  case 1u:
    outLabel = "Match Length";
    outVal = (g_editRules.matchLength == MatchLength::EastSouth) ? "Hanchan"
                                                                  : "East Only";
    return;
  case 2u:
    outLabel = "Start Score";
    outVal = g_editRules.start30000 ? "30000" : "25000";
    return;
  case 3u:
    outLabel = "Uma - Placement";
    outVal = umaLabel(g_editRules.uma);
    return;
  case 4u:
    outLabel = "Oka - 30k Return";
    outVal = g_editRules.start30000 ? "None (30k)" : onOff(g_editRules.oka);
    return;
  case 5u:
    outLabel = "Aka Dora - 3 Red 5s";
    outVal = onOff(g_editRules.akaDora);
    return;
  case 6u:
    outLabel = "Kuitan - Open Tanyao";
    outVal = onOff(g_editRules.kuitan);
    return;
  case 7u:
    outLabel = "Kiriage Mangan";
    outVal = onOff(g_editRules.kiriageMangan);
    return;
  case 8u:
    outLabel = "Multi Ron";
    outVal = multiRonLabel(g_editRules.multiRon);
    return;
  case 9u:
    outLabel = "Double Wind Pair";
    outVal = g_editRules.doubleWindPair4Fu ? "4 Fu" : "2 Fu";
    return;
  case 10u:
    outLabel = "Open Kan Dora";
    outVal = (g_editRules.kanDora == KanDoraMode::DelayedOpen) ? "After Discard"
                                                               : "Immediate";
    return;
  case 11u:
    outLabel = "Double Yakuman";
    outVal = onOff(g_editRules.doubleYakuman);
    return;
  case 12u:
    outLabel = "Kazoe Yakuman 13+";
    outVal = onOff(g_editRules.kazoeYakuman);
    return;
  case 13u:
    outLabel = "Kokushi Rob Ankan";
    outVal = onOff(g_editRules.kokushiChankanAnkan);
    return;
  case 14u:
    outLabel = "Abortive Draws";
    outVal = onOff(g_editRules.abortiveDraws);
    return;
  case 15u:
    outLabel = "Nagashi Mangan";
    outVal = onOff(g_editRules.nagashiMangan);
    return;
  case 16u:
    outLabel = "Pao - Sekinin Barai";
    outVal = onOff(g_editRules.pao);
    return;
  case 17u:
    outLabel = "Tobi - Bankruptcy";
    outVal = onOff(g_editRules.tobi);
    return;
  case 18u:
    outLabel = "West Sudden Death";
    outVal = onOff(g_editRules.suddenDeathWest);
    return;
  case 19u:
    outLabel = "Agariyame";
    outVal = onOff(g_editRules.agariyame);
    return;
  case 20u:
    outLabel = "Strict Riichi Ankan";
    outVal = onOff(g_editRules.strictRiichiAnkan);
    return;
  case 21u:
    outLabel = "Ryuuiisou Need Hatsu";
    outVal = onOff(g_editRules.ryuuiisouRequireHatsu);
    return;
  case 22u:
    outLabel = "Fast AI Turns";
    outVal = onOff(g_editRules.fastAi);
    return;
  case 23u:
    outLabel = "Show Tenpai Waits";
    outVal = onOff(g_editRules.showWaits);
    return;
  default:
    outLabel = "Exit";
    outVal = "";
    return;
  }
}

void getLocalRuleMenuRow(u8 idx, const char *&outLabel, const char *&outVal) {
  const auto onOff = [](bool b) { return b ? "On" : "Off"; };
  switch (idx) {
  case 0u:
    outLabel = "Open Riichi";
    outVal = openRiichiLabel(g_editRules.openRiichi);
    return;
  case 1u:
    outLabel = "Kansai Chiitoi";
    outVal = onOff(g_editRules.kansaiChiitoi);
    return;
  default:
    outLabel = "Exit";
    outVal = "";
    return;
  }
}

void saveRulesAndExit() {
  g_nvram.rules = g_editRules;
  saveNvram();
  g_screen = g_rulesReturnScreen;
  fillFeltBackground(g_screen != Screen::Table && g_screen != Screen::Title);
  g_screenDirty = true;
  playSfx(SFX_CALL_ID);
}

void toggleLocalRuleMenuRow(u8 idx, int dir) {
  switch (idx) {
  case 0u: {
    const int cur = static_cast<int>(g_editRules.openRiichi);
    g_editRules.openRiichi =
        static_cast<OpenRiichiMode>((cur + dir + 3) % 3);
    break;
  }
  case 1u: g_editRules.kansaiChiitoi = !g_editRules.kansaiChiitoi; break;
  case 2u:
    saveRulesAndExit();
    return;
  default:
    return;
  }
  playSfx(SFX_MOVE_ID);
  g_screenDirty = true;
}

void toggleRuleMenuRow(u8 idx, int dir) {
  switch (idx) {
  case 0u: {
    const int next = (static_cast<int>(g_presetIdx) + dir + 4) % 4;
    g_presetIdx = static_cast<u8>(next);
    g_editRules = makeRulePreset(static_cast<RulePreset>(g_presetIdx));
    break;
  }
  case 1u:
    g_editRules.matchLength = (g_editRules.matchLength == MatchLength::EastSouth)
                                  ? MatchLength::EastOnly
                                  : MatchLength::EastSouth;
    break;
  case 2u: g_editRules.start30000 = !g_editRules.start30000; break;
  case 3u: {
    const int cur = static_cast<int>(g_editRules.uma);
    g_editRules.uma = static_cast<UmaMode>((cur + dir + 6) % 6);
    break;
  }
  case 4u: g_editRules.oka = !g_editRules.oka; break;
  case 5u: g_editRules.akaDora = !g_editRules.akaDora; break;
  case 6u: g_editRules.kuitan = !g_editRules.kuitan; break;
  case 7u: g_editRules.kiriageMangan = !g_editRules.kiriageMangan; break;
  case 8u: {
    const int cur = static_cast<int>(g_editRules.multiRon);
    g_editRules.multiRon = static_cast<MultiRonMode>((cur + dir + 3) % 3);
    break;
  }
  case 9u: g_editRules.doubleWindPair4Fu = !g_editRules.doubleWindPair4Fu; break;
  case 10u:
    g_editRules.kanDora = (g_editRules.kanDora == KanDoraMode::DelayedOpen)
                              ? KanDoraMode::Immediate
                              : KanDoraMode::DelayedOpen;
    break;
  case 11u: g_editRules.doubleYakuman = !g_editRules.doubleYakuman; break;
  case 12u: g_editRules.kazoeYakuman = !g_editRules.kazoeYakuman; break;
  case 13u: g_editRules.kokushiChankanAnkan = !g_editRules.kokushiChankanAnkan; break;
  case 14u: g_editRules.abortiveDraws = !g_editRules.abortiveDraws; break;
  case 15u: g_editRules.nagashiMangan = !g_editRules.nagashiMangan; break;
  case 16u: g_editRules.pao = !g_editRules.pao; break;
  case 17u: g_editRules.tobi = !g_editRules.tobi; break;
  case 18u: g_editRules.suddenDeathWest = !g_editRules.suddenDeathWest; break;
  case 19u: g_editRules.agariyame = !g_editRules.agariyame; break;
  case 20u: g_editRules.strictRiichiAnkan = !g_editRules.strictRiichiAnkan; break;
  case 21u: g_editRules.ryuuiisouRequireHatsu = !g_editRules.ryuuiisouRequireHatsu; break;
  case 22u: g_editRules.fastAi = !g_editRules.fastAi; break;
  case 23u: g_editRules.showWaits = !g_editRules.showWaits; break;
  case 24u:
    saveRulesAndExit();
    return;
  default:
    return;
  }
  playSfx(SFX_MOVE_ID);
  g_screenDirty = true;
}

u8 buildRandomizedSeatMap(u32 seed) {
  u8 perm[4] = {0u, 1u, 2u, 3u};
  u32 rng = seed ^ 0xA5A55A5Au;

  rng = rng * 1664525u + 1013904223u;
  const u8 j3 = static_cast<u8>((rng >> 16u) & 3u);
  const u8 t3 = perm[3];
  perm[3] = perm[j3];
  perm[j3] = t3;

  rng = rng * 1664525u + 1013904223u;
  const u16 r2 = static_cast<u16>(rng >> 16u);
  const u8 j2 = static_cast<u8>((static_cast<u32>(r2) * 3u) >> 16u);
  const u8 t2 = perm[2];
  perm[2] = perm[j2];
  perm[j2] = t2;

  rng = rng * 1664525u + 1013904223u;
  const u8 j1 = static_cast<u8>((rng >> 16u) & 1u);
  const u8 t1 = perm[1];
  perm[1] = perm[j1];
  perm[j1] = t1;

  return NetLink::packSeatMap(perm[0], perm[1], perm[2], perm[3]);
}

} // namespace

void drawTitleScreen() {
  const int L = cps2::kScr1Left;
  const int T = cps2::kScr1Top;
  if (g_scroll1Screen != Screen::Title) {
    clearText();
    const u32 bgSeed = g_vblankCount ^
                       (static_cast<u32>(g_nvram.gamesPlayed) << 7u) ^
                       (static_cast<u32>(g_nvram.firstPlaces) << 15u) ^
                       static_cast<u32>(g_nvram.bestScore);
    initTitleWagaraBg(bgSeed);
    drawTitleLogoChrome();

    const u8 preset = detectPresetIndex(g_nvram.rules);
    cps2::Scroll1.print(L + 12, T + 13, kPalMuted, "Rules:");
    cps2::Scroll1.print(L + 19, T + 13, kPalWhite, presetLabel(preset));

    const bool commOk = cps2::comm::present();
    cps2::Scroll1.print(L + 31, T + 17, commOk ? kPalGreen : kPalMuted,
                        commOk ? "Ready" : "Off");

    cps2::Scroll1.print(L + 6, T + 22, kPalMuted, "Games:");
    printSigned(L + 12, T + 22, kPalWhite,
                static_cast<i32>(g_nvram.gamesPlayed));
    cps2::Scroll1.print(L + 18, T + 22, kPalMuted, "1st:");
    printSigned(L + 22, T + 22, kPalWhite,
                static_cast<i32>(g_nvram.firstPlaces));
    cps2::Scroll1.print(L + 28, T + 22, kPalMuted, "Best:");
    printSigned(L + 33, T + 22, kPalGold, g_nvram.bestScore);

    cps2::Scroll1.print(L + 16, T + 25, kPalMuted, "B1/Start: Select");
  }

  cps2::Scroll1.print(L + 12, T + 15,
                      g_titleCursor == 0u ? kPalGold : kPalWhite,
                      g_titleCursor == 0u ? "> Start 1P Match"
                                          : "  Start 1P Match");
  cps2::Scroll1.print(L + 12, T + 17,
                      g_titleCursor == 1u ? kPalGold : kPalWhite,
                      g_titleCursor == 1u ? "> Linked 4P - Comm"
                                          : "  Linked 4P - Comm");
  cps2::Scroll1.print(L + 12, T + 19,
                      g_titleCursor == 2u ? kPalGold : kPalWhite,
                      g_titleCursor == 2u ? "> Rules"
                                          : "  Rules");
}

void drawLinkLobbyScreen() {
  clearText();
  const int L = cps2::kScr1Left;
  const int T = cps2::kScr1Top;

  cps2::Scroll1.print(L + 14, T + 2, kPalGold, "JANSHI WAITING ZONE");

  const RuleConfig syncedRules =
      riichi::unpackRuleConfig(g_net.lobbyRuleBits());
  cps2::Scroll1.print(L + 10, T + 5, kPalMuted, "Rules:");
  cps2::Scroll1.print(L + 17, T + 5, kPalWhite,
                      presetLabel(detectPresetIndex(syncedRules)));
  cps2::Scroll1.print(L + 31, T + 5, kPalMuted, "Linked:");
  printSigned(L + 38, T + 5, kPalGold,
              static_cast<i32>(g_net.connectedCount()));

  const bool randSeats =
      g_net.isHead()
          ? g_lobbyRandomSeats
          : ((g_net.lobbyFlags() & NetLink::kLobbyFlagRandomSeats) != 0u);
  cps2::Scroll1.print(L + 10, T + 7, kPalMuted, "Seats:");
  cps2::Scroll1.print(L + 17, T + 7, kPalWhite,
                      randSeats ? "Random" : "Fixed");
  if (g_net.isHead()) {
    cps2::Scroll1.print(L + 26, T + 7, kPalMuted, "(B2: Toggle)");
  }

  static constexpr const char *kFixedSeatNames[4] = {
      "Seat 1 - East",
      "Seat 2 - South",
      "Seat 3 - West",
      "Seat 4 - North",
  };
  static constexpr const char *kRandomSeatNames[4] = {
      "Player 1 (Rnd)",
      "Player 2 (Rnd)",
      "Player 3 (Rnd)",
      "Player 4 (Rnd)",
  };
  for (u8 s = 0u; s < kNumPlayers; ++s) {
    const int row = T + 10 + s * 2;
    const bool human = g_net.isHumanSeat(s);
    const bool isMe = g_net.hasSeat() && (g_net.cabinetId() == s);
    cps2::Scroll1.print(L + 8, row, isMe ? kPalGold : kPalWhite,
                        randSeats ? kRandomSeatNames[s] : kFixedSeatNames[s]);
    if (isMe) {
      cps2::Scroll1.print(L + 26, row, kPalGold, "Human - You");
    } else if (human) {
      cps2::Scroll1.print(L + 26, row, kPalGreen, "Human Linked");
    } else {
      cps2::Scroll1.print(L + 26, row, kPalMuted, "AI CPU Fill");
    }
  }

  if (g_net.isHead()) {
    cps2::Scroll1.print(L + 4, T + 22, kPalCyan,
                        "B1/Start: Launch   B2: Seats   B3: Back");
  } else if (g_net.heardLiveMatchInLobby()) {
    cps2::Scroll1.print(L + 8, T + 22, kPalGold,
                        "Match in progress - Rejoining...");
  } else {
    cps2::Scroll1.print(L + 7, T + 22, kPalCyan,
                        "Waiting for host start   B3: Back");
  }
}

namespace {

void drawRulesMenuStaticChrome(bool localPage) {
  const int L = cps2::kScr1Left;
  const int T = cps2::kScr1Top;
  cps2::Scroll1.print(L + 8, T + 1, kPalGold,
                      localPage ? "RULES PG 2/2: LOCAL YAKU"
                                : "RULES PG 1/2: STANDARD");
  if (localPage) {
    cps2::Scroll1.print(L + 4, T + 8, kPalMuted,
                        "Open Riichi: 2 han, reveals hand");
    cps2::Scroll1.print(L + 4, T + 9, kPalMuted,
                        "  No Deal-In: blocks voluntary ron");
    cps2::Scroll1.print(L + 4, T + 10, kPalMuted,
                        "  Ykm Penalty: voluntary ron yakuman");
    cps2::Scroll1.print(L + 4, T + 12, kPalMuted,
                        "Kansai Chiitoi: 4-of-a-kind as 2 pairs");
  }
  cps2::Scroll1.print(L + 2, T + 25, kPalMuted,
                      localPage ? "U/D:Move L/R/B1:Edit B2:Std Start:Save"
                                : "U/D:Move L/R/B1:Edit B2:Local Start:Save");
}

} // namespace

void drawRulesMenu() {
  static u8 s_rulesDrawnPage = 0xffu;
  const int L = cps2::kScr1Left;
  const int T = cps2::kScr1Top;

  const bool localPage = (g_rulesPage != 0u);
  if (g_scroll1Screen != Screen::RulesMenu || s_rulesDrawnPage != g_rulesPage) {
    clearText();
    s_rulesDrawnPage = g_rulesPage;
    drawRulesMenuStaticChrome(localPage);
  }

  const u8 itemCount = localPage ? kLocalRuleMenuItems : kRuleMenuItems;
  constexpr u8 kVisibleRows = 19u;
  if (g_rulesCursor < g_rulesScroll) {
    g_rulesScroll = g_rulesCursor;
  } else if (g_rulesCursor >= static_cast<u8>(g_rulesScroll + kVisibleRows)) {
    g_rulesScroll = static_cast<u8>(g_rulesCursor - kVisibleRows + 1u);
  }

  for (u8 row = 0u; row < kVisibleRows; ++row) {
    const u8 idx = static_cast<u8>(g_rulesScroll + row);
    if (idx >= itemCount) {
      break;
    }
    const char *lbl = "";
    const char *val = "";
    if (localPage) {
      getLocalRuleMenuRow(idx, lbl, val);
    } else {
      getRuleMenuRow(idx, lbl, val);
    }
    const bool sel = (idx == g_rulesCursor);
    const u8 lPal = sel ? kPalGold : kPalWhite;
    const bool isOn = (val[0] == 'O' && val[1] == 'n' && val[2] == '\0');
    const bool isOff =
        (val[0] == 'O' && val[1] == 'f' && val[2] == 'f' && val[3] == '\0');
    u8 vPal = kPalWhite;
    if (sel) {
      vPal = kPalCyan;
    } else if (isOn) {
      vPal = kPalGreen;
    } else if (isOff) {
      vPal = kPalMuted;
    }
    cps2::Scroll1.print(L + 2, T + 3 + row, lPal, sel ? ">" : " ");
    printPadded(L + 4, T + 3 + row, lPal, lbl, 26);
    printPadded(L + 30, T + 3 + row, vPal, val, 16);
  }
}

void openLinkLobby() {
  if (!cps2::comm::present()) {
    playSfx(SFX_CLACK_ID);
    return;
  }
  g_linkedMode = false;
  g_localSeat = 0u;
  g_humanMask = 0x01u;
  g_autoDiscardMask = 0u;
  g_seatAfkMask = 0u;
  g_slaveHostSilenceFrames = 0u;
  g_slaveHostDisconnected = false;
  g_slaveRejoinReqCooldown = 0u;
  g_seatMap = NetLink::kIdentitySeatMap;
  const u8 lobbyFlags =
      g_lobbyRandomSeats ? NetLink::kLobbyFlagRandomSeats : 0u;
  g_net.startDiscovery(packRuleConfig(g_nvram.rules), lobbyFlags);
  g_screen = Screen::LinkLobby;
  fillFeltBackground(true);
  g_screenDirty = true;
  playSfx(SFX_CALL_ID);
}

void exitLinkedToTitle() {
  g_net.stop();
  g_linkedMode = false;
  g_localSeat = 0u;
  g_humanMask = 0x01u;
  g_autoDiscardMask = 0u;
  g_seatAfkMask = 0u;
  g_seatMap = NetLink::kIdentitySeatMap;
  g_dcNoticeTimer = 0u;
  g_dcNoticePlayerIdx = 0xffu;
  g_dcNoticeMode = 0u;
  g_slaveHostSilenceFrames = 0u;
  g_slaveHostDisconnected = false;
  g_headRejoinStreaming = false;
  g_headRejoinProbeFrames = 0u;
  g_slaveRejoinReqCooldown = 0u;
  g_yakuHelpOpen = false;
  g_handIntroFrame = kIntroDone;
  resetNetTurnFlags();
  g_screen = Screen::Title;
  fillFeltBackground(false);
  g_screenDirty = true;
}

void openRulesMenu(Screen returnTo) {
  g_rulesReturnScreen = returnTo;
  g_editRules = g_nvram.rules;
  g_presetIdx = detectPresetIndex(g_editRules);
  if (g_presetIdx >= 4u) {
    g_presetIdx = 0u;
  }
  g_rulesCursor = 0u;
  g_rulesScroll = 0u;
  g_rulesPage = 0u;
  g_screen = Screen::RulesMenu;
  fillFeltBackground(true);
  g_screenDirty = true;
}

void updateTitleScreen() {
  tickTitleWagaraBg();
  if (advanceDoraAnimStep()) {
    g_spritesDirty = true;
  }
  if (g_input.pressed(cps2::Button::Up)) {
    g_titleCursor =
        (g_titleCursor == 0u) ? 2u : static_cast<u8>(g_titleCursor - 1u);
    playSfx(SFX_MOVE_ID);
    g_screenDirty = true;
  } else if (g_input.pressed(cps2::Button::Down)) {
    g_titleCursor = static_cast<u8>((g_titleCursor + 1u) % 3u);
    playSfx(SFX_MOVE_ID);
    g_screenDirty = true;
  } else if (g_input.pressed(cps2::Button::B1) ||
             g_input.pressed(cps2::Button::Start)) {
    if (g_titleCursor == 0u) {
      startNewMatch();
    } else if (g_titleCursor == 1u) {
      openLinkLobby();
    } else {
      openRulesMenu(Screen::Title);
    }
  }
}

void updateLinkLobby() {
  const u32 ruleBits = packRuleConfig(g_nvram.rules);
  const u8 lobbyFlags =
      g_lobbyRandomSeats ? NetLink::kLobbyFlagRandomSeats : 0u;
  g_net.tick(ruleBits, lobbyFlags);

  NetEvent ev{};
  while (g_net.popEvent(ev)) {
    if (ev.type == NetEventType::LobbyUpdated) {
      g_screenDirty = true;
    } else if (ev.type == NetEventType::StartMatch) {
      startLinkedMatch(ev.ruleBits, ev.seed, ev.humanMask, ev.seat, ev.seatMap);
      return;
    } else if (ev.type == NetEventType::SnapDone) {
      applyRejoinSnapshot(ev);
      return;
    } else if (ev.type == NetEventType::ReturnTitle) {
      exitLinkedToTitle();
      return;
    }
  }

  // if a slave enters Link Lobby while a match is already running upstream,
  // periodically send RejoinReq until Head streams the live GameState snapshot.
  if (!g_net.isHead() && g_net.heardLiveMatchInLobby()) {
    if (g_slaveRejoinReqCooldown == 0u) {
      g_net.sendRejoinReq();
      g_slaveRejoinReqCooldown = 45u;
      g_screenDirty = true;
    } else {
      --g_slaveRejoinReqCooldown;
    }
  } else {
    g_slaveRejoinReqCooldown = 0u;
  }

  if (g_input.pressed(cps2::Button::B3)) {
    if (g_net.isHead()) {
      g_net.sendReturnTitle();
    }
    exitLinkedToTitle();
    playSfx(SFX_MOVE_ID);
    return;
  }

  if (g_net.isHead() &&
      (g_input.pressed(cps2::Button::B2) ||
       g_input.pressed(cps2::Button::Left) ||
       g_input.pressed(cps2::Button::Right))) {
    g_lobbyRandomSeats = !g_lobbyRandomSeats;
    const u8 newFlags =
        g_lobbyRandomSeats ? NetLink::kLobbyFlagRandomSeats : 0u;
    g_net.sendLobbyStatus(ruleBits, newFlags);
    playSfx(SFX_MOVE_ID);
    g_screenDirty = true;
    return;
  }

  if (g_net.isHead() && (g_input.pressed(cps2::Button::B1) ||
                         g_input.pressed(cps2::Button::Start))) {
    const u32 seed = g_vblankCount ^ 0x9e3779b9u;
    const u8 seatMap = g_lobbyRandomSeats ? buildRandomizedSeatMap(seed)
                                          : NetLink::kIdentitySeatMap;
    g_net.sendStartMatch(ruleBits, seed, seatMap);
    startLinkedMatch(ruleBits, seed, g_net.humanMask(), g_net.localSeat(),
                     seatMap);
  }
}

void updateRulesMenu() {
  const bool localPage = (g_rulesPage != 0u);
  const u8 itemCount = localPage ? kLocalRuleMenuItems : kRuleMenuItems;
  if (g_input.pressed(cps2::Button::Up)) {
    g_rulesCursor = (g_rulesCursor == 0u)
                        ? static_cast<u8>(itemCount - 1u)
                        : static_cast<u8>(g_rulesCursor - 1u);
    playSfx(SFX_MOVE_ID);
    g_screenDirty = true;
  } else if (g_input.pressed(cps2::Button::Down)) {
    g_rulesCursor = static_cast<u8>((g_rulesCursor + 1u) % itemCount);
    playSfx(SFX_MOVE_ID);
    g_screenDirty = true;
  } else if (g_input.pressed(cps2::Button::B2)) {
    g_rulesPage = localPage ? 0u : 1u;
    g_rulesCursor = 0u;
    g_rulesScroll = 0u;
    playSfx(SFX_MOVE_ID);
    g_screenDirty = true;
  } else if (g_input.pressed(cps2::Button::Left)) {
    if (localPage) {
      toggleLocalRuleMenuRow(g_rulesCursor, -1);
    } else {
      toggleRuleMenuRow(g_rulesCursor, -1);
    }
  } else if (g_input.pressed(cps2::Button::Right) ||
             g_input.pressed(cps2::Button::B1)) {
    if (localPage) {
      toggleLocalRuleMenuRow(g_rulesCursor, +1);
    } else {
      toggleRuleMenuRow(g_rulesCursor, +1);
    }
  } else if (g_input.pressed(cps2::Button::Start)) {
    saveRulesAndExit();
  } else if (g_input.pressed(cps2::Button::B3)) {
    g_screen = g_rulesReturnScreen;
    fillFeltBackground(g_screen != Screen::Table && g_screen != Screen::Title);
    g_screenDirty = true;
  }
}

} // namespace app
