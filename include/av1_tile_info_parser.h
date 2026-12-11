/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>
#include <vector>

#include "av1_common.h"
#include "rtc_common.h"

namespace av1obu {

// A class for parsing out the tile info of a frame header (`tile_info()`,
// as defined in Section 5.9.15 of the AV1 spec).
class Av1TileInfoParser {
 public:
  // The parsed state of the tile info.
  struct TileInfoState {
    TileInfoState() = default;
    ~TileInfoState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    TileInfoState(const TileInfoState&) = delete;
    TileInfoState(TileInfoState&&) = delete;
    TileInfoState& operator=(const TileInfoState&) = delete;
    TileInfoState& operator=(TileInfoState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // input parameters
    uint32_t MiCols = 0;
    uint32_t MiRows = 0;
    uint32_t use_128x128_superblock = 0;

    // contents
    uint32_t uniform_tile_spacing_flag = 0;
    // increment_tile_cols_log2 and increment_tile_rows_log2 are folded
    // into TileColsLog2 and TileRowsLog2
    std::vector<uint32_t> width_in_sbs_minus_1;
    std::vector<uint32_t> height_in_sbs_minus_1;
    uint32_t context_update_tile_id = 0;
    uint32_t tile_size_bytes_minus_1 = 0;

    // derived values
    uint32_t sbCols = 0;
    uint32_t sbRows = 0;
    uint32_t sbShift = 0;
    uint32_t TileColsLog2 = 0;
    uint32_t TileRowsLog2 = 0;
    uint32_t TileCols = 0;
    uint32_t TileRows = 0;
    // MiColStarts[i] for i = 0..TileCols, MiRowStarts[i] for i = 0..TileRows
    std::vector<uint32_t> MiColStarts;
    std::vector<uint32_t> MiRowStarts;
    // only defined if TileColsLog2 > 0 or TileRowsLog2 > 0
    uint32_t TileSizeBytes = 0;

    // helper functions
    uint32_t GetNumTiles() const noexcept { return TileCols * TileRows; }
  };

  // Parse the tile info from the supplied buffer.
  static std::unique_ptr<TileInfoState> ParseTileInfo(
      const uint8_t* data, size_t length, uint32_t mi_cols, uint32_t mi_rows,
      uint32_t use_128x128_superblock) noexcept;
  static std::unique_ptr<TileInfoState> ParseTileInfo(
      BitBuffer* bit_buffer, uint32_t mi_cols, uint32_t mi_rows,
      uint32_t use_128x128_superblock) noexcept;
};

}  // namespace av1obu
