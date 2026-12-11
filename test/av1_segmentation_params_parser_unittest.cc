/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_segmentation_params_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "av1_common.h"
#include "rtc_common.h"

namespace av1obu {

class Av1SegmentationParamsParserTest : public ::testing::Test {
 public:
  Av1SegmentationParamsParserTest() {}
  ~Av1SegmentationParamsParserTest() override {}
};

TEST_F(Av1SegmentationParamsParserTest, TestSampleKeyFrame) {
  // segmentation_params() of a key frame (aomenc --aq-mode=1: an alt q
  // value per segment): bits 57-193 of the first frame OBU of
  // media/av1.aq.ivf
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0xf8, 0x40, 0x3d, 0x10, 0x1f, 0x28, 0x0f, 0xe8,
      0x04, 0x00, 0x02, 0x08, 0x01, 0x08, 0x80, 0x86,
      0x80, 0x00
      // clang-format on
  };

  // fuzzer::conv: begin
  // setup_past_independence(): no features
  const SegmentationFeatureArray prev_feature_enabled = {};
  const SegmentationFeatureArray prev_feature_data = {};
  auto segmentation_params =
      Av1SegmentationParamsParser::ParseSegmentationParams(
          buffer, arraysize(buffer), kPrimaryRefNone, prev_feature_enabled,
          prev_feature_data);
  // fuzzer::conv: end

  ASSERT_TRUE(segmentation_params != nullptr);

  EXPECT_EQ(1, segmentation_params->segmentation_enabled);
  // inferred for primary_ref_frame = PRIMARY_REF_NONE
  EXPECT_EQ(1, segmentation_params->segmentation_update_map);
  EXPECT_EQ(0, segmentation_params->segmentation_temporal_update);
  EXPECT_EQ(1, segmentation_params->segmentation_update_data);
  const int32_t expected_alt_q[kMaxSegments] = {-62, -47, -27, -6,
                                                0,   8,   17,  26};
  for (uint32_t i = 0; i < kMaxSegments; i++) {
    EXPECT_EQ(1, segmentation_params->feature_enabled[i][kSegLvlAltQ]);
    EXPECT_EQ(expected_alt_q[i],
              segmentation_params->feature_value[i][kSegLvlAltQ]);
    EXPECT_EQ(1, segmentation_params->FeatureEnabled[i][kSegLvlAltQ]);
    EXPECT_EQ(expected_alt_q[i],
              segmentation_params->FeatureData[i][kSegLvlAltQ]);
    for (uint32_t j = 1; j < kSegLvlMax; j++) {
      EXPECT_EQ(0, segmentation_params->FeatureEnabled[i][j]);
    }
  }
  EXPECT_TRUE(segmentation_params->SegFeatureActiveIdx(3, kSegLvlAltQ));
  EXPECT_FALSE(segmentation_params->SegFeatureActiveIdx(3, kSegLvlRefFrame));
  EXPECT_EQ(7, segmentation_params->LastActiveSegId);
  EXPECT_EQ(0, segmentation_params->SegIdPreSkip);
}

TEST_F(Av1SegmentationParamsParserTest, TestSampleLoadPrevious) {
  // segmentation_params() of an inter frame that keeps the segmentation
  // of its primary reference frame (segmentation_update_map = 0,
  // segmentation_update_data = 0): bits 88-90 of the frame OBU of the
  // fourth temporal unit of media/av1.aq.ivf
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x80};

  // fuzzer::conv: begin
  // load_previous(): the features saved with the primary reference frame
  SegmentationFeatureArray prev_feature_enabled = {};
  SegmentationFeatureArray prev_feature_data = {};
  const int32_t alt_q[kMaxSegments] = {-60, -39, -22, -6, 0, 7, 15, 23};
  for (uint32_t i = 0; i < kMaxSegments; i++) {
    prev_feature_enabled[i][kSegLvlAltQ] = 1;
    prev_feature_data[i][kSegLvlAltQ] = alt_q[i];
  }
  auto segmentation_params =
      Av1SegmentationParamsParser::ParseSegmentationParams(
          buffer, arraysize(buffer), /* primary_ref_frame */ 1,
          prev_feature_enabled, prev_feature_data);
  // fuzzer::conv: end

  ASSERT_TRUE(segmentation_params != nullptr);

  EXPECT_EQ(1, segmentation_params->segmentation_enabled);
  EXPECT_EQ(0, segmentation_params->segmentation_update_map);
  EXPECT_EQ(0, segmentation_params->segmentation_update_data);
  // the loaded features are kept
  EXPECT_EQ(prev_feature_enabled, segmentation_params->FeatureEnabled);
  EXPECT_EQ(prev_feature_data, segmentation_params->FeatureData);
  EXPECT_EQ(7, segmentation_params->LastActiveSegId);
}

