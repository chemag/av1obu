/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_tile_info_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "av1_common.h"
#include "rtc_common.h"

namespace av1obu {

class Av1TileInfoParserTest : public ::testing::Test {
 public:
  Av1TileInfoParserTest() {}
  ~Av1TileInfoParserTest() override {}
};

TEST_F(Av1TileInfoParserTest, TestSampleUniform2x2) {
  // tile_info() of a 176x144 key frame with 2x2 uniform tiles: bits 49-57
  // of the frame header OBU of the first temporal unit of
  // media/av1.tiles.er.ivf
  // fuzzer::conv: data
  const uint8_t buffer[] = {0xd1, 0x80};

  // fuzzer::conv: begin
  auto tile_info = Av1TileInfoParser::ParseTileInfo(
      buffer, arraysize(buffer), /* MiCols */ 44, /* MiRows */ 36,
      /* use_128x128_superblock */ 0);
  // fuzzer::conv: end

  ASSERT_TRUE(tile_info != nullptr);

  EXPECT_EQ(1, tile_info->uniform_tile_spacing_flag);
  EXPECT_EQ(3, tile_info->sbCols);
  EXPECT_EQ(3, tile_info->sbRows);
  EXPECT_EQ(1, tile_info->TileColsLog2);
  EXPECT_EQ(1, tile_info->TileRowsLog2);
  EXPECT_EQ(2, tile_info->TileCols);
  EXPECT_EQ(2, tile_info->TileRows);
  EXPECT_EQ(4, tile_info->GetNumTiles());
  EXPECT_THAT(tile_info->MiColStarts, ::testing::ElementsAreArray({0, 32, 44}));
  EXPECT_THAT(tile_info->MiRowStarts, ::testing::ElementsAreArray({0, 32, 36}));
  EXPECT_EQ(0, tile_info->context_update_tile_id);
  EXPECT_EQ(3, tile_info->tile_size_bytes_minus_1);
  EXPECT_EQ(4, tile_info->TileSizeBytes);
}

TEST_F(Av1TileInfoParserTest, TestSampleSb128SingleTile) {
  // tile_info() of a 176x144 key frame with 128x128 superblocks and a
  // single tile: bits 42-44 of the first frame OBU of media/av1.sb128.ivf
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x80};

  // fuzzer::conv: begin
  auto tile_info = Av1TileInfoParser::ParseTileInfo(
      buffer, arraysize(buffer), /* MiCols */ 44, /* MiRows */ 36,
      /* use_128x128_superblock */ 1);
  // fuzzer::conv: end

  ASSERT_TRUE(tile_info != nullptr);

  EXPECT_EQ(1, tile_info->uniform_tile_spacing_flag);
  EXPECT_EQ(2, tile_info->sbCols);
  EXPECT_EQ(2, tile_info->sbRows);
  EXPECT_EQ(5, tile_info->sbShift);
  EXPECT_EQ(0, tile_info->TileColsLog2);
  EXPECT_EQ(0, tile_info->TileRowsLog2);
  EXPECT_EQ(1, tile_info->TileCols);
  EXPECT_EQ(1, tile_info->TileRows);
  EXPECT_THAT(tile_info->MiColStarts, ::testing::ElementsAreArray({0, 44}));
  EXPECT_THAT(tile_info->MiRowStarts, ::testing::ElementsAreArray({0, 36}));
  EXPECT_EQ(0, tile_info->context_update_tile_id);
}

