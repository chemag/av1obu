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

// A class for parsing out a tile list OBU (`tile_list_obu()`, as defined in
// Section 5.12.1 of the AV1 spec, with its `tile_list_entry()` headers,
// Section 5.12.2), used by large scale tile decoding. The coded tile data
// of each entry is skipped, not parsed.
class Av1TileListParser {
 public:
  // Section 6.11.1: "It is a requirement of bitstream conformance that
  // tile_count_minus_1 is less than or equal to 511."
  static const uint32_t kMaxTileCount = 512;

  // The parsed state of the tile list OBU.
  struct TileListState {
    TileListState() = default;
    ~TileListState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    TileListState(const TileListState&) = delete;
    TileListState(TileListState&&) = delete;
    TileListState& operator=(const TileListState&) = delete;
    TileListState& operator=(TileListState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // contents
    uint32_t output_frame_width_in_tiles_minus_1 = 0;
    uint32_t output_frame_height_in_tiles_minus_1 = 0;
    uint32_t tile_count_minus_1 = 0;
    // tile_list_entry(), one value per entry
    std::vector<uint32_t> anchor_frame_idx;
    std::vector<uint32_t> anchor_tile_row;
    std::vector<uint32_t> anchor_tile_col;
    std::vector<uint32_t> tile_data_size_minus_1;
  };

  // Parse the tile list OBU from the supplied buffer.
  static std::unique_ptr<TileListState> ParseTileList(const uint8_t* data,
                                                      size_t length) noexcept;
  static std::unique_ptr<TileListState> ParseTileList(
      BitBuffer* bit_buffer) noexcept;
};

}  // namespace av1obu
