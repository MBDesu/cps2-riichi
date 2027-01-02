# cps2-riichi

Riichi Mahjong for CPS2, built with [`cps2-sdk`](https://github.com/MBDesu/cps2-sdk). Supports 1P vs AI or 2-4 players over the CPS2 comm board.

## Build

Needs `cps2-sdk` (with `cps2_packer` already built), `m68k-elf-g++`, `vasmm68k_mot`, and CMake.

```sh
cmake -S . -B build
cmake --build build
```

Expects `cps2-sdk` next to this repo (`../cps2-sdk/sdk`). If it's somewhere else, pass `-DCPS2_SDK_DIR=/path/to/cps2-sdk/sdk` or set `CPS2_SDK_DIR`.

Output lands in `build/cps2_riichi.zip` and `build/cps2_riichi.mra`.

## Controls

- `Left` / `Right`: move cursor, pick call option
- `B1`: discard / confirm
- `B2`: tsumo (when winning) or tsumogiri / pass / back
- `B3`: riichi (or randomize seats in link lobby)
- `B4`: ankan / kakan
- `B5`: kyuushuu kyuuhai
- `Start`: yaku guide
- `Test`: test menu (sound test, rules, input test, tile viewer)

Rules (Tenhou, Mahjong Soul, WRC, EMA presets plus individual toggles) are in the test menu and save to NVRAM.

## Audio packs

Only basic synth SFX (`assets/sfx_fallback/`) are checked in. You can drop your own WAVs locally without committing them (both folders are gitignored):

- `assets/sfx_pack/` - same filenames as `assets/sfx_fallback/` to replace any sound effect
- `assets/voices/{e,s,w,n}/` - 12,019 Hz mono 16-bit PCM WAVs for each starting seat, named after `RIICHI_VOICE_CUES` in `CMakeLists.txt`

Use `-DRIICHI_USE_VOICES=OFF` or `-DRIICHI_USE_SFX_PACK=OFF` if you want to ignore local packs during a build.

<p align="center">
  <img src="assets/title.png" alt="Title screen"><br><br>
  <img src="assets/rules.png" alt="Rules menu"><br><br>
  <img src="assets/gameplay.png" alt="Gameplay">
  <img src="assets/score.png" alt="Score screen">
</p>