TEST_F(Av1TileInfoParserTest, TestSampleLargeScaleTile) {
  // tile_info() of the 128x128 camera frame header of a large scale tile
  // stream: bits 73-79 of the frame OBU of the second temporal unit of
  // media/av1.lst.ivf
  // fuzzer::conv: data
  const uint8_t buffer[] = {0xe6};

  // fuzzer::conv: begin
  auto tile_info = Av1TileInfoParser::ParseTileInfo(
      buffer, arraysize(buffer), /* MiCols */ 32, /* MiRows */ 32,
      /* use_128x128_superblock */ 0);
  // fuzzer::conv: end

  ASSERT_TRUE(tile_info != nullptr);

  EXPECT_EQ(1, tile_info->TileColsLog2);
  EXPECT_EQ(1, tile_info->TileRowsLog2);
  EXPECT_EQ(2, tile_info->TileCols);
  EXPECT_EQ(2, tile_info->TileRows);
  EXPECT_THAT(tile_info->MiColStarts, ::testing::ElementsAreArray({0, 16, 32}));
  EXPECT_EQ(0, tile_info->context_update_tile_id);
  EXPECT_EQ(4, tile_info->TileSizeBytes);
}

TEST_F(Av1TileInfoParserTest, TestNonUniform) {
  // tile_info() with non-uniform tile spacing, built from the spec syntax
  // (no encoder in media/ writes it): 176x144 (3x3 64x64 superblocks),
  //   uniform_tile_spacing_flag = 0
  //   width_in_sbs_minus_1[0] = 0  ns(3): 0
  //   width_in_sbs_minus_1[1] = 1  ns(2): 1
  //   height_in_sbs_minus_1[0] = 2  ns(3): 11
  //   context_update_tile_id = 1  f(1)
  //   tile_size_bytes_minus_1 = 1  f(2)
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x3d};

  // fuzzer::conv: begin
  auto tile_info = Av1TileInfoParser::ParseTileInfo(
      buffer, arraysize(buffer), /* MiCols */ 44, /* MiRows */ 36,
      /* use_128x128_superblock */ 0);
  // fuzzer::conv: end

  ASSERT_TRUE(tile_info != nullptr);

  EXPECT_EQ(0, tile_info->uniform_tile_spacing_flag);
  EXPECT_THAT(tile_info->width_in_sbs_minus_1,
              ::testing::ElementsAreArray({0, 1}));
  EXPECT_THAT(tile_info->height_in_sbs_minus_1,
              ::testing::ElementsAreArray({2}));
  EXPECT_EQ(2, tile_info->TileCols);
  EXPECT_EQ(1, tile_info->TileRows);
  EXPECT_EQ(1, tile_info->TileColsLog2);
  EXPECT_EQ(0, tile_info->TileRowsLog2);
  EXPECT_THAT(tile_info->MiColStarts, ::testing::ElementsAreArray({0, 16, 44}));
  EXPECT_THAT(tile_info->MiRowStarts, ::testing::ElementsAreArray({0, 36}));
  EXPECT_EQ(1, tile_info->context_update_tile_id);
  EXPECT_EQ(2, tile_info->TileSizeBytes);
}

TEST_F(Av1TileInfoParserTest, TestInvalidContextUpdateTileId) {
  // 3 tile columns (3 superblocks, TileColsLog2 = 2), 1 row: the 2-bit
  // context_update_tile_id can code 3, which is not a valid tile
  //   1 (uniform) | 1 1 (TileColsLog2 = 2) | 0 (TileRowsLog2 = 0) |
  //   context_update_tile_id | 00
  {
    // context_update_tile_id = 2: valid
    const uint8_t buffer[] = {0xe8};
    auto tile_info =
        Av1TileInfoParser::ParseTileInfo(buffer, arraysize(buffer), 44, 36, 0);
    ASSERT_TRUE(tile_info != nullptr);
    EXPECT_EQ(3, tile_info->TileCols);
    EXPECT_EQ(1, tile_info->TileRows);
    EXPECT_EQ(2, tile_info->context_update_tile_id);
  }
  {
    // context_update_tile_id = 3: invalid
    const uint8_t buffer[] = {0xec};
    EXPECT_TRUE(Av1TileInfoParser::ParseTileInfo(buffer, arraysize(buffer), 44,
                                                 36, 0) == nullptr);
  }
  {
    // truncated
    const uint8_t buffer[] = {0xe8};
    EXPECT_TRUE(Av1TileInfoParser::ParseTileInfo(buffer, 0, 44, 36, 0) ==
                nullptr);
  }
}

}  // namespace av1obu
