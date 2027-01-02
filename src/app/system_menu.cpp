#include "app_state.h"
#include "voices.h"

namespace app {
namespace {

constexpr u8 kStandardYakuCount = 32u; // Yaku::Riichi .. Yaku::Chinitsu
constexpr u8 kTotalTrackedYaku = static_cast<u8>(Yaku::Count);
static_assert(kTotalTrackedYaku <= NvramSaveData::kYakuSlots,
              "NvramSaveData::yakuCounts too small for Yaku::Count");

u8 soundTestItemCount(u8 bank) {
  return (bank == 0u) ? kSoundTestCount : kVoiceCueCount;
}

const char *soundTestItemLabel(u8 bank, u8 idx) {
  if (bank == 0u) {
    return (idx < kSoundTestCount) ? kSoundTestEntries[idx].name : "";
  }
  return voiceCueLabel(idx);
}

void drawSoundTestRow(int left, int row, u8 bank, u8 idx, bool sel) {
  const u8 textPal = sel ? kPalGold : kPalWhite;
  const u8 codePal = sel ? kPalCyan : kPalMuted;
  cps2::Scroll1.print(left + 6, row, textPal, sel ? ">" : " ");
  char codeBuf[4]{static_cast<char>('0' + ((idx + 1u) / 10u)),
                  static_cast<char>('0' + ((idx + 1u) % 10u)), '\0', '\0'};
  cps2::Scroll1.print(left + 8, row, codePal, codeBuf);
  printPadded(left + 12, row, textPal, soundTestItemLabel(bank, idx), 26);
}

void drawYakuStatItem(int col, int row, u8 yIdx, bool isYakuman) {
  if (yIdx >= kTotalTrackedYaku) {
    return;
  }
  const u16 cnt = g_nvram.yakuCounts[yIdx];
  const bool hit = (cnt > 0u);
  u8 namePal = kPalMuted;
  u8 cntPal = kPalMuted;
  if (hit) {
    namePal = isYakuman ? kPalGold : kPalWhite;
    cntPal = isYakuman ? kPalGold : kPalGreen;
  }
  cps2::Scroll1.print(col, row, namePal,
                      riichi::yakuName(static_cast<Yaku>(yIdx)));
  if (!hit) {
    cps2::Scroll1.print(col + 16, row, kPalMuted, "--");
    return;
  }
  cps2::Scroll1.print(col + 16, row, cntPal, "x");
  printSigned(col + 17, row, cntPal, static_cast<i32>(cnt));
}

void drawBootCheckLine(int row, u8 minFrame, const char *label, bool ok,
                       const char *okText, const char *altText, u8 altPal) {
  if (g_bootCheckFrame < minFrame) {
    return;
  }
  const int L = cps2::kScr1Left;
  cps2::Scroll1.print(L + 7, row, kPalWhite, label);
  cps2::Scroll1.print(L + 21, row, kPalMuted, ".............");
  cps2::Scroll1.print(L + 35, row, ok ? kPalGreen : altPal,
                      ok ? okText : altText);
}

void finishBootCheckToTitle() {
  cps2::palette::set_backdrop(cps2::rgb(0x01, 0x05, 0x03));
  cps2::palette::commit();
  fillFeltBackground(false);
  g_screen = Screen::Title;
  g_screenDirty = true;
}

} // namespace

namespace {

bool s_resultTestUnlocked = false;
u8 s_konamiStep = 0u;

u8 systemMenuItemCount() {
  return s_resultTestUnlocked ? kSystemMenuItems
                              : static_cast<u8>(kSystemMenuItems - 1u);
}

bool feedSystemMenuKonamiCode() {
  if (s_resultTestUnlocked) {
    return false;
  }
  static constexpr cps2::Button kSeq[11] = {
      cps2::Button::Up,    cps2::Button::Up,    cps2::Button::Down,
      cps2::Button::Down,  cps2::Button::Left,  cps2::Button::Right,
      cps2::Button::Left,  cps2::Button::Right, cps2::Button::B4,
      cps2::Button::B5,    cps2::Button::Start,
  };
  static constexpr cps2::Button kWatched[11] = {
      cps2::Button::Up,   cps2::Button::Down, cps2::Button::Left,
      cps2::Button::Right, cps2::Button::B1,  cps2::Button::B2,
      cps2::Button::B3,   cps2::Button::B4,   cps2::Button::B5,
      cps2::Button::B6,   cps2::Button::Start,
  };

  cps2::Button pressedBtn = cps2::Button::Up;
  u8 pressedCount = 0u;
  for (u8 i = 0u; i < 11u; ++i) {
    if (g_input.pressed(kWatched[i])) {
      pressedBtn = kWatched[i];
      ++pressedCount;
    }
  }
  if (pressedCount == 0u) {
    return false;
  }
  if (pressedCount == 1u && pressedBtn == kSeq[s_konamiStep]) {
    ++s_konamiStep;
    if (s_konamiStep >= 11u) {
      s_konamiStep = 0u;
      s_resultTestUnlocked = true;
      return true;
    }
    return false;
  }
  if (pressedCount == 1u && pressedBtn == cps2::Button::Up) {
    s_konamiStep = (s_konamiStep >= 2u) ? 2u : 1u;
  } else {
    s_konamiStep = 0u;
  }
  return false;
}

} // namespace

void openSystemMenu(Screen returnTo) {
  resetCursorDas();
  g_sysMenuReturnScreen = returnTo;
  g_sysMenuCursor = 0u;
  s_resultTestUnlocked = false;
  s_konamiStep = 0u;
  g_screen = Screen::SystemMenu;
  fillFeltBackground(true);
  g_screenDirty = true;
}

void exitSystemMenu() {
  triggerHardwareReset();
}

void drawBootCheckScreen() {
  clearText();
  const int L = cps2::kScr1Left;
  const int T = cps2::kScr1Top;

  cps2::Scroll1.print(L + 14, T + 3, kPalGold, "RIICHI MAHJONG CPS2");
  cps2::Scroll1.print(L + 15, T + 5, kPalCyan, "CPS2 SYSTEM CHECK");

  drawBootCheckLine(T + 9, 0u, "PROGRAM ROM", true, "OK", "NG", kPalRed);
  drawBootCheckLine(T + 11, 8u, "WORK RAM", g_bootWorkRamOk, "OK", "NG",
                    kPalRed);
  drawBootCheckLine(T + 13, 16u, "GFX RAM", g_bootGfxRamOk, "OK", "NG",
                    kPalRed);
  drawBootCheckLine(T + 15, 24u, "EEPROM 93C46", g_bootNvramValid, "OK", "INIT",
                    kPalGold);
  drawBootCheckLine(T + 17, 34u, "QSOUND Z80", g_bootSoundOk, "OK", "WAIT",
                    kPalGold);
  drawBootCheckLine(T + 19, 42u, "COMM BOARD", cps2::comm::present(), "READY",
                    "NONE", kPalMuted);
  if (g_bootCheckFrame >= 48u) {
    cps2::Scroll1.print(L + 15, T + 22, kPalGreen, "All checks passed");
  }
  cps2::Scroll1.print(L + 11, T + 25, kPalMuted,
                      "Press Test for System Menu");
}

void updateBootCheckScreen() {
  if (!g_bootSoundOk && cps2::sound::read_shared(0x0000u) == 0u) {
    g_bootSoundOk = true;
    if (g_bootCheckFrame >= 34u) {
      g_screenDirty = true;
    }
  }
  if (g_bootCheckFrame < 72u) {
    ++g_bootCheckFrame;
    if (g_bootCheckFrame == 8u || g_bootCheckFrame == 16u ||
        g_bootCheckFrame == 24u || g_bootCheckFrame == 34u ||
        g_bootCheckFrame == 42u || g_bootCheckFrame == 48u) {
      g_screenDirty = true;
    }
  }
  const bool skip = (g_bootCheckFrame >= 48u) &&
                    (g_input.pressed(cps2::Button::B1) ||
                     g_input.pressed(cps2::Button::Start));
  if (g_bootCheckFrame >= 72u || skip) {
    finishBootCheckToTitle();
  }
}

void drawSystemMenu() {
  const int L = cps2::kScr1Left;
  const int T = cps2::kScr1Top;
  if (g_scroll1Screen != Screen::SystemMenu) {
    clearText();
    cps2::Scroll1.print(L + 18, T + 3, kPalGold, "SYSTEM MENU");
    cps2::Scroll1.print(L + 8, T + 23, kPalMuted,
                        "U/D: Select   B1/Start: Enter");
    cps2::Scroll1.print(L + 11, T + 25, kPalMuted, "B3 / Test: Save & Exit");
  }

  static constexpr const char *kLockedItems[6] = {
      "1. Sound Test",
      "2. Game Rules / Configuration",
      "3. Yaku Tracker",
      "4. Input Test",
      "5. Tile Viewer",
      "6. Save and Exit",
  };
  static constexpr const char *kUnlockedItems[kSystemMenuItems] = {
      "1. Sound Test",
      "2. Game Rules / Configuration",
      "3. Yaku Tracker",
      "4. Input Test",
      "5. Tile Viewer",
      "6. Result Test",
      "7. Save and Exit",
  };
  const u8 itemCount = systemMenuItemCount();
  const char *const *items =
      s_resultTestUnlocked ? kUnlockedItems : kLockedItems;
  for (u8 i = 0u; i < itemCount; ++i) {
    const bool sel = (i == g_sysMenuCursor);
    const int row = T + 7 + static_cast<int>(i) * 2;
    cps2::Scroll1.print(L + 9, row, sel ? kPalGold : kPalWhite,
                        sel ? ">" : " ");
    printPadded(L + 11, row, sel ? kPalGold : kPalWhite, items[i], 30);
  }
}

void updateSystemMenu() {
  if (feedSystemMenuKonamiCode()) {
    g_sysMenuCursor = 5u;
    playSfx(SFX_DORA_ID);
    g_screenDirty = true;
    return;
  }

  const u8 itemCount = systemMenuItemCount();
  if (g_input.pressed(cps2::Button::Up)) {
    g_sysMenuCursor = (g_sysMenuCursor == 0u)
                          ? static_cast<u8>(itemCount - 1u)
                          : static_cast<u8>(g_sysMenuCursor - 1u);
    playSfx(SFX_MOVE_ID);
    g_screenDirty = true;
  } else if (g_input.pressed(cps2::Button::Down)) {
    g_sysMenuCursor = static_cast<u8>((g_sysMenuCursor + 1u) % itemCount);
    playSfx(SFX_MOVE_ID);
    g_screenDirty = true;
  } else if (g_input.pressed(cps2::Button::B1) ||
             g_input.pressed(cps2::Button::Start)) {
    playSfx(SFX_MOVE_ID);
    if (g_sysMenuCursor == 0u) {
      g_soundTestLastBank = 0xffu;
      g_soundTestLastPlayed = 0xffu;
      g_soundTestScroll = 0u;
      g_screen = Screen::SoundTest;
      g_screenDirty = true;
    } else if (g_sysMenuCursor == 1u) {
      openRulesMenu(Screen::SystemMenu);
    } else if (g_sysMenuCursor == 2u) {
      g_yakuStatsPage = 0u;
      g_screen = Screen::YakuStats;
      g_screenDirty = true;
    } else if (g_sysMenuCursor == 3u) {
      g_inputTestPrevHeld = 0xffffu;
      g_inputTestPrevSys = 0xffu;
      g_screen = Screen::InputTest;
      g_screenDirty = true;
    } else if (g_sysMenuCursor == 4u) {
      g_tileViewBlueBack = g_blueTileBack;
      loadTilePalettes(g_tileViewBlueBack);
      g_screen = Screen::TileViewer;
      g_screenDirty = true;
    } else if (s_resultTestUnlocked && g_sysMenuCursor == 5u) {
      openResultTest();
    } else {
      exitSystemMenu();
    }
  } else if (g_input.pressed(cps2::Button::B3)) {
    playSfx(SFX_CANCEL_ID);
    exitSystemMenu();
  }
}

void drawYakuStats() {
  clearText();
  const int L = cps2::kScr1Left;
  const int T = cps2::kScr1Top;
  const bool ykmPage = (g_yakuStatsPage != 0u);

  u8 found = 0u;
  for (u8 i = 0u; i < kTotalTrackedYaku; ++i) {
    if (g_nvram.yakuCounts[i] > 0u) {
      ++found;
    }
  }

  cps2::Scroll1.print(L + 2, T + 1, kPalGold,
                      ykmPage ? "YAKU TRACKER: YAKUMAN"
                              : "YAKU TRACKER: STANDARD");
  cps2::Scroll1.print(L + 33, T + 1, kPalMuted, "Found:");
  printSigned(L + 40, T + 1, found == kTotalTrackedYaku ? kPalGold : kPalGreen,
              static_cast<i32>(found));
  const int slashCol = (found >= 10u) ? (L + 42) : (L + 41);
  cps2::Scroll1.print(slashCol, T + 1, kPalMuted, "/");
  printSigned(slashCol + 1, T + 1, kPalMuted,
              static_cast<i32>(kTotalTrackedYaku));

  cps2::Scroll1.print(L + 2, T + 3, kPalMuted, "Games:");
  printSigned(L + 8, T + 3, kPalWhite, static_cast<i32>(g_nvram.gamesPlayed));
  cps2::Scroll1.print(L + 14, T + 3, kPalMuted, "1st:");
  printSigned(L + 18, T + 3, kPalWhite, static_cast<i32>(g_nvram.firstPlaces));
  cps2::Scroll1.print(L + 24, T + 3, kPalMuted, "Agari:");
  printSigned(L + 30, T + 3, kPalWhite, static_cast<i32>(g_nvram.handsWon));
  cps2::Scroll1.print(L + 36, T + 3, kPalMuted, "Ykm:");
  printSigned(L + 40, T + 3, kPalGold, static_cast<i32>(g_nvram.yakumanCount));

  const u8 startIdx = ykmPage ? kStandardYakuCount : 0u;
  const u8 endIdx = ykmPage ? kTotalTrackedYaku : kStandardYakuCount;
  const u8 count = static_cast<u8>(endIdx - startIdx);
  const u8 rowsPerCol = static_cast<u8>((count + 1u) / 2u);
  for (u8 i = 0u; i < count; ++i) {
    const int col = (i < rowsPerCol) ? (L + 2) : (L + 25);
    const int row = T + 5 + static_cast<int>(i % rowsPerCol);
    drawYakuStatItem(col, row, static_cast<u8>(startIdx + i), ykmPage);
  }

  cps2::Scroll1.print(L + 7, T + 25, kPalMuted,
                      ykmPage ? "L/R: Page (2/2)   B3: System Menu"
                              : "L/R: Page (1/2)   B3: System Menu");
}

void updateYakuStats() {
  if (g_input.pressed(cps2::Button::Left) ||
      g_input.pressed(cps2::Button::Right) ||
      g_input.pressed(cps2::Button::B2)) {
    g_yakuStatsPage = (g_yakuStatsPage == 0u) ? 1u : 0u;
    playSfx(SFX_MOVE_ID);
    g_screenDirty = true;
    return;
  }
  if (g_input.pressed(cps2::Button::B3) ||
      g_input.pressed(cps2::Button::Start)) {
    playSfx(SFX_CANCEL_ID);
    g_screen = Screen::SystemMenu;
    g_screenDirty = true;
  }
}

void drawSoundTest() {
  const int L = cps2::kScr1Left;
  const int T = cps2::kScr1Top;
  if (g_scroll1Screen != Screen::SoundTest) {
    clearText();
    cps2::Scroll1.print(L + 19, T + 1, kPalGold, "SOUND TEST");
    cps2::Scroll1.print(L + 6, T + 2, kPalCyan, "<");
    cps2::Scroll1.print(L + 34, T + 2, kPalCyan, ">");
    cps2::Scroll1.print(L + 3, T + 25, kPalMuted,
                        "L/R:Bank  U/D:Select  B1:Play  B3:Back");
  }

  const char *bankTitle =
      (g_soundTestBank == 0u)
          ? "Table SFX (22)"
          : voiceSeatCharacterName(static_cast<u8>(g_soundTestBank - 1u));
  printPadded(L + 8, T + 2, kPalCyan, bankTitle, 25);

  const u8 itemCount = soundTestItemCount(g_soundTestBank);
  constexpr u8 kVisibleRows = 16u;
  if (g_soundTestCursor >= itemCount) {
    g_soundTestCursor = 0u;
  }
  if (g_soundTestCursor < g_soundTestScroll) {
    g_soundTestScroll = g_soundTestCursor;
  } else if (g_soundTestCursor >=
             static_cast<u8>(g_soundTestScroll + kVisibleRows)) {
    g_soundTestScroll = static_cast<u8>(g_soundTestCursor - kVisibleRows + 1u);
  }

  for (u8 r = 0u; r < kVisibleRows; ++r) {
    const u8 i = static_cast<u8>(g_soundTestScroll + r);
    const int row = T + 4 + static_cast<int>(r);
    if (i >= itemCount) {
      clearScroll1Span(L + 6, row, 32);
      continue;
    }
    drawSoundTestRow(L, row, g_soundTestBank, i, i == g_soundTestCursor);
  }

  if (g_soundTestLastBank < kSoundTestBankCount &&
      g_soundTestLastPlayed < soundTestItemCount(g_soundTestLastBank)) {
    cps2::Scroll1.print(L + 6, T + 22, kPalMuted, "Playing:");
    printPadded(L + 15, T + 22, kPalGreen,
                soundTestItemLabel(g_soundTestLastBank, g_soundTestLastPlayed),
                26);
  }
}

void updateSoundTest() {
  const u8 itemCount =
      (g_soundTestBank == 0u) ? kSoundTestCount : kVoiceCueCount;
  if (g_input.pressed(cps2::Button::Left)) {
    g_soundTestBank = (g_soundTestBank == 0u)
                          ? static_cast<u8>(kSoundTestBankCount - 1u)
                          : static_cast<u8>(g_soundTestBank - 1u);
    g_soundTestCursor = 0u;
    g_soundTestScroll = 0u;
    playSfx(SFX_MOVE_ID);
    g_screenDirty = true;
  } else if (g_input.pressed(cps2::Button::Right)) {
    g_soundTestBank =
        static_cast<u8>((g_soundTestBank + 1u) % kSoundTestBankCount);
    g_soundTestCursor = 0u;
    g_soundTestScroll = 0u;
    playSfx(SFX_MOVE_ID);
    g_screenDirty = true;
  } else if (g_input.pressed(cps2::Button::Up)) {
    g_soundTestCursor = (g_soundTestCursor == 0u)
                            ? static_cast<u8>(itemCount - 1u)
                            : static_cast<u8>(g_soundTestCursor - 1u);
    g_screenDirty = true;
  } else if (g_input.pressed(cps2::Button::Down)) {
    g_soundTestCursor = static_cast<u8>((g_soundTestCursor + 1u) % itemCount);
    g_screenDirty = true;
  } else if (g_input.pressed(cps2::Button::B1) ||
             g_input.pressed(cps2::Button::Start)) {
    if (g_soundTestBank == 0u) {
      playSfx(kSoundTestEntries[g_soundTestCursor].sfxId);
    } else {
      playSeatVoice(static_cast<u8>(g_soundTestBank - 1u),
                    static_cast<VoiceCue>(g_soundTestCursor));
    }
    g_soundTestLastBank = g_soundTestBank;
    g_soundTestLastPlayed = g_soundTestCursor;
    g_screenDirty = true;
  } else if (g_input.pressed(cps2::Button::B3)) {
    playSfx(SFX_CANCEL_ID);
    g_screen = Screen::SystemMenu;
    g_screenDirty = true;
  }
}

void drawInputTest() {
  const int L = cps2::kScr1Left;
  const int T = cps2::kScr1Top;
  const bool firstDraw = (g_scroll1Screen != Screen::InputTest);
  if (firstDraw) {
    clearText();
    cps2::Scroll1.print(L + 19, T + 2, kPalGold, "INPUT TEST");
    cps2::Scroll1.print(L + 8, T + 24, kPalMuted,
                        "Press 1P Start + B3 or Test to exit");
  }

  struct Row {
    const char *label;
    bool on;
  };
  const Row rows[] = {
      {"Up", g_input.held(cps2::Button::Up)},
      {"Down", g_input.held(cps2::Button::Down)},
      {"Left", g_input.held(cps2::Button::Left)},
      {"Right", g_input.held(cps2::Button::Right)},
      {"Button 1", g_input.held(cps2::Button::B1)},
      {"Button 2", g_input.held(cps2::Button::B2)},
      {"Button 3", g_input.held(cps2::Button::B3)},
      {"Button 4", g_input.held(cps2::Button::B4)},
      {"Button 5", g_input.held(cps2::Button::B5)},
      {"Button 6", g_input.held(cps2::Button::B6)},
      {"1P Start", g_input.held(cps2::Button::Start)},
      {"1P Coin", g_input.held(cps2::Button::Coin)},
      {"Test Sw", g_input.sys_held(cps2::SysButton::Test)},
      {"Service", g_input.sys_held(cps2::SysButton::Service)},
  };
  constexpr u8 kRows = static_cast<u8>(sizeof(rows) / sizeof(rows[0]));
  for (u8 i = 0u; i < kRows; ++i) {
    const int col = (i < 7u) ? (L + 5) : (L + 26);
    const int row = T + 6 + static_cast<int>(i % 7u) * 2;
    if (firstDraw) {
      cps2::Scroll1.print(col, row, kPalWhite, rows[i].label);
    }
    cps2::Scroll1.print(col + 10, row, rows[i].on ? kPalGreen : kPalMuted,
                        rows[i].on ? "ON " : "Off");
  }
}

void updateInputTest() {
  if (g_input.held(cps2::Button::Start) && g_input.held(cps2::Button::B3)) {
    playSfx(SFX_MOVE_ID);
    g_screen = Screen::SystemMenu;
    g_screenDirty = true;
    return;
  }
  const u16 heldNow = g_input.held_mask(0);
  const u8 sysNow = static_cast<u8>(
      (g_input.sys_held(cps2::SysButton::Test) ? 1u : 0u) |
      (g_input.sys_held(cps2::SysButton::Service) ? 2u : 0u));
  if (heldNow != g_inputTestPrevHeld || sysNow != g_inputTestPrevSys) {
    g_inputTestPrevHeld = heldNow;
    g_inputTestPrevSys = sysNow;
    g_screenDirty = true;
  }
}

void drawTileViewer() {
  const int L = cps2::kScr1Left;
  const int T = cps2::kScr1Top;
  if (g_scroll1Screen != Screen::TileViewer) {
    clearText();
    cps2::Scroll1.print(L + 18, T + 1, kPalGold, "TILE VIEWER");
    cps2::Scroll1.print(L + 1, T + 2, kPalCyan, "<");
    cps2::Scroll1.print(L + 17, T + 2, kPalCyan, ">");
    cps2::Scroll1.print(L + 19, T + 2, kPalMuted, "Pal:");
    cps2::Scroll1.print(L + 30, T + 2, kPalMuted, "Bk:");
    cps2::Scroll1.print(L + 37, T + 2, kPalMuted, "Dora:");
    cps2::Scroll1.print(L + 2, T + 6, kPalMuted, "Man");
    cps2::Scroll1.print(L + 2, T + 11, kPalMuted, "Pin");
    cps2::Scroll1.print(L + 2, T + 16, kPalMuted, "Sou");
    cps2::Scroll1.print(L + 2, T + 21, kPalMuted, "Hon");
    cps2::Scroll1.print(L + 4, T + 26, kPalMuted,
                        "L/R:Size U/D:Pal B1:Back B2:Dora B3:Exit");
  }

  static constexpr const char *kModes[5] = {
      "Hand 24x32",
      "Pond Up 15x20",
      "Pond Rot 20x15",
      "Small Up 14x16",
      "Small Rot 16x12",
  };
  static constexpr const char *kPals[4] = {
      "Normal",
      "Dimmed",
      "Tsumo",
      "Hilite",
  };

  const u8 mode = (g_tileViewMode < 5u) ? g_tileViewMode : 0u;
  const u8 pal = (g_tileViewPal < 4u) ? g_tileViewPal : 0u;

  printPadded(L + 2, T + 2, kPalCyan, kModes[mode], 15);
  printPadded(L + 23, T + 2, kPalWhite, kPals[pal], 6);
  cps2::Scroll1.print(L + 33, T + 2,
                      g_tileViewBlueBack ? kPalCyan : kPalGold,
                      g_tileViewBlueBack ? "Blu" : "Yel");
  cps2::Scroll1.print(L + 42, T + 2, g_tileViewDora ? kPalGreen : kPalMuted,
                      g_tileViewDora ? "On " : "Off");
}

void updateTileViewer() {
  if (g_input.pressed(cps2::Button::Left)) {
    g_tileViewMode = (g_tileViewMode == 0u)
                         ? 4u
                         : static_cast<u8>(g_tileViewMode - 1u);
    playSfx(SFX_MOVE_ID);
    g_screenDirty = true;
  } else if (g_input.pressed(cps2::Button::Right)) {
    g_tileViewMode = static_cast<u8>((g_tileViewMode + 1u) % 5u);
    playSfx(SFX_MOVE_ID);
    g_screenDirty = true;
  } else if (g_input.pressed(cps2::Button::Up)) {
    g_tileViewPal = (g_tileViewPal == 0u) ? 3u
                                          : static_cast<u8>(g_tileViewPal - 1u);
    playSfx(SFX_MOVE_ID);
    g_screenDirty = true;
  } else if (g_input.pressed(cps2::Button::Down)) {
    g_tileViewPal = static_cast<u8>((g_tileViewPal + 1u) % 4u);
    playSfx(SFX_MOVE_ID);
    g_screenDirty = true;
  } else if (g_input.pressed(cps2::Button::B1)) {
    g_tileViewBlueBack = !g_tileViewBlueBack;
    loadTilePalettes(g_tileViewBlueBack);
    playSfx(SFX_CLACK_ID);
    g_screenDirty = true;
  } else if (g_input.pressed(cps2::Button::B2)) {
    g_tileViewDora = !g_tileViewDora;
    playSfx(SFX_DORA_ID);
    g_screenDirty = true;
  } else if (g_input.pressed(cps2::Button::B3)) {
    loadTilePalettes(g_blueTileBack);
    playSfx(SFX_CANCEL_ID);
    g_screen = Screen::SystemMenu;
    g_screenDirty = true;
    return;
  }
  if (g_tileViewDora && advanceDoraAnimStep()) {
    g_spritesDirty = true;
  }
}

} // namespace app
