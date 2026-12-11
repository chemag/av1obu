/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_global_motion_params_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "av1_common.h"
#include "rtc_common.h"

namespace av1obu {

class Av1GlobalMotionParamsParserTest : public ::testing::Test {
 public:
  Av1GlobalMotionParamsParserTest() {}
  ~Av1GlobalMotionParamsParserTest() override {}
};

TEST_F(Av1GlobalMotionParamsParserTest, TestSampleRotZoom) {
  // global_motion_params() of an inter frame with a ROTZOOM model for
  // LAST_FRAME (and no primary reference frame, so the default
  // PrevGmParams): bits 172-225 of the frame OBU of the second temporal
  // unit of media/av1.globalmotion.ivf
  // fuzzer::conv: data
  const uint8_t buffer[] = {0xf6, 0xeb, 0xfe, 0xc5, 0x7e, 0x3a, 0x00};

  // fuzzer::conv: begin
  const GmParamsArray prev_gm_params = GetDefaultGmParams();
  auto gm = Av1GlobalMotionParamsParser::ParseGlobalMotionParams(
      buffer, arraysize(buffer), /* FrameIsIntra */ 0,
      /* allow_high_precision_mv */ 0, prev_gm_params);
  // fuzzer::conv: end

  ASSERT_TRUE(gm != nullptr);

  EXPECT_EQ(1, gm->is_global[LAST_FRAME]);
  EXPECT_EQ(1, gm->is_rot_zoom[LAST_FRAME]);
  EXPECT_EQ(ROTZOOM, gm->GmType[LAST_FRAME]);
  // the decode_subexp() values (what ffmpeg's trace_headers prints)
  EXPECT_EQ(29, gm->subexp_value[LAST_FRAME][2]);
  EXPECT_EQ(27, gm->subexp_value[LAST_FRAME][3]);
  EXPECT_EQ(906, gm->subexp_value[LAST_FRAME][0]);
  EXPECT_EQ(314, gm->subexp_value[LAST_FRAME][1]);
  // gm_params[1][2]: r = (65536 >> 1) - (1 << 15) = 0, x =
  //   inverse_recenter(4096, 29) - 4096 = -15, (-15 << 1) + 65536 = 65506
  // gm_params[1][0]: x = inverse_recenter(4096, 906) - 4096 = 453,
  //   453 << 10 = 463872
  EXPECT_THAT(
      gm->gm_params[LAST_FRAME],
      ::testing::ElementsAreArray({463872, 160768, 65506, -28, 28, 65506}));
  for (uint32_t ref = LAST2_FRAME; ref <= ALTREF_FRAME; ref++) {
    EXPECT_EQ(0, gm->is_global[ref]);
    EXPECT_EQ(IDENTITY, gm->GmType[ref]);
    EXPECT_THAT(gm->gm_params[ref],
                ::testing::ElementsAreArray({0, 0, 65536, 0, 0, 65536}));
  }
}

TEST_F(Av1GlobalMotionParamsParserTest, TestTranslation) {
  // built from the spec syntax (no stream in media/ uses a TRANSLATION
  // model): LAST_FRAME translation, without high precision mvs (absBits =
  // 8, precBits = 2), with decode_subexp() values 5 and 10
  const uint8_t buffer[] = {0xab, 0x20, 0x00};
  const GmParamsArray prev_gm_params = GetDefaultGmParams();
  auto gm = Av1GlobalMotionParamsParser::ParseGlobalMotionParams(
      buffer, arraysize(buffer), 0, 0, prev_gm_params);
  ASSERT_TRUE(gm != nullptr);
  EXPECT_EQ(1, gm->is_global[LAST_FRAME]);
  EXPECT_EQ(0, gm->is_rot_zoom[LAST_FRAME]);
  EXPECT_EQ(1, gm->is_translation[LAST_FRAME]);
  EXPECT_EQ(TRANSLATION, gm->GmType[LAST_FRAME]);
  EXPECT_EQ(5, gm->subexp_value[LAST_FRAME][0]);
  EXPECT_EQ(10, gm->subexp_value[LAST_FRAME][1]);
  // x = inverse_recenter(256, 5) - 256 = -3, -3 << 14 = -49152
  // x = inverse_recenter(256, 10) - 256 = 5, 5 << 14 = 81920
  EXPECT_THAT(gm->gm_params[LAST_FRAME],
              ::testing::ElementsAreArray({-49152, 81920, 65536, 0, 0, 65536}));
  EXPECT_EQ(IDENTITY, gm->GmType[LAST2_FRAME]);
}

TEST_F(Av1GlobalMotionParamsParserTest, TestAffineFromPrevious) {
  // built from the spec syntax: LAST2_FRAME affine, all decode_subexp()
  // values 0, which means "the PrevGmParams values" (at the coded
  // precision)
  const uint8_t buffer[] = {0x40, 0x00, 0x00, 0x00, 0x00};
  GmParamsArray prev_gm_params = GetDefaultGmParams();
  prev_gm_params[LAST2_FRAME] = {4096, -2048, 65736, 300, -300, 65436};
  auto gm = Av1GlobalMotionParamsParser::ParseGlobalMotionParams(
      buffer, arraysize(buffer), 0, 1, prev_gm_params);
  ASSERT_TRUE(gm != nullptr);
  EXPECT_EQ(0, gm->is_global[LAST_FRAME]);
  EXPECT_EQ(1, gm->is_global[LAST2_FRAME]);
  EXPECT_EQ(AFFINE, gm->GmType[LAST2_FRAME]);
  EXPECT_THAT(
      gm->gm_params[LAST2_FRAME],
      ::testing::ElementsAreArray({4096, -2048, 65736, 300, -300, 65436}));
}

TEST_F(Av1GlobalMotionParamsParserTest, TestIntraFrame) {
  // nothing is read for intra frames
  const uint8_t buffer[] = {0xff};
  BitBuffer bit_buffer(buffer, arraysize(buffer));
  auto gm = Av1GlobalMotionParamsParser::ParseGlobalMotionParams(
      &bit_buffer, 1, 0, GetDefaultGmParams());
  ASSERT_TRUE(gm != nullptr);
  EXPECT_EQ(8, bit_buffer.RemainingBitCount());
  EXPECT_EQ(IDENTITY, gm->GmType[LAST_FRAME]);
  EXPECT_THAT(gm->gm_params[ALTREF_FRAME],
              ::testing::ElementsAreArray({0, 0, 65536, 0, 0, 65536}));
}

TEST_F(Av1GlobalMotionParamsParserTest, TestTruncated) {
  const uint8_t buffer[] = {0xf6, 0xeb};
  EXPECT_TRUE(Av1GlobalMotionParamsParser::ParseGlobalMotionParams(
                  buffer, arraysize(buffer), 0, 0, GetDefaultGmParams()) ==
              nullptr);
}

}  // namespace av1obu
