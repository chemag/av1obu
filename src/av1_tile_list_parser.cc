/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_tile_list_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>
#include <vector>

#include "av1_common.h"

namespace av1obu {

// Parse the tile list OBU from the supplied buffer.
std::unique_ptr<Av1TileListParser::TileListState>
Av1TileListParser::ParseTileList(const uint8_t* data, size_t length) noexcept {
  BitBuffer bit_buffer(data, length);
  return ParseTileList(&bit_buffer);
}

std::unique_ptr<Av1TileListParser::TileListState>
Av1TileListParser::ParseTileList(BitBuffer* bit_buffer) noexcept {
  // AV1 tile_list_obu() parser.
  // Section 5.12.1 ("General tile list OBU syntax") of the AV1 spec.
  auto tile_list = std::make_unique<TileListState>();

  // output_frame_width_in_tiles_minus_1  f(8)
  if (!bit_buffer->ReadBits(8,
                            tile_list->output_frame_width_in_tiles_minus_1)) {
    return nullptr;
  }
  // output_frame_height_in_tiles_minus_1  f(8)
  if (!bit_buffer->ReadBits(8,
                            tile_list->output_frame_height_in_tiles_minus_1)) {
    return nullptr;
  }
  // tile_count_minus_1  f(16)
  if (!bit_buffer->ReadBits(16, tile_list->tile_count_minus_1)) {
    return nullptr;
  }
  if (tile_list->tile_count_minus_1 >= kMaxTileCount) {
#ifdef FPRINT_ERRORS
    fprintf(stderr, "invalid tile_count_minus_1: %" PRIu32 "\n",
            tile_list->tile_count_minus_1);
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  for (uint32_t tile = 0; tile <= tile_list->tile_count_minus_1; tile++) {
    // tile_list_entry()
    // Section 5.12.2 ("Tile list entry syntax").
    uint32_t value;
    // anchor_frame_idx  f(8)
    if (!bit_buffer->ReadBits(8, value)) {
      return nullptr;
    }
    tile_list->anchor_frame_idx.push_back(value);
    // anchor_tile_row  f(8)
    if (!bit_buffer->ReadBits(8, value)) {
      return nullptr;
    }
    tile_list->anchor_tile_row.push_back(value);
    // anchor_tile_col  f(8)
    if (!bit_buffer->ReadBits(8, value)) {
      return nullptr;
    }
    tile_list->anchor_tile_col.push_back(value);
    // tile_data_size_minus_1  f(16)
    if (!bit_buffer->ReadBits(16, value)) {
      return nullptr;
    }
    tile_list->tile_data_size_minus_1.push_back(value);
    // coded_tile_data  f(N), N = 8 * (tile_data_size_minus_1 + 1): not
    // parsed
    if (!bit_buffer->ConsumeBytes(static_cast<size_t>(value) + 1)) {
#ifdef FPRINT_ERRORS
      fprintf(stderr, "invalid tile_list_entry(): tile data past the OBU\n");
#endif  // FPRINT_ERRORS
      return nullptr;
    }
  }

  return tile_list;
}

#ifdef FDUMP_DEFINE
void Av1TileListParser::TileListState::fdump(FILE* outfp,
                                             int indent_level) const {
  fprintf(outfp, "tile_list_obu {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "output_frame_width_in_tiles_minus_1: %" PRIu32,
          output_frame_width_in_tiles_minus_1);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "output_frame_height_in_tiles_minus_1: %" PRIu32,
          output_frame_height_in_tiles_minus_1);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "tile_count_minus_1: %" PRIu32, tile_count_minus_1);

  fdump_uint32_array(outfp, indent_level, "anchor_frame_idx",
                     anchor_frame_idx.data(), anchor_frame_idx.size());
  fdump_uint32_array(outfp, indent_level, "anchor_tile_row",
                     anchor_tile_row.data(), anchor_tile_row.size());
  fdump_uint32_array(outfp, indent_level, "anchor_tile_col",
                     anchor_tile_col.data(), anchor_tile_col.size());
  fdump_uint32_array(outfp, indent_level, "tile_data_size_minus_1",
                     tile_data_size_minus_1.data(),
                     tile_data_size_minus_1.size());

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace av1obu
