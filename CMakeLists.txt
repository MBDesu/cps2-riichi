cmake_minimum_required(VERSION 3.20)

if(DEFINED ENV{CPS2_SDK_DIR} AND NOT "$ENV{CPS2_SDK_DIR}" STREQUAL "")
    set(_default_cps2_sdk_dir "$ENV{CPS2_SDK_DIR}")
else()
    get_filename_component(_default_cps2_sdk_dir "${CMAKE_CURRENT_LIST_DIR}/../cps2-sdk/sdk" ABSOLUTE)
endif()
set(CPS2_SDK_DIR "${_default_cps2_sdk_dir}" CACHE PATH "Path to cps2-sdk/sdk")
if(NOT EXISTS "${CPS2_SDK_DIR}/CMakeLists.txt")
    message(FATAL_ERROR
        "cps2-sdk not found at '${CPS2_SDK_DIR}'. "
        "Clone cps2-sdk beside this repo or pass -DCPS2_SDK_DIR=/path/to/cps2-sdk/sdk "
        "(or set the CPS2_SDK_DIR environment variable).")
endif()

if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE "${CPS2_SDK_DIR}/cmake/m68k-toolchain.cmake")
endif()

project(cps2_riichi LANGUAGES C CXX ASM)

option(CPS2_ENCRYPT "Encrypt output program ROM and generate .key" OFF)
option(RIICHI_USE_VOICES "Include optional character voice pack from assets/voices/ if present" ON)
option(RIICHI_USE_SFX_PACK "Prefer optional custom SFX pack from assets/sfx_pack/ if present" ON)

set(CPS2_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
add_subdirectory("${CPS2_SDK_DIR}" sdk_build)

set(RIICHI_SFX_NAMES
    SFX_CLACK:sfx_clack.wav
    SFX_MOVE:sfx_move.wav
    SFX_SHUFFLE:sfx_shuffle.wav
    SFX_RIICHI_BET:sfx_riichi_bet.wav
    SFX_RIICHI:sfx_riichi.wav
    SFX_MELD_PLACE:sfx_meld_place.wav
    SFX_KAN:sfx_kan.wav
    SFX_DORA:sfx_dora.wav
    SFX_YAKU_POP:sfx_yaku_pop.wav
    SFX_WIN:sfx_win.wav
    SFX_MANGAN:sfx_mangan.wav
    SFX_BAIMAN:sfx_baiman.wav
    SFX_YAKUMAN:sfx_yakuman.wav
    SFX_RON:sfx_ron.wav
    SFX_TSUMO:sfx_tsumo.wav
    SFX_SHOWTILE:sfx_showtile.wav
    SFX_CALL:sfx_call.wav
    SFX_CANCEL:sfx_cancel.wav
    SFX_COUNTDOWN:sfx_countdown.wav
    SFX_DRAW:sfx_draw.wav
    SFX_RANK1:sfx_rank1.wav
    SFX_RANK234:sfx_rank234.wav
)

set(RIICHI_SFX_LIST)
foreach(entry IN LISTS RIICHI_SFX_NAMES)
    string(REPLACE ":" ";" pair "${entry}")
    list(GET pair 0 sym)
    list(GET pair 1 fname)
    if(RIICHI_USE_SFX_PACK AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets/sfx_pack/${fname}")
        list(APPEND RIICHI_SFX_LIST "${sym}:assets/sfx_pack/${fname}")
    else()
        list(APPEND RIICHI_SFX_LIST "${sym}:assets/sfx_fallback/${fname}")
    endif()
endforeach()

set(RIICHI_VOICE_CUES
    act_chii act_pon act_kan act_riichi act_double_riichi act_ron act_tsumo
    yaku_riichi yaku_double_riichi yaku_ippatsu yaku_tsumo yaku_tanyao
    yaku_pinfu yaku_iipeikou yaku_rinshan yaku_chankan yaku_haitei yaku_houtei
    yaku_east yaku_south yaku_west yaku_north
    yaku_east_repeat yaku_south_repeat yaku_west_repeat yaku_north_repeat
    yaku_haku yaku_hatsu yaku_chun
    yaku_chiitoitsu yaku_sanshoku_doujun yaku_ikkitsuukan yaku_chanta
    yaku_toitoi yaku_sanankou yaku_sanshoku_doukou yaku_sankantsu
    yaku_shousangen yaku_honroutou yaku_ryanpeikou yaku_junchan
    yaku_honitsu yaku_chinitsu yaku_nagashi_mangan
    yaku_tenhou yaku_chiihou yaku_kokushi yaku_kokushi13
    yaku_suuankou yaku_suuankou_tanki yaku_daisangen
    yaku_shousuushii yaku_daisuushii yaku_tsuuiisou yaku_chinroutou
    yaku_ryuuiisou yaku_chuuren yaku_junsei_chuuren yaku_suukantsu
    dora_1 dora_2 dora_3 dora_4 dora_5 dora_6 dora_7 dora_8 dora_9
    dora_10 dora_11 dora_12 dora_lots
    lim_mangan lim_haneman lim_baiman lim_sanbaiman lim_kazoe_yakuman
    lim_yakuman lim_double_yakuman lim_triple_yakuman lim_quad_yakuman
    lim_quint_yakuman lim_sext_yakuman
    draw_tenpai draw_noten
    abort_four_kan abort_four_riichi abort_four_wind abort_nine_terms
)

set(RIICHI_HAS_VOICES 0)
if(RIICHI_USE_VOICES AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets/voices/e/act_chii.wav")
    set(RIICHI_HAS_VOICES 1)
    foreach(seat_tag IN ITEMS e s w n)
        string(TOUPPER "${seat_tag}" seat_upper)
        foreach(cue IN LISTS RIICHI_VOICE_CUES)
            string(TOUPPER "${cue}" cue_upper)
            list(APPEND RIICHI_SFX_LIST
                "VO_${seat_upper}_${cue_upper}:assets/voices/${seat_tag}/${cue}.wav"
            )
        endforeach()
    endforeach()
endif()

cps2_add_homebrew(cps2_riichi
    NAME         riichi
    MRA_NAME     "Riichi Mahjong CPS2"
    NO_BUILTIN_FONT
    INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/include"
    COMPILE_OPTIONS -O2 -fno-exceptions -fno-rtti -DRIICHI_HAS_VOICES=${RIICHI_HAS_VOICES}
    SPRITES      "TILES:assets/tiles.png:16"
    TILES
        "FONT:assets/font.png:8"
        "FELT:assets/felt.png:32"
        "WAGARA:assets/wagara.png:32"
        "COMPASS:assets/compass.png:16"
        "RESULT_BG:assets/result_bg.png:16"
    SFX
        ${RIICHI_SFX_LIST}
    SOURCES
        src/main.cpp
        src/app/menus.cpp
        src/app/system_menu.cpp
        src/app/voices.cpp
        src/app/yaku_help.cpp
        src/app/table_ui.cpp
        src/app/result_chrome.cpp
        src/app/result_test.cpp
        src/app/result_ui.cpp
        src/app/table_sprites.cpp
        src/app/table_overlays.cpp
        src/app/table_input.cpp
        src/app/table_logic.cpp
        src/riichi/rules.cpp
        src/riichi/shanten.cpp
        src/riichi/hand_eval.cpp
        src/riichi/hand_eval_score.cpp
        src/riichi/game_state.cpp
        src/riichi/game_state_actions.cpp
        src/riichi/ai.cpp
        src/riichi/net_link.cpp
)
