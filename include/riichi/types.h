#pragma once
#ifndef CPS2_RIICHI_TYPES_H
#define CPS2_RIICHI_TYPES_H

#include <stddef.h>
#include <stdint.h>

namespace riichi {

using u8 = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using i16 = int16_t;
using i32 = int32_t;

template <typename T, size_t N> struct Array {
  T elems[N]{};

  constexpr T &operator[](size_t i) { return elems[i]; }
  constexpr const T &operator[](size_t i) const { return elems[i]; }
  constexpr T *data() { return elems; }
  constexpr const T *data() const { return elems; }
  constexpr T *begin() { return elems; }
  constexpr T *end() { return elems + N; }
  constexpr const T *begin() const { return elems; }
  constexpr const T *end() const { return elems + N; }
  static constexpr size_t size() { return N; }
  constexpr void fill(const T &v) {
    for (size_t i = 0u; i < N; ++i) {
      elems[i] = v;
    }
  }
};

template <typename T> constexpr T minVal(T a, T b) {
  return (a < b) ? a : b;
}
template <typename T> constexpr T maxVal(T a, T b) {
  return (a > b) ? a : b;
}

template <typename T> void sortAscending(T *data, size_t count) {
  for (size_t i = 1u; i < count; ++i) {
    const T key = data[i];
    size_t j = i;
    while (j > 0u && data[j - 1u] > key) {
      data[j] = data[j - 1u];
      --j;
    }
    data[j] = key;
  }
}

// 34 tile kinds: 0..8 = 1m..9m, 9..17 = 1p..9p, 18..26 = 1s..9s,
// 27..30 = E/S/W/N, 31..33 = haku/hatsu/chun.
inline constexpr u8 kNumTileKinds = 34u;
inline constexpr u8 kNumTilesTotal = 136u;
inline constexpr u8 kDeadWallSize = 14u;
inline constexpr u8 kMaxKansPerHand = 4u;
inline constexpr u8 kNumPlayers = 4u;
inline constexpr u8 kMaxHandTiles = 14u;
inline constexpr u8 kMaxMelds = 4u;
inline constexpr u8 kMaxDiscardsPerPlayer = 25u;
inline constexpr u8 kInvalidTile = 0xffu;

// copy 0 of each 5 is the aka dora when RuleConfig::akaDora is on.
inline constexpr u8 kAka5mId = 4u * 4u;
inline constexpr u8 kAka5pId = 13u * 4u;
inline constexpr u8 kAka5sId = 22u * 4u;

enum class Suit : u8 {
  Man = 0u,
  Pin = 1u,
  Sou = 2u,
  Honor = 3u,
};

enum class Wind : u8 {
  East = 0u,
  South = 1u,
  West = 2u,
  North = 3u,
};

inline constexpr u8 kTile1m = 0u;
inline constexpr u8 kTile5m = 4u;
inline constexpr u8 kTile9m = 8u;
inline constexpr u8 kTile1p = 9u;
inline constexpr u8 kTile5p = 13u;
inline constexpr u8 kTile9p = 17u;
inline constexpr u8 kTile1s = 18u;
inline constexpr u8 kTile5s = 22u;
inline constexpr u8 kTile9s = 26u;
inline constexpr u8 kTileEast = 27u;
inline constexpr u8 kTileSouth = 28u;
inline constexpr u8 kTileWest = 29u;
inline constexpr u8 kTileNorth = 30u;
inline constexpr u8 kTileHaku = 31u;
inline constexpr u8 kTileHatsu = 32u;
inline constexpr u8 kTileChun = 33u;

constexpr u8 tileKind(u8 tileId) { return static_cast<u8>(tileId >> 2u); }
constexpr u8 tileCopy(u8 tileId) { return static_cast<u8>(tileId & 3u); }
constexpr u8 makeTileId(u8 kind, u8 copy = 0u) {
  return static_cast<u8>((static_cast<u32>(kind) << 2u) |
                         (static_cast<u32>(copy) & 3u));
}

constexpr bool isAkaDoraId(u8 tileId, bool akaEnabled) {
  return akaEnabled &&
         (tileId == kAka5mId || tileId == kAka5pId || tileId == kAka5sId);
}

constexpr Suit tileSuit(u8 kind) {
  if (kind < 9u) {
    return Suit::Man;
  }
  if (kind < 18u) {
    return Suit::Pin;
  }
  if (kind < 27u) {
    return Suit::Sou;
  }
  return Suit::Honor;
}

constexpr u8 tileSuitOffset(u8 kind) {
  if (kind < 9u) {
    return kind;
  }
  if (kind < 18u) {
    return static_cast<u8>(kind - 9u);
  }
  return static_cast<u8>(kind - 18u);
}

constexpr u8 tileNumber(u8 kind) {
  if (kind >= 27u) {
    return 0u;
  }
  return static_cast<u8>(tileSuitOffset(kind) + 1u);
}

constexpr bool isHonor(u8 kind) { return kind >= 27u; }
constexpr bool isWind(u8 kind) { return kind >= 27u && kind <= 30u; }
constexpr bool isDragon(u8 kind) { return kind >= 31u && kind <= 33u; }

constexpr bool isTerminal(u8 kind) {
  return kind == 0u || kind == 8u || kind == 9u || kind == 17u ||
         kind == 18u || kind == 26u;
}

constexpr bool isTerminalOrHonor(u8 kind) {
  return isHonor(kind) || isTerminal(kind);
}

constexpr bool isSimple(u8 kind) {
  return kind < 27u && !isTerminal(kind);
}

constexpr bool isGreenTile(u8 kind) {
  return kind == (kTile1s + 1u) || kind == (kTile1s + 2u) ||
         kind == (kTile1s + 3u) || kind == (kTile1s + 5u) ||
         kind == (kTile1s + 7u) || kind == kTileHatsu;
}

constexpr u8 windToTileKind(Wind w) {
  return static_cast<u8>(kTileEast + static_cast<u8>(w));
}

constexpr u8 doraFromIndicator(u8 indicatorKind) {
  if (indicatorKind < 27u) {
    if (indicatorKind == 8u) {
      return 0u;
    }
    if (indicatorKind == 17u) {
      return 9u;
    }
    if (indicatorKind == 26u) {
      return 18u;
    }
    return static_cast<u8>(indicatorKind + 1u);
  }
  if (indicatorKind <= kTileNorth) {
    return (indicatorKind == kTileNorth) ? kTileEast
                                         : static_cast<u8>(indicatorKind + 1u);
  }
  return (indicatorKind == kTileChun) ? kTileHaku
                                      : static_cast<u8>(indicatorKind + 1u);
}

using TileCounts = Array<u8, kNumTileKinds>;

enum class MeldType : u8 {
  Chii = 0u,
  Pon = 1u,
  Daiminkan = 2u,
  Kakan = 3u,
  Ankan = 4u,
};

struct Meld {
  MeldType type = MeldType::Chii;
  u8 baseKind = 0u; // lowest kind for chii, repeated kind for pon/kan
  Array<u8, 4> tiles = {{kInvalidTile, kInvalidTile, kInvalidTile,
                         kInvalidTile}};
  u8 tileCount = 0u;
  u8 calledTile = kInvalidTile;
  u8 fromRelative = 0u; // 0=self, 1=right, 2=across, 3=left

  constexpr bool isOpen() const { return type != MeldType::Ankan; }
  constexpr bool isKan() const {
    return type == MeldType::Daiminkan || type == MeldType::Kakan ||
           type == MeldType::Ankan;
  }
  constexpr bool isTripletOrKan() const { return type != MeldType::Chii; }
};

struct DiscardTile {
  u8 tileId = kInvalidTile;
  bool tsumogiri = false;
  bool riichiDeclare = false;
  bool called = false; // still counts for discard furiten
};

constexpr u8 nextSeat(u8 seat) { return static_cast<u8>((seat + 1u) & 3u); }
constexpr u8 prevSeat(u8 seat) { return static_cast<u8>((seat + 3u) & 3u); }
constexpr u8 relativeSeat(u8 observer, u8 other) {
  return static_cast<u8>((other + 4u - observer) & 3u);
}

} // namespace riichi

#endif // CPS2_RIICHI_TYPES_H
