/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_tile_list_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "av1_common.h"
#include "rtc_common.h"

namespace av1obu {

class Av1TileListParserTest : public ::testing::Test {
 public:
  Av1TileListParserTest() {}
  ~Av1TileListParserTest() override {}
};

TEST_F(Av1TileListParserTest, TestSampleTileList) {
  // tile_list_obu payload of a large scale tile stream (libaom lightfield
  // example, 8x8 64x64 tiles in the output frame, 2 tiles): the last
  // temporal unit of media/av1.lst.ivf
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x07, 0x07, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00,
      0x01, 0x99, 0x10, 0x00, 0x01, 0x01, 0x00, 0x01,
      0x99, 0x10
      // clang-format on
  };

  // fuzzer::conv: begin
  auto tile_list = Av1TileListParser::ParseTileList(buffer, arraysize(buffer));
  // fuzzer::conv: end

  ASSERT_TRUE(tile_list != nullptr);

  EXPECT_EQ(7, tile_list->output_frame_width_in_tiles_minus_1);
  EXPECT_EQ(7, tile_list->output_frame_height_in_tiles_minus_1);
  EXPECT_EQ(1, tile_list->tile_count_minus_1);
  // 2 entries (tile <= tile_count_minus_1), from the tile list file
  // "2 0 0 0" and "3 0 1 1" (image, anchor, tile column, tile row)
  EXPECT_THAT(tile_list->anchor_frame_idx, ::testing::ElementsAreArray({0, 0}));
  EXPECT_THAT(tile_list->anchor_tile_row, ::testing::ElementsAreArray({0, 1}));
  EXPECT_THAT(tile_list->anchor_tile_col, ::testing::ElementsAreArray({0, 1}));
  EXPECT_THAT(tile_list->tile_data_size_minus_1,
              ::testing::ElementsAreArray({1, 1}));
}

TEST_F(Av1TileListParserTest, TestTruncated) {
  // the second entry has no tile data
  const uint8_t buffer[] = {0x07, 0x07, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00,
                            0x01, 0x99, 0x10, 0x00, 0x01, 0x01, 0x00, 0x01};
  EXPECT_TRUE(Av1TileListParser::ParseTileList(buffer, arraysize(buffer)) ==
              nullptr);
  // tile_count_minus_1 = 512
  const uint8_t buffer2[] = {0x07, 0x07, 0x02, 0x00};
  EXPECT_TRUE(Av1TileListParser::ParseTileList(buffer2, arraysize(buffer2)) ==
              nullptr);
}

}  // namespace av1obu
