/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_tile_group_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "av1_bitstream_parser_state.h"
#include "av1_common.h"
#include "av1_frame_header_parser.h"
#include "av1_tile_info_parser.h"
#include "rtc_common.h"

namespace av1obu {

class Av1TileGroupParserTest : public ::testing::Test {
 public:
  Av1TileGroupParserTest() {}
  ~Av1TileGroupParserTest() override {}
};

TEST_F(Av1TileGroupParserTest, TestSampleFirstTileGroup) {
  // tile_group_obu payload with the first 2 tiles (tg_start = 0, tg_end =
  // 1) of a frame with 2x2 tiles (media/av1.tiles.er.ivf, third temporal
  // unit)
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x88, 0x01, 0x00, 0x00, 0x00, 0x9c, 0xea, 0x9c,
      0xf0
      // clang-format on
  };

  // fuzzer::conv: begin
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
      buffer, arraysize(buffer), &frame_header, &bitstream_parser_state);
  // fuzzer::conv: end

  ASSERT_TRUE(frame_header.tile_info != nullptr);
  ASSERT_TRUE(tile_group != nullptr);

  EXPECT_EQ(4, tile_group->NumTiles);
  EXPECT_EQ(1, tile_group->tile_start_and_end_present_flag);
  EXPECT_EQ(0, tile_group->tg_start);
  EXPECT_EQ(1, tile_group->tg_end);
  EXPECT_EQ(1, tile_group->header_size);
  // le(4) tile_size_minus_1 = 1 for the first tile, the rest for the last
  EXPECT_THAT(tile_group->tile_size_minus_1, ::testing::ElementsAreArray({1}));
  EXPECT_THAT(tile_group->tile_size, ::testing::ElementsAreArray({2, 2}));
  // the next tile group starts with tile 2, and the frame is not done
  EXPECT_EQ(2, bitstream_parser_state.TileNum);
  EXPECT_EQ(1, bitstream_parser_state.SeenFrameHeader);
}

TEST_F(Av1TileGroupParserTest, TestSampleLastTileGroup) {
  // tile_group_obu payload with the last 2 tiles (tg_start = 2, tg_end =
  // 3) of the same frame
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0xd8, 0x01, 0x00, 0x00, 0x00, 0xb1, 0xe8, 0xb2,
      0x40
      // clang-format on
  };

  // fuzzer::conv: begin
  const uint8_t tile_info_buffer[] = {0xd1, 0x80};
  Av1FrameHeaderParser::FrameHeaderState frame_header;
  frame_header.tile_info = Av1TileInfoParser::ParseTileInfo(
      tile_info_buffer, sizeof(tile_info_buffer), 44, 36, 0);
  Av1BitstreamParserState bitstream_parser_state;
  bitstream_parser_state.SeenFrameHeader = 1;
  bitstream_parser_state.TileNum = 2;
  auto tile_group = Av1TileGroupParser::ParseTileGroup(
      buffer, arraysize(buffer), &frame_header, &bitstream_parser_state);
  // fuzzer::conv: end

  ASSERT_TRUE(tile_group != nullptr);

  EXPECT_EQ(2, tile_group->tg_start);
  EXPECT_EQ(3, tile_group->tg_end);
  EXPECT_THAT(tile_group->tile_size, ::testing::ElementsAreArray({2, 2}));
  // the last tile group of the frame resets SeenFrameHeader
  EXPECT_EQ(4, bitstream_parser_state.TileNum);
  EXPECT_EQ(0, bitstream_parser_state.SeenFrameHeader);
}

TEST_F(Av1TileGroupParserTest, TestSingleTile) {
  // a single tile: no header bits, all the payload is tile data
  const uint8_t buffer[] = {0x12, 0x34, 0x56};
  const uint8_t tile_info_buffer[] = {0x80};
  Av1FrameHeaderParser::FrameHeaderState frame_header;
  frame_header.tile_info = Av1TileInfoParser::ParseTileInfo(
      tile_info_buffer, sizeof(tile_info_buffer), 44, 36, 1);
  ASSERT_TRUE(frame_header.tile_info != nullptr);
  auto tile_group = Av1TileGroupParser::ParseTileGroup(
      buffer, arraysize(buffer), &frame_header, nullptr);
  ASSERT_TRUE(tile_group != nullptr);
  EXPECT_EQ(1, tile_group->NumTiles);
  EXPECT_EQ(0, tile_group->tg_start);
  EXPECT_EQ(0, tile_group->tg_end);
  EXPECT_EQ(0, tile_group->header_size);
  EXPECT_THAT(tile_group->tile_size, ::testing::ElementsAreArray({3}));
}

TEST_F(Av1TileGroupParserTest, TestInvalid) {
  const uint8_t tile_info_buffer[] = {0xd1, 0x80};
  Av1FrameHeaderParser::FrameHeaderState frame_header;
  frame_header.tile_info = Av1TileInfoParser::ParseTileInfo(
      tile_info_buffer, sizeof(tile_info_buffer), 44, 36, 0);
  ASSERT_TRUE(frame_header.tile_info != nullptr);
  // tg_start (2) is not the next tile (TileNum = 0)
  {
    const uint8_t buffer[] = {0xd8, 0x01, 0x00, 0x00, 0x00, 0xb1, 0xe8, 0xb2};
    Av1BitstreamParserState bitstream_parser_state;
    EXPECT_TRUE(Av1TileGroupParser::ParseTileGroup(
                    buffer, arraysize(buffer), &frame_header,
                    &bitstream_parser_state) == nullptr);
  }
  // tg_end (1) < tg_start (2)
  {
    const uint8_t buffer[] = {0xc8, 0x01, 0x00, 0x00, 0x00, 0xb1, 0xe8, 0xb2};
    EXPECT_TRUE(Av1TileGroupParser::ParseTileGroup(buffer, arraysize(buffer),
                                                   &frame_header,
                                                   nullptr) == nullptr);
  }
  // a tile size larger than the payload
  {
    const uint8_t buffer[] = {0x88, 0x10, 0x00, 0x00, 0x00, 0x9c, 0xea};
    EXPECT_TRUE(Av1TileGroupParser::ParseTileGroup(buffer, arraysize(buffer),
                                                   &frame_header,
                                                   nullptr) == nullptr);
  }
  // no frame header
  {
    const uint8_t buffer[] = {0x88};
    EXPECT_TRUE(Av1TileGroupParser::ParseTileGroup(
                    buffer, arraysize(buffer), nullptr, nullptr) == nullptr);
  }
}

}  // namespace av1obu
