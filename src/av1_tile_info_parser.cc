/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_tile_info_parser.h"

#include <stdio.h>

#include <algorithm>
#include <cinttypes>
#include <cstdint>
#include <memory>
#include <vector>

#include "av1_common.h"

namespace av1obu {

// Parse the tile info from the supplied buffer.
std::unique_ptr<Av1TileInfoParser::TileInfoState>
Av1TileInfoParser::ParseTileInfo(const uint8_t* data, size_t length,
                                 uint32_t mi_cols, uint32_t mi_rows,
                                 uint32_t use_128x128_superblock) noexcept {
  BitBuffer bit_buffer(data, length);
  return ParseTileInfo(&bit_buffer, mi_cols, mi_rows, use_128x128_superblock);
}

std::unique_ptr<Av1TileInfoParser::TileInfoState>
Av1TileInfoParser::ParseTileInfo(BitBuffer* bit_buffer, uint32_t mi_cols,
                                 uint32_t mi_rows,
                                 uint32_t use_128x128_superblock) noexcept {
  if (mi_cols == 0 || mi_rows == 0) {
    return nullptr;
  }

  // AV1 tile_info() parser.
  // Section 5.9.15 ("Tile info syntax") of the AV1 spec.
  auto tile_info = std::make_unique<TileInfoState>();

  // input parameters
  tile_info->MiCols = mi_cols;
  tile_info->MiRows = mi_rows;
  tile_info->use_128x128_superblock = use_128x128_superblock;

  tile_info->sbCols =
      use_128x128_superblock ? ((mi_cols + 31) >> 5U) : ((mi_cols + 15) >> 4U);
  tile_info->sbRows =
      use_128x128_superblock ? ((mi_rows + 31) >> 5U) : ((mi_rows + 15) >> 4U);
  tile_info->sbShift = use_128x128_superblock ? 5 : 4;
  uint32_t sb_cols = tile_info->sbCols;
  uint32_t sb_rows = tile_info->sbRows;
  uint32_t sb_shift = tile_info->sbShift;
  uint32_t sb_size = sb_shift + 2;
  uint32_t max_tile_width_sb = kMaxTileWidth >> sb_size;
  uint32_t max_tile_area_sb = kMaxTileArea >> (2 * sb_size);
  uint32_t min_log2_tile_cols = TileLog2(max_tile_width_sb, sb_cols);
  uint32_t max_log2_tile_cols = TileLog2(1, std::min(sb_cols, kMaxTileCols));
  uint32_t max_log2_tile_rows = TileLog2(1, std::min(sb_rows, kMaxTileRows));
  uint32_t min_log2_tiles = std::max(
      min_log2_tile_cols, TileLog2(max_tile_area_sb, sb_rows * sb_cols));

  // uniform_tile_spacing_flag  f(1)
  if (!bit_buffer->ReadBits(1, tile_info->uniform_tile_spacing_flag)) {
    return nullptr;
  }

  if (tile_info->uniform_tile_spacing_flag) {
    tile_info->TileColsLog2 = min_log2_tile_cols;
    while (tile_info->TileColsLog2 < max_log2_tile_cols) {
      // increment_tile_cols_log2  f(1)
      uint32_t increment_tile_cols_log2;
      if (!bit_buffer->ReadBits(1, increment_tile_cols_log2)) {
        return nullptr;
      }
      if (increment_tile_cols_log2 == 1) {
        tile_info->TileColsLog2++;
      } else {
        break;
      }
    }
    uint32_t tile_width_sb = (sb_cols + (1u << tile_info->TileColsLog2) - 1) >>
                             tile_info->TileColsLog2;
    uint32_t i = 0;
    for (uint32_t start_sb = 0; start_sb < sb_cols; start_sb += tile_width_sb) {
      tile_info->MiColStarts.push_back(start_sb << sb_shift);
      i += 1;
    }
    tile_info->MiColStarts.push_back(mi_cols);
    tile_info->TileCols = i;

    uint32_t min_log2_tile_rows =
        (min_log2_tiles > tile_info->TileColsLog2)
            ? (min_log2_tiles - tile_info->TileColsLog2)
            : 0;
    tile_info->TileRowsLog2 = min_log2_tile_rows;
    while (tile_info->TileRowsLog2 < max_log2_tile_rows) {
      // increment_tile_rows_log2  f(1)
      uint32_t increment_tile_rows_log2;
      if (!bit_buffer->ReadBits(1, increment_tile_rows_log2)) {
        return nullptr;
      }
      if (increment_tile_rows_log2 == 1) {
        tile_info->TileRowsLog2++;
      } else {
        break;
      }
    }
    uint32_t tile_height_sb = (sb_rows + (1u << tile_info->TileRowsLog2) - 1) >>
                              tile_info->TileRowsLog2;
    i = 0;
    for (uint32_t start_sb = 0; start_sb < sb_rows;
         start_sb += tile_height_sb) {
      tile_info->MiRowStarts.push_back(start_sb << sb_shift);
      i += 1;
    }
    tile_info->MiRowStarts.push_back(mi_rows);
    tile_info->TileRows = i;

  } else {
    uint32_t widest_tile_sb = 0;
    uint32_t start_sb = 0;
    uint32_t i;
    for (i = 0; start_sb < sb_cols; i++) {
      // Section 6.8.14: "It is a requirement of bitstream conformance that
      // TileCols is less than or equal to MAX_TILE_COLS."
      if (i >= kMaxTileCols) {
#ifdef FPRINT_ERRORS
        fprintf(stderr, "invalid tile_info(): more than %" PRIu32 " cols\n",
                kMaxTileCols);
#endif  // FPRINT_ERRORS
        return nullptr;
      }
      tile_info->MiColStarts.push_back(start_sb << sb_shift);
      uint32_t max_width = std::min(sb_cols - start_sb, max_tile_width_sb);
      // width_in_sbs_minus_1  ns(maxWidth)
      uint32_t width_in_sbs_minus_1;
      if (!ReadNs(bit_buffer, max_width, width_in_sbs_minus_1)) {
        return nullptr;
      }
      tile_info->width_in_sbs_minus_1.push_back(width_in_sbs_minus_1);
      uint32_t size_sb = width_in_sbs_minus_1 + 1;
      widest_tile_sb = std::max(size_sb, widest_tile_sb);
      start_sb += size_sb;
    }
    tile_info->MiColStarts.push_back(mi_cols);
    tile_info->TileCols = i;
    tile_info->TileColsLog2 = TileLog2(1, tile_info->TileCols);

    if (min_log2_tiles > 0) {
      max_tile_area_sb = (sb_rows * sb_cols) >> (min_log2_tiles + 1);
    } else {
      max_tile_area_sb = sb_rows * sb_cols;
    }
    uint32_t max_tile_height_sb =
        std::max(max_tile_area_sb / widest_tile_sb, 1u);

    start_sb = 0;
    for (i = 0; start_sb < sb_rows; i++) {
      // Section 6.8.14: "It is a requirement of bitstream conformance that
      // TileRows is less than or equal to MAX_TILE_ROWS."
      if (i >= kMaxTileRows) {
#ifdef FPRINT_ERRORS
        fprintf(stderr, "invalid tile_info(): more than %" PRIu32 " rows\n",
                kMaxTileRows);
#endif  // FPRINT_ERRORS
        return nullptr;
      }
      tile_info->MiRowStarts.push_back(start_sb << sb_shift);
      uint32_t max_height = std::min(sb_rows - start_sb, max_tile_height_sb);
      // height_in_sbs_minus_1  ns(maxHeight)
      uint32_t height_in_sbs_minus_1;
      if (!ReadNs(bit_buffer, max_height, height_in_sbs_minus_1)) {
        return nullptr;
      }
      tile_info->height_in_sbs_minus_1.push_back(height_in_sbs_minus_1);
      uint32_t size_sb = height_in_sbs_minus_1 + 1;
      start_sb += size_sb;
    }
    tile_info->MiRowStarts.push_back(mi_rows);
    tile_info->TileRows = i;
    tile_info->TileRowsLog2 = TileLog2(1, tile_info->TileRows);
  }

  if (tile_info->TileColsLog2 > 0 || tile_info->TileRowsLog2 > 0) {
    // context_update_tile_id  f(TileRowsLog2 + TileColsLog2)
    if (!bit_buffer->ReadBits(tile_info->TileRowsLog2 + tile_info->TileColsLog2,
                              tile_info->context_update_tile_id)) {
      return nullptr;
    }
    // Section 6.8.14: "It is a requirement of bitstream conformance that
    // context_update_tile_id is less than TileCols * TileRows."
    if (tile_info->context_update_tile_id >= tile_info->GetNumTiles()) {
#ifdef FPRINT_ERRORS
      fprintf(stderr, "invalid context_update_tile_id: %" PRIu32 "\n",
              tile_info->context_update_tile_id);
#endif  // FPRINT_ERRORS
      return nullptr;
    }
    // tile_size_bytes_minus_1  f(2)
    if (!bit_buffer->ReadBits(2, tile_info->tile_size_bytes_minus_1)) {
      return nullptr;
    }
    tile_info->TileSizeBytes = tile_info->tile_size_bytes_minus_1 + 1;
  } else {
    tile_info->context_update_tile_id = 0;
  }

  return tile_info;
}

#ifdef FDUMP_DEFINE
void Av1TileInfoParser::TileInfoState::fdump(FILE* outfp,
                                             int indent_level) const {
  fprintf(outfp, "tile_info {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "uniform_tile_spacing_flag: %" PRIu32,
          uniform_tile_spacing_flag);

  if (uniform_tile_spacing_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "TileColsLog2: %" PRIu32, TileColsLog2);
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "TileRowsLog2: %" PRIu32, TileRowsLog2);
  } else {
    fdump_uint32_array(outfp, indent_level, "width_in_sbs_minus_1",
                       width_in_sbs_minus_1.data(),
                       width_in_sbs_minus_1.size());
    fdump_uint32_array(outfp, indent_level, "height_in_sbs_minus_1",
                       height_in_sbs_minus_1.data(),
                       height_in_sbs_minus_1.size());
  }

  if (TileColsLog2 > 0 || TileRowsLog2 > 0) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "context_update_tile_id: %" PRIu32, context_update_tile_id);
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "tile_size_bytes_minus_1: %" PRIu32,
            tile_size_bytes_minus_1);
  }

  // derived values
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "TileCols: %" PRIu32, TileCols);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "TileRows: %" PRIu32, TileRows);

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace av1obu
