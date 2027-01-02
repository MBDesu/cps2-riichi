#pragma once
#ifndef CPS2_RIICHI_SHANTEN_H
#define CPS2_RIICHI_SHANTEN_H

#include "riichi/types.h"

namespace riichi {

using WaitMask = uint64_t;

inline constexpr WaitMask kAllOrphansMask =
    (WaitMask{1u} << kTile1m) | (WaitMask{1u} << kTile9m) |
    (WaitMask{1u} << kTile1p) | (WaitMask{1u} << kTile9p) |
    (WaitMask{1u} << kTile1s) | (WaitMask{1u} << kTile9s) |
    (WaitMask{1u} << kTileEast) | (WaitMask{1u} << kTileSouth) |
    (WaitMask{1u} << kTileWest) | (WaitMask{1u} << kTileNorth) |
    (WaitMask{1u} << kTileHaku) | (WaitMask{1u} << kTileHatsu) |
    (WaitMask{1u} << kTileChun);

constexpr bool waitMaskHas(WaitMask mask, u8 kind) {
  return kind < kNumTileKinds &&
         ((mask >> static_cast<unsigned>(kind)) & WaitMask{1u}) != 0u;
}

bool isCompleteStandard(const TileCounts &closed, u8 meldCount);
bool isCompleteChiitoitsu(const TileCounts &closed, u8 meldCount,
                          bool kansaiChiitoi = false);
bool isCompleteKokushi(const TileCounts &closed, u8 meldCount);
bool isCompleteHand(const TileCounts &closed, u8 meldCount,
                    bool kansaiChiitoi = false);

// -1 = complete, 0 = tenpai
int shantenStandard(const TileCounts &closed, u8 meldCount);
int shantenChiitoitsu(const TileCounts &closed, u8 meldCount,
                      bool kansaiChiitoi = false);
int shantenKokushi(const TileCounts &closed, u8 meldCount);

// excludes kinds where ownedCounts[k] >= 4 (no 5th tile wait; karaten still counts).
WaitMask computeWaitMask(const TileCounts &closed, u8 meldCount,
                         const TileCounts &ownedCounts,
                         bool kansaiChiitoi = false);
WaitMask computeWaitMask(const TileCounts &closed, u8 meldCount);

int computeShanten(const TileCounts &closed, u8 meldCount,
                   const TileCounts &ownedCounts,
                   bool kansaiChiitoi = false);
int computeShanten(const TileCounts &closed, u8 meldCount);

u8 computeUkeire(const TileCounts &closed, u8 meldCount,
                 const TileCounts &ownedCounts,
                 const TileCounts &visibleCounts,
                 WaitMask *outAcceptMask = nullptr,
                 bool kansaiChiitoi = false);

} // namespace riichi

#endif // CPS2_RIICHI_SHANTEN_H
