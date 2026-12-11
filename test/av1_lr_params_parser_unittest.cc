/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_lr_params_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "av1_common.h"
#include "rtc_common.h"

namespace av1obu {

class Av1LrParamsParserTest : public ::testing::Test {
 public:
  Av1LrParamsParserTest() {}
  ~Av1LrParamsParserTest() override {}
};

TEST_F(Av1LrParamsParserTest, TestSampleSb128) {
  // lr_params() of a key frame with 128x128 superblocks and chroma loop
  // restoration: bits 124-131 of the first frame OBU of
  // media/av1.sb128.ivf
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x3a};

  // fuzzer::conv: begin
  auto lr_params = Av1LrParamsParser::ParseLrParams(
      buffer, arraysize(buffer), /* NumPlanes */ 3, /* AllLossless */ 0,
      /* allow_intrabc */ 0, /* enable_restoration */ 1,
      /* use_128x128_superblock */ 1, /* subsampling_x */ 1,
      /* subsampling_y */ 1);
  // fuzzer::conv: end

  ASSERT_TRUE(lr_params != nullptr);

  EXPECT_TRUE(lr_params->IsCoded());
  EXPECT_THAT(lr_params->lr_type, ::testing::ElementsAreArray({0, 3, 2}));
  EXPECT_THAT(lr_params->FrameRestorationType,
              ::testing::ElementsAreArray(
                  {RESTORE_NONE, RESTORE_SGRPROJ, RESTORE_WIENER}));
  EXPECT_EQ(1, lr_params->UsesLr);
  EXPECT_EQ(1, lr_params->usesChromaLr);
  // coded 1, plus 1 for 128x128 superblocks
  EXPECT_EQ(2, lr_params->lr_unit_shift);
  EXPECT_EQ(0, lr_params->lr_uv_shift);
  EXPECT_THAT(lr_params->LoopRestorationSize,
              ::testing::ElementsAreArray({256, 256, 256}));
}

TEST_F(Av1LrParamsParserTest, TestSampleSuperres) {
  // lr_params() of a superres key frame (128x128 superblocks, coded
  // lr_unit_shift 0): bits 106-113 of the first frame OBU of
  // media/av1.superres.ivf
  // fuzzer::conv: data
  const uint8_t buffer[] = {0xec};

  // fuzzer::conv: begin
  auto lr_params = Av1LrParamsParser::ParseLrParams(
      buffer, arraysize(buffer), /* NumPlanes */ 3, /* AllLossless */ 0,
      /* allow_intrabc */ 0, /* enable_restoration */ 1,
      /* use_128x128_superblock */ 1, /* subsampling_x */ 1,
      /* subsampling_y */ 1);
  // fuzzer::conv: end

  ASSERT_TRUE(lr_params != nullptr);

  EXPECT_THAT(lr_params->lr_type, ::testing::ElementsAreArray({3, 2, 3}));
  EXPECT_THAT(lr_params->FrameRestorationType,
              ::testing::ElementsAreArray(
                  {RESTORE_SGRPROJ, RESTORE_WIENER, RESTORE_SGRPROJ}));
  EXPECT_EQ(1, lr_params->lr_unit_shift);
  EXPECT_EQ(0, lr_params->lr_uv_shift);
  EXPECT_THAT(lr_params->LoopRestorationSize,
              ::testing::ElementsAreArray({128, 128, 128}));
}

TEST_F(Av1LrParamsParserTest, TestSampleExtraShift) {
  // lr_params() of an inter frame with 64x64 superblocks, luma-only loop
  // restoration, and lr_unit_extra_shift: bits 307-314 of the frame
  // header OBU of the seventh temporal unit of media/av1.tiles.er.ivf
  // fuzzer::conv: data
  const uint8_t buffer[] = {0xc3};

  // fuzzer::conv: begin
  auto lr_params = Av1LrParamsParser::ParseLrParams(
      buffer, arraysize(buffer), /* NumPlanes */ 3, /* AllLossless */ 0,
      /* allow_intrabc */ 0, /* enable_restoration */ 1,
      /* use_128x128_superblock */ 0, /* subsampling_x */ 1,
      /* subsampling_y */ 1);
  // fuzzer::conv: end

  ASSERT_TRUE(lr_params != nullptr);

  EXPECT_THAT(lr_params->lr_type, ::testing::ElementsAreArray({3, 0, 0}));
  EXPECT_EQ(1, lr_params->UsesLr);
  EXPECT_EQ(0, lr_params->usesChromaLr);
  EXPECT_EQ(1, lr_params->lr_unit_extra_shift);
  EXPECT_EQ(2, lr_params->lr_unit_shift);
  // no chroma loop restoration: lr_uv_shift is not read
  EXPECT_EQ(0, lr_params->lr_uv_shift);
  EXPECT_THAT(lr_params->LoopRestorationSize,
              ::testing::ElementsAreArray({256, 256, 256}));
}

TEST_F(Av1LrParamsParserTest, TestNotCoded) {
  // AllLossless (or allow_intrabc, or !enable_restoration): nothing read
  const uint8_t buffer[] = {0xff};
  BitBuffer bit_buffer(buffer, arraysize(buffer));
  auto lr_params =
      Av1LrParamsParser::ParseLrParams(&bit_buffer, 3, 1, 0, 1, 0, 1, 1);
  ASSERT_TRUE(lr_params != nullptr);
  EXPECT_FALSE(lr_params->IsCoded());
  EXPECT_EQ(8, bit_buffer.RemainingBitCount());
  EXPECT_EQ(0, lr_params->UsesLr);
  EXPECT_THAT(
      lr_params->FrameRestorationType,
      ::testing::ElementsAreArray({RESTORE_NONE, RESTORE_NONE, RESTORE_NONE}));
}

}  // namespace av1obu
