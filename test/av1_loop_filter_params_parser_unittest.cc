/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#include "av1_loop_filter_params_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "av1_common.h"
#include "rtc_common.h"

namespace av1obu {

class Av1LoopFilterParamsParserTest : public ::testing::Test {
 public:
  Av1LoopFilterParamsParserTest() {}
  ~Av1LoopFilterParamsParserTest() override {}
};

TEST_F(Av1LoopFilterParamsParserTest, TestSampleKeyFrame) {
  // loop_filter_params() of a 4:2:0 key frame: bits 62-90 of the first
  // frame OBU of media/av1.420.8bit.ivf
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x28, 0xa2, 0x89, 0x10};

  // fuzzer::conv: begin
  // setup_past_independence() deltas
  const LoopFilterRefDeltasArray prev_ref_deltas =
      GetDefaultLoopFilterRefDeltas();
  const LoopFilterModeDeltasArray prev_mode_deltas = {0, 0};
  auto loop_filter_params = Av1LoopFilterParamsParser::ParseLoopFilterParams(
      buffer, arraysize(buffer), /* NumPlanes */ 3, /* CodedLossless */ 0,
      /* allow_intrabc */ 0, prev_ref_deltas, prev_mode_deltas);
  // fuzzer::conv: end

  ASSERT_TRUE(loop_filter_params != nullptr);

  EXPECT_TRUE(loop_filter_params->IsCoded());
  EXPECT_THAT(loop_filter_params->loop_filter_level,
              ::testing::ElementsAreArray({10, 10, 10, 9}));
  EXPECT_EQ(0, loop_filter_params->loop_filter_sharpness);
  EXPECT_EQ(1, loop_filter_params->loop_filter_delta_enabled);
  EXPECT_EQ(0, loop_filter_params->loop_filter_delta_update);
  // the deltas are kept
  EXPECT_THAT(loop_filter_params->loop_filter_ref_deltas,
              ::testing::ElementsAreArray({1, 0, 0, 0, -1, 0, -1, -1}));
  EXPECT_THAT(loop_filter_params->loop_filter_mode_deltas,
              ::testing::ElementsAreArray({0, 0}));
}

TEST_F(Av1LoopFilterParamsParserTest, TestSampleMonochrome) {
  // loop_filter_params() of a monochrome key frame (no chroma levels):
  // bits 60-76 of the first frame OBU of media/av1.mono.8bit.ivf
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x41, 0x01, 0x00};

  // fuzzer::conv: begin
  const LoopFilterRefDeltasArray prev_ref_deltas =
      GetDefaultLoopFilterRefDeltas();
  const LoopFilterModeDeltasArray prev_mode_deltas = {0, 0};
  auto loop_filter_params = Av1LoopFilterParamsParser::ParseLoopFilterParams(
      buffer, arraysize(buffer), /* NumPlanes */ 1, /* CodedLossless */ 0,
      /* allow_intrabc */ 0, prev_ref_deltas, prev_mode_deltas);
  // fuzzer::conv: end

  ASSERT_TRUE(loop_filter_params != nullptr);

  EXPECT_THAT(loop_filter_params->loop_filter_level,
              ::testing::ElementsAreArray({16, 16, 0, 0}));
  EXPECT_EQ(0, loop_filter_params->loop_filter_sharpness);
  EXPECT_EQ(1, loop_filter_params->loop_filter_delta_enabled);
  EXPECT_EQ(0, loop_filter_params->loop_filter_delta_update);
}

TEST_F(Av1LoopFilterParamsParserTest, TestCodedLossless) {
  // nothing is read when CodedLossless (or allow_intrabc) is set, and the
  // deltas are reset to the defaults
  const uint8_t buffer[] = {0xff};
  LoopFilterRefDeltasArray prev_ref_deltas = {5, 5, 5, 5, 5, 5, 5, 5};
  const LoopFilterModeDeltasArray prev_mode_deltas = {3, 3};
  BitBuffer bit_buffer(buffer, arraysize(buffer));
  auto loop_filter_params = Av1LoopFilterParamsParser::ParseLoopFilterParams(
      &bit_buffer, 3, 1, 0, prev_ref_deltas, prev_mode_deltas);
  ASSERT_TRUE(loop_filter_params != nullptr);
  EXPECT_EQ(8, bit_buffer.RemainingBitCount());
  EXPECT_FALSE(loop_filter_params->IsCoded());
  EXPECT_THAT(loop_filter_params->loop_filter_level,
              ::testing::ElementsAreArray({0, 0, 0, 0}));
  EXPECT_THAT(loop_filter_params->loop_filter_ref_deltas,
              ::testing::ElementsAreArray({1, 0, 0, 0, -1, 0, -1, -1}));
  EXPECT_THAT(loop_filter_params->loop_filter_mode_deltas,
              ::testing::ElementsAreArray({0, 0}));
}

TEST_F(Av1LoopFilterParamsParserTest, TestDeltaUpdate) {
  // built from the spec syntax (no stream in media/ updates the deltas):
  //   loop_filter_level[] = {1, 0, 2, 3}, loop_filter_sharpness = 5,
  //   loop_filter_delta_enabled = 1, loop_filter_delta_update = 1,
  //   update_ref_delta[] = {1, 0, 0, 0, 0, 0, 0, 1} with
  //   loop_filter_ref_deltas[0] = 2 and loop_filter_ref_deltas[7] = -1,
  //   update_mode_delta[] = {0, 1} with loop_filter_mode_deltas[1] = -3
  const uint8_t buffer[] = {0x04, 0x00, 0x83, 0xbc, 0x10, 0x1f, 0xef, 0xd0};
  const LoopFilterRefDeltasArray prev_ref_deltas =
      GetDefaultLoopFilterRefDeltas();
  const LoopFilterModeDeltasArray prev_mode_deltas = {0, 0};
  auto loop_filter_params = Av1LoopFilterParamsParser::ParseLoopFilterParams(
      buffer, arraysize(buffer), 3, 0, 0, prev_ref_deltas, prev_mode_deltas);
  ASSERT_TRUE(loop_filter_params != nullptr);
  EXPECT_THAT(loop_filter_params->loop_filter_level,
              ::testing::ElementsAreArray({1, 0, 2, 3}));
  EXPECT_EQ(5, loop_filter_params->loop_filter_sharpness);
  EXPECT_EQ(1, loop_filter_params->loop_filter_delta_update);
  EXPECT_THAT(loop_filter_params->update_ref_delta,
              ::testing::ElementsAreArray({1, 0, 0, 0, 0, 0, 0, 1}));
  EXPECT_THAT(loop_filter_params->loop_filter_ref_deltas,
              ::testing::ElementsAreArray({2, 0, 0, 0, -1, 0, -1, -1}));
  EXPECT_THAT(loop_filter_params->update_mode_delta,
              ::testing::ElementsAreArray({0, 1}));
  EXPECT_THAT(loop_filter_params->loop_filter_mode_deltas,
              ::testing::ElementsAreArray({0, -3}));
}

}  // namespace av1obu
