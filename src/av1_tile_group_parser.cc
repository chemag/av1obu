/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_tile_group_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>
#include <vector>

#include "av1_bitstream_parser_state.h"
#include "av1_common.h"
#include "av1_frame_header_parser.h"

namespace av1obu {

// Parse the tile group from the supplied buffer.
std::unique_ptr<Av1TileGroupParser::TileGroupState>
Av1TileGroupParser::ParseTileGroup(
    const uint8_t* data, size_t length,
    const Av1FrameHeaderParser::FrameHeaderState* frame_header,
    Av1BitstreamParserState* bitstream_parser_state) noexcept {
  BitBuffer bit_buffer(data, length);
  return ParseTileGroup(&bit_buffer, frame_header, bitstream_parser_state);
}

std::unique_ptr<Av1TileGroupParser::TileGroupState>
Av1TileGroupParser::ParseTileGroup(
    BitBuffer* bit_buffer,
    const Av1FrameHeaderParser::FrameHeaderState* frame_header,
    Av1BitstreamParserState* bitstream_parser_state) noexcept {
  // the tile group needs the tile info of its frame header
  if (frame_header == nullptr || frame_header->tile_info == nullptr ||
      !byte_aligned(bit_buffer)) {
#ifdef FPRINT_ERRORS
    fprintf(stderr, "error: tile group without a frame header\n");
#endif  // FPRINT_ERRORS
    return nullptr;
  }
  const auto* tile_info = frame_header->tile_info.get();

  // AV1 tile_group_obu() parser.
  // Section 5.11.1 ("General tile group OBU syntax") of the AV1 spec.
  auto tile_group = std::make_unique<TileGroupState>();

  // input parameters
  tile_group->NumTiles = tile_info->TileCols * tile_info->TileRows;
  tile_group->TileColsLog2 = tile_info->TileColsLog2;
  tile_group->TileRowsLog2 = tile_info->TileRowsLog2;
  tile_group->TileSizeBytes = tile_info->TileSizeBytes;
  uint32_t num_tiles = tile_group->NumTiles;
  // the rest of the OBU payload (sz), in bytes
  uint64_t sz = bit_buffer->RemainingBitCount() / 8;
  size_t start_byte, start_bit;
  bit_buffer->GetCurrentOffset(&start_byte, &start_bit);

  tile_group->tile_start_and_end_present_flag = 0;
  if (num_tiles > 1) {
    // tile_start_and_end_present_flag  f(1)
    if (!bit_buffer->ReadBits(1, tile_group->tile_start_and_end_present_flag)) {
      return nullptr;
    }
  }
  if (num_tiles == 1 || !tile_group->tile_start_and_end_present_flag) {
    tile_group->tg_start = 0;
    tile_group->tg_end = num_tiles - 1;
  } else {
    uint32_t tile_bits = tile_info->TileColsLog2 + tile_info->TileRowsLog2;
    // tg_start  f(tileBits)
    if (!bit_buffer->ReadBits(tile_bits, tile_group->tg_start)) {
      return nullptr;
    }
    // tg_end  f(tileBits)
    if (!bit_buffer->ReadBits(tile_bits, tile_group->tg_end)) {
      return nullptr;
    }
  }
  // Section 6.10.1: "It is a requirement of bitstream conformance that
  // the value of tg_end is greater than or equal to tg_start", and "less
  // than NumTiles"
  if (tile_group->tg_end < tile_group->tg_start ||
      tile_group->tg_end >= num_tiles) {
#ifdef FPRINT_ERRORS
    fprintf(stderr,
            "invalid tile group range: tg_start: %" PRIu32 " tg_end: %" PRIu32
            " (NumTiles: %" PRIu32 ")\n",
            tile_group->tg_start, tile_group->tg_end, num_tiles);
#endif  // FPRINT_ERRORS
    return nullptr;
  }
  // Section 6.10.1: "It is a requirement of bitstream conformance that the
  // value of tg_start is equal to the value of TileNum at the point that
  // tile_group_obu is invoked."
  if (bitstream_parser_state != nullptr &&
      tile_group->tg_start != bitstream_parser_state->TileNum) {
#ifdef FPRINT_ERRORS
    fprintf(stderr,
            "invalid tile group: tg_start: %" PRIu32
            " (expected TileNum: %" PRIu32 ")\n",
            tile_group->tg_start, bitstream_parser_state->TileNum);
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  // byte_alignment()
  if (!byte_alignment(bit_buffer)) {
    return nullptr;
  }
  size_t end_byte, end_bit;
  bit_buffer->GetCurrentOffset(&end_byte, &end_bit);
  tile_group->header_size = end_byte - start_byte;
  sz -= tile_group->header_size;

  for (uint32_t tile_num = tile_group->tg_start; tile_num <= tile_group->tg_end;
       tile_num++) {
    bool last_tile = (tile_num == tile_group->tg_end);
    uint64_t tile_size;
    if (last_tile) {
      tile_size = sz;
    } else {
      // tile_size_minus_1  le(TileSizeBytes)
      uint64_t tile_size_minus_1;
      if (!ReadLe(bit_buffer, tile_info->TileSizeBytes, tile_size_minus_1)) {
        return nullptr;
      }
      tile_group->tile_size_minus_1.push_back(tile_size_minus_1);
      tile_size = tile_size_minus_1 + 1;
      if (tile_size + tile_info->TileSizeBytes > sz) {
#ifdef FPRINT_ERRORS
        fprintf(stderr,
                "invalid tile size: %" PRIu64 " (only %" PRIu64
                " bytes left)\n",
                tile_size, sz - tile_info->TileSizeBytes);
#endif  // FPRINT_ERRORS
        return nullptr;
      }
      sz -= tile_size + tile_info->TileSizeBytes;
    }
    tile_group->tile_size.push_back(tile_size);
    // decode_tile(): not parsed
    if (!bit_buffer->ConsumeBytes(static_cast<size_t>(tile_size))) {
      return nullptr;
    }
  }

  if (bitstream_parser_state != nullptr) {
    bitstream_parser_state->TileNum = tile_group->tg_end + 1;
    if (tile_group->tg_end == num_tiles - 1) {
      // frame_end_update_cdf(), decode_frame_wrapup()
      bitstream_parser_state->SeenFrameHeader = 0;
    }
  }

  return tile_group;
}

#ifdef FDUMP_DEFINE
void Av1TileGroupParser::TileGroupState::fdump(FILE* outfp,
                                               int indent_level) const {
  fprintf(outfp, "tile_group {");
  indent_level = indent_level_incr(indent_level);

  if (NumTiles > 1) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "tile_start_and_end_present_flag: %" PRIu32,
            tile_start_and_end_present_flag);
  }
  if (tile_start_and_end_present_flag) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "tg_start: %" PRIu32, tg_start);
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "tg_end: %" PRIu32, tg_end);
  }
  if (!tile_size_minus_1.empty()) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "tile_size_minus_1 {");
    for (const auto& v : tile_size_minus_1) {
      fprintf(outfp, " %" PRIu64, v);
    }
    fprintf(outfp, " }");
  }

  // derived values
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "TileSizes {");
  for (const auto& v : tile_size) {
    fprintf(outfp, " %" PRIu64, v);
  }
  fprintf(outfp, " }");

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace av1obu
