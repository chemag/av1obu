/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>
#include <vector>

#include "av1_common.h"
#include "av1_frame_header_parser.h"
#include "rtc_common.h"

namespace av1obu {

class Av1BitstreamParserState;

// A class for parsing out the header of a tile group OBU
// (`tile_group_obu()`, as defined in Section 5.11.1 of the AV1 spec): the
// tile range, and the size of each tile. The tile data (`decode_tile()`)
// is not parsed, in the same way that h264nal and h265nal do not parse
// slice data.
class Av1TileGroupParser {
 public:
  // The parsed state of the tile group.
  struct TileGroupState {
    TileGroupState() = default;
    ~TileGroupState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    TileGroupState(const TileGroupState&) = delete;
    TileGroupState(TileGroupState&&) = delete;
    TileGroupState& operator=(const TileGroupState&) = delete;
    TileGroupState& operator=(TileGroupState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // input parameters (from the frame header tile_info())
    uint32_t NumTiles = 0;
    uint32_t TileColsLog2 = 0;
    uint32_t TileRowsLog2 = 0;
    uint32_t TileSizeBytes = 0;

    // contents
    uint32_t tile_start_and_end_present_flag = 0;
    uint32_t tg_start = 0;
    uint32_t tg_end = 0;
    // tile_size_minus_1, for each tile but the last one of the group
    std::vector<uint64_t> tile_size_minus_1;

    // derived values
    // the tile size (bytes of tile data) of each tile of the group,
    // tg_start..tg_end
    std::vector<uint64_t> tile_size;
    // bytes before the first tile size (the header, byte-aligned)
    size_t header_size = 0;
  };

  // Parse the tile group from the supplied buffer, which holds the rest of
  // the OBU payload (sz in the spec). The bitstream parser state (which
  // can be nullptr) is checked and updated: tg_start must be the next
  // tile (TileNum), and the last tile group of a frame resets
  // SeenFrameHeader (Section 5.11.1).
  static std::unique_ptr<TileGroupState> ParseTileGroup(
      const uint8_t* data, size_t length,
      const Av1FrameHeaderParser::FrameHeaderState* frame_header,
      Av1BitstreamParserState* bitstream_parser_state) noexcept;
  static std::unique_ptr<TileGroupState> ParseTileGroup(
      BitBuffer* bit_buffer,
      const Av1FrameHeaderParser::FrameHeaderState* frame_header,
      Av1BitstreamParserState* bitstream_parser_state) noexcept;
};

}  // namespace av1obu