TEST_F(Av1SegmentationParamsParserTest, TestDisabled) {
  // segmentation_enabled = 0 clears the loaded features
  const uint8_t buffer[] = {0x00};
  SegmentationFeatureArray prev_feature_enabled = {};
  SegmentationFeatureArray prev_feature_data = {};
  prev_feature_enabled[2][kSegLvlRefFrame] = 1;
  prev_feature_data[2][kSegLvlRefFrame] = 3;
  auto segmentation_params =
      Av1SegmentationParamsParser::ParseSegmentationParams(
          buffer, arraysize(buffer), 0, prev_feature_enabled,
          prev_feature_data);
  ASSERT_TRUE(segmentation_params != nullptr);
  EXPECT_EQ(0, segmentation_params->segmentation_enabled);
  EXPECT_EQ(0, segmentation_params->FeatureEnabled[2][kSegLvlRefFrame]);
  EXPECT_EQ(0, segmentation_params->FeatureData[2][kSegLvlRefFrame]);
  EXPECT_FALSE(segmentation_params->SegFeatureActiveIdx(2, kSegLvlRefFrame));
}

TEST_F(Av1SegmentationParamsParserTest, TestClipping) {
  // built from the spec syntax: segment 0 with a loop filter feature
  // (6 bits, signed) of -64 (clipped to -63), a reference frame feature of
  // 7, and the skip feature (0 bits)
  //   1 (enabled) | 1 (update_map) 0 (temporal_update) 1 (update_data) |
  //   0 (alt q) 1 1000000 (lf y v = -64) 0 0 0 | 1 111 (ref frame = 7) |
  //   1 (skip) 0 (globalmv) | segments 1-7: 56 zero bits
  const uint8_t buffer[] = {
      // clang-format off
      0xd6, 0x00, 0xf8, 0x00, 0x00, 0x00, 0x00, 0x00,
      0x00, 0x00
      // clang-format on
  };
  const SegmentationFeatureArray zeros = {};
  auto segmentation_params =
      Av1SegmentationParamsParser::ParseSegmentationParams(
          buffer, arraysize(buffer), 0, zeros, zeros);
  ASSERT_TRUE(segmentation_params != nullptr);
  EXPECT_EQ(1, segmentation_params->segmentation_update_map);
  EXPECT_EQ(0, segmentation_params->segmentation_temporal_update);
  EXPECT_EQ(1, segmentation_params->segmentation_update_data);
  EXPECT_EQ(0, segmentation_params->FeatureEnabled[0][0]);
  EXPECT_EQ(1, segmentation_params->FeatureEnabled[0][1]);
  EXPECT_EQ(-64, segmentation_params->feature_value[0][1]);
  EXPECT_EQ(-63, segmentation_params->FeatureData[0][1]);
  EXPECT_EQ(1, segmentation_params->FeatureEnabled[0][5]);
  EXPECT_EQ(7, segmentation_params->FeatureData[0][5]);
  EXPECT_EQ(1, segmentation_params->FeatureEnabled[0][6]);
  EXPECT_EQ(0, segmentation_params->FeatureData[0][6]);
  EXPECT_EQ(0, segmentation_params->FeatureEnabled[0][7]);
  EXPECT_EQ(1, segmentation_params->SegIdPreSkip);
  EXPECT_EQ(0, segmentation_params->LastActiveSegId);
}

}  // namespace av1obu
