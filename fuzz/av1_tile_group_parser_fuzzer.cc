/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

// This file was auto-generated using fuzz/converter.py from
// av1_tile_group_parser_unittest.cc.
// Do not edit directly.

#include "av1_tile_group_parser.h"
#include "av1_bitstream_parser_state.h"
#include "av1_common.h"
#include "av1_frame_header_parser.h"
#include "av1_tile_info_parser.h"
#include "rtc_common.h"


// libfuzzer infra to test the fuzz target
extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  // the code below is copied verbatim out of a unit test, where it sits
  // inside "namespace av1obu", and so refers to the project's types
  // unqualified. This entry point cannot: it has to be extern "C" at
  // global scope. Pull the namespace in rather than qualifying each name,
  // which would mean keeping a list of them here.
  using namespace av1obu;  // NOLINT(build/namespaces)
  // a test with no fuzzer::conv markers converts to an empty body
  (void)data;
  (void)size;
  {
  // the tile_info() of the frame: 176x144, 2x2 uniform tiles,
  // tile_size_bytes_minus_1 = 3
  const uint8_t tile_info_buffer[] = {0xd1, 0x80};
  Av1FrameHeaderParser::FrameHeaderState frame_header;
  frame_header.tile_info = Av1TileInfoParser::ParseTileInfo(
      tile_info_buffer, sizeof(tile_info_buffer), 44, 36, 0);
  Av1BitstreamParserState bitstream_parser_state;
  bitstream_parser_state.SeenFrameHeader = 1;
  bitstream_parser_state.TileNum = 0;
  auto tile_group = Av1TileGroupParser::ParseTileGroup(
      data, size, &frame_header, &bitstream_parser_state);
  }
  {
  const uint8_t tile_info_buffer[] = {0xd1, 0x80};
  Av1FrameHeaderParser::FrameHeaderState frame_header;
  frame_header.tile_info = Av1TileInfoParser::ParseTileInfo(
      tile_info_buffer, sizeof(tile_info_buffer), 44, 36, 0);
  Av1BitstreamParserState bitstream_parser_state;
  bitstream_parser_state.SeenFrameHeader = 1;
  bitstream_parser_state.TileNum = 2;
  auto tile_group = Av1TileGroupParser::ParseTileGroup(
      data, size, &frame_header, &bitstream_parser_state);
  }
  return 0;
}
